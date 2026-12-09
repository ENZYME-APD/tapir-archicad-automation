"""A failure main has too in this Archicad (an open test-blocker issue names the check) does not fail a pull
request whose change only reaches that check; its own checks still have to pass (excuse_known)."""
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import tapir_test_runner as r  # noqa: E402

BASELINE = {"number": 3883, "title": "Classifications of tool defaults: X fails on main in Archicad 28 GER, Archicad 30 GER",
            "body": "<!-- baseline-failure: classifications_of_element_defaults.json -->\nThe check **X** "
                    "(`archicad-addon/Test/checks/classifications_of_element_defaults.json`) fails on `main` itself."}
REVIEWED = {"number": 3914, "title": "Dimension checks fail on main in AC30 GER: witness point texts",
            "body": "Result: AC30 GER, tester T. The same rows fail on main, and the test of PR #3795, whose own check "
                    "`dimensions_text_leader_line_and_3d_placement.json` passes 22 of 22.\n\nFailing rows:\n"
                    "- `dimension_witness_point_texts.json`, \"the texts read back\": 4,00\n"
                    "- `level_dimensions_text_style.json`: the font reads \"Arial Westlich\"\n"}
EVERYWHERE = {"number": 3911, "title": "MEP preference table checks fail without an MEP licence",
              "body": "Adding a table answers an error.\n\n- `mep_preference_tables_branch_rows.json`\n"}
ENGLISH = {"number": 3990, "title": "Zone checks fail on main in Archicad 30 INT", "body": "- `zones.json`: x\n"}


def row(file, ok, what="x", detail="d"):
    return {"check": file.removesuffix(".json"), "step": "s", "what": what, "ok": ok, "file": file, "detail": detail}


class ParseTest(unittest.TestCase):
    def test_the_checks_a_blocker_names(self):
        self.assertEqual(r.blocker_checks(BASELINE), {"classifications_of_element_defaults.json"})
        # a check named in a sentence (one that passes) is not one that fails
        self.assertEqual(r.blocker_checks(REVIEWED), {"dimension_witness_point_texts.json",
                                                      "level_dimensions_text_style.json"})

    def test_the_languages_a_blocker_names(self):
        self.assertEqual(r.blocker_languages(BASELINE), {"GER"})
        self.assertEqual(r.blocker_languages(REVIEWED), {"GER"})
        self.assertEqual(r.blocker_languages(EVERYWHERE), set())

    def test_known_failures_of_this_archicad(self):
        gh = r.GitHub("o/r", "t")
        with mock.patch.object(r.GitHub, "_request", return_value=[BASELINE, REVIEWED, EVERYWHERE, ENGLISH]) as request:
            self.assertEqual(gh.known_failures("30 GER"), {
                "classifications_of_element_defaults.json": 3883, "mep_preference_tables_branch_rows.json": 3911,
                "dimension_witness_point_texts.json": 3914, "level_dimensions_text_style.json": 3914})
            self.assertEqual(gh.known_failures("29 GER"), {"mep_preference_tables_branch_rows.json": 3911})
            self.assertEqual(gh.known_failures("30 INT"), {"mep_preference_tables_branch_rows.json": 3911,
                                                           "zones.json": 3990})
        self.assertEqual(request.call_count, 1)  # read once for the three

    def test_no_answer_excuses_nothing(self):
        gh = r.GitHub("o/r", "t")
        with mock.patch.object(r.GitHub, "_request", side_effect=OSError("offline")):
            self.assertEqual(gh.known_failures("30 GER"), {})


