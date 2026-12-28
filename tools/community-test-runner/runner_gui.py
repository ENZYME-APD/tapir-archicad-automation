"""'gui': a small window for testers. Lists the open pull requests with their checks, builds and
last results, narrowed down by filters (runner_filter); tests the selected ones or everything due; tests what is labelled every pollMinutes
unless paused; shows what happens. 'Try selected by hand' opens a change a check cannot test (a dialog, a
menu) in an Archicad the tester uses, and posts what they found (TryWindow). Uses the same functions as the command line (tkinter, standard
library). Tests never touch an Archicad that is open: close it and the next test runs. Benchmark is
the one action that uses an open Archicad, and only when its project is empty and untitled.
"""
from __future__ import annotations

import queue
import shlex
import subprocess
import sys
import threading
import time
import tkinter as tk
import webbrowser
from pathlib import Path
from tkinter import messagebox, ttk

import runner_bench
import runner_filter
import runner_hotswap
import runner_parallel
import runner_trace
import tapir_test_runner as r

# The Tapir icon (docs/assets/favicon.svg at 64 pixels) for the window, instead of Tk's feather (#2735).
ICON_FILE = Path(__file__).with_name("tapir_icon.png")
GUIDE_URL = "https://archicad-api.com/test/"


def applescript_string(text: str) -> str:
    """text as an AppleScript string literal."""
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def set_tapir_icon(root: tk.Misc):
    """Gives root, and the windows opened after it, the Tapir icon. Returns the image, which the caller
    keeps; None when it cannot be shown (the icon is cosmetic)."""
    try:
        image = tk.PhotoImage(master=root, file=str(ICON_FILE))
        root.iconphoto(True, image)
        return image
    except tk.TclError:
        return None


def tapir_line(info: dict, busy: bool, number: int | None = None) -> str:
    """One Archicad's part of the 'Tapir in Archicad' line: {"ac", "own", "test"} from
    Installation.in_place() or a test's report."""
    own = f"your Tapir {info['own']}" if info.get("own") else "your own Tapir"
    if not info.get("test"):
        return f"AC{info['ac']}: {own}"
    build = f"the test build {info['test']}" + (f" of #{number}" if number else "")
    if busy:
        return f"AC{info['ac']}: {build} while the test runs; {own} comes back after it"
    return f"AC{info['ac']}: {build} is still in place; 'Put my add-on back' brings back {own}"


def shown(row: dict, every: bool) -> bool:
    """A row is listed unless its details say it has no checks to run (none of its own, none related, not
    every check); one labelled to try by hand is always listed."""
    return every or bool(row.get("try")) or bool(row.get("every")) or bool(row.get("related")) or row.get("checks") != 0


def last_text(row: dict) -> str:
    """The Last column: what is due again first ("try again: new commit ..."), then the last results, each
    marked "(older commit)" when it is for an earlier commit than the one to test now."""
    return "; ".join(x for x in ([row["again"]] if row.get("again") else []) + row["last"]) or "-"


# The list's columns: the least and the usual width; what a wide window has more goes to STRETCH.
COLUMNS = {"pr": (50, 55), "title": (150, 290), "labels": (120, 180), "branch": (50, 90), "checks": (60, 95),
           "builds": (90, 125), "last": (130, 220)}
STRETCH = ("title", "labels", "last")


def column_widths(total: int) -> dict[str, int]:
    """The columns' widths in a list this wide: each gives way by its share, down to its least width."""
    least, usual = (sum(sizes) for sizes in zip(*COLUMNS.values()))
    if total >= usual:
        more = (total - usual) // len(STRETCH)
        return {name: width + (more if name in STRETCH else 0) for name, (_, width) in COLUMNS.items()}
    share = max(0, total - least) / (usual - least)
    return {name: low + int((width - low) * share) for name, (low, width) in COLUMNS.items()}


def checks_text(row: dict) -> str:
    """The Checks column: how many checks (its own + the related ones, or all), and 'try' when the change is
    to be tried by hand."""
    own, related = row.get("checks"), row.get("related") or 0
    count = "all" if row.get("every") else f"{own} + {related} related" if related \
        else str(own) if own or not row.get("try") else ""
    return ", ".join(x for x in (count, "try" if row.get("try") else "") if x)


