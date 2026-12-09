"""A head whose previous head failed on an Archicad version is tested there first, ahead of the versions'
round, so a fix that does not work fails within minutes instead of hours later in the pass."""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

AC26 = {"version": "26", "archicadExe": "Archicad26.exe"}
AC27 = {"version": "27", "archicadExe": "Archicad27.exe"}
CFG = {"repo": "o/r", "archicads": [AC26, AC27]}


def report(version: str, verdict: str, build: str) -> dict:
    return {"user": {"login": "tester"}, "body": f"tapir-test: AC{version} GER {verdict} 1/2 build {build} tapir 2.2.1 (1 of 2 versions)\n"}


class FailedBeforeTest(unittest.TestCase):
    def test_the_versions_an_older_head_failed_on(self):
        reports = [report("26", "FAIL", "aaaaaaa"), report("27", "FAIL", "aaaaaaa"), report("27", "PASS", "bbbbbbb"),
                   report("28", "FAIL", "ccccccc")]
        self.assertEqual(r.failed_before(reports, "a" * 40), ["28"])  # on 26 this head itself failed: nothing new
        self.assertEqual(r.failed_before(reports, "d" * 40), ["26", "28"])  # 27's latest result passed
        self.assertEqual(r.failed_before(reports, "c" * 40), ["26"])  # this head has its result on 28
        self.assertEqual(r.failed_before([{"body": "tapir-try: WORKS"}], "d" * 40), [])


class OrderTest(unittest.TestCase):
    def run_pass(self, reports: dict, skip_first: tuple | None = None):
        tested = []
        gh = mock.Mock()
        gh.login.return_value = "me"
        gh.open_blockers.return_value = {}
        gh.already_reported.return_value = False
        gh.pull.side_effect = OSError("offline")
        gh.reports.side_effect = lambda number: reports.get(number, [])
        pulls = [{"number": n, "title": "t", "body": "", "head": {"sha": str(n) * 40}} for n in (1, 2)]

        def test_pull(gh, cfg, p, ac, login, post, every, retest, control, place):
            tested.append((ac["version"], p["number"], place))
            if (ac["version"], p["number"]) == skip_first and tested.count(tested[-1]) == 1:
                return r.outcome(p, ac, "skipped", "waits for the combined build #9")
            return r.outcome(p, ac, "tested", "x")
        with tempfile.TemporaryDirectory() as state, \
                mock.patch.object(r.host, "state_dir", return_value=Path(state)), \
                mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r, "GitHub", return_value=gh), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "pick_archicads", return_value=[AC26, AC27]), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_baseline", return_value=None), \
                mock.patch.object(r, "plan_versions", lambda gh, cfg, p, ready, blockers: (ready, "")), \
                mock.patch.object(r, "test_pull", test_pull):
            r.run_pass(CFG, True, log=lambda line: None)
        return tested

    def test_a_fix_is_tested_first_where_its_previous_head_failed(self):
        tested = self.run_pass({2: [report("27", "FAIL", "aaaaaaa")]})
        # #2 first on AC27, as "1 of 2" so auto-merge does not take it for the last version; then the round.
        self.assertEqual(tested, [("27", 2, (1, 2)), ("26", 1, (1, 2)), ("26", 2, (2, 2)), ("27", 1, (2, 2))])

    def test_one_not_tested_ahead_is_tested_in_the_round(self):
        # it waited for the combined build ahead of the round: once that is tested it is tested alone there
        tested = self.run_pass({2: [report("27", "FAIL", "aaaaaaa")]}, skip_first=("27", 2))
        self.assertEqual(tested[-1], ("27", 2, (1, 2)))
        self.assertEqual(tested.count(("27", 2, (1, 2))), 2)

    def test_without_an_earlier_failure_the_order_is_as_before(self):
        tested = self.run_pass({})
        self.assertEqual(tested, [("26", 1, (1, 2)), ("26", 2, (1, 2)), ("27", 1, (2, 2)), ("27", 2, (2, 2))])


if __name__ == "__main__":
    unittest.main()
