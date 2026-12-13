"""One Archicad version in two languages on one computer (#4003): Archicad 30 GER and Archicad 30 INT, each its own
entry in runner.json with "language". The commit status stays one per version; only the runner's keys change."""
from __future__ import annotations

import json
import plistlib
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))
import runner_macos as rm  # noqa: E402
import runner_windows as rw  # noqa: E402
import tapir_test_runner as r  # noqa: E402
from test_friendly import FakeRegistry  # noqa: E402

GER = {"version": "30", "language": "GER", "archicadExe": r"C:\Program Files\Graphisoft\Archicad 30\Archicad.exe"}
INT = {"version": "30", "language": "INT", "archicadExe": r"C:\Program Files\Graphisoft\Archicad 30 INT\Archicad.exe"}
AC29 = {"version": "29", "archicadExe": r"C:\Program Files\Graphisoft\Archicad 29\Archicad.exe"}
SHA = "abc1234def"


def comment(body: str, login: str = "me") -> dict:
    return {"user": {"login": login}, "body": body, "created_at": "2026-12-13T10:00:00Z"}


def windows_archicad(root: Path, name: str) -> Path:
    folder = root / name
    (folder / "Defaults" / "Archicad").mkdir(parents=True)
    (folder / "Defaults" / "Archicad" / "Archicad Template.tpl").write_bytes(b"")
    (folder / "Archicad.exe").write_bytes(b"")
    return folder


class FindWindowsTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)

    def tearDown(self):
        self.tmp.cleanup()

    def test_a_folder_with_a_language_is_found(self):
        windows_archicad(self.root, "Archicad 30 INT")
        self.assertEqual([(v, f.name, lang) for v, f, lang in rw.graphisoft_folder(self.root)],
                         [("30", "Archicad 30 INT", "INT")])
        found = rw.find_archicads(str(self.root))
        self.assertEqual([(a["version"], "language" in a) for a in found], [("30", False)])  # the only AC30: as before

    def test_two_languages_of_one_version_are_two_entries(self):
        windows_archicad(self.root, "Archicad 30 GER")
        windows_archicad(self.root, "Archicad 30 INT")
        windows_archicad(self.root, "Archicad 29")
        found = rw.find_archicads(str(self.root))
        self.assertEqual([(a["version"], a.get("language")) for a in found],
                         [("30", "GER"), ("30", "INT"), ("29", None)])

    def test_a_folder_without_a_language_next_to_one_with_it(self):
        # Archicad 30 installed first in its default folder, Archicad 30 INT next to it (the case of #4003): both are
        # found, and the one whose name says no language gets none (setup asks the tester to add it)
        windows_archicad(self.root, "Archicad 30")
        windows_archicad(self.root, "Archicad 30 INT")
        found = rw.find_archicads(str(self.root))
        self.assertEqual([(a["version"], a.get("language")) for a in found], [("30", None), ("30", "INT")])

    def test_one_archicad_per_version_without_languages_as_before(self):
        windows_archicad(self.root, "Archicad 30")
        folder = self.root / "Archicad 30"
        with mock.patch.object(rw, "installed_programs", return_value=[("Archicad 30 R1", str(folder))]), \
             mock.patch.object(rw, "graphisoft_folder", return_value=[("30", folder, "")]):
            found = rw.find_archicads()
        self.assertEqual(found, [{"version": "30", "archicadExe": str(self.root / "Archicad 30" / "Archicad.exe"),
                                  "blankTemplate": str(self.root / "Archicad 30" / "Defaults" / "Archicad"
                                                       / "Archicad Template.tpl")}])

    def test_the_installed_programs_name_the_language(self):
        ger = windows_archicad(self.root, "ger")
        int_ = windows_archicad(self.root, "int")
        programs = [("Archicad 30 R1 GER", str(ger)), ("Archicad 30 R1 INT", str(int_)),
                    ("Archicad 30 R1 INT", str(int_))]  # listed twice (64 and 32 bit views): still one
        with mock.patch.object(rw, "installed_programs", return_value=programs), \
             mock.patch.object(rw, "graphisoft_folder", return_value=[("30", int_, "INT")]):
            found = rw.find_archicads()
        self.assertEqual([(a.get("language"), Path(a["archicadExe"]).parent.name) for a in found],
                         [("GER", "ger"), ("INT", "int")])

    def test_each_language_has_its_own_add_on_list_and_files(self):
        base = r"Software\GRAPHISOFT\Archicad"
        registry = FakeRegistry({
            base + r"\Archicad 30.0.0 GER R1\Add-On Manager\Include": rw.numbered("Include", ["a"]),
            base + r"\Archicad 30.0.0 INT R1\Add-On Manager\Include": rw.numbered("Include", []),
        })
        self.assertIn("GER", str(rw.manager_key(registry, "30", "GER")))
        self.assertIn("INT", str(rw.manager_key(registry, "30", "INT")))
        self.assertIn("GER", str(rw.manager_key(registry, "30")))  # without a language: the longest list, as before
        ger = rw.AddOnList("30", registry, self.root, language="GER")
        int_ = rw.AddOnList("30", registry, self.root, language="INT")
        self.assertNotEqual(ger.backup_file, int_.backup_file)
        self.assertEqual(rw.AddOnList("30", registry, self.root).backup_file.name, "addon-list-backup-AC30.json")
        build = self.root / "TapirAddOn_AC30_Win.apx"
        build.write_bytes(b"build")
        with mock.patch.object(rw, "state_dir", return_value=self.root):
            self.assertNotEqual(rw.stage_build(build, "30", "GER").parent, rw.stage_build(build, "30", "INT").parent)
            self.assertEqual(rw.stage_build(build, "30").parent, self.root / "builds" / "AC30")  # as before


