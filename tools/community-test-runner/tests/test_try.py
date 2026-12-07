"""Tests for trying a change by hand ('try', 'Try selected by hand'): the steps read from the pull request,
the posted line, which Archicad is chosen, and the load, wait, restore cycle. No Archicad needed."""
from __future__ import annotations

import re
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))
import tapir_test_runner as r  # noqa: E402
from test_runner import FakeArchicad  # noqa: E402

# the regular expression of .github/workflows/archicad_test_status.yml, which sets the commit status
STATUS_LINE = re.compile(r"^tapir-test: AC([0-9]{2}) ([A-Za-z_-]{2,8} )?(PASS|FAIL) ([0-9]+)/([0-9]+) build ([0-9a-f]{7,40}) ")

BODY = """The dialog asks only for an optional name.

## The dialog

- one field

## Try it in Archicad

<!-- for testers -->
1. *Tapir > Share a Script...* on any script.
2. The dialog shows one field, *Credit me as (optional)*.

### Without a service

It opens the website.

## After merging

Deploy.
"""


class StepsTest(unittest.TestCase):
    def test_the_try_section_with_its_subsections_up_to_the_next_heading(self):
        steps = r.try_steps(BODY)
        self.assertTrue(steps.startswith("1. *Tapir > Share a Script...*"))
        self.assertIn("### Without a service", steps)
        self.assertNotIn("Deploy", steps)
        self.assertNotIn("for testers", steps)  # comments are left out

    def test_other_headings_people_write(self):
        for heading in ("### How to test", "## Testing it in Archicad", "## Test by hand", "## Try it", "#### To try"):
            with self.subTest(heading=heading):
                self.assertEqual(r.try_steps(f"intro\r\n{heading}\r\nopen the palette\r\n# Next\r\nno"), "open the palette")

    def test_no_section_or_an_empty_one_gives_nothing(self):
        self.assertEqual(r.try_steps("## Not checked here\n\nthe dialog needs a test"), "")
        self.assertEqual(r.try_steps("## Try it\n\n## Next\nx"), "")
        self.assertEqual(r.try_steps(None), "")

    def test_a_word_inside_another_word_is_no_heading(self):
        self.assertEqual(r.try_steps("## Registry\nnot this"), "")


