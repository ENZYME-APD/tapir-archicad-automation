"""Which checks a pull request is tested with (selection): its own checks, which prove its change, and the
checks of the commands its change reaches (the build check's list, tools/related_checks.py), which find what
it breaks elsewhere. Every check runs only on a new Archicad version, when the list says so, when no check
reaches a change labelled to test, and, for a build without the list, as before: labelled to test with no
check of its own (#3649). Every check runs on main once a day anyway."""
from __future__ import annotations

import io
import json
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

AC26 = {"version": "26", "archicadExe": "Archicad.exe"}
FOLDER = "archicad-addon/Test/checks/"


def pull(*labels: str, ref: str = "claude/issue-1-x") -> dict:
    return {"number": 3197, "title": "t", "head": {"ref": ref, "sha": "abcdef1234567", "repo": {"full_name": "o/r"}},
            "labels": [{"name": name} for name in labels]}


def gh_with(own=(), related=None):
    gh = mock.Mock()
    gh.already_reported.return_value = False
    gh.check_paths.return_value = [FOLDER + n for n in own]
    gh.related.return_value = related
    gh.check_files.return_value = []
    return gh


class SelectionTest(unittest.TestCase):
    def test_own_and_related_checks_not_every_check(self):
        gh = gh_with(["a.json"], {"checks": ["a.json", "b.json", "c.json"], "every": False, "why": ""})
        chosen = r.selection(gh, {}, pull("needs-test"), FOLDER)
        self.assertEqual((chosen["own"], chosen["related"], chosen["every"]), ([FOLDER + "a.json"], ["b.json", "c.json"], False))

    def test_related_checks_alone_test_a_change_without_a_check_of_its_own(self):
        gh = gh_with([], {"checks": ["b.json"], "every": False, "why": ""})
        chosen = r.selection(gh, {}, pull("needs-test"), FOLDER)
        self.assertEqual((chosen["related"], chosen["every"]), (["b.json"], False))

    def test_a_new_archicad_version_runs_every_check(self):
        gh = gh_with(["a.json"], {"checks": ["a.json"], "every": False, "why": ""})
        chosen = r.selection(gh, {}, pull("needs-test", ref="claude/devkit-30-3000"), FOLDER)
        self.assertTrue(chosen["every"])
        gh.related.assert_not_called()

    def test_the_list_can_ask_for_every_check(self):
        gh = gh_with(["a.json"], {"checks": [], "every": True, "why": "a change to how the add-on is built"})
        chosen = r.selection(gh, {}, pull(), FOLDER)
        self.assertEqual((chosen["every"], chosen["why"]), (True, "a change to how the add-on is built"))

    def test_labelled_and_reached_by_no_check_runs_every_check(self):
        chosen = r.selection(gh_with([], {"checks": [], "every": False, "why": ""}), {}, pull("needs-test"), FOLDER)
        self.assertTrue(chosen["every"])
        chosen = r.selection(gh_with([], {"checks": [], "every": False, "why": ""}), {}, pull(), FOLDER)
        self.assertFalse(chosen["every"])

    def test_a_build_without_the_list_works_as_before(self):
        self.assertTrue(r.selection(gh_with([], None), {}, pull("needs-test"), FOLDER)["every"])
        self.assertFalse(r.selection(gh_with(["a.json"], None), {}, pull("needs-test"), FOLDER)["every"])
        self.assertFalse(r.selection(gh_with([], None), {}, pull(), FOLDER)["every"])
        failing = gh_with(["a.json"])
        failing.related.side_effect = OSError("refused")
        self.assertEqual(r.selection(failing, {}, pull("needs-test"), FOLDER)["related"], [])

    def test_the_label_comes_from_the_configuration(self):
        self.assertTrue(r.runs_every_check({"label": "test-me"}, pull("test-me")))
        self.assertFalse(r.runs_every_check({}, pull("test-me")))
        self.assertTrue(r.runs_every_check({}, pull("needs-test", "needs-try")))


