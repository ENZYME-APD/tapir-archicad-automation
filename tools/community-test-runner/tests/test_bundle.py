"""The combined build (test_bundle.yml): one build of every pull request waiting for a test, tested in one
Archicad session per version, each member's own rows posted on it as a result for its own head."""
from __future__ import annotations

import json
import re
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

AC30 = {"version": "30", "archicadExe": "Archicad.exe"}
CFG = {"repo": "o/r"}
A, B, W = "a" * 40, "b" * 40, "c" * 40
BUNDLE_SHA = "d" * 40
F = r.DEFAULTS["checkFolder"]
# The line archicad_test_status.yml reads (its regular expression, as there).
STATUS_LINE = re.compile(r"^tapir-test: AC([0-9]{2}) ([A-Za-z_-]{2,8} )?(PASS|FAIL) ([0-9]+)/([0-9]+) build ([0-9a-f]{7,40}) ")


def bundle_pull(members=None, left=(), built="2099-01-01T00:00:00Z", author=r.BUNDLE_AUTHOR,
                ref=r.BUNDLE_BRANCH, repo="o/r", commit=BUNDLE_SHA) -> dict:
    data = {"built": built, "commit": commit, "members": members if members is not None else {"1": A, "2": B, "3": W},
            "left": list(left)}
    return {"number": 9, "title": "Combined test build", "user": {"login": author},
            "head": {"ref": ref, "sha": BUNDLE_SHA, "repo": {"full_name": repo}},
            "labels": [{"name": "needs-test"}], "body": f"text\n<!-- test-bundle: {json.dumps(data)} -->\n"}


def member(number: int, sha: str, draft: bool = False) -> dict:
    return {"number": number, "title": "t", "draft": draft, "user": {"login": "github-actions[bot]"},
            "head": {"ref": f"claude/issue-{number}", "sha": sha, "repo": {"full_name": "o/r"}},
            "labels": [{"name": "needs-test"}]}


def row(file, ok, what="x"):
    return {"check": file or "Archicad", "step": "s", "what": what, "ok": ok, "detail": "d", "file": file}


class StateDir(unittest.TestCase):
    def setUp(self):
        self.state = tempfile.TemporaryDirectory()
        self.patch = mock.patch.object(r.host, "state_dir", return_value=Path(self.state.name))
        self.patch.start()

    def tearDown(self):
        self.patch.stop()
        self.state.cleanup()


class ManifestTest(unittest.TestCase):
    def test_the_workflows_pull_request_is_a_combined_build(self):
        bundle = r.bundle_manifest(CFG, bundle_pull(left=[4]))
        self.assertEqual(bundle["members"], {1: A, 2: B, 3: W})
        self.assertEqual(bundle["left"], {4})
        self.assertEqual(bundle["sha"], BUNDLE_SHA)

    def test_nobody_else_can_name_members(self):
        self.assertIsNone(r.bundle_manifest(CFG, bundle_pull(author="someone")))
        self.assertIsNone(r.bundle_manifest(CFG, bundle_pull(ref="my-branch")))
        self.assertIsNone(r.bundle_manifest(CFG, bundle_pull(repo="fork/r")))
        self.assertIsNone(r.bundle_manifest(CFG, member(1, A)))

    def test_a_body_that_names_another_commit_is_out_of_date(self):
        self.assertIsNone(r.bundle_manifest(CFG, bundle_pull(commit="e" * 40)))

    def test_a_member_without_a_full_commit_id_is_dropped(self):
        self.assertEqual(r.bundle_manifest(CFG, bundle_pull(members={"1": "abc", "2": B}))["members"], {2: B})


