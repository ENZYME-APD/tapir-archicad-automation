#!/usr/bin/env python3
"""Community test runner for Tapir pull requests.

Picks up open pull requests labelled for testing, installs their CI build into a local Archicad,
runs the pull request's checks against an empty project, restores the previous add-on and posts
the result as a pull request comment. Standard library only; no Claude or other model is needed.

    python tapir_test_runner.py setup                   # once: finds your Archicads, stores the token, writes the config
    python tapir_test_runner.py gui                     # a window: pending pull requests, Test, Pause, results
    python tapir_test_runner.py test --all --brief      # test every testable pull request, one line each
    python tapir_test_runner.py prs                     # what is open and what can be tested, one line each
    python tapir_test_runner.py check checks/*.json     # run checks against an Archicad that is already open
    python tapir_test_runner.py record --out my.json    # write a check from the commands you send through it
    python tapir_test_runner.py bench                   # speed and token benchmark of the open Archicad (empty, untitled project)
    python tapir_test_runner.py once / poll             # one pass / a pass every pollMinutes over labelled pull requests

Checks are JSON data, not code: a pull request can only make the runner send Tapir commands and
compare their answers, never run anything else on the tester's machine. See README.md.
"""
from __future__ import annotations

import argparse
import ast
import base64
import contextlib
import datetime
import glob
import hashlib
import io
import itertools
import json
import operator
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.request
import zipfile
from collections import Counter
from concurrent.futures import Future, ThreadPoolExecutor, as_completed
from pathlib import Path
from typing import Any, Callable

sys.path.insert(0, str(Path(__file__).resolve().parent))
import runner_macos  # noqa: E402
import runner_windows  # noqa: E402

MACOS = sys.platform == "darwin"
host = runner_macos if MACOS else runner_windows  # this computer's side: Archicads, add-on list, token store
# Said after any error about an Archicad on the runner's own desktop, where the tester can't see it;
# the window watches for it and offers to show that desktop.
HIDDEN_HINT = (" It is on the runner's own desktop, where you can't see it: click 'Show Archicad' in the runner's "
               "window (or run 'show') to answer it there.")
# The window runs under pythonw, which has no console: without this, every console program it starts
# (powershell, netstat) opens a terminal window of its own, every few seconds while Archicad starts.
NO_WINDOW = getattr(subprocess, "CREATE_NO_WINDOW", 0)
# How to get the tester's own Tapir back, in words for the window and the command line alike.
RESTORE_HINT = "click 'Put my add-on back' in the runner's window (on the command line: python tapir_test_runner.py restore)"
# Starts the note on unsaved work from a crash (autosave_note); the window watches for it and warns.
AUTOSAVE_NOTE = "kept unsaved work from a crash"

RESULT_MARKER = "tapir-test:"
TRY_MARKER = "tapir-try:"  # what a person found trying a change by hand (try_comment)
VERSION_FILE = Path(__file__).with_name("VERSION")  # written into the website's zip by tools/package_test_runner.py
_version: list[str] = []


def runner_version() -> str:
    """This runner's version: the date and commit of its last change, e.g. "2026-12-02 (98019b9)".
    The website's zip carries it in VERSION; a git checkout reads it from git; otherwise "unknown"."""
    if not _version:
        text = ""
        try:
            text = VERSION_FILE.read_text(encoding="utf-8").strip()
        except OSError:
            try:
                out = subprocess.run(["git", "log", "-1", "--format=%cs %H", "--", "."], cwd=VERSION_FILE.parent,
                                     capture_output=True, text=True, timeout=30, creationflags=NO_WINDOW)
                date, _, commit = out.stdout.strip().partition(" ")
                text = f"{date} ({commit[:7]})" if out.returncode == 0 and commit else ""
            except (OSError, subprocess.SubprocessError):
                pass
        _version.append(text or "unknown")
    return _version[0]


def posted_by(tried: bool = False, template: str = "") -> str:
    """The last line of a posted result: names the runner's version, so a result shows which runner made it, and
    the template of the project the checks ran in, as its defaults can change a result (#3709, #3718)."""
    what = "a person tried the change by hand" if tried else "checks are JSON data from this pull request"
    opened = f" The project was opened from the template {template}." if template else ""
    stale = (" A newer runner is on GitHub (" + ", ".join(_outdated[-1]) + " changed), so this result may lack its fixes."
             if _outdated and _outdated[-1] else "")
    return f"<sub>Posted by the Tapir community test runner {runner_version()} ({what}).{opened}{stale}</sub>"
DEFAULT_TIMEOUT = 60.0
BARE_POLLS = 12  # polls of 5 s in a row in which Archicad answers without Tapir before a start gives up
PORTS = range(19723, 19744)  # Archicad's JSON server takes the first free one, in start order
REPO_ROOT = Path(__file__).resolve().parents[2]
DEFAULTS = {"repo": "ENZYME-APD/tapir-archicad-automation", "label": "needs-test", "tryLabel": "needs-try",
            "checkFolder": "archicad-addon/Test/checks/", "tokenEnv": "TAPIR_RUNNER_TOKEN",
            "pollMinutes": 15, "allowForks": False, "trustedForks": [], "archicads": [], "autoUpdate": True,
            "neverPost": []}


# --- Tapir connection ---------------------------------------------------------------------

class Stopped(Exception):
    """The tester pressed Stop now: the test ends at the next safe point, nothing is posted.
    Not a RuntimeError, so no handler of a failed step, start or quit can take it for one."""


class Control:
    """What the window hands down a test: where to report progress, and the tester's Stop now.

    report() sends a dict to the window (phase, and while checks run: file, files, step, steps);
    check() raises Stopped once stop_now() was called. A test checks it between two steps of a
    check and while it waits for Archicad to start or quit, never in the middle of a command."""

    def __init__(self, progress: Callable[[dict], None] | None = None):
        self.abort = threading.Event()
        self._progress = progress

    def report(self, **info: Any) -> None:
        if self._progress:
            self._progress(info)

    def stop_now(self) -> None:
        self.abort.set()

    def check(self) -> None:
        if self.abort.is_set():
            raise Stopped("stopped by you")

    # What a test beside others does differently (runner_parallel.SlotControl): its Archicad is known by its
    # process, and the others go on while its checks run, but not while it posts.

    def installation(self, ac: dict) -> Installation:
        return Installation(ac)

    def running(self, install: Installation, ac: dict) -> bool:
        """Whether the test's Archicad runs: any of this version, as none ran before the test."""
        return archicad_running(ac["archicadExe"])

    def crash_reporters(self, ac: dict) -> set[int]:
        return crash_reporters(ac["archicadExe"])

    def crashed(self, ac: dict, before: set[int]) -> bool:
        return crash_reporter_running(ac["archicadExe"], before)

    def testing(self) -> contextlib.AbstractContextManager:
        return contextlib.nullcontext()

    def posting(self) -> contextlib.AbstractContextManager:
        return contextlib.nullcontext()

    fresh = True  # every session gets an Archicad started for it, but with hot swapping (runner_hotswap)
    swapped = False

    def needs_fresh(self, checks: list[Path]) -> None:
        pass

    def second_look(self) -> contextlib.AbstractContextManager:
        return contextlib.nullcontext()


NO_CONTROL = Control()  # the command line: no progress, no Stop now


class TapirError(Exception):
    pass


class ProjectGone(Exception):
    """A check closed the runner's project and NewProject opened none: Archicad refuses every command, NewProject
    included, with 4001 "no open project" while none is open, so only an Archicad started again can run the checks
    after it (run_installed). Carries the rows so far, the Tapir version and the check file, as a TapirError does."""


class Tapir:
    """Sends one command to the Archicad JSON server; 'API.X' is official, anything else Tapir."""

    def __init__(self, port: int, host: str = "127.0.0.1"):
        self.url = f"http://{host}:{port}"

    def __call__(self, command: str, params: dict | None = None, timeout: float = DEFAULT_TIMEOUT) -> dict:
        if command.startswith("API."):
            body = {"command": command, "parameters": params or {}}
        else:
            body = {"command": "API.ExecuteAddOnCommand", "parameters": {
                "addOnCommandId": {"commandNamespace": "TapirCommand", "commandName": command},
                "addOnCommandParameters": params or {}}}
        request = urllib.request.Request(self.url, data=json.dumps(body).encode("utf-8"),
                                         headers={"Content-Type": "application/json"}, method="POST")
        try:
            with urllib.request.urlopen(request, timeout=timeout) as response:
                answer = json.loads(response.read().decode("utf-8"))
        except (urllib.error.URLError, OSError) as exc:
            raise TapirError(f"no answer from {self.url} for {command}: {exc}") from exc
        if not answer.get("succeeded"):
            return {"__envelopeError__": answer.get("error") or {}}
        result = answer.get("result") or {}
        return result if command.startswith("API.") else result.get("addOnCommandResponse", {})

    def alive(self) -> bool:
        try:
            return "version" in self("GetAddOnVersion", timeout=3)
        except TapirError:
            return False


# --- check engine ----------------------------------------------------------------------------

_PATH_TOKEN = re.compile(r"([^.\[\]]+)|\[(\d+|\*)\]")


def resolve(data: Any, path: str) -> Any:
    """'a.b[0].c' or 'elements[*].elementId.guid' (a list); raises KeyError when a part is missing.
    A key that has dots in it is found too: GetElementFields returns each field under its whole path
    ("fields": {"defSegment.zOffset": ...}), so 'fields.defSegment.zOffset' reads it. When a part is not
    a key of the object, the part joined with the following names by '.' is tried, longest first."""
    tokens = _PATH_TOKEN.findall(path)
    values = [data]
    i = 0
    while i < len(tokens):
        name, index = tokens[i]
        nxt = []
        step = 1
        for value in values:
            if name:
                if not isinstance(value, dict):
                    raise KeyError(path)
                if name in value:
                    nxt.append(value[name])
                    continue
                # The longest run of following names that is one dotted key of this object.
                run = [n for n, _ in itertools.takewhile(lambda tok: tok[0], tokens[i:])]
                for size in range(len(run), 1, -1):
                    key = ".".join(run[:size])
                    if key in value:
                        nxt.append(value[key])
                        step = size
                        break
                else:
                    raise KeyError(path)
            elif index == "*":
                if not isinstance(value, list):
                    raise KeyError(path)
                nxt.extend(value)
            else:
                if not isinstance(value, list) or int(index) >= len(value):
                    raise KeyError(path)
                nxt.append(value[int(index)])
        values = nxt
        i += step
    return values if "[*]" in path else values[0]


_VAR = re.compile(r"\$\{([A-Za-z_][A-Za-z0-9_]*)\}")


def substitute(value: Any, variables: dict) -> Any:
    """Replace ${name}; a string that is only '${name}' takes the variable's own type."""
    if isinstance(value, str):
        whole = _VAR.fullmatch(value)
        if whole:
            return variables[whole.group(1)]
        return _VAR.sub(lambda m: str(variables[m.group(1)]), value)
    if isinstance(value, list):
        return [substitute(v, variables) for v in value]
    if isinstance(value, dict):
        return {k: substitute(v, variables) for k, v in value.items()}
    return value


_ARITH = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul, ast.Div: operator.truediv}


def error_messages(value: Any) -> list[str]:
    """Every error message in an answer, in order: {"error": {"code": ..., "message": ...}} at any depth."""
    if isinstance(value, list):
        return [m for item in value for m in error_messages(item)]
    if not isinstance(value, dict):
        return []
    error = value.get("error")
    own = [str(error["message"])] if isinstance(error, dict) and error.get("message") else []
    return own + [m for key, item in value.items() if key != "error" for m in error_messages(item)]


REASON_LENGTH = 700  # of one reason in a row, so a long answer leaves room for the other failures


def refusal(answer: dict, path: str = "") -> str:
    """Why the command says it failed, for a row that did not pass: the error message of the item the path
    reads (executionResults[1].success -> that of executionResults[1]), else every one in the answer. A row
    that only says "false (want == true)" gives nobody a way to fix it."""
    found: list[str] = []
    parts = re.findall(r"[^.\[\]]+|\[(?:\d+|\*)\]", path)
    for end in range(len(parts), 0, -1):
        try:
            item = resolve(answer, "".join(p if p.startswith("[") else "." + p for p in parts[:end]).lstrip("."))
        except KeyError:
            continue
        found = error_messages(item)
        if found or parts[end - 1].startswith("["):
            break  # an item of a list without an error: those of the other items say nothing about it
    else:
        found = error_messages(answer)
    return "; ".join(dict.fromkeys(found))[:REASON_LENGTH]


def evaluate(expression: str, variables: dict) -> float:
    """Arithmetic over numbers and ${variables} only: + - * / and parentheses, nothing else, and
    count(${name}), the number of items of a list an earlier step saved (a `[*]` path)."""
    tree = ast.parse(_VAR.sub(lambda m: f"v_{m.group(1)}", expression), mode="eval")

    def ev(node: ast.AST) -> float:
        if isinstance(node, ast.Expression):
            return ev(node.body)
        if isinstance(node, ast.Constant) and isinstance(node.value, (int, float)):
            return node.value
        if isinstance(node, ast.Name) and node.id.startswith("v_"):
            return float(variables[node.id[2:]])
        if isinstance(node, ast.BinOp) and type(node.op) in _ARITH:
            return _ARITH[type(node.op)](ev(node.left), ev(node.right))
        if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.USub):
            return -ev(node.operand)
        if (isinstance(node, ast.Call) and isinstance(node.func, ast.Name) and node.func.id == "count"
                and len(node.args) == 1 and not node.keywords and isinstance(node.args[0], ast.Name)
                and node.args[0].id.startswith("v_") and isinstance(variables[node.args[0].id[2:]], list)):
            return float(len(variables[node.args[0].id[2:]]))
        raise ValueError(f"not allowed in expressions: {ast.dump(node)}")
    return ev(tree)


EXPECTED_VALUE_KEYS = ("eq", "ne", "approx", "lt", "gt", "len", "contains")


def substitute_expectation(rule: dict, variables: dict) -> dict:
    """The expectation with ${name} in its expected value replaced, like params (#2220's checks
    compare a read-back guid with "eq": "${surface}"). Raises KeyError for an unknown name."""
    return {k: substitute(v, variables) if k in EXPECTED_VALUE_KEYS else v for k, v in rule.items()}


def compare(actual: Any, rule: dict) -> tuple[bool, str]:
    """One expectation; returns (ok, readable expectation)."""
    if "eq" in rule:
        return actual == rule["eq"], f"== {json.dumps(rule['eq'])}"
    if "ne" in rule:
        return actual != rule["ne"], f"!= {json.dumps(rule['ne'])}"
    if "approx" in rule:
        tol = rule.get("tol", 1e-3)
        ok = isinstance(actual, (int, float)) and abs(actual - rule["approx"]) <= tol
        return ok, f"~= {rule['approx']} +/- {tol}"
    if "lt" in rule:
        return isinstance(actual, (int, float)) and actual < rule["lt"], f"< {rule['lt']}"
    if "gt" in rule:
        return isinstance(actual, (int, float)) and actual > rule["gt"], f"> {rule['gt']}"
    if "len" in rule:
        return isinstance(actual, list) and len(actual) == rule["len"], f"has {rule['len']} items"
    if "contains" in rule:
        # A text inside a string, or a value among the items of a list (a path with [*]).
        ok = (isinstance(actual, str) and isinstance(rule["contains"], str) and rule["contains"] in actual) or \
            (isinstance(actual, list) and rule["contains"] in actual)
        return ok, f"contains {json.dumps(rule['contains'])}"
    if "exists" in rule:
        return (actual is not None) == bool(rule["exists"]), "exists" if rule["exists"] else "missing"
    raise ValueError(f"unknown expectation: {rule}")


def created_guids(answer: dict) -> list[str]:
    """The guid of every element item in the answer's 'elements'. Error items are skipped, not the
    whole list: a create step that refuses one item still made the others, and they must be deleted."""
    items = answer.get("elements")
    if not isinstance(items, list):
        return []
    guids = []
    for item in items:
        try:
            guid = resolve(item, "elementId.guid")
        except KeyError:
            continue
        if isinstance(guid, str):
            guids.append(guid)
    return guids


class CheckRun:
    """Runs one check file. Every element a step creates is deleted at the end, whatever happens."""

    def __init__(self, send: Callable[..., dict], spec: dict, name: str = "", control: Control = NO_CONTROL):
        self.send, self.spec, self.name, self.control = send, spec, name or spec.get("title", "check"), control
        self.variables: dict[str, Any] = {}
        self.created: list[str] = []
        self.rows: list[dict] = []

    def _row(self, step: str, what: str, ok: bool, detail: str) -> None:
        self.rows.append({"check": self.name, "step": step, "what": what, "ok": ok, "detail": detail})

    def run(self) -> list[dict]:
        steps = self.spec.get("steps", [])
        stopped = False
        label = "-"
        try:
            for i, step in enumerate(steps, 1):
                self.control.check()
                self.control.report(step=i, steps=len(steps))
                label = step.get("id", f"#{i}")
                if not self._step(i, step):
                    break
        except TapirError as exc:
            self._row(label, "connection", False, str(exc))  # the step Archicad stopped answering at
        except Stopped:
            stopped = True  # Archicad is closed next, untitled project and all: nothing to clean up
            raise
        finally:
            if not stopped:
                try:
                    self._cleanup()
                except TapirError as exc:
                    # Archicad no longer answers (a step timed out, or the cleanup did): this check's rows,
                    # the step it stopped at among them, go with the error instead of being lost.
                    exc.rows = self.rows
                    raise
        return self.rows

    def _step(self, index: int, step: dict) -> bool:
        label = step.get("id", f"#{index}")
        params = substitute(step.get("params", {}), self.variables)
        answer = self.send(step["command"], params, step.get("timeout", DEFAULT_TIMEOUT))
        if "__envelopeError__" in answer and not step.get("allowEnvelopeError"):
            self._row(label, step["command"], False, f"rejected: {json.dumps(answer['__envelopeError__'])[:200]}")
            return False
        if step.get("creates", True):
            self.created.extend(created_guids(answer))
        told: set[str] = set()  # each reason once per step, however many rows it fails

        def why(path: str, detail: str) -> str:
            reason = refusal(answer, path)
            if not reason or reason in told or json.dumps(reason)[1:-1][:100] in detail:
                return detail
            told.add(reason)
            return f"{detail}. {step['command']} answered: {reason}"

        for name, path in step.get("save", {}).items():
            try:
                self.variables[name] = resolve(answer, path)
            except KeyError:
                reason = refusal(answer, path)
                self._row(label, f"save {name}", False, f"{path} not in answer: " +
                          (f"{step['command']} answered: {reason}" if reason else json.dumps(answer)[:200]))
                return False
        for rule in step.get("expect", []):
            ok, what, detail = self._judge(rule, answer)
            if not ok:
                detail = why(rule.get("path", ""), detail)
            self._row(label, rule.get("name", what), ok, detail)
            if not ok and step.get("stopOnFail"):
                return False
        for either in step.get("expectAny", []):
            # One row that passes when every rule of any one case passes: for a command whose honest answer
            # depends on what Archicad did (CloseProject closes Archicad's only project on Windows and keeps
            # it on macOS). An older runner skips this key instead of failing on a rule it does not know.
            judged = [[self._judge(rule, answer) for rule in case] for case in either.get("cases", [])]
            passed = next((i for i, case in enumerate(judged, 1) if case and all(ok for ok, _, _ in case)), None)
            if passed is not None:
                detail = f"case {passed}: " + "; ".join(d for _, _, d in judged[passed - 1])
            else:
                detail = " | ".join(f"case {i}: " + next(f"{w} {d}" for ok, w, d in case if not ok)
                                    for i, case in enumerate(judged, 1) if case)
            detail = detail[:400]
            self._row(label, either.get("name", "one of the cases"), passed is not None,
                      detail if passed is not None else why("", detail))
            if passed is None and step.get("stopOnFail"):
                return False
        return True

    def _judge(self, rule: dict, answer: dict) -> tuple[bool, str, str]:
        """One expectation against a step's answer: (ok, what it reads, detail)."""
        if "expr" in rule:
            try:
                actual: Any = evaluate(rule["expr"], self.variables)
            except (KeyError, ValueError, ZeroDivisionError) as exc:
                return False, rule["expr"], f"cannot evaluate: {exc}"
            what = rule["expr"]
        else:
            try:
                actual = resolve(answer, rule["path"])
            except KeyError:
                actual = None
            what = rule["path"]
        if isinstance(rule.get("len"), str):
            # "len": "count(${before}) + 1": a length worked out from saved values.
            try:
                rule = dict(rule, len=int(round(evaluate(rule["len"], self.variables))))
            except (KeyError, ValueError, ZeroDivisionError) as exc:
                return False, what, f"cannot evaluate len {rule['len']}: {exc}"
        try:
            ok, expectation = compare(actual, substitute_expectation(rule, self.variables))
        except KeyError as exc:
            return False, what, f"unknown variable {exc} in the expectation"
        # A failing row shows enough of a message to read what it says; an image in base64 is cut.
        return ok, what, f"{json.dumps(actual)[:120 if ok else REASON_LENGTH]} (want {str(expectation)[:REASON_LENGTH]})"

    def _cleanup(self) -> None:
        # One call per element: in a batch, a guid that is already gone can roll back the whole delete (#749).
        for guid in self.created:
            self.send("DeleteElements", {"elements": [{"elementId": {"guid": guid}}]}, DEFAULT_TIMEOUT)
        for step in self.spec.get("teardown", []):
            try:
                params = substitute(step.get("params", {}), self.variables)
            except KeyError:
                continue  # it cleans up something an earlier step failed to make
            self.send(step["command"], params, DEFAULT_TIMEOUT)


SCRATCH_TYPES = ["Wall", "Slab", "Stair", "Roof", "Zone"]  # a check's requiresEmpty, when it names none


def no_open_project(info: dict) -> dict | None:
    """The error GetProjectInfo answered because no project is open, or None. Archicad answers 4001
    "Invalid program status (no open project)" then."""
    error = info.get("__envelopeError__")
    if error is None:
        return None
    if error.get("code") == 4001 or "no open project" in str(error.get("message", "")).lower():
        return error
    return None


def project_is_scratch(send: Callable[..., dict], spec: dict) -> tuple[bool, str]:
    """Checks may only run in an untitled project without the element types they could disturb."""
    info = send("GetProjectInfo", {}, DEFAULT_TIMEOUT)
    closed = no_open_project(info)
    if closed is not None:
        return False, f"no project is open in Archicad ({closed.get('message') or json.dumps(closed)[:150]})"
    if not info.get("isUntitled"):
        name = info.get("projectName") or "?"
        return False, (f"the open project '{name}' is saved, so it is not untitled; open a new, empty project "
                       "(File > New) and don't save it. Checks and the benchmark only run in one")
    for element_type in spec.get("requiresEmpty", SCRATCH_TYPES):
        found = send("GetElementsByType", {"elementType": element_type}, DEFAULT_TIMEOUT).get("elements", [])
        if found:
            return False, f"the project already contains {len(found)} {element_type} element(s)"
    return True, ""


LEFT_BEHIND = "left behind"  # a note row (ok None) of the check that left elements, not a skipped one
PROJECT_CLOSED = "project closed"  # a note row (ok None) of the check that closed the runner's project
TEMPLATE_CLEARED = "template elements"  # a note row (ok None): the runner deleted the template's elements a check needs gone
NOTES = (LEFT_BEHIND, PROJECT_CLOSED, TEMPLATE_CLEARED)  # rows that are neither scored nor skipped


def elements_by_guid(send: Callable[..., dict], types: list[str]) -> dict[str, str]:
    """The elements of these types in the current database: guid -> element type."""
    found = {}
    for element_type in types:
        for item in send("GetElementsByType", {"elementType": element_type}, DEFAULT_TIMEOUT).get("elements", []):
            guid = (item.get("elementId") or {}).get("guid") if isinstance(item, dict) else None
            if isinstance(guid, str):
                found[guid] = element_type
    return found


