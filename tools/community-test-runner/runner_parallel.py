"""Several test Archicads at once (the window's "Test up to 4 at once", `test --at-once 4`), on Windows.

Each test gets an Archicad of its own with its own pull request's build. Only the starts happen one after the other:
the build takes the place of the tester's Tapir, Archicad starts, and as soon as Tapir answers in it the tester's own
file is put back and the next one may start. Windows lets a file that a running Archicad has loaded be renamed, so it
is moved out of the way, never overwritten. From then on every test knows its Archicad by its process, so it never
asks, waits for or closes another one: not another test's, and not one the tester opened meanwhile.

This needs an "addonFile" in the configuration (the Tapir in Archicad's Add-Ons folder, which setup finds). With the
add-on list instead, every Archicad reads and writes the same list while it runs, so those versions are tested one
after the other, as before.
"""
from __future__ import annotations

import contextlib
import ctypes
import json
import os
import statistics
import subprocess
import tempfile
import threading
import time
import urllib.error
from pathlib import Path
from typing import Any, Callable, Iterator

import runner_hotswap
import runner_windows
import tapir_test_runner as r

MOST = 4  # the screen is divided in four, and more ran out of memory
FREE_GB = 5.0  # free memory another Archicad needs: one uses up to 3 GB in a test with every check
TIDY_WAIT = 2  # seconds; two tests that end together tidy up one after the other
MEMORY_WAIT = 10  # seconds between two looks at the free memory
IN_USE = ".in-use-"  # an add-on file a running Archicad still has loaded, renamed out of the way
BUSY_FILE_SECONDS = 30  # how long the add-on file may be in use before a start gives up
QUIT_SECONDS = 60  # an Archicad between two tests that has not quit after this is closed by force
RECOVERY_SECONDS = 120  # an Archicad writes its AutoSave folder's marker this soon after its start


def possible(ac: dict) -> bool:
    """Whether this Archicad can run several tests at once."""
    return os.name == "nt" and bool(ac.get("addonFile"))


def ports_of_process(pid: int) -> set[int]:
    """The ports this process listens on."""
    out = subprocess.run(["netstat", "-ano", "-p", "TCP"], capture_output=True, text=True, encoding="oem",
                         errors="replace", timeout=60, creationflags=r.NO_WINDOW).stdout
    return r.listening_ports(out, {pid})


def free_memory_gb() -> float:
    class Status(ctypes.Structure):
        _fields_ = [("dwLength", ctypes.c_ulong), ("dwMemoryLoad", ctypes.c_ulong)] + [
            (name, ctypes.c_ulonglong) for name in ("ullTotalPhys", "ullAvailPhys", "ullTotalPageFile", "ullAvailPageFile",
                                                    "ullTotalVirtual", "ullAvailVirtual", "ullAvailExtendedVirtual")]
    status = Status()
    status.dwLength = ctypes.sizeof(Status)
    if os.name != "nt" or not ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status)):
        return float("inf")
    return status.ullAvailPhys / 2 ** 30


