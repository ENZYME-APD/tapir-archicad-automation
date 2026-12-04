"""Tests for a test whose Archicad stops at a dialog while it starts, and for the window's event loop at
the end of a pass. A tester's report (AC25, German): the start showed 'Warnung!', the log named only that
title, the hidden Archicad stayed open, and the window froze after the pass: 'Put my add-on back' greyed
out, Stop now doing nothing, the time standing still. No Archicad needed."""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

TEMPLATE = r"C:\Program Files\GRAPHISOFT\Archicad 25\Grundeinstellungen\Archicad\Archicad 25 Vorlage.tpl"


class GiveUpTest(unittest.TestCase):
    def install(self, alive: set[int]) -> r.Installation:
        ac = {"version": "25", "archicadExe": "Archicad.exe", "blankTemplate": TEMPLATE,
              "addonFile": str(Path(tempfile.gettempdir()) / "x.apx")}
        install = r.Installation(ac, addon_list=object())
        install.before = {5}  # an Archicad the tester runs: never closed
        self.alive = alive
        return install

    def give_up(self, install: r.Installation, said: str, why: str = "showed a dialog instead of answering with Tapir loaded"):
        with mock.patch.object(r, "archicad_pids", side_effect=lambda exe: set(self.alive)), \
                mock.patch.object(r, "kill_process", side_effect=lambda pid: self.alive.discard(pid)) as kill, \
                mock.patch.object(r.time, "sleep"), \
                mock.patch.object(install, "shown", return_value=said):
            return install.give_up(why), kill

    def test_says_what_the_dialog_says_and_which_template_and_closes_only_its_archicad(self):
        text, kill = self.give_up(self.install({5, 9}), "; Archicad shows 'Warnung!: Grundriss kann nicht gelesen werden.'")
        kill.assert_called_once_with(9)
        self.assertEqual(self.alive, {5})
        self.assertIn("Grundriss kann nicht gelesen werden", text)
        self.assertIn(TEMPLATE, text)
        self.assertIn("puts your own Tapir back", text)
        self.assertNotIn("run 'restore'", text)

    def test_add_ons_that_could_not_be_loaded_point_to_1150(self):
        text, _ = self.give_up(self.install({9}), "; Archicad shows 'Some add-ons could not be loaded'")
        self.assertIn("#1150", text)

    def test_an_archicad_that_cannot_be_closed_says_how_to_get_the_add_on_back(self):
        install = self.install({9})
        with mock.patch.object(r, "archicad_pids", return_value={5, 9}), mock.patch.object(r, "kill_process"), \
                mock.patch.object(r.time, "sleep"), mock.patch.object(r.time, "monotonic", side_effect=list(range(0, 400, 5))), \
                mock.patch.object(install, "shown", return_value=""):
            text = install.give_up("did not answer with Tapir loaded within 300 s")
        self.assertIn("close it yourself", text)
        self.assertIn("Put my add-on back", text)
        self.assertIn("python tapir_test_runner.py restore", text)

    def test_the_start_gives_up_on_a_dialog_and_the_add_on_is_put_back(self):
        """run_installed: Archicad is closed by give_up, so the finally puts the add-on back at once."""
        install = mock.Mock()
        install.own_version.return_value = None
        install.start.side_effect = RuntimeError("Archicad 25 showed a dialog ...")
        with mock.patch.object(r, "Installation", return_value=install), \
                mock.patch.object(r, "crash_reporters", return_value=set()), \
                mock.patch.object(r, "archicad_running", return_value=False):
            with self.assertRaisesRegex(RuntimeError, "showed a dialog"):
                r.run_installed({"version": "25", "archicadExe": "x"}, Path("b.apx"), [])
        install.restore.assert_called_once()


class WindowEventsTest(unittest.TestCase):
    def setUp(self):
        try:
            import runner_gui
        except ImportError:  # no tkinter here
            self.skipTest("tkinter is not installed")
        self.gui = runner_gui

    def window(self):
        fake = mock.Mock()
        fake.events = self.gui.queue.Queue()
        fake.busy, fake.progress, fake.trying = False, {}, None
        fake.paused.get.return_value = True
        fake.handle = lambda kind, value: self.gui.RunnerWindow.handle(fake, kind, value)
        return fake

    def test_the_end_of_a_pass_clears_the_bar(self):
        fake = self.window()
        self.gui.RunnerWindow.handle(fake, "progress", None)
        fake.show_progress.assert_called_once_with(None)

    def test_the_window_keeps_taking_events_after_one_fails(self):
        fake = self.window()
        fake.show_tapir.side_effect = ValueError("broken")
        for event in (("progress", {"tapir": {"ac": "25"}}), ("progress", None), ("done", None)):
            fake.events.put(event)
        self.gui.RunnerWindow.pump(fake)
        fake.root.after.assert_called_once_with(500, fake.pump)  # it comes back
        fake.set_buttons.assert_called_once_with("normal")  # 'done' still reached: buttons on again
        self.assertIn("could not show 'progress'", fake.log.call_args_list[0][0][0])


if __name__ == "__main__":
    unittest.main()
