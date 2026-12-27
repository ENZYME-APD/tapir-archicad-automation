"""Windows side of the community test runner: finding Archicads, Archicad's add-on list, the token store.

Archicad keeps the add-ons added in the Add-On Manager in the registry, under
HKCU\\Software\\GRAPHISOFT\\Archicad\\Archicad <version> <language> <release>\\Add-On Manager:
'Include' lists the add-ons loaded from anywhere, 'Disable' the ones switched off, each as
'#1.', '#2.', ... plus an '<Include|Disable> Number' count, with lan.flat:/// URLs. The runner uses
this to load a pull request's build next to (and instead of) the tester's own Tapir without
touching any file in Program Files, and writes both lists back exactly as they were afterwards.
"""
from __future__ import annotations

import ctypes
import json
import os
import re
import shutil
import sys
import time
import urllib.parse
import zipfile
from pathlib import Path

try:
    import winreg
except ImportError:  # not Windows: the module still imports, so the tests and the rest of the runner run anywhere
    winreg = None  # type: ignore[assignment]

ARCHICAD_KEY = r"Software\GRAPHISOFT\Archicad"
LISTS = ("Include", "Disable")
# Up to this version Archicad loads no add-on from 'Include' while the same add-on is on 'Disable'
# at another path: it says some add-ons could not be loaded and loads neither (#1150).
COLLIDES_UP_TO = 28
CREDENTIAL_TARGET = "tapir-community-test-runner"
GRAPHISOFT_FOLDER = r"Program Files\Graphisoft"  # on any drive; the installed programs list has other folders
ARCHICAD_SEARCH = r"the installed programs and <drive>:\Program Files\Graphisoft"
UNINSTALL_KEY = r"Software\Microsoft\Windows\CurrentVersion\Uninstall"
PLATFORM = "Win"  # in the build check's artifact names and the add-on's name
TOKEN_STORE = "Windows Credential Manager"


def state_dir() -> Path:
    base = os.environ.get("LOCALAPPDATA") or str(Path.home() / ".local" / "share")
    folder = Path(base) / "TapirRunner"
    folder.mkdir(parents=True, exist_ok=True)
    return folder


# --- finding Archicads ---------------------------------------------------------------------------

def installed_programs() -> list[tuple[str, str]]:
    """(name, install folder) of the programs in Windows' installed programs list."""
    if winreg is None:
        return []
    programs = []
    for hive, view in ((winreg.HKEY_LOCAL_MACHINE, winreg.KEY_WOW64_64KEY), (winreg.HKEY_LOCAL_MACHINE, winreg.KEY_WOW64_32KEY),
                       (winreg.HKEY_CURRENT_USER, 0)):
        try:
            key = winreg.OpenKey(hive, UNINSTALL_KEY, 0, winreg.KEY_READ | view)
        except OSError:
            continue
        with key:
            for i in range(winreg.QueryInfoKey(key)[0]):
                try:
                    with winreg.OpenKey(key, winreg.EnumKey(key, i)) as program:
                        programs.append((str(winreg.QueryValueEx(program, "DisplayName")[0]),
                                         str(winreg.QueryValueEx(program, "InstallLocation")[0])))
                except OSError:
                    continue
    return programs


def language_in(name: str) -> str:
    """The language code a program or folder name ends in ("Archicad 29 R1 INT" -> "INT"), or "". Archicad's
    are three capitals (INT, GER, FRA, UKI, USA, ...); a release ("R1") or build number is not one."""
    match = re.search(r"\s([A-Za-z]{3})\s*$", name)
    return match.group(1).upper() if match and not re.fullmatch(r"R\d+", match.group(1), re.IGNORECASE) else ""