class FindMacTest(unittest.TestCase):
    def test_two_languages_of_one_version_and_their_kept_add_ons(self):
        with tempfile.TemporaryDirectory() as tmp:
            for name in ("Archicad 30 GER", "Archicad 30 INT", "Archicad 29 INT"):
                app = Path(tmp) / name / "Archicad 30.app" / "Contents"
                (app / "MacOS").mkdir(parents=True)
                (app / "Info.plist").write_bytes(plistlib.dumps({"CFBundleExecutable": "Archicad"}))
                (app / "MacOS" / "Archicad").write_bytes(b"")
            found = rm.find_archicads(tmp)
            self.assertEqual([(a["version"], a.get("language")) for a in found],
                             [("30", "GER"), ("30", "INT"), ("29", None)])
            with mock.patch.object(rm, "state_dir", return_value=Path(tmp)):
                addon = Path("TapirAddOn_AC30_Mac.bundle")
                self.assertNotEqual(rm.kept_original(addon, "30", "GER"), rm.kept_original(addon, "30", "INT"))
                self.assertEqual(rm.kept_original(addon, "30"), Path(tmp) / "originals" / "AC30" / addon.name)
                self.assertNotEqual(rm.addon_list(found[0]).backup_file, rm.addon_list(found[1]).backup_file)


