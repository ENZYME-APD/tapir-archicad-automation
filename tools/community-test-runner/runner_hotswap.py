"""Hot swapping: the next test's build in an Archicad that is already open (the window's "Hot swap builds",
`test --hot-swap`), so a test starts in about 15 seconds instead of a minute. Windows, Archicad 30 only.

A small loader add-on (loader_file; not in this repository yet, and without it nothing here is used) takes Tapir's place when an
Archicad starts, and loads Tapir builds into it one after the other. After a test that Archicad stays open; the next
test gives it its build (LoadEngine) and a new project.

A fresh start stays the measure of what is right, so a swap is only used where nothing tells it from one:
- Archicad keeps what a command accepts from the start, so a build that changes that gets a fresh start;
- the new project must be the one a fresh start opens (project_mark): File > New takes the template of the tester's own
  New Project settings, which may be another one;
- menus, palettes and notifications stay those of the first build, so checks of those get a fresh start (NEEDS_FRESH);
- main's baseline and the combined builds always do;
- what fails after a swap is run again in a fresh Archicad, and that result counts (tapir_test_runner.run_installed).
"""
from __future__ import annotations

import ctypes
import dataclasses
import json
import os
import shutil
import time
from pathlib import Path
from typing import Any, Callable

import runner_parallel
import tapir_test_runner as r

# The loader replaces some of the functions Archicad hands to an add-on, by their place in a table that is different
# in every Archicad: only builds where those places were looked up and tried.
VERIFIED = {"30": frozenset({3001})}
MOST_BUILDS = 10  # in one Archicad: a build is never unloaded
MOST_GB = 6.0  # an Archicad that uses more is closed instead of kept
SWAP_TIMEOUT = 180
PROJECT_TIMEOUT = 300

# Commands whose answer depends on what only the first build of an Archicad has: its palette, its script windows, its
# notifications and the statistics of its start.
NEEDS_FRESH = frozenset({"ShowScriptProgress", "TestProgressRing", "ShowScriptUI", "GetScriptUIResult",
                         "ShowNotificationBubble", "GetAddOnStartupStatistics", "SetElementNotificationClient",
                         "RemoveElementNotificationClient", "CloseProject", "OpenProject", "QuitArchicad"})

# What a new project takes from its template, and how a test would notice.
MARKED_ATTRIBUTES = ("Layer", "LayerCombination", "Line", "Fill", "Composite", "Surface", "BuildingMaterial",
                     "ZoneCategory", "Profile", "PenTable", "MEPSystem")


def folder() -> Path:
    return r.host.state_dir() / "hotswap"


def loader_file(version: str) -> Path:
    return folder() / f"TapirHotSwap_AC{version}_Win.apx"


def possible(ac: dict) -> bool:
    return runner_parallel.possible(ac) and str(ac["version"]) in VERIFIED and loader_file(str(ac["version"])).is_file()


def loader_for(build: Path, version: str) -> Path:
    """The loader with this build's resources, to put in Tapir's place. Archicad reads the menus an add-on registers,
    its name and its id from the file it loaded, which is the loader: with those of another build, a menu that build
    did not have yet makes RegisterInterface fail (-7003), and Archicad starts without Tapir."""
    target = folder() / "engines" / f"Tapir-{os.getpid()}-loader.apx"  # delete_old_copies removes it one day
    target.parent.mkdir(parents=True, exist_ok=True)
    tries = 3  # a virus scanner that reads the new file makes Windows refuse to write it again
    while True:
        try:
            shutil.copyfile(loader_file(version), target)
            copy_resources(build, target)
            return target
        except OSError as exc:
            tries -= 1
            if not tries:
                raise RuntimeError(f"cannot give the hot swap loader the resources of {build}: {exc}") from exc
            time.sleep(1)