def clear_left_behind(send: Callable[..., dict], types: list[str], before: set[str]) -> tuple[str, set[str]]:
    """Deletes the elements of these types that were not in the project when the run started, so the
    elements one check failed to delete do not stop every later check at 'scratch project': one check of
    curtain walls left two of them in a German Archicad 30, and the 16 checks after it reported nothing
    but that (#3782). Only what the run made goes: the elements in `before` stay. Returns a note for the
    check that left them ("" when it left none) and the guids that are still there."""
    left = {guid: t for guid, t in elements_by_guid(send, types).items() if guid not in before}
    if not left:
        return "", set()

    def delete(guids) -> list[str]:
        errors = []
        # One call each, as in CheckRun._cleanup (#749), the zones first: a wall deleted before the zone it bounds
        # can open Archicad's "No closed polygon" dialog (#901).
        for guid in sorted(guids, key=lambda g: left[g] != "Zone"):
            answer = send("DeleteElements", {"elements": [{"elementId": {"guid": guid}}]}, DEFAULT_TIMEOUT)
            error = next((r.get("error") for r in answer.get("executionResults", []) if isinstance(r, dict)
                          and r.get("error")), None) or answer.get("__envelopeError__")
            if error:
                errors.append(json.dumps(error)[:150])
        return errors

    def still_there() -> set[str]:
        return set(left) & set(elements_by_guid(send, sorted(set(left.values()))))

    errors = delete(left)
    remaining = still_there()
    unlocked = False
    if remaining:
        # A check that locks elements and fails before it unlocks them leaves elements DeleteElements refuses
        # ("locked"): two walls of one check stopped 96 later checks of a combined build at 'scratch project'
        # (546 of 1210 rows). Unlock them (UnlockElements, since 1.5.2) and delete them once more.
        send("UnlockElements", {"elements": [{"elementId": {"guid": g}} for g in sorted(remaining)]}, DEFAULT_TIMEOUT)
        unlocked = True
        errors = delete(remaining)
        remaining = still_there()
    counts = ", ".join(f"{n} {t}" for t, n in sorted(Counter(left.values()).items()))
    if not remaining:
        how = "unlocked and deleted" if unlocked else "deleted"
        return f"it left {counts} element(s) behind, which the runner {how} before the next check", set()
    return (f"it left {counts} element(s) behind, and the runner could not delete {len(remaining)} of them"
            + (f": {errors[0]}" if errors else ""), remaining)


def clear_template(send: Callable[..., dict], types: list[str]) -> str:
    """Deletes the elements of these types that the runner's untitled project holds before a check that needs
    none of them: the template's own. The German example templates ("Beispiel-Vorlage") hold Labels, Lines, Texts
    and Pictures, and every check that needs none of those stopped at 'scratch project' in them (#3674, #3816,
    the baseline in Archicad 26 GER). Only in an Archicad the runner started, whose project is never saved.
    Returns a note ("" when there were none)."""
    present = elements_by_guid(send, types)
    if not present:
        return ""
    _, remaining = clear_left_behind(send, types, set())
    counts = ", ".join(f"{n} {t}" for t, n in sorted(Counter(present.values()).items()))
    if remaining:
        return f"the template's project holds {counts} element(s), and the runner could not delete {len(remaining)} of them"
    return f"the template's project held {counts} element(s), which the runner deleted before this check"


def replace_closed_project(send: Callable[..., dict], types: list[str]) -> tuple[str, set[str] | None]:
    """Opens a new, untitled project after a check closed the runner's one, so the checks after it still
    run: CloseProject closes Archicad's only project in Archicad 28 and 30 on Windows (close_project.json
    expects it to stay open, as Archicad 29 on macOS keeps it, #2798), and every later check of a run
    with every check stopped at 'scratch project' (about 600 of 650 in the combined build #3761 and in
    main's baseline #3759). NewProject takes the template of Archicad's New Project settings, which
    may not be the one the runner started Archicad with, so the note says so. Returns the note and the
    elements of the new project, which stay like the template's (None when no untitled project opened)."""
    answer = send("NewProject", {}, DEFAULT_TIMEOUT)
    if not send("GetProjectInfo", {}, DEFAULT_TIMEOUT).get("isUntitled"):
        error = answer.get("__envelopeError__") or answer.get("error") or {}
        return ("it closed the runner's project, and NewProject did not open a new, untitled one"
                + (f": {json.dumps(error)[:150]}" if error else ""), None)
    return ("it closed the runner's project; the runner opened a new, untitled one with NewProject (the template "
            "of Archicad's New Project settings) for the checks after it", set(elements_by_guid(send, types)))


# The commands Archicad refuses when the license of this Archicad has no MEP domain: they place MEP elements or
# add preference tables (MEPDomainUnavailableNote in MEPCommands.cpp names it in their error). A tester's German
# Archicad 29 and 30 have none, and every MEP check failed there in every pull request it reached.
MEP_COMMANDS = frozenset({"CreateMEPElements", "CreateMEPRoutingElements", "CreateMEPFlexibleSegments",
                          "ModifyMEPPreferenceTables", "CreateElectricalPanels", "CreateElectricalDevices"})


def needed_domains(spec: dict) -> list[str]:
    """The domains of the license a check needs: its "requiresDomain" ("MEP", or a list), else "MEP" when one of
    its steps calls an MEP_COMMANDS command. "requiresDomain": [] runs it without MEP, for a check that
    expects Archicad's refusal."""
    if "requiresDomain" in spec:
        value = spec["requiresDomain"]
        return [value] if isinstance(value, str) else [str(v) for v in value or []]
    steps = list(spec.get("steps", [])) + list(spec.get("teardown", []))
    return ["MEP"] if any(isinstance(s, dict) and s.get("command") in MEP_COMMANDS for s in steps) else []


def available_domains(send: Callable[..., dict]) -> list[str] | None:
    """The domains of this Archicad's license (GetProductVersionInfo, Archicad 29 or later); None when it does
    not say (an older Archicad or add-on), and then every check runs."""
    try:
        domains = send("GetProductVersionInfo", {}, DEFAULT_TIMEOUT).get("availableDomains")
    except TapirError:  # Archicad stopped answering: the check's first step finds it
        return None
    return [str(d) for d in domains] if isinstance(domains, list) else None


def version_tuple(text: str) -> tuple[int, ...]:
    return tuple(int(p) for p in re.findall(r"\d+", text)[:3])


def archicad_version(send: Callable[..., dict]) -> str:
    """The Archicad major version behind this connection. Ports follow the start order, so never infer it from the port."""
    return str(send("API.GetProductInfo", {}, DEFAULT_TIMEOUT).get("version", "?"))


def archicad_label(send: Callable[..., dict]) -> str:
    """Version and language, e.g. "28 GER": the language brings its own template and defaults,
    which can change a result, so reports name it."""
    info = send("API.GetProductInfo", {}, DEFAULT_TIMEOUT)
    return " ".join(str(v) for v in (info.get("version", "?"), info.get("languageCode")) if v)


def close_dialogs_by_themselves(send: Callable[..., dict]) -> None:
    """Turns Tapir's dialog auto close on (SetDialogAutoClose): Archicad then answers a dialog or alert with its
    default button instead of waiting for a person, who is not there. Archicad 26, 27 and 30 GER showed
    'Kommentar: Sie haben einige Elemente erstellt ... auf aktuell nicht sichtbaren Geschossen' a few seconds
    after they opened a tester's template, before or during the first check (also when the only check made
    no element), and every later command timed out on it. Only in the Archicad the runner started: as soon
    as Tapir answers there, and again before every check, as a check may turn it off in its teardown. A
    build without the command answers with an error, which changes nothing."""
    send("SetDialogAutoClose", {"enabled": True}, DEFAULT_TIMEOUT)


def skipped_in_language(spec: dict, language: str) -> str | None:
    """Why a check is skipped in an Archicad of this language ("GER"), from its "skipInLanguage" ({"GER": why});
    None when it runs. Each language brings its own template, and some templates lack what a check needs
    and no Tapir command can add (the GER template's default Railing has no rails, inner posts or baluster
    sets, #3918). Only for that: a check that can make what it needs makes it."""
    reasons = spec.get("skipInLanguage") or {}
    if not isinstance(reasons, dict) or not language:
        return None
    for key, why in reasons.items():
        if str(key).upper() == language.upper():
            return str(why or "its template lacks what this check needs")
    return None


def skipped_until(skip) -> str:
    """The skip row's text for a check's "skip" key: the issue it waits for and why."""
    if isinstance(skip, dict):
        why = f": {skip['why']}" if skip.get("why") else ""
        return f"skipped until issue {skip.get('issue', '?')} is fixed{why}"
    return f"skipped: {skip}"


PROGRESS_TIMEOUT = 10  # seconds; ShowScriptProgress only draws the palette


def show_palette_progress(send: Callable[..., dict], text: str, done: int, total: int) -> bool:
    """Shows the test's progress in the Tapir Palette of the Archicad under test (ShowScriptProgress, #2193): a ring
    with the share of check files done and the check's name, so a person watching sees how far it is. Returns True
    once they clicked the palette's Stop button. A build without the command answers with an error, and an Archicad
    that does not answer is the check's to report: both change nothing here."""
    try:
        answer = send("ShowScriptProgress", {"text": text, "done": done, "total": total}, PROGRESS_TIMEOUT)
    except TapirError:
        return False
    return bool(answer.get("stopRequested"))


def end_palette_progress(send: Callable[..., dict]) -> None:
    """Gives the Tapir Palette its buttons back after the checks (ShowScriptProgress with end)."""
    try:
        send("ShowScriptProgress", {"end": True}, PROGRESS_TIMEOUT)
    except TapirError:
        pass


def run_checks(send: Callable[..., dict], spec_files: list[Path], control: Control = NO_CONTROL,
               close_dialogs: bool = False, done: Callable[[list[dict], str], None] | None = None,
               runner_started: bool = False) -> tuple[list[dict], str]:
    """Runs the check files (_run_checks) with their progress in the Tapir Palette, which is put back after them
    however they ended."""
    try:
        return _run_checks(send, spec_files, control, close_dialogs, done, runner_started)
    finally:
        end_palette_progress(send)


def _run_checks(send: Callable[..., dict], spec_files: list[Path], control: Control = NO_CONTROL,
                close_dialogs: bool = False, done: Callable[[list[dict], str], None] | None = None,
                runner_started: bool = False) -> tuple[list[dict], str]:
    """close_dialogs: in an Archicad the runner started, see close_dialogs_by_themselves; never in the
    tester's own Archicad ('check'), where the tester answers them. done: called with the rows so far and the
    Tapir version each time a check file has finished, so a combined build posts a member's result once its
    checks have run. runner_started: Archicad is one the runner started for this test (run_installed), whose
    untitled project is never saved: the template's elements a check needs gone are deleted before it
    (clear_template), and when a check closed the project and no new one opened the caller starts Archicad
    again (ProjectGone). Otherwise, in the tester's own Archicad, those checks stop at 'scratch project'."""
    version = send("GetAddOnVersion", {}, DEFAULT_TIMEOUT).get("version", "?")
    product = send("API.GetProductInfo", {}, DEFAULT_TIMEOUT)
    ac, language = str(product.get("version", "?")), str(product.get("languageCode") or "")
    rows: list[dict] = []
    # What the template brought stays, but for the types a check needs gone in an Archicad the runner started
    # (clear_template); what a check leaves behind is deleted after it (clear_left_behind).
    # Only in an untitled project: a saved one runs no check, and nothing of it is ever deleted.
    sweep = sorted({t for path in spec_files for t in json.loads(path.read_text(encoding="utf-8"))
                    .get("requiresEmpty", SCRATCH_TYPES)})
    before = (set(elements_by_guid(send, sweep))
              if send("GetProjectInfo", {}, DEFAULT_TIMEOUT).get("isUntitled") else None)
    stuck: dict[str, str] = {}  # guid -> the check file that left it and the runner could not delete
    domains: list[str] | None | bool = False  # the license's domains, read when a check first needs one
    first, started = 0, time.monotonic()

    def timed() -> None:
        """Puts how long the last check file took, with the runner's sweep after it, on its rows (seconds),
        so a result names the slow ones (slowest_checks, checks_run)."""
        for row in rows[first:]:
            row.setdefault("seconds", round(time.monotonic() - started, 1))

    for number, path in enumerate(spec_files, 1):
        timed()
        if done is not None and number > 1:
            done(rows, version)
        first, started = len(rows), time.monotonic()
        control.check()
        spec = json.loads(path.read_text(encoding="utf-8"))
        name = spec.get("title", path.stem)
        control.report(phase="checks", file=number, files=len(spec_files), check=path.name,
                       step=0, steps=len(spec.get("steps", [])))
        # The palette's Stop button stops the test as the runner's own Stop now does: nothing is posted.
        if show_palette_progress(send, f"Tapir check {number} of {len(spec_files)}: {path.stem}", number - 1,
                                 len(spec_files)):
            raise Stopped("stopped with the Stop button of the Tapir Palette")
        # Every row names its check file, so a combined build's result goes to the pull request whose
        # check it is (bundle_results).
        # A check a maintainer took out until the issue it names is fixed ("skip": {"issue": n, "why": ...}),
        # before the other skips, so a result names the issue. The pull request with the fix removes the key,
        # so its own test runs the check again. "issue n", not "#n": a result puts no mention on the issue.
        skip = spec.get("skip")
        if skip:
            rows.append({"check": name, "step": "-", "what": "skip", "ok": None, "file": path.name,
                         "detail": skipped_until(skip)})
            continue
        needed = spec.get("minTapir")
        if needed and version_tuple(version) < version_tuple(needed):
            rows.append({"check": name, "step": "-", "what": "minTapir", "ok": None, "file": path.name,
                         "detail": f"skipped: needs Tapir {needed}, running {version}"})
            continue
        needed = spec.get("minArchicad")
        if needed and version_tuple(ac) < version_tuple(str(needed)):
            rows.append({"check": name, "step": "-", "what": "minArchicad", "ok": None, "file": path.name,
                         "detail": f"skipped: needs Archicad {needed}, running {ac}"})
            continue
        why = skipped_in_language(spec, language)
        if why is not None:
            rows.append({"check": name, "step": "-", "what": "skipInLanguage", "ok": None, "file": path.name,
                         "detail": f"skipped in Archicad {ac} {language}: {why}"})
            continue
        needed = needed_domains(spec)
        if needed:
            if domains is False:
                domains = available_domains(send)
            missing = [d for d in needed if domains is not None and d not in domains]
            if missing:
                rows.append({"check": name, "step": "-", "what": "requiresDomain", "ok": None, "file": path.name,
                             "detail": f"skipped: needs the {', '.join(missing)} domain, which the license of this "
                                       "Archicad does not have"})
                continue
        try:
            if close_dialogs:
                close_dialogs_by_themselves(send)
            if runner_started and before is not None:
                note = clear_template(send, spec.get("requiresEmpty", SCRATCH_TYPES))
                if note:
                    rows.append({"check": name, "step": "-", "what": TEMPLATE_CLEARED, "ok": None, "detail": note,
                                 "file": path.name})
            ok, reason = project_is_scratch(send, spec)
            if not ok:
                if stuck:
                    reason += f" (left behind by {', '.join(sorted(set(stuck.values())))})"
                rows.append({"check": name, "step": "-", "what": "scratch project", "ok": False, "detail": reason,
                             "file": path.name})
                continue
            rows.extend(dict(row, file=path.name) for row in CheckRun(send, spec, name, control).run())
            if before is not None and no_open_project(send("GetProjectInfo", {}, DEFAULT_TIMEOUT)) is not None:
                note, before = replace_closed_project(send, sweep)
                if before is None and runner_started and number < len(spec_files):
                    # Every check of main's baseline and of a combined build after close_project.json stopped at
                    # 'scratch project' this way (about 120 of 270 in Archicad 28 and 30 GER, #3836, #3759).
                    rows.append({"check": name, "step": "-", "what": PROJECT_CLOSED, "ok": None, "file": path.name,
                                 "detail": note + "; the runner starts Archicad again for the checks after it"})
                    timed()
                    exc = ProjectGone(note)
                    exc.rows, exc.version, exc.file = rows, version, path.name
                    raise exc
                rows.append({"check": name, "step": "-", "what": PROJECT_CLOSED, "ok": None, "detail": note,
                             "file": path.name})
                stuck.clear()  # they were in the closed project
            if before is not None:
                note, remaining = clear_left_behind(send, sweep, before | set(stuck))
                if note:
                    rows.append({"check": name, "step": "-", "what": LEFT_BEHIND, "ok": None, "detail": note,
                                 "file": path.name})
                stuck.update((guid, path.name) for guid in remaining)
        except TapirError as exc:
            # Archicad stopped answering: the rows so far go with the error, so the report still says
            # which check and step it stopped at, and the Tapir version.
            exc.rows = rows + [dict(row, file=path.name) for row in getattr(exc, "rows", [])]
            exc.version, exc.file = version, path.name
            raise
    timed()
    if done is not None and spec_files:
        done(rows, version)
    return rows, version


def report(rows: list[dict], ac_version: str, tapir_version: str, sha: str, template: str = "") -> str:
    """ac_version: the version, or version and language ("28 GER") from archicad_label."""
    scored = [r for r in rows if r["ok"] is not None]
    passed = sum(1 for r in scored if r["ok"])
    verdict = "PASS" if scored and passed == len(scored) else "FAIL"
    lines = [f"{RESULT_MARKER} AC{ac_version} {verdict} {passed}/{len(scored)} build {sha[:7]} tapir {tapir_version}", "",
             "| check | step | expectation | result | detail |", "|---|---|---|---|---|"]
    for r in rows:
        mark = ("note" if r["what"] in NOTES else "skipped") if r["ok"] is None else ("pass" if r["ok"] else "**FAIL**")
        detail = str(r["detail"]).replace("|", "\\|")
        lines.append(f"| {r['check']} | {r['step']} | `{r['what']}` | {mark} | {detail} |")
    lines += ["", posted_by(template=template)]
    return "\n".join(lines)


COMMENT_LIMIT = 60000  # GitHub refuses a comment longer than 65536 characters (422 "Body is too long")


def place_note(place: tuple[int, int] | None) -> str:
    """Where a result stands in the pass, for the first line: " (2 of 5 versions)". A pass tests one
    Archicad version after the other, so auto-merge merges a head once the tester's last version is in,
    instead of waiting BOT_TEST_SETTLE_MINUTES after the first one (archicad_test_status.yml)."""
    return f" ({place[0]} of {place[1]} versions)" if place else ""


def row_key(row: dict) -> tuple[str, str, str]:
    """What names a row across runs: its check file, its step and its expectation."""
    return (str(row.get("file") or row["check"]), str(row["step"]), str(row["what"]))


def new_note(rows: list[dict], known: set[tuple[str, str, str]] | None) -> str:
    """For the first line of a failed result: " new 2", the failing rows main does not fail in this same
    Archicad (known_failures), so a reader tells the change's failures from this Archicad's (#4003). Nothing
    when main's failures here are not known, or nothing failed."""
    failures = [r for r in rows if r["ok"] is False]
    if known is None or not failures:
        return ""
    return f" new {sum(1 for r in failures if row_key(r) not in known)}"


def comment_body(rows: list[dict], ac_version: str, tapir_version: str, sha: str, limit: int = COMMENT_LIMIT,
                 template: str = "", place: tuple[int, int] | None = None,
                 known: set[tuple[str, str, str]] | None = None, swapped: bool = False, note: str = "") -> str:
    """The report to post on the pull request: the first line, which the workflows and the runner read,
    the counts, and only the failures, grouped by check, as they are what a fix needs. The passing rows
    stay in the runner's own report (report(), the window, `trial`): a pull request read like a log of
    every row, up to 30,000 characters a comment, and could not post at all with many checks (#3230).
    Then the check files it ran, with their rows passed (checks_run). Failures beyond limit are cut with a
    count, and the list of checks gets the room the failures left. place: see place_note.

    known: the rows main fails in this same Archicad (known_failures). Then the failures come in two parts,
    those new with this change first and those main has too here, and the first line counts the new ones
    (new_note): a failure in another language's Archicad that main has there too is that Archicad's, one
    the change brings is the change's (#4003)."""
    first = report(rows, ac_version, tapir_version, sha).splitlines()[0] + new_note(rows, known) + place_note(place)
    scored = [r for r in rows if r["ok"] is not None]
    failures = [r for r in rows if r["ok"] is False]
    skipped = sum(1 for r in rows if r["ok"] is None and r["what"] not in NOTES)
    checks = list(dict.fromkeys(r["check"] for r in rows))
    failed_checks = list(dict.fromkeys(r["check"] for r in failures))
    counts = (f"{len(checks)} check{'s' if len(checks) != 1 else ''}, {len(scored) - len(failures)} of "
              f"{len(scored)} rows passed" + (f", {skipped} skipped" if skipped else "") +
              (f"; {len(failed_checks)} check{'s' if len(failed_checks) != 1 else ''} with failures:" if failures
               else "."))
    foot = ["", posted_by(template=template)]
    if swapped:
        foot.insert(1, HOT_SWAPPED)
    if note:
        foot.insert(1, note)
    lines = [first, "", counts] + slowest_checks(rows)
    used = len("\n".join(lines + foot)) + 200
    shown = 0
    if known is None:
        parts = [("", failures)]
    else:
        new = [r for r in failures if row_key(r) not in known]
        old = [r for r in failures if row_key(r) in known]
        where = f"Archicad {ac_version}"
        parts = [(f"### New with this change ({len(new)})", new),
                 (f"### Fails on main too in {where} ({len(old)}): not this change", old)]
        parts = [(heading, part) for heading, part in parts if part]
    full = True
    for heading, part in parts:
        if not full:
            break
        if heading:
            if used + len(heading) + 2 > limit:
                break
            lines += ["", heading]
            used += len(heading) + 2
        names = list(dict.fromkeys(r["check"] for r in part))
        for name in names:
            own = [r for r in part if r["check"] == name]
            where = f" (`{own[0]['file']}`)" if own[0].get("file") else ""
            block = ["", f"**{name}**{where}", "", "| step | expectation | detail |", "|---|---|---|"]
            if used + len("\n".join(block)) + 1 > limit:
                full = False
                break
            lines += block
            used += len("\n".join(block)) + 1
            for r in own:
                detail = str(r["detail"]).replace("|", "\\|").replace("\n", " ")
                line = f"| {r['step']} | `{r['what']}` | {detail} |"
                if used + len(line) + 1 > limit:
                    full = False
                    break
                lines.append(line)
                used += len(line) + 1
                shown += 1
            if not full:
                break
    if shown < len(failures):
        lines += ["", f"... and {len(failures) - shown} more failures, left out to fit in one comment."]
    return "\n".join(lines + checks_run(rows, limit - len("\n".join(lines + foot)) - 100) + foot)


HOT_SWAPPED = ("<sub>Tested in an Archicad that was already open from another test (hot swapping); whatever failed there "
               "was run again in a fresh one, and that result counts.</sub>\n")
SLOW_SECONDS = 60  # a check file slower than this is named in a result (slowest_checks)
LISTED_SECONDS = 10  # and one slower than this has its time in the list of the files it ran (checks_run)


def duration(seconds: float) -> str:
    return f"{seconds:.0f} s" if seconds < 90 else f"{seconds / 60:.1f} min"


def check_seconds(rows: list[dict]) -> dict[str, float]:
    """How long each check file took (run_checks puts it on its rows), by file name."""
    return {r.get("file") or r["check"]: r["seconds"] for r in rows if isinstance(r.get("seconds"), (int, float))}


def slowest_checks(rows: list[dict], count: int = 5) -> list[str]:
    """A line under the counts naming the check files that took longer than SLOW_SECONDS, the slowest
    first, and the time of all: which checks make a test long (most take a few seconds)."""
    seconds = check_seconds(rows)
    slow = sorted(((s, f) for f, s in seconds.items() if s >= SLOW_SECONDS), reverse=True)
    if not slow:
        return []
    named = ", ".join(f"`{f}` {duration(s)}" for s, f in slow[:count])
    more = f" and {len(slow) - count} more" if len(slow) > count else ""
    return ["", f"The checks took {duration(sum(seconds.values()))}; the slowest: {named}{more}."]


def checks_run(rows: list[dict], room: int) -> list[str]:
    """Which check files ran, each with its rows passed, so a result says what it tested: the pull request's
    own checks or every check, and which passed (a pull request's result only counted them). Collapsed when
    there are many; cut with a count when it would not fit in room characters. Bullets, not a table or bold
    headings, which tools/baseline_failures.py reads as failures."""
    files: dict[str, list[dict]] = {}
    for r in rows:
        files.setdefault(r.get("file") or r["check"], []).append(r)
    items, waiting = [], []
    for file, own in files.items():
        scored = [r for r in own if r["ok"] is not None]
        skips = [r for r in own if r["ok"] is None and r["what"] not in NOTES]
        if not scored and skips:
            why = str(skips[0]["detail"]).removeprefix("skipped: ").removeprefix("skipped ")
            # A check taken out until its issue is fixed comes first, so a cut list never hides it:
            # tools/baseline_failures.py must not read a whole run that leaves it out as its pass.
            (waiting if skips[0]["what"] == "skip" else items).append(f"- `{file}`: skipped ({why})")
        else:
            passed = sum(1 for r in scored if r["ok"])
            note = "".join(f"; {r['detail']}" for r in own if r["what"] in NOTES)
            took = next((f", {duration(r['seconds'])}" for r in own
                         if isinstance(r.get("seconds"), (int, float)) and r["seconds"] >= LISTED_SECONDS), "")
            items.append(f"- `{file}`: {passed} of {len(scored)} rows passed{took}{note}")
    items = waiting + items
    many = len(items) > 10
    title = f"The {len(items)} check file{'s' if len(items) != 1 else ''} it ran"
    head = ["", f"<details><summary>{title}</summary>", ""] if many else ["", f"{title}:", ""]
    tail = ["", "</details>"] if many else []
    out, used = head[:], len("\n".join(head + tail)) + 60
    for n, item in enumerate(items):
        if used + len(item) + 1 > room:
            out.append(f"- ... and {len(items) - n} more")
            break
        out.append(item)
        used += len(item) + 1
    return out + tail


