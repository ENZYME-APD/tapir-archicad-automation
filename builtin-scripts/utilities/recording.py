""" Writes the commands the Tapir palette's recorder recorded as a Python script.

The recorder (the palette's Record button, or the StartRecording command) keeps
every Tapir command Archicad is sent, and the official commands their senders
report (RecordArchicadCommand); GetRecordedCommands returns them. write_script
turns them into a script for the Tapir palette that sends the same commands,
with multiconn_archicad, Tapir's Python client, in the same order.

The values are the ones that were sent, except:
- A GUID that an earlier command answered (the walls a CreateWalls made, the
  elements a GetSelectedElements found) is taken from that command's answer
  when the script runs, so the script works on the elements it makes and finds
  itself. A whole list or object of such GUIDs that the answer holds as it is
  is taken from it whole, so it follows the answer's length too.
- What the user clicked or picked for a command that asks for it
  (GetPointFromUser, PickLibraryPart, ...) is taken from that command's
  answer: a point by its coordinates, a polygon or list passed on unchanged as
  a whole, and a name it answered.

A GUID no earlier command answered stays as it was recorded: the script then
works on those same elements, or properties, attributes and so on, of that
project, and a comment above the command says so. An answer larger than 4 MB
is not recorded (resultOmitted), so the values a later command took from it
stay as they were recorded too.

It writes the same kind of script as the Grasshopper plugin's Export Python
Script component (#3555). Standard library only, like the other helpers here.
"""

from __future__ import annotations

import json
import math
import re
from pathlib import Path

LINE_WIDTH = 79

_GUID = re.compile(r"^[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}$")

# Commands that only read: left out with leave_out_unused_reads when no later command uses their answer.
_READ_PREFIXES = ("Get", "Is", "Has", "Find", "Search", "List", "Count", "Check", "Compare", "Resolve")

# The Script UI calls of a script that ran while the recorder recorded: the window it showed and the polling for
# the user's answer. Sent again, they would show the window and not wait for it, so they are left out.
_SCRIPT_UI_COMMANDS = ("ShowScriptUI", "GetScriptUIResult")


def bare_name(command: str) -> str:
    """ The command's name without the API. of an official command. """
    return command[4:] if command.startswith("API.") else command


def is_official(command: str) -> bool:
    return command.startswith("API.")


def asks_the_user(command: str) -> bool:
    """ Whether the command's answer is what the user clicked or chose in Archicad. """
    name = bare_name(command)
    return name.endswith("FromUser") or name.startswith("Pick")


def only_reads(command: str) -> bool:
    """ Whether the command only reads, by its name; a command that asks the user is not one. """
    name = bare_name(command)
    return name.startswith(_READ_PREFIXES) and not asks_the_user(command)


def _is_guid(value) -> bool:
    return isinstance(value, str) and _GUID.match(value) is not None


def _is_number(value) -> bool:
    return isinstance(value, (int, float)) and not isinstance(value, bool)


def _compact(value) -> str:
    return json.dumps(value, separators=(",", ":"), ensure_ascii=False)


def _guid_canonical(value):
    """ The compact JSON of a value with its GUIDs in upper case, as Archicad answers them; None when it holds
    no GUID, which is never linked by GUID (a 0 or "Wall" in a request says nothing about where it came from). """
    if isinstance(value, dict):
        parts, has_guid = [], False
        for key, item in value.items():
            canonical = _guid_canonical(item)
            has_guid |= canonical is not None
            parts.append(json.dumps(key, ensure_ascii=False) + ":" + (canonical if canonical is not None else _compact(item)))
        return "{" + ",".join(parts) + "}" if has_guid else None
    if isinstance(value, list):
        parts, has_guid = [], False
        for item in value:
            canonical = _guid_canonical(item)
            has_guid |= canonical is not None
            parts.append(canonical if canonical is not None else _compact(item))
        return "[" + ",".join(parts) + "]" if has_guid else None
    if _is_guid(value):
        return '"' + value.upper() + '"'
    return None


def _point_key(value):
    """ The x and y of a point, the key a clicked point is found by. """
    if not isinstance(value, dict):
        return None
    x, y = value.get("x"), value.get("y")
    if not _is_number(x) or not _is_number(y):
        return None
    # The origin is too common to say where a value came from.
    if x == 0 and y == 0:
        return None
    return repr(float(x)) + "," + repr(float(y))


def _is_picked_text(key) -> bool:
    """ Only the text of a name, path or file the user picked is linked: any other text (a type, a flag) is too
    common to say where a value came from. """
    key = (key or "").lower()
    return (key.endswith("name") and "type" not in key) or key.endswith(("path", "file", "folder"))