def copy_resources(source: Path, target: Path) -> None:
    """Gives target (a .dll or .apx) every resource of source, in place of its own. Windows only."""
    pointer, word = ctypes.c_void_p, ctypes.c_ushort
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    each_type = ctypes.WINFUNCTYPE(ctypes.c_int, pointer, pointer, pointer)
    each_name = ctypes.WINFUNCTYPE(ctypes.c_int, pointer, pointer, pointer, pointer)
    each_language = ctypes.WINFUNCTYPE(ctypes.c_int, pointer, pointer, pointer, word, pointer)

    def function(name: str, result: Any, *arguments: Any) -> Callable[..., Any]:
        """One of kernel32's; 0 from it is an error."""
        found = getattr(kernel32, name)
        found.restype, found.argtypes = result, arguments

        def call(*values: Any) -> Any:
            answer = found(*values)
            if not answer:
                raise ctypes.WinError(ctypes.get_last_error())
            return answer
        return call
    load = function("LoadLibraryExW", pointer, ctypes.c_wchar_p, pointer, ctypes.c_ulong)
    types = function("EnumResourceTypesW", ctypes.c_int, pointer, each_type, pointer)
    names = function("EnumResourceNamesW", ctypes.c_int, pointer, pointer, each_name, pointer)
    languages = function("EnumResourceLanguagesW", ctypes.c_int, pointer, pointer, pointer, each_language, pointer)
    find = function("FindResourceExW", pointer, pointer, pointer, pointer, word)
    size = function("SizeofResource", ctypes.c_ulong, pointer, pointer)
    data = function("LoadResource", pointer, pointer, pointer)
    lock = function("LockResource", pointer, pointer)
    begin = function("BeginUpdateResourceW", pointer, ctypes.c_wchar_p, ctypes.c_int)
    update = function("UpdateResourceW", ctypes.c_int, pointer, pointer, pointer, word, pointer, ctypes.c_ulong)
    end = function("EndUpdateResourceW", ctypes.c_int, pointer, ctypes.c_int)
    free = function("FreeLibrary", ctypes.c_int, pointer)

    def key(value: int) -> Any:
        """A type or name: a number, or a text that is only there while it is enumerated."""
        return value if value < 0x10000 else ctypes.create_unicode_buffer(ctypes.wstring_at(value))

    def listed(enumerate_: Callable[..., Any], callback: Any, *of: Any) -> list[Any]:
        found: list[Any] = []

        def one(*values: Any) -> int:
            value = values[-2]  # the last one is the parameter nobody uses
            found.append(value if callback is each_language else key(value))
            return 1
        enumerate_(*of, callback(one), None)
        return found
    module = load(str(source), None, 0x22)  # LOAD_LIBRARY_AS_DATAFILE | AS_IMAGE_RESOURCE: none of its code runs
    try:
        writing = begin(str(target), 1)  # 1: without the resources it has
        try:
            for kind in listed(types, each_type, module):
                for name in listed(names, each_name, module, kind):
                    for language in listed(languages, each_language, module, kind, name):
                        found = find(module, kind, name, language)
                        update(writing, kind, name, language, lock(data(module, found)), size(module, found))
        except BaseException:
            kernel32.EndUpdateResourceW(pointer(writing), 1)  # 1: discard
            raise
        end(writing, 0)
    finally:
        free(module)


def why_fresh(checks: list[Path]) -> str:
    """Why these checks need an Archicad started for them, or ""."""
    for path in checks:
        steps = json.loads(path.read_text(encoding="utf-8")).get("steps", [])
        for step in steps:
            if step.get("command") in NEEDS_FRESH:
                return f"{path.name} uses {step['command']}"
    return ""


def environment(build: Path) -> dict[str, str]:
    """What the loader reads when its Archicad starts (runner_parallel.OwnArchicad.launch)."""
    (folder() / "engines").mkdir(parents=True, exist_ok=True)
    return {"TAPIR_HOTSWAP_DIR": str(folder()), "TAPIR_HOTSWAP_ENGINE": str(build)}


@dataclasses.dataclass
class Open:
    """An Archicad that waits for its next test."""
    version: str  # ac_id
    exe: str
    pid: int
    port: int
    mark: dict  # project_mark of the project it was started with
    builds: int = 1
    slot: int = 0


def is_there(archicad: Open) -> bool:
    """Whether this very Archicad still runs and answers on its port. Asked before anything is sent to it: when it
    crashed while it waited, its port (and in time its process id) may be those of an Archicad the tester opened."""
    if archicad.pid not in r.archicad_pids(archicad.exe):
        return False
    return archicad.port in runner_parallel.ports_of_process(archicad.pid)


def memory_gb(pid: int) -> float:
    """The memory this process uses; 0 when it cannot be read."""
    if os.name != "nt":
        return 0.0
    from ctypes import wintypes

    class Counters(ctypes.Structure):
        _fields_ = [("cb", wintypes.DWORD), ("PageFaultCount", wintypes.DWORD)] + [
            (name, ctypes.c_size_t) for name in ("Peak", "WorkingSetSize", "a", "b", "c", "d", "e", "f")]
    kernel32 = ctypes.WinDLL("kernel32")
    kernel32.OpenProcess.restype = wintypes.HANDLE
    kernel32.CloseHandle.argtypes = [wintypes.HANDLE]
    psapi = ctypes.WinDLL("psapi")
    psapi.GetProcessMemoryInfo.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD]
    handle = kernel32.OpenProcess(0x1000 | 0x0010, False, pid)  # QUERY_LIMITED_INFORMATION | VM_READ
    if not handle:
        return 0.0
    try:
        counters = Counters(cb=ctypes.sizeof(Counters))
        return counters.WorkingSetSize / 2 ** 30 if psapi.GetProcessMemoryInfo(
            handle, ctypes.byref(counters), counters.cb) else 0.0
    finally:
        kernel32.CloseHandle(handle)