class RunnerWindow:
    def __init__(self, root: tk.Tk, cfg: dict):
        self.root, self.cfg = root, cfg
        self.events: queue.Queue = queue.Queue()
        # Every log line goes to runner-log.txt too, and a window or a test that stands still leaves
        # where each thread was in a hang-<time>.txt, both in the runner's own folder.
        self.trace_folder = r.host.state_dir()
        self.watchdog = runner_trace.Watchdog(self.trace_folder, on_dump=lambda path, why: self.events.put(
            ("trace", f"{why}; what the runner is doing is saved in {path}: please attach that file to your report")))
        self.watchdog.start()
        self.busy = False
        self.stop_requested = False
        self.control: r.Control | None = None  # the running test's progress and Stop now
        self.progress: dict = {}
        self.slots: dict[int, dict] = {}  # what each of several tests at once is doing (show_slots)
        self.progress_since = 0.0
        self.trying: TryWindow | None = None  # open while a change is tried by hand: no automatic pass meanwhile
        self.rows: list[dict] = []
        self.listed: dict[int, dict] = {}  # the rows the list is made of, those a filter hides included
        self.filters = runner_filter.clean(cfg.get(runner_filter.SETTING))
        self.save_filters_later: str | None = None  # the timer of save_filters
        self.paused = tk.BooleanVar(value=False)
        self.post = tk.BooleanVar(value=True)
        self.every = tk.BooleanVar(value=False)
        self.next_pass = time.monotonic() + 5
        # When the runner next asks GitHub whether main has a newer one (check_runner_version), and
        # whether it found one to put in place once no test runs (pump).
        self.next_update_check = time.monotonic() + r.UPDATE_CHECK_HOURS * 3600
        self.update_waiting = False
        versions = ", ".join("AC" + r.ac_id(a) for a in cfg["archicads"]) or "no Archicad configured"

        root.title(f"Tapir test runner {r.runner_version()}")
        root.geometry("1080x600")
        root.minsize(720, 420)
        # A grid, so the list and the log share what is left; in a small window neither pushes the buttons out.
        root.columnconfigure(0, weight=1)
        root.rowconfigure(3, weight=3)
        root.rowconfigure(7, weight=1)
        top = ttk.Frame(root, padding=(10, 8))
        top.grid(row=0, sticky="ew")
        self.status = ttk.Label(top, text=f"{versions} - starting")
        self.status.pack(side="left")
        ttk.Checkbutton(top, text="Pause automatic testing", variable=self.paused).pack(side="right")
        # Shown only when main has a newer runner (check_runner_version).
        self.update_button = ttk.Button(top, text="Update the runner", command=self.update_runner)
        # Which Tapir each Archicad loads: the tester's, or the test build while a test runs.
        self.tapir: dict[str, dict] = {}
        installed = ttk.Frame(root, padding=(10, 0, 10, 6))
        installed.grid(row=1, sticky="ew")
        self.tapir_text = ttk.Label(installed, text="Tapir in Archicad: reading ...")
        self.tapir_text.pack(side="left")

        self.filter_bar().grid(row=2, sticky="ew")
        frame = ttk.Frame(root, padding=(10, 0))
        frame.grid(row=3, sticky="nsew")
        self.table = ttk.Treeview(frame, columns=list(COLUMNS), show="headings", selectmode="extended", height=10)
        for name, (least, width) in COLUMNS.items():
            self.table.heading(name, text=name.capitalize() if name != "pr" else "PR")
            self.table.column(name, width=width, minwidth=least, stretch=name in STRETCH)
        self.table.bind("<Configure>", self.fit_columns)
        self.table.tag_configure("untestable", foreground="gray")
        self.table.tag_configure("again", foreground="#b54708")  # a new commit since it was tested or tried
        bar = ttk.Scrollbar(frame, orient="vertical", command=self.table.yview)
        bar.pack(side="right", fill="y")  # first, or a narrow window has no room left for it
        self.table.pack(side="left", fill="both", expand=True)
        self.table.configure(yscrollcommand=bar.set)
        self.table.bind("<Double-1>", lambda _e: self.open_selected())

        buttons = ttk.Frame(root, padding=(10, 6))
        buttons.grid(row=4, sticky="ew")
        self.actions = [ttk.Button(buttons, text="Test selected", command=self.test_selected),
                        ttk.Button(buttons, text="Test everything due", command=self.test_due),
                        ttk.Button(buttons, text="Refresh", command=self.refresh),
                        ttk.Button(buttons, text="Open on GitHub", command=self.open_selected),
                        ttk.Button(buttons, text="Put my add-on back", command=self.restore),
                        ttk.Button(buttons, text="Benchmark open Archicad", command=self.benchmark)]
        self.restore_button = self.actions[4]  # clickable only while a test build is in place (restore_state)
        self.restore_button.configure(state="disabled")
        for button in self.actions:
            button.pack(side="left", padx=(0, 6))
        self.stop_button = ttk.Button(buttons, text="Stop after this test", command=self.request_stop, state="disabled")
        self.stop_button.pack(side="left")
        ttk.Button(buttons, text="Help", command=self.help).pack(side="right", padx=(6, 0))
        ttk.Button(buttons, text="Settings", command=self.settings).pack(side="right", padx=(6, 0))
        options = ttk.Frame(root, padding=(10, 0, 10, 6))
        options.grid(row=5, sticky="ew")
        ttk.Checkbutton(options, text="Post results on GitHub", variable=self.post).pack(side="left")
        # Without its own checks a pull request has nothing to test, unless every check is run.
        ttk.Checkbutton(options, text="Run every check, not only the change's own", variable=self.every,
                        command=self.show_rows).pack(side="left", padx=12)
        # Several Archicads at once (runner_parallel); kept in the configuration, so automatic tests use it too.
        self.at_once = tk.BooleanVar(value=r.at_once(cfg) > 1)
        possible = any(runner_parallel.possible(ac) for ac in cfg["archicads"])
        self.at_once_box = ttk.Checkbutton(options, text="Test up to 4 at once", variable=self.at_once,
                                           command=self.save_at_once, state="normal" if possible else "disabled")
        self.at_once_box.pack(side="left")
        # One Archicad for many tests (runner_hotswap); gray where its loader is not there.
        self.hot_swap = tk.BooleanVar(value=r.hot_swap(cfg))
        self.hot_swap_box = ttk.Checkbutton(
            options, text="Hot swap builds", variable=self.hot_swap, command=self.save_hot_swap,
            state="normal" if any(runner_hotswap.possible(ac) for ac in cfg["archicads"]) else "disabled")
        self.hot_swap_box.pack(side="left", padx=12)
        ttk.Button(options, text="Ask for a build", command=self.ask_build).pack(side="right")
        # A change no check can test (a dialog, a menu): its build in an Archicad the tester uses (TryWindow).
        self.try_button = ttk.Button(options, text="Try selected by hand", command=self.try_selected)
        self.try_button.pack(side="right", padx=(0, 6))
        self.actions.append(self.try_button)
        # Archicad on the runner's own desktop can't be seen; this switches there (Windows only).
        if any_hidden(cfg):
            ttk.Button(options, text="Show Archicad", command=self.show_archicad).pack(side="right", padx=(0, 6))
        self.offered_show = 0.0  # when the window last offered it, so a run of errors asks once
        self.warned_autosave: set[str] = set()  # the AutoSave notes already shown, so each pass does not ask again

        # What the running test is doing, so a quiet Archicad never looks like a computer taken over.
        progress = ttk.Frame(root, padding=(10, 0, 10, 6))
        progress.grid(row=6, sticky="ew")
        self.progress_bar = ttk.Progressbar(progress, length=240, maximum=100, mode="determinate")
        self.progress_bar.pack(side="left")
        # Next to what it stops; the button row above is full on small screens.
        self.stop_now_button = ttk.Button(progress, text="Stop now", command=self.stop_now, state="disabled")
        self.stop_now_button.pack(side="right")
        self.progress_text = ttk.Label(progress, text="")
        self.progress_text.pack(side="left", padx=(10, 0))

        self.log_box = tk.Text(root, height=9, wrap="word", state="disabled", padx=6, pady=4)
        self.log_box.grid(row=7, sticky="nsew", padx=10, pady=(0, 10))
        self.log(f"Tapir test runner {r.runner_version()}. Close Archicad to let tests run; your own Tapir is put back after every test.")
        self.refresh()
        self.check_runner_version()
        self.read_tapir()
        root.after(200, self.pump)

    # --- the worker ------------------------------------------------------------------------------

    def work(self, label: str, job) -> None:
        if self.busy:
            self.log("busy - wait for the current test to finish")
            return
        self.busy, self.stop_requested = True, False
        self.watchdog.busy(True)
        self.set_buttons("disabled")
        self.events.put(("status", label))

        def target():
            try:
                job()
            except Exception as exc:  # noqa: BLE001 - shown to the tester instead of a silent thread
                text = str(exc)
                if "no GitHub token" in text or "request limit" in text:
                    text = "No working GitHub token. Click Settings and paste a token (see Help, step 3)."
                self.events.put(("log", f"stopped: {text}"))
            finally:
                self.events.put(("done", None))
        threading.Thread(target=target, daemon=True).start()

    def ask(self, title: str, text: str, parent: tk.Misc | None = None) -> bool:
        """A yes/no question. The window waits for the answer, which is no hang; the log file says what
        was asked and answered, so a question nobody saw shows there."""
        runner_trace.append_log(self.trace_folder, f"asked: {title}")
        with self.watchdog.asking():
            answer = messagebox.askyesno(title, text, parent=parent or self.root)
        runner_trace.append_log(self.trace_folder, f"answered {'yes' if answer else 'no'}: {title}")
        return answer

    def log(self, text: str, to_file: bool = True) -> None:
        if to_file:
            runner_trace.append_log(self.trace_folder, text)
        self.log_box.configure(state="normal")
        self.log_box.insert("end", time.strftime("%H:%M ") + text + "\n")
        self.log_box.see("end")
        self.log_box.configure(state="disabled")

    def pump(self) -> None:
        """Takes the worker's events every half second. It always comes back: an event that fails is said
        in the log, never the end of the loop, which once left the window frozen
        after every pass, its buttons off and Stop now doing nothing."""
        try:
            self.watchdog.window_beat()
            while True:
                try:
                    kind, value = self.events.get_nowait()
                except queue.Empty:
                    break
                try:
                    self.handle(kind, value)
                except Exception as exc:  # noqa: BLE001 - one bad event must not stop the window
                    self.log(f"the window could not show '{kind}' ({type(exc).__name__}: {exc}); please report this")
            if self.busy and self.progress:
                self.progress_text.configure(text=self.progress_line())
            if not self.busy and not self.trying and time.monotonic() >= self.next_update_check:
                self.next_update_check = time.monotonic() + r.UPDATE_CHECK_HOURS * 3600
                self.check_runner_version()
            if not self.busy and not self.trying and not self.paused.get() and self.update_waiting:
                # Not while paused: the tester paused for a reason, and a new runner starts unpaused.
                self.update_waiting = False
                self.update_runner(automatic=True)
            elif not self.busy:
                if self.trying:
                    self.status.configure(text="Trying a change by hand: automatic testing waits")
                    self.next_pass = max(self.next_pass, time.monotonic() + 60)
                elif self.paused.get():
                    self.status.configure(text="Automatic testing paused")
                else:
                    left = max(0, int(self.next_pass - time.monotonic()))
                    self.status.configure(text=f"Next automatic pass in {left // 60} min {left % 60:02d} s")
                    if left == 0:
                        self.test_due(automatic=True)
        finally:
            self.root.after(500, self.pump)

    def handle(self, kind: str, value) -> None:
        """One event of the worker (see work and run)."""
        if kind == "trace":  # the watchdog's own line, already in the file; no sign that the test moves
            self.log(value, to_file=False)
            return
        self.watchdog.work_beat()  # the test, or reading GitHub, said something: it still moves
        if kind == "log":
            self.log(value)
            if r.HIDDEN_HINT in value:
                self.offer_show()
            if r.AUTOSAVE_NOTE in value:
                self.warn_autosave(value)
        elif kind == "status":
            self.status.configure(text=value)
        elif kind == "rows":
            self.fill(value)
        elif kind == "row":
            self.upsert(value)
        elif kind == "progress":
            if value is None:  # the pass has ended: clear the bar and the line
                self.show_progress(None)
                return
            value = dict(value)
            tapir = value.pop("tapir", None)
            if tapir:
                self.show_tapir(tapir)
            if value:
                self.show_progress(value)
        elif kind == "tapir":
            self.show_tapir(value)
        elif kind == "update":
            if r.auto_update_on(self.cfg):
                if not self.update_waiting:
                    self.log("A newer version of this runner is on GitHub: it updates itself and starts again "
                             + ("once nothing is running." if self.busy or self.trying
                                else "when you resume automatic testing." if self.paused.get() else "now."))
                self.update_waiting = True  # pump starts it once no test runs and no change is tried by hand
            else:
                self.update_button.pack(side="right", padx=(0, 12))
                self.log(value)
        elif kind == "updated":
            self.after_update(value)
        elif kind == "try":
            self.open_try(value)
        elif kind == "tried":
            if self.trying:
                self.trying.archicad_closed(value)
        elif kind == "done":
            self.busy = False
            self.watchdog.busy(False)
            self.control = None
            self.show_progress(None)
            self.set_buttons("normal")
            self.next_pass = time.monotonic() + self.cfg.get("pollMinutes", 15) * 60
            self.read_tapir()  # what each Archicad loads now, also after a test that stopped early

    def set_buttons(self, state: str) -> None:
        for button in self.actions:
            button.configure(state=state)
        self.stop_button.configure(state="normal" if state == "disabled" else "disabled")
        self.stop_now_button.configure(state="normal" if state == "disabled" and self.control else "disabled")
        self.restore_state()
        self.update_button.configure(state=state)

    def restore_state(self) -> None:
        """'Put my add-on back' has something to do only while a test build is in place and no test runs."""
        left = any(i.get("test") for i in self.tapir.values())
        self.restore_button.configure(state="normal" if left and not self.busy else "disabled")

    def request_stop(self) -> None:
        self.stop_requested = True
        self.log("stopping after the current test")

    def stop_now(self) -> None:
        """Ends the running test at its next safe point: the Archicad it started is closed (by force
        if it does not quit within a minute), your add-on is put back, nothing is posted."""
        if not self.control:
            return
        if not self.ask("Stop the test now?",
                        "The test stops at once. The Archicad the runner started is closed (by force "
                        "if it does not quit within a minute; its empty project is not saved), your own "
                        "Tapir is put back, and nothing is posted.\n\nStop now?", parent=self.root):
            return
        if self.control:
            self.control.stop_now()
            self.stop_requested = True  # and no further test in this pass
            self.stop_now_button.configure(state="disabled")
            self.log("stopping now: closing Archicad and putting your add-on back ...")

    # --- progress ---------------------------------------------------------------------------------

    PHASES = {
        "downloading": "getting the build and the checks",
        "installing": "loading the build into Archicad",
        "starting": "starting Archicad with an empty project (can take a few minutes)",
        "quitting": "quitting Archicad",
        "trying": "Archicad is yours: try the change, then quit Archicad",
        "closing": "closing Archicad",
        "restoring": "putting your add-on back",
        "queued": "waiting for the Archicad before it to start",
        "memory": "waiting for free memory",
        "swapping": "giving an open Archicad this build and a new project",
    }

    def show_progress(self, info: dict | None) -> None:
        """Takes one report of r.Control (a phase, or a step of a check) and draws the bar and the line."""
        if info is None:
            self.progress, self.slots = {}, {}
            self.progress_bar.stop()
            self.progress_bar.configure(mode="determinate", value=0)
            self.progress_text.configure(text="")
            return
        if "slot" in info:
            self.show_slots(dict(info))
            return
        if info.get("phase") == "downloading":
            self.progress, self.progress_since = {}, time.monotonic()
        self.progress.update(info)
        if self.progress.get("phase") == "checks":
            p = self.progress
            done = (p["file"] - 1 + (p["step"] / p["steps"] if p.get("steps") else 1)) / p["files"]
            self.progress_bar.stop()
            self.progress_bar.configure(mode="determinate", value=round(done * 100))
        elif str(self.progress_bar.cget("mode")) != "indeterminate":
            self.progress_bar.configure(mode="indeterminate")
            self.progress_bar.start(15)
        self.progress_text.configure(text=self.progress_line())

    def show_slots(self, info: dict) -> None:
        """One report of one of several tests at once: the bar is how far they are together, the line has each."""
        slot = info.pop("slot")
        if info.get("phase") == "idle":
            self.slots.pop(slot, None)
        else:
            if not self.slots:
                self.progress_since = time.monotonic()
            if info.get("phase") == "downloading":
                self.slots[slot] = {}
            self.slots.setdefault(slot, {}).update(info)
        self.progress = {"slots": True} if self.slots else {}
        done = [(p["file"] - 1) / p["files"] if p.get("phase") == "checks" else 0 for p in self.slots.values()]
        self.progress_bar.stop()
        self.progress_bar.configure(mode="determinate", value=round(100 * sum(done) / len(done)) if done else 0)
        self.progress_text.configure(text=self.progress_line())

    def slots_line(self) -> str:
        """"3 at once: #12 check 4 of 9 | #15 starting | #18 check 1 of 30"."""
        words = {"downloading": "getting the build", "queued": "waiting to start", "starting": "starting",
                 "memory": "waiting for memory", "swapping": "swapping", "quitting": "quitting", "closing": "closing", "restoring": "closing"}
        parts = [(f"#{p['number']} " if p.get("number") else "") + (f"part {p['part']} " if p.get("part") else "")
                 + (f"check {p['file']} of {p['files']}" if p.get("phase") == "checks" else words.get(p.get("phase", ""), "working"))
                 for _, p in sorted(self.slots.items())]
        return f"{len(parts)} at once: " + " | ".join(parts)

    def save_at_once(self) -> None:
        """The checkbox: kept for the next start, and used from the next pass on."""
        try:
            r.save_setting(self.cfg, "atOnce", runner_parallel.MOST if self.at_once.get() else 1)
        except (OSError, ValueError) as exc:
            self.log(f"could not save this setting ({exc}); it is used until the runner is closed")
        if self.at_once.get():
            self.log("Up to 4 Archicads test at the same time, side by side, from the next pass on. They start one after "
                     "the other; another one starts only with enough free memory.")

    def save_hot_swap(self) -> None:
        """The checkbox: kept for the next start, and used from the next pass on."""
        try:
            r.save_setting(self.cfg, "hotSwap", self.hot_swap.get())
        except (OSError, ValueError) as exc:
            self.log(f"could not save this setting ({exc}); it is used until the runner is closed")
        if self.hot_swap.get():
            self.log("Archicad stays open between tests from the next pass on, and gets each test's build and a new project. "
                     "What fails there is run again in a fresh Archicad before it counts. Main and the combined build "
                     "always get a fresh one.")

    def progress_line(self) -> str:
        p = self.progress
        if self.slots:
            took = int(time.monotonic() - self.progress_since)
            return f"{took // 60}:{took % 60:02d}  {self.slots_line()}"
        head = f"#{p['number']} AC{p['ac']}: " if "number" in p else ""
        if p.get("phase") == "checks":
            what = f"check {p['file']} of {p['files']}, step {p['step']} of {p['steps']} ({p['check']})"
        else:
            what = self.PHASES.get(p.get("phase", ""), "working")
        took = int(time.monotonic() - self.progress_since) if self.progress_since else 0
        return f"{took // 60}:{took % 60:02d}  {head}{what}"  # the time first: a long check name is cut, not it

    # --- which Tapir is in place -----------------------------------------------------------------

    def read_tapir(self) -> None:
        """Reads, off the window's thread, which Tapir each Archicad loads now."""
        def job():
            for ac in self.cfg["archicads"]:
                try:
                    self.events.put(("tapir", r.Installation(ac).in_place()))
                except Exception:  # noqa: BLE001 - the line is information; a test still says what it finds
                    self.events.put(("tapir", {"ac": r.ac_id(ac), "own": None, "test": None}))
        threading.Thread(target=job, daemon=True).start()

    def show_tapir(self, info: dict) -> None:
        before = self.tapir.get(info["ac"])
        number = self.progress.get("number") if self.busy else None
        self.tapir[info["ac"]] = info
        self.tapir_text.configure(text="Tapir in Archicad: " + "   |   ".join(
            tapir_line(i, self.busy, number) for _, i in sorted(self.tapir.items())))
        if before is not None and bool(before.get("test")) != bool(info.get("test")):
            self.log(tapir_line(info, self.busy, number) if info.get("test") else f"{tapir_line(info, False)} is back")
        self.restore_state()

    # --- actions ---------------------------------------------------------------------------------

    def filter_bar(self) -> ttk.Frame:
        """The filters above the list (runner_filter), as they were when the runner was last open."""
        frame = ttk.Frame(self.root, padding=(10, 0, 10, 6))
        self.find = tk.StringVar(value=self.filters["text"])
        self.reset_button = ttk.Button(frame, text="Reset filters", command=self.reset_filters)
        self.reset_button.pack(side="right")
        self.count_text = ttk.Label(frame, width=16, anchor="e")
        self.count_text.pack(side="right", padx=(6, 8))
        ttk.Label(frame, text="Find:").pack(side="left")
        entry = ttk.Entry(frame, textvariable=self.find, width=10)
        self.state_box = ttk.Combobox(frame, state="readonly", width=18,
                                      values=["All states", *(name for _, name in runner_filter.STATES)])
        self.state_box.current([key for key, _ in runner_filter.STATES].index(self.filters["state"]) + 1
                               if self.filters["state"] else 0)
        self.label_box = ttk.Combobox(frame, state="readonly", width=18)
        self.show_label_choices([])
        for box, name in ((self.state_box, "State:"), (self.label_box, "Label:")):
            box.pack(side="right")
            ttk.Label(frame, text=name).pack(side="right", padx=(10, 4))
            box.bind("<<ComboboxSelected>>", self.filter_changed)
        entry.pack(side="left", fill="x", expand=True, padx=(4, 0))  # last: it gives way in a narrow window
        self.find.trace_add("write", self.filter_changed)
        return frame

    def show_label_choices(self, rows: list[dict]) -> None:
        label = self.filters["label"]
        choices = runner_filter.label_choices(rows, label)
        self.label_box.configure(values=["All labels", *choices])
        self.label_box.current(choices.index(label) + 1 if label else 0)

    def filter_changed(self, *_) -> None:
        """A filter was changed: shown at once, kept for the next start once the typing has stopped."""
        label, state = self.label_box.current(), self.state_box.current()
        self.filters = {"text": self.find.get(), "label": self.label_box.get() if label > 0 else "",
                        "state": runner_filter.STATES[state - 1][0] if state > 0 else ""}
        for box in (self.label_box, self.state_box):
            box.selection_clear()  # or the chosen text stays marked like selected text
        self.show_rows()
        if self.save_filters_later:
            self.root.after_cancel(self.save_filters_later)
        self.save_filters_later = self.root.after(800, self.save_filters)

    def reset_filters(self) -> None:
        self.label_box.current(0)
        self.state_box.current(0)
        self.find.set("")  # filter_changed follows

    def save_filters(self) -> None:
        self.save_filters_later = None
        try:
            r.save_setting(self.cfg, runner_filter.SETTING, self.filters)
        except (OSError, ValueError) as exc:
            self.log(f"could not save the filters ({exc}); they are used until the runner is closed")

    def fill(self, rows: list[dict]) -> None:
        """The whole list as GitHub has it now."""
        self.listed = {p["number"]: p for p in rows}
        self.show_rows()

    def upsert(self, p: dict) -> None:
        """Adds or updates one row while the list is read."""
        self.listed[p["number"]] = runner_filter.keep_details(self.listed.get(p["number"]), p)
        self.show_rows()

    def show_rows(self) -> None:
        """Brings the table in line with the rows and the filters. Rows that stay are changed in place, so they
        keep the selection and the scroll position; one that goes is no longer selected, so 'Test selected'
        never tests a row that is not seen. A pull request without checks of its own is left out: there is
        nothing to test, unless every check is run."""
        rows = [p for p in self.listed.values() if shown(p, self.every.get())]
        label = self.cfg.get("label", "needs-test")
        visible = [p for p in rows if runner_filter.matches(p, self.filters, label)]
        gone = set(self.table.get_children()) - {str(p["number"]) for p in visible}
        if gone:
            self.table.delete(*gone)
        for index, p in enumerate(visible):
            self.show_row(p, index)
        filtered = runner_filter.active(self.filters)
        self.show_label_choices(rows)
        self.count_text.configure(text=runner_filter.count_text(len(visible), len(rows), filtered))
        self.reset_button.configure(state="normal" if filtered else "disabled")

    def fit_columns(self, event) -> None:
        """Every column fits the window, also the smallest one; the table itself would cut off the last ones."""
        for name, width in column_widths(event.width - 4).items():  # 4: its border
            self.table.column(name, width=width)

    def show_row(self, p: dict, index: int) -> None:
        """One row at its place; details still being read show as '...'."""
        iid = str(p["number"])
        if p["builds"] is None:
            checks, builds, last = "...", "...", "..."
        else:
            checks, builds, last = checks_text(p), r.builds_text(p), last_text(p)
        values = (f"#{p['number']}", p["title"], runner_filter.labels_text(p), p["branch"], checks, builds, last)
        tags = ("untestable",) if not p["testable"] else ("again",) if p.get("again") else ()
        if self.table.exists(iid):
            self.table.item(iid, values=values, tags=tags)
            if self.table.index(iid) != index:
                self.table.move(iid, "", index)
        else:
            self.table.insert("", index, iid=iid, values=values, tags=tags)

    def read_rows(self) -> list[dict]:
        """Reads the list from GitHub; rows appear at once and fill in as their details arrive. One that was
        merged or closed goes when all are read."""
        def on_row(row: dict, done: int, total: int) -> None:
            self.events.put(("row", row))
            if done:
                self.events.put(("status", f"Reading pull requests {done}/{total} ..."))
        rows = r.pull_rows(self.cfg, on_row=on_row)
        self.events.put(("rows", rows))
        return rows

    def why_waiting(self, rows: list[dict]) -> str:
        """One plain sentence on what automatic testing will do, so a quiet window never looks stuck."""
        label = self.cfg.get("label", "needs-test")
        due = [p for p in rows if p["testable"] and label in p["labels"].split(",")]
        open_ = [f"Archicad {a['version']}" for a in self.cfg["archicads"] if r.archicad_running(a["archicadExe"])]
        text = (f"{len(rows)} open pull request(s), {len(due)} marked '{label}' for you to test"
                + ("" if due else " - automatic testing has nothing to do until a developer marks one"
                   " (you can still select a row and click Test selected)"))
        tries = [p for p in rows if p.get("try")]
        again = [p for p in tries if "try again" in p.get("again", "")]
        if again:
            text += (f". {len(again)} tried before got a new commit since, and a try counts only for its own commit:"
                     f" try again (#{', #'.join(str(p['number']) for p in again[:5])})")
        if tries:
            text += (f". {len(tries)} marked '{self.cfg.get('tryLabel', 'needs-try')}' to try by hand "
                     f"(#{', #'.join(str(p['number']) for p in tries[:5])}): select one and click Try selected by hand")
        hidden = sum(1 for p in rows if not shown(p, self.every.get()))
        if hidden:
            text += (f". {hidden} without checks of their own are not listed (nothing to test; "
                     "'Run every check' lists them)")
        if runner_filter.active(self.filters):
            text += (". The filters above the list only change what you see: automatic testing and "
                     "'Test everything due' test what the filters hide too")
        if open_:
            text += f". {', '.join(open_)} is open: tests wait until you close it"
        return text + "."

    def check_runner_version(self) -> None:
        """Asks whether main has a newer runner (r.runner_update_notice), at start and every
        r.UPDATE_CHECK_HOURS; next to the worker, so it never holds up a test, and silent when GitHub
        cannot be asked. A newer one is put in place by itself between tests (see handle, "update"),
        or, with "autoUpdate": false, shows 'Update the runner'."""
        def job():
            if r.refresh_skill(self.cfg):
                self.events.put(("log", "updated the Claude Code skill (tapir-pr-test) to main's"))
            if r.runner_update_notice(self.cfg):
                self.events.put(("update", "A newer version of this runner is on GitHub: click 'Update the runner' "
                                           "at the top to get it."))
        threading.Thread(target=job, daemon=True).start()

    def update_runner(self, automatic: bool = False) -> None:
        """The update: by the button (asks first), or by itself between tests (automatic), which then
        starts the new runner without asking, as nobody may be at the window."""
        if self.busy:
            self.log("busy - update the runner when the current test has finished")
            return
        if not automatic and not self.ask(
                "Update the runner?",
                "The runner downloads the files that changed on GitHub (main), checks each one, "
                "and replaces them in this folder. Your settings and token stay as they are.\n\n"
                "Update now?", parent=self.root):
            return

        def job():
            names = r.update_runner(self.cfg)
            self.events.put(("updated", (names, automatic)))
        self.work("Updating the runner ...", job)

    def after_update(self, value) -> None:
        names, automatic = value
        if not names:
            self.log("the runner is already up to date")
            self.update_button.pack_forget()
            return
        self.log("updated: " + ", ".join(names))
        self.update_button.pack_forget()
        if automatic or self.ask("Runner updated", "The new version is in place. Restart the runner now to use it?",
                                 parent=self.root):
            if automatic:
                self.log("starting the new runner")
            subprocess.Popen([sys.executable, str(Path(r.__file__).resolve()), "gui", "--config", self.cfg["_path"]],
                             cwd=str(Path(r.__file__).resolve().parent))
            self.root.quit()  # ends mainloop; destroying the window here would leave pump() scheduling on it

    def ask_build(self) -> None:
        """Asks GitHub to build the selected pull requests (r.request_build); off the window's thread."""
        numbers = [int(i) for i in self.table.selection()]
        if not numbers:
            self.log("select a pull request first")
            return

        def job():
            for number in numbers:
                try:
                    self.events.put(("log", r.request_build(self.cfg, number)))
                except Exception as exc:  # noqa: BLE001 - said in the log instead of a silent thread
                    self.events.put(("log", f"#{number}: could not ask GitHub for a build ({exc})"))
        threading.Thread(target=job, daemon=True).start()

    def refresh(self) -> None:
        def job():
            self.rows = self.read_rows()
            self.events.put(("log", self.why_waiting(self.rows)))
        self.work("Reading pull requests ...", job)

    def run(self, numbers: list[int] | None) -> None:
        if self.busy:
            self.log("busy - wait for the current test to finish")
            return
        control = r.Control(progress=lambda info: self.events.put(("progress", info)))
        self.control = control

        def job():
            results = r.run_pass(self.cfg, self.post.get(), numbers, every=self.every.get(), as_brief=True,
                                 log=lambda text: self.events.put(("log", text)), stop=lambda: self.stop_requested,
                                 control=control, at_once=runner_parallel.MOST if self.at_once.get() else 1,
                                 hot_swap=self.hot_swap.get())
            tested = [x for x in results if x["state"] == "tested"]
            self.events.put(("progress", None))
            self.events.put(("log", f"pass finished: {len(tested)} tested, {len(results) - len(tested)} skipped or stopped"
                             if results else "pass finished: nothing to test"))
            if tested or not self.rows:  # re-reading a hundred pull requests every pass would use up GitHub's limit
                self.rows = self.read_rows()
            self.events.put(("log", self.why_waiting(self.rows)))
        self.work("Testing ...", job)

    def test_selected(self) -> None:
        numbers = [int(i) for i in self.table.selection()]
        if not numbers:
            self.log("select one or more pull requests first")
            return
        self.run(numbers)

    # --- trying a change by hand -------------------------------------------------------------------

    def try_selected(self) -> None:
        """Reads the selected pull request (off the window's thread), then opens its TryWindow."""
        numbers = [int(i) for i in self.table.selection()]
        if len(numbers) != 1:
            self.log("select one pull request to try by hand")
            return
        if self.trying:
            self.trying.window.lift()
            return

        def job():
            gh = r.GitHub(self.cfg["repo"], r.get_token(self.cfg), self.cfg.get("neverPost"))
            pull = gh.pull(numbers[0])
            built = gh.built_versions(pull["head"]["sha"])
            self.events.put(("try", {"pull": pull, "built": built, "login": gh.login()}))
        self.work(f"Reading #{numbers[0]} ...", job)

    def open_try(self, info: dict) -> None:
        try:
            ac = r.try_version(self.cfg, info["built"])
        except RuntimeError as exc:
            self.log(f"#{info['pull']['number']}: {exc}")
            return
        self.trying = TryWindow(self, info["pull"], info["built"], ac, info["login"])

    def start_try(self, pull: dict, ac: dict) -> None:
        """Runs the try (r.try_pull) as the window's job; its result goes back to the TryWindow."""
        control = r.Control(progress=lambda info: self.events.put(("progress", info)))
        self.control = control

        def job():
            gh = r.GitHub(self.cfg["repo"], r.get_token(self.cfg), self.cfg.get("neverPost"))
            try:
                result = r.try_pull(gh, self.cfg, pull, ac, control, on_ready=lambda label, version: self.events.put(
                    ("log", f"#{pull['number']}: Archicad {label} is ready with Tapir {version}. Try the change, "
                            "then quit Archicad (don't save): your own Tapir comes back.")))
            except r.Stopped as exc:
                result = r.outcome(pull, ac, "stopped", f"{exc}; your add-on is back, nothing was posted")
            except Exception as exc:  # noqa: BLE001 - the try window has to hear of it, not only the log
                result = r.outcome(pull, ac, "error", f"stopped - {exc}")
            self.events.put(("log", r.format_outcome(result, True) if result["state"] != "tried"
                             else f"#{pull['number']}: Archicad closed, your own Tapir is back"))
            self.events.put(("tried", result))
        self.work(f"Trying #{pull['number']} by hand ...", job)

    def post_try(self, result: dict, works: bool, note: str, login: str) -> None:
        def job():
            gh = r.GitHub(self.cfg["repo"], r.get_token(self.cfg), self.cfg.get("neverPost"))
            r.post_try(gh, result, works, note, login)
            self.events.put(("log", f"#{result['number']}: posted what you found. Thank you!"))
            self.rows = self.read_rows()
        self.work("Posting ...", job)

    def test_due(self, automatic: bool = False) -> None:
        if automatic:
            self.next_pass = time.monotonic() + self.cfg.get("pollMinutes", 15) * 60
        self.run(None)

    def settings(self) -> None:
        """Runs 'setup' in a console window of its own (it asks questions); the window reads the result on restart."""
        python = Path(sys.executable)
        if python.name.lower() == "pythonw.exe":  # pythonw has no console to answer in
            python = python.with_name("python.exe")
        command = [str(python), str(Path(r.__file__).resolve()), "setup", "--config", self.cfg["_path"]]
        if r.MACOS:  # a window started from Finder has no terminal: setup gets one in Terminal
            line = " ".join(shlex.quote(part) for part in command)
            subprocess.Popen(["osascript", "-e", 'tell application "Terminal" to activate',
                              "-e", f'tell application "Terminal" to do script {applescript_string(line)}'])
        else:
            subprocess.Popen(command, creationflags=getattr(subprocess, "CREATE_NEW_CONSOLE", 0))
        self.log("Settings opened in a new window. Close and reopen this window afterwards to use them.")

    def show_archicad(self) -> None:
        """Switches the screen to the runner's own desktop, where a hidden Archicad shows its dialogs; a
        small window there switches back."""
        python = Path(sys.executable)
        if python.name.lower() == "python.exe" and python.with_name("pythonw.exe").exists():
            python = python.with_name("pythonw.exe")  # the button that switches back needs no console
        if not runner_show_desktop(str(python)):
            self.log("No Archicad is open on the runner's own desktop.")

    def offer_show(self) -> None:
        """An error says Archicad is stuck where the tester can't see it: offer to go there, at most every
        ten minutes."""
        if time.monotonic() - self.offered_show < 600:
            return
        self.offered_show = time.monotonic()
        if self.ask("Archicad needs you",
                    "Archicad is open on the runner's own desktop, where you can't see it, and is most "
                    "likely waiting at a dialog.\n\nShow it now? Answer or close it there, then click "
                    "'Back to my desktop' and 'Put my add-on back'. If it offers to open a project "
                    "recovered after a crash, open it: declining deletes it for good.", parent=self.root):
            self.show_archicad()

    def warn_autosave(self, text: str) -> None:
        """Archicad kept unsaved work from a crash, so the runner leaves that Archicad alone: said once per
        note, in a dialog, as a line in the log is easily missed and the work is the tester's own."""
        start = text.rfind("Archicad", 0, text.find(r.AUTOSAVE_NOTE))
        note = text[start:] if start >= 0 else text  # without "AC30 skipped: " in front
        if note in self.warned_autosave:
            return
        self.warned_autosave.add(note)
        runner_trace.append_log(self.trace_folder, "warned: unsaved work from a crash")
        with self.watchdog.asking():
            messagebox.showwarning("Unsaved work from a crash", note, parent=self.root)

    def help(self) -> None:
        # GitHub shows the guide formatted; a local .md often opens as plain text in Notepad
        webbrowser.open(GUIDE_URL)

    def open_selected(self) -> None:
        for number in self.table.selection():
            webbrowser.open(f"https://github.com/{self.cfg['repo']}/pull/{number}")

    def restore(self) -> None:
        def job():
            if not r.restore_all(self.cfg, lambda text: self.events.put(("log", text))):
                self.events.put(("log", "nothing to put back: your own add-on is loaded"))
        self.work("Putting your add-on back ...", job)

    def benchmark(self) -> None:
        """Speed and tokens of the Tapir in the Archicad that is open now, compared with its last run."""
        def job():
            port = r.find_port()
            if port is None:
                self.events.put(("log", "Benchmark: open Archicad with a new, empty project (do not save it), then click again."))
                return
            log = lambda text: self.events.put(("log", text))  # noqa: E731
            log("Benchmark: a few minutes; it adds up to 5000 elements to the empty project and deletes them again.")
            path = runner_bench.run_and_save(r.Tapir(port), log=log, stop=lambda: self.stop_requested)
            webbrowser.open(path.with_suffix(".md").as_uri())
        self.work("Benchmarking ...", job)

