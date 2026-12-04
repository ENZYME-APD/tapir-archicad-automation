"""Tests for setup-free installation (Archicad's add-on list), the recorder and the short output."""
from __future__ import annotations

import itertools
import json
import os
import sys
import tempfile
import unittest
import unittest.mock
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))
import runner_record as rec  # noqa: E402
import runner_windows as rw  # noqa: E402
import tapir_test_runner as r  # noqa: E402
from test_runner import FakeArchicad  # noqa: E402

KEY = r"Software\GRAPHISOFT\Archicad\Archicad 30.0.0 INT R1\Add-On Manager"


class FakeRegistry(rw.Registry):
    def __init__(self, keys: dict[str, dict[str, list]]):
        self.keys = {k: {n: list(v) for n, v in values.items()} for k, values in keys.items()}

    def subkeys(self, path):
        prefix = path + "\\"
        return sorted({k[len(prefix):].split("\\")[0] for k in self.keys if k.startswith(prefix)})

    def read(self, path):
        return {n: list(v) for n, v in self.keys.get(path, {}).items()}

    def write(self, path, values):
        self.keys[path] = {n: list(v) for n, v in values.items()}


class AddOnListTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        root = Path(self.tmp.name)
        self.addons = root / "Add-Ons"
        (self.addons / "Tapir").mkdir(parents=True)
        (self.addons / "Tapir" / "TapirAddOn_AC30_Win.apx").write_bytes(b"release")
        self.own = root / "dev" / "TapirAddOn_AC30_Win.apx"
        self.other = root / "Other.apx"
        self.registry = FakeRegistry({
            KEY: {"Actual Path": [str(self.addons), 1]},
            KEY + "\\Include": rw.numbered("Include", [rw.to_url(self.other), rw.to_url(self.own)]),
            KEY + "\\Disable": rw.numbered("Disable", []),
            r"Software\GRAPHISOFT\Archicad\Archicad 29.0.0 INT R1\Add-On Manager\Include": rw.numbered("Include", [])})
        self.original = json.dumps(self.registry.keys, sort_keys=True)
        self.list = rw.AddOnList("30", self.registry, root)

    def tearDown(self):
        self.tmp.cleanup()

    def test_finds_the_version_key_and_its_tapirs(self):
        self.assertEqual(rw.manager_key(self.registry, "30"), KEY)
        self.assertEqual(set(self.list.tapirs()), {self.own, self.addons / "Tapir" / "TapirAddOn_AC30_Win.apx"})

    def test_a_key_in_capitals_is_found_too(self):
        upper = r"Software\GRAPHISOFT\Archicad\ARCHICAD 25.0.0 GER R1\Add-On Manager"
        registry = FakeRegistry({upper + "\\Include": rw.numbered("Include", [rw.to_url(self.own)])})
        self.assertEqual(rw.manager_key(registry, "25"), upper)
        with self.assertRaisesRegex(RuntimeError, "open Options > Add-On Manager once"):
            rw.AddOnList("26", registry, Path(self.tmp.name)).key()

    def test_install_loads_only_the_build_and_restore_puts_everything_back(self):
        build = Path(self.tmp.name) / "runner" / "TapirAddOn_AC30_Win.apx"
        self.list.install(build)
        include = rw.entries(self.registry.read(KEY + "\\Include"))
        disable = rw.entries(self.registry.read(KEY + "\\Disable"))
        self.assertEqual(include, [rw.to_url(self.other), rw.to_url(build)])
        self.assertEqual(disable, [rw.to_url(self.addons / "Tapir" / "TapirAddOn_AC30_Win.apx")])
        self.assertEqual(self.registry.read(KEY + "\\Include")["Include Number"][0], "2")
        with self.assertRaises(RuntimeError):  # a second install before restoring would lose the backup
            self.list.install(build)
        self.assertTrue(self.list.restore())
        self.assertEqual(json.dumps(self.registry.keys, sort_keys=True), self.original)
        self.assertFalse(self.list.restore())

    def collision_list(self, version: str, in_folder: bool) -> rw.AddOnList:
        key = KEY.replace("30.0.0 INT", f"{version}.0.0 GER")
        folder = Path(self.tmp.name) / f"AC{version}"
        (folder / "Sonstiges").mkdir(parents=True)
        if in_folder:
            (folder / "Sonstiges" / f"TapirAddOn_AC{version}_Win.apx").write_bytes(b"release")
        (folder / "Sonstiges" / f"TapirAddOn_AC{version}_Win.apx.bak-1").write_bytes(b"old")
        self.registry.keys[key] = {"Actual Path": [str(folder), 1]}
        self.registry.keys[key + "\\Include"] = rw.numbered("Include", [] if in_folder else [rw.to_url(self.own)])
        self.registry.keys[key + "\\Disable"] = rw.numbered("Disable", [])
        return rw.AddOnList(version, self.registry, Path(self.tmp.name))

    def test_up_to_ac28_a_tapir_in_the_addons_folder_is_swapped_not_listed(self):
        ac28 = self.collision_list("28", in_folder=True)
        self.assertEqual([p.name for p in ac28.swap_files()], ["TapirAddOn_AC28_Win.apx"])
        before = json.dumps(self.registry.keys, sort_keys=True)
        with self.assertRaisesRegex(RuntimeError, "addonFile"):
            ac28.install(Path(self.tmp.name) / "build.apx")
        self.assertEqual(json.dumps(self.registry.keys, sort_keys=True), before)
        self.assertFalse(ac28.backup_file.exists())
        self.assertEqual(self.list.swap_files(), [])  # the add-on list worked on AC30 (#1088)

    def test_up_to_ac28_a_tapir_only_in_the_list_still_uses_the_list(self):
        ac26 = self.collision_list("26", in_folder=False)
        self.assertEqual(ac26.swap_files(), [])
        ac26.install(Path(self.tmp.name) / "build.apx")
        self.assertTrue(ac26.restore())

    def test_a_list_left_changed_by_1150_still_shows_the_file_to_swap(self):
        ac28 = self.collision_list("28", in_folder=True)
        tapir = ac28.swap_files()[0]
        key = KEY.replace("30.0.0 INT", "28.0.0 GER")
        # what the earlier runner left after the dialog: the folder Tapir on Disable, the backup pending
        ac28.backup_file.write_text(json.dumps({"key": key, "lists": {
            "Include": self.registry.read(key + "\\Include"), "Disable": self.registry.read(key + "\\Disable")}}))
        self.registry.write(key + "\\Disable", rw.numbered("Disable", [rw.to_url(tapir)]))
        self.assertEqual(ac28.swap_files(), [tapir])

    def test_every_tapir_in_the_addons_folder_is_found(self):
        ac28 = self.collision_list("28", in_folder=True)
        (Path(self.tmp.name) / "AC28" / "Tapir").mkdir()
        (Path(self.tmp.name) / "AC28" / "Tapir" / "TapirAddOn_AC28_Win.apx").write_bytes(b"second")
        self.assertEqual(len(ac28.swap_files()), 2)

    def test_restore_works_from_a_new_process(self):
        self.list.install(Path(self.tmp.name) / "b.apx")
        fresh = rw.AddOnList("30", self.registry, Path(self.tmp.name))
        self.assertTrue(fresh.restore())
        self.assertEqual(json.dumps(self.registry.keys, sort_keys=True), self.original)

    def test_backup_copies_are_not_tapirs(self):
        (self.addons / "Tapir" / "TapirAddOn_AC30_Win.apx.bak-153").write_bytes(b"old")
        self.assertEqual(set(self.list.tapirs()), {self.own, self.addons / "Tapir" / "TapirAddOn_AC30_Win.apx"})
        self.list.install(Path(self.tmp.name) / "runner" / "TapirAddOn_AC30_Win.apx")
        disable = rw.entries(self.registry.read(KEY + "\\Disable"))
        self.assertEqual(disable, [rw.to_url(self.addons / "Tapir" / "TapirAddOn_AC30_Win.apx")])
        self.list.restore()

    def test_finds_templates_in_a_localized_defaults_folder(self):
        root = Path(self.tmp.name) / "Graphisoft"
        for version, defaults, name in (("26", "Grundeinstellungen", "01 Archicad Beispiel-Vorlage.tpl"),
                                        ("30", "Defaults", "00 Archicad INT Template.tpl")):
            folder = root / f"Archicad {version}"
            (folder / defaults / "Archicad").mkdir(parents=True)
            (folder / defaults / "Archicad" / name).write_bytes(b"")
            (folder / "Archicad.exe").write_bytes(b"")
        found = {a["version"]: Path(a["blankTemplate"]).name for a in rw.find_archicads(str(root))}
        self.assertEqual(found, {"26": "01 Archicad Beispiel-Vorlage.tpl", "30": "00 Archicad INT Template.tpl"})

    def test_finds_archicads_installed_anywhere(self):
        elsewhere = Path(self.tmp.name) / "E" / "Apps" / "AC29"
        elsewhere.mkdir(parents=True)
        (elsewhere / "Archicad.exe").write_bytes(b"")
        programs = [("Archicad 29 R1 INT", str(elsewhere)), ("Archicad 30 R1 INT", str(Path(self.tmp.name) / "removed")),
                    ("Archicad Licensing", ""), ("ARCHICAD 24 INT", str(elsewhere))]
        with unittest.mock.patch.object(rw, "installed_programs", return_value=programs), \
             unittest.mock.patch.object(rw, "graphisoft_folder", return_value=[]):
            found = rw.find_archicads()
        self.assertEqual([(a["version"], a["archicadExe"]) for a in found], [("29", str(elsewhere / "Archicad.exe")),
                                                                        ("24", str(elsewhere / "Archicad.exe"))])

    def test_listening_ports_in_a_localized_netstat(self):
        out = ("  TCP    0.0.0.0:19723          0.0.0.0:0              ABHÖREN         45264\n"
               "  TCP    0.0.0.0:19724          0.0.0.0:0              LISTENING       39092\n"
               "  TCP    [::]:19725             [::]:0                 ABHÖREN         45264\n"
               "  TCP    127.0.0.1:19723        127.0.0.1:63357        WARTEND         45264\n")
        self.assertEqual(r.listening_ports(out, {45264}), {19723, 19725})

    def test_powershell_and_netstat_open_no_window(self):
        # Under pythonw (the runner's window) each would flash a terminal, every few seconds while Archicad starts.
        done = unittest.mock.Mock(stdout="")
        with unittest.mock.patch.object(r, "MACOS", False), \
             unittest.mock.patch.object(r.subprocess, "run", return_value=done) as run, \
             unittest.mock.patch.object(r, "archicad_pids", return_value={45264}):
            r.processes()
            r.ports_of("Archicad.exe")
        self.assertEqual([c.args[0][0] for c in run.call_args_list], ["powershell", "netstat"])
        self.assertTrue(all(c.kwargs.get("creationflags") == r.NO_WINDOW for c in run.call_args_list))
        if os.name == "nt":
            self.assertEqual(r.NO_WINDOW, r.subprocess.CREATE_NO_WINDOW)

    @unittest.skipUnless(os.name == "nt", "a Windows path")
    def test_urls_round_trip(self):
        path = Path(r"C:\Users\A B\Tapir #1\TapirAddOn_AC30_Win.apx")
        self.assertEqual(rw.to_url(path), "lan.flat:///C:/Users/A%20B/Tapir%20%231/TapirAddOn_AC30_Win.apx")
        self.assertEqual(rw.from_url(rw.to_url(path)), path)