def brief(rows: list[dict], ac_version: str, tapir_version: str, sha: str, max_failures: int = 5) -> str:
    """The report's first line plus only the failures, shortened: for scripts, logs and Claude."""
    first = report(rows, ac_version, tapir_version, sha).splitlines()[0].removeprefix(RESULT_MARKER).strip()
    failures = [r for r in rows if r["ok"] is False]
    lines = [first] + [f"  x {r['check']} / {r['step']} / {r['what']}: {str(r['detail'])[:140]}" for r in failures[:max_failures]]
    if len(failures) > max_failures:
        lines.append(f"  ... {len(failures) - max_failures} more failures")
    return "\n".join(lines)


def find_port(version: str | None = None, ports=PORTS, exe: str | None = None) -> int | None:
    """The port of the Archicad of this version (any Archicad with Tapir when None). Ports follow the
    start order, so the version is always asked, never assumed. With exe, only the ports that this
    Archicad's own process listens on are asked: another Archicad is never sent anything, not even
    while it is busy quitting."""
    if exe is not None:
        ports = [p for p in ports if p in ports_of(exe)]
    for port in ports:
        tapir = Tapir(port)
        try:
            running = archicad_version(lambda c, p, t: tapir(c, p, 2))
        except TapirError:
            continue
        if (version is None or running == str(version)) and tapir.alive():
            return port
    return None


def without_tapir(version: str, ports, exe: str | None = None) -> tuple[int, str] | None:
    """A port where this Archicad answers but Tapir does not, with what Archicad said to the Tapir
    command: the build did not load (it is left out of the add-on list, or Archicad refused it).
    None when Archicad does not answer at all yet, or answers with Tapir."""
    if exe is not None:
        ports = [p for p in ports if p in ports_of(exe)]
    for port in ports:
        tapir = Tapir(port)
        try:
            if archicad_version(lambda c, p, t: tapir(c, p, 2)) != str(version):
                continue
            answer = tapir("GetAddOnVersion", {}, 3)
        except TapirError:
            continue
        if "version" not in answer:
            error = answer.get("__envelopeError__") or answer.get("error") or {}
            return port, str(error.get("message") or error or "no version in the answer")
    return None


# --- configuration ---------------------------------------------------------------------------

def default_config_path() -> Path:
    return host.state_dir() / "runner.json"


def load_config(path: str | Path | None) -> dict:
    path = Path(path) if path else default_config_path()
    if not path.exists():
        sys.exit(f"no configuration at {path}; run 'python tapir_test_runner.py setup' first")
    cfg = dict(DEFAULTS, **json.loads(path.read_text(encoding="utf-8")))
    cfg["_path"] = str(path)
    for ac in cfg.get("archicads", []):
        stock = stock_template(ac)
        if stock and template_follows(ac) and ac.get("blankTemplate") != stock:
            ac["blankTemplate"] = stock  # in memory: setup saves it, Settings shows it
    return cfg


def at_once(cfg: dict, asked: int | None = None) -> int:
    """How many pull requests are tested at the same time: what was asked for, else "atOnce", else one."""
    try:
        return max(1, int(asked if asked is not None else cfg.get("atOnce", 1)))
    except (TypeError, ValueError):
        return 1


def hot_swap(cfg: dict, asked: bool | None = None) -> bool:
    """Whether Archicad stays open between tests: what was asked for, else "hotSwap"."""
    return bool(cfg.get("hotSwap") if asked is None else asked)