class TryWindow:
    """One change tried by hand: the pull request's steps (r.try_steps), the Archicad to try it in, Start;
    once that Archicad has closed, what the tester found (It works / Something is wrong, with a note),
    posted with r.post_try, or nothing."""

    def __init__(self, owner: RunnerWindow, pull: dict, built: list[str], ac: dict, login: str):
        self.owner, self.pull, self.login = owner, pull, login
        self.result: dict | None = None
        number = pull["number"]
        self.window = tk.Toplevel(owner.root)
        self.window.title(f"Try #{number} by hand")
        self.window.geometry("720x620")
        self.window.protocol("WM_DELETE_WINDOW", self.close)
        frame = ttk.Frame(self.window, padding=10)
        frame.pack(fill="both", expand=True)
        ttk.Label(frame, text=f"#{number} {pull.get('title', '')}", wraplength=680,
                  font=("TkDefaultFont", 11, "bold")).pack(anchor="w")
        steps = r.try_steps(pull.get("body"))
        ttk.Label(frame, text="How to try it, from the pull request:" if steps else
                  "The pull request does not say how to try it (no 'Try it' heading). Read what it changes on GitHub, "
                  "then try that.", wraplength=680).pack(anchor="w", pady=(8, 4))
        text = tk.Text(frame, height=14, wrap="word", padx=6, pady=4)
        text.insert("1.0", steps or pull.get("body") or "")
        text.configure(state="disabled")
        text.pack(fill="both", expand=True)

        start = ttk.Frame(frame)
        start.pack(fill="x", pady=(8, 0))
        ttk.Label(start, text="Archicad:").pack(side="left")
        mine = [str(a["version"]) for a in owner.cfg["archicads"] if str(a["version"]) in built]
        self.version = tk.StringVar(value=str(ac["version"]))
        ttk.Combobox(start, textvariable=self.version, values=mine, width=6, state="readonly").pack(side="left", padx=6)
        self.start_button = ttk.Button(start, text="Start Archicad with this build", command=self.start)
        self.start_button.pack(side="left")
        ttk.Button(start, text="Open on GitHub", command=lambda: webbrowser.open(
            f"https://github.com/{owner.cfg['repo']}/pull/{number}")).pack(side="right")
        self.state = ttk.Label(frame, text="Archicad starts with an empty project and this pull request's build. Try the "
                                           "change, then quit Archicad (don't save): your own Tapir comes back.",
                               wraplength=680)
        self.state.pack(anchor="w", pady=(8, 4))

        ttk.Label(frame, text="What did you do and see? (posted with your answer)").pack(anchor="w")
        self.note = tk.Text(frame, height=5, wrap="word", padx=6, pady=4)
        self.note.pack(fill="x")
        answers = ttk.Frame(frame)
        answers.pack(fill="x", pady=(8, 0))
        self.answer_buttons = [ttk.Button(answers, text="It works", command=lambda: self.answer(True)),
                               ttk.Button(answers, text="Something is wrong", command=lambda: self.answer(False))]
        for button in self.answer_buttons:
            button.pack(side="left", padx=(0, 6))
            button.configure(state="disabled")
        ttk.Button(answers, text="Close, post nothing", command=self.close).pack(side="right")

    def start(self) -> None:
        if self.owner.busy:
            self.owner.log("busy - wait for the current test to finish, then click Start again")
            return
        ac = r.pick_archicads(self.owner.cfg, [self.version.get()])[0]
        self.start_button.configure(state="disabled")
        self.state.configure(text=f"Archicad {ac['version']} is starting with this build (it can take a few minutes). "
                                  "Try the change, then quit Archicad (don't save).")
        self.owner.start_try(self.pull, ac)

    def archicad_closed(self, result: dict) -> None:
        """The try has ended: Archicad closed and the tester's Tapir is back, or it never started."""
        if result["state"] != "tried":
            self.state.configure(text=f"Not tried: {result['text']}")
            self.start_button.configure(state="normal")
            return
        self.result = result
        crashed = " Archicad crashed (a crash report is open): say so below." if result.get("crashed") else ""
        posting = "" if self.owner.post.get() else " 'Post results on GitHub' is off, so your answer is only logged."
        self.state.configure(text=f"Your own Tapir is back. Did #{self.pull['number']} work as it says?{crashed}{posting}")
        for button in self.answer_buttons:
            button.configure(state="normal")
        self.window.lift()

    def answer(self, works: bool) -> None:
        if self.result is None:
            return
        note = self.note.get("1.0", "end").strip()
        if self.owner.post.get():
            self.owner.post_try(self.result, works, note, self.login)
        else:
            self.owner.log(r.try_comment(works, self.result["label"], self.result.get("version", "?"),
                                         self.result["sha"], note, self.login))
        self.close(asked=True)

    def close(self, asked: bool = False) -> None:
        if not asked and self.owner.busy and self.result is None and self.owner.control:
            self.owner.log("Archicad is still open with the build: quit it first, or click Stop now")
            return
        self.owner.trying = None
        self.window.destroy()


def any_hidden(cfg: dict) -> bool:
    """Whether the runner starts some Archicad on a desktop of its own (Windows only)."""
    return not r.MACOS and sys.platform == "win32" and any(a.get("hidden") for a in cfg.get("archicads", []))


def runner_show_desktop(python: str) -> bool:
    return r.runner_windows.show_desktop(python)


def run(cfg: dict) -> int:
    root = tk.Tk()
    icon = set_tapir_icon(root)  # noqa: F841 - kept while the window is open
    RunnerWindow(root, cfg)
    root.mainloop()
    return 0