class ResultsTest(unittest.TestCase):
    OWNERS = {"a.json": {1}, "b.json": {2}}

    def test_only_members_whose_own_rows_all_passed_get_a_result(self):
        rows = [row("a.json", True), row("b.json", False), row("main.json", True)]
        judged = r.bundle_results(rows, [1, 2, 3], self.OWNERS, [3])
        self.assertEqual(sorted(judged), [1, 3])  # 2 failed: tested alone, on its own build
        self.assertEqual([x["ok"] for x in judged[1]], [True])
        # the member without checks of its own: every check's passes, not the other member's failure
        self.assertEqual([(x["file"], x["ok"]) for x in judged[3]], [("a.json", True), ("main.json", True)])

    def test_a_crash_is_the_check_it_happened_in(self):
        # the checks after it ran in an Archicad started again (run_installed), so the others count
        rows = [row("b.json", False, "connection"), row("b.json", False, "crash"), row("a.json", True),
                row("main.json", True)]
        self.assertEqual(sorted(r.bundle_results(rows, [1, 2], self.OWNERS, [])), [1])
        self.assertEqual(sorted(r.bundle_results(rows, [1, 2, 3], self.OWNERS, [3])), [1, 3])
        # a crash in a check no member holds is the failure of the member run with every check
        rows = [row("main.json", False, "crash"), row("a.json", True)]
        self.assertEqual(sorted(r.bundle_results(rows, [1, 3], self.OWNERS, [3])), [1])

    def test_a_check_that_did_not_run_passes_nobody_who_holds_it(self):
        rows = [row("a.json", True), row("b.json", False, "crash"), row("main.json", None, r.NOT_RUN)]
        self.assertEqual(sorted(r.bundle_results(rows, [1, 2, 3], self.OWNERS, [3])), [1])
        rows = [row("a.json", None, r.NOT_RUN), row("main.json", True)]
        self.assertEqual(sorted(r.bundle_results(rows, [1, 3], self.OWNERS, [3])), [])

    def test_a_failure_no_check_is_blamed_for_passes_nobody(self):
        rows = [row("a.json", True), row("b.json", True), row(None, False, "quit")]
        self.assertEqual(r.bundle_results(rows, [1, 2], self.OWNERS, []), {})

    def test_skipped_rows_alone_pass_nothing(self):
        self.assertEqual(r.bundle_results([row("a.json", None)], [1], self.OWNERS, []), {})


class VouchTest(unittest.TestCase):
    def status(self, bundle, **change):
        st = {"context": r.BUNDLE_STATUS, "state": "success", "creator": {"login": r.BUNDLE_AUTHOR},
              "description": f"made by test_bundle.yml, list {bundle['digest']}"}
        st.update(change)
        gh = mock.Mock()
        gh._pages.return_value = [st]
        return gh

    def test_only_the_workflows_status_naming_this_body_vouches(self):
        bundle = r.bundle_manifest(CFG, bundle_pull())
        self.assertTrue(r.bundle_vouched(self.status(bundle), bundle))
        self.assertFalse(r.bundle_vouched(self.status(bundle, creator={"login": "someone"}), bundle))
        self.assertFalse(r.bundle_vouched(self.status(bundle, description="list 0123"), bundle))
        self.assertFalse(r.bundle_vouched(self.status(bundle, state="pending"), bundle))
        # an edited body has another digest
        edited = r.bundle_manifest(CFG, bundle_pull(left=[7]))
        self.assertFalse(r.bundle_vouched(self.status(bundle), edited))


class WaitTest(StateDir):
    def bundles(self, **kwargs):
        return [r.bundle_manifest(CFG, bundle_pull(**kwargs))]

    def gh(self, reported=False):
        gh = mock.Mock()
        gh.already_reported.return_value = reported
        return gh

    def test_a_member_waits_until_the_combined_build_is_tested_here(self):
        self.assertIn("waits for the combined build #9",
                      r.waits_for_bundle(self.gh(), CFG, member(1, A), self.bundles(), {}, AC30, "me"))
        self.assertIsNone(r.waits_for_bundle(self.gh(reported=True), CFG, member(1, A), self.bundles(), {}, AC30, "me"))

    def test_a_left_out_pull_request_is_tested_alone(self):
        self.assertIsNone(r.waits_for_bundle(self.gh(), CFG, member(4, A), self.bundles(left=[4]), {}, AC30, "me"))

    def test_a_newer_head_waits_for_the_next_combined_build_while_the_last_is_fresh(self):
        self.assertIn("next combined build", r.waits_for_bundle(self.gh(), CFG, member(1, "e" * 40), self.bundles(),
                                                                {}, AC30, "me"))
        self.assertIsNone(r.waits_for_bundle(self.gh(), CFG, member(5, A), self.bundles(built="2000-01-01T00:00:00Z"),
                                             {}, AC30, "me"))

    def test_a_member_does_not_wait_for_an_old_combined_build_or_one_never_built(self):
        old = self.bundles(built="2000-01-01T00:00:00Z")
        self.assertIsNone(r.waits_for_bundle(self.gh(), CFG, member(1, A), old, {9: "building"}, AC30, "me"))
        stamp = (r.datetime.datetime.now(r.datetime.timezone.utc) - r.datetime.timedelta(hours=3)).isoformat()
        self.assertIsNone(r.waits_for_bundle(self.gh(), CFG, member(1, A), self.bundles(built=stamp), {9: "none"},
                                             AC30, "me"))
        self.assertIsNotNone(r.waits_for_bundle(self.gh(), CFG, member(1, A), self.bundles(), {9: "none"}, AC30, "me"))

    def test_nothing_waits_for_a_failed_build_or_from_a_fork_or_a_draft(self):
        self.assertIsNone(r.waits_for_bundle(self.gh(), CFG, member(1, A), self.bundles(), {9: "failed"}, AC30, "me"))
        fork = dict(member(1, A), head={"ref": "x", "sha": A, "repo": {"full_name": "fork/r"}})
        self.assertIsNone(r.waits_for_bundle(self.gh(), CFG, fork, self.bundles(), {}, AC30, "me"))
        self.assertIsNone(r.waits_for_bundle(self.gh(), CFG, member(5, A, draft=True), self.bundles(), {}, AC30, "me"))


