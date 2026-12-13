"""What a posted result may hold (#3812): GitHub.comment(), the one way out to GitHub, writes the user's
home folder as ~ and the user name in other paths as <user>, and posts nothing that holds an entry of the
tester's own "neverPost" list; the result then stays in the runner's report and window."""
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
import test_bundle as tb  # noqa: E402

AC30, CFG, STATUS_LINE, row = tb.AC30, tb.CFG, tb.STATUS_LINE, tb.row

FIRST = "tapir-test: AC30 GER PASS 2/2 build abcdef1 tapir 2.2.2"
PULL = {"number": 41, "title": "t", "head": {"sha": "e" * 40, "repo": {"full_name": "o/r"}}}


class PersonalPathsTest(unittest.TestCase):
    def scrub(self, rest, home="C:\\Users\\Jane.Doe", user="Jane.Doe"):
        return r.without_personal_paths(FIRST + "\n" + rest, home, user).split("\n", 1)[1]

    def test_the_home_folder_becomes_a_tilde_however_it_is_written(self):
        self.assertEqual(self.scrub("C:\\Users\\Jane.Doe\\AppData\\Local\\Temp\\x.pln"), "~\\AppData\\Local\\Temp\\x.pln")
        self.assertEqual(self.scrub("c:/users/jane.doe/Documents"), "~/Documents")
        # a detail is a JSON string: its backslashes are doubled
        detail = json.dumps({"path": "C:\\Users\\Jane.Doe\\AppData\\Local\\Temp"})
        self.assertEqual(self.scrub(detail), '{"path": "~\\\\AppData\\\\Local\\\\Temp"}')
        self.assertEqual(self.scrub("`/Users/jane/Library/x`", home="/Users/jane", user="jane"), "`~/Library/x`")
        self.assertEqual(self.scrub("C:\\Users\\Jane.Doe"), "~")

    def test_a_longer_folder_that_starts_like_the_home_folder_stays(self):
        self.assertEqual(self.scrub("C:\\Users\\Jane.Doe2\\x", user="nobody"), "C:\\Users\\Jane.Doe2\\x")

    def test_the_user_name_goes_only_where_it_is_a_folder_of_a_path(self):
        self.assertEqual(self.scrub("D:\\Work\\Jane.Doe\\p.pln and /mnt/jane.doe/x"),
                         "D:\\Work\\<user>\\p.pln and /mnt/<user>/x")
        # a user named "test" or "pass" does not change the words of a report
        text = "the test passed; | test | pass |"
        self.assertEqual(self.scrub(text, home="/home/test", user="test"), text)
        self.assertEqual(self.scrub("/srv/test/x", home="/home/test", user="test"), "/srv/<user>/x")

    def test_the_first_line_is_left_as_it_is(self):
        body = r.without_personal_paths(FIRST + "\nx", "/home/tapir", "tapir")
        self.assertTrue(body.startswith(FIRST + "\n"))
        self.assertIsNotNone(STATUS_LINE.match(body))

    def test_a_bare_drive_or_root_is_no_home_folder(self):
        self.assertEqual(self.scrub("C:\\x and /x", home="C:\\", user="nobody"), "C:\\x and /x")
        self.assertEqual(self.scrub("/etc/x", home="/", user="nobody"), "/etc/x")


class NeverPostTest(unittest.TestCase):
    def test_entries_are_regular_expressions_matched_case_insensitively(self):
        self.assertEqual(r.never_post_entry("Made at ACME Architects", ["acme"]), "acme")
        self.assertEqual(r.never_post_entry("layer WS-0042", [r"ws-\d{4}"]), r"ws-\d{4}")
        self.assertIsNone(r.never_post_entry("nothing here", ["acme", r"ws-\d+"]))

    def test_an_entry_that_is_no_valid_expression_is_matched_as_plain_text(self):
        self.assertEqual(r.never_post_entry("office (Vienna", ["(Vienna"]), "(Vienna")

    def test_an_empty_list_a_single_word_and_blank_entries(self):
        self.assertIsNone(r.never_post_entry("acme", None))
        self.assertIsNone(r.never_post_entry("acme", []))
        self.assertIsNone(r.never_post_entry("acme", ["", "  ", 3]))
        self.assertEqual(r.never_post_entry("ACME", "acme"), "acme")


