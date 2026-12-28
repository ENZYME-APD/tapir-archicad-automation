"""Hot swapping (runner_hotswap): the next test's build in an Archicad that is already open. When it is used, when a
fresh Archicad is started instead, that a failure after a swap is decided by a fresh one, and that nothing is ever sent
to an Archicad the runner did not start."""
from __future__ import annotations

import copy
import ctypes
import json
import os
import shutil
import sys
import tempfile
import time
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))
import runner_hotswap as hs  # noqa: E402
import runner_parallel as rp  # noqa: E402
import tapir_test_runner as r  # noqa: E402
from test_parallel import Case  # noqa: E402

MARK = {kind: [("1", "a")] for kind in hs.MARKED_ATTRIBUTES} | {
    "stories": [(0, "Ground", 0.0)], "layouts": ["A"], "elements": 0, "untitled": True}


class Archicads:
    """What the open Archicads answer. Every command that reaches one is noted with its port."""

    def __init__(self):
        self.sent: list[tuple[int, str]] = []
        self.answers: dict[str, dict] = {}
        self.mark = copy.deepcopy(MARK)
        self.builds: dict[int, int] = {}
        self.running: dict[int, int] = {}  # port -> process id

    def tapir(self, port: int, host: str = ""):
        archicads = self

        class Fake:
            url = f"http://127.0.0.1:{port}"

            def __call__(self, command, params=None, timeout=0):
                if command == "API.ExecuteAddOnCommand":
                    command = params["addOnCommandId"]["commandName"]
                archicads.sent.append((port, command))
                if port not in archicads.running:
                    raise r.TapirError(f"no answer on {port}")
                if command in archicads.answers:
                    return archicads.answers[command]
                if command == "LoadEngine":
                    archicads.builds[port] = archicads.builds.get(port, 1) + 1
                    return {"loaded": True, "engine": archicads.builds[port], "gone": []}
                if command == "QuitArchicad":
                    archicads.quit(port)
                return {"NewProject": {"success": True}, "API.GetProductInfo": {"buildNumber": 3001}}.get(command, {})

            def alive(self):
                return port in archicads.running
        return Fake()

    def quit(self, port):
        self.pids.discard(self.running.pop(port))


class HotSwapCase(Case):
    def setUp(self):
        super().setUp()
        self.open = Archicads()
        self.open.pids = self.windows.pids
        loader = self.folder / "loader.apx"
        loader.write_text("loader")

        def base_start(install, control=r.NO_CONTROL, close_dialogs=False):
            install.launch()
            port = 19700 + install.pid
            self.open.running[port] = install.pid
            return self.open.tapir(port)
        for patch in [mock.patch.object(r, "Tapir", self.open.tapir), mock.patch.object(hs, "loader_file", return_value=loader),
                      mock.patch.object(hs, "copy_resources"),
                      mock.patch.object(hs, "project_mark", side_effect=lambda send: copy.deepcopy(self.open.mark)),
                      mock.patch.object(r, "close_dialogs_by_themselves"), mock.patch.object(hs, "memory_gb", return_value=2.0),
                      mock.patch.object(r.Installation, "start", base_start),
                      mock.patch.object(r.Installation, "shown", return_value=""),
                      mock.patch.object(rp, "ports_of_process",
                                        side_effect=lambda pid: {p for p, q in self.open.running.items() if q == pid})]:
            patch.start()
            self.addCleanup(patch.stop)
        self.group = rp.Group(4, hot_swap=True, log=lambda text: self.said.append(text))
        self.said: list[str] = []
        self.control = rp.SlotControl(r.Control(), self.group, 0)

    def session(self, name: str, control=None):
        """One test, as _run_installed goes through it. Returns the Archicad's process id."""
        control = control or self.control
        control.swapped = False
        install = control.installation(self.ac)
        install.install(self.build(name))
        tapir = install.start(control)
        pid = install.pid
        self.assertIsNone(install.quit(tapir, control))
        return pid