def archicad_folders() -> list[tuple[str, Path, str]]:
    """(version, folder, language or "") of every Archicad: from the installed programs, then
    <drive>:\\Program Files\\Graphisoft."""
    folders = []
    for name, location in installed_programs():
        match = re.match(r"Archicad (\d+)\b", name, re.IGNORECASE)  # "Archicad 29 R1 INT", or "ARCHICAD 24 ..." before
        if match and location:
            folders.append((match.group(1), Path(location), language_in(name)))
    for drive in (f"{letter}:\\" for letter in "ABCDEFGHIJKLMNOPQRSTUVWXYZ"):
        if os.path.exists(drive):
            folders += graphisoft_folder(Path(drive) / GRAPHISOFT_FOLDER)
    return folders


def graphisoft_folder(root: Path) -> list[tuple[str, Path, str]]:
    """The Archicads in a Graphisoft folder: "Archicad 30", and "Archicad 30 INT" next to "Archicad 30 GER"
    when one version is installed in two languages (#4003)."""
    return [(match.group(1), folder, (match.group(2) or "").upper()) for folder in sorted(root.glob("Archicad *"))
            if (match := re.fullmatch(r"Archicad (\d+)(?: ([A-Za-z]{3}))?", folder.name))]


# "Template" in the languages Archicad ships in: the defaults folder holds the stock template and special ones
# (MEP, landscape, ...), and only the stock template's name says template in a German or French Archicad, where
# "Template" never appears ("Vorlage", "Modèle"). Picking by name length alone gave a German Archicad 30 a special
# template, whose defaults made nearly every element fail with APIERR_BADINDEX.
TEMPLATE_WORDS = ("template", "vorlage", "modèle", "modele", "gabarit", "plantilla", "modello", "sjabloon",
                  "šablona", "sablona", "szablon", "sablon", "шаблон", "テンプレート", "模板", "範本", "템플릿")


def template_rank(path: Path) -> tuple:
    """Stock template first: a name with the word template, then Graphisoft's own order (its names start with
    "00", "01", ...), then the shortest name, as a special template adds to the stock one's name."""
    name = path.stem.lower()
    number = re.match(r"\d+", name)
    return (not any(word in name for word in TEMPLATE_WORDS), int(number.group()) if number else 10 ** 6, len(name), name)


def legacy_template(folder: Path) -> str:
    """The template the runner picked before stock_template: what a configuration may hold without a person."""
    templates = sorted(folder.glob("*/Archicad/*.tpl"), key=lambda p: ("template" not in p.name.lower(), len(str(p))))
    return str(templates[0]) if templates else ""


def stock_template(folder: Path) -> str:
    """The stock template of an Archicad folder (in its localized defaults folder), or "" when it has none."""
    templates = sorted(folder.glob("*/Archicad/*.tpl"), key=template_rank)
    return str(templates[0]) if templates else ""


def find_archicads(root: str | None = None) -> list[dict]:
    """Installed Archicads, newest first: version, executable and a stock template."""
    found, seen = [], set()
    for version, folder, language in graphisoft_folder(Path(root)) if root else archicad_folders():
        exe = folder / "Archicad.exe"
        key = (version, os.path.normcase(os.path.abspath(exe)))
        if key in seen or not exe.exists():  # the installed programs list comes first
            continue
        seen.add(key)
        # The defaults folder is localized ("Defaults", "Grundeinstellungen", ...); the layout below it is not.
        found.append({"version": version, "archicadExe": str(exe), "blankTemplate": stock_template(folder),
                      "language": language})
    return one_per_version_and_language(found)


def one_per_version_and_language(found: list[dict]) -> list[dict]:
    """Newest first. A version installed once keeps no "language", as before. One installed in two languages
    (Archicad 30 GER and Archicad 30 INT, #4003) keeps each, with its "language", when every one of them
    names a different language; otherwise only the first, as nothing would tell them apart."""
    by_version: dict[str, list[dict]] = {}
    for ac in found:
        by_version.setdefault(ac["version"], []).append(ac)
    kept = []
    for version, acs in by_version.items():
        languages = [ac["language"] for ac in acs]
        if len(acs) > 1 and all(languages) and len(set(languages)) == len(languages):
            kept += sorted(acs, key=lambda a: (a["language"] != "INT", a["language"]))
        else:
            kept.append({k: v for k, v in acs[0].items() if k != "language"})
    for ac in kept:
        if not ac.get("language"):
            ac.pop("language", None)
    return sorted(kept, key=lambda a: -int(a["version"]))


