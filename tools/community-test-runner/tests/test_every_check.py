"""A pull request labelled needs-test with no check of its own (a bot change to the add-on's code that
no check names) is run with every check instead of being skipped: auto-merge waits for its pass (#3649)."""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

AC26 = {"version": "26", "archicadExe": "Archicad.exe"}


def pull(*labels: str) -> dict:
    return {"number": 3197, "title": "t", "head": {"sha": "abcdef1234567", "repo": {"full_name": "o/r"}},
            "labels": [{"name": name} for name in labels]}


class EveryCheckTest(unittest.TestCase):
    def setUp(self):
        self.state = tempfile.TemporaryDirectory()
        self.patch = mock.patch.object(r.host, "state_dir", return_value=Path(self.state.name))
        self.patch.start()

    def tearDown(self):
        self.patch.stop()
        self.state.cleanup()

    def gh(self):
        gh = mock.Mock()
        gh.already_reported.return_value = False
        # none of its own; the whole folder when asked for every check
        gh.check_files.side_effect = lambda number, sha, folder, dest, every=False: [] if not every else []
        return gh

    def test_labelled_without_checks_asks_for_every_check(self):
        gh = self.gh()
        result = r.test_pull(gh, {"repo": "o/r"}, pull("needs-test"), AC26, "me", False)
        self.assertEqual([c.args[4] if len(c.args) > 4 else c.kwargs.get("every", False)
                          for c in gh.check_files.call_args_list], [False, True])
        self.assertEqual(result["state"], "skipped")  # the folder is empty here

    def test_not_labelled_without_checks_is_skipped_as_before(self):
        gh = self.gh()
        result = r.test_pull(gh, {"repo": "o/r"}, pull(), AC26, "me", False)
        self.assertEqual(len(gh.check_files.call_args_list), 1)
        self.assertIn("no check files", result["text"])

    def test_the_label_comes_from_the_configuration(self):
        self.assertTrue(r.runs_every_check({"label": "test-me"}, pull("test-me")))
        self.assertFalse(r.runs_every_check({}, pull("test-me")))
        self.assertTrue(r.runs_every_check({}, pull("needs-test", "needs-try")))


class RowsTest(unittest.TestCase):
    def test_a_labelled_row_without_checks_is_listed_and_says_all(self):
        try:
            import runner_gui
        except ImportError:  # no tkinter here
            self.skipTest("tkinter is not installed")
        self.assertTrue(runner_gui.shown({"checks": 0, "every": True}, every=False))
        self.assertEqual(runner_gui.checks_text({"checks": 0, "every": True}), "all")
        self.assertEqual(runner_gui.checks_text({"checks": 0, "every": True, "try": True}), "all, try")
        self.assertEqual(runner_gui.checks_text({"checks": 2, "every": True}), "2")


if __name__ == "__main__":
    unittest.main()
