"""Main itself (test_baseline): the newest build of main tested with every check, posted on the issue
test_bundle.yml keeps for it, so a failure that main has too is told from one of the change; and the
pull requests that fix a test blocker are tested first."""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

AC30 = {"version": "30", "archicadExe": "Archicad.exe"}
CFG = {"repo": "o/r", "archicads": [AC30]}
MAIN = "f" * 40
ISSUE = {"number": 50, "title": "Archicad baseline", "user": {"login": r.BUNDLE_AUTHOR}}
PASSED = [{"check": "a", "step": "s", "what": "x", "ok": True, "detail": "d", "file": "a.json"}]


def result(sha: str, hours_ago: float, login: str = "me", ac: str = "30") -> dict:
    import datetime
    when = datetime.datetime.now(datetime.timezone.utc) - datetime.timedelta(hours=hours_ago)
    return {"user": {"login": login}, "created_at": when.strftime("%Y-%m-%dT%H:%M:%SZ"),
            "body": f"tapir-test: AC{ac} GER PASS 1/1 build {sha[:7]} tapir 2.2.1\n"}


class BaselineTest(unittest.TestCase):
    def setUp(self):
        self.state = tempfile.TemporaryDirectory()
        self.patch = mock.patch.object(r.host, "state_dir", return_value=Path(self.state.name))
        self.patch.start()
        self.gh = mock.Mock()
        self.gh.baseline_issue.return_value = ISSUE
        self.gh.main_build.return_value = {"id": 7, "head_sha": MAIN}
        self.gh.reports.return_value = []
        self.gh.check_files.side_effect = lambda number, sha, folder, dest, every: [dest / "a.json"]
        self.gh.run_artifact.return_value = Path("build.apx")

    def tearDown(self):
        self.patch.stop()
        self.state.cleanup()

    def run_it(self, **kwargs):
        with mock.patch.object(r, "run_installed", return_value=(PASSED, "2.2.1", "30 GER")) as run:
            got = r.test_baseline(self.gh, CFG, AC30, "me", True, **kwargs)
        return got, run

    def test_tests_mains_build_with_every_check_and_posts_on_the_issue(self):
        got, run = self.run_it()
        self.assertEqual(got["state"], "tested")
        self.assertTrue(got["text"].startswith("main: tapir-test: AC30 GER PASS 1/1 build fffffff"))
        number, sha = self.gh.check_files.call_args.args[:2]
        self.assertEqual((number, sha, self.gh.check_files.call_args.args[4]), (0, MAIN, True))
        self.gh.run_artifact.assert_called_once_with(7, "30", mock.ANY)
        self.assertEqual(self.gh.comment.call_args.args[0], 50)
        self.assertTrue(self.gh.comment.call_args.args[1].startswith("tapir-test: AC30 GER PASS 1/1 build fffffff "))
        run.assert_called_once()
        # main's failing rows here are kept, so a pull request's result here can tell new failures (#4003)
        self.assertEqual(r.known_failures("30 GER"), set())

    def test_once_per_build_of_main_and_not_again_within_the_hours(self):
        self.gh.reports.return_value = [result(MAIN, 30)]
        got, run = self.run_it()
        self.assertIn("already reported", got["text"])
        self.gh.reports.return_value = [result("e" * 40, 3)]
        got, run = self.run_it()
        self.assertIn("less than", got["text"])
        run.assert_not_called()
        # another tester's result, or another version's, does not count for this one
        self.gh.reports.return_value = [result(MAIN, 1, login="other"), result(MAIN, 1, ac="29")]
        got, run = self.run_it()
        self.assertEqual(got["state"], "tested")
        # a day later main is tested again
        self.gh.reports.return_value = [result("e" * 40, 21)]
        got, run = self.run_it()
        self.assertEqual(got["state"], "tested")

    def test_nothing_without_the_issue_or_a_build_of_main(self):
        self.gh.baseline_issue.return_value = None
        self.assertIsNone(r.test_baseline(self.gh, CFG, AC30, "me", True))
        self.gh.baseline_issue.return_value = ISSUE
        self.gh.main_build.return_value = None
        got, run = self.run_it()
        self.assertEqual(got["state"], "skipped")
        run.assert_not_called()

    def test_nothing_is_posted_when_nothing_scored(self):
        with mock.patch.object(r, "run_installed", return_value=([dict(PASSED[0], ok=None)], "2.2.1", "30")):
            got = r.test_baseline(self.gh, CFG, AC30, "me", True)
        self.assertEqual(got["state"], "skipped")
        self.gh.comment.assert_not_called()


