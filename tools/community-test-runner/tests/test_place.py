"""Tests for where a result stands in its pass ("2 of 5 versions" on its first line): a pass tests one
Archicad version after the other, and auto-merge merges a head once a trusted tester's last version is in,
instead of waiting BOT_TEST_SETTLE_MINUTES after the first (archicad_test_status.yml, auto_merge.sh)."""
from __future__ import annotations

import json
import re
import sys
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

ROWS = [{"check": "c", "step": "s", "what": "w", "ok": True, "detail": "d", "file": "c.json"}]
WORKFLOW = HERE.parents[2] / ".github" / "workflows" / "archicad_test_status.yml"


def workflow_pattern(name: str) -> re.Pattern:
    """A bash regular expression of archicad_test_status.yml (re='...' or place_re='...')."""
    found = re.search(rf"^\s*{name}='([^']+)'", WORKFLOW.read_text(encoding="utf-8"), re.M)
    assert found, f"{name}= is no longer in {WORKFLOW.name}"
    return re.compile(found.group(1))


class PlaceTest(unittest.TestCase):
    def test_the_first_line_ends_with_its_place_in_the_pass(self):
        first = r.comment_body(ROWS, "30 GER", "2.2.1", "abcdef123", place=(2, 5)).splitlines()[0]
        self.assertEqual(first, "tapir-test: AC30 GER PASS 1/1 build abcdef1 tapir 2.2.1 (2 of 5 versions)")
        member = r.member_comment(ROWS, "30 GER", "2.2.1", "b" * 40, 7, "c" * 40, 2, place=(5, 5))
        self.assertTrue(member.splitlines()[0].endswith(" (5 of 5 versions)"))
        self.assertTrue(r.comment_body(ROWS, "30", "2.2.1", "abcdef123").splitlines()[0].endswith("tapir 2.2.1"))

    def test_the_workflows_still_read_the_line_and_its_place(self):
        first = r.comment_body(ROWS, "30 GER", "2.2.1", "abcdef123", place=(5, 5)).splitlines()[0]
        self.assertIsNotNone(workflow_pattern("re").match(first))
        place = workflow_pattern("place_re").search(first)
        self.assertEqual(place.groups(), ("5", "5"))
        self.assertIsNone(workflow_pattern("place_re").search(first.removesuffix(" (5 of 5 versions)")))
        self.assertEqual(r.result_sha(first), "abcdef1")

    def test_run_pass_numbers_the_versions_it_tests(self):
        places = []

        def test_pull(gh, cfg, pull, ac, login, post, every, retest, control, place=None):
            places.append((ac["version"], place))
            return r.outcome(pull, ac, "skipped", "x")
        cfg = {"repo": "o/r", "archicads": [{"version": v, "archicadExe": "x"} for v in ("30", "29", "27")]}
        pulls = [{"number": 1, "title": "t", "head": {"sha": "abc1234"}}]
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r.GitHub, "login", return_value="me"), \
                mock.patch.object(r.GitHub, "pull", side_effect=OSError("offline")), \
                mock.patch.object(r.GitHub, "open_blockers", return_value=set()), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_baseline", return_value=None), \
                mock.patch.object(r, "test_pull", test_pull):
            r.run_pass(cfg, True, log=lambda _: None)
        self.assertEqual(places, [("30", (1, 3)), ("29", (2, 3)), ("27", (3, 3))])
        places.clear()
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r.GitHub, "login", return_value="me"), \
                mock.patch.object(r.GitHub, "pull", side_effect=OSError("offline")), \
                mock.patch.object(r.GitHub, "open_blockers", return_value=set()), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_pull", test_pull):
            r.run_pass(cfg, True, numbers=[1], versions=["29"], log=lambda _: None)
        self.assertEqual(places, [("29", (1, 1))])


THREE = [{"version": v, "archicadExe": "x"} for v in ("30", "28", "26")]


def planned(files, checks, built=("26", "28", "30"), body="", ref="claude/issue-1-x", blockers=frozenset()):
    """plan_versions for a pull request that changes `files`, runs check files of these minArchicad
    values (None: no minArchicad) and whose build made these versions."""
    gh = mock.Mock()
    gh.build_state.return_value = {"versions": list(built)}
    gh._pages.return_value = [{"filename": f} for f in files]

    def check_files(number, sha, folder, dest, every=False, names=()):
        paths = []
        for i, minimum in enumerate(checks):
            path = dest / f"c{i}.json"
            path.write_text(json.dumps({"minArchicad": minimum} if minimum else {}), encoding="utf-8")
            paths.append(path)
        return paths
    gh.check_files.side_effect = check_files
    pull = {"number": 1, "body": body, "head": {"sha": "a" * 40, "ref": ref}}
    with mock.patch.object(r, "selection", return_value={"own": [], "related": [], "every": False, "why": ""}):
        plan, why = r.plan_versions(gh, {"repo": "o/r"}, pull, THREE, blockers)
    return [ac["version"] for ac in plan], why