class CommentTest(unittest.TestCase):
    def test_the_first_line_names_the_verdict_and_sets_no_commit_status(self):
        body = r.try_comment(True, "29 INT", "1.7.1", "1a2b3c4d5e6f", "Shared with my name, got the issue link.", "tester")
        first = body.splitlines()[0]
        self.assertEqual(first, "tapir-try: AC29 INT WORKS build 1a2b3c4 tapir 1.7.1")
        self.assertIsNone(STATUS_LINE.match(first))
        self.assertIn("@tester tried", body)
        self.assertIn("> Shared with my name", body)
        self.assertIn("tried the change by hand", body.splitlines()[-1])

    def test_a_problem_quotes_every_line_and_is_cut_to_the_limit(self):
        body = r.try_comment(False, "28 GER", "1.7.1", "abcdef0", "first\n\nthird" + "x" * 9000)
        self.assertIn(" PROBLEM build abcdef0 ", body.splitlines()[0])
        self.assertIn("> first\n>\n> third", body)
        self.assertLess(len(body), r.TRY_NOTE_LIMIT + 1000)

    def test_the_last_column_tells_a_try_from_a_check(self):
        self.assertEqual(r.last_result("tapir-try: AC29 INT WORKS build 1a2b3c4 tapir 1.7.1\n\nx"),
                         "tried AC29 INT WORKS build 1a2b3c4 tapir 1.7.1")
        self.assertEqual(r.last_result("tapir-test: AC28 GER PASS 2/2 build 1a2b3c4 tapir 1.7.1"),
                         "AC28 GER PASS 2/2 build 1a2b3c4 tapir 1.7.1")

    def test_a_result_for_an_earlier_commit_says_so(self):
        try_line = "tapir-try: AC29 INT WORKS build 1a2b3c4 tapir 1.7.1"
        self.assertEqual(r.last_result(try_line, "1a2b3c4d5e6f"), "tried AC29 INT WORKS build 1a2b3c4 tapir 1.7.1")
        self.assertEqual(r.last_result(try_line, "9f8e7d6c5b4a"),
                         "tried AC29 INT WORKS build 1a2b3c4 tapir 1.7.1 (older commit)")
        self.assertEqual(r.last_result("tapir-test: AC28 GER FAIL 1/2 build 1a2b3c4 tapir 1.7.1", "9f8e7d6"),
                         "AC28 GER FAIL 1/2 build 1a2b3c4 tapir 1.7.1 (older commit)")
        self.assertEqual(r.result_sha("tapir-test: AC28 PASS 2/2 build 1a2b3c4d5e6f tapir 1.7.1"), "1a2b3c4")
        self.assertEqual(r.result_sha("a comment without a build"), "")

    def test_a_new_commit_after_a_try_or_a_test_is_due_again(self):
        tried = r.try_comment(True, "29", "1.7.1", "1a2b3c4", "")
        tested = "tapir-test: AC28 GER PASS 2/2 build 1a2b3c4 tapir 1.7.1"
        new_head, old_head = "9f8e7d6c5b4a", "1a2b3c4d5e6f"
        self.assertEqual(r.again_text([tried], new_head, to_test=False, to_try=True),
                         "try again: new commit since the last try")
        self.assertEqual(r.again_text([tested], new_head, to_test=True, to_try=False),
                         "test again: new commit since the last test")
        self.assertEqual(r.again_text([tried, tested], new_head, to_test=True, to_try=True),
                         "try again: new commit since the last try; test again: new commit since the last test")
        # the head has a result of its own, nothing was done before, or it is no longer marked: nothing is due
        self.assertEqual(r.again_text([tried, r.try_comment(False, "30", "1.7.1", new_head, "x")], new_head,
                                      to_test=False, to_try=True), "")
        self.assertEqual(r.again_text([tried, tested], old_head, to_test=True, to_try=True), "")
        self.assertEqual(r.again_text([], new_head, to_test=True, to_try=True), "")
        self.assertEqual(r.again_text([tried, tested], new_head, to_test=False, to_try=False), "")
        # a test does not stand in for a try, nor a try for a test
        self.assertEqual(r.again_text([tested], new_head, to_test=False, to_try=True), "")

    def test_the_newest_results_of_a_long_thread_are_read(self):
        # GitHub answers 100 comments a page, oldest first: the results of a long pull request are on later pages
        gh = r.GitHub("o/r", "t")
        chatter = [{"user": {"login": "x"}, "body": "a comment"}] * 100
        newest = {"user": {"login": "me"}, "body": "tapir-test: AC29 INT PASS 2/2 build 9f8e7d6 tapir 2.2.1"}
        pages = {1: chatter, 2: chatter, 3: [newest]}
        asked = []

        def request(url, *_a, **_k):
            asked.append(url)
            return pages[int(url.rsplit("page=", 1)[1])]
        with mock.patch.object(gh, "_request", side_effect=request):
            self.assertEqual(gh.reports(7), [newest])
            self.assertTrue(gh.already_reported(7, "9f8e7d6c5b4a", "29", "me"))
        self.assertEqual(asked[:3], [f"issues/7/comments?per_page=100&page={n}" for n in (1, 2, 3)])

    def test_a_try_does_not_count_as_a_check_already_reported(self):
        gh = r.GitHub("o/r", "t")
        comment = {"user": {"login": "me"}, "body": r.try_comment(True, "29", "1.7.1", "1a2b3c4", "")}
        with mock.patch.object(gh, "_request", return_value=[comment]):
            self.assertEqual(len(gh.reports(1)), 1)
            self.assertFalse(gh.already_reported(1, "1a2b3c4", "29", "me"))


class VersionTest(unittest.TestCase):
    cfg = {"archicads": [{"version": 27}, {"version": 29}, {"version": 28}]}

    def test_the_newest_of_mine_that_was_built(self):
        self.assertEqual(r.try_version(self.cfg, ["25", "28", "30"])["version"], 28)

    def test_the_one_asked_for(self):
        self.assertEqual(r.try_version(self.cfg, [], "27")["version"], 27)

    def test_none_built_says_what_was(self):
        with self.assertRaisesRegex(RuntimeError, "AC27, AC29, AC28.*built: AC30"):
            r.try_version(self.cfg, ["30"])


class InstalledTest(unittest.TestCase):
    """try_installed starts Archicad where the tester sees it, waits as long as it runs and puts the add-on back."""

    def run_try(self, ac: dict, alive_polls: int):
        install = mock.Mock()
        install.own_version.return_value = "1.7.0"
        polls = iter([{9}] * alive_polls + [set()] * 10)
        install.started.side_effect = lambda: next(polls)
        install.start.return_value = FakeArchicad(version="1.7.1", archicad=29)
        seen: list = []
        with mock.patch.object(r, "Installation", return_value=install) as made, \
                mock.patch.object(r, "crash_reporters", return_value=set()), \
                mock.patch.object(r, "crash_reporter_running", return_value=False), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "wait_for", return_value=True):
            found = r.try_installed(ac, Path("build.apx"), on_ready=lambda label, version: seen.append((label, version)))
        return found, install, made, seen

    def test_waits_until_archicad_closes_then_restores(self):
        found, install, made, seen = self.run_try({"version": "29", "archicadExe": "AC.exe", "hidden": True}, 3)
        self.assertEqual(found, {"label": "29 GER", "version": "1.7.1", "crashed": False})
        self.assertEqual(seen, [("29 GER", "1.7.1")])
        self.assertFalse(made.call_args[0][0]["hidden"])  # never on the runner's own desktop
        install.install.assert_called_once()
        install.restore.assert_called_once()
        install.close_now.assert_not_called()

    def test_stop_now_closes_archicad_and_restores(self):
        install = mock.Mock()
        install.started.return_value = {9}
        install.start.return_value = FakeArchicad()
        install.close_now.return_value = "Archicad quit"
        control = r.Control()
        with mock.patch.object(r, "Installation", return_value=install), \
                mock.patch.object(r, "crash_reporters", return_value=set()), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "wait_for", side_effect=r.Stopped()):
            with self.assertRaisesRegex(r.Stopped, "Archicad quit"):
                r.try_installed({"version": "28", "archicadExe": "AC.exe"}, Path("b.apx"), control)
        install.restore.assert_called_once()