class _Reference:
    def __init__(self, step: int, path: str, value):
        self.step = step
        self.path = path
        self.value = value

    def code(self) -> str:
        return "r" + str(self.step) + self.path


class _Links:
    """ Where the values of the answers are, by the first answer each appears in: that is where it came from, and
    a later one only repeats it (GetDetailsOfElements answers the GUIDs it was given). """

    def __init__(self):
        self._by_guids: dict[str, _Reference] = {}
        # of the answers of commands that ask the user
        self._by_json: dict[str, _Reference] = {}
        self._by_point: dict[str, _Reference] = {}
        self._by_text: dict[str, _Reference] = {}
        self.referenced_steps: set[int] = set()
        # The steps whose parameters hold a GUID no earlier answer has, written as it was recorded.
        self.current_step = 0
        self.hard_coded_steps: set[int] = set()

    def add_answer(self, answer, step: int, user_answer: bool) -> None:
        self._add(answer, step, "", None, user_answer)

    def _add(self, value, step: int, path: str, key, user_answer: bool) -> None:
        if value is None:
            return
        reference = _Reference(step, path, value)
        canonical = _guid_canonical(value)
        if canonical is not None:
            self._by_guids.setdefault(canonical, reference)

        if user_answer and path:
            if isinstance(value, (dict, list)) and value:
                self._by_json.setdefault(_compact(value), reference)
            point = _point_key(value)
            if point is not None:
                self._by_point.setdefault(point, reference)
            if isinstance(value, str) and _is_picked_text(key) and not _is_guid(value) and len(value) >= 2:
                self._by_text.setdefault(value, reference)

        if isinstance(value, dict):
            for name, item in value.items():
                self._add(item, step, path + "[" + json.dumps(name, ensure_ascii=False) + "]", name, user_answer)
        elif isinstance(value, list):
            for index, item in enumerate(value):
                self._add(item, step, path + "[" + str(index) + "]", key, user_answer)

    def find(self, value):
        reference = None
        canonical = _guid_canonical(value)
        if canonical is not None:
            reference = self._by_guids.get(canonical)
        if reference is None and isinstance(value, (dict, list)) and value:
            reference = self._by_json.get(_compact(value))
        if reference is None and isinstance(value, str):
            reference = self._by_text.get(value)
        if reference is None:
            return None
        self.referenced_steps.add(reference.step)
        return reference.code()

    def find_point(self, value):
        """ The clicked point with the same x and y, which gives the values of the keys it has (a point sent with
        a z of its own keeps it). """
        key = _point_key(value)
        return None if key is None else self._by_point.get(key)


def _literal(value) -> str:
    if value is None:
        return "None"
    if isinstance(value, bool):
        return "True" if value else "False"
    if isinstance(value, int):
        return str(value)
    if isinstance(value, float):
        if math.isnan(value):
            return 'float("nan")'
        if math.isinf(value):
            return 'float("inf")' if value > 0 else 'float("-inf")'
        return repr(value)
    if isinstance(value, str):
        return json.dumps(value, ensure_ascii=False)
    return json.dumps(str(value), ensure_ascii=False)


def _container(open_: str, items: list[str], close: str, indent: int) -> str:
    """ On one line when it fits, else one item per line. """
    if not items:
        return open_ + close
    one_line = open_ + ", ".join(items) + close
    if "\n" not in one_line and indent + len(one_line) <= LINE_WIDTH:
        return one_line
    inner = " " * (indent + 4)
    return open_ + "\n" + ",\n".join(inner + item for item in items) + ",\n" + " " * indent + close


def _write(value, links: _Links, indent: int, is_parameters: bool = False) -> str:
    # The parameters themselves are written out, even when an answer was the same, so the script shows what each
    # command is sent.
    if not is_parameters:
        reference = links.find(value)
        if reference is not None:
            return reference

    if isinstance(value, dict):
        if not is_parameters:
            point = links.find_point(value)
            if point is not None:
                links.referenced_steps.add(point.step)
                items = []
                for name, item in value.items():
                    clicked = point.value.get(name)
                    if _is_number(clicked) and _is_number(item) and clicked == item:
                        code = point.code() + "[" + json.dumps(name, ensure_ascii=False) + "]"
                    else:
                        code = _write(item, links, indent + 4)
                    items.append(json.dumps(name, ensure_ascii=False) + ": " + code)
                return _container("{", items, "}", indent)
        items = [json.dumps(name, ensure_ascii=False) + ": " + _write(item, links, indent + 4)
                 for name, item in value.items()]
        return _container("{", items, "}", indent)
    if isinstance(value, list):
        return _container("[", [_write(item, links, indent + 4) for item in value], "]", indent)
    if _is_guid(value):
        links.hard_coded_steps.add(links.current_step)
    return _literal(value)