class Group:
    """What the tests of one pass share.

    reading: held by whoever picks, plans, downloads or posts, and given up only while an Archicad runs its checks,
    so the pass's own lists and its questions to GitHub stay one at a time, as in a pass without this.
    launching: held from the moment a build takes the place of the tester's Tapir until that is back.
    open: with hot swapping, the Archicads that wait for their next test (runner_hotswap)."""

    def __init__(self, at_once: int, hot_swap: bool = False, log: Callable[[str], None] = lambda text: None):
        self.at_once, self.hot_swap, self.log = max(1, min(int(at_once), MOST)), hot_swap, log
        self.open: list[runner_hotswap.Open] = []
        self.choosing = threading.Lock()  # around open
        self.reading, self.launching = threading.Lock(), threading.Lock()
        self.alive: dict[int, float] = {}  # the Archicads of this pass: process id -> when it was started
        self.ended: list[float] = []  # when those that are closed were started; their recovery data may still be there

    @contextlib.contextmanager
    def testing(self) -> Iterator[None]:
        """Around an Archicad session: the other tests go on meanwhile."""
        self.reading.release()
        try:
            yield
        finally:
            self.reading.acquire()

    def wait_for_memory(self, control: r.Control) -> None:
        """Another Archicad starts only with enough free memory, unless it is the only one. One that only waits for
        its next test is closed for it first."""
        said = False
        while self.open and free_memory_gb() < FREE_GB:
            self.close_open(1)
        while self.alive and (free := free_memory_gb()) < FREE_GB:
            if not said:
                control.report(phase="memory", free=round(free, 1))
                said = True
            r.wait_for(lambda: not self.alive or free_memory_gb() >= FREE_GB, MEMORY_WAIT, 2, control)


    def take(self, version: str, slot: int) -> runner_hotswap.Open | None:
        """An open Archicad of this version that waits for a test, the one of this place first."""
        with self.choosing:
            fitting = sorted((a for a in self.open if a.version == version), key=lambda a: a.slot != slot)
            if not fitting:
                return None
            self.open.remove(fitting[0])
            return fitting[0]

    def keep(self, archicad: runner_hotswap.Open) -> None:
        with self.choosing:
            self.open.append(archicad)

    def close_open(self, most: int | None = None) -> None:
        """Quits the Archicads that wait for a test: all of them, or the one that waited longest."""
        while most is None or most > 0:
            with self.choosing:
                if not self.open:
                    return
                archicad = self.open.pop(0)
            self.close(archicad)
            most = None if most is None else most - 1

    def close(self, archicad: runner_hotswap.Open) -> None:
        """Quits an Archicad between two tests; its empty project is never saved."""
        gone = lambda: archicad.pid not in r.archicad_pids(archicad.exe)  # noqa: E731
        if runner_hotswap.is_there(archicad):
            try:
                r.Tapir(archicad.port)("QuitArchicad", {}, 30)
            except r.TapirError:
                pass
        if not gone() and not r.wait_for(gone, QUIT_SECONDS, 2):
            r.kill_process(archicad.pid)
            r.wait_for(gone, 30, 1)
        if archicad.pid in self.alive:
            self.ended.append(self.alive.pop(archicad.pid))


class SlotControl(r.Control):
    """One test's own progress, with its place (slot), and the Stop now of the whole pass."""

    def __init__(self, whole: r.Control, group: Group, slot: int):
        super().__init__(whole._progress)
        self.abort, self.group, self.slot = whole.abort, group, slot
        self.fresh = False  # this job's tests get an Archicad started for them (main, a combined build, a second look)
        self.swapped = False  # the last session ran in an Archicad that was already open
        self.why_fresh = ""

    def report(self, **info: Any) -> None:
        info.pop("tapir", None)  # the tester's own Tapir is back as soon as the test's Archicad has started
        if info:
            super().report(slot=self.slot, **info)

    def installation(self, ac: dict) -> r.Installation:
        return OwnArchicad(ac, self.group, self.slot, self)

    def needs_fresh(self, checks: list[Path]) -> None:
        """Before a session: whether these checks may run after a swap at all."""
        self.swapped = False
        self.why_fresh = runner_hotswap.why_fresh(checks) if self.group.hot_swap and not self.fresh else ""

    @contextlib.contextmanager
    def second_look(self) -> Iterator[None]:
        """Around running again what failed after a swap: in a fresh Archicad."""
        before, self.fresh = self.fresh, True
        try:
            yield
        finally:
            self.fresh = before
            self.swapped = True  # the result as a whole still comes from an Archicad that was open

    def running(self, install: r.Installation, ac: dict) -> bool:
        return bool(install.started())

    def crash_reporters(self, ac: dict) -> set[int]:
        return set()

    def crashed(self, ac: dict, before: set[int]) -> bool:
        return False  # nothing tells whose crash an open crash reporter is about

    def testing(self):
        return self.group.testing()

    def posting(self):
        return self.group.reading