class TestBundleTest(StateDir):
    def gh(self, labelled=((1, A), (2, B), (3, W))):
        gh = mock.Mock()
        gh.already_reported.return_value = False
        gh.check_paths.side_effect = lambda number, folder: {1: [F + "a.json"], 2: [F + "b.json"], 3: []}[number]
        gh.related.return_value = None  # builds from before the list: 3, with no check of its own, runs every check
        gh.pulls_to_test.return_value = [member(n, sha) for n, sha in labelled]
        return gh

    def run_bundle(self, gh, rows, files=("a.json", "b.json", "main.json"), vouched=True):
        gh.check_files.return_value = [Path(f) for f in files]
        with mock.patch.object(r, "bundle_vouched", return_value=vouched), \
                mock.patch.object(r, "fetch_build", return_value=(Path("b.apx"), "")), \
                mock.patch.object(r, "run_installed", return_value=(rows, "2.2.2", "30 GER")) as run:
            result = r.test_bundle(gh, CFG, bundle_pull(), r.bundle_manifest(CFG, bundle_pull()), AC30, "me", True)
        return result, run, {c.args[0]: c.args[1] for c in gh.comment.call_args_list}

    def test_one_session_and_each_passing_member_gets_a_result_for_its_own_head(self):
        gh = self.gh()
        result, run, posted = self.run_bundle(gh, [row("a.json", True), row("b.json", False), row("main.json", True)])
        run.assert_called_once()
        # a member has no checks of its own, so every check of the folder runs
        self.assertTrue(gh.check_files.call_args.args[4])
        self.assertEqual(sorted(posted), [1, 3, 9])  # 2 failed: no result, tested alone
        for number, sha in ((1, A), (3, W)):
            first = posted[number].splitlines()[0]
            match = STATUS_LINE.match(first)
            self.assertIsNotNone(match, first)
            self.assertEqual((match.group(3), match.group(6)), ("PASS", sha[:7]))
            self.assertIn("combined build #9", posted[number])
        self.assertEqual(STATUS_LINE.match(posted[9]).group(6), BUNDLE_SHA[:7])
        self.assertIn("passed for #1, #3", result["text"])

    def test_related_checks_belong_to_the_members_whose_change_reaches_them(self):
        gh = self.gh()
        lists = {A: {"checks": ["a.json", "r1.json"], "every": False, "why": ""},
                 B: {"checks": ["b.json"], "every": False, "why": ""},
                 W: {"checks": ["r2.json"], "every": False, "why": ""}}
        gh.related.side_effect = lambda sha: lists[sha]
        result, run, posted = self.run_bundle(gh, [row("a.json", True), row("r1.json", False), row("b.json", True),
                                                   row("r2.json", True)],
                                              files=("a.json", "r1.json", "b.json", "r2.json"))
        # no member runs every check: own and related ones only
        self.assertEqual(gh.check_files.call_args.args[4:], (False, ["r1.json", "r2.json"]))
        # 1's change reaches r1.json, which failed: it is tested alone; 3 passes on its related check alone
        self.assertEqual(sorted(posted), [2, 3, 9])
        self.assertIn("r2.json", posted[3])
        self.assertNotIn("a.json", posted[3])

    def test_a_list_the_workflow_did_not_vouch_for_starts_nothing(self):
        gh = self.gh()
        result, run, posted = self.run_bundle(gh, [row("a.json", True)], vouched=False)
        run.assert_not_called()
        self.assertEqual(posted, {})
        self.assertIn("not vouched", result["text"])

    def test_only_members_labelled_to_test_at_that_head_get_a_result(self):
        gh = self.gh(labelled=((1, A), (2, "e" * 40)))  # 2 has a newer head, 3 is no longer labelled
        _, _, posted = self.run_bundle(gh, [row("a.json", True), row("b.json", True)], files=("a.json", "b.json"))
        self.assertEqual(sorted(posted), [1, 9])


