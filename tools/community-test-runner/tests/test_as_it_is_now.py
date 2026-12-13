"""A pass reads the open pull requests once and then tests one Archicad version after the other, for hours, so
it reads each pull request again just before testing it: a result for a head that was replaced counts for
nothing, and a merged pull request needs none (#3835 at ccab30d, #3800 after its merge, 9 Dec)."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402


def pull(number, sha, state="open", merged_at=None):
    return {"number": number, "title": "t", "body": "", "state": state, "merged_at": merged_at,
            "user": {"login": "x"}, "labels": [{"name": "needs-test"}],
            "head": {"ref": f"claude/issue-{number}-x", "sha": sha, "repo": {"full_name": "o/r"}}}


class AsItIsNowTest(unittest.TestCase):
    def test_the_head_github_has_now(self):
        gh = mock.Mock()
        gh.pull.return_value = pull(1, "b" * 40)
        fresh, why = r.as_it_is_now(gh, pull(1, "a" * 40))
        self.assertEqual((fresh["head"]["sha"], why), ("b" * 40, ""))

    def test_merged_or_closed_since(self):
        gh = mock.Mock()
        gh.pull.return_value = pull(1, "a" * 40, "closed", "2026-12-09T03:23:39Z")
        self.assertEqual(r.as_it_is_now(gh, pull(1, "a" * 40)), (None, "merged since the pass began"))
        gh.pull.return_value = pull(1, "a" * 40, "closed")
        self.assertEqual(r.as_it_is_now(gh, pull(1, "a" * 40)), (None, "closed since the pass began"))

    def test_without_an_answer_the_list_copy_is_used(self):
        gh = mock.Mock()
        gh.pull.side_effect = OSError("offline")
        old = pull(1, "a" * 40)
        self.assertEqual(r.as_it_is_now(gh, old), (old, ""))

    def test_a_pass_tests_the_new_head_and_skips_a_merged_pull_request(self):
        tested = []

        def test_pull(gh, cfg, p, ac, login, post, every, retest, control, place=None):
            tested.append((p["number"], p["head"]["sha"][:1]))
            return r.outcome(p, ac, "tested", "x")
        now = {1: pull(1, "b" * 40), 2: pull(2, "c" * 40, "closed", "2026-12-09T03:23:39Z")}
        gh = mock.Mock()
        gh.login.return_value = "me"
        gh.open_blockers.return_value = {}
        gh.baseline_issue.return_value = None
        gh.pull.side_effect = lambda n: now[n]
        cfg = {"repo": "o/r", "archicads": [{"version": "30", "archicadExe": "x"}]}
        logged = []
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r, "GitHub", return_value=gh), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=[pull(1, "a" * 40), pull(2, "c" * 40)]), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "nothing_to_test", return_value=False), \
                mock.patch.object(r, "plan_versions", side_effect=lambda gh, cfg, p, ready, b: (ready, "")), \
                mock.patch.object(r, "test_pull", test_pull):
            r.run_pass(cfg, True, log=logged.append)
        self.assertEqual(tested, [(1, "b")])
        self.assertTrue(any("merged since the pass began" in line for line in logged), logged)


if __name__ == "__main__":
    unittest.main()
