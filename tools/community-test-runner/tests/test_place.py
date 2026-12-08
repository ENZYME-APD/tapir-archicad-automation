"""Tests for where a result stands in its pass ("2 of 5 versions" on its first line): a pass tests one
Archicad version after the other, and auto-merge merges a head once a trusted tester's last version is in,
instead of waiting BOT_TEST_SETTLE_MINUTES after the first (archicad_test_status.yml, auto_merge.sh)."""
from __future__ import annotations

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
                mock.patch.object(r.GitHub, "open_blockers", return_value=set()), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_pull", test_pull):
            r.run_pass(cfg, True, numbers=[1], versions=["29"], log=lambda _: None)
        self.assertEqual(places, [("29", (1, 1))])


if __name__ == "__main__":
    unittest.main()