class EarlyTest(StateDir):
    """A member's result is posted as soon as its checks have run, not when the whole session ends; it names the
    member's own place among the versions it is tested on; a member already reported is not tested again."""

    def gh(self, reported=()):
        gh = mock.Mock()
        gh.already_reported.side_effect = lambda number, sha, version, login: number in reported
        gh.failed_tests.return_value = []
        gh.check_paths.side_effect = lambda number, folder: {1: [F + "a.json"], 2: [F + "b.json", F + "b2.json"],
                                                              3: []}[number]
        gh.related.side_effect = lambda sha: None if sha == W else {"checks": [], "every": False, "why": ""}
        gh.pulls_to_test.return_value = [member(n, sha) for n, sha in ((1, A), (2, B), (3, W))]
        gh.build_state.return_value = {"state": "success", "versions": ["27", "30"], "run": 1}
        gh._pages.side_effect = lambda url: [{"filename": "archicad-addon/Sources/X.cpp"}]
        gh.check_files.side_effect = lambda *a, **k: [Path(f) for f in ("main.json", "b2.json", "b.json", "a.json")]
        return gh

    def run_bundle(self, gh, rows, versions=None):
        seen = {}

        def session(ac, build, checks, control, done):
            seen["order"] = [p.name for p in checks]
            so_far = []
            for x in rows:
                so_far.append(x)
                done(list(so_far), "2.2.2", "30 GER")
                seen.setdefault("posted", []).append(sorted(c.args[0] for c in gh.comment.call_args_list))
            return rows, "2.2.2", "30 GER"
        with mock.patch.object(r, "bundle_vouched", return_value=True), \
                mock.patch.object(r, "fetch_build", return_value=(Path("b.apx"), "")), \
                mock.patch.object(r, "run_installed", side_effect=session) as run:
            result = r.test_bundle(gh, CFG, bundle_pull(), r.bundle_manifest(CFG, bundle_pull()), AC30, "me", True,
                                   place=(2, 2), versions=versions)
        return result, run, seen, {c.args[0]: c.args[1] for c in gh.comment.call_args_list}

    def test_members_in_turn_and_each_result_as_soon_as_its_checks_ran(self):
        gh = self.gh()
        rows = [row("a.json", True), row("b.json", True), row("b2.json", True), row("main.json", True)]
        result, _, seen, posted = self.run_bundle(gh, rows)
        # the fewest checks first, the member run with every check (3) last
        self.assertEqual(seen["order"], ["a.json", "b.json", "b2.json", "main.json"])
        self.assertEqual(seen["posted"], [[1], [1], [1, 2], [1, 2]])  # 3 and the combined result at the end
        self.assertEqual(sorted(posted), [1, 2, 3, 9])
        self.assertIn("passed for #1, #2, #3", result["text"])

    def test_a_crash_in_one_members_check_keeps_the_others_results(self):
        gh = self.gh()
        rows = [row("a.json", True), row("b.json", False, "connection"), row("b.json", False, "crash"),
                row("b2.json", True), row("main.json", True)]
        _, _, _, posted = self.run_bundle(gh, rows)
        self.assertEqual(sorted(posted), [1, 3, 9])

    def test_each_member_names_its_own_place_and_none_from_a_version_it_is_not_tested_on(self):
        gh = self.gh()
        gh._pages.side_effect = lambda url: ([{"filename": F + "a.json"}] if "pulls/1/" in url
                                             else [{"filename": "archicad-addon/Sources/X.cpp"}])
        rows = [row("a.json", True), row("b.json", True), row("b2.json", True), row("main.json", True)]
        _, _, _, posted = self.run_bundle(gh, rows, versions=["27", "30"])
        # 1 changes only a check: one Archicad, the first, runs it; 2 and 3 on both, 30 being the second
        self.assertEqual(sorted(posted), [2, 3, 9])
        self.assertTrue(posted[2].splitlines()[0].endswith("(2 of 2 versions)"), posted[2].splitlines()[0])
        _, _, _, posted = self.run_bundle(self.gh(), rows, versions=["30"])
        self.assertTrue(posted[1].splitlines()[0].endswith("(1 of 1 versions)"), posted[1].splitlines()[0])

    def test_only_the_checks_of_members_tested_on_this_version_run(self):
        gh = self.gh()
        gh.pulls_to_test.return_value = [member(1, A), member(2, B)]  # no member run with every check
        gh._pages.side_effect = lambda url: ([{"filename": F + "a.json"}] if "pulls/1/" in url
                                             else [{"filename": "archicad-addon/Sources/X.cpp"}])
        _, _, seen, posted = self.run_bundle(gh, [row("b.json", True), row("b2.json", True)], versions=["27", "30"])
        self.assertEqual(seen["order"], ["b.json", "b2.json"])  # 1 is tested on AC27 only
        self.assertEqual(sorted(posted), [2, 9])

    def test_a_member_whose_head_already_failed_is_not_tested_again(self):
        gh = self.gh()
        gh.failed_tests.side_effect = lambda sha: ["AC30"] if sha == A else []
        _, _, seen, posted = self.run_bundle(gh, [row("b.json", True), row("b2.json", True), row("main.json", True)])
        # 1 failed on AC30: its checks no longer go first (a.json runs only as member 3 runs every check)
        self.assertEqual(seen["order"][:2], ["b.json", "b2.json"])
        self.assertEqual(sorted(posted), [2, 3, 9])
        gh = self.gh()
        gh.failed_tests.return_value = ["AC29"]
        result, run, _, posted = self.run_bundle(gh, [row("main.json", True)])
        run.assert_not_called()
        self.assertIn("every member already failed", result["text"])
        gh = self.gh()
        gh.failed_tests.return_value = ["AC29"]
        with mock.patch.object(r, "bundle_vouched", return_value=True), \
                mock.patch.object(r, "fetch_build", return_value=(Path("b.apx"), "")), \
                mock.patch.object(r, "run_installed", return_value=([row("main.json", True)], "2.2.2", "30 GER")) as run:
            r.test_bundle(gh, CFG, bundle_pull(), r.bundle_manifest(CFG, bundle_pull()), AC30, "me", True, retest=True)
        run.assert_called_once()  # --retest tests it all the same

    def test_a_member_already_reported_on_this_version_is_not_tested_again(self):
        gh = self.gh(reported=(1, 2))
        rows = [row("main.json", True)]
        _, run, _, posted = self.run_bundle(gh, rows)
        self.assertEqual(sorted(posted), [3, 9])
        result, run, _, posted = self.run_bundle(self.gh(reported=(1, 2, 3)), rows)
        run.assert_not_called()
        self.assertIn("already has a result", result["text"])


