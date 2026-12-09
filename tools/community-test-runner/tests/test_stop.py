"""Tests for the window's progress and Stop now (Control): where a test reports what it does, and how
it stops at once, closes the Archicad it started and puts the add-on back. No Archicad needed."""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))
import tapir_test_runner as r  # noqa: E402
from test_runner import FakeArchicad  # noqa: E402

WALL = {"begCoordinate": {"x": 0, "y": 0}, "endCoordinate": {"x": 1, "y": 0}, "height": 3, "thickness": 0.3}


def spec(steps: int) -> dict:
    return {"title": "walls", "steps": [{"id": f"wall {i}", "command": "CreateWalls", "params": {"wallsData": [WALL]}}
                                         for i in range(1, steps + 1)]}


class StopAfter:
    """A Control that records what it is told and presses Stop now after n step reports."""

    def __init__(self, n: int | None = None):
        self.reports: list[dict] = []
        self.n = n
        self.control = r.Control(self.report)

    def report(self, info: dict) -> None:
        self.reports.append(info)
        if self.n is not None and len([x for x in self.reports if "step" in x and x["step"]]) >= self.n:
            self.control.stop_now()


class CheckRunTest(unittest.TestCase):
    def test_steps_are_reported(self):
        seen = StopAfter()
        r.CheckRun(FakeArchicad(), spec(3), control=seen.control).run()
        self.assertEqual([(x["step"], x["steps"]) for x in seen.reports], [(1, 3), (2, 3), (3, 3)])

    def test_stop_now_ends_at_the_next_step_and_skips_the_cleanup(self):
        archicad, seen = FakeArchicad(), StopAfter(2)
        with self.assertRaises(r.Stopped):
            r.CheckRun(archicad, spec(5), control=seen.control).run()
        # the second step was sent, the third never; Archicad is closed next, so nothing is deleted
        self.assertEqual(archicad.calls.count("CreateWalls"), 2)
        self.assertNotIn("DeleteElements", archicad.calls)

    def test_without_stop_the_cleanup_still_runs(self):
        archicad = FakeArchicad()
        r.CheckRun(archicad, spec(2)).run()
        self.assertEqual(archicad.calls.count("DeleteElements"), 2)

    def test_run_checks_reports_each_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            files = []
            for name, steps in (("a.json", 2), ("b.json", 1)):
                path = Path(tmp, name)
                path.write_text(r.json.dumps(spec(steps)), encoding="utf-8")
                files.append(path)
            seen = StopAfter()
            r.run_checks(FakeArchicad(), files, seen.control)
        files_seen = [(x["file"], x["files"], x["check"], x["steps"]) for x in seen.reports if x.get("phase") == "checks"]
        self.assertEqual(files_seen, [(1, 2, "a.json", 2), (2, 2, "b.json", 1)])


class WaitTest(unittest.TestCase):
    def test_stop_now_ends_a_wait_at_once(self):
        control = r.Control()
        control.stop_now()
        with mock.patch.object(r.time, "sleep") as sleep, self.assertRaises(r.Stopped):
            r.wait_for(lambda: False, 300, 5, control)
        sleep.assert_not_called()

    def test_a_wait_without_control_still_times_out(self):
        with mock.patch.object(r.time, "sleep"), mock.patch.object(r.time, "monotonic", side_effect=[0, 0, 1, 2, 999]):
            self.assertFalse(r.wait_for(lambda: False, 10, 5))