class SwapTest(HotSwapCase):
    def test_the_next_test_runs_in_the_archicad_that_stayed_open(self):
        first = self.session("one")
        self.assertFalse(self.control.swapped)
        self.assertEqual(self.session("two"), first)
        self.assertTrue(self.control.swapped)
        self.assertEqual((self.windows.loaded, self.addon.read_text()), ({first: "loader"}, "own"))
        self.group.close_open()
        self.assertEqual((self.windows.pids, self.group.open), (set(), []))

    def test_the_loader_is_told_which_build_to_start_with_and_nobody_else_is(self):
        import os
        seen = []
        with mock.patch.object(rp.runner_windows, "start_hidden",
                               lambda a: (seen.append(os.environ.get("TAPIR_HOTSWAP_ENGINE")), self.windows.popen(a).pid)[1]):
            self.session("one")
        self.assertTrue(seen[0].endswith("one.apx"))
        self.assertNotIn("TAPIR_HOTSWAP_ENGINE", os.environ)

    def fresh_because(self, words: str):
        first = self.session("one")
        second = self.session("two")
        self.assertNotEqual(first, second)
        self.assertNotIn(first, self.windows.pids, "the one that does not fit is closed")
        self.assertFalse(self.control.swapped)
        self.assertIn(words, " ".join(self.said))

    def test_a_build_that_changes_what_a_command_accepts(self):
        self.open.answers["LoadEngine"] = {"loaded": True, "engine": 2, "restartNeeded": "1 command(s) changed their schema"}
        self.fresh_because("changed their schema")

    def test_a_build_with_fewer_commands(self):
        self.open.answers["LoadEngine"] = {"loaded": True, "engine": 2, "gone": ["TapirCommand/Old"]}
        self.fresh_because("commands less")

    def test_no_new_project(self):
        self.open.answers["NewProject"] = {"success": False}
        self.fresh_because("no new project")

    def test_a_new_project_from_another_template_than_a_fresh_start_opens(self):
        """File > New takes the template of the tester's own New Project settings."""
        first = self.session("one")
        self.open.mark["Layer"] = [("1", "Office layer")]
        self.assertNotEqual(self.session("two"), first)
        self.assertIn("not the one a fresh start opens (Layer)", " ".join(self.said))

    def test_one_that_grew_too_big_or_loaded_too_many_builds(self):
        self.session("one")
        self.assertIn("builds", hs.swap(mock.Mock(**{**vars(self.group.open[0]), "builds": hs.MOST_BUILDS}), Path("x")))
        with mock.patch.object(hs, "memory_gb", return_value=7.0):
            self.assertIn("7.0 GB", hs.swap(self.group.open[0], Path("x")))

    def test_an_archicad_build_nobody_tried_never_swaps(self):
        self.open.answers["API.GetProductInfo"] = {"buildNumber": 4000}
        self.assertNotEqual(self.session("one"), self.session("two"))
        self.assertFalse(self.group.hot_swap)

    def test_main_and_combined_builds_get_the_plain_build_in_a_fresh_archicad(self):
        self.control.fresh = True
        first, second = self.session("one"), self.session("two")
        self.assertEqual([self.windows.loaded[first], self.windows.loaded[second]], ["one", "two"])
        self.assertEqual(self.group.open, [])

    def test_checks_of_what_only_the_first_build_has_get_a_fresh_archicad(self):
        check = self.folder / "palette.json"
        check.write_text(json.dumps({"steps": [{"id": "a", "command": "ShowScriptProgress"}]}), encoding="utf-8")
        self.control.needs_fresh([check])
        self.assertIn("ShowScriptProgress", self.control.why_fresh)
        self.session("one")
        self.assertEqual(self.group.open, [])

    def test_memory_goes_to_a_new_archicad_before_one_that_only_waits(self):
        waiting = self.session("one")
        free = iter([1.0, 9.0, 9.0, 9.0])
        with mock.patch.object(rp, "free_memory_gb", side_effect=lambda: next(free)):
            self.group.wait_for_memory(r.NO_CONTROL)
        self.assertNotIn(waiting, self.windows.pids)


