"""Tests for what the window says about a pull request's build and its 'Ask for a build'; no network needed."""
from __future__ import annotations

import io
import sys
import unittest
import urllib.error
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

CFG = {"repo": "ENZYME-APD/tapir-archicad-automation"}


def run(status: str, conclusion: str | None = None) -> dict:
    return {"id": 7, "status": status, "conclusion": conclusion}


class BuildStateTest(unittest.TestCase):
    def test_states(self):
        self.assertEqual(r.build_state_of(run("completed", "success"), ["29", "30"]), "built")
        self.assertEqual(r.build_state_of(None, []), "none")
        self.assertEqual(r.build_state_of(run("in_progress"), []), "building")
        self.assertEqual(r.build_state_of(run("queued"), []), "building")
        self.assertEqual(r.build_state_of(run("completed", "action_required"), []), "waiting")
        self.assertEqual(r.build_state_of(run("completed", "failure"), []), "failed")
        self.assertEqual(r.build_state_of(run("completed", "cancelled"), []), "failed")
        # a successful run that built no add-on (a change the build gate lets through without one)
        self.assertEqual(r.build_state_of(run("completed", "success"), []), "none")

    def test_the_newest_run_decides_and_an_older_success_still_counts(self):
        runs = [dict(run("in_progress"), id=9, name=r.BUILD_CHECK, repository={"full_name": CFG["repo"]}),
                dict(run("completed", "success"), id=8, name=r.BUILD_CHECK, repository={"full_name": CFG["repo"]}),
                dict(run("completed", "failure"), id=6, name="Grasshopper Build Check", repository={"full_name": CFG["repo"]})]
        gh = r.GitHub(CFG["repo"], "")
        with mock.patch.object(gh, "_request", return_value={"workflow_runs": runs}), \
                mock.patch.object(gh, "artifact_versions", return_value=["30"]) as versions:
            self.assertEqual(gh.build_state("abc"), {"state": "built", "versions": ["30"], "run": 9})
        versions.assert_called_once_with(8)

    def test_the_builds_column(self):
        self.assertEqual(r.builds_text({"builds": ["25", "30"], "build": "built"}), "AC25,30")
        self.assertEqual(r.builds_text({"builds": [], "build": "building"}), "building ...")
        self.assertEqual(r.builds_text({"builds": [], "build": "failed"}), "build failed")
        self.assertEqual(r.builds_text({"builds": [], "build": "waiting"}), "waits for approval")
        self.assertEqual(r.builds_text({"builds": [], "build": None}), "none yet")


class AskForABuildTest(unittest.TestCase):
    def ask(self, state: str, fork: str | None = None, error: Exception | None = None,
            run: int | None = 5, artifacts: list[dict] | None = None):
        pull = {"number": 12, "head": {"sha": "abc", "ref": "fix/thing",
                                       "repo": {"full_name": f"{fork}/tapir" if fork else CFG["repo"]}}}
        posted = []

        def request(_self, url, data=None, raw=False):
            if data is None and url.endswith("/artifacts"):
                return {"artifacts": artifacts or []}
            if error:
                raise error
            posted.append((url, data))
            return {}
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r.GitHub, "pull", return_value=pull), \
                mock.patch.object(r.GitHub, "build_state", return_value={"state": state, "versions": ["30"] if state == "built" else [], "run": run}), \
                mock.patch.object(r.GitHub, "_request", request):
            return r.request_build(CFG, 12), posted

    def test_a_failed_build_runs_again(self):
        text, posted = self.ask("failed")
        self.assertEqual(posted, [("actions/runs/5/rerun-failed-jobs", {})])
        self.assertIn("running again", text)

    def test_no_build_on_an_own_branch_starts_one(self):
        text, posted = self.ask("none", run=None)
        self.assertEqual(posted, [(f"actions/workflows/{r.BUILD_WORKFLOW}/dispatches", {"ref": "fix/thing"})])
        self.assertIn("has started", text)

    def test_an_expired_build_is_built_again(self):
        expired = [{"name": "Tapir Add-On AC30 Win", "expired": True}]
        text, posted = self.ask("none", artifacts=expired)
        self.assertEqual(posted, [(f"actions/workflows/{r.BUILD_WORKFLOW}/dispatches", {"ref": "fix/thing"})])
        self.assertIn("has started", text)

    def test_a_change_that_needs_no_add_on_build_starts_nothing(self):
        # The review of #3275: the build gate skipped the add-on, so a new run would skip it again.
        text, posted = self.ask("none", artifacts=[{"name": "schema-report", "expired": False}])
        self.assertEqual(posted, [])
        self.assertIn("needs no add-on build", text)

    def test_a_fork_says_who_can_start_it_and_asks_nothing(self):
        text, posted = self.ask("none", fork="someone", run=None)
        self.assertEqual(posted, [])
        self.assertIn("someone's fork", text)

    def test_built_building_and_waiting_ask_nothing(self):
        for state, words in (("built", "already built (AC30)"), ("building", "is being built"), ("waiting", "approve")):
            with self.subTest(state=state):
                text, posted = self.ask(state)
                self.assertEqual(posted, [])
                self.assertIn(words, text)

    def test_a_token_without_the_permission_is_said_plainly(self):
        refused = urllib.error.HTTPError("u", 403, "Forbidden", {}, io.BytesIO(b""))
        text, _ = self.ask("failed", error=refused)
        self.assertIn("Actions write permission", text)


class ShownRowsTest(unittest.TestCase):
    def test_a_pull_request_without_checks_is_left_out_unless_every_check_runs(self):
        try:
            import runner_gui
        except ImportError:  # no tkinter here
            self.skipTest("tkinter is not installed")
        self.assertFalse(runner_gui.shown({"checks": 0}, every=False))
        self.assertTrue(runner_gui.shown({"checks": 0}, every=True))
        self.assertTrue(runner_gui.shown({"checks": 3}, every=False))
        self.assertTrue(runner_gui.shown({"checks": None}, every=False))  # still being read


if __name__ == "__main__":
    unittest.main()