class CloseNowTest(unittest.TestCase):
    def setUp(self):
        self.ac = {"version": "26", "archicadExe": "Archicad.exe", "addonFile": str(Path(tempfile.gettempdir()) / "x.apx")}
        self.patches = [mock.patch.object(r.time, "sleep")]
        for p in self.patches:
            p.start()

    def tearDown(self):
        for p in self.patches:
            p.stop()

    def install(self, before: set[int]) -> r.Installation:
        install = r.Installation(self.ac, addon_list=object())
        install.before = before
        return install

    def test_an_archicad_that_quits_is_not_killed(self):
        running = [{5, 9}, {5}]  # 5 ran before the test; 9 is the test's, and quits
        tapir = mock.Mock(return_value={})
        with mock.patch.object(r, "archicad_pids", side_effect=lambda exe: running[0] if len(running) == 1 else running.pop(0)), \
                mock.patch.object(r, "kill_process") as kill:
            self.assertEqual(self.install({5}).close_now(tapir), "Archicad quit")
        tapir.assert_called_with("QuitArchicad", {}, 30)
        kill.assert_not_called()

    def test_an_archicad_that_does_not_quit_is_closed_by_force_and_only_the_tests(self):
        alive = {5, 9}
        with mock.patch.object(r, "archicad_pids", side_effect=lambda exe: set(alive)), \
                mock.patch.object(r, "kill_process", side_effect=lambda pid: alive.discard(pid)) as kill, \
                mock.patch.object(r.time, "monotonic", side_effect=list(range(0, 400, 10))):
            how = self.install({5}).close_now(mock.Mock(side_effect=r.TapirError("busy")))
        self.assertEqual(how, "Archicad was closed by force")
        kill.assert_called_once_with(9)  # never the Archicad that ran before the test
        self.assertEqual(alive, {5})

    def test_an_archicad_still_starting_is_closed_by_force(self):
        alive = {9}
        with mock.patch.object(r, "archicad_pids", side_effect=lambda exe: set(alive)), \
                mock.patch.object(r, "kill_process", side_effect=lambda pid: alive.discard(pid)) as kill:
            self.assertEqual(self.install(set()).close_now(None), "Archicad was closed by force")
        kill.assert_called_once_with(9)

    def test_quit_waits_only_for_the_tests_archicad(self):
        running = [{5, 9}, {5}]  # 5 is the tester's own Archicad 26, never waited for
        with mock.patch.object(r, "archicad_pids", side_effect=lambda exe: running[0] if len(running) == 1 else running.pop(0)), \
                mock.patch.object(r.host, "dialogs", return_value=[]), \
                mock.patch.object(r, "kill_process") as kill:
            self.assertIsNone(self.install({5}).quit(mock.Mock(return_value={})))
        kill.assert_not_called()

    def test_quit_at_a_dialog_reports_it_and_closes_archicad_by_force(self):
        # Stefan L: 'No closed polygon found' waited on the runner's desktop, and the runner waited for it.
        alive = {5, 9}
        tapir = mock.Mock(return_value={})
        with mock.patch.object(r, "archicad_pids", side_effect=lambda exe: set(alive)), \
                mock.patch.object(r.host, "dialogs", return_value=["Archicad: No closed polygon found."]) as dialogs, \
                mock.patch.object(r, "kill_process", side_effect=lambda pid: alive.discard(pid)) as kill:
            said = self.install({5}).quit(tapir)
        self.assertIn("'Archicad: No closed polygon found.'", said)
        self.assertIn("closed it by force", said)
        dialogs.assert_called_with({9}, text=True)
        tapir.assert_not_called()  # a dialog cannot answer QuitArchicad: no waiting
        kill.assert_called_once_with(9)

    def test_nothing_to_close(self):
        with mock.patch.object(r, "archicad_pids", return_value=set()), mock.patch.object(r, "kill_process") as kill:
            self.assertEqual(self.install(set()).close_now(None), "Archicad was not running")
        kill.assert_not_called()