class InstallationTest(unittest.TestCase):
    """Windows' side, on any system."""

    def setUp(self):
        self.patches = [unittest.mock.patch.object(r, "MACOS", False),
                        unittest.mock.patch.object(r, "host", rw),
                        unittest.mock.patch.object(r, "archicad_running", return_value=False),
                        unittest.mock.patch.object(r, "archicad_pids", return_value={1}),
                        unittest.mock.patch.object(r, "ports_of", return_value=set()),
                        unittest.mock.patch.object(r.subprocess, "Popen"),
                        unittest.mock.patch.object(r, "without_tapir", return_value=None),  # Archicad not answering yet
                        unittest.mock.patch.object(r.time, "sleep"),
                        # The start's limits are on the clock: two looks at it a poll, so a poll a second.
                        unittest.mock.patch.object(r.time, "monotonic", side_effect=itertools.count(0, 0.5).__next__)]
        for p in self.patches:
            p.start()
        self.ac = {"version": "26", "archicadExe": "Archicad.exe", "blankTemplate": "t.tpl", "startTimeout": 30,
                   "addonFile": str(Path(tempfile.gettempdir()) / "TapirAddOn_AC26_Win.apx")}

    def tearDown(self):
        for p in self.patches:
            p.stop()

    def test_a_crash_report_left_open_by_an_earlier_crash_is_not_this_runs(self):
        folder = str(Path(tempfile.gettempdir()) / "Archicad 28")
        exe, reporter = str(Path(folder) / "Archicad.exe"), str(Path(folder) / "GSReport.exe")
        with unittest.mock.patch.object(r, "processes", return_value={7: reporter, 9: exe}):
            before = r.crash_reporters(exe)
            self.assertEqual(before, {7})
            self.assertFalse(r.crash_reporter_running(exe, before))
        with unittest.mock.patch.object(r, "processes", return_value={7: reporter, 8: reporter}):
            self.assertTrue(r.crash_reporter_running(exe, before))

    def test_a_dialog_stops_the_start_and_is_named(self):
        with unittest.mock.patch.object(r, "find_port", return_value=None), \
                unittest.mock.patch.object(rw, "dialogs", return_value=["Archicad-Umgebung"]) as dialogs, \
                self.assertRaisesRegex(RuntimeError, "Archicad-Umgebung.*1150"):
            r.Installation(self.ac).start()
        # A poll a second for DIALOG_SECONDS (the first one sees it at 0 s), not the whole startTimeout, then its text.
        self.assertEqual(dialogs.call_count, r.DIALOG_SECONDS + 2)

    def test_hidden_starts_on_the_runners_desktop_and_closes_it_at_a_dialog(self):
        # hidden() itself, not os.name: an os.name of "nt" makes every Path a WindowsPath elsewhere.
        with unittest.mock.patch.object(r, "find_port", return_value=None), \
                unittest.mock.patch.object(r.Installation, "hidden", return_value=True), \
                unittest.mock.patch.object(rw, "start_hidden") as start_hidden, \
                unittest.mock.patch.object(rw, "dialogs", return_value=["Lizenz"]), \
                self.assertRaisesRegex(RuntimeError, "'Lizenz'.*The runner closed it and puts your own Tapir back"):
            r.Installation(dict(self.ac, hidden=True)).start()
        start_hidden.assert_called_once_with(["Archicad.exe", "t.tpl"])
        r.subprocess.Popen.assert_not_called()

    def test_in_place_names_the_testers_tapir_and_a_test_build_in_its_place(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        own, build = Path(tmp.name) / "TapirAddOn_AC26_Win.apx", Path(tmp.name) / "build" / "TapirAddOn_AC26_Win.apx"
        build.parent.mkdir()
        own.write_bytes(b"own 2.0.0")
        build.write_bytes(b"build 2.0.3")
        ac = dict(self.ac, addonFile=str(own))
        version = lambda p: Path(p).read_bytes().split()[1].decode()  # noqa: E731 - the file says its version
        with unittest.mock.patch.object(rw, "addon_version", side_effect=version):
            install = r.Installation(ac)
            self.assertEqual(install.in_place(), {"ac": "26", "own": "2.0.0", "test": None})
            install.install(build)
            self.assertEqual(install.in_place(), {"ac": "26", "own": "2.0.0", "test": "2.0.3"})
            install.restore()
            self.assertEqual(install.in_place(), {"ac": "26", "own": "2.0.0", "test": None})

    def test_a_test_reports_the_build_then_the_testers_tapir_back(self):
        reports: list[dict] = []
        fake = unittest.mock.Mock(own_version=unittest.mock.Mock(return_value="2.0.0"), start_seconds=41.25,
                                  start_missed=40.3, quit=unittest.mock.Mock(return_value=None))
        with unittest.mock.patch.object(r, "Installation", return_value=fake), \
                unittest.mock.patch.object(r, "addon_version", return_value="2.0.3"), \
                unittest.mock.patch.object(r, "archicad_running", side_effect=[True, False]), \
                unittest.mock.patch.object(r, "archicad_label", return_value="26 INT"), \
                unittest.mock.patch.object(r, "run_checks", return_value=([], "2.0.3")), \
                unittest.mock.patch.object(r, "processes", return_value={}):
            rows, _, _ = r.run_installed(self.ac, Path("build.apx"), [], r.Control(reports.append))
        self.assertEqual(rows, [r.start_row(41.25, 40.3)])
        self.assertEqual([x["tapir"] for x in reports if "tapir" in x],
                         [{"ac": "26", "own": "2.0.0", "test": "2.0.3"}, {"ac": "26", "own": "2.0.0", "test": None}])
        self.assertLess(next(i for i, x in enumerate(reports) if x.get("phase") == "restoring"),
                        next(i for i, x in enumerate(reports) if x.get("tapir", {}).get("test", 1) is None))

    def test_the_window_says_which_tapir_is_in_place(self):
        try:
            import runner_gui
        except ImportError:  # no tkinter here
            self.skipTest("tkinter is not installed")
        own = {"ac": "30", "own": "2.0.0", "test": None}
        test = {"ac": "30", "own": "2.0.0", "test": "2.0.3"}
        self.assertEqual(runner_gui.tapir_line(own, busy=False), "AC30: your Tapir 2.0.0")
        self.assertEqual(runner_gui.tapir_line(test, busy=True, number=3230),
                         "AC30: the test build 2.0.3 of #3230 while the test runs; your Tapir 2.0.0 comes back after it")
        self.assertIn("'Put my add-on back' brings back your Tapir 2.0.0", runner_gui.tapir_line(test, busy=False))
        self.assertEqual(runner_gui.tapir_line(dict(own, own=None), busy=False), "AC30: your own Tapir")

    def test_the_start_is_timed_from_starting_archicad_to_tapir_answering(self):
        clock = iter([100.0, 100.0, 141.25])  # started, then found at the first poll

        class Answering:
            def __init__(self, port):
                self.port = port

            def alive(self):
                return True

            def __call__(self, command, params, timeout=0):
                return {}
        with unittest.mock.patch.object(r.time, "monotonic", side_effect=lambda: next(clock, 141.25)), \
                unittest.mock.patch.object(r, "find_port", return_value=19723), \
                unittest.mock.patch.object(r, "Tapir", Answering), \
                unittest.mock.patch.object(r, "archicad_version", return_value="26"):
            install = r.Installation(self.ac)
            self.assertIsNone(install.start_seconds)
            install.start()
        self.assertAlmostEqual(install.start_seconds, 41.25)
        self.assertIsNone(install.start_missed)  # found at the first look

    def test_a_poll_reads_the_processes_and_ports_once_and_the_miss_before_it_is_kept(self):
        # Each is a child process on Windows (PowerShell, netstat) that competes with the start it times: once a
        # poll, the processes only every PROCESS_POLL seconds, never once per port.
        clock = iter([0.0, 0.0, 0.0, 40.0, 40.2, 40.5, 41.25])  # started, end, loop; a miss at 40, then found

        class Answering:
            def __init__(self, port):
                self.port = port

            def alive(self):
                return True
        r.archicad_pids.reset_mock()
        with unittest.mock.patch.object(r.time, "monotonic", side_effect=lambda: next(clock)), \
                unittest.mock.patch.object(r, "ports_of", return_value={19723, 19730}) as ports, \
                unittest.mock.patch.object(r, "find_port", side_effect=[None, 19723]) as find, \
                unittest.mock.patch.object(rw, "dialogs", return_value=[]), \
                unittest.mock.patch.object(r, "Tapir", Answering), \
                unittest.mock.patch.object(r, "archicad_version", return_value="26"):
            install = r.Installation(self.ac)
            install.start()
        self.assertAlmostEqual(install.start_seconds, 41.25)
        self.assertAlmostEqual(install.start_missed, 40.0)
        self.assertEqual(ports.call_count, 2)  # one netstat a poll
        self.assertEqual(r.archicad_pids.call_count, 2)  # before the start, then once for both polls
        self.assertEqual(find.call_args.args, ("26", [19723, 19730]))  # its own ports only, no netstat per port
        self.assertIn("it had not answered at 40.0 s", r.start_row(install.start_seconds, install.start_missed)["detail"])

    def test_find_port_lists_the_ports_once_not_once_per_port(self):
        with unittest.mock.patch.object(r, "ports_of", return_value={19725}) as ports, \
                unittest.mock.patch.object(r, "Tapir", return_value=unittest.mock.Mock(side_effect=r.TapirError("no"))):
            self.assertIsNone(r.find_port("26", r.PORTS, "Archicad.exe"))
        self.assertEqual(ports.call_count, 1)  # was once per port in PORTS: 21 netstats and process lists

    def test_no_administrator_rights_is_said_plainly(self):
        with unittest.mock.patch.object(r.shutil, "copy2", side_effect=PermissionError(13, "Access is denied")), \
                self.assertRaisesRegex(RuntimeError, "administrator"):
            r.Installation(self.ac).install(Path("build.apx"))


def tapir_call(command, params):
    return {"command": "API.ExecuteAddOnCommand", "parameters": {
        "addOnCommandId": {"commandNamespace": "TapirCommand", "commandName": command}, "addOnCommandParameters": params}}


class UuidArchicad(FakeArchicad):
    def __init__(self, **kw):
        super().__init__(**kw)
        self.ids = (f"00000000-0000-0000-0000-{i:012d}" for i in itertools.count(1))


class RecorderTest(unittest.TestCase):
    def recorded(self):
        g = "AAAAAAAA-0000-0000-0000-000000000001"
        wall = {"wallsData": [{"begCoordinate": {"x": 0, "y": 0}, "endCoordinate": {"x": 3, "y": 0}}]}
        return [
            (tapir_call("GetAddOnVersion", {}), {"succeeded": True, "result": {"addOnCommandResponse": {"version": "1.7.2"}}}),
            (tapir_call("CreateWalls", wall), {"succeeded": True, "result": {"addOnCommandResponse": {"elements": [{"elementId": {"guid": g}}]}}}),
            (tapir_call("GetElementsByType", {"elementType": "Wall"}),
             {"succeeded": True, "result": {"addOnCommandResponse": {"elements": [{"elementId": {"guid": g}}]}}}),
            (tapir_call("DeleteElements", {"elements": [{"elementId": {"guid": g}}]}),
             {"succeeded": True, "result": {"addOnCommandResponse": {"executionResults": [{"success": True}]}}}),
            ({"command": "API.ExecuteAddOnCommand", "parameters": {"addOnCommandId": {"commandNamespace": "Other", "commandName": "X"}}},
             {"succeeded": True, "result": {}}),
        ]

    def test_builds_steps_with_saved_guids_and_expectations(self):
        check = rec.build_check(self.recorded(), "walls")
        steps = check["steps"]
        self.assertEqual([s["command"] for s in steps], ["CreateWalls", "GetElementsByType", "DeleteElements"])
        self.assertEqual(steps[0]["save"], {"g1": "elements[0].elementId.guid"})
        self.assertNotIn("creates", steps[0])
        self.assertFalse(steps[1]["creates"])
        self.assertIn({"path": "elements", "len": 1}, steps[1]["expect"])
        self.assertEqual(steps[2]["params"], {"elements": [{"elementId": {"guid": "${g1}"}}]})
        self.assertIn({"path": "executionResults[0].success", "eq": True}, steps[2]["expect"])

    def test_a_recorded_check_replays(self):
        rows = r.CheckRun(UuidArchicad(), rec.build_check(self.recorded(), "walls")).run()
        self.assertTrue(rows)
        self.assertTrue(all(row["ok"] for row in rows), rows)


class OutputTest(unittest.TestCase):
    rows = [{"check": "c", "step": "s", "what": "w", "ok": True, "detail": "d"},
            {"check": "c", "step": "s2", "what": "x.y", "ok": False, "detail": "1 (want == 2)"}]

    def test_brief_is_the_verdict_and_failures(self):
        self.assertEqual(r.brief(self.rows, "30", "1.7.2", "abcdef123"),
                         "AC30 FAIL 1/2 build abcdef1 tapir 1.7.2\n  x c / s2 / x.y: 1 (want == 2)")

    def test_brief_caps_the_failures(self):
        many = [dict(self.rows[1], step=str(i)) for i in range(8)]
        self.assertTrue(r.brief(many, "30", "1", "s", max_failures=3).endswith("... 5 more failures"))

    def test_forks_need_trust(self):
        cfg = dict(r.DEFAULTS, trustedForks=["me"])
        pull = {"number": 1, "head": {"sha": "abc", "repo": {"full_name": "someone/tapir"}}}
        result = r.test_pull(None, cfg, pull, {"version": "30"}, "me", post=False)
        self.assertEqual(result["state"], "skipped")
        self.assertIn("someone's fork", result["text"])
        self.assertEqual(r.fork_owner(cfg, {"head": {"repo": None}}), "deleted fork")
        self.assertIsNone(r.fork_owner(cfg, {"head": {"repo": {"full_name": cfg["repo"]}}}))


if __name__ == "__main__":
    unittest.main()