class PlanTest(unittest.TestCase):
    SOURCE = ["archicad-addon/Sources/ElementCommands.cpp", "archicad-addon/Test/checks/c.json"]
    CHECK = ["archicad-addon/Test/checks/c.json"]

    def test_a_change_to_the_add_on_is_tested_on_every_version(self):
        self.assertEqual(planned(self.SOURCE, [None]), (["30", "28", "26"], ""))

    def test_a_version_none_of_its_checks_runs_on_is_left_out(self):
        self.assertEqual(planned(self.SOURCE, ["29"])[0], ["30"])
        self.assertEqual(planned(self.SOURCE, ["29", "27"])[0], ["30", "28"])
        self.assertEqual(planned(self.SOURCE, ["29", None])[0], ["30", "28", "26"])  # one check runs everywhere

    def test_a_version_its_build_did_not_make_is_left_out(self):
        versions, why = planned(self.SOURCE, [None], built=("26", "30"))
        self.assertEqual(versions, ["30", "26"])
        self.assertIn("AC26, AC30 only", why)

    def test_a_change_of_checks_alone_needs_one_version(self):
        versions, why = planned(self.CHECK + ["docs/test/index.html", "README.md"], [None])
        self.assertEqual(versions, ["30"])
        self.assertIn("no add-on code", why)
        # the first version its checks run on
        self.assertEqual(planned(self.CHECK, ["99"])[0], [])
        self.assertEqual(planned(self.CHECK, [None], built=("28",))[0], ["28"])

    def test_a_check_only_fix_of_a_test_blocker_keeps_every_version(self):
        # the check failed on one version only, which the first version may not be
        self.assertEqual(planned(self.CHECK, [None], body="Fixes #7", blockers={7})[0], ["30", "28", "26"])
        self.assertEqual(planned(self.CHECK, [None], body="Fixes #8", blockers={7})[0], ["30"])
        # its Test on line still narrows it
        body = "Fixes #7\n\nTest on: AC28"
        self.assertEqual(planned(self.CHECK, [None], body=body, blockers={7})[0], ["28"])

    def test_test_on_names_the_versions(self):
        self.assertEqual(planned(self.SOURCE, [None], body="Fixes #1\n\nTest on: AC30\n")[0], ["30"])
        self.assertEqual(planned(self.SOURCE, [None], body="**Test on:** AC28, AC26")[0], ["28", "26"])
        self.assertEqual(planned(self.SOURCE, [None], body="Test on: AC29")[0], [])  # this tester has none of them
        self.assertEqual(r.test_on_versions("no such line"), None)
        self.assertEqual(r.test_on_versions("- Test on: 30 and 27"), {"30", "27"})

    def test_a_new_archicad_version_is_tested_everywhere(self):
        self.assertEqual(planned(self.CHECK, ["29"], ref="claude/devkit-31-3000")[0], ["30", "28", "26"])

    def test_run_pass_numbers_each_result_among_the_versions_planned(self):
        places = []

        def test_pull(gh, cfg, pull, ac, login, post, every, retest, control, place=None):
            places.append((ac["version"], place))
            return r.outcome(pull, ac, "skipped", "x")
        cfg = {"repo": "o/r", "archicads": THREE}
        pulls = [{"number": 1, "title": "t", "head": {"sha": "abc1234"}}]
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r.GitHub, "login", return_value="me"), \
                mock.patch.object(r.GitHub, "pull", side_effect=OSError("offline")), \
                mock.patch.object(r.GitHub, "open_blockers", return_value=set()), \
                mock.patch.object(r.GitHub, "already_reported", return_value=False), \
                mock.patch.object(r.GitHub, "failed_tests", return_value=[]), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_baseline", return_value=None), \
                mock.patch.object(r, "plan_versions", return_value=([THREE[0], THREE[2]], "its checks need ...")), \
                mock.patch.object(r, "test_pull", test_pull):
            results = r.run_pass(cfg, True, log=lambda _: None)
        self.assertEqual(places, [("30", (1, 2)), ("26", (2, 2))])
        skipped = [res for res in results if res["ac"] == "28"]
        self.assertEqual(skipped[0]["state"], "skipped")
        self.assertIn("not needed on AC28", skipped[0]["text"])

    def test_run_pass_tests_no_further_a_head_that_already_failed(self):
        tested = []

        def test_pull(gh, cfg, pull, ac, login, post, every, retest, control, place=None):
            tested.append(ac["version"])
            return r.outcome(pull, ac, "skipped", "x")
        cfg = {"repo": "o/r", "archicads": THREE}
        pulls = [{"number": 1, "title": "t", "head": {"sha": "abc1234"}}]
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r.GitHub, "login", return_value="me"), \
                mock.patch.object(r.GitHub, "pull", side_effect=OSError("offline")), \
                mock.patch.object(r.GitHub, "open_blockers", return_value=set()), \
                mock.patch.object(r.GitHub, "already_reported", return_value=False), \
                mock.patch.object(r.GitHub, "failed_tests", return_value=["AC30"]), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_baseline", return_value=None), \
                mock.patch.object(r, "plan_versions", return_value=(THREE, "")), \
                mock.patch.object(r, "test_pull", test_pull):
            results = r.run_pass(cfg, True, log=lambda _: None)
        self.assertEqual(tested, [])
        self.assertTrue(results)
        self.assertTrue(all("already failed the Archicad test on AC30" in res["text"] for res in results))

    def test_failed_tests_reads_the_failed_archicad_test_statuses(self):
        gh = r.GitHub("o/r", "t")
        answer = {"statuses": [{"context": "archicad-test/AC30", "state": "failure"},
                               {"context": "archicad-test/AC27", "state": "success"},
                               {"context": "archicad-test/AC9", "state": "failure"},
                               {"context": "claude-review", "state": "failure"}]}
        with mock.patch.object(r.GitHub, "_request", return_value=answer):
            self.assertEqual(gh.failed_tests("abc"), ["AC9", "AC30"])
        with mock.patch.object(r.GitHub, "_request", side_effect=OSError("offline")):
            self.assertEqual(gh.failed_tests("abc"), [])


if __name__ == "__main__":
    unittest.main()