class RunInstalledTest(unittest.TestCase):
    def test_stop_now_closes_archicad_puts_the_addon_back_and_raises(self):
        control = r.Control()
        state = {"running": False}

        def start(self, control_, close_dialogs=False):
            state["running"] = True
            control_.stop_now()  # pressed while Archicad starts
            control_.check()

        def close_now(self, tapir):
            state["running"] = False
            return "Archicad was closed by force"
        with mock.patch.object(r, "crash_reporters", return_value=set()), \
                mock.patch.object(r, "archicad_running", side_effect=lambda exe: state["running"]), \
                mock.patch.object(r.Installation, "__init__", lambda self, ac, addon_list=None: setattr(self, "ac", ac)), \
                mock.patch.object(r.Installation, "install"), \
                mock.patch.object(r.Installation, "own_version", return_value="2.0.0"), \
                mock.patch.object(r.Installation, "start", start), \
                mock.patch.object(r.Installation, "close_now", close_now), \
                mock.patch.object(r.Installation, "restore") as restore:
            with self.assertRaises(r.Stopped) as stopped:
                r.run_installed({"version": "26", "archicadExe": "Archicad.exe"}, Path("b.apx"), [], control)
        self.assertIn("closed by force", str(stopped.exception))
        restore.assert_called_once()

    def test_stop_now_while_archicad_quits_closes_it_by_force(self):
        # The review of #3267: a Stopped raised in quit() was taken for a failed quit.
        control = r.Control()
        state = {"running": False, "closed": 0}

        def start(self, control_, close_dialogs=False):
            state["running"] = True
            return mock.Mock(return_value={})

        def quit_(self, tapir, control_):
            control_.stop_now()  # pressed while it waits for Archicad to quit
            r.wait_for(lambda: False, 180, 5, control_)

        def close_now(self, tapir):
            state["running"], state["closed"] = False, state["closed"] + 1
            return "Archicad was closed by force"
        with mock.patch.object(r, "crash_reporters", return_value=set()), \
                mock.patch.object(r, "crash_reporter_running", return_value=False), \
                mock.patch.object(r, "archicad_running", side_effect=lambda exe: state["running"]), \
                mock.patch.object(r, "archicad_label", return_value="26 INT"), \
                mock.patch.object(r, "remember_language"), \
                mock.patch.object(r, "run_checks", return_value=([], "2.0.3")), \
                mock.patch.object(r.Installation, "__init__", lambda self, ac, addon_list=None: setattr(self, "ac", ac)), \
                mock.patch.object(r.Installation, "install"), \
                mock.patch.object(r.Installation, "own_version", return_value="2.0.0"), \
                mock.patch.object(r.Installation, "start", start), \
                mock.patch.object(r.Installation, "quit", quit_), \
                mock.patch.object(r.Installation, "close_now", close_now), \
                mock.patch.object(r.Installation, "restore") as restore:
            with self.assertRaises(r.Stopped):
                r.run_installed({"version": "26", "archicadExe": "Archicad.exe"}, Path("b.apx"), [], control)
        self.assertEqual(state["closed"], 1)
        restore.assert_called_once()

    def test_stopped_is_no_runtime_error(self):
        self.assertFalse(issubclass(r.Stopped, RuntimeError))

    def test_run_pass_stops_the_pass_and_posts_nothing(self):
        pulls = [{"number": n, "title": "t", "head": {"sha": "abc1234"}} for n in (1, 2)]
        tested = []

        def test_pull(gh, cfg, pull, ac, login, post, every, retest, control, place=None):
            tested.append(pull["number"])
            raise r.Stopped("stopped by you; Archicad quit")
        logged = []
        cfg = {"repo": "o/r", "archicads": [{"version": "26", "archicadExe": "Archicad.exe"}]}
        with mock.patch.object(r, "get_token", return_value="t"), \
                mock.patch.object(r.GitHub, "login", return_value="me"), \
                mock.patch.object(r.GitHub, "pull", side_effect=OSError("offline")), \
                mock.patch.object(r, "restore_all", return_value=0), \
                mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "test_baseline", return_value=None), \
                mock.patch.object(r, "test_pull", test_pull):
            results = r.run_pass(cfg, True, log=logged.append, control=r.Control())
        self.assertEqual(tested, [1])  # the second pull request is not started
        self.assertEqual([x["state"] for x in results], ["stopped"])
        self.assertIn("nothing was posted", logged[-1])


if __name__ == "__main__":
    unittest.main()
