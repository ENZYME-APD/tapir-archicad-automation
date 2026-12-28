"""What the runner did, for a tester to attach to a report: every line of the window's log, with the
date, in runner-log.txt, and when the window or a test stands still, the stack of every thread in a
hang-<time>.txt (a pass that sat on "Testing ..." for an hour left nothing to go on). Both are in the
runner's folder of its own (%LOCALAPPDATA%\\TapirRunner on Windows, ~/.local/share/TapirRunner on a
Mac). Standard library only, no tkinter, so the tests run it anywhere.
"""
from __future__ import annotations

import contextlib
import sys
import threading
import time
import traceback
from pathlib import Path
from typing import Callable

LOG_NAME = "runner-log.txt"
OLD_LOG_NAME = "runner-log.old.txt"
LOG_LIMIT = 1_000_000  # bytes; then the log becomes runner-log.old.txt and a new one starts
# The window redraws every half second: a minute without that is a window that no longer answers.
WINDOW_LIMIT = 60
# A test reports each step, each phase and each line; Archicad's start (startTimeout, 300 s by default),
# its quit (180 s) and a download (300 s) are the longest quiet times. Twenty minutes is none of those.
WORK_LIMIT = 20 * 60
CHECK_EVERY = 15


def stamp(wall: float) -> str:
    return time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(wall))


def append_log(folder: Path, text: str, wall: Callable[[], float] = time.time) -> None:
    """Adds one line to runner-log.txt; never fails the window for it."""
    path = folder / LOG_NAME
    try:
        if path.exists() and path.stat().st_size > LOG_LIMIT:
            path.replace(folder / OLD_LOG_NAME)
        with path.open("a", encoding="utf-8") as file:
            file.write(f"{stamp(wall())} {text}\n")
    except OSError:
        pass


def thread_stacks() -> str:
    """Where every thread of the runner is now: the window's own (MainThread) and the test's."""
    names = {t.ident: t.name for t in threading.enumerate()}
    parts = []
    for ident, frame in sys._current_frames().items():
        parts.append(f"--- thread {names.get(ident, '?')} ({ident})\n" + "".join(traceback.format_stack(frame)))
    return "\n".join(parts)


class Watchdog:
    """Notices a window that stopped redrawing (window_beat is no longer called) or a test that has
    reported nothing for work_limit seconds, and writes once per such stretch where each thread is.

    The window calls window_beat on every redraw, work_beat on every report of the test (a line of
    the log, a step, a phase), and busy(True/False) when a test starts and ends."""

    def __init__(self, folder: Path, on_dump: Callable[[Path, str], None] = lambda path, why: None,
                 window_limit: float = WINDOW_LIMIT, work_limit: float = WORK_LIMIT,
                 clock: Callable[[], float] = time.monotonic, wall: Callable[[], float] = time.time):
        self.folder, self.on_dump = folder, on_dump
        self.window_limit, self.work_limit = window_limit, work_limit
        self.clock, self.wall = clock, wall
        self.window_seen = self.work_seen = clock()
        self.working = False
        self.questions = 0  # yes/no questions open now: the window waits for the tester, which is no hang
        self.dumped: set[str] = set()  # which stands still now and has been written: "window", "work"

    def window_beat(self) -> None:
        self.window_seen = self.clock()
        self.dumped.discard("window")

    def work_beat(self) -> None:
        self.work_seen = self.clock()
        self.dumped.discard("work")

    @contextlib.contextmanager
    def asking(self):
        self.questions += 1
        try:
            yield
        finally:
            self.questions -= 1
            self.window_beat()

    def busy(self, working: bool) -> None:
        self.working = working
        self.work_beat()

    def check(self) -> Path | None:
        """Writes the threads' stacks when something stands still that was not written yet; returns the file."""
        now = self.clock()
        why = kind = None
        if not self.questions and now - self.window_seen > self.window_limit and "window" not in self.dumped:
            kind, why = "window", f"the window has not redrawn for {int(now - self.window_seen)} s"
        elif self.working and now - self.work_seen > self.work_limit and "work" not in self.dumped:
            kind, why = "work", f"the test has reported nothing for {int(now - self.work_seen) // 60} min"
        if kind is None:
            return None
        self.dumped.add(kind)
        path = self.folder / time.strftime("hang-%Y%m%d-%H%M%S.txt", time.localtime(self.wall()))
        try:
            path.write_text(f"{stamp(self.wall())} {why}\n\n{thread_stacks()}", encoding="utf-8")
        except OSError:
            return None
        append_log(self.folder, f"{why}; where the runner is: {path}", self.wall)
        self.on_dump(path, why)
        return path

    def start(self, every: float = CHECK_EVERY) -> threading.Thread:
        def loop():
            while True:
                time.sleep(every)
                try:
                    self.check()
                except Exception:  # noqa: BLE001 - a watchdog that fails must not end the runner
                    pass
        thread = threading.Thread(target=loop, name="watchdog", daemon=True)
        thread.start()
        return thread