# Only ASCII characters are percent-encoded: Archicad 25 reads each %XX as one character, so it does not
# find an add-on in a folder like "C:/Users/Ünal" when the Ü is written as the UTF-8 bytes %C3%9C.
def to_url(path: Path | str) -> str:
    path = str(path).replace("\\", "/")
    return "lan.flat:///" + "".join(c if ord(c) > 127 else urllib.parse.quote(c, safe="/:") for c in path)


def from_url(url: str) -> Path:
    return Path(urllib.parse.unquote(url.removeprefix("lan.flat:///")))


def is_tapir(path: Path | str) -> bool:
    """A Tapir add-on file, not a backup copy of one ('TapirAddOn_AC26_Win.apx.bak')."""
    name = Path(path).name.lower()
    return name.startswith("tapiraddon") and name.endswith((".apx", ".bundle"))


# --- the add-on list ----------------------------------------------------------------------------

class Registry:
    """The few registry operations the add-on list needs; tests replace it with a dict."""

    def subkeys(self, path: str) -> list[str]:
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, path) as key:
                return [winreg.EnumKey(key, i) for i in range(winreg.QueryInfoKey(key)[0])]
        except OSError:
            return []

    def read(self, path: str) -> dict[str, list]:
        """All values of a key as {name: [value, kind]}; {} when the key is missing."""
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, path) as key:
                values = {}
                for i in range(winreg.QueryInfoKey(key)[1]):
                    name, value, kind = winreg.EnumValue(key, i)
                    values[name] = [value, kind]
                return values
        except OSError:
            return {}

    def write(self, path: str, values: dict[str, list]) -> None:
        """Replaces every value of the key with exactly these."""
        with winreg.CreateKeyEx(winreg.HKEY_CURRENT_USER, path, 0, winreg.KEY_ALL_ACCESS) as key:
            for name in list(self.read(path)):
                winreg.DeleteValue(key, name)
            for name, (value, kind) in values.items():
                winreg.SetValueEx(key, name, 0, kind, value)


REG_SZ = 1  # winreg.REG_SZ, also when winreg is missing


def manager_key(registry: Registry, version: str, language: str = "") -> str | None:
    """The Add-On Manager key of this Archicad version (the one with the longest add-on list, if several).
    With a language ("GER"), only that language's ("ARCHICAD 30.0.0 GER R1"): one version installed in two
    languages has a key for each, and the test build must go into the one of the Archicad that is started."""
    # Not by case: a key named "ARCHICAD 25.0.0 GER R1" is Archicad 25's too, and Windows reads it either way.
    names = [n for n in registry.subkeys(ARCHICAD_KEY) if n.lower().startswith(f"archicad {version}.")]
    if language:
        names = [n for n in names if language.lower() in n.lower().split()]
    keys = [f"{ARCHICAD_KEY}\\{n}\\Add-On Manager" for n in names]
    keys = [k for k in keys if registry.read(k + "\\Include") or registry.read(k)]
    return max(keys, key=lambda k: len(registry.read(k + "\\Include")), default=None)


def no_manager(version: str) -> str:
    """The error when this Archicad has no add-on list yet. Starting Archicad need not write one, so the
    tester opens the Add-On Manager once (an Archicad 25 that starts fine still had none)."""
    return (f"Archicad {version} has no Add-On Manager settings yet: start it, open Options > Add-On Manager "
            "once and close it, quit Archicad, then run the runner again")