def save_setting(cfg: dict, name: str, value: Any) -> None:
    """Writes one setting into the configuration file and leaves everything else in it as it is."""
    cfg[name] = value
    path = Path(cfg["_path"])
    saved = json.loads(path.read_text(encoding="utf-8"))
    saved[name] = value
    path.write_text(json.dumps(saved, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def archicad_folder(ac: dict) -> Path:
    """The folder Archicad is installed in (on macOS the one that holds its .app)."""
    return host.app_of(ac["archicadExe"]).parent if MACOS else Path(ac["archicadExe"]).parent


def stock_template(ac: dict) -> str:
    try:
        return runner_windows.stock_template(archicad_folder(ac))
    except (KeyError, OSError, IndexError):
        return ""


def stock_picked(ac: dict) -> bool:
    """Whether the configured template is setup's pick and may follow the current rule: none, or the one an
    older runner's rule picked (the first with "template" in its name, else the shortest path), which gave a
    German Archicad 30 a special template whose defaults made nearly every element fail with APIERR_BADINDEX.
    Any other template, also another one of the defaults folder, is the tester's choice and stays."""
    template = ac.get("blankTemplate") or ""
    if not template:
        return True
    try:
        return template == runner_windows.legacy_template(archicad_folder(ac))
    except (KeyError, OSError, IndexError):
        return False


def template_gone(ac: dict) -> bool:
    """Whether the configured template is a file that no longer exists (moved, renamed, Archicad reinstalled):
    no one's choice can be kept then, as Archicad cannot open it (#3786)."""
    template = ac.get("blankTemplate") or ""
    return bool(template) and not Path(template).is_file()


def template_follows(ac: dict) -> bool:
    """Whether the configured template follows the stock template without asking: setup's own pick (stock_picked)
    or a file that is gone."""
    return stock_picked(ac) or template_gone(ac)


def template_name(ac: dict) -> str:
    return Path(ac.get("blankTemplate") or "").name


def get_token(cfg: dict) -> str:
    """The GitHub token: the environment variable, else the one 'setup' stored (Credential Manager, keychain)."""
    return os.environ.get(cfg.get("tokenEnv", "TAPIR_RUNNER_TOKEN"), "") or host.load_token()


def ac_language(ac: dict) -> str:
    """The language of a runner.json entry, upper case ("GER"): its "language" (setup writes it when this
    computer has one Archicad version in two languages, #4003), else the one this version had when it was
    last started (known_language), else ""."""
    return str(ac.get("language") or "").upper() or known_language(str(ac["version"]))


def ac_id(ac: dict) -> str:
    """What tells this Archicad apart from the others in runner.json: its version ("30"), or its version and
    language ("30 INT") when the entry names one, as two Archicads of one version on one computer do (#4003).
    The results it posts start with the same: "tapir-test: AC30 INT ..."."""
    language = str(ac.get("language") or "").upper()
    return f"{ac['version']} {language}" if language else str(ac["version"])


def pick_archicads(cfg: dict, versions: list[str] | None) -> list[dict]:
    """The Archicads of runner.json to test, the newest first as setup writes them. "30" picks every Archicad
    30, "30 INT" the one of that language. Of one version, the international Archicad comes first: its
    result is the one that counts (INT_DECIDES), the other language's is information."""
    wanted = {" ".join(str(v).upper().split()) for v in versions or []}
    chosen = [a for a in cfg["archicads"] if not wanted or str(a["version"]) in wanted or ac_id(a) in wanted]
    if not chosen:
        sys.exit(f"no Archicad {', '.join(versions or [])} in {cfg.get('_path')}; run 'setup' again to add it")
    first = {}
    for a in chosen:
        first.setdefault(str(a["version"]), len(first))
    return sorted(chosen, key=lambda a: (first[str(a["version"])], ac_language(a) != INT_DECIDES))


def unique_versions(archicads: list[dict]) -> list[str]:
    """The Archicad versions of these entries, each once, in their order: two languages of one version are
    one version of a pull request's plan, and its results are numbered among the versions ("1 of 2")."""
    return list(dict.fromkeys(str(a["version"]) for a in archicads))


# --- Archicad lifecycle ----------------------------------------------------------------------

def processes() -> dict[int, str]:
    """pid -> executable path of the running processes."""
    if MACOS:
        return host.processes()
    out = subprocess.run(["powershell", "-NoProfile", "-Command",
                          "Get-Process -ErrorAction SilentlyContinue | ForEach-Object { \"$($_.Id)|$($_.Path)\" }"],
                         capture_output=True, text=True, encoding="oem", errors="replace", timeout=60,
                         creationflags=NO_WINDOW).stdout
    found = {}
    for line in out.splitlines():
        pid, _, path = line.strip().partition("|")
        if pid.isdigit() and path:
            found[int(pid)] = path
    return found


def archicad_pids(exe: str) -> set[int]:
    """The processes of this Archicad itself; not its crash reporter (GSReport) or other helpers in its folder."""
    target = str(Path(exe)).lower()
    return {pid for pid, path in processes().items() if path.lower() == target}


RECOVERY_SECONDS = 120  # an Archicad writes its AutoSave folder's marker this soon after its start


def autosave_in_use(folder: Path) -> bool:
    """A running Archicad keeps @Lock.T in its AutoSave folder open and shares it with nobody (seen on Windows);
    after a crash the file is free. Where it can be opened anyway, the folder counts as left behind."""
    try:
        with open(folder / "@Lock.T", "rb"):
            return False
    except PermissionError:
        return True
    except OSError:
        return False


def autosave_of(folder: Path, starts: list[float]) -> bool:
    """Whether an Archicad started at one of these times wrote this AutoSave folder: its marker is as old."""
    marker = folder / "Archicad.TMP"
    written = (marker if marker.exists() else folder).stat().st_mtime
    return any(0 <= written - start <= RECOVERY_SECONDS for start in starts)


def autosave_folders(ac: dict) -> list[Path]:
    """This Archicad version's AutoSave folders that hold files: unsaved work from a crash, or from an
    Archicad closed by force. Archicad empties its own on a normal quit, also after "Don't Save". Started
    with a template, as the runner starts it, such an Archicad first asks whether to open the recovered
    project, and declining deletes it for good. The folders are AutoSave-<version>, -1, -2 ... (one per
    open Archicad) in the user's Graphisoft folder unless Options > Work Environment > Data Safety moved
    them: then "autoSaveFolder" in the Archicad's configuration names where. Archicad 30 on Windows names
    them AutoSave-Archicad-<version>, -1, -2 ... instead (#3850), so both forms count. The languages of a
    version share these folders, so one that a running Archicad uses is left out: an open Archicad 30 GER
    has not crashed, and does not keep Archicad 30 INT from being tested."""
    version = re.escape(str(ac["version"]))
    named = re.compile(rf"autosave-(archicad-)?{version}(-\d+)?", re.IGNORECASE)
    places = ac.get("autoSaveFolder") or [str(Path.home() / "Graphisoft")]
    found: list[Path] = []
    for place in [places] if isinstance(places, str) else places:
        place = Path(place).expanduser()
        try:
            candidates = [place] if named.fullmatch(place.name) else sorted(place.iterdir()) if place.is_dir() else []
            found += [c for c in candidates if c.is_dir() and named.fullmatch(c.name)
                      and any(f.is_file() for f in c.rglob("*")) and not autosave_in_use(c)]
        except OSError:
            continue
    return found


def autosave_note(ac: dict, folders: list[Path]) -> str:
    """Why this Archicad is not started, and what the tester does about it."""
    v = ac["version"]
    return (f"Archicad {v} {AUTOSAVE_NOTE} ({', '.join(map(str, folders))}), so the runner does not start it: "
            f"Archicad would first ask whether to open the recovered project, and declining deletes it for good. "
            f"Start Archicad {v} yourself, open the recovered project and save it (or close it without saving if "
            f"you don't need it). Archicad {v} is tested again once that folder is empty.")


def archicad_running(exe: str) -> bool:
    """True while this Archicad runs; the add-on may only change while it does not."""
    return bool(archicad_pids(exe))


def crash_reporters(exe: str) -> set[int]:
    """The open crash reporters of this Archicad: GSReport.exe next to Archicad.exe; on macOS
    GSReport.app inside the Archicad .app's MacOS folder."""
    folder = str(Path(exe).parent).lower()
    return {pid for pid, path in processes().items()
            if Path(path).name.lower() in ("gsreport.exe", "gsreport") and path.lower().startswith(folder)}


def crash_reporter_running(exe: str, before: set[int] = frozenset()) -> bool:
    """A crash reporter opened since 'before' was taken. One still open from an earlier crash, that
    nobody closed, is not a crash of this run."""
    return bool(crash_reporters(exe) - before)


def ports_of(exe: str) -> set[int]:
    """The TCP ports this Archicad's own process listens on (from netstat; lsof on macOS)."""
    pids = archicad_pids(exe)
    if MACOS:
        return host.listening_ports(pids)
    # Console programs write in the OEM code page ("netstat" localizes its column names, e.g. "État"),
    # which the default ANSI decoding fails on.
    out = subprocess.run(["netstat", "-ano", "-p", "TCP"], capture_output=True, text=True, encoding="oem",
                         errors="replace", timeout=60, creationflags=NO_WINDOW).stdout
    return listening_ports(out, pids)


def listening_ports(netstat: str, pids: set[int]) -> set[int]:
    """The ports these processes listen on, from 'netstat -ano'. The state column is localized
    ("LISTENING", "ABHÖREN", ...); a listening socket is the one without a foreign address."""
    ports = set()
    for line in netstat.splitlines():
        parts = line.split()
        if (len(parts) >= 5 and parts[2] in ("0.0.0.0:0", "[::]:0") and parts[-1].isdigit()
                and int(parts[-1]) in pids):
            port = parts[1].rsplit(":", 1)[-1]
            if port.isdigit():
                ports.add(int(port))
    return ports


def wait_for(predicate: Callable[[], bool], timeout: float, step: float = 2.0,
             control: Control = NO_CONTROL) -> bool:
    """Polls until predicate() is true or the time is up; Stop now ends the wait at once (Stopped)."""
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        control.check()
        if predicate():
            return True
        for _ in range(max(1, round(step / 0.5))):  # in half seconds, so Stop now is seen at once
            if control.abort.is_set():
                break
            time.sleep(step / max(1, round(step / 0.5)))
    control.check()
    return predicate()


def kill_process(pid: int) -> None:
    """Closes a process by force (Stop now, when Archicad does not quit when asked)."""
    if MACOS:
        try:
            os.kill(pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
    else:
        subprocess.run(["taskkill", "/PID", str(pid), "/T", "/F"], capture_output=True, timeout=60,
                       creationflags=NO_WINDOW)


class Installation:
    """Loads a build into one Archicad and puts the tester's own Tapir back afterwards.

    Without 'addonFile' in the configuration (what 'setup' writes) the runner changes Archicad's
    add-on list: the build is added, every other Tapir is left out, and the list is written back
    exactly as it was afterwards, so no file of the tester's own installation is touched and no
    administrator rights are needed. With 'addonFile' it swaps that file, as the first version did."""

    def __init__(self, ac: dict, addon_list: runner_windows.AddOnList | runner_macos.AddOnList | None = None):
        self.ac = ac
        self.addon = Path(ac["addonFile"]) if ac.get("addonFile") else None
        self.keep = host.kept_original(self.addon, ac_id(ac)) if self.addon else None
        self.addon_list = addon_list if addon_list or self.addon else host.addon_list(ac)
        self.before: set[int] = set()  # Archicads running before the test started its own
        self.no_autosave = False  # install found no AutoSave folder left behind
        self.launched: list[float] = []  # when the test's Archicads were started: tells their AutoSave folders

    def install(self, build: Path) -> None:
        if archicad_running(self.ac["archicadExe"]):
            raise RuntimeError(f"Archicad {self.ac['version']} is running; not touching the add-on")
        waiting = autosave_folders(self.ac)
        if waiting:
            raise RuntimeError(autosave_note(self.ac, waiting))
        self.no_autosave = True
        if self.addon is None:
            self.addon_list.install(host.stage_build(build, str(self.ac["version"])))
            return
        try:
            if not self.keep.exists():
                copy_addon(self.addon, self.keep)
            copy_addon(build, self.addon)
        except PermissionError as exc:
            raise RuntimeError(f"cannot replace {self.addon} ({exc.strerror}): the Add-Ons folder of Archicad "
                               f"{self.ac['version']} " + ("is not writable for your user" if MACOS else
                                                           "needs administrator rights; run the runner as administrator")) from exc

    def pending(self) -> bool:
        """A test build is still in place (a test did not finish)."""
        return self.addon_list.backup_file.exists() if self.addon is None else self.keep.exists()

    def own_addons(self) -> list[Path]:
        """The tester's own Tapir: the 'addonFile' (its kept copy while a test build takes its place), or
        the Tapirs in the add-on list. None known while a test build is in the list: the list is changed."""
        if self.addon is not None:
            return [self.keep if self.keep.exists() else self.addon]
        if self.pending():
            return []
        try:
            return self.addon_list.tapirs()
        except RuntimeError:  # an Archicad never started: no Add-On Manager settings yet
            return []

    def own_version(self) -> str | None:
        return ", ".join(sorted({v for v in map(addon_version, self.own_addons()) if v})) or None

    def in_place(self) -> dict:
        """Which Tapir this Archicad loads now, for the window: {"ac", "own", "test"}; "test" is the
        version of a test build still in place (a test is running, or did not finish), "own" the
        tester's, None when unknown."""
        test = None
        if self.pending():
            loaded = [self.addon] if self.addon is not None else self.addon_list.tapirs()
            test = ", ".join(sorted({v or "?" for v in map(addon_version, loaded)})) or "?"
        return {"ac": ac_id(self.ac), "own": self.own_version(), "test": test}

    def put_away_autosave(self) -> list[Path]:
        """Moves the AutoSave folders the test's own Archicad left (closed by force, or crashed) to the
        runner's folder, so the next start is not asked to recover the test's empty project. Only after a
        test whose install found none, only while this Archicad does not run, and only a folder whose marker was
        written just after the test started it: the same version in another language, opened and crashed
        during the test, writes beside it. Moved, not deleted; the last five are kept."""
        if not getattr(self, "no_autosave", False) or archicad_running(self.ac["archicadExe"]):
            return []
        keep = host.state_dir() / "autosave-of-tests"
        moved = []
        for folder in autosave_folders(self.ac):
            dest = keep / f"{time.strftime('%Y%m%d-%H%M%S')}-{folder.name}"
            try:
                if not autosave_of(folder, self.launched):
                    continue
                keep.mkdir(parents=True, exist_ok=True)
                shutil.move(str(folder), str(dest))
            except OSError:
                continue
            moved.append(dest)
        for old in sorted(keep.iterdir())[:-5] if moved else []:
            shutil.rmtree(old, ignore_errors=True)
        return moved

    def restore(self) -> None:
        if not self.pending():
            return
        if archicad_running(self.ac["archicadExe"]):
            raise RuntimeError(f"Archicad {self.ac['version']} still running; original add-on not restored")
        if self.addon is None:
            self.addon_list.restore()
        else:
            copy_addon(self.keep, self.addon)
            remove_addon(self.keep)

    # Which Archicad is the test's: every one of this version, as none ran before the test. An Archicad beside
    # others (runner_parallel.OwnArchicad) answers these for its own process only.

    def pids(self) -> set[int]:
        return archicad_pids(self.ac["archicadExe"])

    def port(self) -> int | None:
        return find_port(str(self.ac["version"]), [self.ac["port"]] if self.ac.get("port") else PORTS,
                         self.ac["archicadExe"])

    def without_tapir(self) -> tuple[int, str] | None:
        return without_tapir(str(self.ac["version"]), [self.ac["port"]] if self.ac.get("port") else PORTS,
                             self.ac["archicadExe"])

    def waiting_autosave(self) -> list[Path]:
        return autosave_folders(self.ac)

    def launch(self) -> None:
        exe = self.ac["archicadExe"]
        if MACOS:
            host.launch(exe, self.ac["blankTemplate"])
        elif self.hidden():
            runner_windows.start_hidden([exe, self.ac["blankTemplate"]])
        else:
            subprocess.Popen([exe, self.ac["blankTemplate"]])

    def hidden(self) -> bool:
        return os.name == "nt" and bool(self.ac.get("hidden"))

    def where(self) -> str:
        """Where to answer a dialog: the runner's desktop is never shown on its own."""
        return HIDDEN_HINT if self.hidden() else ""

    def start(self, control: Control = NO_CONTROL, close_dialogs: bool = False) -> Tapir:
        """close_dialogs: for a test, never for a try by hand, where the tester answers them."""
        self.before = archicad_pids(self.ac["archicadExe"])
        self.launched.append(time.time())
        self.launch()
        found: dict = {}

        def ready() -> bool:
            port = self.port()
            if port and Tapir(port).alive():
                found["port"] = port
                return True
            # Archicad answers but Tapir does not: the build is not loaded, and will not be, as add-ons
            # load before Archicad answers. A minute of it (12 polls) is enough, not the whole startTimeout.
            bare = self.without_tapir()
            found["bare"] = found.get("bare", 0) + 1 if bare else 0
            found["said"] = bare
            if found["bare"] >= BARE_POLLS:
                return True
            pids = self.pids()
            if MACOS:
                host.activate(pids)
            # A modal dialog seen in three polls in a row (10 s and more, not a window that comes and goes
            # during the start) is waiting for a human. A normal start shows none: its splash and palettes
            # are other window classes.
            shown = host.dialogs(pids)
            found["dialog"] = found.get("dialog", 0) + 1 if shown else 0
            found["title"] = shown[0] if shown else ""
            return found["dialog"] >= 3
        if not wait_for(ready, self.ac.get("startTimeout", 300), 5, control) and found.get("said"):
            found["bare"] = BARE_POLLS  # timed out while it answered without Tapir: say that, not "a dialog"
        if found.get("bare", 0) >= BARE_POLLS:
            port, said = found["said"]
            raise RuntimeError(self.give_up(
                f"answers on port {port}, but Tapir does not (Archicad said: {said}): the test build did not "
                f"load. In that Archicad, Options > Add-On Manager shows whether TapirAddOn is listed and loaded; "
                f"with your Tapir in Archicad's Add-Ons folder, see #1150 (set \"addonFile\", run as administrator)",
                dialog=False))
        if "port" not in found and not found.get("dialog", 0) >= 3:
            raise RuntimeError(self.give_up(f"did not answer at all within {self.ac.get('startTimeout', 300)} s"))
        if "port" not in found:
            raise RuntimeError(self.give_up("showed a dialog instead of answering with Tapir loaded"))
        tapir = Tapir(found["port"])
        # First of all: a note Archicad shows a few seconds after it opened the template would hold up
        # every later command (see close_dialogs_by_themselves).
        if close_dialogs:
            close_dialogs_by_themselves(tapir)
        running = archicad_version(tapir)
        if running != str(self.ac["version"]):
            raise RuntimeError(f"port {found['port']} answers as Archicad {running}, not {self.ac['version']}; "
                               "ports follow the start order - start only one Archicad while the runner works")
        return tapir

    def give_up(self, why: str, dialog: bool = True) -> str:
        """Archicad did not start as a test needs: what its dialog says (read before), then the Archicad this
        test started is closed by force, so its empty project is lost and nothing else; the add-on is put back
        after it (run_installed). A tester could not answer a dialog on the runner's hidden desktop anyway, and
        a start is never left stuck. Returns the message, which names the template that was opened."""
        said = self.shown()
        for pid in self.started():
            kill_process(pid)
        closed = wait_for(lambda: not self.started(), 30, 1)
        template = self.ac.get("blankTemplate") or "(none)"
        text = (f"Archicad {self.ac['version']} {why}{said}. It was started with the template {template}. ")
        if dialog or said:
            text += "If it says some add-ons could not be loaded, see #1150 (set \"addonFile\"). "  # in any language
            text += ("If it offers to open a project recovered after a crash, open it and save it, as declining "
                     "deletes it for good; then set \"autoSaveFolder\" to the folder that holds the AutoSave "
                     "folders (AutoSave-<version> or AutoSave-Archicad-<version>) named in Options > "
                     "Work Environment > Data Safety, so the runner sees such work before it starts Archicad. ")
        if not closed:
            return text + f"The runner could not close it: close it yourself, then {RESTORE_HINT}."
        text += "The runner closed it and puts your own Tapir back."
        if dialog or said:
            text += (f" To see the dialog yourself, start Archicad {self.ac['version']} by double-clicking that template; "
                     "if it is the wrong file, change \"blankTemplate\" in the runner's configuration (Settings shows the one it uses).")
        return text

    def shown(self) -> str:
        """What the dialogs of the Archicad this test started say, for the report; "" when it shows none."""
        try:
            said = host.dialogs(self.started(), text=True)
        except (OSError, AttributeError):  # AttributeError: no ctypes.windll off Windows
            return ""
        return "; Archicad shows " + "; ".join(f"'{d}'" for d in said) if said else ""

    def quit(self, tapir: Tapir, control: Control = NO_CONTROL) -> str | None:
        """Asks the Archicad this test started to quit and waits; an Archicad the tester runs
        besides it is never waited for. One that shows a dialog, or has not quit after
        'quitTimeout', is closed by force (its untitled project is never saved): what the dialog
        said is returned for the report, so nobody has to answer it on the runner's desktop.
        Returns None when Archicad quit."""
        shown = self.shown()
        if not shown:
            try:
                tapir("QuitArchicad", {}, 30)
            except TapirError:
                pass
            if wait_for(lambda: not self.started(), self.ac.get("quitTimeout", 180), 5, control):
                return None
            shown = self.shown()
        for pid in self.started():
            kill_process(pid)
        if not wait_for(lambda: not self.started(), 30, 1, control):
            raise RuntimeError(f"Archicad {self.ac['version']} did not quit{shown}; close it by hand, then "
                               f"{RESTORE_HINT}." + self.where())
        return f"Archicad {self.ac['version']} did not quit{shown}; the runner closed it by force"


    def started(self) -> set[int]:
        """The Archicad processes this test started: never the ones that ran before it."""
        return archicad_pids(self.ac["archicadExe"]) - self.before

    def close_now(self, tapir: Tapir | None) -> str:
        """After Stop now: asks the Archicad this test started to quit, and closes it by force when it
        has not quit after a minute (or does not answer yet, while it starts). Returns how it closed."""
        if not self.started():
            return "Archicad was not running"
        if tapir is not None:
            try:
                tapir("QuitArchicad", {}, 30)
            except TapirError:
                pass
            if wait_for(lambda: not self.started(), self.ac.get("stopQuitTimeout", 60), 2):
                return "Archicad quit"
        for pid in self.started():
            kill_process(pid)
        wait_for(lambda: not self.started(), 30, 1)
        return "Archicad was closed by force"


def addon_version(addon: Path | None) -> str | None:
    """The Tapir version an add-on file carries; None when it carries none (older builds) or cannot be read."""
    if addon is None or not addon.exists():
        return None
    try:
        return host.addon_version(addon)
    except (OSError, ValueError, AttributeError):  # AttributeError: no ctypes.WinDLL off Windows
        return None


def copy_addon(source: Path, target: Path) -> None:
    """Replaces target with a copy of the add-on: an .apx file, or a .bundle folder (macOS)."""
    if source.is_dir():
        target.parent.mkdir(parents=True, exist_ok=True)
        if not os.access(target.parent, os.W_OK):
            raise PermissionError(13, "Permission denied", str(target.parent))
        host.copy_bundle(source, target)
    else:
        shutil.copy2(source, target)


def remove_addon(path: Path) -> None:
    if path.is_dir():
        shutil.rmtree(path)
    else:
        path.unlink()


def restore_all(cfg: dict, log: Callable[[str], None] = print) -> int:
    """Puts back an add-on a previous test left in place (a crash, a power cut, a dialog); returns how many."""
    restored = 0
    for ac in cfg["archicads"]:
        install = Installation(ac)
        if install.pending():
            if archicad_running(ac["archicadExe"]):
                log(f"AC{ac_id(ac)}: a test build is still loaded; close Archicad {ac_id(ac)} to get your add-on back")
            else:
                install.restore()
                restored += 1
                log(f"AC{ac_id(ac)}: your add-on is back")
    return restored


RESTARTS = 3  # how often one test starts Archicad again after it stopped in a check (run_installed)
NOT_RUN = "not run"  # a row (ok None) of a check file left untested after Archicad stopped too often


def not_run(paths: list[Path], why: str) -> list[dict]:
    """A row for each check file that did not run, so a combined build passes no member whose checks are
    among them (bundle_results)."""
    rows = []
    for path in paths:
        try:
            name = json.loads(path.read_text(encoding="utf-8")).get("title", path.stem)
        except (OSError, ValueError, AttributeError):
            name = path.stem
        rows.append({"check": name, "step": "-", "what": NOT_RUN, "ok": None, "file": path.name,
                     "detail": f"not run: {why}"})
    return rows


def again(install: "Installation", tapir: "Tapir | None", control: Control) -> str:
    """Closes the Archicad a test started after it stopped answering (a dialog, or hung), and puts away what
    a crash left, so it can be started again: "" when it can, else why not."""
    if install.started():
        install.close_now(tapir)
        if install.started():
            return f"Archicad {install.ac['version']} did not close"
    control.check()
    install.put_away_autosave()
    if install.waiting_autosave():
        return autosave_note(install.ac, install.waiting_autosave())
    return ""


def run_installed(ac: dict, build: Path, checks: list[Path], control: Control = NO_CONTROL,
                  done: Callable[[list[dict], str, str], None] | None = None) -> tuple[list[dict], str, str]:
    """The whole session of one build in one Archicad (_run_installed). Tests beside this one go on meanwhile, but
    for the moments its results are posted (done)."""
    def one_at_a_time(rows: list[dict], version: str, label: str) -> None:
        with control.posting():
            done(rows, version, label)

    with control.testing():
        control.needs_fresh(checks)
        rows, version, label = _run_installed(ac, build, checks, control, None if done is None else one_at_a_time)
        if not control.swapped or not any(row["ok"] is False for row in rows):
            return rows, version, label
        # A failure in an Archicad that other tests ran in before may be theirs: Archicad keeps more than its project
        # (a font name an earlier check had used was "found"). A fresh start decides, for the checks that failed or
        # did not run, or for all of them when a failure belongs to no check.
        doubtful = {row.get("file") for row in rows if row["ok"] is False or row["what"] == NOT_RUN}
        again_ = checks if None in doubtful else [path for path in checks if path.name in doubtful]
        with control.second_look():
            fresh, version, label = _run_installed(ac, build, again_, control)
        names = {path.name for path in again_}
        return [row for row in rows if row.get("file") not in names and None not in doubtful] + fresh, version, label


def _run_installed(ac: dict, build: Path, checks: list[Path], control: Control = NO_CONTROL,
                   done: Callable[[list[dict], str, str], None] | None = None) -> tuple[list[dict], str, str]:
    """Load, start, check, quit, restore; returns the rows, the Tapir version and the Archicad label
    ("28 GER"). A crash, or an Archicad that does not quit, becomes a failed row of the report (a
    crash is a result too); only a failure to start or to restore raises. Stop now (Stopped) closes
    the Archicad the test started, by force if it does not quit, puts the add-on back and raises.
    When Archicad stops in a check (a crash, or no answer), that check gets the failed rows and Archicad
    is started again for the checks after it, at most RESTARTS times (see not_run); so it is when a check
    closed the project and no new one opened (ProjectGone), without a failed row. done: see run_checks; it
    gets the rows of the whole test so far, the Tapir version and the Archicad label."""
    install = control.installation(ac)
    reporters = control.crash_reporters(ac)  # open from earlier crashes; only new ones belong to this run
    control.check()
    own = install.own_version()
    control.report(phase="installing")
    install.install(build)
    control.report(tapir={"ac": ac_id(ac), "own": own, "test": addon_version(build) or "?"})
    tapir: Tapir | None = None
    try:
        control.report(phase="starting")
        tapir = install.start(control, close_dialogs=True)
        label = archicad_label(tapir)
        with control.posting():  # one test at a time writes the runner's own files
            remember_language(label)
        rows: list[dict] = []
        version = "?"
        remaining, restarts = list(checks), 0
        while True:
            stopped_in = None  # the check file Archicad stopped answering in: a crash belongs to it too
            try:
                part, version = run_checks(tapir, remaining, control, close_dialogs=True, runner_started=True,
                                           done=None if done is None else lambda part, v: done(rows + part, v, label))
                rows += part
            except ProjectGone as exc:
                # Not a failure of Archicad: the check's own rows and its note say what happened.
                rows += list(exc.rows)
                version, stopped_in = exc.version, exc.file
            except TapirError as exc:
                # An Archicad that stops answering mid-run is most often showing a dialog.
                rows += list(getattr(exc, "rows", []))
                version = getattr(exc, "version", version)
                stopped_in = getattr(exc, "file", None)
                rows.append({"check": "Archicad", "step": "-", "what": "connection", "ok": False, "file": stopped_in,
                             "detail": str(exc) + (install.shown() or "; Archicad may be showing a dialog")})
            running = control.running(install, ac)
            if not running:
                rows.append({"check": "Archicad", "step": "-", "what": "crash", "ok": False, "file": stopped_in,
                             "detail": "Archicad closed during the checks" + (" (crash report open)" if control.crashed(ac, reporters) else "")})
            names = [path.name for path in remaining]
            rest = remaining[names.index(stopped_in) + 1:] if stopped_in in names else []
            if not rest:
                break
            # The checks after the one it stopped in run in an Archicad started again: one check that crashes
            # Archicad (#3833) no longer leaves every check after it untested, in a combined build every member.
            if restarts >= RESTARTS:
                why = f"Archicad stopped {restarts + 1} times in this test"
            else:
                why = again(install, tapir, control)
                if not why:
                    control.report(phase="starting")
                    try:
                        tapir = install.start(control, close_dialogs=True)
                    except (RuntimeError, TapirError) as exc:
                        install.close_now(None)
                        why = f"Archicad did not start again: {exc}"
                    else:
                        restarts += 1
                        reporters = control.crash_reporters(ac)  # the report of the crash above is not one of the next
                        remaining = rest
                        continue
            rows += not_run(rest, why)
            running = control.running(install, ac)
            break
        if running:
            try:
                control.report(phase="quitting")
                forced = install.quit(tapir, control)
                if forced:  # a failed result, not an error: what Archicad showed is the finding; of the check it
                    # stopped answering in, when it did
                    rows.append({"check": "Archicad", "step": "-", "what": "quit", "ok": False, "detail": forced,
                                 "file": stopped_in})
                elif control.crashed(ac, reporters):  # reported, not scored: some setups crash on every quit
                    rows.append({"check": "Archicad", "step": "-", "what": "quit", "ok": None,
                                 "detail": "warning: Archicad crashed while quitting (crash report open)"})
            except Stopped:
                raise  # Stop now while Archicad quits: closed by force below, not a failed quit
            except RuntimeError as exc:
                rows.append({"check": "Archicad", "step": "-", "what": "quit", "ok": False, "detail": str(exc)})
                raise RuntimeError(report(rows, label, version, "local")) from exc
        return rows, version, label
    except Stopped:
        control.report(phase="closing")
        how = install.close_now(tapir)
        raise Stopped(f"stopped by you; {how}") from None
    finally:
        if not control.running(install, ac):  # otherwise the test build stays until Archicad is closed and 'restore' runs
            control.report(phase="restoring")
            install.restore()
            install.put_away_autosave()
            control.report(tapir={"ac": ac_id(ac), "own": own, "test": None})


# --- GitHub ----------------------------------------------------------------------------------

# --- is this runner up to date? ------------------------------------------------------------------
# Testers download the runner once (the website's TapirTestRunner.zip, or a ZIP of the repository).
# At start and every UPDATE_CHECK_HOURS after it compares its own Python files with main's (by the id
# git gives a file's content, which GitHub's contents listing shows). When they differ it updates
# itself between two tests, never during one: it downloads main's changed files, checks each against
# that id and that a Python file compiles before it writes any (update_runner), and starts again.
# Testers left their window open for days and never saw the old 'Update the runner' button, so their
# results came from runners without the fixes since (#3774: a runner five days old). "autoUpdate":
# false in the configuration keeps the button instead; a git checkout is left to git. A result posted
# by a runner that knows it is behind says so under it (posted_by).

UPDATE_CHECK_HOURS = 3
_outdated: list[list[str]] = []  # the files main has changed, as the last check found them

RUNNER_DIR = Path(__file__).resolve().parent
RUNNER_FOLDER = "tools/community-test-runner"
UPDATE_PAGE = "https://archicad-api.com/test/#download"


def git_blob_sha(data: bytes) -> str:
    """The id git gives a file with this content. In a text file Windows line ends count as \n, as git
    stores them; a binary file (a NUL in its first 8000 bytes, git's own test) is taken as it is, as
    a PNG starts with \r\n and never matched, which stopped every 'Update the runner'."""
    if b"\0" not in data[:8000]:
        data = data.replace(b"\r\n", b"\n")
    return hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


def outdated_runner_files(listing: list[dict], folder: Path = RUNNER_DIR) -> list[str]:
    """The runner's Python files that main has with other content, or that this folder lacks.
    listing: GitHub's contents listing of the runner's folder on main."""
    changed = []
    for entry in listing:
        name = entry.get("name", "")
        if entry.get("type") != "file" or not name.endswith(".py"):
            continue
        local = folder / name
        if not local.is_file() or git_blob_sha(local.read_bytes()) != entry.get("sha"):
            changed.append(name)
    return sorted(changed)


def runner_update_notice(cfg: dict, folder: Path = RUNNER_DIR) -> str | None:
    """One sentence for the tester when main has a newer runner; None when it is the same, when this
    is a git checkout (a developer's, where git shows what changed) or when GitHub cannot be asked."""
    if (folder.parents[1] / ".git").exists():
        return None
    try:
        listing = GitHub(cfg.get("repo", DEFAULTS["repo"]), get_token(cfg) or "")._request(f"contents/{RUNNER_FOLDER}?ref=main")
    except (OSError, ValueError, RuntimeError):  # offline, a refused request, an unreadable answer: no news
        return None
    if not isinstance(listing, list):
        return None
    changed = outdated_runner_files(listing, folder)
    _outdated.append(changed)
    del _outdated[:-1]
    if not changed:
        return None
    return ("A newer version of this test runner is on GitHub (" + ", ".join(changed) + " changed). "
            f"Download it again and extract it over this folder: {UPDATE_PAGE}")


def update_runner(cfg: dict, folder: Path = RUNNER_DIR) -> list[str]:
    """Replaces this folder's files that main has with other content by main's, when the tester asks
    (the window's Update button). Every file is checked against the id GitHub lists for it before
    anything is written, so a broken download changes nothing; a git checkout is left to git.
    Returns the names written."""
    if (folder.parents[1] / ".git").exists():
        raise RuntimeError("this runner is a git checkout: update it with 'git pull'")
    gh = GitHub(cfg.get("repo", DEFAULTS["repo"]), get_token(cfg) or "")
    listing = gh._request(f"contents/{RUNNER_FOLDER}?ref=main")
    fetched: dict[str, bytes] = {}
    for entry in listing:
        name, local = entry.get("name", ""), folder / entry.get("name", "")
        if entry.get("type") != "file" or (local.is_file() and git_blob_sha(local.read_bytes()) == entry.get("sha")):
            continue
        data = gh._request(entry["download_url"], raw=True)
        if git_blob_sha(data) != entry.get("sha"):
            raise RuntimeError(f"{name} did not arrive intact; nothing was changed, try again later")
        if name.endswith(".py"):  # a runner that cannot start again would test nothing until a person comes
            try:
                compile(data, name, "exec")
            except (SyntaxError, ValueError) as exc:
                raise RuntimeError(f"main's {name} does not compile ({exc}); nothing was changed") from exc
        fetched[name] = data
    if not fetched:
        return []
    last = gh._request(f"commits?path={RUNNER_FOLDER}&sha=main&per_page=1")
    for name, data in fetched.items():
        part = folder / (name + ".download")
        part.write_bytes(data)
        os.replace(part, folder / name)
    if last:  # the runner names its version under every result it posts
        (folder / VERSION_FILE.name).write_text(f"{last[0]['commit']['committer']['date'][:10]} ({last[0]['sha'][:7]})\n",
                                                encoding="utf-8")
    _outdated[:] = [[]]
    return sorted(fetched)


SKILL_PATH = "claude-skill/tapir-pr-test/SKILL.md"  # in the runner's folder; setup copies it to INSTALLED_SKILL
INSTALLED_SKILL = Path.home() / ".claude" / "skills" / "tapir-pr-test" / "SKILL.md"


def refresh_skill(cfg: dict, folder: Path = RUNNER_DIR, installed: Path | None = None) -> bool:
    """Puts main's Claude Code skill over the copies that are there: the runner folder's and the one setup
    copied to ~/.claude/skills, which update_runner (this folder's own files only) never reached, so an
    assistant kept following the rules of the day setup ran. Only copies that exist are written,
    only when autoUpdate is on, and only main's file as GitHub's id for it says. Returns whether one changed;
    a refused request, a broken download or an answer it does not expect changes nothing."""
    if not auto_update_on(cfg, folder):
        return False
    targets = [p for p in (folder / SKILL_PATH, installed or INSTALLED_SKILL) if p.is_file()]
    if not targets:
        return False
    gh = GitHub(cfg.get("repo", DEFAULTS["repo"]), get_token(cfg) or "")
    try:
        entry = gh._request(f"contents/{RUNNER_FOLDER}/{SKILL_PATH}?ref=main")
        sha = entry.get("sha") if isinstance(entry, dict) else None
        stale = [p for p in targets if sha and git_blob_sha(p.read_bytes()) != sha]
        if not stale:
            return False
        data = gh._request(entry["download_url"], raw=True)
    except (OSError, ValueError, RuntimeError, KeyError):
        return False
    if git_blob_sha(data) != sha:
        return False
    for path in stale:
        part = path.with_name(path.name + ".download")
        part.write_bytes(data)
        os.replace(part, path)
    return True


def auto_update_on(cfg: dict, folder: Path = RUNNER_DIR) -> bool:
    """Whether this runner updates itself: on unless the configuration says "autoUpdate": false, and
    never in a git checkout (a developer's, which git updates)."""
    return cfg.get("autoUpdate", DEFAULTS["autoUpdate"]) is not False and not (folder.parents[1] / ".git").exists()


def restart_command(argv: list[str]) -> list[str]:
    """The command that starts this runner again with the same arguments."""
    return [sys.executable, str(Path(__file__).resolve()), *argv]


def update_and_restart(cfg: dict, argv: list[str], log: Callable[[str], None] = print,
                       folder: Path = RUNNER_DIR) -> None:
    """Between two passes of poll: when main has a newer runner and autoUpdate is on, updates this one
    and hands over to a new runner with the same arguments: on macOS it becomes it (exec), so updates
    never pile up processes; on Windows, where exec starts a new process and a scheduled task would see
    this one end, it waits for it and ends with its exit code. Says why it stays when it cannot update.
    The Claude Code skill is refreshed first (refresh_skill): it is no code of the runner, so no restart."""
    if not auto_update_on(cfg, folder):
        return
    if refresh_skill(cfg, folder):
        log("updated the Claude Code skill (tapir-pr-test) to main's")
    if not runner_update_notice(cfg, folder):
        return
    try:
        names = update_runner(cfg, folder)
    except (OSError, ValueError, RuntimeError) as exc:
        log(f"could not update the runner, testing on with this one: {exc}")
        return
    if not names:
        return
    log("updated the runner (" + ", ".join(names) + "); starting it again")
    command = restart_command(argv)
    # In the folder it was started in, so a relative --config still points at the same file.
    if MACOS:
        os.execv(command[0], command)  # does not return
    else:
        sys.exit(subprocess.call(command))


# --- the build of a pull request -----------------------------------------------------------------

BUILD_CHECK = "Archicad Add-On Build Check"  # the workflow's name, as its runs carry it
BUILD_WORKFLOW = "archicad_addon_build_check.yml"
RELATED_ARTIFACT = "Tapir related checks"  # the build check's list of the checks a change reaches (related_checks)
DEVKIT_BRANCH = "claude/devkit-"  # archicad_devkit_update.yml's pull requests: a new Archicad version
CHECK_NAME = re.compile(r"[\w.-]+\.json")
BLOCKER_LABEL = "test-blocker"    # an issue a failed test waits for (claude_pr_review.yml)
MAIN_BUILD_EVENTS = ("push", "workflow_dispatch")  # the events whose runs on main build main itself (main_build)
BASELINE_LABEL = "test-baseline"  # the issue that holds the results of main itself (test_baseline)


def build_state_of(latest: dict | None, versions: list[str]) -> str:
    """What the window says about a commit's add-on build, from its newest build check run and the
    Archicad versions a successful run built: built, building, waiting (a maintainer has to approve a
    first-time contributor's run), failed, or none (no run, or one that built no add-on)."""
    if versions:
        return "built"
    if latest is None:
        return "none"
    if latest.get("conclusion") == "action_required" or latest.get("status") in ("action_required", "waiting"):
        return "waiting"
    if latest.get("status") != "completed":
        return "building"
    return "none" if latest.get("conclusion") in ("success", "skipped") else "failed"


def request_build(cfg: dict, number: int) -> str:
    """Asks GitHub to build this pull request's commit (the window's 'Ask for a build'): runs a failed
    build again, or starts one on a branch of this repository. One sentence on what happened; GitHub
    lets a token do this only with the repository's Actions write permission, which testers usually lack."""
    gh = GitHub(cfg["repo"], get_token(cfg) or "")
    pull = gh.pull(number)
    state = gh.build_state(pull["head"]["sha"])
    if state["state"] == "built":
        return f"#{number} is already built (AC{','.join(state['versions'])})"
    if state["state"] == "building":
        return f"#{number} is being built; the Builds column shows it when it is done"
    if state["state"] == "waiting":
        return f"the build of #{number} waits for a maintainer to approve it (a first-time contributor's pull request)"
    fork = fork_owner(cfg, pull)
    if state["state"] == "none" and state["run"] is not None:
        # A finished, successful run without an add-on for this system: either its add-on has expired
        # (build again) or the change needed none (the build gate skipped it; a new run would skip too).
        artifacts = gh._request(f"actions/runs/{state['run']}/artifacts")["artifacts"]
        if not any(a["name"].startswith("Tapir Add-On AC") for a in artifacts):  # expired ones count: it did build
            return (f"#{number} needs no add-on build: its build check built none, as its change does not touch "
                    "the add-on, so a new build would build none either")
    if state["state"] == "none" and fork:
        return f"#{number} comes from {fork}'s fork: a push to it or a maintainer starts its build"
    try:
        if state["state"] == "failed":
            gh._request(f"actions/runs/{state['run']}/rerun-failed-jobs", {})
            return f"the failed build of #{number} is running again"
        gh._request(f"actions/workflows/{BUILD_WORKFLOW}/dispatches", {"ref": pull["head"]["ref"]})
        return f"a build of #{number} ({pull['head']['ref']}) has started"
    except urllib.error.HTTPError as exc:
        if exc.code in (403, 404, 422):
            return (f"GitHub did not start a build of #{number} ({exc.code}): your token needs this repository's "
                    "Actions write permission, which testers usually do not have; ask on the pull request")
        raise


# --- what a posted result may hold (#3812) --------------------------------------------------------------
# A result's rows carry what Archicad and Tapir answered on the tester's machine: a temp folder or a special
# folder under the user's profile, and names read back from a template the tester changed. GitHub.comment()
# is the one way out to GitHub, so it takes the profile path out of every body, and refuses a body that holds
# an entry of the tester's own "neverPost" list: the result is then kept in the runner's report and window,
# naming the entry, which is never part of a comment.

class NotPosted(RuntimeError):
    """The runner kept a result to itself: its text holds an entry of the tester's "neverPost"."""

    def __init__(self, number: int, entry: str):
        super().__init__(f"not posted on #{number}: it holds \"{entry}\" of your neverPost list")
        self.number, self.entry = number, entry


def user_name() -> str:
    for key in ("USERNAME", "USER", "LOGNAME"):
        if os.environ.get(key):
            return os.environ[key]
    return Path.home().name


def without_personal_paths(body: str, home: str | None = None, user: str | None = None) -> str:
    """The body with the user's home folder written as ~ and the user name in any other path as <user>, in
    each way a path is written in a result: with / or \\, and with the doubled \\ of a JSON string. The
    first line, which archicad_test_status.yml and auto-merge read, is left as it is."""
    first, sep, rest = body.partition("\n")
    home = str(home if home is not None else Path.home()).rstrip("/\\")
    user = user if user is not None else user_name()
    forms = set()
    if len(home) > 3:  # never a bare drive or /
        for form in (home, home.replace("\\", "/"), home.replace("/", "\\")):
            forms.update({form, form.replace("\\", "\\\\")})
    for form in sorted(forms, key=len, reverse=True):
        rest = re.sub(re.escape(form) + r"(?=[/\\\"'\s`)\],;:]|$)", "~", rest, flags=re.I)
    if len(user) >= 2:
        # Only as a folder of a path (D:\Work\<user>\..., /mnt/<user>/...): a user named "test" or "pass"
        # must not change the words of the report.
        rest = re.sub(r"(?<=[/\\])" + re.escape(user) + r"(?=[/\\\"'\s`)\],;:]|$)", "<user>", rest, flags=re.I)
    return first + sep + rest


def never_post_entry(body: str, entries: list[str] | str | None) -> str | None:
    """The first entry of the tester's "neverPost" list the body holds, case-insensitively: each entry a
    regular expression, or its plain text when it is not a valid one."""
    for entry in [entries] if isinstance(entries, str) else entries or []:
        if not isinstance(entry, str) or not entry.strip():
            continue
        try:
            pattern = re.compile(entry, re.I)
        except re.error:
            pattern = re.compile(re.escape(entry), re.I)
        if pattern.search(body):
            return entry
    return None


ARCHIVE_FROM = 60  # missing check files from which one download of the whole commit is faster than one each
CHECKS_KEPT_DAYS = 30


def kept_check(blob: str) -> bytes | None:
    """The check file with this git id, when a test before fetched it; one that was changed since is not used."""
    path = host.state_dir() / "check-files" / blob
    try:
        data = path.read_bytes()
        if git_blob_sha(data) != blob:
            return None
        os.utime(path)  # still in use: see keep_checks
        return data
    except OSError:
        return None


def keep_checks(files: dict[str, bytes]) -> None:
    """Keeps these check files (git's id -> content) for later tests, and deletes those not used for long."""
    folder = host.state_dir() / "check-files"
    try:
        folder.mkdir(parents=True, exist_ok=True)
        for blob, data in files.items():
            if re.fullmatch(r"[0-9a-f]{40,64}", blob):
                (folder / blob).write_bytes(data)
        for path in folder.iterdir():
            if time.time() - path.stat().st_mtime > CHECKS_KEPT_DAYS * 86400:
                path.unlink()
    except OSError:
        pass  # fetched again next time


class GitHub:
    def __init__(self, repo: str, token: str, never_post: list[str] | None = None):
        self.repo, self.token, self.never_post = repo, token, never_post or []
        self.ahead: dict[int, Future] = {}  # builds fetched before their test asks for them (runner_ahead)

    class _NoRedirect(urllib.request.HTTPRedirectHandler):
        def redirect_request(self, *args, **kwargs):
            return None

    def _request(self, url: str, data: dict | None = None, raw: bool = False) -> Any:
        if not url.startswith("http"):
            url = f"https://api.github.com/repos/{self.repo}/{url}"
        headers = {"Accept": "application/vnd.github+json", "User-Agent": "tapir-community-test-runner"}
        if self.token:
            headers["Authorization"] = f"Bearer {self.token}"
        request = urllib.request.Request(url, data=None if data is None else json.dumps(data).encode("utf-8"),
                                         method="GET" if data is None else "POST", headers=headers)
        try:
            with urllib.request.build_opener(self._NoRedirect).open(request, timeout=120) as response:
                payload = response.read()
        except urllib.error.HTTPError as exc:
            if exc.code in (403, 429) and exc.headers.get("X-RateLimit-Remaining") == "0":
                reset = time.strftime("%H:%M", time.localtime(int(exc.headers.get("X-RateLimit-Reset", "0"))))
                raise RuntimeError(f"GitHub's request limit is used up until {reset}"
                                   + ("" if self.token else "; without a token it is 60 an hour, run 'setup' to add one")) from exc
            if exc.code not in (301, 302, 307):
                raise
            # artifact downloads redirect to blob storage, which rejects the GitHub token
            with urllib.request.urlopen(exc.headers["Location"], timeout=300) as response:
                payload = response.read()
        if raw:
            return payload
        return json.loads(payload.decode("utf-8")) if payload else {}  # 204: a started build answers nothing

    def _pages(self, url: str) -> list:
        """Every item of a listing GitHub answers in pages of 100 (url ends in per_page=100): one page
        would leave out a long pull request's newest comments and results, or the open pull requests
        past the first hundred."""
        items, page = [], 1
        while True:
            part = self._request(f"{url}&page={page}")
            items.extend(part)
            if len(part) < 100 or page >= 50:  # at most 5000, so an answer that never ends cannot hang a pass
                return items
            page += 1

    def open_pulls(self) -> list[dict]:
        return self._pages("pulls?state=open&per_page=100")

    def pulls_to_test(self, label: str) -> list[dict]:
        return [p for p in self.open_pulls() if any(lb["name"] == label for lb in p.get("labels", []))]

    def pull(self, number: int) -> dict:
        return self._request(f"pulls/{number}")

    def reports(self, number: int) -> list[dict]:
        """The results posted on the pull request: checks run (tapir-test:) and tries by hand (tapir-try:)."""
        return [c for c in self._pages(f"issues/{number}/comments?per_page=100")
                if c["body"].startswith((RESULT_MARKER, TRY_MARKER))]

    def already_reported(self, number: int, sha: str, ac_version: str, login: str) -> bool:
        """ac_version: the version ("30") or, for an entry that names its language, version and language
        ("30 INT", ac_id), so a computer with Archicad 30 GER and 30 INT reports both (#4003)."""
        needle = f"{RESULT_MARKER} AC{ac_version} "
        return any(c["user"]["login"] == login and c["body"].startswith(needle) and f" build {sha[:7]} " in c["body"]
                   for c in self.reports(number))

    def failed_tests(self, sha: str, language: str = "") -> list[str]:
        """The archicad-test/AC<version> statuses of this commit that failed (archicad_test_status.yml), e.g.
        ["AC30"]. Any failure keeps auto-merge from merging the commit, so more results for it change nothing
        until a new commit comes (failed_already); [] when GitHub does not answer. For an INT Archicad
        (language "INT"), a failure in another language's Archicad is left out: a trusted tester's INT pass
        of that version replaces it (INT_DECIDES)."""
        try:
            statuses = self._request(f"commits/{sha}/status?per_page=100").get("statuses", [])
        except (OSError, ValueError, RuntimeError):
            return []
        return sorted((s["context"].split("/", 1)[1] for s in statuses
                       if str(s.get("context", "")).startswith("archicad-test/") and s.get("state") == "failure"
                       and not (language.upper() == INT_DECIDES and self.other_language_status(s))),
                      key=lambda v: int(re.sub(r"\D", "", v) or 0))

    def other_language_status(self, status: dict) -> bool:
        """Whether a failed archicad-test status is a failure in another language's Archicad than INT_DECIDES.
        A status set before the language was in its description (9 Dec 2026, "FAIL 11/12, tested by ...") is
        read from the result comment it links to, whose first line names the language."""
        description = str(status.get("description") or "")
        if re.match(r"FAIL \d+/\d+ [A-Z]{2,8},", description):
            return other_language_failure(description)
        m = re.search(r"#issuecomment-(\d+)$", str(status.get("target_url") or ""))
        if not m:
            return False
        cache = self.__dict__.setdefault("_result_languages", {})
        if m.group(1) not in cache:
            try:
                body = str(self._request(f"issues/comments/{m.group(1)}").get("body") or "")
            except (OSError, ValueError, RuntimeError):
                return False  # unknown: counted, as before
            first = re.match(r"tapir-test: AC\d+ (?:([A-Za-z_-]{2,8}) )?(?:PASS|FAIL) ", body)
            cache[m.group(1)] = (first.group(1) or "").upper() if first else ""
        language = cache[m.group(1)]
        return bool(language) and language != INT_DECIDES

    def login(self) -> str:
        return self._request("https://api.github.com/user")["login"]

    def build_run(self, sha: str) -> dict | None:
        runs = self._request(f"actions/runs?head_sha={sha}&status=success&per_page=50")["workflow_runs"]
        return next((r for r in runs if r.get("name") == BUILD_CHECK
                     and r["repository"]["full_name"] == self.repo), None)

    def built_versions(self, sha: str) -> list[str]:
        """The Archicad versions the build check built for this commit, for this computer's system."""
        run = self.build_run(sha)
        return self.artifact_versions(run["id"]) if run else []

    def artifact_versions(self, run_id: int) -> list[str]:
        names = [a["name"] for a in self._request(f"actions/runs/{run_id}/artifacts")["artifacts"] if not a["expired"]]
        return sorted({m.group(1) for n in names if (m := re.fullmatch(rf"Tapir Add-On AC(\d+) {host.PLATFORM}", n))}, key=int)

    def build_runs(self, sha: str) -> list[dict]:
        """The build check's runs for this commit in every state, newest first."""
        runs = self._request(f"actions/workflows/{BUILD_WORKFLOW}/runs?head_sha={sha}&per_page=20")["workflow_runs"]
        return [r for r in runs if r.get("name") == BUILD_CHECK and r["repository"]["full_name"] == self.repo]

    def build_state(self, sha: str) -> dict:
        """{"state": see build_state_of, "versions": the Archicad versions built, "run": the newest run's id}."""
        runs = self.build_runs(sha)
        built = next((r for r in runs if r.get("conclusion") == "success"), None)
        versions = self.artifact_versions(built["id"]) if built else []
        return {"state": build_state_of(runs[0] if runs else None, versions), "versions": versions,
                "run": runs[0]["id"] if runs else None}

    def build_artifact(self, sha: str, ac_version: str, dest: Path) -> Path | None:
        """The add-on that the repository's own build check made for exactly this commit."""
        run = self.build_run(sha)
        return None if run is None else self.run_artifact(run["id"], ac_version, dest)

    def run_artifact(self, run_id: int, ac_version: str, dest: Path) -> Path | None:
        """The add-on one build check run made for this Archicad and system, unpacked to dest."""
        wanted = self.addon_artifact(run_id, ac_version)
        if wanted is None:
            return None
        data = None
        ahead = self.ahead.pop(wanted.get("id"), None)
        if ahead is not None:
            try:
                data = ahead.result(timeout=300)  # on its way: no second download beside it
            except Exception:  # noqa: BLE001 - whatever went wrong there, the test fetches it itself
                pass
        if data is None:
            data = self._request(wanted["archive_download_url"], raw=True)
        with zipfile.ZipFile(io.BytesIO(data)) as zf:
            return host.unpack_build(zf, dest)

    def addon_artifact(self, run_id: int, ac_version: str) -> dict | None:
        artifacts = self._request(f"actions/runs/{run_id}/artifacts")["artifacts"]
        return next((a for a in artifacts if a["name"] == f"Tapir Add-On AC{ac_version} {host.PLATFORM}"
                     and not a["expired"]), None)

    def related(self, sha: str) -> dict | None:
        """The checks this commit's change reaches, from its build check run (see related_checks), or None
        when that run has no list (a build from before it, or the list failed)."""
        run = self.build_run(sha)
        if run is None:
            return None
        artifacts = self._request(f"actions/runs/{run['id']}/artifacts")["artifacts"]
        wanted = next((a for a in artifacts if a["name"] == RELATED_ARTIFACT and not a["expired"]), None)
        if wanted is None:
            return None
        try:
            with zipfile.ZipFile(io.BytesIO(self._request(wanted["archive_download_url"], raw=True))) as zf:
                return parse_related(json.loads(zf.read("related-checks.json")))
        except (KeyError, ValueError, zipfile.BadZipFile):
            return None

    def check_paths(self, number: int, folder: str, every: bool = False, sha: str = "") -> list[str]:
        """The check files this pull request adds or changes; with every, also the rest of the folder."""
        paths = [f["filename"] for f in self._pages(f"pulls/{number}/files?per_page=100")
                 if f["status"] != "removed" and f["filename"].startswith(folder) and f["filename"].endswith(".json")] \
            if number else []  # 0: no pull request, the folder only (the baseline of main)
        if every:
            try:
                listed = self._request(f"contents/{folder.rstrip('/')}?ref={sha}")
            except urllib.error.HTTPError:
                listed = []
            paths += [f["path"] for f in listed if f["name"].endswith(".json") and f["path"] not in paths]
        return paths

    def check_files(self, number: int, sha: str, folder: str, dest: Path, every: bool = False,
                    names: list[str] = ()) -> list[Path]:
        """The check files, fetched at the pull request's head commit: its own (all with every), and the
        ones of the folder named in names (its related checks); a named one not there is left out."""
        found = []
        paths = self.check_paths(number, folder, every, sha)
        extra = [folder + n for n in names if folder + n not in paths]
        contents = self.check_contents(sha, folder, paths + extra, set(extra))
        for name in paths + extra:
            if name in contents:
                path = dest / Path(name).name
                path.write_bytes(contents[name])
                found.append(path)
        return found

    # Every check of main is about 800 files, and one request for each took six minutes before the first Archicad
    # started. So one request asks git's ids of the folder's files at that commit; a file with an id seen before is
    # kept on this computer, many missing ones come in one download of the commit, and the rest a few at a time. A
    # file is used only when its content has the id git names, wherever it came from.

    def folder_ids(self, sha: str, folder: str) -> dict[str, str]:
        """Path -> git's id of each file of the folder at this commit; {} when GitHub does not say."""
        try:
            tree = self._request(f"git/trees/{sha}:{folder.rstrip('/')}")
            if tree.get("truncated"):
                return {}
            return {folder.rstrip("/") + "/" + e["path"]: e["sha"] for e in tree["tree"] if e["type"] == "blob"}
        except (OSError, ValueError, KeyError, TypeError, AttributeError, RuntimeError):
            return {}

    def check_contents(self, sha: str, folder: str, names: list[str], optional: set[str]) -> dict[str, bytes]:
        """The content of these files at this commit; one of optional that is not there is left out."""
        ids = self.folder_ids(sha, folder) if names else {}
        if ids:
            names = [n for n in names if n in ids or n not in optional]
        got = {n: data for n in names if n in ids and (data := kept_check(ids[n])) is not None}
        missing = {n: ids[n] for n in names if n in ids and n not in got}
        if len(missing) >= ARCHIVE_FROM:
            fetched = self.from_archive(sha, missing)
            keep_checks({ids[n]: data for n, data in fetched.items()})
            got.update(fetched)

        def one(name: str) -> bytes | None:
            try:
                return base64.b64decode(self._request(f"contents/{name}?ref={sha}")["content"])
            except urllib.error.HTTPError as exc:
                if exc.code == 404 and name in optional:
                    return None
                raise
        rest = [n for n in names if n not in got]
        if rest:
            with ThreadPoolExecutor(max_workers=8) as pool:
                fetched = {n: data for n, data in zip(rest, pool.map(one, rest)) if data is not None}
            keep_checks({ids[n]: data for n, data in fetched.items() if n in ids})
            got.update(fetched)
        return got

    def from_archive(self, sha: str, wanted: dict[str, str]) -> dict[str, bytes]:
        """These files (path -> git's id) out of one download of the commit; fewer, or none, when it fails."""
        got = {}
        try:
            with zipfile.ZipFile(io.BytesIO(self._request(f"zipball/{sha}", raw=True))) as zf:
                for entry in zf.namelist():
                    name = entry.partition("/")[2]  # below the archive's one folder
                    if name in wanted and git_blob_sha(data := zf.read(entry)) == wanted[name]:
                        got[name] = data
        except (OSError, ValueError, KeyError, TypeError, RuntimeError, zipfile.BadZipFile):
            pass
        return got

    def comment(self, number: int, body: str) -> None:
        """Posts a result; every comment the runner makes goes through here. Raises NotPosted, having
        posted nothing, when the body holds an entry of the tester's neverPost list."""
        body = without_personal_paths(body)
        entry = never_post_entry(body, self.never_post)
        if entry is not None:
            raise NotPosted(number, entry)
        try:
            self._request(f"issues/{number}/comments", {"body": body})
        except urllib.error.HTTPError as exc:  # say what GitHub said, not only "HTTP Error 422"
            detail = exc.read().decode("utf-8", "replace")[:300]
            raise RuntimeError(f"GitHub did not take the result comment on #{number} ({exc.code}): {detail}") from exc

    def open_blockers(self) -> dict[int, set[str]]:
        """The open issues labelled test-blocker, each with the Archicad versions it fails on (failing_versions):
        a community test fails for a reason outside the pull request it tested, and the pull requests it
        parked wait for their fixes."""
        return {i["number"]: failing_versions(i)
                for i in self._request(f"issues?labels={BLOCKER_LABEL}&state=open&per_page=100")
                if "pull_request" not in i}

    def baseline_issue(self) -> dict | None:
        """The issue test_bundle.yml keeps open for the results of main itself (see test_baseline)."""
        return next((i for i in self._request(f"issues?labels={BASELINE_LABEL}&state=open&per_page=10")
                     if "pull_request" not in i and i["user"]["login"] == BUNDLE_AUTHOR), None)

    def main_build(self, ac_version: str) -> dict | None:
        """The newest successful build check run of main that made this Archicad's add-on for this system
        (a push that changed no code skips the build and makes none). Not only a push builds main: when no
        Apple-silicon runner is free, a dispatched run on Intel replaces it (mac_fallback in the build check),
        and a person can dispatch one. From 28 to 31 Dec 2026 every green build of main was such a run, and
        with pushes alone testers got no new build for three days. A pull request from a fork whose branch is
        called main is listed for branch=main too, so its event is left out."""
        runs = self._request(f"actions/workflows/{BUILD_WORKFLOW}/runs?branch=main&status=success&per_page=100")
        for run in sorted(runs["workflow_runs"], key=lambda run: str(run.get("created_at")), reverse=True):
            if run.get("event") in MAIN_BUILD_EVENTS and run.get("name") == BUILD_CHECK \
                    and run["repository"]["full_name"] == self.repo \
                    and str(ac_version) in self.artifact_versions(run["id"]):
                return run
        return None


# --- orchestration -------------------------------------------------------------------------

def fork_owner(cfg: dict, pull: dict) -> str | None:
    """The owner of the pull request's fork, or None when its branch is in this repository."""
    head = (pull["head"].get("repo") or {}).get("full_name") or "deleted fork/"
    return None if head == cfg["repo"] else head.split("/")[0]


# The people whose results archicad_test_status.yml and auto-merge trust (a comment's author_association).
TRUSTED_ASSOCIATIONS = ("OWNER", "MEMBER", "COLLABORATOR")


def fork_trusted(cfg: dict, pull: dict) -> bool:
    """Whether the runner may install this pull request's build: its branch is in this repository, the
    tester trusts its fork (allowForks, trustedForks), or the fork is its author's own and the author is one
    of the repository's owners, members or collaborators, who could push the same branch to it."""
    owner = fork_owner(cfg, pull)
    if not owner or cfg.get("allowForks", False) or owner in cfg.get("trustedForks", []):
        return True
    author = (pull.get("user") or {}).get("login") or ""
    return owner.lower() == author.lower() and pull.get("author_association") in TRUSTED_ASSOCIATIONS


def outcome(pull: dict, ac: dict, state: str, text: str, rows: list[dict] | None = None, body: str = "",
            label: str = "") -> dict:
    """state: tested (text is the verdict line), skipped, error, or stopped (Stop now)."""
    return {"number": pull["number"], "title": pull.get("title", ""), "ac": str(ac["version"]),
            "label": label or ac_id(ac), "sha": pull["head"]["sha"], "state": state, "text": text,
            "rows": rows or [], "body": body}


# A run that scored nothing posts no result (#3274), so already_reported cannot stop the next pass from
# installing and starting Archicad on the same commit again: the runner remembers such commits here,
# per Archicad version, and tries each once ('test --retest' tries again).
UNTESTED_KEEP = 200


def untested_file() -> Path:
    return host.state_dir() / "untested.json"


# The international Archicad decides (the maintainer's rule, 9 Dec 2026): a trusted tester's INT pass of a
# version outweighs a failure there in another language's Archicad, whose template and names differ
# (archicad_test_status.yml keeps or replaces the status), so an INT runner still tests such a commit.
INT_DECIDES = "INT"


def other_language_failure(description) -> bool:
    """Whether an archicad-test status says it failed in a language's Archicad other than INT_DECIDES
    ("FAIL 3/5 GER, tested by ..."); an older status without a language says nothing."""
    m = re.match(r"FAIL \d+/\d+ ([A-Z]{2,8}),", str(description or ""))
    return bool(m) and m.group(1) != INT_DECIDES


def language_file() -> Path:
    return host.state_dir() / "languages.json"


def known_language(ac_version: str) -> str:
    """The language this computer's Archicad of this version had when it was last started ("GER"), or ""."""
    try:
        known = json.loads(language_file().read_text(encoding="utf-8"))
        return str(known.get(str(ac_version)) or "") if isinstance(known, dict) else ""
    except (OSError, ValueError):
        return ""


def remember_language(label: str) -> None:
    """From archicad_label ("30 GER"), for failed_already before Archicad is started the next time."""
    version, _, language = str(label).partition(" ")
    if not language or known_language(version) == language:
        return
    path = language_file()
    try:
        known = json.loads(path.read_text(encoding="utf-8"))
        if not isinstance(known, dict):
            known = {}
    except (OSError, ValueError):
        known = {}
    known[version] = language
    try:
        path.write_text(json.dumps(known, indent=1), encoding="utf-8")
    except OSError:
        pass


def remembered_untested(sha: str, ac_version: str) -> str | None:
    """Why this commit was found to have nothing to test on this Archicad, when it was."""
    try:
        return json.loads(untested_file().read_text(encoding="utf-8")).get(sha, {}).get(str(ac_version))
    except (OSError, ValueError, AttributeError):
        return None


def remember_untested(sha: str, ac_version: str, reason: str) -> None:
    path = untested_file()
    try:
        known = json.loads(path.read_text(encoding="utf-8"))
        if not isinstance(known, dict):
            known = {}
    except (OSError, ValueError):
        known = {}
    known.setdefault(sha, {})[str(ac_version)] = reason
    known = dict(list(known.items())[-UNTESTED_KEEP:])  # the newest commits only
    try:
        path.write_text(json.dumps(known, indent=1), encoding="utf-8")
    except OSError:
        pass  # at worst the commit is tried again next pass


def newer_archicad_needed(checks: list[Path], ac_version: str) -> str | None:
    """When every check file needs a newer Archicad than this one (minArchicad), the newest it needs;
    the test would only skip them all, so Archicad is not even started (FAIL 0/0 on #3212)."""
    needed = []
    for path in checks:
        try:
            minimum = json.loads(path.read_text(encoding="utf-8")).get("minArchicad")
        except (OSError, ValueError):
            return None  # an unreadable check is reported by the test itself
        if not minimum or version_tuple(str(ac_version)) >= version_tuple(str(minimum)):
            return None
        needed.append(str(minimum))
    return min(needed, key=version_tuple) if needed else None


def runs_every_check(cfg: dict, pull: dict) -> bool:
    """Whether the pull request is labelled to test (needs-test): the steward labels a bot change to the
    add-on's code so, and auto-merge waits for a pass, so it is never skipped for want of checks."""
    return cfg.get("label", DEFAULTS["label"]) in [lb["name"] for lb in pull.get("labels", [])]


def parse_related(data: Any) -> dict | None:
    """The build check's related-checks.json, or None when it is not one: only plain check file names."""
    if not isinstance(data, dict) or not isinstance(data.get("checks", []), list):
        return None
    checks = [str(c) for c in data.get("checks", [])]
    if not all(CHECK_NAME.fullmatch(c) for c in checks):
        return None
    return {"checks": checks, "every": data.get("every") is True, "why": str(data.get("why") or "")[:200]}


def selection(gh: GitHub, cfg: dict, pull: dict, folder: str) -> dict:
    """The checks a pull request is tested with: {"own": its check paths, "related": names of the other
    checks of the commands its change reaches, "every": whether every check runs instead, "why"}.
    Its own checks prove its change; the related ones find what it breaks elsewhere (the build check's
    list, tools/related_checks.py). Every check runs on a new Archicad version (a claude/devkit- branch),
    when the list says only every check can test it, when no check reaches a change labelled to test, and,
    for a build without the list, as before: labelled to test with no check of its own. Every check runs on
    main once a day anyway (test_baseline)."""
    own = gh.check_paths(pull["number"], folder)
    labelled = runs_every_check(cfg, pull)
    if str((pull.get("head") or {}).get("ref") or "").startswith(DEVKIT_BRANCH):
        return {"own": own, "related": [], "every": True, "why": "a new Archicad version"}
    try:
        related = gh.related(pull["head"]["sha"])
    except (OSError, ValueError):
        related = None
    if related is None:
        return {"own": own, "related": [], "every": labelled and not own,
                "why": "its build has no list of related checks" if labelled and not own else ""}
    if related["every"]:
        return {"own": own, "related": [], "every": True, "why": related["why"] or "its change reaches every check"}
    names = [n for n in related["checks"] if folder + n not in own]
    if labelled and not own and not names:
        return {"own": own, "related": [], "every": True, "why": "no check reaches its change"}
    return {"own": own, "related": names, "every": False, "why": ""}


def fetch_build(gh: GitHub, sha: str, ac: dict, work: Path) -> tuple[Path | None, str]:
    """The add-on the build check made for this commit and Archicad, or None and why there is none."""
    build = gh.build_artifact(sha, ac["version"], work)
    if build is not None:
        return build, ""
    # On a pull request the build check makes the Mac add-on for the oldest and the newest
    # Archicad only (GitHub's 5 macOS runners): a finished build without this version stays so.
    run = gh.build_run(sha)
    built = gh.artifact_versions(run["id"]) if run else []
    if built:
        why = f"its build check made the {host.PLATFORM} add-on for AC{', AC'.join(built)} only"
        remember_untested(sha, ac_id(ac), why)
        return None, f"no AC{ac['version']} build for {sha[:7]}: {why}"
    return None, f"no finished AC{ac['version']} build for {sha[:7]} yet"


def test_pull(gh: GitHub, cfg: dict, pull: dict, ac: dict, login: str, post: bool,
              every: bool = False, retest: bool = False, control: Control = NO_CONTROL,
              place: tuple[int, int] | None = None) -> dict:
    number, sha = pull["number"], pull["head"]["sha"]
    owner = fork_owner(cfg, pull)
    if not fork_trusted(cfg, pull):
        return outcome(pull, ac, "skipped", f"branch is in {owner}'s fork (add it to trustedForks to test it)")
    if not retest and login and gh.already_reported(number, sha, ac_id(ac), login):
        return outcome(pull, ac, "skipped", f"already reported for {sha[:7]}")
    if not retest and (why := remembered_untested(sha, ac_id(ac))):
        return outcome(pull, ac, "skipped", f"nothing to test in {sha[:7]} ({why})")
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        control.report(phase="downloading", number=number, ac=ac["version"])
        folder = cfg.get("checkFolder", DEFAULTS["checkFolder"])
        chosen = selection(gh, cfg, pull, folder)
        checks = gh.check_files(number, sha, folder, work, every or chosen["every"], chosen["related"])
        if not checks:
            return outcome(pull, ac, "skipped", "no check files" + ("" if every else " (--every-check runs the whole check folder)"))
        newer = newer_archicad_needed(checks, ac["version"])
        if newer:
            return outcome(pull, ac, "skipped", f"every check needs Archicad {newer} or newer")
        build, why = fetch_build(gh, sha, ac, work)
        if build is None:
            return outcome(pull, ac, "skipped", why)
        rows, version, label = run_installed(ac, build, checks, control)
    if not any(r["ok"] is not None for r in rows):  # nothing scored: no verdict to post (it read "FAIL 0/0")
        reason = "; ".join(sorted({str(r["detail"]) for r in rows}) or ["no rows"])[:200]
        remember_untested(sha, ac_id(ac), reason)
        return outcome(pull, ac, "skipped", "nothing was tested: " + reason)
    body = report(rows, label, version, sha, template_name(ac))
    known = known_failures(label)
    kept = ""
    if post:
        try:
            gh.comment(number, comment_body(rows, label, version, sha, template=template_name(ac), place=place,
                                            known=known, swapped=control.swapped))
        except NotPosted as exc:  # tested, and not again at every poll: it would be refused again
            remember_untested(sha, ac_id(ac), f"its result was {exc}")
            kept = f" - {exc}"
    return outcome(pull, ac, "tested", body.splitlines()[0] + new_note(rows, known) + kept, rows, body, label)


# --- which of the tester's Archicad versions a pull request is tested on ------------------------------
# Not every pull request needs every version the tester has. Each result says where it stands among the
# versions this pull request is tested on (place_note), and auto-merge merges a head once a tester's last
# one is in, so a version left out here is one auto-merge does not wait for:
# - a version on which none of its checks runs (every one has a higher minArchicad);
# - a version its build check made no add-on for (a pull request's Mac build has the oldest and newest only);
# - a version its body leaves out with a "Test on: AC30" line (or "Test on: AC29, AC30"): a change that only
#   matters there, such as one inside `#if ServerMainVers_3000`; the review checks that claim;
# - without that line, a version other than those the open test-blocker issues it fixes fail on (their titles
#   say "fails on main in Archicad 30 GER", "(AC30 GER)"): the fix is tested where it is meant to work, and
#   auto-merge merges it on that pass. A blocker that names no version leaves every version in;
# - all but the first, when it changes no add-on code (only checks, docs, examples): the add-on is main's,
#   which main's own baseline tests on every version, so one Archicad is enough to run its checks.
# A new Archicad version (a claude/devkit- branch) is tested on every version.

TEST_ON = re.compile(r"^[ \t>*_-]*Test on:[*_]*[ \t]*(.+)$", re.M | re.I)
ADDON_UNCHANGED = re.compile(r"^(docs/|branding/|marketplace/|archicad-addon/(Test|Examples|Workflows)/)|\.md$")


def test_on_versions(body: str | None) -> set[str] | None:
    """The Archicad versions a "Test on: AC30, AC29" line of the body names, or None without one."""
    match = TEST_ON.search(body or "")
    if not match:
        return None
    named = set(re.findall(r"\b(?:AC)?(\d{2})\b", match.group(1), re.I))
    return named or None


def nothing_to_test(gh: GitHub, key: tuple[int, str], ac: dict, login: str) -> bool:
    """Whether this head is already reported on this version, or known to have nothing to test there:
    test_pull says so by itself, and the pass needs no plan (plan_versions fetches the check files)."""
    if remembered_untested(key[1], ac_id(ac)):
        return True
    try:
        return bool(login) and gh.already_reported(key[0], key[1], ac_id(ac), login)
    except (OSError, ValueError, KeyError, RuntimeError):
        return False


def target_versions(pull: dict, blockers=frozenset()) -> tuple[set[str] | None, str]:
    """The Archicad versions a pull request is meant for, and why: those of its "Test on:" line, else those
    the open test-blocker issues it fixes fail on (blocker_versions); None when it names none."""
    named = test_on_versions(pull.get("body"))
    if named:
        return named, f"its body says Test on: AC{', AC'.join(sorted(named, key=int))}"
    named = blocker_versions(pull, blockers)
    if named:
        return named, f"it fixes a test blocker that fails in AC{', AC'.join(sorted(named, key=int))}"
    return None, ""


def choose_versions(pull: dict, versions: list[str], checks: list[Path], built: list[str], files: list[str],
                    blockers=frozenset()) -> tuple[list[str], str]:
    """Of the versions (in pass order), those this pull request is tested on, and why others are left out:
    plan_versions, and a member of a combined build (test_bundle), from what was fetched for it."""
    if str((pull.get("head") or {}).get("ref") or "").startswith(DEVKIT_BRANCH):
        return list(versions), ""
    planned, why = list(versions), []
    named, reason = target_versions(pull, blockers)
    if named:
        planned = [v for v in planned if v in named]
        why.append(reason)
    if checks:
        kept = [v for v in planned if not newer_archicad_needed(checks, v)]
        if len(kept) < len(planned):
            why.append("its checks need a newer Archicad")
        planned = kept
    if built:
        kept = [v for v in planned if v in built]
        if len(kept) < len(planned):
            why.append(f"its build made the {host.PLATFORM} add-on for AC{', AC'.join(built)} only")
        planned = kept
    if (files and all(ADDON_UNCHANGED.search(name) for name in files) and len(planned) > 1
            and not fixes_blocker(pull, blockers)):
        planned = planned[:1]
        why.append("it changes no add-on code, so one Archicad runs its checks")
    return planned, "; ".join(why)


def plan_versions(gh: GitHub, cfg: dict, pull: dict, archicads: list[dict],
                  blockers=frozenset()) -> tuple[list[dict], str]:
    """The tester's Archicads (in pass order) this pull request is tested on, and why others are left out.
    `blockers` are the open test-blocker issues (open_blockers): a fix of one is tested on the versions it
    fails on, and a check-only fix that names none keeps every version its checks run on."""
    if str((pull.get("head") or {}).get("ref") or "").startswith(DEVKIT_BRANCH):
        return list(archicads), ""
    number, sha = pull["number"], pull["head"]["sha"]
    folder = cfg.get("checkFolder", DEFAULTS["checkFolder"])
    with tempfile.TemporaryDirectory() as tmp:
        chosen = selection(gh, cfg, pull, folder)
        checks = gh.check_files(number, sha, folder, Path(tmp), chosen["every"], chosen["related"])
        built = gh.build_state(sha)["versions"]
        files = [f["filename"] for f in gh._pages(f"pulls/{number}/files?per_page=100")]
        planned, why = choose_versions(pull, unique_versions(archicads), checks, built, files, blockers)
    return [ac for ac in archicads if str(ac["version"]) in planned], why


def format_outcome(result: dict, as_brief: bool) -> str:
    head = f"#{result['number']} AC{result['ac']}"
    if result["state"] != "tested":
        return f"{head} {result['state']}: {result['text']}"
    if as_brief:
        version = result["text"].rsplit(" tapir ", 1)[-1]
        return f"#{result['number']} " + brief(result["rows"], result["label"], version, result["sha"])
    return f"{head}\n{result['body']}"


# --- the combined build ----------------------------------------------------------------------------
# .github/workflows/test_bundle.yml merges every pull request of this repository labelled needs-test into
# one branch, test-bundle, twice a day, builds it once and keeps one pull request open for it (labelled
# needs-test and do-not-merge), whose body names what it holds:
#   <!-- test-bundle: {"built": "<UTC time>", "commit": "<its own commit>", "members": {"<number>": "<head sha>", ...},
#        "left": [<number>, ...]} -->
# (one commit on main with every member's changes, so the body, written after the push, names the commit it
# describes: a body that names another commit is out of date and not used). Any job with the repository's
# token can write such a pull request, a bot's model run too, so the runner trusts the body only when the
# workflow vouched for it: the commit status `test-bundle` on its commit, set by github-actions[bot] and
# naming the body's SHA-256 (only jobs that run no model hold statuses: write, as for ", trusted tester"),
# and it posts only on members that are labelled to test now, at the head the body names.
# The runner tests that one build with the checks of all its members, their own and their related ones
# (see selection; every check when a member is run with every check) in one Archicad session per version, instead of one session per pull request. It posts the
# whole report on the combined pull request, and on each member whose own rows all passed those rows as a
# result for the member's head, so archicad_test_status.yml and auto-merge treat it as that head's test.
# The members' checks run one member after the other (the fewest first, a member run with every check last),
# and a member's result is posted as soon as its checks have run, with its own place among the versions it
# is tested on (member_places), not when the session ends. A member this tester already has a result for, on
# that version at that head, is left out, so a combined build made again tests only what is new in it. A
# member with a failure gets no result from it and is tested alone in the same pass, so a failure is always
# one of its own build, never one another member's code caused. What waits:
# - a member at the head the combined build holds is not tested alone until the combined build is tested
#   here (or its build failed);
# - a pull request it left out (it conflicted, or could not be built with the others) is tested alone;
# - a member the combined result does not pass (a failure of its own, one of its checks did not run as
#   Archicad stopped too often (run_installed starts it again after a stop), a failure no check file can be
#   blamed for, such as Archicad not quitting) is tested alone after it;
# - a newer pull request or head, made after the combined build, waits for the next one.
# Nothing waits for a combined build more than BUNDLE_FRESH_HOURS old (test_bundle.yml stopped), one whose
# build failed, or one with no build check run BUNDLE_BUILD_HOURS after it was made.
# A member's rows: its own and its related checks; a member run with every check gets the rows of the
# checks no member holds and the passes of the others.

BUNDLE_BRANCH = "test-bundle"
BUNDLE_AUTHOR = "github-actions[bot]"
BUNDLE_MARKER = re.compile(r"<!-- test-bundle: (\{.*?\}) -->", re.S)
BUNDLE_STATUS = "test-bundle"
BUNDLE_FRESH_HOURS = 26
BUNDLE_BUILD_HOURS = 2  # a combined build with no build check run this long after it was made gets none


def bundle_manifest(cfg: dict, pull: dict) -> dict | None:
    """The combined build a pull request is, or None: only test_bundle.yml's own pull request from this
    repository's test-bundle branch counts, so nobody else can send results to other pull requests."""
    if (pull.get("head") or {}).get("ref") != BUNDLE_BRANCH or (pull.get("user") or {}).get("login") != BUNDLE_AUTHOR:
        return None
    if fork_owner(cfg, pull) is not None:
        return None
    match = BUNDLE_MARKER.search(pull.get("body") or "")
    if not match:
        return None
    try:
        data = json.loads(match.group(1))
        members = {int(n): str(sha) for n, sha in data.get("members", {}).items()
                   if re.fullmatch(r"[0-9a-f]{40}", str(sha))}
        left = {int(n) for n in data.get("left", [])}
        built = str(data.get("built", ""))
        commit = str(data.get("commit", ""))
    except (ValueError, TypeError, AttributeError):
        return None
    if commit != pull["head"]["sha"]:
        return None
    return {"number": pull["number"], "sha": pull["head"]["sha"], "members": members, "left": left, "built": built,
            "digest": hashlib.sha256(match.group(1).encode("utf-8")).hexdigest()}


def bundle_vouched(gh: GitHub, bundle: dict) -> bool:
    """Whether test_bundle.yml vouched for this body: its status on the commit names the body's SHA-256."""
    try:
        statuses = gh._pages(f"commits/{bundle['sha']}/statuses?per_page=100")
    except (OSError, ValueError, RuntimeError):
        return False
    return any(st.get("context") == BUNDLE_STATUS and st.get("state") == "success"
               and (st.get("creator") or {}).get("login") == BUNDLE_AUTHOR
               and bundle["digest"] in (st.get("description") or "") for st in statuses)


def hours_since(stamp: str, now: datetime.datetime | None = None) -> float:
    try:
        then = datetime.datetime.fromisoformat(stamp.replace("Z", "+00:00"))
    except ValueError:
        return float("inf")
    if then.tzinfo is None:
        then = then.replace(tzinfo=datetime.timezone.utc)
    return ((now or datetime.datetime.now(datetime.timezone.utc)) - then).total_seconds() / 3600


def waits_for_bundle(gh: GitHub, cfg: dict, pull: dict, bundles: list[dict], states: dict[int, str],
                     ac: dict, login: str) -> str | None:
    """Why this pull request is not tested alone now (see above), or None to test it alone."""
    if fork_owner(cfg, pull) is not None or pull.get("draft"):
        return None  # never in a combined build
    number, sha = pull["number"], pull["head"]["sha"]
    for bundle in bundles:
        age = hours_since(bundle["built"])
        state = states.get(bundle["number"])
        if age >= BUNDLE_FRESH_HOURS or state == "failed" or (state == "none" and age >= BUNDLE_BUILD_HOURS) \
                or number in bundle["left"]:
            continue  # out of date (test_bundle.yml stopped), or it will never have a build to test
        if bundle["members"].get(number) == sha:
            if (login and gh.already_reported(bundle["number"], bundle["sha"], ac_id(ac), login)) \
                    or remembered_untested(bundle["sha"], ac_id(ac)):
                continue  # tested here: what it could not judge is tested alone
            return f"waits for the combined build #{bundle['number']}"
        return f"waits for the next combined build ({sha[:7]} is newer than #{bundle['number']})"
    return None


def bundle_results(rows: list[dict], members: list[int], owners: dict[str, set[int]],
                   whole: list[int]) -> dict[int, list[dict]]:
    """The members the combined result passes, with their rows (see above)."""
    own: dict[int, list[dict]] = {n: [] for n in members}
    unblamed = False
    for row in rows:
        name = row.get("file")
        if not name:
            unblamed = unblamed or row["ok"] is False
            continue
        holders = owners.get(name, set()) & set(members)
        targets = (holders if row["ok"] is False else holders | set(whole)) if holders else set(whole)
        for n in targets:
            own[n].append(row)
    # Only passes count: a member with a failure, one with a check that did not run (Archicad stopped too
    # often, see run_installed), or any member when a failure belongs to no check, is tested alone instead.
    # A check Archicad stopped in has the failed rows, and the checks after it ran in an Archicad started again.
    return {n: rs for n, rs in own.items()
            if any(r["ok"] is not None for r in rs) and all(r["ok"] is not False for r in rs)
            and not any(r["what"] == NOT_RUN for r in rs) and not unblamed}


def member_comment(rows: list[dict], label: str, version: str, sha: str, bundle: int, bundle_sha: str,
                   others: int, template: str = "", place: tuple[int, int] | None = None) -> str:
    """A member's result: its rows as a result for its own head, with a line on the combined build."""
    first, rest = comment_body(rows, label, version, sha, template=template, place=place).split("\n", 1)
    note = (f"Tested in the combined build #{bundle} (commit {bundle_sha[:7]}), with {others} other pull "
            "request(s) merged in; this is the result of this pull request's checks.")
    return f"{first}\n\n{note}\n{rest}"


def member_places(gh: GitHub, labelled: dict[int, dict], members: list[int], holds: dict[int, set[str]],
                  whole: list[int], checks: list[Path], bundle: dict, ac: dict, place: tuple[int, int] | None,
                  blockers=frozenset(), versions: list[str] | None = None) -> dict[int, tuple[int, int] | None]:
    """Each member's place on this version among the versions it is tested on, as a test of its own would plan
    them (choose_versions, with the combined build's add-ons); a member not tested on this version is left out:
    its result then counts for auto-merge like one of its own ("1 of 1 versions" for a change only to checks),
    instead of waiting for the tester's versions it never gets a result from."""
    version = str(ac["version"])
    places: dict[int, tuple[int, int] | None] = {}
    built: list[str] | None = None
    for n in members:
        try:
            if versions is None:
                raise ValueError("no versions")
            if built is None:
                built = gh.build_state(bundle["sha"])["versions"]
            files = [f["filename"] for f in gh._pages(f"pulls/{n}/files?per_page=100")]
        except (OSError, ValueError, KeyError, TypeError, RuntimeError):
            meant, _ = target_versions(labelled[n], blockers)
            if not meant or version in meant:
                places[n] = place
            continue
        own = checks if n in whole else [path for path in checks if path.name in holds[n]]
        planned, _ = choose_versions(labelled[n], versions, own, built, files, blockers)
        if version in planned:
            places[n] = (planned.index(version) + 1, len(planned))
    return places


def failed_already(gh: GitHub, sha: str, language: str = "") -> list[str]:
    """The versions this commit already failed the Archicad test on (GitHub.failed_tests). An automatic pass
    tests it no further, alone or in a combined build: one failure keeps it from merging, and the next commit
    is tested again. A tester's runner spent about 75 minutes of AC29 and AC27 on a combined build whose 15
    members could not merge any more (#3904, 9 Dec): nine had failed alone on AC30 in the meantime. An INT
    Archicad (language, known_language) still tests a commit that failed only in other languages, as its
    pass replaces those failures (INT_DECIDES)."""
    failed = gh.failed_tests(sha, INT_DECIDES) if language.upper() == INT_DECIDES else gh.failed_tests(sha)
    return failed if isinstance(failed, list) else []


def test_bundle(gh: GitHub, cfg: dict, pull: dict, bundle: dict, ac: dict, login: str, post: bool,
                every: bool = False, retest: bool = False, control: Control = NO_CONTROL,
                place: tuple[int, int] | None = None, blockers=frozenset(),
                versions: list[str] | None = None) -> dict:
    """versions: the tester's Archicad versions in the pass's order; each member's result then names its place
    among the versions it is tested on (choose_versions), as a test of its own would, and a member gets none from
    a version it is not tested on. Without it every member's result names the combined build's place."""
    number, sha = pull["number"], pull["head"]["sha"]
    if not retest and login and gh.already_reported(number, sha, ac_id(ac), login):
        return outcome(pull, ac, "skipped", f"already reported for {sha[:7]}")
    if not retest and (why := remembered_untested(sha, ac_id(ac))):
        return outcome(pull, ac, "skipped", f"nothing to test in {sha[:7]} ({why})")
    folder = cfg.get("checkFolder", DEFAULTS["checkFolder"])
    control.report(phase="downloading", number=number, ac=ac["version"])
    if not bundle_vouched(gh, bundle):
        return outcome(pull, ac, "skipped", f"test_bundle.yml has not vouched for #{number}'s list of pull requests "
                       f"(no '{BUNDLE_STATUS}' status naming it on {sha[:7]})")
    labelled = {p["number"]: p for p in gh.pulls_to_test(cfg.get("label", DEFAULTS["label"]))
                if fork_owner(cfg, p) is None}
    members = sorted(n for n, head in bundle["members"].items() if n in labelled and labelled[n]["head"]["sha"] == head)
    if not members:
        return outcome(pull, ac, "skipped", "the combined build holds no pull request that is labelled to test at that head")
    # A member this tester already has a result for, at its head and on this version (from a combined build made
    # before this one, or tested alone), is not tested again: a combined build made again an hour later tests
    # only what is new in it, instead of every member's checks once more.
    if not retest and login:
        members = [n for n in members if not gh.already_reported(n, bundle["members"][n], ac_id(ac), login)]
        if not members:
            return outcome(pull, ac, "skipped", f"every member already has a result from you on AC{ac['version']}")
    # Nor a member whose head already failed the Archicad test on some version: it cannot merge from more results.
    if not retest:
        language = ac_language(ac)
        members = [n for n in members if not failed_already(gh, bundle["members"][n], language)]
        if not members:
            return outcome(pull, ac, "skipped", "every member already failed the Archicad test at its head")
    # A check belongs to the members it is an own or a related check of; a member run with every check
    # (see selection) is in whole
    owners: dict[str, set[int]] = {}
    whole, related = [], set()
    for n in members:
        chosen = selection(gh, cfg, labelled[n], folder)
        if chosen["every"]:
            whole.append(n)
        for name in [Path(p).name for p in chosen["own"]] + chosen["related"]:
            owners.setdefault(name, set()).add(n)
        related.update(chosen["related"])
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        checks = gh.check_files(number, sha, folder, work, every or bool(whole), sorted(related))
        if not checks:
            return outcome(pull, ac, "skipped", "no check files")
        newer = newer_archicad_needed(checks, ac["version"])
        if newer:
            return outcome(pull, ac, "skipped", f"every check needs Archicad {newer} or newer")
        present = {path.name for path in checks}
        holds = {n: {name for name, holders in owners.items() if n in holders} & present for n in members}
        places = member_places(gh, labelled, members, holds, whole, checks, bundle, ac, place, blockers, versions)
        if not any(n in whole for n in places):  # the checks of members tested on this version only
            checks = [path for path in checks if path.name in set().union(*(holds[n] for n in places))]
        if not checks:  # remembered, so its members do not wait for it here (waits_for_bundle)
            why = f"no check of a member tested on AC{ac['version']}"
            remember_untested(sha, ac_id(ac), why)
            return outcome(pull, ac, "skipped", why)
        # One member's checks after the other, those with the fewest first, the ones of a member run with every
        # check last: a member's result is posted as soon as its own checks have run (judge), not when the
        # whole session ends, which with every check takes hours.
        order: list[str] = []
        for n in sorted((n for n in members if n not in whole), key=lambda n: (len(holds[n]), n)):
            order += sorted(holds[n] - set(order))
        rank = {name: i for i, name in enumerate(order)}
        checks.sort(key=lambda path: (rank.get(path.name, len(rank)), path.name))
        build, why = fetch_build(gh, sha, ac, work)
        if build is None:
            return outcome(pull, ac, "skipped", why)
        posted: dict[int, list[dict]] = {}
        decided: set[int] = set()  # members judged: posted, or tested alone
        kept: list[str] = []

        def judge(rows: list[dict], final: bool, version: str, label: str) -> None:
            ran = {row.get("file") for row in rows}
            ready = [n for n in members if n not in decided and (final or (n not in whole and holds[n] <= ran))]
            if not ready:
                return
            judged = bundle_results(rows, members, owners, whole)
            for n in ready:
                decided.add(n)
                if n not in judged or n not in places:
                    continue
                if post:
                    try:
                        gh.comment(n, member_comment(judged[n], label, version,
                                                     bundle["members"][n], number, sha, len(bundle["members"]) - 1,
                                                     template_name(ac), places[n]))
                    except (NotPosted, RuntimeError, OSError) as exc:  # no result from the combined build: alone
                        kept.append(str(exc))
                        continue
                posted[n] = judged[n]

        try:
            rows, version, label = run_installed(ac, build, checks, control,
                                                 lambda rows, version, label: judge(rows, False, version, label))
        except Stopped as exc:
            if posted:
                exc.posted = sorted(posted)  # type: ignore[attr-defined]
                raise Stopped(f"{exc}; the results of #{', #'.join(map(str, sorted(posted)))} were posted before, "
                              "as their checks had all run") from None
            raise
    if not any(r["ok"] is not None for r in rows):
        reason = "; ".join(sorted({str(r["detail"]) for r in rows}) or ["no rows"])[:200]
        remember_untested(sha, ac_id(ac), reason)
        return outcome(pull, ac, "skipped", "nothing was tested: " + reason)
    judge(rows, True, version, label)
    body = report(rows, label, version, sha, template_name(ac))
    if post:
        try:
            gh.comment(number, comment_body(rows, label, version, sha, template=template_name(ac), place=place,
                                            known=known_failures(label)))
        except NotPosted as exc:
            remember_untested(sha, ac_id(ac), f"its result was {exc}")
            kept.append(str(exc))
    text = body.splitlines()[0] + (f"; passed for #{', #'.join(map(str, sorted(posted)))}" if posted
                                   else "; no member passed, they are tested alone") + "".join(f" - {k}" for k in kept)
    return outcome(pull, ac, "tested", text, rows, body, label)


def trial(ac: dict, build: Path, checks: list[Path], as_brief: bool = False) -> str:
    """The full install-test-restore cycle for a local build, without GitHub."""
    rows, version, label = run_installed(ac, build, checks)
    return brief(rows, label, version, "local") if as_brief else report(rows, label, version, "local")


# --- main itself (the baseline) ----------------------------------------------------------------------
# A pull request's result alone cannot say whether a failing check fails because of the change or because
# it fails on main too in this tester's Archicad (a setup step this Archicad or its language refuses, a bug
# that is already released). So a pass also tests main: the newest build of main the build check made for
# this Archicad, with every check, at most once per build of main and once every BASELINE_HOURS, before the
# pull requests of each Archicad version: after them, a pass that ended early (an error, Stop, the runner's
# own update) or a queue that never emptied left main untested, and every pull request's test then carried
# main's failures as its own (#3759 had no result a day after it was opened). It posts the result, the same `tapir-test:` line and report, on the issue test_bundle.yml
# keeps open for it (labelled test-baseline, opened by github-actions[bot]: a person's issue with that
# label is not used). archicad_test_status.yml reads only pull requests, so it sets no status; the review
# reads it to tell a failure of the change from one main has too, and people read it to see what is
# broken in what was shipped.

BASELINE_HOURS = 20
BASELINE_KEEP_HOURS = 72  # main's failures here are used to sort a result's failures this long (known_failures)


def baseline_file(label: str) -> Path:
    """Where main's failing rows in this Archicad ("30 GER") wait for the pull requests' results."""
    return host.state_dir() / f"baseline-AC{re.sub(r'[^A-Za-z0-9]+', '-', str(label)).strip('-')}.json"


def remember_baseline(label: str, sha: str, rows: list[dict]) -> None:
    """Keeps which rows main failed in this Archicad (version and language, archicad_label), so a pull
    request's result here says which failures are new with its change and which main has too (#4003)."""
    data = {"label": str(label), "sha": sha, "time": time.time(),
            "failing": sorted(list(row_key(r)) for r in rows if r["ok"] is False)}
    try:
        baseline_file(label).write_text(json.dumps(data, indent=1), encoding="utf-8")
    except OSError:
        pass  # the next result is posted without telling new from known


def known_failures(label: str) -> set[tuple[str, str, str]] | None:
    """The rows main failed in this Archicad at its last baseline here (remember_baseline), or None when
    there is none from the last BASELINE_KEEP_HOURS: then a result does not tell new from known."""
    try:
        data = json.loads(baseline_file(label).read_text(encoding="utf-8"))
        if time.time() - float(data["time"]) > BASELINE_KEEP_HOURS * 3600:
            return None
        return {tuple(map(str, key)) for key in data["failing"] if len(key) == 3}
    except (OSError, ValueError, KeyError, TypeError):
        return None


def prepare_baseline(gh: GitHub, cfg: dict, ac: dict, login: str, work: Path, retest: bool = False,
                     control: Control = NO_CONTROL) -> tuple[dict | None, dict | None]:
    """What a test of main needs, fetched to work: (None, {"target", "sha", "checks", "build"}); or (the outcome that
    says why there is nothing to test, None); (None, None) without the issue."""
    issue = gh.baseline_issue()
    if issue is None:
        return None, None
    target = {"number": issue["number"], "title": issue.get("title", "main"), "head": {"sha": ""}}
    run = gh.main_build(ac["version"])
    if run is None:
        return outcome(target, ac, "skipped", f"main: no finished AC{ac['version']} {host.PLATFORM} build of main"), None
    sha = target["head"]["sha"] = run["head_sha"]
    if not retest:
        mine = [c for c in gh.reports(issue["number"])
                if c["user"]["login"] == login and c["body"].startswith(f"{RESULT_MARKER} AC{ac_id(ac)} ")]
        if any(f" build {sha[:7]} " in c["body"] for c in mine):
            return outcome(target, ac, "skipped", f"main: already reported for {sha[:7]}"), None
        if mine and hours_since(mine[-1]["created_at"]) < BASELINE_HOURS:
            return outcome(target, ac, "skipped", f"main: tested here less than {BASELINE_HOURS} hours ago"), None
        if why := remembered_untested(sha, ac_id(ac)):
            return outcome(target, ac, "skipped", f"main: nothing to test in {sha[:7]} ({why})"), None
    control.report(phase="downloading", number=issue["number"], ac=ac["version"])
    checks = gh.check_files(0, sha, cfg.get("checkFolder", DEFAULTS["checkFolder"]), work, True)
    if not checks:
        return outcome(target, ac, "skipped", "main: no check files"), None
    build = gh.run_artifact(run["id"], ac["version"], work)
    if build is None:
        return outcome(target, ac, "skipped", f"main: the AC{ac['version']} build of {sha[:7]} has expired"), None
    return None, {"target": target, "sha": sha, "checks": checks, "build": build}


def finish_baseline(gh: GitHub, ac: dict, post: bool, job: dict, rows: list[dict], version: str, label: str,
                    note: str = "") -> dict:
    """Keeps and posts the rows of a test of main."""
    target, sha, issue = job["target"], job["sha"], job["target"]["number"]
    if not any(r["ok"] is not None for r in rows):
        reason = "; ".join(sorted({str(r["detail"]) for r in rows}) or ["no rows"])[:200]
        remember_untested(sha, ac_id(ac), reason)
        return outcome(target, ac, "skipped", "main: nothing was tested: " + reason)
    remember_baseline(label, sha, rows)
    remember_seconds(rows)
    body = report(rows, label, version, sha, template_name(ac))
    kept = ""
    if post:
        try:
            gh.comment(issue, comment_body(rows, label, version, sha, template=template_name(ac), note=note))
        except NotPosted as exc:
            remember_untested(sha, ac_id(ac), f"its result was {exc}")
            kept = f" - {exc}"
    return outcome(target, ac, "tested", "main: " + body.splitlines()[0] + kept, rows, body, label)


def test_baseline(gh: GitHub, cfg: dict, ac: dict, login: str, post: bool, retest: bool = False,
                  control: Control = NO_CONTROL) -> dict | None:
    """Tests main's newest build with every check and posts it on the baseline issue; None without that issue.
    With several Archicads at once they share its checks instead (runner_parallel.MainInParts)."""
    with tempfile.TemporaryDirectory() as tmp:
        result, job = prepare_baseline(gh, cfg, ac, login, Path(tmp), retest, control)
        if job is None:
            return result
        rows, version, label = run_installed(ac, job["build"], job["checks"], control)
    return finish_baseline(gh, ac, post, job, rows, version, label)


def seconds_file() -> Path:
    return host.state_dir() / "check-seconds.json"


def remember_seconds(rows: list[dict]) -> None:
    """Keeps how long each check file took in this test of main, to share the next one out evenly."""
    try:
        seconds_file().write_text(json.dumps({**known_seconds(), **check_seconds(rows)}), encoding="utf-8")
    except OSError:
        pass


def known_seconds() -> dict[str, float]:
    try:
        data = json.loads(seconds_file().read_text(encoding="utf-8"))
        return {str(k): float(v) for k, v in data.items()}
    except (OSError, ValueError, TypeError, AttributeError):
        return {}


FAILS_IN = re.compile(r"\b(?:AC|Archicad[ \t]?)(\d{2})\b", re.I)


def failing_versions(issue: dict) -> set[str]:
    """The Archicad versions a test-blocker issue says it fails on: those its title names ("fails on main in
    Archicad 28 GER, Archicad 30 GER", "(AC30 GER)"), or, when the title names none (baseline_failures.py cuts
    a long one), those of the first line of text in its body ("fails on `main` itself in Archicad 30 GER: ...",
    "Result: `tapir-test: AC29 GER FAIL ...`"). Later lines are not read: they also say where it passes."""
    named = set(FAILS_IN.findall(issue.get("title") or ""))
    if not named:
        line = next((text for text in (issue.get("body") or "").splitlines()
                     if text.strip() and not text.strip().startswith("<!--")), "")
        named = set(FAILS_IN.findall(line))
    return named


def fixed_issues(pull: dict) -> set[int]:
    """The issues a pull request fixes: those its body closes ("Fixes #12") and the one its claude/issue-<n>-
    branch was written for (a part of a split issue says "Part 1 of 3 of #12" instead)."""
    named = {int(n) for n in re.findall(r"\b(?:fix(?:e[sd])?|close[sd]?|resolve[sd]?)\s+#(\d+)",
                                        pull.get("body") or "", re.I)}
    branch = re.match(r"claude/issue-(\d+)-", str((pull.get("head") or {}).get("ref") or ""))
    if branch:
        named.add(int(branch.group(1)))
    return named


def fixes_blocker(pull: dict, blockers=frozenset()) -> bool:
    """A pull request that fixes an open test-blocker issue: the pull requests that issue parked wait for
    it, so it is tested first."""
    return any(n in blockers for n in fixed_issues(pull))


def blocker_versions(pull: dict, blockers=frozenset()) -> set[str] | None:
    """The Archicad versions the open test-blocker issues a pull request fixes fail on, or None when it fixes
    none or one of them names no version (then it is tested on every version, as before)."""
    fixed = [n for n in sorted(fixed_issues(pull)) if n in blockers]
    if not fixed:
        return None
    named: set[str] = set()
    for n in fixed:
        versions = blockers.get(n) if isinstance(blockers, dict) else None
        if not versions:
            return None
        named |= set(versions)
    return named


# --- trying a change by hand -------------------------------------------------------------------
# Some changes no JSON check can test: a dialog, the palette, a menu (the Share dialog of #3373). A pull
# request labelled 'needs-try' ("tryLabel") says in its body how to try it, under a heading such as
# "## Try it in Archicad". 'try' (or 'Try selected by hand' in the window) loads its build into an
# Archicad the tester sees, also when tests run hidden, with an empty project; shows those steps; waits
# until the tester quits that Archicad; puts their own Tapir back; and posts what they found as a
# `tapir-try:` line with their words. That line sets no commit status (archicad_test_status.yml reads
# only `tapir-test:`), and starts a review only when it says PROBLEM. Nothing runs by itself: a try
# always starts with the tester's click.

TRY_HEADING = re.compile(r"^(#{1,6})\s+(.*\btry\b.*|.*\btest(ing)?\b.*\b(in archicad|by hand)\b.*|how to test\b.*)$", re.I)
TRY_NOTE_LIMIT = 4000
TRY_POLL = 5.0  # seconds between two looks at whether the tester has quit Archicad


def try_steps(body: str | None) -> str:
    """The part of a pull request's body that says how to try it by hand: the first heading with "try" in
    it (or "how to test", "test in Archicad", "test by hand") up to the next heading of the same or a
    higher level; "" when the body has none."""
    lines = (body or "").replace("\r\n", "\n").split("\n")
    for start, line in enumerate(lines):
        head = TRY_HEADING.match(line.strip())
        if not head:
            continue
        level, taken = len(head.group(1)), []
        for line_after in lines[start + 1:]:
            other = re.match(r"^(#{1,6})\s", line_after.strip())
            if other and len(other.group(1)) <= level:
                break
            taken.append(line_after)
        text = re.sub(r"<!--.*?-->", "", "\n".join(taken), flags=re.S).strip()
        if text:
            return text
    return ""


def try_comment(works: bool, label: str, tapir_version: str, sha: str, note: str, login: str = "") -> str:
    """What a person found trying a pull request's build by hand. The first line is read like a check's
    result (already_reported, the Last column): tapir-try: AC29 INT WORKS build 1a2b3c4 tapir 1.7.1"""
    first = f"{TRY_MARKER} AC{label} {'WORKS' if works else 'PROBLEM'} build {sha[:7]} tapir {tapir_version}"
    who = f"@{login} tried" if login else "Tried"
    lines = [first, "", f"{who} this pull request's build by hand in Archicad {label}, on {host.PLATFORM}: "
             + ("it works as described." if works else "**something does not work as described.**")]
    note = note.strip()[:TRY_NOTE_LIMIT]
    if note:
        lines += [""] + ["> " + line if line.strip() else ">" for line in note.splitlines()]
    return "\n".join(lines + ["", posted_by(tried=True)])


def try_version(cfg: dict, built: list[str], wanted: str | None = None) -> dict:
    """The Archicad to try in: the one asked for, else the newest configured one the build check built for."""
    if wanted:
        return pick_archicads(cfg, [wanted])[0]
    usable = [ac for ac in cfg["archicads"] if str(ac["version"]) in built]
    if not usable:
        mine = ", ".join("AC" + str(a["version"]) for a in cfg["archicads"]) or "none configured"
        raise RuntimeError(f"no build for your Archicad ({mine}); built: {'AC' + ', AC'.join(built) if built else 'nothing yet'}")
    return max(usable, key=lambda ac: version_tuple(str(ac["version"])))


def try_installed(ac: dict, build: Path, control: Control = NO_CONTROL,
                  on_ready: Callable[[str, str], None] | None = None) -> dict:
    """Load the build, start an Archicad the tester sees with an empty project, wait until the tester has
    quit it, put their Tapir back. Returns {"label", "version", "crashed"}. on_ready(label, version) is
    called once Archicad answers. Stop now closes that Archicad as it does a test's."""
    ac = dict(ac, hidden=False)  # the tester has to see and use it
    install = Installation(ac)
    exe = ac["archicadExe"]
    reporters = crash_reporters(exe)
    control.check()
    own = install.own_version()
    control.report(phase="installing")
    install.install(build)
    control.report(tapir={"ac": ac_id(ac), "own": own, "test": addon_version(build) or "?"})
    tapir: Tapir | None = None
    try:
        control.report(phase="starting")
        tapir = install.start(control)
        label = archicad_label(tapir)
        try:
            version = tapir("GetAddOnVersion", {}, DEFAULT_TIMEOUT).get("version", "?")
        except TapirError:
            version = addon_version(build) or "?"
        if on_ready:
            on_ready(label, version)
        while install.started():  # as long as the tester likes; a report a minute tells the window it still moves
            control.report(phase="trying")
            wait_for(lambda: not install.started(), 60, TRY_POLL, control)
        return {"label": label, "version": version, "crashed": crash_reporter_running(exe, reporters)}
    except Stopped:
        control.report(phase="closing")
        how = install.close_now(tapir)
        raise Stopped(f"stopped by you; {how}") from None
    finally:
        if not archicad_running(exe):
            control.report(phase="restoring")
            install.restore()
            install.put_away_autosave()
            control.report(tapir={"ac": ac_id(ac), "own": own, "test": None})


def try_pull(gh: GitHub, cfg: dict, pull: dict, ac: dict, control: Control = NO_CONTROL,
             on_ready: Callable[[str, str], None] | None = None) -> dict:
    """Try one pull request's build by hand (try_installed). Returns an outcome: "tried", with "version" and
    "crashed", or "skipped" with the reason. Posts nothing: what the tester found is posted by post_try."""
    number, sha = pull["number"], pull["head"]["sha"]
    owner = fork_owner(cfg, pull)
    if not fork_trusted(cfg, pull):
        return outcome(pull, ac, "skipped", f"branch is in {owner}'s fork (add it to trustedForks to try it)")
    if archicad_running(ac["archicadExe"]):
        return outcome(pull, ac, "skipped", f"Archicad {ac['version']} is open: quit it first, the build is loaded "
                                            "only into an Archicad the runner starts")
    waiting = autosave_folders(ac)
    if waiting:
        return outcome(pull, ac, "skipped", autosave_note(ac, waiting))
    with tempfile.TemporaryDirectory() as tmp:
        control.report(phase="downloading", number=number, ac=ac["version"])
        build = gh.build_artifact(sha, ac["version"], Path(tmp))
        if build is None:
            return outcome(pull, ac, "skipped", f"no finished AC{ac['version']} build for {sha[:7]} "
                                                "('Ask for a build', or 'test' explains why)")
        found = try_installed(ac, build, control, on_ready)
    result = outcome(pull, ac, "tried", f"tried in AC{found['label']}", label=found["label"])
    result.update(version=found["version"], crashed=found["crashed"])
    return result


def post_try(gh: GitHub, result: dict, works: bool, note: str, login: str = "") -> str:
    """Posts what the tester found on the pull request; returns the comment."""
    body = try_comment(works, result["label"], result.get("version", "?"), result["sha"], note, login)
    gh.comment(result["number"], body)
    return body


def try_command(cfg: dict, number: int, wanted: str | None, post: bool,
                ask: Callable[[str], str] = input, say: Callable[[str], None] = print) -> int:
    """'try <number>': the console's way through try_pull and post_try."""
    token = get_token(cfg)
    if not token:
        raise RuntimeError("no GitHub token: run 'setup' first")
    gh = GitHub(cfg["repo"], token, cfg.get("neverPost"))
    restore_all(cfg, say)
    pull = gh.pull(number)
    ac = try_version(cfg, gh.built_versions(pull["head"]["sha"]), wanted)
    url = f"https://github.com/{cfg['repo']}/pull/{number}"
    steps = try_steps(pull.get("body"))
    say(f"#{number} {pull.get('title', '')}\n{url}\n")
    say("How to try it, from the pull request:\n\n" + steps + "\n" if steps else
        "The pull request does not say how to try it (no 'Try it' heading): read what it changes on GitHub.\n")
    say(f"Starting Archicad {ac['version']} with an empty project and this pull request's build. "
        "Try the change, then quit Archicad (don't save): your own Tapir comes back.")
    result = try_pull(gh, cfg, pull, ac, on_ready=lambda label, version: say(
        f"Archicad {label} is ready with Tapir {version}. Quit it when you are done."))
    if result["state"] != "tried":
        say(format_outcome(result, True))
        return 2
    say("Your own Tapir is back." + (" Archicad crashed (a crash report is open): say so below." if result["crashed"] else ""))
    answer = ask("Did it work as the pull request says? [y]es / [n]o / Enter to post nothing: ").strip().lower()
    if answer[:1] not in ("y", "n"):
        say("Nothing posted.")
        return 0
    note = ask("What did you do and see? One line, or Enter for nothing: ")
    if not post:
        say(try_comment(answer.startswith("y"), result["label"], result["version"], result["sha"], note, gh.login()))
        return 0
    post_try(gh, result, answer.startswith("y"), note, gh.login())
    say(f"Posted on {url}")
    return 0


def as_it_is_now(gh: GitHub, pull: dict) -> tuple[dict | None, str]:
    """The pull request as GitHub has it now, or None and why it is not tested. A pass tests one Archicad version
    after the other and can take hours, and the list it read at its start goes stale meanwhile: a head pushed since
    makes a result for the old one count for nothing (#3835 was tested at ccab30d an hour after 74bea3e replaced it),
    and a pull request merged since needs none (#3800, 9 Dec). When GitHub does not answer, the list's copy is used."""
    try:
        fresh = gh.pull(pull["number"])
    except (OSError, ValueError, KeyError, RuntimeError):
        return pull, ""
    if not isinstance(fresh, dict) or not isinstance(fresh.get("head"), dict):
        return pull, ""
    if fresh.get("state") != "open":
        return None, "merged since the pass began" if fresh.get("merged_at") else "closed since the pass began"
    return fresh, ""


def select_pulls(gh: GitHub, cfg: dict, numbers: list[int] | None, every_open: bool) -> list[dict]:
    if numbers:
        return [gh.pull(n) for n in numbers]
    if every_open:
        return [p for p in gh.open_pulls() if not p.get("draft")]
    return gh.pulls_to_test(cfg.get("label", "needs-test"))


def run_pass(cfg: dict, post: bool, numbers: list[int] | None = None, every_open: bool = False,
             versions: list[str] | None = None, every: bool = False, retest: bool = False,
             log: Callable[[str], None] = print, as_brief: bool = False,
             stop: Callable[[], bool] = lambda: False, control: Control = NO_CONTROL, at_once: int = 1,
             hot_swap: bool = False) -> list[dict]:
    """Tests the chosen pull requests on the chosen Archicads; logs one entry per pull request and version.
    stop() ends the pass after the current test; control.stop_now() ends the current test itself. at_once: how
    many pull requests are tested at the same time, each in an Archicad of its own (runner_parallel). hot_swap: an
    Archicad stays open for the next test (runner_hotswap)."""
    import runner_ahead
    token = get_token(cfg)
    if not token:
        raise RuntimeError("no GitHub token: run 'setup', or set " + cfg.get("tokenEnv", "TAPIR_RUNNER_TOKEN")
                           + " (classic token with the public_repo scope: download builds, post comments)")
    gh = GitHub(cfg["repo"], token, cfg.get("neverPost"))
    login = gh.login()
    restore_all(cfg, log)
    pulls = select_pulls(gh, cfg, numbers, every_open)
    # The combined build first: its members wait for it (see test_bundle), unless chosen by number.
    bundles = {p["number"]: b for p in pulls if (b := bundle_manifest(cfg, p))}
    # Then what fixes a test blocker, as the pull requests that blocker parked wait for it.
    try:
        blockers = gh.open_blockers()
    except (OSError, ValueError, KeyError, TypeError):
        blockers = {}
    # Then the oldest: GitHub lists the newest first, and what is tested first is merged first, so the older ones
    # were left behind and got merge conflicts with the newer.
    pulls = sorted(pulls, key=lambda p: (p["number"] not in bundles, not fixes_blocker(p, blockers), p["number"]))
    members_wait = bool(bundles) and not numbers and not every_open
    states = {n: gh.build_state(b["sha"])["state"] for n, b in bundles.items()} if members_wait else {}
    if not as_brief:
        log(f"{len(pulls)} pull request(s) to look at")
    results: list[dict] = []
    chosen = pick_archicads(cfg, versions)
    # The versions that can test now: a pull request's plan (plan_versions) is made from them, so one that
    # needs a single Archicad does not wait for one that is open or shows its crash recovery.
    ready = [ac for ac in chosen if not archicad_running(ac["archicadExe"]) and not autosave_folders(ac)] or chosen
    plans: dict[tuple[int, str], tuple[list[str], str]] = {}
    tested: set[tuple[int, str, str]] = set()  # (number, head, version) tested ahead of the versions' round
    failed: dict[int, list[str]] = {}  # number -> the versions its previous head failed on (failed_before)

    def plan(pull: dict) -> tuple[list[str], str]:
        """The versions this head is tested on, in the order they are tested (their place in results): first
        those its previous head failed on, then the rest in the pass's order."""
        key = (pull["number"], pull["head"]["sha"])
        if key not in plans:
            if every:  # --every-check: tested on every version, as asked
                own, why = unique_versions(ready), ""
            else:
                try:
                    planned, why = plan_versions(gh, cfg, pull, ready, blockers)
                    own = unique_versions(planned)
                except (OSError, ValueError, KeyError, RuntimeError):
                    own, why = unique_versions(ready), ""
            first = [v for v in own if v in failed.get(pull["number"], [])]
            plans[key] = (first + [v for v in own if v not in first], why)
        return plans[key]

    def one(index_in_list: int, ac: dict, place: tuple[int, int], control: Control = control) -> str:
        """Tests one pull request on one version and logs it: "next", or "return" (stopped) or "break" (this
        Archicad can test nothing more in this pass)."""
        pull, gone = as_it_is_now(gh, pulls[index_in_list])
        if pull is None:
            result = outcome(pulls[index_in_list], ac, "skipped", gone)
            results.append(result)
            log(format_outcome(result, as_brief))
            return "next"
        pulls[index_in_list] = pull
        if (pull["number"], pull["head"]["sha"], ac_id(ac)) in tested:
            return "next"  # tested on this version before the round, as its previous head failed here
        if pull["number"] in bundles and pull["head"]["sha"] != bundles[pull["number"]]["sha"]:
            # the combined build was made again since the pass began: test the new one, once its body names it
            remade = bundle_manifest(cfg, pull)
            if remade is None:
                result = outcome(pull, ac, "skipped", "the combined build is being made again")
                results.append(result)
                log(format_outcome(result, as_brief))
                return "next"
            bundles[pull["number"]] = remade
            if members_wait:
                states[pull["number"]] = gh.build_state(remade["sha"])["state"]
        try:
            if pull["number"] in bundles:
                result = test_bundle(gh, cfg, pull, bundles[pull["number"]], ac, login, post, every, retest, control,
                                     place, blockers, unique_versions(ready))
            elif members_wait and (why := waits_for_bundle(gh, cfg, pull, list(bundles.values()), states, ac, login)):
                result = outcome(pull, ac, "skipped", why)
            elif not retest and (failed := failed_already(gh, pull["head"]["sha"], ac_language(ac))):
                result = outcome(pull, ac, "skipped", f"{pull['head']['sha'][:7]} already failed the Archicad test on "
                                 f"{', '.join(failed)}; its next commit is tested again")
            else:
                key = (pull["number"], pull["head"]["sha"])
                if key not in plans and not retest and nothing_to_test(gh, key, ac, login):
                    # nothing to test on this version: test_pull says so, without a plan to fetch
                    result = test_pull(gh, cfg, pull, ac, login, post, every, retest, control, place)
                    results.append(result)
                    log(format_outcome(result, as_brief))
                    return "next"
                own, why = plan(pull)
                if str(ac["version"]) not in own:
                    result = outcome(pull, ac, "skipped", f"not needed on AC{ac['version']}: {why or 'not ready when the pass began'}")
                else:
                    result = test_pull(gh, cfg, pull, ac, login, post, every, retest, control,
                                       (own.index(str(ac["version"])) + 1, len(own)))
        except Stopped as exc:
            result = outcome(pull, ac, "stopped", f"{exc}; your add-on is back"
                             + ("" if getattr(exc, "posted", None) else ", nothing was posted"))
            results.append(result)
            log(format_outcome(result, as_brief))
            return "return"
        except (RuntimeError, TapirError, urllib.error.URLError) as exc:
            # This Archicad is in no state to test (a dialog it shows at start, such as the project
            # recovery after a crash, #3850; an add-on it did not take back): the rest of its pull
            # requests wait for the next pass, and the next Archicad version is tested. Ending the
            # whole pass here left every result at "(1 of 3 versions)", and auto-merge waited
            # BOT_TEST_LAST_VERSION_HOURS for versions that never came.
            result = outcome(pull, ac, "error", f"stopped - {exc}")
            results.append(result)
            log(format_outcome(result, as_brief))
            return "break"
        results.append(result)
        log(format_outcome(result, as_brief))
        return "next"

    def baseline(ac: dict, control: Control = control) -> bool:
        """Main itself first on this version (see test_baseline); not when pull requests were chosen. False
        when the pass stops."""
        if numbers or every_open:
            return True
        if stop() or control.abort.is_set():
            return False
        try:
            result = test_baseline(gh, cfg, ac, login, post, retest, control)
        except Stopped as exc:
            result = outcome({"number": 0, "head": {"sha": ""}}, ac, "stopped", f"main: {exc}; your add-on is back")
            results.append(result)
            log(format_outcome(result, as_brief))
            return False
        except (RuntimeError, TapirError, urllib.error.URLError) as exc:
            # A problem with main's build does not keep the pull requests from being tested.
            result = outcome({"number": 0, "head": {"sha": ""}}, ac, "error", f"main: stopped - {exc}")
        if result is not None:
            results.append(result)
            log(format_outcome(result, as_brief))
        return True

    def can_test(ac: dict, say: bool) -> bool:
        if archicad_running(ac["archicadExe"]):
            if say:
                log(f"AC{ac['version']} is open - skipped (the runner only works while it is closed; "
                    "'check' runs against an open one)")
            return False
        waiting = autosave_folders(ac)
        if waiting:
            if say:
                log(f"AC{ac['version']} skipped: {autosave_note(ac, waiting)}")
            return False
        return True

    # A head whose previous head failed on a version is tested there first, ahead of the versions' round: a fix
    # that does not work fails within minutes, not hours later when the pass reaches that version, and the
    # fix round after it starts sooner. Each test is an Archicad session of its own, so the order costs nothing.
    if not retest and not every:
        for pull in pulls:
            if pull["number"] not in bundles:
                try:
                    failed[pull["number"]] = failed_before(gh.reports(pull["number"]), pull["head"]["sha"])
                except (OSError, ValueError, KeyError, RuntimeError):
                    pass
    places = {ac_id(ac): (index, len(chosen)) for index, ac in enumerate(chosen, 1)}

    def side_by_side(acs: list[dict]) -> None:
        """The pass with several Archicads at once: main and the combined build first, then the pull requests, those
        whose previous head failed ahead. A pull request's own versions stay one after the other, in their order:
        its results say "1 of 2 versions", and auto-merge takes the last one as the end. The members of a combined
        build that this pass tests wait until it is done, as they need a test of their own only if it fails them."""
        off: set[str] = set()  # the Archicads that can test nothing more in this pass

        def of_pull(index_in_list: int) -> Callable[[Control], None]:
            def job(own: Control) -> None:
                with ahead.test_of(pulls[index_in_list]["number"]):
                    versions_of(index_in_list, own)
            return job

        def versions_of(index_in_list: int, own: Control) -> None:
            for ac in acs:
                if ac_id(ac) in off:
                    continue
                if stop() or own.abort.is_set():
                    return
                # A combined build's results go to many pull requests, and it runs for long: a fresh start.
                own.fresh = pulls[index_in_list]["number"] in bundles
                action = one(index_in_list, ac, places[ac_id(ac)], own)
                if action == "return":
                    return
                if action == "break":
                    off.add(ac_id(ac))

        def ahead_of(order: list[int]) -> runner_ahead.Ahead:
            return runner_ahead.Ahead(gh, [pulls[i] for i in order], acs, fetch_ahead, at_once)

        members = {int(n) for b in bundles.values() for n in b["members"]} if members_wait else set()
        numbered = list(range(len(pulls)))
        numbered.sort(key=lambda i: (pulls[i]["number"] not in bundles, not failed.get(pulls[i]["number"])))
        waiting = [i for i in numbered if pulls[i]["number"] in members and pulls[i]["number"] not in bundles]
        def of_main(ac: dict) -> Callable[[Control], None]:
            def job(own: Control) -> None:
                own.fresh = True  # what every other result is measured by
                baseline(ac, own)
            return job

        def main_shared(ac: dict) -> runner_parallel.MainInParts:
            return runner_parallel.MainInParts(
                group.at_once, ac, lambda work, own: prepare_baseline(gh, cfg, ac, login, work, retest, own),
                lambda *tested: finish_baseline(gh, ac, post, *tested), main_done)

        def main_done(result: dict) -> None:
            results.append(result)
            log(format_outcome(result, as_brief))

        group = runner_parallel.Group(at_once, hot_swap, log)
        shared = [main_shared(ac) for ac in acs] if group.at_once > 1 and not numbers and not every_open else []
        mains = [m.part for m in shared for _ in range(group.at_once)] if shared else [of_main(ac) for ac in acs]
        try:
            with ahead_of([i for i in numbered if i not in waiting]) as ahead:
                runner_parallel.run_jobs(mains + [of_pull(i) for i in numbered if i not in waiting], group, control, stop)
            with ahead_of(waiting) as ahead:
                runner_parallel.run_jobs([of_pull(i) for i in waiting], group, control, stop)
        finally:
            for m in shared:
                m.close()
            group.close_open()
            for ac in acs:
                runner_parallel.OwnArchicad(ac, group, 0).put_away_autosave()
            if hot_swap:
                runner_hotswap.delete_old_copies(set(processes()))

    def fetch_ahead(pull: dict, ac: dict) -> bool:
        """Whether this pass will most likely test this pull request on this version, so its build is worth fetching
        before its turn (runner_ahead). The test itself still decides, on what GitHub says then."""
        named, _ = target_versions(pull, blockers)
        key = (pull["number"], pull["head"]["sha"])
        return (fork_trusted(cfg, pull) and (not named or str(ac["version"]) in named)
                and (retest or not nothing_to_test(gh, key, ac, login))
                and (retest or not failed_already(gh, key[1], ac_language(ac)))
                and not (members_wait and pull["number"] not in bundles
                         and waits_for_bundle(gh, cfg, pull, list(bundles.values()), states, ac, login)))

    if at_once > 1 or hot_swap:
        import runner_hotswap
        import runner_parallel
        beside = [ac for ac in chosen if runner_parallel.possible(ac) and (at_once > 1 or runner_hotswap.possible(ac))]
        chosen = [ac for ac in chosen if ac not in beside]
        for ac in chosen:
            log(f"AC{ac_id(ac)}: tested one at a time, each in a fresh Archicad (its settings name no \"addonFile\", or "
                "hot swapping is not set up for it)")
        able = [ac for ac in beside if can_test(ac, True)]
        if able:
            side_by_side(able)
        if stop() or control.abort.is_set():
            return results

    for ac in chosen:
        first = [i for i, p in enumerate(pulls) if str(ac["version"]) in failed.get(p["number"], [])]
        if not first or not can_test(ac, False):
            continue
        if not baseline(ac):
            return results
        for index_in_list in first:
            if stop() or control.abort.is_set():
                return results
            count = len(results)
            action = one(index_in_list, ac, (1, len(places)))
            if any(x["state"] == "tested" for x in results[count:]):
                # the head it tested, which may be newer than the one the pass began with; one it did not test
                # (it waits for the combined build, or was reported already) is looked at again in the round
                tested.add((pulls[index_in_list]["number"], pulls[index_in_list]["head"]["sha"], ac_id(ac)))
            if action == "return":
                return results
            if action == "break":
                break

    for ac in chosen:
        place = places[ac_id(ac)]  # the combined build's results say where they stand in the pass (place_note)
        if not can_test(ac, True):
            continue
        if not baseline(ac):
            return results
        with runner_ahead.Ahead(gh, pulls, [ac], fetch_ahead, 1) as ahead:
            for index_in_list in range(len(pulls)):
                if stop() or control.abort.is_set():
                    return results
                with ahead.test_of(pulls[index_in_list]["number"]):
                    action = one(index_in_list, ac, place)
                if action == "return":
                    return results
                if action == "break":
                    break
    return results


def failed_before(reports: list[dict], head: str) -> list[str]:
    """The Archicad versions on which the latest result of a pull request, by anyone, failed for an older head
    and this head has no result yet: where its fix is tested first (run_pass)."""
    latest: dict[str, tuple[str, str]] = {}
    for comment in reports if isinstance(reports, list) else []:
        match = re.match(rf"^{re.escape(RESULT_MARKER)} AC(\d+)(?: [A-Z]{{2,5}})? (PASS|FAIL) \S+ build ([0-9a-f]{{7,40}})",
                         comment.get("body") or "")
        if match:
            latest[match.group(1)] = (match.group(2), match.group(3))
    return sorted((version for version, (verdict, build) in latest.items()
                   if verdict == "FAIL" and not head.startswith(build)), key=int)


def pull_rows(cfg: dict, every_open: bool = True,
              on_row: Callable[[dict, int, int], None] | None = None) -> list[dict]:
    """Per open pull request: where its branch is, its checks, its builds and the last reports."""
    token = get_token(cfg)
    if not token:
        raise RuntimeError("no GitHub token yet: run 'python tapir_test_runner.py setup' (GitHub allows only 60 requests an hour without one)")
    gh = GitHub(cfg["repo"], token, cfg.get("neverPost"))
    pulls = select_pulls(gh, cfg, None, every_open)

    def basic(pull: dict) -> dict:
        owner = fork_owner(cfg, pull)
        trusted = fork_trusted(cfg, pull)
        labels = [lb["name"] for lb in pull.get("labels", [])]
        return {"number": pull["number"], "title": pull["title"], "sha": pull["head"]["sha"][:7],
                "branch": "own" if not owner else owner + (" (trusted)" if trusted else " fork"),
                "testable": bool(trusted), "labels": ",".join(labels) or "-",
                "try": cfg.get("tryLabel", DEFAULTS["tryLabel"]) in labels,
                "every": False, "related": None,
                "checks": None, "builds": None, "build": None, "last": None, "results": None, "again": ""}

    def detail(pull: dict) -> dict:
        row = basic(pull)
        try:
            build = gh.build_state(pull["head"]["sha"])
        except OSError:  # one slow or refused answer about one build does not empty the whole list
            build = {"state": "unknown", "versions": []}
        reports = [c["body"] for c in gh.reports(pull["number"])]
        chosen = selection(gh, cfg, pull, cfg.get("checkFolder", DEFAULTS["checkFolder"]))
        results = [last_result(body, pull["head"]["sha"]) for body in reports]
        row.update(checks=len(chosen["own"]), related=len(chosen["related"]), every=chosen["every"],
                   builds=build["versions"], build=build["state"], last=results[-2:], results=results,
                   again=again_text(reports, pull["head"]["sha"],
                                    cfg.get("label", DEFAULTS["label"]) in row["labels"].split(","), bool(row["try"])))
        return row

    rows = {p["number"]: basic(p) for p in pulls}
    if on_row:
        for row in rows.values():
            on_row(row, 0, len(rows))
    # three or four requests per pull request: in parallel, or a hundred open ones take minutes
    with ThreadPoolExecutor(max_workers=8) as pool:
        for done, future in enumerate(as_completed([pool.submit(detail, p) for p in pulls]), 1):
            row = future.result()
            rows[row["number"]] = row
            if on_row:
                on_row(row, done, len(pulls))
    return [rows[p["number"]] for p in pulls]


def result_sha(body: str) -> str:
    """The commit a posted result is for, as its first line names it ("build 1a2b3c4"); "" without one."""
    first = body.splitlines()[0] if body else ""
    found = re.search(r" build ([0-9a-f]{7,40})\b", first)
    return found.group(1)[:7] if found else ""


def last_result(body: str, head: str = "") -> str:
    """A posted result's first line for the Last column: "AC28 GER PASS 12/12 ...", or "tried AC29 INT WORKS ...";
    with the pull request's head, one for an earlier commit says so, as it no longer counts."""
    first = body.splitlines()[0] if body else ""
    if first.startswith(TRY_MARKER):
        text = "tried " + first.removeprefix(TRY_MARKER).strip()
    else:
        text = first.removeprefix(RESULT_MARKER).strip()
    sha = result_sha(body)
    return text + (" (older commit)" if head and sha and sha != head[:7] else "")


def again_text(reports: list[str], head: str, to_test: bool, to_try: bool) -> str:
    """Why a pull request needs a tester again: it was tested or tried, and has a newer commit since, which no
    result is for yet (a fix of the bot, or main merged in). A result counts only for the commit it names, so
    such a change waits until someone tests or tries it again. "" when nothing is due again."""
    def due(marker: str) -> bool:
        shas = [result_sha(b) for b in reports if b.startswith(marker)]
        return bool(shas) and head[:7] not in shas
    return "; ".join(text for wanted, marker, text in (
        (to_try, TRY_MARKER, "try again: new commit since the last try"),
        (to_test, RESULT_MARKER, "test again: new commit since the last test")) if wanted and due(marker))


BUILD_WORDS = {"building": "building ...", "waiting": "waits for approval", "failed": "build failed", "none": "none yet",
               "unknown": "could not ask GitHub"}


def builds_text(row: dict) -> str:
    """The Builds column: the Archicad versions built, or what the build is doing."""
    if row.get("builds"):
        return "AC" + ",".join(row["builds"])
    return BUILD_WORDS.get(row.get("build") or "none", "none yet")


def list_pulls(cfg: dict, every_open: bool = True) -> list[str]:
    return [f"#{p['number']} {p['branch']} | {p['sha']} | labels {p['labels']} | checks {p['checks']}"
            f" | builds {builds_text(p)}"
            f" | last {'; '.join(p['last']) if p['last'] else '-'}"
            + (f" | {p['again']}" if p.get("again") else "") + f" | {p['title'][:60]}"
            for p in pull_rows(cfg, every_open)]


def uninstall(config_path: Path) -> int:
    """Everything the runner put on this computer goes, after the tester's own add-on is back."""
    if config_path.exists():
        cfg = dict(DEFAULTS, **json.loads(config_path.read_text(encoding="utf-8")))
        if any(Installation(ac).pending() and archicad_running(ac["archicadExe"]) for ac in cfg["archicads"]):
            raise RuntimeError("a test build is still loaded in an open Archicad; close Archicad, then uninstall again")
        restore_all(cfg)
    print(f"GitHub token removed from {host.TOKEN_STORE}" if host.delete_token() else "no stored GitHub token")
    if os.name == "nt":
        task = subprocess.run(["schtasks", "/delete", "/f", "/tn", "TapirTestRunner"], capture_output=True, text=True)
        print("logon task removed" if task.returncode == 0 else "no logon task")
    folder = host.state_dir()
    shutil.rmtree(folder, ignore_errors=True)
    print(f"removed {folder}")
    if config_path.exists() and folder not in config_path.parents:
        config_path.unlink()
        print(f"removed {config_path}")
    print("Done. You can delete the runner's folder too. Revoke the token on https://github.com/settings/tokens")
    return 0


def expand(patterns: list[str]) -> list[Path]:
    return [Path(f) for pattern in patterns for f in sorted(glob.glob(pattern))]


def local_checks() -> list[str]:
    """The check folder of the checkout this runner is in, for 'check' and 'trial' without files."""
    return [str(REPO_ROOT / DEFAULTS["checkFolder"] / "*.json")]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--version", action="version", version=f"Tapir community test runner {runner_version()}")
    sub = parser.add_subparsers(dest="mode", required=True)

    def with_config(p: argparse.ArgumentParser) -> argparse.ArgumentParser:
        p.add_argument("--config", help=f"default: {default_config_path()}")
        return p

    def with_at_once(p: argparse.ArgumentParser) -> None:
        p.add_argument("--at-once", type=int, metavar="N", help="test up to N pull requests at the same time, each in an "
                       "Archicad of its own, at most 4 (Windows; default: \"atOnce\" in the configuration, else 1)")

        p.add_argument("--hot-swap", action="store_true", default=None, help="keep Archicad open between tests and give "
                       "it the next build (Archicad 30 on Windows, needs its loader; default: \"hotSwap\" in the configuration)")

    s = sub.add_parser("setup", help="once: find Archicads, store the GitHub token, write the configuration")
    s.add_argument("--config", help=f"where to write it (default: {default_config_path()})")
    s.add_argument("--yes", action="store_true", help="accept every default, ask nothing (the token comes from the environment)")
    s.add_argument("--install-claude-skill", action="store_true", help="also copy the Claude Code skill to ~/.claude/skills")
    with_config(sub.add_parser("gui", help="a window: pending pull requests, Test, Pause, results"))
    rec = sub.add_parser("record", help="write a check from the commands sent through a recording port")
    rec.add_argument("--out", required=True)
    rec.add_argument("--port", type=int, help="Archicad's port (default: the first Archicad with Tapir)")
    rec.add_argument("--listen", type=int, default=19800, help="the port your script or tool sends to instead")
    rec.add_argument("--title", default="")
    c = sub.add_parser("check", help="run check files against an Archicad that is already open (an empty, untitled project)")
    c.add_argument("files", nargs="*", help="default: this checkout's archicad-addon/Test/checks")
    c.add_argument("--port", type=int, help="default: the first Archicad that answers with Tapir")
    c.add_argument("--brief", action="store_true", help="the verdict line and the failures only")
    b = sub.add_parser("bench", help="speed and token benchmark against an Archicad that is already open (an empty, untitled project)")
    b.add_argument("--suite", default=str(Path(__file__).resolve().parent / "benchmarks" / "standard.json"))
    b.add_argument("--port", type=int, help="default: the first Archicad that answers with Tapir")
    b.add_argument("--scales", help="element counts to measure at, e.g. 100,1000 (default: the suite's)")
    b.add_argument("--quick", action="store_true", help="100 elements, 2 runs per case: a minute, for a first look")
    b.add_argument("--read-only", action="store_true", help="measure the reads on the open project as it is; creates nothing")
    b.add_argument("--out", help="folder for the results (default: benchmarks next to the runner's configuration)")
    b.add_argument("--exact-tokens", action="store_true", help="count tokens with Anthropic's count_tokens (anthropic package, API key)")
    b.add_argument("--model", default="claude-opus-5-5", help="the model whose tokenizer --exact-tokens uses")
    b.add_argument("--brief", action="store_true", help="the headline, errors and the change against the last run only")
    bc = sub.add_parser("bench-compare", help="compare two benchmark results; exit 1 when something got slower or bigger")
    bc.add_argument("old")
    bc.add_argument("new")
    bc.add_argument("--threshold", type=float, default=15.0, help="percent a case must move to count (default 15)")
    t = with_config(sub.add_parser("test", help="test chosen pull requests (default: those labelled for testing)"))
    t.add_argument("numbers", nargs="*", type=int)
    t.add_argument("--all", action="store_true", help="every open, non-draft pull request")
    t.add_argument("--ac", action="append", help="only this Archicad version (repeatable)")
    t.add_argument("--every-check", action="store_true", help="run the whole check folder, not only the pull request's checks")
    t.add_argument("--no-post", action="store_true", help="print the report instead of commenting")
    t.add_argument("--retest", action="store_true", help="test again even if you already reported on this commit")
    t.add_argument("--brief", action="store_true", help="one line per pull request and version, plus failures")
    with_at_once(t)
    p = with_config(sub.add_parser("prs", help="one line per open pull request: checks, builds, last results"))
    p.add_argument("--labelled", action="store_true", help="only those labelled for testing")
    with_config(sub.add_parser("restore", help="put your own add-on back after a test that did not finish"))
    sub.add_parser("show", help="switch to the runner's own desktop, where a hidden Archicad shows its dialogs")
    with_config(sub.add_parser("uninstall", help="put your add-on back, then remove the token, the logon task and the runner's files"))
    for name in ("once", "poll"):
        o = with_config(sub.add_parser(name))
        o.add_argument("--no-post", action="store_true", help="print the report instead of commenting")
        o.add_argument("--brief", action="store_true")
        with_at_once(o)
    tt = with_config(sub.add_parser("try", help="try a pull request by hand: its build in an Archicad you see, "
                                                "your Tapir back when you quit it, then post what you found"))
    tt.add_argument("number", type=int)
    tt.add_argument("--ac", help="Archicad version (default: the newest of yours the pull request has a build for)")
    tt.add_argument("--no-post", action="store_true", help="print what would be posted instead of commenting")
    tr = with_config(sub.add_parser("trial", help="install a local build, run checks, quit Archicad and restore - no GitHub"))
    tr.add_argument("--ac", required=True, help="Archicad version from the config, e.g. 26")
    tr.add_argument("--build", required=True, help="the .apx (Windows) or .bundle (macOS) to test")
    tr.add_argument("--brief", action="store_true")
    tr.add_argument("files", nargs="*", help="default: this checkout's archicad-addon/Test/checks")
    args = parser.parse_args(argv)
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")  # Windows consoles default to cp1252

    if args.mode == "setup":
        import runner_setup
        return runner_setup.run(args.config or default_config_path(), args.yes, args.install_claude_skill)
    if args.mode == "record":
        import runner_record
        return runner_record.run(args.out, args.port or find_port(), args.listen, args.title)
    if args.mode in ("bench", "bench-compare"):
        import runner_bench
        return runner_bench.main(args)
    if args.mode == "check":
        port = args.port or find_port()
        if port is None:
            sys.exit(f"no Archicad with Tapir answers on ports {PORTS.start}-{PORTS.stop - 1}")
        tapir = Tapir(port)
        rows, version = run_checks(tapir, expand(args.files or local_checks()))
        print((brief if args.brief else report)(rows, archicad_label(tapir), version, "local"))
        return 0 if all(r["ok"] is not False for r in rows) else 1

    if args.mode == "show":
        if MACOS:
            sys.exit("'show' is for Windows: on macOS Archicad starts on the normal desktop")
        if not runner_windows.show_desktop(sys.executable):
            sys.exit("could not switch to the runner's desktop (nothing runs there?)")
        return 0
    if args.mode == "uninstall":
        return uninstall(Path(args.config) if args.config else default_config_path())
    cfg = load_config(args.config)
    if args.mode == "gui":
        import runner_gui
        return runner_gui.run(cfg)
    if args.mode == "poll":  # unattended: update at start, between passes after that
        update_and_restart(cfg, sys.argv[1:] if argv is None else argv, lambda text: print(text, file=sys.stderr))
        if not auto_update_on(cfg):  # with it on, the check just made said what there was to say
            notice = runner_update_notice(cfg)
            if notice:
                print(notice + ' ("autoUpdate" is off)', file=sys.stderr)
    if args.mode in ("prs", "test", "try", "once"):
        notice = runner_update_notice(cfg)
        if notice:
            print(notice, file=sys.stderr)
    if args.mode == "prs":
        print("\n".join(list_pulls(cfg, not args.labelled)) or "no open pull requests")
        return 0
    if args.mode == "restore":
        restore_all(cfg)
        return 0
    if args.mode == "try":
        return try_command(cfg, args.number, args.ac, not args.no_post)
    if args.mode == "trial":
        ac = pick_archicads(cfg, [args.ac])[0]
        body = trial(ac, Path(args.build), expand(args.files or local_checks()), args.brief)
        print(body)
        return 0 if " PASS " in body.splitlines()[0] else 1
    try:
        if args.mode == "test":
            results = run_pass(cfg, not args.no_post, args.numbers, args.all, args.ac, args.every_check,
                               args.retest, as_brief=args.brief, at_once=at_once(cfg, args.at_once),
                               hot_swap=hot_swap(cfg, args.hot_swap))
            return 2 if any(r["state"] == "error" for r in results) else (
                1 if any(r["state"] == "tested" and " FAIL " in r["text"] for r in results) else 0)
        checked = time.monotonic()
        while True:
            run_pass(cfg, not args.no_post, as_brief=args.brief, at_once=at_once(cfg, args.at_once),
                               hot_swap=hot_swap(cfg, args.hot_swap))
            if args.mode == "once":
                return 0
            time.sleep(cfg.get("pollMinutes", 15) * 60)
            if time.monotonic() - checked >= UPDATE_CHECK_HOURS * 3600:
                checked = time.monotonic()
                update_and_restart(cfg, sys.argv[1:] if argv is None else argv,
                                   lambda text: print(text, file=sys.stderr))
    except RuntimeError as exc:
        sys.exit(str(exc))


if __name__ == "__main__":
    # runner_parallel imports this file by its name: it must get this very module, not a second copy of it, whose
    # Stopped and TapirError would be other classes than the ones caught here.
    sys.modules.setdefault("tapir_test_runner", sys.modules["__main__"])
    try:
        sys.exit(main())
    except (RuntimeError, TapirError) as error:  # a message for the tester, not a traceback
        print(f"stopped: {error}", file=sys.stderr)
        sys.exit(2)
