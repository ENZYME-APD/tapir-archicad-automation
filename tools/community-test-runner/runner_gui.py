"""'gui': a small window for testers. Lists the open pull requests with their checks, builds and
last results; tests the selected ones or everything due; tests what is labelled every pollMinutes
unless paused; shows what happens. Uses the same functions as the command line (tkinter, standard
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
    """A row is listed unless its details say it has no checks of its own and every check is not run."""
    return every or row.get("checks") != 0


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
        self.progress_since = 0.0
        self.rows: list[dict] = []
        self.paused = tk.BooleanVar(value=False)
        self.post = tk.BooleanVar(value=True)
        self.every = tk.BooleanVar(value=False)
        self.next_pass = time.monotonic() + 5
        versions = ", ".join("AC" + str(a["version"]) for a in cfg["archicads"]) or "no Archicad configured"

        root.title(f"Tapir test runner {r.runner_version()}")
        root.geometry("980x560")
        root.minsize(720, 420)
        top = ttk.Frame(root, padding=(10, 8))
        top.pack(fill="x")
        self.status = ttk.Label(top, text=f"{versions} - starting")
        self.status.pack(side="left")
        ttk.Checkbutton(top, text="Pause automatic testing", variable=self.paused).pack(side="right")
        # Shown only when main has a newer runner (check_runner_version).
        self.update_button = ttk.Button(top, text="Update the runner", command=self.update_runner)
        # Which Tapir each Archicad loads: the tester's, or the test build while a test runs.
        self.tapir: dict[str, dict] = {}
        installed = ttk.Frame(root, padding=(10, 0, 10, 6))
        installed.pack(fill="x")
        self.tapir_text = ttk.Label(installed, text="Tapir in Archicad: reading ...")
        self.tapir_text.pack(side="left")

        columns = ("pr", "title", "branch", "checks", "builds", "last")
        widths = (60, 330, 150, 60, 120, 240)
        frame = ttk.Frame(root, padding=(10, 0))
        frame.pack(fill="both", expand=True)
        self.table = ttk.Treeview(frame, columns=columns, show="headings", selectmode="extended", height=10)
        for name, width in zip(columns, widths):
            self.table.heading(name, text=name.capitalize() if name != "pr" else "PR")
            self.table.column(name, width=width, stretch=name in ("title", "last"))
        self.table.tag_configure("untestable", foreground="gray")
        self.table.pack(side="left", fill="both", expand=True)
        bar = ttk.Scrollbar(frame, orient="vertical", command=self.table.yview)
        bar.pack(side="right", fill="y")
        self.table.configure(yscrollcommand=bar.set)
        self.table.bind("<Double-1>", lambda _e: self.open_selected())

        buttons = ttk.Frame(root, padding=(10, 6))
        buttons.pack(fill="x")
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
        options.pack(fill="x")
        ttk.Checkbutton(options, text="Post results on GitHub", variable=self.post).pack(side="left")
        # Without its own checks a pull request has nothing to test, unless every check is run.
        ttk.Checkbutton(options, text="Run every check, not only the change's own", variable=self.every,
                        command=lambda: self.fill(self.rows)).pack(side="left", padx=12)
        ttk.Button(options, text="Ask for a build", command=self.ask_build).pack(side="right")
        # Archicad on the runner's own desktop can't be seen; this switches there (Windows only).
        if any_hidden(cfg):
            ttk.Button(options, text="Show Archicad", command=self.show_archicad).pack(side="right", padx=(0, 6))
        self.offered_show = 0.0  # when the window last offered it, so a run of errors asks once
        self.warned_autosave: set[str] = set()  # the AutoSave notes already shown, so each pass does not ask again

        # What the running test is doing, so a quiet Archicad never looks like a computer taken over.
        progress = ttk.Frame(root, padding=(10, 0, 10, 6))
        progress.pack(fill="x")
        self.progress_bar = ttk.Progressbar(progress, length=240, maximum=100, mode="determinate")
        self.progress_bar.pack(side="left")
        # Next to what it stops; the button row above is full on small screens.
        self.stop_now_button = ttk.Button(progress, text="Stop now", command=self.stop_now, state="disabled")
        self.stop_now_button.pack(side="right")
        self.progress_text = ttk.Label(progress, text="")
        self.progress_text.pack(side="left", padx=(10, 0))

        self.log_box = tk.Text(root, height=9, wrap="word", state="disabled", padx=6, pady=4)
        self.log_box.pack(fill="both", padx=10, pady=(0, 10))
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
            if not self.busy:
                if self.paused.get():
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
        elif kind == "clear":
            self.table.delete(*self.table.get_children())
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
            self.update_button.pack(side="right", padx=(0, 12))
            self.log(value)
        elif kind == "updated":
            self.after_update(value)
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
        "closing": "closing Archicad",
        "restoring": "putting your add-on back",
    }

    def show_progress(self, info: dict | None) -> None:
        """Takes one report of r.Control (a phase, or a step of a check) and draws the bar and the line."""
        if info is None:
            self.progress = {}
            self.progress_bar.stop()
            self.progress_bar.configure(mode="determinate", value=0)
            self.progress_text.configure(text="")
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

    def progress_line(self) -> str:
        p = self.progress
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
                    self.events.put(("tapir", {"ac": str(ac["version"]), "own": None, "test": None}))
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

    def fill(self, rows: list[dict]) -> None:
        self.table.delete(*self.table.get_children())
        for p in rows:
            self.upsert(p)

    def upsert(self, p: dict) -> None:
        """Adds or updates one row; details still being read show as '...'. A pull request without
        checks of its own is left out: there is nothing to test, unless every check is run."""
        iid = str(p["number"])
        if not shown(p, self.every.get()):
            if self.table.exists(iid):
                self.table.delete(iid)
            return
        if p["builds"] is None:
            checks, builds, last = "...", "...", "..."
        else:
            checks, builds, last = p["checks"], r.builds_text(p), "; ".join(p["last"]) or "-"
        values = (f"#{p['number']}", p["title"], p["branch"], checks, builds, last)
        tags = () if p["testable"] else ("untestable",)
        if self.table.exists(iid):
            self.table.item(iid, values=values, tags=tags)
        else:
            self.table.insert("", "end", iid=iid, values=values, tags=tags)

    def read_rows(self) -> list[dict]:
        """Reads the list from GitHub; rows appear at once and fill in as their details arrive."""
        self.events.put(("clear", None))

        def on_row(row: dict, done: int, total: int) -> None:
            self.events.put(("row", row))
            if done:
                self.events.put(("status", f"Reading pull requests {done}/{total} ..."))
        return r.pull_rows(self.cfg, on_row=on_row)

    def why_waiting(self, rows: list[dict]) -> str:
        """One plain sentence on what automatic testing will do, so a quiet window never looks stuck."""
        label = self.cfg.get("label", "needs-test")
        due = [p for p in rows if p["testable"] and label in p["labels"].split(",")]
        open_ = [f"Archicad {a['version']}" for a in self.cfg["archicads"] if r.archicad_running(a["archicadExe"])]
        text = (f"{len(rows)} open pull request(s), {len(due)} marked '{label}' for you to test"
                + ("" if due else " - automatic testing has nothing to do until a developer marks one"
                   " (you can still select a row and click Test selected)"))
        hidden = sum(1 for p in rows if not shown(p, self.every.get()))
        if hidden:
            text += (f". {hidden} without checks of their own are not listed (nothing to test; "
                     "'Run every check' lists them)")
        if open_:
            text += f". {', '.join(open_)} is open: tests wait until you close it"
        return text + "."

    def check_runner_version(self) -> None:
        """Shows 'Update the runner' when main has a newer runner (r.runner_update_notice); next to the
        worker, so it never holds up a test, and silent when GitHub cannot be asked."""
        def job():
            if r.runner_update_notice(self.cfg):
                self.events.put(("update", "A newer version of this runner is on GitHub: click 'Update the runner' "
                                           "at the top to get it."))
        threading.Thread(target=job, daemon=True).start()

    def update_runner(self) -> None:
        if self.busy:
            self.log("busy - update the runner when the current test has finished")
            return
        if not self.ask("Update the runner?",
                        "The runner downloads the files that changed on GitHub (main), checks each one, "
                        "and replaces them in this folder. Your settings and token stay as they are.\n\n"
                        "Update now?", parent=self.root):
            return

        def job():
            names = r.update_runner(self.cfg)
            self.events.put(("updated", names))
        self.work("Updating the runner ...", job)

    def after_update(self, names: list[str]) -> None:
        if not names:
            self.log("the runner is already up to date")
            self.update_button.pack_forget()
            return
        self.log("updated: " + ", ".join(names))
        self.update_button.pack_forget()
        if self.ask("Runner updated", "The new version is in place. Restart the runner now to use it?",
                    parent=self.root):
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
                                 control=control)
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