class OwnArchicad(r.Installation):
    """An Archicad known by its process. Its build is in the Add-Ons folder only while it starts."""

    def __init__(self, ac: dict, group: Group, slot: int, control: SlotControl | None = None):
        super().__init__(ac)
        self.group, self.slot, self.control = group, slot, control
        # Hot swapping: the loader takes the build's place in the Add-Ons folder, and this Archicad may stay open.
        self.swaps = (group.hot_swap and control is not None and not control.fresh and not control.why_fresh
                      and runner_hotswap.possible(ac))
        self.open: runner_hotswap.Open | None = None
        self.pid: int | None = None
        self.build: Path | None = None

    # --- which Archicad ---------------------------------------------------------------------------

    def started(self) -> set[int]:
        if self.pid is None or self.pid not in r.archicad_pids(self.ac["archicadExe"]):
            if self.pid is not None and self.pid in self.group.alive:
                self.group.ended.append(self.group.alive.pop(self.pid))
            return set()
        return {self.pid}

    def pids(self) -> set[int]:
        return self.started()

    def ports(self) -> list[int]:
        return sorted(p for pid in self.started() for p in ports_of_process(pid) if p in r.PORTS)

    def port(self) -> int | None:
        return r.find_port(str(self.ac["version"]), self.ports())

    def without_tapir(self) -> tuple[int, str] | None:
        return r.without_tapir(str(self.ac["version"]), self.ports())

    # --- the add-on file --------------------------------------------------------------------------

    def install(self, build: Path) -> None:
        """Nothing is changed yet: the build takes the tester's place when Archicad starts (start)."""
        self.build = build

    def _place(self, source: Path) -> None:
        """Puts a file where Archicad loads Tapir from; one a running Archicad has loaded is renamed away. While an
        Archicad opens the file, or a virus scanner reads it, Windows refuses even that: tried again for a while."""
        end = time.monotonic() + BUSY_FILE_SECONDS
        while True:
            try:
                if self.addon.exists():
                    try:
                        self.addon.unlink()
                    except PermissionError:
                        self.addon.rename(self.addon.with_name(f"{self.addon.name}{IN_USE}{os.getpid()}-{time.time_ns()}"))
                r.copy_addon(source, self.addon)
                return
            except PermissionError as exc:
                refused = exc
            busy = getattr(refused, "winerror", None) == 32  # in use by another program, not forbidden
            if busy and time.monotonic() < end:
                time.sleep(1)
                continue
            why = "another program keeps it open" if busy else (
                f"the Add-Ons folder of Archicad {self.ac['version']} needs administrator rights; run the runner as administrator")
            raise RuntimeError(f"cannot replace {self.addon} ({refused.strerror}): {why}") from refused

    def _own_back(self) -> None:
        if self.keep.exists():
            self._place(self.keep)
            r.remove_addon(self.keep)
        clean_in_use(self.addon)

    def restore(self) -> None:
        """The tester's Tapir is back since this Archicad started; this only tidies up after a start that failed."""
        self._unless_one_starts(self._own_back)

    def _unless_one_starts(self, tidy: Callable[[], Any]) -> Any:
        """Tidies up now, or leaves it to the Archicad that is starting (start does the same first): a test that is
        done never waits the minute a start takes."""
        if not self.group.launching.acquire(timeout=TIDY_WAIT):
            return None
        try:
            return tidy()
        finally:
            self.group.launching.release()

    # --- start ------------------------------------------------------------------------------------

    def launch(self) -> None:
        arguments = [self.ac["archicadExe"], self.ac["blankTemplate"]]
        # The loader reads these in the Archicad it is in; only one starts at a time, so no other start sees them.
        loader = runner_hotswap.environment(self.build) if self.swaps else {}
        os.environ.update(loader)
        try:
            self.pid = (runner_windows.start_hidden(arguments) if self.hidden() else subprocess.Popen(arguments).pid)
        finally:
            for name in loader:
                os.environ.pop(name, None)
        self.group.alive[self.pid] = time.time()

    def start(self, control: r.Control = r.NO_CONTROL, close_dialogs: bool = False) -> r.Tapir:
        tapir = self._swap_in(control) if self.swaps else None
        if tapir is not None:
            return tapir
        try:
            return self._start_fresh(control, close_dialogs)
        except RuntimeError as exc:
            if not self.swaps:
                raise
            why = f"{str(exc).split(' (')[0].split(': ')[0]}; {runner_hotswap.folder() / 'logs' / f'loader-{self.pid}.log'}"
        # Whether it is the loader or the build that does not work, only a start without the loader tells.
        self.swaps = False
        self.group.log(f"AC{r.ac_id(self.ac)}: no start with the hot swap loader ({why}); once more without it")
        tapir = self._start_fresh(control, close_dialogs)
        self.group.hot_swap = False
        self.group.log(f"AC{r.ac_id(self.ac)}: it starts without the loader, so every other test of this pass starts its "
                       "own Archicad, without hot swapping")
        return tapir

    def _swap_in(self, control: r.Control) -> r.Tapir | None:
        """The build in an Archicad that is already open; None when there is none, or it is not fit for it."""
        archicad = self.group.take(r.ac_id(self.ac), self.slot)
        if archicad is None:
            return None
        control.report(phase="swapping")
        why = runner_hotswap.swap(archicad, self.build)
        if why:
            self.group.log(f"AC{r.ac_id(self.ac)}: a fresh Archicad for this test: {why}")
            control.report(phase="closing")
            self.group.close(archicad)
            return None
        self.pid, self.open, self.control.swapped = archicad.pid, archicad, True
        return r.Tapir(archicad.port)

    def quit(self, tapir: r.Tapir, control: r.Control = r.NO_CONTROL) -> str | None:
        """With hot swapping Archicad stays open for the next test, unless it shows a dialog or does not answer."""
        if self.open is None or self.shown() or not tapir.alive():
            return super().quit(tapir, control)
        self.open.slot = self.slot
        self.group.keep(self.open)
        self.pid = self.open = None
        return None

    def _start_fresh(self, control: r.Control, close_dialogs: bool) -> r.Tapir:
        control.report(phase="queued")
        while not self.group.launching.acquire(timeout=1):
            control.check()
        try:
            self.group.wait_for_memory(control)
            control.check()
            self._put_away_ended()
            control.report(phase="starting")
            if not self.keep.exists():
                r.copy_addon(self.addon, self.keep)
            try:
                self._place(runner_hotswap.loader_for(self.build, str(self.ac["version"])) if self.swaps else self.build)
                tapir = super().start(control, close_dialogs)
            except BaseException:
                self.close_now(None)  # nothing may go on starting while the tester's Tapir is put back
                raise
            finally:
                self._own_back()
        finally:
            self.group.launching.release()
        if self.swaps:
            if runner_hotswap.verified(tapir, str(self.ac["version"])):
                port = int(tapir.url.rsplit(":", 1)[1])
                self.open = runner_hotswap.Open(r.ac_id(self.ac), self.ac["archicadExe"], self.pid, port,
                                                 runner_hotswap.project_mark(tapir))
            else:
                self.group.hot_swap = False
                self.group.log(f"AC{r.ac_id(self.ac)}: hot swapping was never tried with this build of Archicad; every "
                               "test starts its own")
        if not self.hidden():
            threading.Thread(target=runner_windows.keep_in_column, args=(self.pid, self.slot, MOST), daemon=True).start()
        return tapir

    # --- what a crash leaves ----------------------------------------------------------------------

    def waiting_autosave(self) -> list[Path]:
        """None of the tester's: the pass began without any, and the others belong to the tests beside this one."""
        return []

    def put_away_autosave(self) -> list[Path]:
        self.started()  # notices that it is closed
        return self._unless_one_starts(self._put_away_ended) or []

    def _put_away_ended(self) -> list[Path]:
        """Moves the recovery data of this pass's closed Archicads to the runner's folder, and only theirs: a folder
        whose marker was written just after one of them started. The next start would stop at 'Project Recovery'.
        Renamed, never copied: Windows refuses that for a folder a running Archicad uses."""
        moved = []
        keep = r.host.state_dir() / "autosave-of-tests"
        for folder in r.autosave_folders(self.ac):
            marker = folder / "Archicad.TMP"
            try:
                written = (marker if marker.exists() else folder).stat().st_mtime
                if any(0 <= written - begun <= RECOVERY_SECONDS for begun in self.group.ended):
                    keep.mkdir(parents=True, exist_ok=True)
                    moved.append(folder.rename(keep / f"{time.strftime('%Y%m%d-%H%M%S')}-{folder.name}"))
            except OSError:
                continue
        return moved