def entries(values: dict[str, list]) -> list[str]:
    return [v for n, (v, _) in sorted(values.items(), key=lambda kv: _number(kv[0])) if n.startswith("#")]


def _number(name: str) -> int:
    match = re.match(r"#(\d+)\.", name)
    return int(match.group(1)) if match else 0


def numbered(kind: str, urls: list[str]) -> dict[str, list]:
    values = {f"{kind} Number": [str(len(urls)), REG_SZ]}
    values.update({f"#{i}.": [url, REG_SZ] for i, url in enumerate(urls, 1)})
    return values


class AddOnList:
    """Loads one add-on in place of every Tapir in an Archicad's add-on list, and puts the list back.

    The backup is a file, so a list left changed by a crash or a power cut is put back the next time
    the runner starts (`restore_pending`)."""

    def __init__(self, version: str, registry: Registry | None = None, folder: Path | None = None, language: str = ""):
        self.version = str(version)
        self.language = str(language or "").upper()
        self.registry = registry or Registry()
        self.backup_file = (folder or state_dir()) / f"addon-list-backup-AC{self.version}{'-' + self.language if self.language else ''}.json"

    def key(self) -> str:
        key = manager_key(self.registry, self.version, self.language)
        if key is None:
            raise RuntimeError(no_manager(f"{self.version} {self.language}".strip()))
        return key

    def tapirs(self) -> list[Path]:
        """Every Tapir this Archicad loads now: the add-on list, plus the Add-Ons folder it scans."""
        key = self.key()
        include = self.registry.read(key + "\\Include")
        disabled = set(entries(self.registry.read(key + "\\Disable")))
        found = [from_url(u) for u in entries(include) if is_tapir(from_url(u)) and u not in disabled]
        actual = self.registry.read(key).get("Actual Path", [""])[0]
        if actual and Path(actual).is_dir():
            found += [p for p in Path(actual).rglob("TapirAddOn*") if is_tapir(p) and to_url(p) not in disabled]
        return found

    def swap_files(self) -> list[Path]:
        """The Tapirs to swap instead of changing the list. Up to Archicad 28 a Tapir in the Add-Ons
        folder can only be left out by putting it on 'Disable', and then the build does not load
        either (#1150). A list a test left changed counts as it was before that test."""
        if int(self.version) > COLLIDES_UP_TO:
            return []
        key = self.key()
        if self.backup_file.exists():
            disable = json.loads(self.backup_file.read_text(encoding="utf-8"))["lists"]["Disable"]
        else:
            disable = self.registry.read(key + "\\Disable")
        disabled = set(entries(disable))
        actual = self.registry.read(key).get("Actual Path", [""])[0]
        if not actual or not Path(actual).is_dir():
            return []
        return [p for p in Path(actual).rglob("TapirAddOn*")
                if p.suffix.lower() in (".apx", ".bundle") and to_url(p) not in disabled]

    def install(self, addon: Path) -> None:
        if self.backup_file.exists():
            raise RuntimeError(f"{self.backup_file} exists: a previous test did not finish; "
                               "click 'Put my add-on back' (on the command line: restore) first")
        swap = ", ".join(str(p) for p in self.swap_files())
        if swap:
            raise RuntimeError(
                f"Archicad {self.version} cannot load a test build while your Tapir is in its Add-Ons folder "
                f"({swap}): switched off there, it keeps the build from loading too (#1150). Run setup again, "
                "which sets \"addonFile\" for this Archicad, then run the runner as administrator")
        key = self.key()
        saved = {kind: self.registry.read(f"{key}\\{kind}") for kind in LISTS}
        self.backup_file.write_text(json.dumps({"key": key, "lists": saved}, indent=1), encoding="utf-8")
        include = [u for u in entries(saved["Include"]) if not is_tapir(from_url(u))] + [to_url(addon)]
        disable = [u for u in entries(saved["Disable"]) if from_url(u) != addon]
        actual = self.registry.read(key).get("Actual Path", [""])[0]
        if actual and Path(actual).is_dir():
            disable += [to_url(p) for p in Path(actual).rglob("TapirAddOn*") if is_tapir(p) and to_url(p) not in disable]
        self.registry.write(f"{key}\\Include", numbered("Include", include))
        self.registry.write(f"{key}\\Disable", numbered("Disable", disable))

    def restore(self) -> bool:
        """Puts the add-on list back as it was before `install`; False when there was nothing to restore."""
        if not self.backup_file.exists():
            return False
        backup = json.loads(self.backup_file.read_text(encoding="utf-8"))
        for kind in LISTS:
            self.registry.write(f"{backup['key']}\\{kind}", {n: list(v) for n, v in backup["lists"][kind].items()})
        self.backup_file.unlink()
        return True


