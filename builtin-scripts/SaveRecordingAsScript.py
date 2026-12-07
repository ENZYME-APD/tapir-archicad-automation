# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "utilities"
# min-tapir-version = "2.2.1"
# changes = "files"
# ///

'''
Save Recording as Script

Saves what the Tapir palette's Record button recorded as a Python script in
Documents/Tapir/custom-scripts/Recordings, where the palette lists it, so the
same commands can be sent again with one click. The palette starts this script
when you stop a recording; started by hand, it saves the last recording.

The script sends the Tapir commands that ran while Tapir recorded, and the
official commands (API.*) that the programs which sent them reported to Tapir:
Tapir's scripts and Grasshopper plugin do. It needs multiconn_archicad, which
uv installs the first time it runs.
'''

import datetime
import subprocess
import sys
import tkinter as tk
from pathlib import Path
from tkinter import ttk

from utilities.archicad import ArchicadError, run_tapir
from utilities.recording import free_path, is_official, safe_file_stem, select_steps, write_script
from utilities.ui import ScriptWindow, require_archicad

SCRIPT_NAME = "Save Recording as Script"
SUBFOLDER = "Recordings"


def documents_folder() -> Path:
    """ The user's Documents folder, as Tapir finds it: Archicad's own answer, which follows a moved Documents
    folder (OneDrive), else the home folder's Documents. """
    try:
        answer = run_tapir("GetSpecialFolders", {"folderTypes": ["UserDocuments"]})
        paths = answer.get("folderPaths") or []
        if paths and paths[0].get("path"):
            return Path(paths[0]["path"])
    except ArchicadError:
        pass
    return Path.home() / "Documents"


def recordings_folder() -> Path:
    return documents_folder() / "Tapir" / "custom-scripts" / SUBFOLDER


def show_in_file_manager(path: Path) -> None:
    if sys.platform == "win32":
        subprocess.Popen(["explorer", "/select,", str(path)])
    elif sys.platform == "darwin":
        subprocess.Popen(["open", "-R", str(path)])
    else:
        subprocess.Popen(["xdg-open", str(path.parent)])


class SaveRecording:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Saves the commands Tapir recorded as a Python script. The palette lists it under "
            f"\"{SUBFOLDER}\", so you can send the same commands again with Run Script.",
            min_height=360)
        self.recorded_at = datetime.datetime.now()
        self.commands: list[dict] = []
        self.truncated = False
        self.still_recording = False
        self.saved_path: Path | None = None
        # The commands saved last, so the same recording is not saved twice.
        self.saved_commands: list[dict] | None = None
        self.show_file_button = None
        self._build_body()
        self.window.add_button("Close", self.close)
        self.save_button = self.window.add_button("Save Script", self.save, primary=True)

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(3, weight=1)

        ttk.Label(body, text="Script name:").grid(row=0, column=0, sticky="w")
        self.name = tk.StringVar(value=f"Recording {self.recorded_at:%Y-%m-%d %H-%M}")
        entry = ttk.Entry(body, textvariable=self.name)
        entry.grid(row=1, column=0, sticky="ew", pady=(2, 8))
        entry.focus_set()
        entry.select_range(0, "end")

        self.leave_out_reads = tk.BooleanVar(value=True)
        ttk.Checkbutton(body, text="Leave out commands that only read and whose answer no later command uses",
                        variable=self.leave_out_reads, command=self.window.guarded(self.show_summary)).grid(
            row=2, column=0, sticky="w")

        self.summary = ttk.Label(body, text="", justify="left", style="Muted.TLabel")
        self.summary.grid(row=3, column=0, sticky="nsew", pady=(8, 0))
        body.bind("<Configure>", lambda e: self.summary.configure(wraplength=max(200, e.width - 28)))

    def load(self) -> bool:
        """ Reads the recording; True when it is not the one the window showed. """
        with self.window.busy("Reading the recording..."):
            answer = run_tapir("GetRecordedCommands")
        commands = answer.get("commands") or []
        changed = commands != self.commands
        self.commands = commands
        self.truncated = bool(answer.get("truncated"))
        self.still_recording = bool(answer.get("isRecording"))
        self.show_summary()
        return changed

    def show_summary(self) -> None:
        if not self.commands:
            self.summary.configure(text="Tapir recorded no command. Press Record in the Tapir palette, work in "
                                        "Archicad with your scripts or Grasshopper, then press it again to stop.")
            self.save_button.state(["disabled"])
            self.window.set_status("Nothing to save.", "warning")
            return

        steps, notes = select_steps(self.commands, self.leave_out_reads.get())
        official = sum(1 for s in steps if is_official(s.name))
        failed = sum(1 for s in steps if not s.succeeded)
        lines = [f"The script will send {len(steps) - failed} of the {len(self.commands)} recorded commands "
                 f"({len(steps) - official} Tapir, {official} official)."]
        if failed:
            lines.append(f"{failed} commands failed when they were recorded; they are in the script as comments.")
        lines += notes
        if self.truncated:
            lines.append("The recording reached its limit of 10000 commands or 64 MB: the later commands are not in it.")
        if self.still_recording:
            lines.append("Tapir is still recording: this saves the commands recorded so far.")
        if official == 0:
            lines.append("No official command was reported. Programs that call Archicad's official commands "
                         "directly, not through Tapir's scripts or Grasshopper plugin, are not recorded.")
        self.summary.configure(text="\n\n".join(lines))
        self.save_button.state(["!disabled"])
        self.window.set_status(f"Saves to {recordings_folder()}")

    def save(self) -> None:
        # The recording is read again: while this window was open, Tapir may have made a new one.
        if self.load():
            self.window.set_status("Tapir made a new recording while this window was open. This is it now: "
                                   "check it, then press Save Script.", "warning")
            return
        if self.commands == self.saved_commands:
            self.window.set_status(f"This recording is already saved as {self.saved_path.name}.", "warning")
            return

        title = self.name.get().strip() or f"Recording {self.recorded_at:%Y-%m-%d %H-%M}"
        notes = []
        if self.truncated:
            notes.append("The recording reached its limit of 10000 commands or 64 MB; the commands after them are "
                         "missing.")
        script = write_script(self.commands, title, recorded=f"{self.recorded_at:%Y-%m-%d %H:%M}",
                              leave_out_unused_reads=self.leave_out_reads.get(), notes=notes)

        folder = recordings_folder()
        folder.mkdir(parents=True, exist_ok=True)
        path = free_path(folder, safe_file_stem(title))
        # newline="\n": the same file on Windows and macOS, as the palette and uv read either.
        with open(path, "w", encoding="utf-8", newline="\n") as file:
            file.write(script)
        self.saved_path = path
        self.saved_commands = self.commands
        print(f"Saved the recording as {path}")
        self.window.set_status(f"Saved as {path.name}. The palette lists it under \"{SUBFOLDER}\".", "ok")
        if self.show_file_button is None:
            self.show_file_button = self.window.add_button("Show File", lambda: show_in_file_manager(self.saved_path))

    def close(self) -> None:
        self.window.root.destroy()

    def run(self) -> None:
        # The palette reloads its list when this script ends, so a saved script is listed at once.
        self.window.run(on_start=self.load)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    SaveRecording().run()
