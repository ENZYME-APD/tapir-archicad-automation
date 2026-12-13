"""A fix of an open test-blocker issue is tested on the Archicad versions the issue fails on, and only there:
plan_versions leaves the others out, and the combined build posts no result for it from another version, as
auto_merge.sh merges such a fix on its first trusted pass on one of those versions."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402
import test_bundle as tb  # noqa: E402
from test_place import planned  # noqa: E402

A, B, W, AC30, CFG, row = tb.A, tb.B, tb.W, tb.AC30, tb.CFG, tb.row


class FailingVersionsTest(unittest.TestCase):
    def test_the_title_names_them(self):
        self.assertEqual(r.failing_versions({"title": "x fails on main in Archicad 28 GER, Archicad 30 GER"}), {"28", "30"})
        self.assertEqual(r.failing_versions({"title": "DeleteMEPPreferenceTableRows fails (AC30 GER)"}), {"30"})
        self.assertEqual(r.failing_versions({"title": "AC29: a check leaves a locked wall"}), {"29"})

    def test_a_cut_title_leaves_it_to_the_first_line_of_text_of_the_body(self):
        issue = {"title": "A long check name fails on main in Ar",
                 "body": "<!-- baseline-failure: a.json -->\n\nThe check **A** fails on `main` itself in Archicad 30 GER: "
                         "the results say so.\n\nIt passes in Archicad 29 GER, so what differs is the version."}
        self.assertEqual(r.failing_versions(issue), {"30"})
        issue = {"title": "Text label checks fail", "body": "Result: `tapir-test: AC29 GER FAIL 1/2 build abc`, by x."}
        self.assertEqual(r.failing_versions(issue), {"29"})

    def test_numbers_that_are_no_archicad_version_do_not_count(self):
        self.assertEqual(r.failing_versions({"title": "3d_window_settings.json fails (#3831)", "body": None}), set())


class FixedIssuesTest(unittest.TestCase):
    def test_the_body_and_the_bots_branch(self):
        pull = {"body": "Part 1 of 2 of #3887", "head": {"ref": "claude/issue-3887-label-frame"}}
        self.assertEqual(r.fixed_issues(pull), {3887})
        self.assertTrue(r.fixes_blocker(pull, {3887: {"29"}}))
        self.assertEqual(r.fixed_issues({"body": "Fixes #5", "head": {"ref": "fix/x"}}), {5})

    def test_the_versions_of_the_blockers_it_fixes(self):
        blockers = {7: {"30"}, 8: {"28", "30"}, 9: set()}
        self.assertEqual(r.blocker_versions({"body": "Fixes #7"}, blockers), {"30"})
        self.assertEqual(r.blocker_versions({"body": "Fixes #7, fixes #8"}, blockers), {"28", "30"})
        self.assertIsNone(r.blocker_versions({"body": "Fixes #9"}, blockers))  # names no version: every version
        self.assertIsNone(r.blocker_versions({"body": "Fixes #6"}, blockers))  # no blocker
        self.assertIsNone(r.blocker_versions({"body": "Fixes #7"}, {7}))  # versions unknown


class PlanTest(unittest.TestCase):
    SOURCE = ["archicad-addon/Sources/ElementCommands.cpp", "archicad-addon/Test/checks/c.json"]
    CHECK = ["archicad-addon/Test/checks/c.json"]

    def test_a_blocker_fix_is_tested_where_the_blocker_fails(self):
        versions, why = planned(self.SOURCE, [None], body="Fixes #7", blockers={7: {"30"}})
        self.assertEqual(versions, ["30"])
        self.assertIn("fixes a test blocker that fails in AC30", why)
        self.assertEqual(planned(self.CHECK, [None], body="Fixes #7", blockers={7: {"28", "30"}})[0], ["30", "28"])
        # from its branch alone
        self.assertEqual(planned(self.SOURCE, [None], ref="claude/issue-7-x", blockers={7: {"28"}})[0], ["28"])

    def test_a_tester_without_that_version_does_not_test_it(self):
        self.assertEqual(planned(self.SOURCE, [None], body="Fixes #7", blockers={7: {"29"}})[0], [])

    def test_its_test_on_line_comes_first(self):
        self.assertEqual(planned(self.SOURCE, [None], body="Fixes #7\n\nTest on: AC26", blockers={7: {"30"}})[0], ["26"])

    def test_a_blocker_that_names_no_version_keeps_every_version(self):
        self.assertEqual(planned(self.CHECK, [None], body="Fixes #7", blockers={7: set()})[0], ["30", "28", "26"])


class BundleTest(tb.StateDir):
    def gh(self):
        gh = tb.TestBundleTest.gh(self)
        fix = dict(tb.member(1, A), body="Fixes #1")  # member 1 fixes blocker 1
        gh.pulls_to_test.return_value = [fix, tb.member(2, B), tb.member(3, W)]
        return gh

    def run_bundle(self, gh, rows, blockers):
        gh.check_files.return_value = [Path(f) for f in ("a.json", "b.json", "main.json")]
        with mock.patch.object(r, "bundle_vouched", return_value=True), \
                mock.patch.object(r, "fetch_build", return_value=(Path("b.apx"), "")), \
                mock.patch.object(r, "run_installed", return_value=(rows, "2.2.2", "30 GER")):
            result = r.test_bundle(gh, CFG, tb.bundle_pull(), r.bundle_manifest(CFG, tb.bundle_pull()), AC30, "me", True,
                                   blockers=blockers)
        return result, {c.args[0]: c.args[1] for c in gh.comment.call_args_list}

    def test_a_member_that_fixes_a_blocker_of_another_version_gets_no_result_from_this_one(self):
        rows = [row("a.json", True), row("b.json", True), row("main.json", True)]
        # blocker 1 fails in AC29 only
        result, posted = self.run_bundle(self.gh(), rows, {1: {"29"}})
        self.assertEqual(sorted(posted), [2, 3, 9])
        self.assertIn("passed for #2, #3", result["text"])
        # where the blocker fails, it gets its result
        _, posted = self.run_bundle(self.gh(), rows, {1: {"30"}})
        self.assertEqual(sorted(posted), [1, 2, 3, 9])


if __name__ == "__main__":
    unittest.main()
