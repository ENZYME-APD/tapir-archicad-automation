"""Exercise the two-phase schema action without repository credentials."""

import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import merge_schema_refinement as controller


class OptionsRefresh(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        previous = Path.cwd()
        os.chdir(tmp.name)
        self.addCleanup(os.chdir, previous)
        # Do not clear the process environment on cleanup. On Windows this
        # drops empty Git configuration values from later subprocesses.
        env = patch.object(os, "environ", dict(os.environ, GITHUB_RUN_ID="42",
                                               GITHUB_SERVER_URL="https://github.com", GITHUB_SHA="base"))
        env.start()
        self.addCleanup(env.stop)
        self.repo = "owner/project"
        self.request = dict(repo=self.repo, number=10, base="base", head="original", merge=True)
        self.report = dict(base="base", head="original", tree="tree", commands=1, definitions=2,
                           added_definitions=[], annotation_differences=[], structural_differences=[], input_options="new")
        self.branch = "schema/topic"
        self.pushed = False
        self.build = "success"
        self.calls = []
        for name in ("api", "git", "options_commit", "merge_draft", "check_reviews", "fetch_candidate", "check_request"):
            mock = patch.object(controller, name)
            setattr(self, name, mock.start())
            self.addCleanup(mock.stop)
        self.api.side_effect = self.respond
        self.git.side_effect = self.command
        self.options_commit.return_value = ("refreshed", "updated")
        self.check_request.side_effect = lambda *_: (self.pr(), self.request["merge"])
        self.fetch_candidate.return_value = "base"
        self.merge_draft.return_value = "merged"

    def pr(self):
        return dict(number=10, head=dict(ref=self.branch, repo=dict(full_name=self.repo),
                                         sha="refreshed" if self.pushed else "original"))

    def test_only_options_can_accompany_schema_sources(self):
        source = b"archicad-addon/Sources/Example.cpp\n"
        resource = controller.OUTPUT.as_posix().encode() + b"\n"
        self.git.side_effect = [source + resource, b"100644 blob 123"]
        controller.prepare(self.repo, {}, Path("request"))
        self.assertEqual(json.loads(Path("request").read_text()), self.request)
        for paths in (resource, source + b"tools/generate_gh_input_options.py\n",
                      source + b"grasshopper-plugin/other.json\n"):
            self.git.side_effect = [paths, b"100644 blob 123"]
            with self.assertRaisesRegex(ValueError, "only command"):
                controller.prepare(self.repo, {}, Path("request"))

    def test_options_symlink_is_rejected(self):
        self.git.side_effect = [b"archicad-addon/Sources/A.cpp\n" + controller.OUTPUT.as_posix().encode(),
                                b"120000 blob 123"]
        with self.assertRaisesRegex(ValueError, "regular Grasshopper"):
            controller.prepare(self.repo, {}, Path("request"))

    def command(self, root, *args, env=None):
        if args[0] == "diff":
            return getattr(self, "workflow_diff", {}).get(args[2], b"")
        if "push" in args:
            self.assertEqual(args[-1], "refreshed:refs/heads/schema/topic")
            self.pushed = True
            return b""
        self.assertEqual(args[0], "merge-tree")
        return b"updated" if self.pushed else b"tree"

    def respond(self, repo, path, method="GET", body=None):
        self.calls.append((path, method, body))
        if method == "POST":
            return None
        if path == "pulls/10":
            return self.pr()
        if path == "git/ref/heads/main":
            return {"object": {"sha": "base"}}
        if "runs?head_sha=" in path:
            return {"workflow_runs": [dict(status="completed", conclusion=self.build)]}
        if "/check-runs?" in path:
            return {"check_runs": [dict(name=n, status="completed", conclusion="success")
                                   for n in controller.BUILD_NAMES]}
        if path.endswith("/status"):
            return {"statuses": []}
        self.fail(path)

    def finish(self, token=""):
        Path("request").write_text(json.dumps(self.request))
        Path("report").write_text(json.dumps(self.report))
        controller.finish(self.repo, {}, Path("request"), Path("report"), token)

    def test_workflow_update_uses_relay_only_for_push_and_waits_for_automatic_builds(self):
        self.workflow_diff = {"original": b".github/workflows/schema_refinement.yml"}
        self.finish("relay")
        pushes = [call for call in self.git.call_args_list if "push" in call.args]
        self.assertEqual(len(pushes), 1)
        self.assertEqual(pushes[0].kwargs["env"]["GH_TOKEN"], "relay")
        self.assertFalse(any(body == {"ref": self.branch} for _, _, body in self.calls))
        self.merge_draft.assert_called_once_with(self.repo, 10, "base", "refreshed")

    def test_missing_relay_stops_before_push(self):
        self.workflow_diff = {"original": b"workflow"}
        with self.assertRaisesRegex(ValueError, "STEWARD_MERGE_TOKEN"):
            self.finish()
        self.assertFalse(self.pushed)

    def test_relay_refuses_workflows_outside_main(self):
        self.workflow_diff = {"base": b"workflow"}
        with self.assertRaisesRegex(ValueError, "differ from validated main"):
            self.finish("relay")
        self.assertFalse(self.pushed)

    def test_only_the_refreshed_commit_can_merge(self):
        self.finish()
        self.merge_draft.assert_called_once_with(self.repo, 10, "base", "refreshed")
        self.assertEqual(json.loads(Path("schema-refresh.json").read_text()), dict(self.request, refreshed="refreshed"))
        self.assertEqual([p for p, _, body in self.calls if body == {"ref": self.branch}],
                         [f"actions/workflows/{name}/dispatches" for name in controller.WORKFLOWS])
        self.assertTrue(any("commits/refreshed/check-runs" in p for p, _, _ in self.calls))
        self.assertEqual(self.check_reviews.call_count, 2)

    def test_current_table_keeps_original_head(self):
        self.report["input_options"] = None
        self.finish()
        self.options_commit.assert_not_called()
        self.merge_draft.assert_called_once_with(self.repo, 10, "base", "original")

    def test_check_only_preview_does_not_push(self):
        self.request["merge"] = False
        self.finish()
        self.git.assert_not_called()
        self.merge_draft.assert_not_called()
        self.assertIn("would be refreshed", self.calls[0][2]["body"])

    def test_rejects_changed_contract(self):
        self.report["structural_differences"] = ["unexpected required field"]
        with self.assertRaisesRegex(ValueError, "comparison"):
            self.finish()
        self.git.assert_not_called()

    def test_no_write_to_main_or_fork(self):
        self.branch = "main"
        with self.assertRaisesRegex(ValueError, "manually"):
            self.finish()
        self.branch = "schema/test"
        pr = self.pr()
        pr["head"]["repo"]["full_name"] = "other/project"
        with self.assertRaisesRegex(ValueError, "manually"):
            controller.refresh_options(self.repo, pr, "base", "tree", "new", "relay")
        self.options_commit.assert_not_called()

    def test_changed_main_stops_before_push(self):
        self.fetch_candidate.side_effect = ["base", "moved"]
        with self.assertRaisesRegex(ValueError, "Main changed"):
            self.finish()
        self.assertFalse(self.pushed)

    def test_changed_main_after_build_blocks_merge(self):
        self.fetch_candidate.side_effect = ["base", "base", "moved"]
        with self.assertRaisesRegex(ValueError, "changed during validation"):
            self.finish()
        self.merge_draft.assert_not_called()

    def test_failed_build_keeps_draft(self):
        self.build = "failure"
        with self.assertRaisesRegex(ValueError, "failed on the refreshed draft"):
            self.finish()
        self.merge_draft.assert_not_called()

    def test_missing_build_is_bounded(self):
        with patch.object(controller.time, "monotonic", side_effect=[0, 3601]):
            with self.assertRaisesRegex(ValueError, "Timed out"):
                self.finish()
        self.merge_draft.assert_not_called()

    def test_stale_report_is_not_a_source_of_file_content(self):
        self.report["tree"] = "stale"
        with self.assertRaisesRegex(ValueError, "merge tree differs"):
            self.finish()
        self.options_commit.assert_not_called()