def addon_list(ac: dict) -> AddOnList:
    return AddOnList(str(ac["version"]), language=str(ac.get("language") or ""))


def kept_original(addon: Path, version: str) -> Path:
    """Where the tester's own add-on waits while a test build takes its place (with 'addonFile')."""
    return addon.with_name(addon.name + ".runner-original")


def addon_version(addon: Path) -> str | None:  # twin: tapir_installer.ReadAddOnVersionWin
    """The ProductVersion of the add-on's VERSIONINFO (CompileResources.py writes ADDON_VERSION there);
    None for a file without one."""
    import ctypes.wintypes
    dll = ctypes.WinDLL("version", use_last_error=True)
    dll.GetFileVersionInfoSizeW.argtypes = [ctypes.wintypes.LPCWSTR, ctypes.POINTER(ctypes.wintypes.DWORD)]
    dll.GetFileVersionInfoSizeW.restype = ctypes.wintypes.DWORD
    dll.GetFileVersionInfoW.argtypes = [ctypes.wintypes.LPCWSTR, ctypes.wintypes.DWORD, ctypes.wintypes.DWORD, ctypes.c_void_p]
    dll.GetFileVersionInfoW.restype = ctypes.wintypes.BOOL
    dll.VerQueryValueW.argtypes = [ctypes.c_void_p, ctypes.wintypes.LPCWSTR, ctypes.POINTER(ctypes.c_void_p),
                                   ctypes.POINTER(ctypes.wintypes.UINT)]
    dll.VerQueryValueW.restype = ctypes.wintypes.BOOL
    size = dll.GetFileVersionInfoSizeW(str(addon), None)
    if not size:
        return None
    buffer = ctypes.create_string_buffer(size)
    if not dll.GetFileVersionInfoW(str(addon), 0, size, buffer):
        return None
    value, length = ctypes.c_void_p(), ctypes.wintypes.UINT()
    if not dll.VerQueryValueW(buffer, "\\StringFileInfo\\040904B0\\ProductVersion", ctypes.byref(value), ctypes.byref(length)):
        return None
    if not value.value or not length.value:
        return None
    return ctypes.wstring_at(value.value, length.value).rstrip("\0") or None