class NoTapirWithTheLoaderTest(HotSwapCase):
    """The build that adds a menu: Archicad started with the loader has no Tapir."""

    def broken(self, *files: str):
        """Archicad starts without Tapir when one of these files is in its place."""
        real = r.Installation.start

        def start(install, control=r.NO_CONTROL, close_dialogs=False):
            tapir = real(install, control, close_dialogs)
            if self.windows.loaded[install.pid] in files:
                self.open.quit(int(tapir.url.rsplit(":", 1)[1]))
                raise RuntimeError("Archicad 30 answers on port 19724, but Tapir does not (Archicad said: no): why")
            return tapir
        return mock.patch.object(r.Installation, "start", start)

    def test_the_test_and_the_rest_of_the_pass_go_on_with_plain_builds(self):
        with self.broken("loader"):
            first, second = self.session("one"), self.session("two")
        self.assertEqual(self.windows.loaded, {101: "loader", first: "one", second: "two"})
        self.assertEqual((self.windows.pids, self.group.open, self.group.hot_swap), (set(), [], False))
        self.assertFalse(self.control.swapped)
        self.assertEqual(self.addon.read_text(), "own")
        self.assertIn("loader-101.log", " ".join(self.said))

    def test_a_loader_that_cannot_be_made_for_the_build(self):
        with mock.patch.object(hs, "copy_resources", side_effect=OSError("no")), mock.patch.object(hs.time, "sleep"):
            self.assertEqual(self.windows.loaded[self.session("one")], "one")
        self.assertEqual(self.addon.read_text(), "own")

    def test_a_build_that_does_not_load_at_all_is_still_reported_and_later_builds_are_swapped(self):
        with self.broken("loader", "one"), self.assertRaisesRegex(RuntimeError, "Tapir does not"):
            self.session("one")
        self.assertEqual((self.windows.pids, self.addon.read_text()), (set(), "own"))
        self.assertEqual(self.session("two"), self.session("three"))


@unittest.skipUnless(os.name == "nt", "Windows only")
class LoaderResourcesTest(unittest.TestCase):
    def test_the_loader_gets_the_resources_of_the_build(self):
        """Python's own files stand in: python.exe has icons, python3.dll has none."""
        def icons(path: Path) -> int:
            return ctypes.windll.shell32.ExtractIconExW(str(path), -1, None, None, 0)
        with tempfile.TemporaryDirectory() as folder:
            loader = Path(folder) / "loader.apx"
            shutil.copyfile(Path(sys.base_prefix) / "python3.dll", loader)
            build = Path(sys.base_prefix) / "python.exe"
            self.assertEqual(icons(loader), 0)
            hs.copy_resources(build, loader)
            self.assertGreater(icons(build), 0)
            self.assertEqual(icons(loader), icons(build))
            os.replace(loader, loader.with_name("again.apx"))  # nothing holds it


class NeverAnotherArchicadTest(HotSwapCase):
    def crashed_and_its_port_taken(self) -> tuple[int, int]:
        """The waiting Archicad crashes, and one the tester opens gets its port."""
        first = self.session("one")
        port = self.group.open[0].port
        self.windows.pids.discard(first)
        self.windows.pids.add(7)
        self.open.running[port] = 7
        self.open.sent.clear()
        return first, port

    def test_nothing_is_sent_to_an_archicad_that_took_the_port(self):
        _, port = self.crashed_and_its_port_taken()
        self.session("two")
        self.assertEqual([c for p, c in self.open.sent if p == port], [])
        self.assertIn(7, self.windows.pids)

    def test_nor_when_the_pass_ends(self):
        _, port = self.crashed_and_its_port_taken()
        self.group.close_open()
        self.assertEqual((self.open.sent, self.windows.pids), ([], {7}))