class ParseRelatedTest(unittest.TestCase):
    def test_only_plain_check_file_names_are_taken(self):
        self.assertEqual(r.parse_related({"checks": ["a_b.json"], "every": False, "why": ""}),
                         {"checks": ["a_b.json"], "every": False, "why": ""})
        self.assertIsNone(r.parse_related({"checks": ["../secret.json"]}))
        self.assertIsNone(r.parse_related({"checks": ["a/b.json"]}))
        self.assertIsNone(r.parse_related({"checks": "a.json"}))
        self.assertIsNone(r.parse_related([]))
        self.assertEqual(r.parse_related({"every": "yes"})["every"], False)

    def test_the_list_is_read_from_the_build_runs_artifact(self):
        data = io.BytesIO()
        with zipfile.ZipFile(data, "w") as zf:
            zf.writestr("related-checks.json", json.dumps({"checks": ["b.json"], "every": False, "why": ""}))
        gh = r.GitHub("o/r", "t")
        answers = {"actions/runs/7/artifacts": {"artifacts": [
            {"name": "Tapir Add-On AC29 Win", "expired": False, "archive_download_url": "x"},
            {"name": r.RELATED_ARTIFACT, "expired": False, "archive_download_url": "related"}]}}
        with mock.patch.object(gh, "build_run", return_value={"id": 7}), \
                mock.patch.object(gh, "_request", side_effect=lambda url, *a, raw=False: data.getvalue() if raw else answers[url]):
            self.assertEqual(gh.related("abc")["checks"], ["b.json"])
        with mock.patch.object(gh, "build_run", return_value=None):
            self.assertIsNone(gh.related("abc"))


class TestPullTest(unittest.TestCase):
    def setUp(self):
        self.state = tempfile.TemporaryDirectory()
        self.patch = mock.patch.object(r.host, "state_dir", return_value=Path(self.state.name))
        self.patch.start()

    def tearDown(self):
        self.patch.stop()
        self.state.cleanup()

    def every_and_names(self, gh):
        call = gh.check_files.call_args
        return call.args[4], call.args[5]

    def test_own_and_related_checks_are_fetched(self):
        gh = gh_with(["a.json"], {"checks": ["a.json", "b.json"], "every": False, "why": ""})
        r.test_pull(gh, {"repo": "o/r"}, pull("needs-test"), AC26, "me", False)
        self.assertEqual(self.every_and_names(gh), (False, ["b.json"]))

    def test_labelled_without_checks_and_without_the_list_asks_for_every_check(self):
        gh = gh_with([], None)
        result = r.test_pull(gh, {"repo": "o/r"}, pull("needs-test"), AC26, "me", False)
        self.assertEqual(self.every_and_names(gh), (True, []))
        self.assertEqual(result["state"], "skipped")  # the folder is empty here

    def test_not_labelled_without_checks_is_skipped_as_before(self):
        gh = gh_with([], None)
        result = r.test_pull(gh, {"repo": "o/r"}, pull(), AC26, "me", False)
        self.assertEqual(self.every_and_names(gh), (False, []))
        self.assertIn("no check files", result["text"])


class CheckFilesTest(unittest.TestCase):
    def test_a_related_check_that_is_not_there_is_left_out(self):
        import base64
        import urllib.error
        gh = r.GitHub("o/r", "t")

        def answer(url, *a, raw=False):
            if "gone.json" in url:
                raise urllib.error.HTTPError(url, 404, "Not Found", {}, None)
            return {"content": base64.b64encode(b"{}").decode()}
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(gh, "check_paths", return_value=[FOLDER + "a.json"]), \
                mock.patch.object(gh, "_request", side_effect=answer):
            found = gh.check_files(1, "abc", FOLDER, Path(tmp), False, ["a.json", "b.json", "gone.json"])
            self.assertEqual([p.name for p in found], ["a.json", "b.json"])


class RowsTest(unittest.TestCase):
    def test_the_checks_column_says_own_related_or_all(self):
        try:
            import runner_gui
        except ImportError:  # no tkinter here
            self.skipTest("tkinter is not installed")
        self.assertTrue(runner_gui.shown({"checks": 0, "every": True}, every=False))
        self.assertTrue(runner_gui.shown({"checks": 0, "related": 3}, every=False))
        self.assertFalse(runner_gui.shown({"checks": 0, "related": 0}, every=False))
        self.assertEqual(runner_gui.checks_text({"checks": 0, "every": True}), "all")
        self.assertEqual(runner_gui.checks_text({"checks": 0, "every": True, "try": True}), "all, try")
        self.assertEqual(runner_gui.checks_text({"checks": 2, "related": 7}), "2 + 7 related")
        self.assertEqual(runner_gui.checks_text({"checks": 2, "related": 0}), "2")


if __name__ == "__main__":
    unittest.main()