def dialogs(pids: set[int], text: bool = False) -> list[str]:
    """Titles of the modal dialogs these processes show: Archicad's own (DGModalDlgClass) and the
    system's (#32770). Found by window class, not title, so it works in every language. With text,
    each title is followed by the dialog's message (the text of its controls but the buttons), so a
    report can say what Archicad asked."""
    if os.name != "nt" or not pids:
        return []
    from ctypes import wintypes
    user32 = ctypes.windll.user32
    found = []

    def window_text(hwnd) -> str:
        buffer = ctypes.create_unicode_buffer(512)
        user32.GetWindowTextW(hwnd, buffer, 512)
        return buffer.value

    def class_name(hwnd) -> str:
        buffer = ctypes.create_unicode_buffer(256)
        user32.GetClassNameW(hwnd, buffer, 256)
        return buffer.value

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def visit(hwnd, _):
        pid = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        if pid.value in pids and user32.IsWindowVisible(hwnd):
            kind = class_name(hwnd)
            if kind in ("DGModalDlgClass", "#32770"):
                title = window_text(hwnd) or kind
                if text:
                    lines = []

                    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
                    def child(control, _):
                        said = " ".join(window_text(control).split())
                        if said and "button" not in class_name(control).lower() and said not in lines:
                            lines.append(said)
                        return True
                    user32.EnumChildWindows(hwnd, child, 0)
                    if lines:
                        title = f"{title}: {' / '.join(lines)}"[:400]
                found.append(title)
        return True
    user32.EnumWindows(visit, 0)
    desktop = _open_desktop(DESKTOP)
    if desktop:  # EnumWindows only sees the desktop this process is on
        user32.EnumDesktopWindows(desktop, visit, 0)
        user32.CloseDesktop(desktop)
    return found


# --- the runner's own desktop ------------------------------------------------------------------
# Windows shows one desktop at a time. An Archicad started on another one ("hidden": true in the
# configuration) runs normally but never takes the focus or covers the tester's work.

DESKTOP = "TapirRunner"
_DESKTOP_ACCESS = 0x01FF  # every desktop right a program needs to start, enumerate and switch
_desktop_handle = None


def _open_desktop(name: str):
    if os.name != "nt":
        return None
    ctypes.windll.user32.OpenDesktopW.restype = ctypes.c_void_p
    return ctypes.windll.user32.OpenDesktopW(name, 0, False, _DESKTOP_ACCESS)


class _StartupInfo(ctypes.Structure):
    _fields_ = [("cb", ctypes.c_ulong), ("lpReserved", ctypes.c_wchar_p), ("lpDesktop", ctypes.c_wchar_p),
                ("lpTitle", ctypes.c_wchar_p), ("dwX", ctypes.c_ulong), ("dwY", ctypes.c_ulong),
                ("dwXSize", ctypes.c_ulong), ("dwYSize", ctypes.c_ulong), ("dwXCountChars", ctypes.c_ulong),
                ("dwYCountChars", ctypes.c_ulong), ("dwFillAttribute", ctypes.c_ulong), ("dwFlags", ctypes.c_ulong),
                ("wShowWindow", ctypes.c_ushort), ("cbReserved2", ctypes.c_ushort), ("lpReserved2", ctypes.c_void_p),
                ("hStdInput", ctypes.c_void_p), ("hStdOutput", ctypes.c_void_p), ("hStdError", ctypes.c_void_p)]


class _ProcessInformation(ctypes.Structure):
    _fields_ = [("hProcess", ctypes.c_void_p), ("hThread", ctypes.c_void_p),
                ("dwProcessId", ctypes.c_ulong), ("dwThreadId", ctypes.c_ulong)]


def start_hidden(args: list[str]) -> int:
    """Starts a program on the runner's desktop; returns its process id. The desktop stays while
    this process or a program on it runs."""
    global _desktop_handle
    user32, kernel32 = ctypes.windll.user32, ctypes.windll.kernel32
    if not _desktop_handle:
        user32.CreateDesktopW.restype = ctypes.c_void_p
        _desktop_handle = user32.CreateDesktopW(DESKTOP, None, None, 0, _DESKTOP_ACCESS, None)
        if not _desktop_handle:
            raise OSError(ctypes.GetLastError(), "could not create the runner's desktop")
    info = _StartupInfo(cb=ctypes.sizeof(_StartupInfo), lpDesktop=f"WinSta0\\{DESKTOP}")
    process = _ProcessInformation()
    command = ctypes.create_unicode_buffer(" ".join(f'"{a}"' for a in args))
    if not kernel32.CreateProcessW(None, command, None, None, False, 0, None, None,
                                   ctypes.byref(info), ctypes.byref(process)):
        raise OSError(ctypes.GetLastError(), f"could not start {args[0]}")
    kernel32.CloseHandle(ctypes.c_void_p(process.hProcess))
    kernel32.CloseHandle(ctypes.c_void_p(process.hThread))
    return process.dwProcessId