class PassTest(StateDir):
    def test_the_combined_build_goes_first_and_its_members_wait_for_it(self):
        pulls = [member(1, A), bundle_pull(), member(4, A)]
        tested, logged = [], []
        gh = mock.Mock()
        gh.login.return_value = "me"
        gh.already_reported.return_value = False
        gh.build_state.return_value = {"state": "building", "versions": [], "run": 1}
        gh.open_blockers.return_value = set()
        gh.baseline_issue.return_value = None
        cfg = {"repo": "o/r", "archicads": [AC30]}
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r, "GitHub", return_value=gh), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_bundle", lambda gh, cfg, pull, *a: tested.append(("bundle", pull["number"]))
                                  or r.outcome(pull, AC30, "skipped", "no build yet")), \
                mock.patch.object(r, "test_pull", lambda gh, cfg, pull, *a: tested.append(("alone", pull["number"]))
                                  or r.outcome(pull, AC30, "skipped", "x")):
            results = r.run_pass(cfg, True, log=logged.append)
        # 4 is newer than the combined build (fresh), so it waits for the next; nothing is tested alone
        self.assertEqual(tested, [("bundle", 9)])
        self.assertEqual([x["number"] for x in results], [9, 1, 4])
        self.assertIn("waits for the combined build #9", results[1]["text"])


if __name__ == "__main__":
    unittest.main()