class ExcuseTest(unittest.TestCase):
    KNOWN = {"dimension_witness_point_texts.json": 3914, "mine.json": 3914}

    def test_a_related_check_that_fails_on_main_is_not_counted(self):
        rows = r.excuse_known([row("dimension_witness_point_texts.json", False), row("mine.json", True)],
                              {"mine.json"}, self.KNOWN)
        self.assertEqual([x["ok"] for x in rows], [None, True])
        self.assertEqual(rows[0]["known"], 3914)
        self.assertTrue(rows[0]["detail"].startswith("fails on main too (#3914), not counted: "))
        self.assertTrue(r.report(rows, "30 GER", "2.2.1", "abc1234").startswith("tapir-test: AC30 GER PASS 1/1 "))

    def test_never_its_own_check_the_issue_it_fixes_a_crash_or_a_leftover(self):
        own = r.excuse_known([row("mine.json", False)], {"mine.json"}, self.KNOWN)
        fixed = r.excuse_known([row("dimension_witness_point_texts.json", False)], set(), self.KNOWN, {3914})
        crash = r.excuse_known([row("dimension_witness_point_texts.json", False, "crash")], set(), self.KNOWN)
        scratch = r.excuse_known([row("dimension_witness_point_texts.json", False, "scratch project")], set(), self.KNOWN)
        other = r.excuse_known([row("walls.json", False)], set(), self.KNOWN)
        for rows in (own, fixed, crash, scratch, other):
            self.assertIs(rows[0]["ok"], False)
        self.assertEqual(r.excuse_known([row("walls.json", False)], set(), mock.Mock())[0]["ok"], False)

    def test_the_posted_result_names_what_it_did_not_count(self):
        rows = r.excuse_known([row("dimension_witness_point_texts.json", False), row("dimension_witness_point_texts.json", True),
                               row("mine.json", True)], {"mine.json"}, {"dimension_witness_point_texts.json": 3914})
        body = r.comment_body(rows, "30 GER", "2.2.1", "abc1234")
        self.assertTrue(body.startswith("tapir-test: AC30 GER PASS 2/2 "))
        self.assertIn("2 checks, 2 of 2 rows passed.", body)  # not "1 skipped"
        self.assertIn("`dimension_witness_point_texts.json` (1 row, #3914)", body)
        self.assertIn("- `dimension_witness_point_texts.json`: 1 of 1 rows passed, 1 failing on main too (#3914) not counted", body)


class PullTest(unittest.TestCase):
    def test_a_pull_request_passes_with_its_own_checks_when_only_main_s_failures_fail(self):
        pull = {"number": 7, "title": "t", "body": "", "head": {"sha": "abc1234" + "0" * 33, "ref": "claude/issue-9-x"}}
        gh = mock.Mock()
        gh.already_reported.return_value = False
        gh.check_paths.return_value = ["archicad-addon/Test/checks/mine.json"]
        gh.related.return_value = {"checks": ["dimension_witness_point_texts.json"], "every": False, "why": ""}
        gh.check_files.return_value = [Path("mine.json"), Path("dimension_witness_point_texts.json")]
        gh.known_failures.return_value = {"dimension_witness_point_texts.json": 3914, "mine.json": 3914}
        rows = [row("mine.json", True), row("dimension_witness_point_texts.json", False)]
        with tempfile.TemporaryDirectory() as tmp, \
                mock.patch.object(r, "STATE_DIR", Path(tmp), create=True), \
                mock.patch.object(r, "remembered_untested", return_value=None), \
                mock.patch.object(r, "fork_owner", return_value=None), \
                mock.patch.object(r, "fetch_build", return_value=(Path("b.apx"), "")), \
                mock.patch.object(r, "run_installed", return_value=(rows, "2.2.1", "30 GER")):
            result = r.test_pull(gh, {}, pull, {"version": "30", "archicadExe": "x"}, "me", True)
        gh.known_failures.assert_called_once_with("30 GER")
        self.assertTrue(gh.comment.call_args[0][1].startswith("tapir-test: AC30 GER PASS 1/1 "), result["text"])
        # its own check failing is its own failure, whatever an issue says
        rows = [row("mine.json", False), row("dimension_witness_point_texts.json", False)]
        with mock.patch.object(r, "remembered_untested", return_value=None), \
                mock.patch.object(r, "fork_owner", return_value=None), \
                mock.patch.object(r, "fetch_build", return_value=(Path("b.apx"), "")), \
                mock.patch.object(r, "run_installed", return_value=(rows, "2.2.1", "30 GER")):
            r.test_pull(gh, {}, pull, {"version": "30", "archicadExe": "x"}, "me", True)
        self.assertTrue(gh.comment.call_args[0][1].startswith("tapir-test: AC30 GER FAIL 0/1 "))


class BundleTest(unittest.TestCase):
    def test_a_member_passes_when_only_main_s_failures_fail_in_its_related_checks(self):
        rows = [row("a.json", True), row("shared.json", False), row("b.json", True)]
        owners = {"a.json": {1}, "shared.json": {1, 2}, "b.json": {2}}
        own = {1: {"a.json"}, 2: {"b.json", "shared.json"}}  # shared.json is 2's own check, 1's related one
        known = {"shared.json": 3914}
        judged = r.bundle_results(rows, [1, 2], owners, [], lambda n, rs: r.excuse_known(rs, own[n], known))
        self.assertEqual(sorted(judged), [1])
        self.assertEqual([x["ok"] for x in judged[1]], [True, None])
        self.assertEqual(sorted(r.bundle_results(rows, [1, 2], owners, [])), [])  # as before without it


if __name__ == "__main__":
    unittest.main()
