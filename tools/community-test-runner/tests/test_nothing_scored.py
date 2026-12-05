"""A pull request whose checks all need a newer Archicad: nothing is started and nothing is posted
(it posted "FAIL 0/0" on #3212, a verdict with nothing tested)."""
from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

PULL = {"number": 3212, "title": "t", "head": {"sha": "9309c21aaaaaaaa", "repo": {"full_name": "o/r"}}}
AC26 = {"version": "26", "archicadExe": "Archicad.exe"}


def checks(tmp: str, *minimums) -> list[Path]:
    paths = []
    for i, minimum in enumerate(minimums):
        spec = {"title": f"c{i}", "steps": []}
        if minimum:
            spec["minArchicad"] = minimum
        path = Path(tmp, f"c{i}.json")
        path.write_text(json.dumps(spec), encoding="utf-8")
        paths.append(path)
    return paths


class NewerArchicadTest(unittest.TestCase):
    def test_all_need_newer(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(r.newer_archicad_needed(checks(tmp, "27", "29"), "26"), "27")

    def test_one_runs_here(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertIsNone(r.newer_archicad_needed(checks(tmp, "27", None), "26"))
            self.assertIsNone(r.newer_archicad_needed(checks(tmp, "26"), "26"))


class TestPullTest(unittest.TestCase):
    def setUp(self):
        self.state = tempfile.TemporaryDirectory()
        self.patch = mock.patch.object(r.host, "state_dir", return_value=Path(self.state.name))
        self.patch.start()

    def tearDown(self):
        self.patch.stop()
        self.state.cleanup()

    def gh(self, paths):
        gh = mock.Mock()
        gh.already_reported.return_value = False
        gh.check_files.return_value = paths
        return gh

    def test_all_skipped_by_min_archicad_starts_nothing(self):
        with tempfile.TemporaryDirectory() as tmp:
            gh = self.gh(checks(tmp, "27"))
            with mock.patch.object(r, "fork_owner", return_value=None), \
                    mock.patch.object(r, "run_installed") as run:
                result = r.test_pull(gh, {}, PULL, AC26, "me", True)
        self.assertEqual(result["state"], "skipped")
        self.assertIn("Archicad 27 or newer", result["text"])
        run.assert_not_called()
        gh.build_artifact.assert_not_called()
        gh.comment.assert_not_called()

    def test_nothing_scored_is_not_posted(self):
        # The start time is measured on every run, but it is no result of its own.
        rows = [r.start_row(30.0), {"check": "c", "step": "-", "what": "minTapir", "ok": None, "detail": "skipped: needs Tapir 9.0.0, running 2.0.3"}]
        with tempfile.TemporaryDirectory() as tmp:
            gh = self.gh(checks(tmp, None))
            with mock.patch.object(r, "fork_owner", return_value=None), \
                    mock.patch.object(r, "run_installed", return_value=(rows, "2.0.3", "26 GER")):
                result = r.test_pull(gh, {}, PULL, AC26, "me", True)
        self.assertEqual(result["state"], "skipped")
        self.assertIn("needs Tapir 9.0.0", result["text"])
        self.assertNotIn("answered", result["text"])
        gh.comment.assert_not_called()

    def test_a_commit_with_nothing_to_test_is_tried_once(self):
        # The review of #3274: without a posted result, every pass started Archicad on it again.
        rows = [{"check": "c", "step": "-", "what": "minTapir", "ok": None, "detail": "skipped: needs Tapir 9.0.0, running 2.0.3"}]
        with tempfile.TemporaryDirectory() as tmp:
            gh = self.gh(checks(tmp, None))
            with mock.patch.object(r, "fork_owner", return_value=None), \
                    mock.patch.object(r, "run_installed", return_value=(rows, "2.0.3", "26 GER")) as run:
                r.test_pull(gh, {}, PULL, AC26, "me", True)
                again = r.test_pull(gh, {}, PULL, AC26, "me", True)
                other = r.test_pull(gh, {}, PULL, {"version": "27", "archicadExe": "x"}, "me", True)
                retested = r.test_pull(gh, {}, PULL, AC26, "me", True, retest=True)
        self.assertEqual(run.call_count, 3)  # first, Archicad 27, and the explicit retest
        self.assertEqual(again["state"], "skipped")
        self.assertIn("nothing to test in 9309c21", again["text"])
        self.assertEqual(other["state"], "skipped")  # also nothing scored there, but it ran
        self.assertEqual(retested["state"], "skipped")

    def test_the_memory_keeps_the_newest_commits(self):
        for i in range(r.UNTESTED_KEEP + 5):
            r.remember_untested(f"sha{i}", "26", "why")
        self.assertIsNone(r.remembered_untested("sha0", "26"))
        self.assertEqual(r.remembered_untested(f"sha{r.UNTESTED_KEEP + 4}", "26"), "why")

    def test_a_scored_result_is_still_posted(self):
        rows = [{"check": "c", "step": "s", "what": "w", "ok": False, "detail": "d"}]
        with tempfile.TemporaryDirectory() as tmp:
            gh = self.gh(checks(tmp, None))
            with mock.patch.object(r, "fork_owner", return_value=None), \
                    mock.patch.object(r, "run_installed", return_value=(rows, "2.0.3", "26 GER")):
                result = r.test_pull(gh, {}, PULL, AC26, "me", True)
        self.assertEqual(result["state"], "tested")
        gh.comment.assert_called_once()
        self.assertTrue(gh.comment.call_args[0][1].startswith("tapir-test: AC26 GER FAIL 0/1 "))


if __name__ == "__main__":
    unittest.main()