def put_in_column(pid: int, column: int, columns: int) -> bool:
    """Puts an Archicad's main window in one of the equal columns of the main screen, so several tests can be
    watched side by side. True when it had to be moved."""
    from ctypes import wintypes
    user32 = ctypes.windll.user32
    area = wintypes.RECT()
    user32.SystemParametersInfoW(0x0030, 0, ctypes.byref(area), 0)  # SPI_GETWORKAREA: without the taskbar
    width = (area.right - area.left) // columns
    wanted = (area.left + column * width, area.top, area.left + (column + 1) * width, area.bottom)
    moved = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def visit(hwnd, _):
        owner, kind, rect = wintypes.DWORD(), ctypes.create_unicode_buffer(128), wintypes.RECT()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value != pid or not user32.IsWindowVisible(hwnd):
            return True
        user32.GetClassNameW(hwnd, kind, 128)
        user32.GetWindowRect(hwnd, ctypes.byref(rect))
        if kind.value == "DGFrameWindow" and (rect.left, rect.top, rect.right, rect.bottom) != wanted:
            user32.ShowWindow(hwnd, 4)  # SW_SHOWNOACTIVATE: not maximized any more, and the focus stays where it is
            # SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS: never waits for an Archicad that is busy
            user32.SetWindowPos(hwnd, None, wanted[0], wanted[1], width, wanted[3] - wanted[1], 0x4014)
            moved.append(hwnd)
        return True
    user32.EnumWindows(visit, 0)
    return bool(moved)


def keep_in_column(pid: int, column: int, columns: int, seconds: float = 60) -> None:
    """put_in_column now and again for a while, as Archicad still opens its windows after it answers. Only for the
    eye: nothing that goes wrong here may end a test."""
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        try:
            put_in_column(pid, column, columns)
        except (OSError, AttributeError):
            return
        time.sleep(5)


def show_desktop(python: str) -> bool:
    """Switches the screen to the runner's desktop, with a window there to switch back; False when
    nothing runs there."""
    desktop = _open_desktop(DESKTOP)
    if not desktop:
        return False
    user32 = ctypes.windll.user32
    try:
        if not user32.SwitchDesktop(desktop):
            return False
        if start_back_button(python):
            return True
        default = _open_desktop("Default")  # no way back from there: do not leave the tester on it
        if default:
            user32.SwitchDesktop(default)
            user32.CloseDesktop(default)
        return False
    finally:
        user32.CloseDesktop(desktop)


def start_back_button(python: str) -> bool:
    info = _StartupInfo(cb=ctypes.sizeof(_StartupInfo), lpDesktop=f"WinSta0\\{DESKTOP}")
    process = _ProcessInformation()
    command = ctypes.create_unicode_buffer(f'"{python}" "{Path(__file__).resolve()}" back')
    if not ctypes.windll.kernel32.CreateProcessW(None, command, None, None, False, 0, None, None,
                                                 ctypes.byref(info), ctypes.byref(process)):
        return False
    ctypes.windll.kernel32.CloseHandle(ctypes.c_void_p(process.hProcess))
    ctypes.windll.kernel32.CloseHandle(ctypes.c_void_p(process.hThread))
    return True


