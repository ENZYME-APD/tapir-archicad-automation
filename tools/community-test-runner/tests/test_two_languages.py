"""One Archicad version in two languages on one computer (#4003): Archicad 30 GER and Archicad 30 INT, each its
own entry in runner.json, its own add-on list, and its own result, the INT one first."""
from __future__ import annotations

import plistlib
import sys
import tempfile
import unittest
import unittest.mock
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))
import runner_macos as rm  # noqa: E402
import runner_windows as rw  # noqa: E402
import tapir_test_runner as r  # noqa: E402
from test_friendly import FakeRegistry  # noqa: E402
from test_macos import FakePreferences  # noqa: E402

KEYS = r"Software\GRAPHISOFT\Archicad"
INT_KEY = KEYS + r"\Archicad 30.0.0 INT R1\Add-On Manager"
GER_KEY = KEYS + r"\ARCHICAD 30.0.0 GER R1\Add-On Manager"


def windows_archicad(root: Path, name: str) -> None:
    folder = root / name
    (folder / "Defaults" / "Archicad").mkdir(parents=True)
    (folder / "Defaults" / "Archicad" / "Archicad Template.tpl").write_bytes(b"")
    (folder / "Archicad.exe").write_bytes(b"")


class FindArchicadsTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)

    def tearDown(self):
        self.tmp.cleanup()

    def test_a_language_in_a_name(self):
        self.assertEqual(rw.language_in("Archicad 29 R1 INT"), "INT")
        self.assertEqual(rw.language_in("ARCHICAD 24 ger"), "GER")
        self.assertEqual(rw.language_in("Archicad 30 R1"), "")
        self.assertEqual(rw.language_in("Archicad 30"), "")

    def test_finds_both_languages_of_one_version_the_int_one_first(self):
        windows_archicad(self.root, "Archicad 30 GER")
        windows_archicad(self.root, "Archicad 30 INT")
        windows_archicad(self.root, "Archicad 29")
        found = rw.find_archicads(str(self.root))
        self.assertEqual([(a["version"], a.get("language")) for a in found], [("30", "INT"), ("30", "GER"), ("29", None)])
        self.assertEqual([r.ac_id(a) for a in found], ["30 INT", "30 GER", "29"])

    def test_one_archicad_of_a_version_keeps_no_language_as_before(self):
        windows_archicad(self.root, "Archicad 30 INT")
        found = rw.find_archicads(str(self.root))
        self.assertEqual([(a["version"], "language" in a) for a in found], [("30", False)])

    def test_two_of_a_version_that_nothing_tells_apart_keep_the_first(self):
        windows_archicad(self.root / "C", "Archicad 30")
        windows_archicad(self.root / "D", "Archicad 30")
        programs = [("Archicad 30 R1", str(self.root / "C" / "Archicad 30")),
                    ("Archicad 30 R1", str(self.root / "D" / "Archicad 30"))]
        with unittest.mock.patch.object(rw, "installed_programs", return_value=programs), \
             unittest.mock.patch.object(rw, "graphisoft_folder", return_value=[]):
            found = rw.find_archicads()
        self.assertEqual([(a["archicadExe"], "language" in a) for a in found],
                         [(str(self.root / "C" / "Archicad 30" / "Archicad.exe"), False)])

    def test_installed_programs_name_the_language(self):
        windows_archicad(self.root, "AC30-1")
        windows_archicad(self.root, "AC30-2")
        programs = [("Archicad 30 R1 GER", str(self.root / "AC30-1")), ("Archicad 30 R1 INT", str(self.root / "AC30-2"))]
        with unittest.mock.patch.object(rw, "installed_programs", return_value=programs), \
             unittest.mock.patch.object(rw, "graphisoft_folder", return_value=[]):
            found = rw.find_archicads()
        self.assertEqual([(a["language"], Path(a["archicadExe"]).parent.name) for a in found],
                         [("INT", "AC30-2"), ("GER", "AC30-1")])

    def test_macos_finds_both_languages(self):
        for name in ("Archicad 30 GER", "Archicad 30 INT"):
            app = self.root / name / f"{name}.app" / "Contents"
            (app / "MacOS").mkdir(parents=True)
            (app / "Info.plist").write_bytes(plistlib.dumps({"CFBundleExecutable": "Archicad"}))
            (app / "MacOS" / "Archicad").write_bytes(b"")
        found = rm.find_archicads(str(self.root))
        self.assertEqual([r.ac_id(a) for a in found], ["30 INT", "30 GER"])
        self.assertEqual(rm.addon_list(found[1]).addons_folder, self.root / "Archicad 30 GER" / "Add-Ons")