class PullTest(unittest.TestCase):
    pull = {"number": 3373, "title": "Share", "head": {"sha": "0d36b57abc", "repo": {"full_name": "someone/fork"}},
            "body": BODY}

    def test_an_untrusted_fork_is_not_tried(self):
        result = r.try_pull(mock.Mock(), {"repo": "o/r"}, self.pull, {"version": "29", "archicadExe": "x"})
        self.assertEqual(result["state"], "skipped")
        self.assertIn("trustedForks", result["text"])

    def test_the_console_asks_and_prints_instead_of_posting(self):
        gh = mock.Mock()
        gh.pull.return_value = dict(self.pull, head={"sha": "0d36b57abc", "repo": {"full_name": "o/r"}})
        gh.built_versions.return_value = ["29"]
        gh.login.return_value = "tester"
        gh.build_artifact.return_value = Path("b.apx")
        said: list[str] = []
        answers = iter(["y", "the field is there"])
        with tempfile.TemporaryDirectory() as tmp, \
                mock.patch.object(r, "GitHub", return_value=gh), mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r, "restore_all"), mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "try_installed", return_value={"label": "29 INT", "version": "1.7.1", "crashed": False}), \
                mock.patch.object(r.host, "state_dir", return_value=Path(tmp)):
            code = r.try_command({"repo": "o/r", "archicads": [{"version": 29, "archicadExe": "x"}]}, 3373, None, False,
                                 ask=lambda _q: next(answers), say=said.append)
        self.assertEqual(code, 0)
        self.assertTrue(any("Tapir > Share a Script" in s for s in said))
        self.assertIn("tapir-try: AC29 INT WORKS build 0d36b57 tapir 1.7.1", said[-1])
        self.assertIn("> the field is there", said[-1])
        gh.comment.assert_not_called()

    def test_enter_posts_nothing(self):
        gh = mock.Mock()
        gh.pull.return_value = dict(self.pull, head={"sha": "0d36b57abc", "repo": {"full_name": "o/r"}})
        gh.built_versions.return_value = ["29"]
        gh.build_artifact.return_value = Path("b.apx")
        with mock.patch.object(r, "GitHub", return_value=gh), mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r, "restore_all"), mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "try_installed", return_value={"label": "29 INT", "version": "1.7.1", "crashed": True}):
            said: list[str] = []
            r.try_command({"repo": "o/r", "archicads": [{"version": 29, "archicadExe": "x"}]}, 3373, None, True,
                          ask=lambda _q: "", say=said.append)
        self.assertIn("crash report", " ".join(said))
        self.assertEqual(said[-1], "Nothing posted.")
        gh.comment.assert_not_called()


class GuiTest(unittest.TestCase):
    def test_a_change_to_try_is_listed_without_checks(self):
        try:
            import runner_gui
        except ImportError:  # no tkinter here
            self.skipTest("tkinter is not installed")
        self.assertTrue(runner_gui.shown({"checks": 0, "try": True}, every=False))
        self.assertEqual(runner_gui.checks_text({"checks": 0, "try": True}), "try")
        self.assertEqual(runner_gui.checks_text({"checks": 2, "try": True}), "2, try")
        self.assertEqual(runner_gui.checks_text({"checks": 0, "try": False}), "0")

    def test_the_last_column_starts_with_what_is_due_again(self):
        try:
            import runner_gui
        except ImportError:  # no tkinter here
            self.skipTest("tkinter is not installed")
        last = ["tried AC29 INT WORKS build 1a2b3c4 tapir 1.7.1 (older commit)"]
        self.assertEqual(runner_gui.last_text({"last": last, "again": "try again: new commit since the last try"}),
                         "try again: new commit since the last try; " + last[0])
        self.assertEqual(runner_gui.last_text({"last": last, "again": ""}), last[0])
        self.assertEqual(runner_gui.last_text({"last": [], "again": ""}), "-")


if __name__ == "__main__":
    unittest.main()