def clean_in_use(addon: Path) -> None:
    """Deletes the renamed add-on files no Archicad has loaded any more."""
    for old in addon.parent.glob(addon.name + IN_USE + "*"):
        try:
            old.unlink()
        except OSError:
            pass  # still loaded


def run_jobs(jobs: list[Callable[[r.Control], None]], group: Group, control: r.Control,
             stop: Callable[[], bool]) -> None:
    """Runs the jobs in their order, at most group.at_once at a time, each with a SlotControl. No new one begins after
    stop() or Stop now. The first error of a job is raised once every job that began has ended, so no Archicad is
    left behind."""
    waiting = list(jobs)
    errors: list[BaseException] = []

    def worker(slot: int) -> None:
        own = SlotControl(control, group, slot)
        while True:
            with group.reading:
                if not waiting or errors or stop() or control.abort.is_set():
                    break
                job = waiting.pop(0)
                own.fresh = False
                try:
                    job(own)
                except BaseException as exc:  # noqa: BLE001 - raised again below, in the pass's own thread
                    errors.append(exc)
            own.report(phase="idle")
        own.report(phase="idle")

    threads = [threading.Thread(target=worker, args=(slot,), name=f"test {slot + 1}") for slot in range(group.at_once)]
    for thread in threads:
        thread.start()
    for thread in threads:
        thread.join()
    if errors:
        raise errors[0]