class GitHubTest(unittest.TestCase):
    def test_only_the_workflows_issue_holds_the_baseline(self):
        gh = r.GitHub("o/r", "t")
        person = dict(ISSUE, number=1, user={"login": "someone"})
        pull = dict(ISSUE, number=2, pull_request={})
        with mock.patch.object(gh, "_request", return_value=[person, pull, ISSUE]):
            self.assertEqual(gh.baseline_issue()["number"], 50)
        with mock.patch.object(gh, "_request", return_value=[person]):
            self.assertIsNone(gh.baseline_issue())

    def test_mains_build_is_the_newest_that_made_this_version(self):
        gh = r.GitHub("o/r", "t")
        runs = {"workflow_runs": [
            {"id": 3, "event": "push", "created_at": "2026-12-03", "name": r.BUILD_CHECK, "repository": {"full_name": "o/r"}, "head_sha": "c" * 40},
            {"id": 2, "event": "push", "created_at": "2026-12-02", "name": r.BUILD_CHECK, "repository": {"full_name": "o/r"}, "head_sha": "b" * 40}]}
        with mock.patch.object(gh, "_request", return_value=runs), \
                mock.patch.object(gh, "artifact_versions", side_effect=lambda run: [] if run == 3 else ["29", "30"]):
            self.assertEqual(gh.main_build("30")["id"], 2)  # 3 skipped the build (a docs-only push)

    def test_a_dispatched_build_of_main_counts_and_a_forks_main_does_not(self):
        gh = r.GitHub("o/r", "t")

        def run(number, event):
            return {"id": number, "event": event, "created_at": f"2026-12-{number:02}", "name": r.BUILD_CHECK,
                    "repository": {"full_name": "o/r"}, "head_sha": "a" * 40}

        listed = [run(27, "push"), run(31, "pull_request"), run(30, "workflow_dispatch"), run(28, "push"), run(29, "schedule")]
        with mock.patch.object(gh, "_request", return_value={"workflow_runs": listed}) as request, \
                mock.patch.object(gh, "artifact_versions", return_value=["30"]):
            self.assertEqual(gh.main_build("30")["id"], 30)
        self.assertNotIn("event=", request.call_args[0][0])

    def test_a_check_folder_without_a_pull_request(self):
        gh = r.GitHub("o/r", "t")
        listed = [{"name": "a.json", "path": "c/a.json"}, {"name": "README.md", "path": "c/README.md"}]
        with mock.patch.object(gh, "_pages", side_effect=AssertionError("no pull request to list")), \
                mock.patch.object(gh, "_request", return_value=listed):
            self.assertEqual(gh.check_paths(0, "c/", True, MAIN), ["c/a.json"])


class BlockerFirstTest(unittest.TestCase):
    def test_a_pull_request_that_fixes_an_open_blocker(self):
        self.assertTrue(r.fixes_blocker({"body": "Text.\n\nFixes #3691\n"}, {3691}))
        self.assertTrue(r.fixes_blocker({"body": "closes #12 and resolves #3691"}, {3691}))
        self.assertFalse(r.fixes_blocker({"body": "Fixes #3669"}, {3691}))
        self.assertFalse(r.fixes_blocker({"body": "waits for #3691"}, {3691}))
        self.assertFalse(r.fixes_blocker({"body": None}, {3691}))

    def test_main_first_then_blocker_fixes(self):
        def pull(n, body=""):
            return {"number": n, "title": "t", "body": body, "user": {"login": "x"},
                    "head": {"ref": f"b{n}", "sha": str(n) * 40, "repo": {"full_name": "o/r"}},
                    "labels": [{"name": "needs-test"}]}
        order = []
        gh = mock.Mock()
        gh.login.return_value = "me"
        gh.open_blockers.return_value = {77}
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r, "GitHub", return_value=gh), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=[pull(1), pull(2), pull(3, "Fixes #77")]), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_pull", lambda gh, cfg, p, *a: order.append(p["number"])
                                  or r.outcome(p, AC30, "skipped", "x")), \
                mock.patch.object(r, "test_baseline", lambda *a: order.append("main")
                                  or r.outcome({"number": 50, "head": {"sha": MAIN}}, AC30, "skipped", "main: x")):
            r.run_pass(CFG, True, log=lambda line: None)
            self.assertEqual(order, ["main", 3, 1, 2])
            order.clear()
            r.run_pass(CFG, True, numbers=[1], log=lambda line: None)  # chosen by number: no main
            self.assertEqual(order, [3, 1, 2])

    def test_an_error_testing_main_still_tests_the_pull_requests(self):
        tested = []
        gh = mock.Mock()
        gh.login.return_value = "me"
        gh.open_blockers.return_value = set()
        pulls = [{"number": n, "title": "t", "body": "", "head": {"sha": str(n) * 40}} for n in (1, 2)]

        def main_fails(*a):
            raise RuntimeError("main's build has expired")
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r, "GitHub", return_value=gh), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_baseline", main_fails), \
                mock.patch.object(r, "test_pull", lambda gh, cfg, p, *a: tested.append(p["number"])
                                  or r.outcome(p, AC30, "skipped", "x")):
            results = r.run_pass(CFG, True, log=lambda line: None)
        self.assertEqual(tested, [1, 2])
        self.assertEqual(results[0]["state"], "error")

    def test_an_error_on_one_archicad_tests_the_next_one(self):
        # Archicad 30 stopped in its project recovery dialog after a crash (#3850): the pass ended there, every
        # result said "(1 of 3 versions)" and auto-merge waited hours for the other two.
        tested = []
        gh = mock.Mock()
        gh.login.return_value = "me"
        gh.open_blockers.return_value = set()
        pulls = [{"number": n, "title": "t", "body": "", "head": {"sha": str(n) * 40}} for n in (1, 2)]
        archicads = [dict(AC30), dict(AC30, version="28")]

        def test_pull(gh, cfg, p, ac, *a):
            tested.append((ac["version"], p["number"]))
            if ac["version"] == "30":
                raise RuntimeError("Archicad 30 showed a dialog instead of answering")
            return r.outcome(p, ac, "skipped", "x")
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r, "GitHub", return_value=gh), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "pick_archicads", return_value=archicads), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_baseline", return_value=None), \
                mock.patch.object(r, "test_pull", test_pull):
            results = r.run_pass(CFG, True, log=lambda line: None)
        self.assertEqual(tested, [("30", 1), ("28", 1), ("28", 2)])
        self.assertEqual([res["state"] for res in results], ["error", "skipped", "skipped"])


if __name__ == "__main__":
    unittest.main()