class KeysTest(unittest.TestCase):
    def test_the_id_names_the_language_only_when_configured(self):
        self.assertEqual(r.ac_id(GER), "30 GER")
        self.assertEqual(r.ac_id(dict(INT, language="int")), "30 INT")
        self.assertEqual(r.ac_id(AC29), "29")
        self.assertEqual(r.version_of("30 INT"), "30")

    def test_ac_30_picks_every_archicad_30_and_ac_30_int_one(self):
        cfg = {"archicads": [GER, INT, AC29]}
        self.assertEqual(r.pick_archicads(cfg, ["30"]), [GER, INT])
        self.assertEqual(r.pick_archicads(cfg, ["30 INT"]), [INT])
        self.assertEqual(r.pick_archicads(cfg, ["30  int"]), [INT])
        self.assertEqual(r.pick_archicads(cfg, ["29"]), [AC29])
        self.assertEqual(r.pick_archicads(cfg, None), [GER, INT, AC29])
        with self.assertRaises(SystemExit):
            r.pick_archicads(cfg, ["30 FRA"])

    def test_one_entry_without_a_language_is_picked_as_before(self):
        cfg = {"archicads": [AC29]}
        self.assertEqual(r.pick_archicads(cfg, ["29"]), [AC29])

    def test_already_reported_per_language(self):
        gh = r.GitHub("o/r", "t")
        reports = [comment(f"tapir-test: AC30 GER PASS 5/5 build {SHA[:7]} tapir 1.9.0 (1 of 2 versions)")]
        with mock.patch.object(r.GitHub, "reports", return_value=reports):
            self.assertTrue(gh.already_reported(1, SHA, "30 GER", "me"))
            self.assertFalse(gh.already_reported(1, SHA, "30 INT", "me"))  # the GER result is not the INT one
            self.assertTrue(gh.already_reported(1, SHA, "30", "me"))  # an entry without a language: any, as before
            self.assertFalse(gh.already_reported(1, SHA, "29", "me"))
            self.assertFalse(gh.already_reported(1, SHA, "30 GER", "other"))

    def test_an_older_result_without_a_language_counts_for_both(self):
        gh = r.GitHub("o/r", "t")
        reports = [comment(f"tapir-test: AC30 FAIL 4/5 build {SHA[:7]} tapir 1.8.0")]
        with mock.patch.object(r.GitHub, "reports", return_value=reports):
            self.assertTrue(gh.already_reported(1, SHA, "30 GER", "me"))
            self.assertTrue(gh.already_reported(1, SHA, "30 INT", "me"))
            self.assertTrue(gh.already_reported(1, SHA, "30", "me"))

    def test_untested_is_remembered_per_language(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(r.host, "state_dir", return_value=Path(tmp)):
            r.remember_untested(SHA, r.ac_id(GER), "no check runs in German")
            self.assertEqual(r.remembered_untested(SHA, "30 GER"), "no check runs in German")
            self.assertIsNone(r.remembered_untested(SHA, "30 INT"))
            r.remember_untested(SHA, r.ac_id(AC29), "old")  # without a language: the version, as before
            saved = json.loads((Path(tmp) / "untested.json").read_text())[SHA]
            self.assertEqual(saved, {"30 GER": "no check runs in German", "29": "old"})

    def test_the_configured_language_decides_int_and_is_not_overwritten(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(r.host, "state_dir", return_value=Path(tmp)):
            r.remember_language("30 GER")  # an earlier start of the GER Archicad, from before the language was set
            self.assertEqual(r.archicad_language(INT), "INT")
            self.assertEqual(r.archicad_language(GER), "GER")
            self.assertEqual(r.archicad_language({"version": "30"}), "GER")  # without one: its last start, as before

    def test_choose_versions_keeps_both_languages_of_a_version(self):
        pull = {"number": 1, "head": {"ref": "x", "sha": SHA}, "body": "Test on: AC30"}
        planned, why = r.choose_versions(pull, ["30 GER", "30 INT", "29"], [], ["29", "30"], [])
        self.assertEqual(planned, ["30 GER", "30 INT"])
        planned, _ = r.choose_versions({"number": 1, "head": {"ref": "x", "sha": SHA}}, ["30 GER", "30 INT", "29"],
                                       [], ["29"], [])
        self.assertEqual(planned, ["29"])  # no AC30 build: neither language
        planned, _ = r.choose_versions({"number": 1, "head": {"ref": "x", "sha": SHA}}, ["30", "29"], [],
                                       ["29", "30"], [])
        self.assertEqual(planned, ["30", "29"])  # without languages: as before

    def test_outcome_and_window_name_the_language(self):
        result = r.outcome({"number": 7, "head": {"sha": SHA}}, INT, "skipped", "why")
        self.assertEqual((result["ac"], result["label"]), ("30 INT", "30 INT"))
        self.assertEqual(r.outcome({"number": 7, "head": {"sha": SHA}}, AC29, "skipped", "why")["ac"], "29")

    def test_the_kept_original_of_two_languages_differs_on_windows(self):
        ger = Path(r"C:\Program Files\Graphisoft\Archicad 30\Add-Ons\TapirAddOn_AC30_Win.apx")
        int_ = Path(r"C:\Program Files\Graphisoft\Archicad 30 INT\Add-Ons\TapirAddOn_AC30_Win.apx")
        self.assertNotEqual(rw.kept_original(ger, "30", "GER"), rw.kept_original(int_, "30", "INT"))


class IntLastTest(unittest.TestCase):
    """Both languages post to the one archicad-test/AC30 status, and its newest result is the version's status: the
    INT result, the only one auto-merge counts, must come last, and both share the version's place, so "k of m"
    counts versions as before and the INT result of the last version is "m of m"."""

    def test_int_comes_after_the_other_languages_of_its_version(self):
        self.assertEqual(r.int_last([INT, GER, AC29]), [GER, INT, AC29])
        self.assertEqual(r.int_last([AC29, INT, GER]), [AC29, GER, INT])
        unnamed = {"version": "30", "archicadExe": "x"}
        self.assertEqual(r.int_last([INT, unnamed]), [unnamed, INT])

    def test_one_archicad_per_version_keeps_its_order(self):
        ac27 = {"version": "27", "archicadExe": "x"}
        self.assertEqual(r.int_last([AC29, {"version": "30", "archicadExe": "y"}, ac27]),
                         [AC29, {"version": "30", "archicadExe": "y"}, ac27])

    def test_both_languages_share_the_place_of_their_version(self):
        own = ["30 GER", "30 INT", "29"]
        self.assertEqual([r.version_place(own, a) for a in own], [(1, 2), (1, 2), (2, 2)])
        self.assertEqual([r.version_place(["30", "29", "27"], a) for a in ("30", "29", "27")],
                         [(1, 3), (2, 3), (3, 3)])  # without languages: as before

    def run_pass(self, archicads: list[dict], reports: dict | None = None) -> list[tuple]:
        tested = []
        gh = mock.Mock()
        gh.login.return_value = "me"
        gh.open_blockers.return_value = {}
        gh.already_reported.return_value = False
        gh.failed_tests.return_value = []
        gh.pull.side_effect = OSError("offline")
        gh.reports.side_effect = lambda number: (reports or {}).get(number, [])
        pulls = [{"number": 1, "title": "t", "body": "", "head": {"sha": "1" * 40}}]

        def test_pull(gh, cfg, p, ac, login, post, every, retest, control, place=None):
            tested.append((r.ac_id(ac), place))
            return r.outcome(p, ac, "tested", "x")
        with tempfile.TemporaryDirectory() as state, \
                mock.patch.object(r.host, "state_dir", return_value=Path(state)), \
                mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r, "GitHub", return_value=gh), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "test_baseline", return_value=None), \
                mock.patch.object(r, "plan_versions", lambda gh, cfg, p, ready, blockers: (ready, "")), \
                mock.patch.object(r, "test_pull", test_pull):
            r.run_pass({"repo": "o/r", "archicads": archicads}, True, log=lambda line: None)
        return tested

    def test_a_pass_tests_int_last_and_counts_versions(self):
        self.assertEqual(self.run_pass([INT, GER, AC29]),
                         [("30 GER", (1, 2)), ("30 INT", (1, 2)), ("29", (2, 2))])

    def test_int_is_last_where_a_previous_head_failed_too(self):
        # its previous head failed on AC30: AC30 is tested first, ahead of the round, still GER before INT, and is
        # the head's first version (plan); AC29 follows as the last
        old = {"user": {"login": "x"}, "body": "tapir-test: AC30 INT FAIL 1/2 build aaaaaaa tapir 2.2.1 (1 of 2 versions)"}
        tested = self.run_pass([AC29, INT, GER], {1: [old]})
        self.assertEqual(tested, [("30 GER", (1, 2)), ("30 INT", (1, 2)), ("29", (2, 2))])

    def test_the_last_version_in_two_languages_is_m_of_m_for_both(self):
        self.assertEqual(self.run_pass([AC29, INT, GER]),
                         [("29", (1, 2)), ("30 GER", (2, 2)), ("30 INT", (2, 2))])

    def test_a_combined_build_member_gets_one_place_per_version(self):
        gh = mock.Mock()
        gh.build_state.return_value = {"versions": ["29", "30"]}
        gh._pages.return_value = [{"filename": "archicad-addon/Sources/X.cpp"}]
        labelled = {7: {"number": 7, "head": {"ref": "x", "sha": SHA}, "body": ""}}
        versions = ["30 GER", "30 INT", "29"]
        for ac, place in ((GER, (1, 2)), (INT, (1, 2)), (AC29, (2, 2))):
            places = r.member_places(gh, labelled, [7], {7: set()}, [7], [], {"sha": SHA}, ac, (9, 9), versions=versions)
            self.assertEqual(places, {7: place}, r.ac_id(ac))


if __name__ == "__main__":
    unittest.main()