class SecondLookTest(unittest.TestCase):
    """run_installed: a failure in an Archicad that was already open is decided by a fresh one."""

    def run_installed(self, sessions, swapped=True, names=("a", "b", "c")):
        group = rp.Group(1, hot_swap=True)
        group.reading.acquire()
        control = rp.SlotControl(r.Control(), group, 0)
        ran = []

        def session(ac, build, checks, control, done=None):
            ran.append(([p.name for p in checks], control.fresh))
            control.swapped = swapped and not control.fresh
            return sessions[len(ran) - 1], "3.0.1", "30 INT"
        with mock.patch.object(r, "_run_installed", side_effect=session), mock.patch.object(hs, "why_fresh", return_value=""):
            rows, _, _ = r.run_installed({"version": "30"}, Path("b"), [Path(f"{n}.json") for n in names], control)
        return rows, ran, control

    @staticmethod
    def row(name, ok, detail=""):
        return {"file": f"{name}.json" if name else None, "ok": ok, "what": "x", "detail": detail}

    def test_only_what_failed_runs_again_and_the_fresh_result_counts(self):
        rows, ran, control = self.run_installed([[self.row("a", True), self.row("b", False), self.row("c", True)],
                                                 [self.row("b", True, "fresh")]])
        self.assertEqual(ran, [(["a.json", "b.json", "c.json"], False), (["b.json"], True)])
        self.assertEqual([(x["file"], x["ok"]) for x in rows], [("a.json", True), ("c.json", True), ("b.json", True)])
        self.assertTrue(control.swapped and not control.fresh)

    def test_a_failure_that_stays_is_reported(self):
        rows, _, _ = self.run_installed([[self.row("a", False)], [self.row("a", False, "fresh")]], names=("a",))
        self.assertEqual([x["detail"] for x in rows if x["ok"] is False], ["fresh"])

    def test_everything_runs_again_when_the_failure_belongs_to_no_check(self):
        rows, ran, _ = self.run_installed([[self.row("a", True), self.row(None, False)], [self.row("a", True, "fresh")]])
        self.assertEqual(ran[1], (["a.json", "b.json", "c.json"], True))
        self.assertEqual([x["detail"] for x in rows], ["fresh"])

    def test_nothing_runs_again_when_all_passed_or_archicad_was_fresh(self):
        self.assertEqual(len(self.run_installed([[self.row("a", True)]])[1]), 1)
        self.assertEqual(len(self.run_installed([[self.row("a", False)]], swapped=False)[1]), 1)

    def test_the_result_on_github_says_so(self):
        rows = [{"check": "a", "step": "1", "what": "x", "ok": True, "detail": "", "file": "a.json"}]
        self.assertIn("hot swapping", r.comment_body(rows, "30 INT", "3.0.1", "abc1234", swapped=True))
        self.assertNotIn("hot swapping", r.comment_body(rows, "30 INT", "3.0.1", "abc1234"))


class MarkTest(unittest.TestCase):
    def test_the_mark_tells_another_template_but_not_new_ids(self):
        def send(layer, guid):
            answers = {"GetAttributesByType": {"attributes": [{"index": 1, "name": layer, "attributeId": {"guid": guid}}]},
                       "GetStories": {"stories": [{"index": 0, "name": "Ground", "level": 0}]},
                       "GetNavigatorItemTree": {"navigatorTree": {"rootItem": {"name": "A", "navigatorItemId": {"guid": guid}}}},
                       "API.GetAllElements": {"elements": []}, "GetProjectInfo": {"isUntitled": True}}
            return lambda command, params=None, timeout=0: answers[command]
        self.assertEqual(hs.project_mark(send("Walls", "1")), hs.project_mark(send("Walls", "2")))
        self.assertNotEqual(hs.project_mark(send("Walls", "1")), hs.project_mark(send("Other", "1")))

    def test_the_setting(self):
        self.assertEqual([r.hot_swap({}), r.hot_swap({"hotSwap": True}), r.hot_swap({"hotSwap": True}, False)], [False, True, False])


if __name__ == "__main__":
    unittest.main()