class CommentTest(unittest.TestCase):
    def setUp(self):
        self.home = mock.patch.object(r.Path, "home", return_value=Path("/home/jane"))
        self.home.start()
        self.addCleanup(self.home.stop)

    def test_every_comment_loses_the_home_folder(self):
        gh = r.GitHub("o/r", "t")
        with mock.patch.object(gh, "_request") as request:
            gh.comment(7, FIRST + "\n- detail: /home/jane/tmp/a.pln")
        request.assert_called_once_with("issues/7/comments", {"body": FIRST + "\n- detail: ~/tmp/a.pln"})

    def test_a_body_with_a_never_post_entry_is_not_posted_and_the_error_names_the_entry(self):
        gh = r.GitHub("o/r", "t", ["acme"])
        with mock.patch.object(gh, "_request") as request, self.assertRaises(r.NotPosted) as raised:
            gh.comment(7, FIRST + "\n- layer: ACME walls")
        request.assert_not_called()
        self.assertEqual((raised.exception.number, raised.exception.entry), (7, "acme"))
        self.assertIn('"acme" of your neverPost list', str(raised.exception))
        self.assertIsInstance(raised.exception, RuntimeError)  # the console and the window show it as an error

    def test_the_entry_is_matched_after_the_paths_are_taken_out(self):
        # the user's own folder name in the list does not stop every result that had a temp folder in it
        gh = r.GitHub("o/r", "t", ["jane"])
        with mock.patch.object(gh, "_request") as request:
            gh.comment(7, FIRST + "\n- detail: /home/jane/tmp")
        request.assert_called_once()

    def test_the_configuration_has_an_empty_list_by_default(self):
        self.assertEqual(r.DEFAULTS["neverPost"], [])


class TestPullTest(tb.StateDir):
    def run_pull(self, gh):
        gh.already_reported.return_value = False
        gh.check_files.return_value = [Path("a.json")]
        with mock.patch.object(r, "fork_owner", return_value=None), \
                mock.patch.object(r, "selection", return_value={"every": False, "related": [], "own": []}), \
                mock.patch.object(r, "newer_archicad_needed", return_value=None), \
                mock.patch.object(r, "fetch_build", return_value=(Path("b.apx"), "")), \
                mock.patch.object(r, "run_installed", return_value=([row("a.json", True)], "2.2.2", "30 GER")) as run:
            return r.test_pull(gh, {}, PULL, AC30, "me", True), run

    def test_a_refused_result_is_kept_here_and_not_tested_again_at_every_poll(self):
        gh = mock.Mock()
        gh.comment.side_effect = r.NotPosted(41, "acme")
        result, run = self.run_pull(gh)
        self.assertEqual(result["state"], "tested")
        self.assertIn('not posted on #41: it holds "acme"', result["text"])
        self.assertIn("a.json", result["body"])  # the report keeps the result
        again, run = self.run_pull(gh)
        run.assert_not_called()
        self.assertEqual(again["state"], "skipped")

    def test_a_posted_result_says_nothing_more(self):
        gh = mock.Mock()
        result, _ = self.run_pull(gh)
        gh.comment.assert_called_once()
        self.assertNotIn("not posted", result["text"])


class BundleTest(tb.StateDir):
    gh, run_bundle = tb.TestBundleTest.gh, tb.TestBundleTest.run_bundle

    def test_a_member_whose_result_is_refused_has_no_result_from_the_combined_build(self):
        gh = self.gh()
        refuse = {1}

        def comment(number, body):
            if number in refuse:
                raise r.NotPosted(number, "acme")
        gh.comment.side_effect = comment
        result, run, tried = self.run_bundle(gh, [row("a.json", True), row("b.json", True), row("main.json", True)])
        self.assertEqual(sorted(tried), [1, 2, 3, 9])
        self.assertIn("passed for #2, #3", result["text"])  # 1 is tested alone
        self.assertIn('not posted on #1: it holds "acme"', result["text"])


class BaselineTest(tb.StateDir):
    def test_a_refused_result_of_main_is_kept_here(self):
        gh = mock.Mock()
        gh.baseline_issue.return_value = {"number": 3759, "title": "main"}
        gh.main_build.return_value = {"head_sha": "f" * 40, "id": 1}
        gh.reports.return_value = []
        gh.check_files.return_value = [Path("a.json")]
        gh.comment.side_effect = r.NotPosted(3759, "acme")
        with mock.patch.object(r, "run_installed", return_value=([row("a.json", True)], "2.2.2", "30 GER")):
            result = r.test_baseline(gh, CFG, AC30, "me", True)
        self.assertEqual(result["state"], "tested")
        self.assertIn("not posted on #3759", result["text"])
        self.assertTrue(r.remembered_untested("f" * 40, "30"))


if __name__ == "__main__":
    unittest.main()
