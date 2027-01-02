"""Tests for Archicad's unsaved work from a crash (AutoSave). A tester's report: with a crashed project
waiting, the Archicad the runner started asked whether to recover it, and the test waited for the
tester. Declining in that dialog deletes the work for good, so the runner does not start that Archicad
and says why. No Archicad needed."""
from __future__ import annotations

import os
import sys
import tempfile
import time
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402


def folder_with_file(path: Path) -> Path:
    (path / "@ODB_Database").mkdir(parents=True)
    (path / "@ODB_Database" / "database.fdb").write_bytes(b"x")
    return path


class AutoSaveTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.home = Path(tmp.name)
        self.graphisoft = self.home / "Graphisoft"
        self.graphisoft.mkdir()
        patcher = mock.patch.object(r.Path, "home", return_value=self.home)
        patcher.start()
        self.addCleanup(patcher.stop)
        self.ac = {"version": "30", "archicadExe": "Archicad.exe", "addonFile": str(self.home / "x.apx")}

    def test_finds_the_folders_of_this_version_that_hold_files(self):
        first = folder_with_file(self.graphisoft / "AutoSave-30")
        second = folder_with_file(self.graphisoft / "AutoSave-30-1")
        folder_with_file(self.graphisoft / "AutoSave-29")  # another Archicad
        folder_with_file(self.graphisoft / "AutoSave-300")
        (self.graphisoft / "AutoSave-30-2").mkdir()  # emptied by a normal quit
        self.assertEqual(r.autosave_folders(self.ac), [first, second])
        self.assertEqual(r.autosave_folders(dict(self.ac, version="3")), [])

    def test_finds_the_folders_archicad_30_names_with_archicad_in_them(self):
        # Archicad 30 on Windows writes AutoSave-Archicad-30, -1 ... (#3850)
        first = folder_with_file(self.graphisoft / "AutoSave-Archicad-30")
        second = folder_with_file(self.graphisoft / "AutoSave-Archicad-30-1")
        folder_with_file(self.graphisoft / "AutoSave-Archicad-29")  # another Archicad
        folder_with_file(self.graphisoft / "AutoSave-Archicad-300")
        folder_with_file(self.graphisoft / "AutoSave-Archicad30")
        (self.graphisoft / "AutoSave-Archicad-30-2").mkdir()  # emptied by a normal quit
        self.assertEqual(r.autosave_folders(self.ac), [first, second])
        moved = folder_with_file(self.home / "Elsewhere" / "AutoSave-Archicad-30")
        self.assertEqual(r.autosave_folders(dict(self.ac, autoSaveFolder=[str(moved)])), [moved])

    def test_a_moved_autosave_folder_is_found_through_the_configuration(self):
        moved = folder_with_file(self.home / "Elsewhere" / "AutoSave-30")
        self.assertEqual(r.autosave_folders(self.ac), [])
        self.assertEqual(r.autosave_folders(dict(self.ac, autoSaveFolder=str(self.home / "Elsewhere"))), [moved])
        self.assertEqual(r.autosave_folders(dict(self.ac, autoSaveFolder=[str(moved)])), [moved])

    def test_no_graphisoft_folder_is_nothing_waiting(self):
        self.graphisoft.rmdir()
        self.assertEqual(r.autosave_folders(self.ac), [])

    def test_the_note_says_what_to_do_and_why(self):
        folder = folder_with_file(self.graphisoft / "AutoSave-30")
        note = r.autosave_note(self.ac, [folder])
        self.assertIn(r.AUTOSAVE_NOTE, note)
        self.assertIn(str(folder), note)
        self.assertIn("declining deletes it for good", note)
        self.assertIn("Start Archicad 30 yourself", note)

    def install(self) -> r.Installation:
        return r.Installation(self.ac, addon_list=object())

    def test_install_refuses_and_touches_nothing(self):
        folder_with_file(self.graphisoft / "AutoSave-30")
        install = self.install()
        with mock.patch.object(r, "archicad_running", return_value=False), mock.patch.object(r, "copy_addon") as copy:
            with self.assertRaisesRegex(RuntimeError, r.AUTOSAVE_NOTE):
                install.install(Path("b.apx"))
        copy.assert_not_called()
        self.assertFalse(install.no_autosave)

    def test_what_the_tests_archicad_left_is_moved_away_not_deleted(self):
        install = self.install()
        with mock.patch.object(r, "archicad_running", return_value=False), mock.patch.object(r, "copy_addon"):
            install.install(Path("b.apx"))
        install.launched = [time.time() - 1]
        left = folder_with_file(self.graphisoft / "AutoSave-30")  # the test's Archicad was closed by force
        state = self.home / "state"
        with mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r.host, "state_dir", return_value=state):
            moved = install.put_away_autosave()
        self.assertFalse(left.exists())
        self.assertEqual(len(moved), 1)
        self.assertTrue((moved[0] / "@ODB_Database" / "database.fdb").exists())
        self.assertEqual(r.autosave_folders(self.ac), [])

    def test_nothing_is_moved_while_an_archicad_runs_or_without_a_clean_install(self):
        left = folder_with_file(self.graphisoft / "AutoSave-30")
        install = self.install()
        with mock.patch.object(r.host, "state_dir", return_value=self.home / "state"):
            self.assertEqual(install.put_away_autosave(), [])  # install did not run: maybe the tester's work
            install.no_autosave = True
            with mock.patch.object(r, "archicad_running", return_value=True):
                self.assertEqual(install.put_away_autosave(), [])  # an Archicad of this version may own it
        self.assertTrue(left.exists())

    def test_a_folder_an_open_archicad_uses_is_not_left_behind(self):
        # Archicad 30 GER is open, Archicad 30 INT is to be tested: both keep AutoSave-Archicad-30*
        in_use = folder_with_file(self.graphisoft / "AutoSave-Archicad-30")
        crashed = folder_with_file(self.graphisoft / "AutoSave-Archicad-30-1")
        for folder in (in_use, crashed):
            (folder / "@Lock.T").write_bytes(b"")
        real_open = open

        def locked(path, *args, **kwargs):
            if Path(path) == in_use / "@Lock.T":
                raise PermissionError(13, "in use")
            return real_open(path, *args, **kwargs)

        with mock.patch.object(r, "open", locked, create=True):
            self.assertEqual(r.autosave_folders(self.ac), [crashed])
        self.assertEqual(r.autosave_folders(self.ac), [in_use, crashed])  # both closed: both left behind

    def test_what_another_language_left_during_the_test_stays(self):
        install = self.install()
        install.no_autosave = True
        install.launched = [time.time() - 1000]
        own = folder_with_file(self.graphisoft / "AutoSave-Archicad-30")
        other = folder_with_file(self.graphisoft / "AutoSave-Archicad-30-1")
        for folder, after in ((own, 20), (other, 600)):
            (folder / "Archicad.TMP").write_bytes(b"")
            os.utime(folder / "Archicad.TMP", (install.launched[0] + after,) * 2)
        with mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r.host, "state_dir", return_value=self.home / "state"):
            moved = install.put_away_autosave()
        self.assertEqual([p.name.endswith("AutoSave-Archicad-30") for p in moved], [True])
        self.assertFalse(own.exists())
        self.assertTrue(other.exists())

    def test_the_last_five_are_kept(self):
        state = self.home / "state"
        keep = state / "autosave-of-tests"
        for i in range(6):
            folder_with_file(keep / f"2026120{i}-000000-AutoSave-30")
        install = self.install()
        install.no_autosave = True
        install.launched = [time.time() - 1]
        folder_with_file(self.graphisoft / "AutoSave-30")
        with mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r.host, "state_dir", return_value=state):
            install.put_away_autosave()
        self.assertEqual(len(list(keep.iterdir())), 5)

    def test_a_pass_skips_that_archicad_and_says_why(self):
        folder_with_file(self.graphisoft / "AutoSave-30")
        logged = []
        with mock.patch.object(r, "get_token", return_value="t"), mock.patch.object(r, "GitHub"), \
                mock.patch.object(r, "restore_all"), mock.patch.object(r, "select_pulls", return_value=[{"number": 1}]), \
                mock.patch.object(r, "pick_archicads", return_value=[self.ac]), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "test_pull") as test_pull:
            r.run_pass({"repo": "o/r", "archicads": [self.ac]}, post=False, log=logged.append)
        test_pull.assert_not_called()
        self.assertTrue(any(line.startswith("AC30 skipped: Archicad 30 " + r.AUTOSAVE_NOTE) for line in logged), logged)

    def test_trying_by_hand_skips_it_too(self):
        folder_with_file(self.graphisoft / "AutoSave-30")
        pull = {"number": 7, "head": {"sha": "abcdef1234"}, "title": "t"}
        with mock.patch.object(r, "fork_owner", return_value=None), \
                mock.patch.object(r, "archicad_running", return_value=False):
            result = r.try_pull(mock.Mock(), {}, pull, self.ac)
        self.assertEqual(result["state"], "skipped")
        self.assertIn(r.AUTOSAVE_NOTE, result["text"])

    def test_a_start_dialog_message_says_how_to_answer_a_recovery(self):
        install = self.install()
        with mock.patch.object(r, "archicad_pids", return_value=set()), mock.patch.object(install, "shown", return_value=""):
            text = install.give_up("showed a dialog instead of answering with Tapir loaded")
        self.assertIn("recovered after a crash, open it and save it", text)
        self.assertIn("autoSaveFolder", text)


class WindowWarningTest(unittest.TestCase):
    def setUp(self):
        try:
            import runner_gui
        except ImportError:  # no tkinter here
            self.skipTest("tkinter is not installed")
        self.gui = runner_gui

    def test_warns_once_per_note(self):
        fake = mock.MagicMock()  # its watchdog.asking() is a context manager
        fake.warned_autosave = set()
        fake.warn_autosave = lambda text: self.gui.RunnerWindow.warn_autosave(fake, text)
        line = "AC30 skipped: Archicad 30 " + r.AUTOSAVE_NOTE + " (C:\\x\\AutoSave-30), so ..."
        with mock.patch.object(self.gui.messagebox, "showwarning") as shown, \
                mock.patch.object(self.gui.runner_trace, "append_log"):
            for _ in range(3):
                self.gui.RunnerWindow.handle(fake, "log", line)
        shown.assert_called_once()
        self.assertTrue(shown.call_args[0][1].startswith("Archicad 30 " + r.AUTOSAVE_NOTE))


if __name__ == "__main__":
    unittest.main()