# --- main itself, its checks shared out ----------------------------------------------------------------

def share_out(checks: list[Path], parts: int, seconds: dict[str, float]) -> list[list[Path]]:
    """The check files in this many shares that take about as long as each other: the longest first, each to the share
    with the least so far. One not timed before counts as a usual one; with none timed, by its number of steps."""
    timed = [seconds[p.name] for p in checks if p.name in seconds]
    usual = statistics.median(timed) if timed else None

    def weight(path: Path) -> float:
        if usual is not None:
            return seconds.get(path.name, usual)
        try:
            return 1.0 + len(json.loads(path.read_text(encoding="utf-8")).get("steps", []))
        except (OSError, ValueError, AttributeError):
            return 1.0
    shares: list[list[Path]] = [[] for _ in range(parts)]
    sums = [0.0] * parts
    for took, path in sorted(((weight(p), p) for p in checks), key=lambda x: (-x[0], x[1].name)):
        least = sums.index(min(sums))
        shares[least].append(path)
        sums[least] += took
    return [sorted(share, key=lambda p: p.name) for share in shares if share]


class MainInParts:
    """The test of main with every check (tapir_test_runner.test_baseline), shared by several Archicads. Each of the
    pass's first jobs is one part: the first fetches what all need while the others wait (Group.reading), and the last
    to end puts the rows together and posts one result, as one Archicad would.

    A check file makes what it needs itself, so any share of them may run in any Archicad. What Archicad keeps beyond
    its project is the exception, and another share is another order: so whatever failed, or did not run, is run again
    in one more Archicad started for it, and that result counts. The posted result says so and names them."""

    def __init__(self, parts: int, ac: dict,
                 prepare: Callable[[Path, r.Control], tuple[dict | None, dict | None]],
                 finish: Callable[[dict, list[dict], str, str, str], dict], done: Callable[[dict], None]):
        self.parts, self.ac, self.prepare, self.finish, self.done = parts, ac, prepare, finish, done
        self.folder: tempfile.TemporaryDirectory | None = None
        self.job: dict | None = None
        self.shares: list[list[Path]] = []
        self.begun, self.count, self.running = False, 0, 0
        self.rows: list[dict] = []
        self.again: set[str] = set()  # the files of a part that could not be tested at all
        self.version, self.label = "?", ""
        self.stopped: r.Stopped | None = None

    def part(self, own: r.Control) -> None:
        """One job of run_jobs, which holds Group.reading but for the time its checks run."""
        own.fresh = True  # what every other result is measured by
        if not self.begun:
            self.begun = True
            self._begin(own)
        if not self.shares:
            return
        share = self.shares.pop(0)
        number = self.count - len(self.shares)
        own.report(phase="downloading", number=self.job["target"]["number"], ac=self.ac["version"],
                   part=f"{number} of {self.count}")
        try:
            rows, self.version, self.label = r.run_installed(self.ac, self.job["build"], share, own)
            self.rows += rows
        except r.Stopped as exc:
            self.stopped = exc
        except (RuntimeError, r.TapirError, urllib.error.URLError):
            self.again |= {path.name for path in share}  # this Archicad did not start, or not quit: once more below
        self.running -= 1
        if self.running == 0:
            self._end(own)

    def _begin(self, own: r.Control) -> None:
        self.folder = tempfile.TemporaryDirectory(ignore_cleanup_errors=True)
        try:
            result, self.job = self.prepare(Path(self.folder.name), own)
        except (RuntimeError, r.TapirError, urllib.error.URLError) as exc:
            # A problem with main's build does not keep the pull requests from being tested.
            result = self._outcome("error", f"stopped - {exc}")
        if self.job is not None:
            self.shares = share_out(self.job["checks"], self.parts, r.known_seconds())
            self.count = self.running = len(self.shares)
        elif result is not None:
            self.done(result)

    def _outcome(self, state: str, text: str) -> dict:
        target = self.job["target"] if self.job else {"number": 0, "head": {"sha": ""}}
        return r.outcome(target, self.ac, state, f"main: {text}")

    def _end(self, own: r.Control) -> None:
        """All parts have ended: what failed once more, then one result."""
        self.running = -1
        try:
            if self.stopped is None:
                note = self._second_look(own)
                order = {path.name: i for i, path in enumerate(self.job["checks"])}
                self.rows.sort(key=lambda row: order.get(row.get("file"), len(order)))
                self.done(self.finish(self.job, self.rows, self.version, self.label, note))
                return
        except r.Stopped as exc:
            self.stopped = exc
        except (RuntimeError, r.TapirError, urllib.error.URLError) as exc:
            self.done(self._outcome("error", f"stopped - {exc}"))
            return
        self.done(self._outcome("stopped", f"{self.stopped}; your add-on is back, nothing was posted"))

    def _second_look(self, own: r.Control) -> str:
        failed = {row["file"] for row in self.rows if row.get("file") and row["ok"] is False}
        again = failed | self.again | {row["file"] for row in self.rows if row.get("file") and row["what"] == r.NOT_RUN}
        passed: list[str] = []
        if again:
            own.report(phase="downloading", number=self.job["target"]["number"], ac=self.ac["version"], part="again")
            rows, self.version, self.label = r.run_installed(
                self.ac, self.job["build"], [p for p in self.job["checks"] if p.name in again], own)
            still = {row.get("file") for row in rows if row["ok"] is False or row["what"] == r.NOT_RUN}
            passed = sorted(failed - still)
            self.rows = [row for row in self.rows if row.get("file") not in again] + rows
        return (f"<sub>Tested in {self.count} Archicads side by side, each with a share of the checks; whatever failed "
                "there was run again in a fresh one, and that result counts."
                + (f" Failed at first and passed then: {', '.join(passed)}." if passed else "") + "</sub>\n")

    def close(self) -> None:
        """After the pass: a test that was cut short (an error elsewhere, a stop before every part began) says so."""
        if self.begun and self.job is not None and self.running > 0:
            self.running = -1
            self.done(self._outcome("stopped", "stopped before every part was tested, nothing was posted"))
        if self.folder is not None:
            self.folder.cleanup()
