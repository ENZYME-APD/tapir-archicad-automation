"""Several test Archicads at once (runner_parallel): each test keeps to its own Archicad, only one starts at a time,
the tester's own Tapir is in the Add-Ons folder whenever none starts, and the pass's order and results hold."""
from __future__ import annotations

import json
import os
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import runner_parallel as rp  # noqa: E402
import tapir_test_runner as r  # noqa: E402


class FakeWindows:
    """The Archicads of a test: launch gives the next process id, and each "loads" the add-on file there is then."""

    def __init__(self, addon: Path):
        self.addon, self.pids, self.loaded, self.next = addon, set(), {}, 100
        self.starting, self.most_starting = 0, 0

    def popen(self, arguments):
        self.next += 1
        self.pids.add(self.next)
        self.loaded[self.next] = self.addon.read_text()
        return mock.Mock(pid=self.next)

    def base_start(self, install, control=r.NO_CONTROL, close_dialogs=False):
        """In place of Installation.start: launches, and takes a moment until Tapir answers."""
        self.starting += 1
        self.most_starting = max(self.most_starting, self.starting)
        install.launch()
        time.sleep(0.05)
        self.starting -= 1
        return mock.Mock(pid=install.pid)

    def patches(self):
        return [mock.patch.object(rp.subprocess, "Popen", self.popen),
                mock.patch.object(r, "archicad_pids", side_effect=lambda exe: set(self.pids)),
                mock.patch.object(r, "kill_process", side_effect=self.pids.discard),
                mock.patch.object(r.Installation, "start", lambda i, c=r.NO_CONTROL, d=False: self.base_start(i, c, d)),
                mock.patch.object(r.Installation, "hidden", return_value=True),
                mock.patch.object(rp.runner_windows, "start_hidden", lambda a: self.popen(a).pid),
                mock.patch.object(rp, "free_memory_gb", return_value=64.0)]