def back_button() -> None:
    """Runs on the runner's desktop: a small window that switches back to the tester's desktop."""
    import tkinter as tk

    def back():
        default = _open_desktop("Default")
        if default:
            ctypes.windll.user32.SwitchDesktop(default)
            ctypes.windll.user32.CloseDesktop(default)
        root.destroy()
    root = tk.Tk()
    root.title("Tapir test runner")
    try:  # the Tapir icon instead of Tk's feather (#2735); cosmetic, so never fatal
        icon = tk.PhotoImage(master=root, file=str(Path(__file__).with_name("tapir_icon.png")))
        root.iconphoto(True, icon)
    except tk.TclError:
        pass
    root.attributes("-topmost", True)
    tk.Label(root, text="This is the test runner's desktop. Answer Archicad's dialog here,\n"
                        "then go back to your own desktop.", padx=16, pady=10).pack()
    tk.Button(root, text="Back to my desktop", command=back, padx=12, pady=6).pack(pady=(0, 12))
    root.protocol("WM_DELETE_WINDOW", back)  # closing the window must not leave the tester here
    root.mainloop()



def stage_build(build: Path, version: str) -> Path:
    """Copies a build to the runner's own folder, under the name Archicad expects."""
    folder = state_dir() / "builds" / f"AC{version}"
    folder.mkdir(parents=True, exist_ok=True)
    target = folder / f"TapirAddOn_AC{version}_{PLATFORM}.apx"
    shutil.copy2(build, target)
    return target


def unpack_build(archive: zipfile.ZipFile, dest: Path) -> Path:
    """The .apx from the build check's artifact."""
    member = next(n for n in archive.namelist() if n.endswith(".apx"))
    target = dest / Path(member).name
    target.write_bytes(archive.read(member))
    return target


# --- token store (Windows Credential Manager) ------------------------------------------------

if os.name == "nt":
    from ctypes import wintypes

    class _CREDENTIAL(ctypes.Structure):
        _fields_ = [("Flags", wintypes.DWORD), ("Type", wintypes.DWORD), ("TargetName", wintypes.LPWSTR),
                    ("Comment", wintypes.LPWSTR), ("LastWritten", wintypes.FILETIME),
                    ("CredentialBlobSize", wintypes.DWORD), ("CredentialBlob", ctypes.POINTER(ctypes.c_char)),
                    ("Persist", wintypes.DWORD), ("AttributeCount", wintypes.DWORD), ("Attributes", ctypes.c_void_p),
                    ("TargetAlias", wintypes.LPWSTR), ("UserName", wintypes.LPWSTR)]

    _advapi = ctypes.WinDLL("advapi32", use_last_error=True)
    _advapi.CredReadW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, ctypes.POINTER(ctypes.POINTER(_CREDENTIAL))]
    _advapi.CredWriteW.argtypes = [ctypes.POINTER(_CREDENTIAL), wintypes.DWORD]
    _advapi.CredDeleteW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD]
    _advapi.CredFree.argtypes = [ctypes.c_void_p]


def save_token(token: str) -> None:
    """Keeps the GitHub token in Windows Credential Manager, readable only by this Windows user."""
    blob = token.encode("utf-8")
    cred = _CREDENTIAL(Type=1, TargetName=CREDENTIAL_TARGET, CredentialBlobSize=len(blob),
                       CredentialBlob=ctypes.cast(ctypes.create_string_buffer(blob, len(blob)), ctypes.POINTER(ctypes.c_char)),
                       Persist=2, UserName="github")
    if not _advapi.CredWriteW(ctypes.byref(cred), 0):
        raise OSError(ctypes.get_last_error(), "could not save the token in Credential Manager")


def load_token() -> str:
    if os.name != "nt":
        return ""
    pcred = ctypes.POINTER(_CREDENTIAL)()
    if not _advapi.CredReadW(CREDENTIAL_TARGET, 1, 0, ctypes.byref(pcred)):
        return ""
    try:
        return ctypes.string_at(pcred.contents.CredentialBlob, pcred.contents.CredentialBlobSize).decode("utf-8")
    finally:
        _advapi.CredFree(pcred)


def delete_token() -> bool:
    return os.name == "nt" and bool(_advapi.CredDeleteW(CREDENTIAL_TARGET, 1, 0))


if __name__ == "__main__" and sys.argv[1:] == ["back"]:
    back_button()