def _one_line(text) -> str:
    return re.sub(r"\s+", " ", str(text or "")).strip()


def _docstring_text(text: str) -> str:
    return text.replace("\\", "\\\\").replace('"""', '\\"\\"\\"')


def _wrap(text: str, width: int) -> list[str]:
    lines, line = [], ""
    for word in text.split(" "):
        if line and len(line) + 1 + len(word) > width:
            lines.append(line)
            line = ""
        line = word if not line else line + " " + word
    if line:
        lines.append(line)
    return lines


def _error_message(command: dict) -> str:
    error = command.get("error")
    if isinstance(error, dict):
        return _one_line(error.get("message") or "no message")
    return "no message"


class _Step:
    def __init__(self, command: dict):
        self.command = command
        self.name = command.get("command") or ""
        self.parameters = command.get("parameters")
        self.succeeded = bool(command.get("succeeded", True))
        self.result = command.get("result") if self.succeeded else None
        # The answer was larger than 4 MB, so the recorder did not keep it.
        self.result_omitted = self.succeeded and bool(command.get("resultOmitted"))


def _write_calls(steps: list[_Step]):
    """ The call of each step and the links between them; the steps are numbered from 1. """
    links = _Links()
    calls = []
    for number, step in enumerate(steps, start=1):
        links.current_step = number
        parameters = None
        if step.parameters is not None:
            parameters = _write(step.parameters, links, 0, is_parameters=True)
        helper = "archicad(" if is_official(step.name) else "tapir("
        calls.append(helper + json.dumps(bare_name(step.name)) + (", " + parameters if parameters is not None else "") + ")")
        if step.succeeded:
            links.add_answer(step.result, number, asks_the_user(step.name))
    return calls, links


def select_steps(commands: list[dict], leave_out_unused_reads: bool = True):
    """ The commands the script sends, and notes on the ones it leaves out. """
    notes = []
    steps = [_Step(c) for c in commands if isinstance(c, dict) and c.get("command")]

    script_ui = [s for s in steps if bare_name(s.name) in _SCRIPT_UI_COMMANDS]
    if script_ui:
        steps = [s for s in steps if bare_name(s.name) not in _SCRIPT_UI_COMMANDS]
        notes.append(f"{len(script_ui)} Script UI calls (ShowScriptUI, GetScriptUIResult) of a script that ran while "
                     "Tapir recorded are left out: sent again, they would show its window without waiting for it. "
                     "The commands it sent after the user's choices are kept, with the values chosen then.")

    if leave_out_unused_reads:
        # The answers a later command uses are known only once every call is written.
        _, links = _write_calls(steps)
        kept = [s for number, s in enumerate(steps, start=1)
                if not only_reads(s.name) or number in links.referenced_steps]
        left_out = len(steps) - len(kept)
        if left_out:
            notes.append(f"{left_out} commands that only read and whose answer no later command uses are left out.")
        steps = kept

    omitted = sum(1 for s in steps if s.result_omitted)
    if omitted:
        notes.append(f"{omitted} commands answered more than 4 MB, which Tapir does not record. The script sends "
                     "them, but the commands after them get the values they were sent when Tapir recorded, not "
                     "values taken from those answers.")
    _, links = _write_calls(steps)
    hard_coded = sum(1 for number, s in enumerate(steps, start=1) if s.succeeded and number in links.hard_coded_steps)
    if hard_coded:
        notes.append(f"{hard_coded} commands work on elements, or properties, attributes and so on, by the GUIDs "
                     "they had when Tapir recorded, because no earlier command in the recording made or found them. "
                     "The script works on those same ones of this project only, and they fail where these no "
                     "longer exist. To work on others, start the script with a command that finds them, such as "
                     "GetSelectedElements, and take the GUIDs from its answer.")
    return steps, notes