class Case(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.folder = Path(self.temp.name)
        self.addon = self.folder / "TapirAddOn_AC30_Win.apx"
        self.addon.write_text("own")
        self.windows = FakeWindows(self.addon)
        for patch in self.windows.patches() + [mock.patch.object(r.host, "state_dir", return_value=self.folder / "state"),
                                               mock.patch.object(r, "autosave_folders", return_value=[])]:
            patch.start()
            self.addCleanup(patch.stop)
        self.ac = {"version": "30", "archicadExe": "Archicad.exe", "blankTemplate": "t.tpl", "addonFile": str(self.addon)}

    def build(self, name: str) -> Path:
        path = self.folder / f"{name}.apx"
        path.write_text(name)
        return path

    def archicad(self, group: rp.Group, build: str, slot: int = 0) -> rp.OwnArchicad:
        install = rp.OwnArchicad(self.ac, group, slot)
        install.install(self.build(build))
        return install


class OwnArchicadTest(Case):
    def test_the_build_is_in_place_only_while_its_archicad_starts(self):
        group = rp.Group(4)
        one, two = self.archicad(group, "one"), self.archicad(group, "two", 1)
        self.assertEqual(self.addon.read_text(), "own")
        one.start()
        self.assertEqual(self.addon.read_text(), "own")
        two.start()
        self.assertEqual([self.windows.loaded[one.pid], self.windows.loaded[two.pid]], ["one", "two"])
        self.assertEqual(self.addon.read_text(), "own")
        self.assertFalse(one.pending())

    def test_it_knows_and_closes_only_its_own_archicad(self):
        self.windows.pids.add(7)  # the tester opened one meanwhile
        group = rp.Group(4)
        one, two = self.archicad(group, "one"), self.archicad(group, "two", 1)
        one.start(), two.start()
        self.assertEqual((one.started(), two.started()), ({one.pid}, {two.pid}))
        one.close_now(None)
        self.assertEqual(one.started(), set())
        self.assertEqual(self.windows.pids, {7, two.pid})

    def test_its_port_is_one_its_own_process_listens_on(self):
        group = rp.Group(4)
        one = self.archicad(group, "one")
        one.start()
        lines = f"TCP 0.0.0.0:19723 0.0.0.0:0 LISTENING 7\nTCP 0.0.0.0:19725 0.0.0.0:0 LISTENING {one.pid}\n"
        with mock.patch.object(rp.subprocess, "run", return_value=mock.Mock(stdout=lines)):
            self.assertEqual(one.ports(), [19725])

    def test_a_file_a_running_archicad_has_loaded_is_renamed_never_overwritten(self):
        real = Path.unlink

        def in_use(path, *args, **kwargs):
            if path == self.addon or rp.IN_USE in path.name:
                raise PermissionError(13, "in use")
            return real(path, *args, **kwargs)
        group = rp.Group(4)
        with mock.patch.object(Path, "unlink", in_use):
            self.archicad(group, "one").start()
        self.assertEqual(self.addon.read_text(), "own")
        left = sorted(p.read_text() for p in self.folder.glob(f"*{rp.IN_USE}*"))
        self.assertEqual(left, ["one", "own"])
        rp.clean_in_use(self.addon)  # nobody has them loaded any more
        self.assertEqual(list(self.folder.glob(f"*{rp.IN_USE}*")), [])

    def test_a_file_that_is_busy_for_a_moment_is_tried_again_but_a_forbidden_one_is_not(self):
        real, calls = r.copy_addon, []

        def copy(code, times):
            def run(source, target):
                if target == self.addon:
                    calls.append(1)
                    if len(calls) <= times:
                        error = PermissionError(13, "in use")
                        error.winerror = code
                        raise error
                return real(source, target)
            return run
        install = self.archicad(rp.Group(4), "one")
        with mock.patch.object(r, "copy_addon", copy(32, 2)), mock.patch.object(rp.time, "sleep"):
            install._place(self.folder / "one.apx")
        self.assertEqual((len(calls), self.addon.read_text()), (3, "one"))
        calls.clear()
        with mock.patch.object(r, "copy_addon", copy(5, 9)), self.assertRaisesRegex(RuntimeError, "administrator"):
            install._place(self.folder / "one.apx")
        self.assertEqual(len(calls), 1)

    def test_a_start_that_fails_closes_its_archicad_and_puts_the_own_tapir_back(self):
        group = rp.Group(4)
        one = self.archicad(group, "one")

        def fails(install, control=None, close_dialogs=False):
            install.launch()
            raise RuntimeError("Archicad 30 showed a dialog")
        with mock.patch.object(r.Installation, "start", fails):
            with self.assertRaisesRegex(RuntimeError, "showed a dialog"):
                one.start()
        self.assertEqual((self.windows.pids, self.addon.read_text()), (set(), "own"))
        self.assertTrue(group.launching.acquire(blocking=False), "the next one may start")

    def test_the_runner_puts_the_own_tapir_back_after_it_was_itself_stopped_in_a_start(self):
        r.copy_addon(self.addon, r.Installation(self.ac).keep)  # as start() leaves it when the computer goes off
        self.addon.write_text("one")
        with mock.patch.object(r, "archicad_running", return_value=False):
            self.assertEqual(r.restore_all({"archicads": [self.ac]}, lambda text: None), 1)
        self.assertEqual(self.addon.read_text(), "own")

    def test_only_recovery_data_of_its_own_closed_archicads_is_put_away(self):
        now = time.time()
        folders = []
        for name, written in (("AutoSave-Archicad-30", now - 5000), ("AutoSave-Archicad-30-1", now + 10)):
            folder = self.folder / name
            folder.mkdir()
            (folder / "Archicad.TMP").write_text("x")
            os.utime(folder / "Archicad.TMP", (written, written))
            folders.append(folder)
        group = rp.Group(4)
        one = self.archicad(group, "one")
        one.start()
        with mock.patch.object(r, "autosave_folders", return_value=folders):
            self.assertEqual(one.put_away_autosave(), [])  # its Archicad still runs
            one.close_now(None)
            moved = one.put_away_autosave()
        self.assertEqual([p.name.endswith("AutoSave-Archicad-30-1") for p in moved], [True])
        self.assertEqual([p.exists() for p in folders], [True, False])


    def test_a_test_that_is_done_does_not_wait_for_the_next_start(self):
        group = rp.Group(4)
        one = self.archicad(group, "one")
        one.start()
        with mock.patch.object(rp, "TIDY_WAIT", 0.05), group.launching:  # the next Archicad is starting
            begun = time.monotonic()
            one.close_now(None)
            one.restore()
            self.assertEqual(one.put_away_autosave(), [])
            self.assertLess(time.monotonic() - begun, 1)


class GroupTest(Case):
    def test_another_archicad_waits_for_memory_but_the_only_one_does_not(self):
        free = [1.0]
        with mock.patch.object(rp, "free_memory_gb", side_effect=lambda: free[0]), \
                mock.patch.object(r, "wait_for", side_effect=lambda *a, **k: free.__setitem__(0, 9.0)) as wait:
            group = rp.Group(4)
            group.wait_for_memory(r.NO_CONTROL)
            wait.assert_not_called()
            group.alive[5] = time.time()
            group.wait_for_memory(r.NO_CONTROL)
            wait.assert_called_once()

    def test_never_more_than_four(self):
        self.assertEqual([rp.Group(n).at_once for n in (0, 1, 3, 9)], [1, 1, 3, 4])


def fake_run_installed(log: list, seconds: float = 0.15):
    """run_installed with a session that only takes time, but with the real control (who may go on meanwhile)."""
    def run(ac, build, checks, control=r.NO_CONTROL, done=None):
        with control.testing():
            log.append(("begin", build, ac["version"], time.monotonic()))
            time.sleep(seconds)
            control.check()
            log.append(("end", build, ac["version"], time.monotonic()))
        return [{"check": "a", "step": "1", "what": "x", "ok": True, "detail": "", "file": "a.json"}], "3.0.1", ac["version"]
    return run


class PassTest(unittest.TestCase):
    """run_pass with at_once, with GitHub and the sessions faked."""

    def run_pass(self, numbers, versions=("30",), at_once=4, bundle=None, control=r.NO_CONTROL, stop=lambda: False,
                 fails=(), main=None):
        log, order = [], []
        pulls = [{"number": n, "head": {"sha": f"{n:040d}"}, "title": str(n), "labels": []} for n in numbers]
        acs = [{"version": v, "archicadExe": f"{v}.exe", "addonFile": "x.apx"} for v in versions]
        session = fake_run_installed(log)

        def test(gh, cfg, pull, ac, login, post, every=False, retest=False, control=r.NO_CONTROL, place=None, *rest):
            if (pull["number"], ac["version"]) in fails:
                raise RuntimeError("Archicad shows a dialog")
            session(ac, pull["number"], [], control)
            order.append((pull["number"], ac["version"], place))
            return r.outcome(pull, ac, "tested", "PASS")
        gh = mock.Mock()
        gh.open_blockers.return_value = {}
        gh.build_state.return_value = {"state": "built"}
        waits = (lambda gh, cfg, pull, bundles, states, ac, login:
                 "" if pull["number"] not in bundle["members"] or any(x[0] == "end" and x[1] == 1 for x in log)
                 else "waits for the combined build") if bundle else None
        with mock.patch.object(r, "get_token", return_value="t"), mock.patch.object(r, "GitHub", return_value=gh), \
                mock.patch.object(r, "restore_all"), mock.patch.object(r, "select_pulls", return_value=pulls), \
                mock.patch.object(r, "bundle_manifest", side_effect=lambda cfg, p: bundle if p["number"] == 1 else None), \
                mock.patch.object(r, "fixes_blocker", return_value=False), \
                mock.patch.object(r, "archicad_running", return_value=False), \
                mock.patch.object(r, "autosave_folders", return_value=[]), \
                mock.patch.object(r, "plan_versions", side_effect=lambda gh, cfg, pull, ready, blockers: (ready, "")), \
                mock.patch.object(r, "as_it_is_now", side_effect=lambda gh, pull: (pull, "")), \
                mock.patch.object(r, "failed_before", return_value=[]), \
                mock.patch.object(r, "failed_already", return_value=[]), \
                mock.patch.object(r, "nothing_to_test", return_value=False), \
                mock.patch.object(r, "waits_for_bundle", side_effect=waits or (lambda *a: "")), \
                mock.patch.multiple(r, test_baseline=mock.Mock(return_value=None), known_seconds=lambda: {},
                                    prepare_baseline=main or (lambda *a: (None, None)), run_installed=session,
                                    finish_baseline=lambda gh, ac, post, job, rows, *a: r.outcome(
                                        job["target"], ac, "tested", f"main {len(rows)} rows", rows)), \
                mock.patch.object(r, "test_pull", side_effect=test), \
                mock.patch.object(r, "test_bundle", side_effect=lambda gh, cfg, pull, bundle, *rest: test(gh, cfg, pull, *rest)), \
                mock.patch.object(rp, "possible", return_value=True):
            results = r.run_pass({"repo": "o/r", "archicads": acs}, True, log=lambda line: None, control=control,
                                 stop=stop, at_once=at_once)
        return results, log, order

    @staticmethod
    def most_at_once(log) -> int:
        now = most = 0
        for kind, *_ in log:
            now += 1 if kind == "begin" else -1
            most = max(most, now)
        return most

    def test_four_pull_requests_at_once_and_no_more(self):
        results, log, _ = self.run_pass([11, 12, 13, 14, 15, 16])
        self.assertEqual(self.most_at_once(log), 4)
        self.assertEqual(sorted(x["number"] for x in results), [11, 12, 13, 14, 15, 16])

    def test_one_at_a_time_as_before_without_it(self):
        _, log, _ = self.run_pass([11, 12, 13], at_once=1)
        self.assertEqual(self.most_at_once(log), 1)

    def test_the_versions_of_one_pull_request_stay_one_after_the_other(self):
        """Auto-merge takes "2 of 2 versions" as the end, so it must never be posted while 1 of 2 still runs."""
        _, log, order = self.run_pass([11, 12], versions=("30", "29"))
        for number in (11, 12):
            own = [(kind, version) for kind, n, version, _ in log if n == number]
            self.assertEqual(own, [("begin", "30"), ("end", "30"), ("begin", "29"), ("end", "29")])
            self.assertEqual([place for n, _, place in order if n == number], [(1, 2), (2, 2)])

    def test_the_members_of_a_combined_build_wait_until_it_is_done(self):
        bundle = {"sha": f"{1:040d}", "members": {11: "a", 12: "b"}}
        results, log, _ = self.run_pass([1, 11, 12, 13], bundle=bundle)
        begun = {n: t for kind, n, _, t in log if kind == "begin"}
        ended = {n: t for kind, n, _, t in log if kind == "end"}
        self.assertLess(begun[13], ended[1])
        self.assertTrue(begun[11] >= ended[1] and begun[12] >= ended[1])
        self.assertEqual({x["state"] for x in results}, {"tested"})

    def test_an_archicad_in_no_state_to_test_is_left_for_the_next_pass(self):
        results, _, _ = self.run_pass([11, 12, 13], at_once=2, versions=("30", "29"), fails={(11, "30")})
        self.assertIn((11, "30", "error"), [(x["number"], x["ac"], x["state"]) for x in results])
        self.assertIn((11, "29", "tested"), [(x["number"], x["ac"], x["state"]) for x in results])

    def test_the_oldest_pull_request_is_tested_first(self):
        # GitHub lists the newest first; with several Archicads and with one, after the combined build
        bundle = {"sha": f"{1:040d}", "members": {}}
        for at_once in (2, 1):
            _, log, _ = self.run_pass([30, 1, 20, 10], at_once=at_once, bundle=bundle)
            begun = [what for kind, what, *_ in log if kind == "begin"]
            self.assertEqual(begun, [1, 10, 20, 30], at_once)

    def test_main_is_shared_by_all_of_them_before_the_pull_requests(self):
        def main(gh, cfg, ac, login, work, retest, control):
            return None, {"target": {"number": 50, "head": {"sha": "f" * 40}}, "sha": "f" * 40, "build": "main",
                          "checks": [Path(f"c{i}.json") for i in range(8)]}
        results, log, _ = self.run_pass([11, 12], main=main)
        begun = [(kind, what) for kind, what, _, _ in log if kind == "begin"]
        self.assertEqual(begun[:4], [("begin", "main")] * 4)
        self.assertEqual(self.most_at_once(log), 4)
        self.assertEqual(sorted(x["number"] for x in results), [11, 12, 50])
        self.assertEqual([x["text"] for x in results if x["number"] == 50], ["main 4 rows"], "one result of all parts")

    def test_stop_now_ends_them_all_and_begins_no_other(self):
        control = r.Control()
        threading.Timer(0.05, control.stop_now).start()
        results, log, _ = self.run_pass([11, 12, 13, 14, 15, 16], control=control)
        self.assertEqual({x["state"] for x in results}, {"stopped"})
        self.assertLessEqual(len([x for x in log if x[0] == "begin"]), 4)

    def test_stop_after_this_test_lets_those_that_run_finish(self):
        stopped = threading.Event()
        threading.Timer(0.05, stopped.set).start()
        results, log, _ = self.run_pass([11, 12, 13, 14, 15, 16], stop=stopped.is_set)
        self.assertEqual({x["state"] for x in results}, {"tested"})
        self.assertEqual(len(results), 4)


class JobsTest(Case):
    def test_only_one_archicad_starts_at_a_time(self):
        group, pids = rp.Group(4), []

        def job(name):
            def run(control):
                with control.testing():
                    install = self.archicad(control.group, name, control.slot)
                    install.start(control)
                    pids.append((name, install.pid))
                    time.sleep(0.1)
            return run
        rp.run_jobs([job(n) for n in ("one", "two", "three", "four")], group, r.Control(), lambda: False)
        self.assertEqual(self.windows.most_starting, 1)
        self.assertEqual({name: self.windows.loaded[pid] for name, pid in pids}, {n: n for n, _ in pids})
        self.assertEqual((len(pids), self.addon.read_text()), (4, "own"))

    def test_an_unexpected_error_is_raised_once_the_others_have_ended(self):
        ended = []

        def fine(control):
            with control.testing():
                time.sleep(0.1)
            ended.append(1)

        def wrong(control):
            raise KeyError("x")
        with self.assertRaises(KeyError):
            rp.run_jobs([fine, wrong], rp.Group(2), r.Control(), lambda: False)
        self.assertEqual(ended, [1])


class SettingTest(unittest.TestCase):
    def test_the_checkbox_is_kept_and_nothing_else_in_the_file_changes(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "runner.json"
            path.write_text(json.dumps({"repo": "o/r", "archicads": [{"version": "30"}]}), encoding="utf-8")
            cfg = dict(r.load_config(path), other="only in memory")
            self.assertEqual(r.at_once(cfg), 1)
            r.save_setting(cfg, "atOnce", 4)
            self.assertEqual(json.loads(path.read_text(encoding="utf-8")),
                             {"repo": "o/r", "archicads": [{"version": "30"}], "atOnce": 4})
            self.assertEqual((r.at_once(r.load_config(path)), r.at_once(cfg, 2)), (4, 2))

    def test_the_window_says_what_each_test_does(self):
        try:
            import runner_gui
        except ImportError as exc:  # a Python without tkinter
            self.skipTest(str(exc))
        window = mock.Mock(slots={}, progress={}, progress_since=0.0)
        window.slots_line = lambda: runner_gui.RunnerWindow.slots_line(window)
        show = lambda **info: runner_gui.RunnerWindow.show_slots(window, info)  # noqa: E731
        show(slot=0, phase="downloading", number=12, ac="30")
        self.assertLess(time.monotonic() - window.progress_since, 60, "the clock starts with the first test")
        show(slot=0, phase="checks", file=4, files=9, step=0, steps=2, check="a.json")
        show(slot=1, phase="downloading", number=15, ac="30")
        show(slot=1, phase="starting")
        self.assertEqual(window.slots_line(), "2 at once: #12 check 4 of 9 | #15 starting")
        show(slot=0, phase="idle")
        self.assertEqual(window.slots_line(), "1 at once: #15 starting")


if __name__ == "__main__":
    unittest.main()