class AddOnListTest(unittest.TestCase):
    """The test build goes into the add-on list of the Archicad that is started, not the other language's."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.registry = FakeRegistry({
            INT_KEY + "\\Include": rw.numbered("Include", ["lan.flat:///C:/a/1.apx", "lan.flat:///C:/a/2.apx"]),
            GER_KEY + "\\Include": rw.numbered("Include", ["lan.flat:///C:/a/1.apx"])})

    def tearDown(self):
        self.tmp.cleanup()

    def test_the_key_of_the_language(self):
        self.assertEqual(rw.manager_key(self.registry, "30", "GER"), GER_KEY)
        self.assertEqual(rw.manager_key(self.registry, "30", "INT"), INT_KEY)
        self.assertEqual(rw.manager_key(self.registry, "30"), INT_KEY)  # without one: the longest list, as before
        self.assertIsNone(rw.manager_key(self.registry, "30", "FRA"))

    def test_each_language_backs_its_list_up_apart(self):
        folder = Path(self.tmp.name)
        ger = rw.AddOnList("30", self.registry, folder, language="GER")
        self.assertEqual(ger.key(), GER_KEY)
        self.assertEqual(ger.backup_file.name, "addon-list-backup-AC30-GER.json")
        self.assertEqual(rw.AddOnList("30", self.registry, folder).backup_file.name, "addon-list-backup-AC30.json")
        with self.assertRaisesRegex(RuntimeError, "Archicad 30 FRA has no Add-On Manager"):
            rw.AddOnList("30", self.registry, folder, language="FRA").key()
        build = folder / "TapirAddOn_AC30_Win.apx"
        ger.install(build)
        self.assertIn(rw.to_url(build), rw.entries(self.registry.read(GER_KEY + "\\Include")))
        self.assertNotIn(rw.to_url(build), rw.entries(self.registry.read(INT_KEY + "\\Include")))
        self.assertTrue(ger.restore())

    def test_macos_domain_and_kept_original_of_the_language(self):
        prefs = FakePreferences({
            "com.graphisoft.AC-ARM 30.0.0 INT v1": {"Add-On Manager": {"Include": {"#1.": "a", "#2.": "b"}}},
            "com.graphisoft.AC-ARM 30.0.0 GER v1": {"Add-On Manager": {"Include": {"#1.": "a"}}}})
        self.assertEqual(rm.manager_domain(prefs, "30", "GER"), "com.graphisoft.AC-ARM 30.0.0 GER v1")
        self.assertEqual(rm.manager_domain(prefs, "30"), "com.graphisoft.AC-ARM 30.0.0 INT v1")
        addon = Path("/Applications/Graphisoft/Archicad 30 GER/Add-Ons/TapirAddOn_AC30_Mac.bundle")
        self.assertEqual(rm.kept_original(addon, "30 GER").parent.name, "AC30-GER")
        self.assertEqual(rm.kept_original(addon, "30").parent.name, "AC30")


class PassTest(unittest.TestCase):
    CFG = {"archicads": [{"version": "30", "language": "GER", "archicadExe": "ger"},
                         {"version": "30", "language": "INT", "archicadExe": "int"},
                         {"version": "29", "archicadExe": "29"}]}

    def test_the_int_archicad_of_a_version_is_tested_first(self):
        self.assertEqual([r.ac_id(a) for a in r.pick_archicads(self.CFG, None)], ["30 INT", "30 GER", "29"])

    def test_a_version_picks_both_languages_and_a_language_one(self):
        self.assertEqual([r.ac_id(a) for a in r.pick_archicads(self.CFG, ["30"])], ["30 INT", "30 GER"])
        self.assertEqual([r.ac_id(a) for a in r.pick_archicads(self.CFG, ["30 ger"])], ["30 GER"])
        self.assertEqual([r.ac_id(a) for a in r.pick_archicads(self.CFG, ["29"])], ["29"])

    def test_two_languages_are_one_version_of_a_plan(self):
        self.assertEqual(r.unique_versions(r.pick_archicads(self.CFG, None)), ["30", "29"])

    def test_the_language_of_an_entry(self):
        with unittest.mock.patch.object(r, "known_language", return_value="GER"):
            self.assertEqual(r.ac_language({"version": "30", "language": "int"}), "INT")
            self.assertEqual(r.ac_language({"version": "30"}), "GER")

    def test_a_result_in_one_language_does_not_stand_for_the_other(self):
        gh = r.GitHub("o/r", "token")
        reports = [{"user": {"login": "tester"}, "body": "tapir-test: AC30 GER FAIL 3/5 build abcdef1 tapir 2.2.1"}]
        ger, int_ = self.CFG["archicads"][0], self.CFG["archicads"][1]
        with unittest.mock.patch.object(r.GitHub, "reports", return_value=reports):
            self.assertTrue(gh.already_reported(1, "abcdef1234", r.ac_id(ger), "tester"))
            self.assertFalse(gh.already_reported(1, "abcdef1234", r.ac_id(int_), "tester"))
            # an entry without a language (one Archicad of the version) counts any result of it, as before
            self.assertTrue(gh.already_reported(1, "abcdef1234", r.ac_id({"version": "30"}), "tester"))


if __name__ == "__main__":
    unittest.main()