def write_script(commands: list[dict], title: str, recorded: str | None = None,
                 leave_out_unused_reads: bool = True, notes: list[str] | None = None) -> str:
    """ The script of the recorded commands (GetRecordedCommands' commands). recorded: when, for the docstring.
    notes: what the script does not do as the recording did, written as comments at its top. """
    title = _one_line(title) or "Recorded script"
    steps, step_notes = select_steps(commands, leave_out_unused_reads)
    notes = list(notes or []) + step_notes
    calls, links = _write_calls(steps)

    read_only = all(only_reads(s.name) or asks_the_user(s.name) for s in steps)
    official = sum(1 for s in steps if is_official(s.name))
    out = [
        "# For uv, which runs the script: the Python version and the package it needs.\n"
        "# /// script\n"
        '# requires-python = ">=3.12,<3.15"\n'
        '# dependencies = ["multiconn_archicad"]\n'
        "# ///\n"
        "\n"
        "# For the Tapir palette: what running the script can change.\n"
        "# /// tapir\n"
        f'# changes = "{"read-only" if read_only else "model"}"\n'
        "# ///\n"
        "\n"
        '"""\n'
        f"{_docstring_text(title)}\n"
        "\n"
        f"Recorded with the Tapir palette's Record button{' on ' + _docstring_text(_one_line(recorded)) if recorded else ''}.\n"
        f"It sends the {len(steps)} commands Archicad was sent while Tapir recorded\n"
        f"({len(steps) - official} Tapir and {official} official commands), in the same order.\n"
        "\n"
        "GUIDs that an earlier command answered are taken from its answer, so the\n"
        "script works on the elements it makes and finds itself, and what a command\n"
        "asks the user to click or pick is what the user clicks when the script runs.\n"
        "Official commands (API.*) are in it only when the program that sent them\n"
        "reported them to Tapir: Tapir's scripts (aclib) and Grasshopper plugin do.\n"
        "\n"
        "The selection, the current story, view and layout, and anything else the\n"
        "commands read from Archicad are as they are when the script runs, not as\n"
        "they were when Tapir recorded.\n"
        '"""\n'
    ]
    if notes:
        out.append("\n# What this script does not do as the recording did:\n")
        for note in notes:
            prefix = "# - "
            for line in _wrap(_one_line(note), LINE_WIDTH - 4):
                out.append(prefix + line + "\n")
                prefix = "#   "
    out.append(
        "\n"
        "from multiconn_archicad import CoreCommands\n"
        "\n"
        "# Connect to Archicad: the one whose Tapir palette started the script.\n"
        "core = CoreCommands()\n"
        "\n"
        "\n"
        "def tapir(command, parameters=None):\n"
        '    """Sends a Tapir command and returns its answer."""\n'
        "    return core.post_tapir_command(command, parameters)\n"
        "\n"
        "\n"
        "def archicad(command, parameters=None):\n"
        '    """Sends an official Archicad command and returns its answer."""\n'
        '    return core.post_command("API." + command, parameters)\n'
        "\n")

    if not steps:
        out.append("\n# Tapir recorded no command to send again.\n")
        return "".join(out)

    for number, (step, call) in enumerate(zip(steps, calls), start=1):
        out.append(f"\n# {number}. {step.name}\n")
        if number in links.referenced_steps:
            call = f"r{number} = {call}"
        if step.succeeded:
            if number in links.hard_coded_steps:
                out.append("# Its GUIDs are the ones recorded: no earlier command made or found them.\n")
            if step.result_omitted:
                out.append("# Its answer was larger than 4 MB and not recorded: later commands do not use it.\n")
            out.append(call + "\n")
        else:
            out.append(f"# It failed when it was recorded ({_error_message(step.command)}), so it is left out:\n")
            for line in call.split("\n"):
                out.append("# " + line + "\n")

    sent = sum(1 for s in steps if s.succeeded)
    out.append(f'\nprint("{sent} commands sent.")\n')
    return "".join(out)


# Characters no file name may have on Windows or macOS.
UNSAFE_CHARACTERS = re.compile(r'[<>:"/\\|?*\x00-\x1f]')
WINDOWS_RESERVED_NAMES = {"CON", "PRN", "AUX", "NUL"} | {f"{p}{n}" for p in ("COM", "LPT") for n in range(1, 10)}


def safe_file_stem(name: str) -> str:
    """ The name as a file name without extension, which Windows and macOS accept. """
    stem = UNSAFE_CHARACTERS.sub("_", name).strip().rstrip(".").strip()
    if stem.upper() in WINDOWS_RESERVED_NAMES:
        stem = "_" + stem
    return stem[:120] or "Recording"


def free_path(folder: Path, stem: str) -> Path:
    """ folder/stem.py, or folder/stem (2).py and so on when it is taken: a saved script is never overwritten. """
    path = folder / f"{stem}.py"
    number = 2
    while path.exists():
        path = folder / f"{stem} ({number}).py"
        number += 1
    return path