def verified(send: Callable[..., dict], version: str) -> bool:
    """Whether the loader may be trusted in this very Archicad build."""
    return send("API.GetProductInfo", {}, r.DEFAULT_TIMEOUT).get("buildNumber") in VERIFIED.get(version, ())


def project_mark(send: Callable[..., dict]) -> dict[str, Any]:
    """What tells one empty project from another: its attributes, stories, layouts and that it is empty and untitled."""
    mark: dict[str, Any] = {}
    for kind in MARKED_ATTRIBUTES:
        found = send("GetAttributesByType", {"attributeType": kind}, r.DEFAULT_TIMEOUT).get("attributes") or []
        mark[kind] = sorted((str(a.get("index")), str(a.get("name"))) for a in found)
    mark["stories"] = [(s.get("index"), s.get("name"), round(float(s.get("level") or 0), 3))
                       for s in send("GetStories", {}, r.DEFAULT_TIMEOUT).get("stories") or []]
    layouts = send("GetNavigatorItemTree", {"navigatorTreeId": {"type": "LayoutMap"}}, r.DEFAULT_TIMEOUT)
    mark["layouts"] = names_in(layouts)
    elements = send("API.GetAllElements", {}, r.DEFAULT_TIMEOUT).get("elements")
    mark["elements"] = len(elements) if elements is not None else "unknown"
    mark["untitled"] = send("GetProjectInfo", {}, r.DEFAULT_TIMEOUT).get("isUntitled")
    return mark


def names_in(tree: Any) -> list[str]:
    """Every "name" in an answer, in its order; ids differ in every new project."""
    if isinstance(tree, dict):
        own = [tree["name"]] if isinstance(tree.get("name"), str) else []
        return own + [n for key, value in tree.items() if key != "name" for n in names_in(value)]
    return [n for value in tree for n in names_in(value)] if isinstance(tree, list) else []


def hotswap_command(port: int, command: str, parameters: dict | None = None) -> dict:
    answer = r.Tapir(port)("API.ExecuteAddOnCommand", {
        "addOnCommandId": {"commandNamespace": "TapirHotSwap", "commandName": command},
        "addOnCommandParameters": parameters or {}}, SWAP_TIMEOUT)
    return answer.get("addOnCommandResponse", answer)


def swap(archicad: Open, build: Path) -> str:
    """Gives this open Archicad the build and a new project: "" when the test can begin, else why it needs a fresh start.
    Anything unexpected is a reason for one."""
    if not is_there(archicad):
        return "it was closed"
    if archicad.builds >= MOST_BUILDS:
        return f"it has loaded {archicad.builds} builds"
    if (used := memory_gb(archicad.pid)) >= MOST_GB:
        return f"it uses {used:.1f} GB"
    send = r.Tapir(archicad.port)
    try:
        answer = hotswap_command(archicad.port, "LoadEngine", {"path": str(build)})
        if answer.get("loaded"):
            archicad.builds = int(answer.get("engine", archicad.builds + 1))
        if answer.get("restartNeeded"):
            return str(answer["restartNeeded"])
        if not answer.get("loaded"):
            return f"it did not take the build: {json.dumps(answer)[:200]}"
        if answer.get("gone"):
            return f"the build has {len(answer['gone'])} commands less, which Archicad would go on answering"
        r.close_dialogs_by_themselves(send)
        opened = send("NewProject", {}, PROJECT_TIMEOUT)
        if opened.get("success") is not True:
            return f"no new project: {json.dumps(opened)[:200]}"
        mark = project_mark(send)
        if mark != archicad.mark:
            return "its new project is not the one a fresh start opens (" + ", ".join(
                k for k in archicad.mark if mark.get(k) != archicad.mark[k]) + ")"
        r.close_dialogs_by_themselves(send)
    except r.TapirError as exc:
        return str(exc)
    return ""


def delete_old_copies(running: set[int]) -> None:
    """The loader copies every build it loads (engines/Tapir-<process>-<n>-<time>.apx); those of closed Archicads go."""
    for copy in (folder() / "engines").glob("Tapir-*.apx"):
        try:
            if int(copy.name.split("-")[1]) not in running:
                copy.unlink()
        except (OSError, ValueError, IndexError):
            continue
