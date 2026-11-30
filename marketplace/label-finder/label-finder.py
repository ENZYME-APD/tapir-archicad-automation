# /// script
# requires-python = ">=3.9"
# dependencies = []
# ///

# /// tapir
# category = "quality-assurance"
# archicad-versions = [28, 29, 30]
# min-tapir-version = "1.8.0"
# changes = "read-only"
# ///

"""
Label Finder

Finds labels by text in the current view (floor plan, section or elevation),
the whole project's floor plans or the current selection. It lists the hits, highlights the
rows chosen in the list in red (all other elements grey) and selects them in
Archicad on request.

Text labels are searched by their displayed text, autotexts resolved. Symbol
labels (GDL label objects such as property labels) are searched by the text
Archicad actually draws for them, read with GetDrawingPrimitivesOfElements,
which needs Tapir 1.8 or newer and only works on the floor plan.

The script talks to Archicad through the Tapir add-on, on the port the palette
passes with --port (default 19723), and uses the Python standard library only.
It is a window-based tool; run it from the Tapir palette.
"""

from __future__ import annotations

import glob
import json
import os
import sys
import traceback
import urllib.error
import urllib.request
from dataclasses import dataclass
from typing import Iterable, Iterator, Sequence

# --------------------------------------------------------------------------- #
# Configuration
# --------------------------------------------------------------------------- #

DEFAULT_PORT = 19723
REQUEST_TIMEOUT = 600.0
# Highlighting and selecting are cosmetic, so they must not freeze the window
# for as long as a whole-project read may.
UI_TIMEOUT = 30.0

# Highlighting, as in Tapir's Non-orthogonal Wall Finder.
HIGHLIGHT_COLOR = [230, 40, 40, 255]
DIMMED_COLOR = [200, 200, 200, 160]

# Reading details of a whole project's labels at once makes a very large JSON
# answer, so the ids are sent in batches; selection is batched for the same
# reason.
DETAILS_BATCH = 500

# Drawing primitives include every line and polygon, so keep the answers small.
DRAWING_BATCH = 100

WINDOW_MIN_SIZE = (760, 520)
STATUS_COLORS = {
    "info": "#c99c47",
    "ok": "#1b7f3b",
    "warning": "#a15c00",
    "error": "#c62828",
}

SCOPE_TEXT = {
    "view": "the current view",
    "project": "the whole project's floor plans",
    "selection": "the current selection",
}

WINDOW_TYPE_NAMES = {
    "FloorPlan": "Floor plan",
    "Section": "Section",
    "Elevation": "Elevation",
    "InteriorElevation": "Interior elevation",
    "Details": "Detail",
    "Worksheet": "Worksheet",
    "3DDocument": "3D document",
    "Layout": "Layout",
    "MasterLayout": "Master layout",
    "3DModel": "3D view",
}


# --------------------------------------------------------------------------- #
# Errors and the Archicad/Tapir connection
# --------------------------------------------------------------------------- #


class ArchicadError(RuntimeError):
    """A fatal problem: no connection, a refused command or a bad project state."""


def format_error(error: object) -> str:
    """Renders an Archicad error ({code, message}) or a plain value as text."""
    if isinstance(error, dict):
        message = str(error.get("message", "Unknown error")).strip()
        code = error.get("code")
        return f"{message} (code {code})" if code is not None else message
    return str(error)


def is_error_item(value: object) -> bool:
    """True for the {"error": {...}} entries Tapir puts into result arrays."""
    return isinstance(value, dict) and "error" in value


def port_from_argv(argv: Sequence[str]) -> int:
    """The --port the Tapir palette passes, or DEFAULT_PORT.

    With two Archicad instances open each palette passes its own port; ignoring
    it sends the search to whichever instance happens to own 19723.
    """
    for index, argument in enumerate(argv):
        if argument == "--port" and index + 1 < len(argv):
            return int(argv[index + 1])
        if argument.startswith("--port="):
            return int(argument.split("=", 1)[1])
    return DEFAULT_PORT


class TapirClient:
    """Sends Tapir commands to a running Archicad."""

    def __init__(self, port: int = DEFAULT_PORT, timeout: float = REQUEST_TIMEOUT) -> None:
        self.url = f"http://127.0.0.1:{port}"
        self.timeout = timeout

    def _post(self, payload: dict, timeout: float | None = None) -> dict:
        effective_timeout = self.timeout if timeout is None else timeout
        body = json.dumps(payload).encode("utf-8")
        request = urllib.request.Request(
            self.url, data=body, headers={"Content-Type": "application/json"}
        )
        try:
            with urllib.request.urlopen(request, timeout=effective_timeout) as response:
                raw = response.read()
        except urllib.error.HTTPError as exc:
            detail = exc.read().decode("utf-8", "replace")
            raise ArchicadError(
                f"Archicad answered HTTP {exc.code} on {self.url}: {detail or exc.reason}"
            ) from exc
        except urllib.error.URLError as exc:
            if isinstance(exc.reason, TimeoutError) or "timed out" in str(exc.reason):
                raise ArchicadError(
                    f"Archicad did not answer on {self.url} within "
                    f"{effective_timeout:.0f} seconds. The project may be busy; "
                    "try again."
                ) from exc
            raise ArchicadError(
                f"Cannot reach Archicad on {self.url}: {exc.reason}. "
                "Is Archicad running with an open project and is the Tapir add-on installed?"
            ) from exc
        except OSError as exc:
            raise ArchicadError(f"Cannot reach Archicad on {self.url}: {exc}") from exc
        try:
            return json.loads(raw.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise ArchicadError(f"Archicad sent an answer that is not JSON: {exc}") from exc

    def run(
        self, command: str, parameters: dict | None = None, timeout: float | None = None
    ) -> dict:
        """Runs a Tapir command and returns its response object."""
        answer = self._post(
            {
                "command": "API.ExecuteAddOnCommand",
                "parameters": {
                    "addOnCommandId": {
                        "commandNamespace": "TapirCommand",
                        "commandName": command,
                    },
                    "addOnCommandParameters": parameters or {},
                },
            },
            timeout=timeout,
        )
        if not answer.get("succeeded"):
            raise ArchicadError(
                f"Archicad refused '{command}': {format_error(answer.get('error'))}"
            )
        result = answer.get("result") or {}
        response = result.get("addOnCommandResponse")
        if response is None:
            raise ArchicadError(f"'{command}' returned no response.")
        if is_error_item(response):
            raise ArchicadError(f"'{command}' failed: {format_error(response['error'])}")
        return response


def element_id(guid: str) -> dict:
    return {"elementId": {"guid": guid}}


def guid_of_element(item: dict) -> str:
    element = item.get("elementId")
    while isinstance(element, dict) and isinstance(element.get("elementId"), dict):
        element = element["elementId"]
    return str(element.get("guid", "")) if isinstance(element, dict) else ""


def guid_of_database(database: object) -> str:
    return str(database.get("guid", "")) if isinstance(database, dict) else ""


def chunked(items: Sequence, size: int) -> Iterator[list]:
    for start in range(0, len(items), size):
        yield list(items[start:start + size])


# --------------------------------------------------------------------------- #
# Searching
# --------------------------------------------------------------------------- #


@dataclass
class FoundLabel:
    """One label that matched the search."""

    guid: str
    label_class: str
    text: str
    story_index: int | None = None
    story_name: str = ""
    extra_search: str = ""
    database: str = ""
    location: str = ""

    def searchable(self) -> str:
        return f"{self.text} {self.extra_search}"


def matches(contains: str, haystack: str, match_case: bool) -> bool:
    if not contains:
        return True
    if match_case:
        return contains in haystack
    return contains.casefold() in haystack.casefold()


def select_matches(
    labels: Iterable[FoundLabel], contains: str, match_case: bool
) -> list[FoundLabel]:
    return [label for label in labels if matches(contains, label.searchable(), match_case)]


def one_line(text: str) -> str:
    return " ".join(text.split())


class LabelFinder:
    """Reads the labels of the chosen databases and filters them by text."""

    def __init__(self, client: TapirClient) -> None:
        self.client = client
        self.story_names: dict[int, str] = {}
        self.notes: list[str] = []
        self.unreadable = 0
        self.current_database = ""

    # -- reading ----------------------------------------------------------- #

    def _current_window(self) -> tuple[str, str]:
        """The active window's type and the database it shows."""
        response = self.client.run("GetCurrentWindowType")
        database = response.get("databaseId") or {}
        return (
            str(response.get("currentWindowType") or "Unknown"),
            guid_of_database(database),
        )

    def _floor_plan_database(self, window_type: str) -> dict | None:
        """The floor plan's database, from any window.

        Tapir only names the database of the current window, so from a section
        a model element is asked which database contains it: a wall belongs to
        the floor plan.
        """
        if window_type == "FloorPlan" and self.current_database:
            return {"guid": self.current_database}
        for element_type in (
            "Wall", "Slab", "Column", "Beam", "Roof", "Mesh", "Shell",
            "CurtainWall", "Stair", "Railing", "Object", "Zone",
        ):
            try:
                elements = self.client.run(
                    "GetElementsByType", {"elementType": element_type}
                ).get("elements", [])
            except ArchicadError:
                continue
            element = next(
                (
                    item
                    for item in elements
                    if not is_error_item(item) and guid_of_element(item)
                ),
                None,
            )
            if element is None:
                continue
            try:
                databases = self.client.run(
                    "GetContainingDatabases", {"elements": [element]}
                ).get("databases", [])
            except ArchicadError:
                continue
            entry = databases[0] if databases else None
            # An object can also sit on a worksheet; only the project database
            # is the floor plan.
            if not isinstance(entry, dict) or entry.get("windowType") != "FloorPlan":
                continue
            database = entry.get("databaseId")
            if guid_of_database(database):
                return database
        return None

    def _targets(self, scope: str, window_type: str) -> list[dict]:
        """The databases a search reads, each with a display name.

        No databaseId means the current database, which is what the current
        view and the selection scopes use. The whole-project scope searches
        the floor plan only, all stories.
        """
        if scope != "project":
            return [
                {
                    "type": window_type,
                    "databaseId": None,
                    "name": WINDOW_TYPE_NAMES.get(window_type, window_type or "View"),
                }
            ]

        database = self._floor_plan_database(window_type)
        if database is None:
            self.notes.append(
                "The floor plan database could not be found from this window, "
                "so no label was searched."
            )
            return []
        return [{"type": "FloorPlan", "databaseId": database, "name": "Floor plan"}]

    def _load_story_names(self) -> None:
        try:
            stories = self.client.run("GetStories").get("stories", [])
        except ArchicadError:
            self.notes.append(
                "Story names could not be read; story numbers are shown instead."
            )
            stories = []
        self.story_names = {
            int(story["index"]): story.get("name") or f"Story {story['index']}"
            for story in stories
        }

    def _read_details(
        self, labels: Sequence[dict], other_databases: bool
    ) -> list[dict | None]:
        """Gets the details of every label, in batches, keeping the input order.

        A label of a section or elevation lives in that view's database, not in
        the current one, and only Tapir 2.0.2 and later can read such elements
        in full with readFromOtherDatabases (Archicad 29 does it anyway). Older
        Tapir rejects that key, so the batch is retried without it.
        """
        extra = {"readFromOtherDatabases": True} if other_databases else {}
        details: list[dict | None] = []
        for batch in chunked(labels, DETAILS_BATCH):
            parameters = {
                "elements": batch,
                "fields": ["elementId", "floorIndex", "details"],
                **extra,
            }
            try:
                response = self.client.run("GetDetailsOfElements", parameters)
            except ArchicadError:
                if not extra:
                    raise
                self.notes.append(
                    "This Tapir version has no readFromOtherDatabases: labels of "
                    "other views are read only as far as Archicad allows."
                )
                extra = {}
                parameters.pop("readFromOtherDatabases")
                response = self.client.run("GetDetailsOfElements", parameters)
            details.extend(response.get("detailsOfElements", []))
        return details

    @staticmethod
    def _usable_text(text: object) -> str:
        """One line, without the library's <placeholder> strings."""
        value = " ".join(str(text).split()) if isinstance(text, (str, int, float)) else ""
        if not value or (value.startswith("<") and value.endswith(">")):
            return ""
        return value

    def _read_symbol_texts(self, symbols: Sequence[FoundLabel]) -> dict[str, list[str]]:
        """The text Archicad actually draws for each symbol label.

        GetDrawingPrimitivesOfElements fills in the GDL-generated content, so
        this is the displayed text itself (IDs, property values, dimensions),
        not a reconstruction from parameters. A label without an entry in the
        answer stays searchable by its library part name only. A refused
        command is fatal: without it symbol labels cannot be searched at all.
        """
        texts: dict[str, list[str]] = {}
        elements = [element_id(label.guid) for label in symbols]
        for batch in chunked(elements, DRAWING_BATCH):
            response = self.client.run(
                "GetDrawingPrimitivesOfElements", {"elements": batch}
            )
            entries = response.get("drawingPrimitivesOfElements", [])
            for offset, _element in enumerate(batch):
                entry = entries[offset] if offset < len(entries) else None
                if not isinstance(entry, dict) or is_error_item(entry):
                    continue
                drawn = [
                    value
                    for value in (self._usable_text(text) for text in entry.get("texts", []))
                    if value
                ]
                if drawn:
                    texts[guid_of_element(batch[offset])] = list(dict.fromkeys(drawn))
        return texts

    def find(
        self,
        contains: str,
        match_case: bool,
        scope: str,
    ) -> list[FoundLabel]:
        self.notes = []
        self.unreadable = 0
        # Flatten the query the same way the label text is flattened, so text
        # copied from a wrapped label still matches.
        contains = one_line(contains.strip())
        window_type, self.current_database = self._current_window()

        selected: set[str] = set()
        if scope == "selection":
            selected = {
                guid_of_element(element)
                for element in self.client.run("GetSelectedElements").get("elements", [])
            }
            if not selected:
                raise ArchicadError(
                    "'Selection' scope needs a selection in Archicad. "
                    "Select elements in the open view first."
                )

        targets = self._targets(scope, window_type)

        filters = ["IsVisibleByLayer", "IsVisibleByRenovation"]
        if scope != "project" and window_type == "FloorPlan":
            # Only the floor plan has a current story; a selection can only
            # hold elements of the open view.
            filters.append("OnActualFloor")

        labels: list[dict] = []
        sources: dict[str, dict] = {}
        for target in targets:
            parameters = {"elementType": "Label", "filters": filters}
            if target.get("databaseId") is not None:
                # The databases array wants {"databaseId": {"guid": ...}} items.
                parameters["databases"] = [{"databaseId": target["databaseId"]}]
            try:
                response = self.client.run("GetElementsByType", parameters)
            except ArchicadError as exc:
                if scope != "project":
                    raise
                self.notes.append(f"{target['name']} could not be searched: {exc}")
                continue
            database_results = response.get("executionResultForDatabases") or []
            if database_results and isinstance(database_results[0], dict):
                if database_results[0].get("success") is False:
                    self.notes.append(
                        f"{target['name']} could not be searched: "
                        f"{format_error(database_results[0].get('error'))}"
                    )
                    continue
            # A label that appears in more than one database is listed once.
            for element in response.get("elements", []):
                guid = guid_of_element(element)
                if guid and guid not in sources:
                    sources[guid] = target
                    labels.append(element)

        if not labels:
            return []
        if not self.story_names:
            self._load_story_names()

        other_databases = any(
            guid_of_database(target.get("databaseId"))
            not in ("", self.current_database)
            for target in targets
        )
        details = self._read_details(labels, other_databases)
        found: list[FoundLabel] = []
        symbols: list[FoundLabel] = []
        for index, label in enumerate(labels):
            detail = details[index] if index < len(details) else None
            if detail is None or is_error_item(detail) or detail.get("fromOtherDatabase"):
                self.unreadable += 1
                continue
            label_details = detail.get("details") or {}
            label_class = str(label_details.get("labelClass", ""))
            if label_class not in ("Text", "Symbol"):
                self.unreadable += 1
                continue

            guid = guid_of_element(detail) or guid_of_element(label)
            target = sources.get(guid) or sources.get(guid_of_element(label)) or {}
            owner_guid = str((label_details.get("ownerElementId") or {}).get("guid", ""))
            if scope == "selection" and guid not in selected and owner_guid not in selected:
                continue

            if label_class == "Text":
                text = label_details.get("text") or label_details.get("rawText") or ""
            else:
                text = (label_details.get("libPart") or {}).get("name") or "(symbol label)"

            story_index = detail.get("floorIndex")
            try:
                story_index = int(story_index) if story_index is not None else None
            except (TypeError, ValueError):
                story_index = None

            story_name = (
                self.story_names.get(story_index, f"Story {story_index}")
                if story_index is not None
                else ""
            )
            target_type = str(target.get("type") or "")
            found_label = FoundLabel(
                guid=guid,
                label_class=label_class,
                text=one_line(text) or "(empty label)",
                story_index=story_index,
                story_name=story_name,
                database=guid_of_database(target.get("databaseId")),
                location=story_name
                if target_type == "FloorPlan"
                else target.get("name")
                or WINDOW_TYPE_NAMES.get(target_type, target_type or "View"),
            )
            found.append(found_label)
            if label_class == "Symbol":
                symbols.append(found_label)

        if symbols:
            if window_type != "FloorPlan":
                self.notes.append(
                    "Archicad draws symbol labels only on the floor plan, so "
                    f"{len(symbols)} symbol label(s) here are shown by library part name."
                )
            else:
                symbol_texts = self._read_symbol_texts(symbols)
                for found_label in symbols:
                    texts = symbol_texts.get(found_label.guid)
                    if not texts:
                        continue
                    found_label.text = " ".join(texts)
                    # Also match a value the label displays with ',' instead of '.'.
                    found_label.extra_search = found_label.text.replace(".", ",")
                missing = len(symbols) - len(symbol_texts)
                if missing:
                    self.notes.append(
                        f"{missing} symbol label(s) have no readable content and are "
                        "shown by library part name."
                    )

        result = select_matches(found, contains, match_case)
        result.sort(
            key=lambda item: (
                item.story_index if item.story_index is not None else 0,
                item.text.casefold(),
            )
        )
        if self.unreadable:
            self.notes.append(f"{self.unreadable} label(s) could not be read and were skipped.")
        return result

    # -- acting on the plan ------------------------------------------------ #

    def highlight(self, labels: Sequence[FoundLabel]) -> None:
        if not labels:
            self.client.run(
                "HighlightElements",
                {"elements": [], "highlightedColors": []},
                timeout=UI_TIMEOUT,
            )
            return
        elements = [element_id(label.guid) for label in labels]
        self.client.run(
            "HighlightElements",
            {
                "elements": elements,
                "highlightedColors": [HIGHLIGHT_COLOR for _ in elements],
                "wireframe3D": False,
                "nonHighlightedColor": DIMMED_COLOR,
            },
            timeout=UI_TIMEOUT,
        )

    def clear_highlight(self) -> None:
        self.highlight([])

    def select(self, labels: Sequence[FoundLabel]) -> int:
        """Adds the labels to the selection; returns how many Archicad accepted."""
        if not labels:
            return 0
        accepted = 0
        elements = [element_id(label.guid) for label in labels]
        for batch in chunked(elements, DETAILS_BATCH):
            response = self.client.run(
                "ChangeSelectionOfElements",
                {"addElementsToSelection": batch},
                timeout=UI_TIMEOUT,
            )
            results = response.get("executionResultsOfAddToSelection", [])
            accepted += sum(
                1
                for result in results
                if isinstance(result, dict) and result.get("success") is True
            )
        return accepted


# --------------------------------------------------------------------------- #
# The window
# --------------------------------------------------------------------------- #


def load_tkinter():
    """Returns tkinter's modules, or None when this Python was built without it."""
    _prepare_tk()
    try:
        import tkinter as tk
        from tkinter import font as tkfont, ttk
    except ImportError:
        return None
    return tk, ttk, tkfont


def _prepare_tk() -> None:
    """Windows scaling and Tcl/Tk paths, as in Tapir's own script windows."""
    if sys.platform == "win32":
        try:
            import ctypes

            ctypes.windll.shcore.SetProcessDpiAwareness(1)
        except (AttributeError, OSError):
            pass
        return
    for variable, pattern, marker in (
        ("TCL_LIBRARY", "tcl8.*", "init.tcl"),
        ("TK_LIBRARY", "tk8.*", "tk.tcl"),
    ):
        if os.environ.get(variable):
            continue
        found = sorted(glob.glob(os.path.join(sys.base_prefix, "lib", pattern, marker)))
        if found:
            os.environ[variable] = os.path.dirname(found[-1])


class LabelFinderWindow:
    """Search form on top, result list below.

    The window is a normal tkinter window. A script started from the Tapir
    palette runs as its own process, so the window does not block Archicad.
    """

    def __init__(self, finder: LabelFinder) -> None:
        tk_modules = load_tkinter()
        if tk_modules is None:
            raise RuntimeError(
                "Label Finder needs a Python with tkinter. The python.org installer "
                "and Homebrew's python-tk include it."
            )
        tk, ttk, tkfont = tk_modules
        self.tk = tk
        self.ttk = ttk
        self.finder = finder
        self.results: list[FoundLabel] = []
        self.search_button = None
        self.select_button = None
        self._highlight_after = None

        self.root = tk.Tk()
        self.root.title("Label Finder")
        self.root.minsize(*WINDOW_MIN_SIZE)
        self.root.columnconfigure(0, weight=1)
        self.root.rowconfigure(2, weight=1)

        style = ttk.Style(self.root)
        family = tkfont.nametofont("TkDefaultFont").actual("family")
        style.configure("Title.TLabel", font=(family, 15, "bold"))
        style.configure("Big.TLabel", font=(family, 13, "bold"))
        style.configure("Muted.TLabel", foreground=STATUS_COLORS["info"])

        header = ttk.Frame(self.root, padding=(16, 14, 16, 8))
        header.grid(row=0, column=0, sticky="ew")
        header.columnconfigure(0, weight=1)
        ttk.Label(header, text="Label Finder", style="Title.TLabel").grid(
            row=0, column=0, sticky="w"
        )
        ttk.Label(
            header,
            text="Finds labels by text, lists them, highlights the chosen ones in red "
            "and selects them in Archicad.",
            style="Muted.TLabel",
            justify="left",
        ).grid(row=1, column=0, sticky="ew", pady=(3, 0))

        ttk.Separator(self.root).grid(row=1, column=0, sticky="ew")

        body = ttk.Frame(self.root, padding=(16, 12))
        body.grid(row=2, column=0, sticky="nsew")
        body.columnconfigure(0, weight=1)
        body.rowconfigure(3, weight=1)

        self._build_form(body)

        self.summary = ttk.Label(body, text="", style="Muted.TLabel", justify="left")
        self.summary.grid(row=2, column=0, sticky="ew", pady=(10, 4))

        frame = ttk.Frame(body)
        frame.grid(row=3, column=0, sticky="nsew")
        frame.columnconfigure(0, weight=1)
        frame.rowconfigure(0, weight=1)

        self.tree = ttk.Treeview(
            frame,
            columns=("text", "class", "story"),
            show="headings",
            selectmode="extended",
        )
        for column, heading, width, stretch in (
            ("text", "Label text", 400, True),
            ("class", "Class", 80, False),
            ("story", "Story / view", 160, False),
        ):
            self.tree.heading(column, text=heading)
            self.tree.column(column, width=width, anchor="w", stretch=stretch)
        self.tree.tag_configure("symbol", foreground="#777777")
        self.tree.bind("<<TreeviewSelect>>", self._on_tree_select)
        self.tree.bind("<Double-1>", self._on_double_click)
        scrollbar = ttk.Scrollbar(frame, orient="vertical", command=self.tree.yview)
        self.tree.configure(yscrollcommand=scrollbar.set)
        self.tree.grid(row=0, column=0, sticky="nsew")
        scrollbar.grid(row=0, column=1, sticky="ns")

        ttk.Separator(self.root).grid(row=3, column=0, sticky="ew")

        footer = ttk.Frame(self.root, padding=(16, 8))
        footer.grid(row=4, column=0, sticky="ew")
        footer.columnconfigure(0, weight=1)
        self.status = ttk.Label(footer, text="", foreground=STATUS_COLORS["info"])
        self.status.grid(row=0, column=0, sticky="w")
        buttons = ttk.Frame(footer)
        buttons.grid(row=0, column=1, sticky="e")
        self.select_button = ttk.Button(
            buttons, text="Select in Archicad", command=self._guarded(self.select_rows)
        )
        self.select_button.pack(side="left", padx=(0, 6))
        ttk.Button(buttons, text="Close", command=self.close).pack(side="left")

        self.set_status("Type a search text and press Search.")

    # -- layout ------------------------------------------------------------ #

    def _build_form(self, parent) -> None:
        form = self.ttk.LabelFrame(parent, text="Search", padding=(10, 8))
        form.grid(row=0, column=0, sticky="ew")
        form.columnconfigure(1, weight=1)

        self.ttk.Label(form, text="Contains text:").grid(row=0, column=0, sticky="w")
        self.text = self.tk.StringVar()
        entry = self.ttk.Entry(form, textvariable=self.text)
        entry.grid(row=0, column=1, columnspan=2, sticky="ew", padx=(6, 0))
        entry.bind("<Return>", lambda _event: self.search())

        self.match_case = self.tk.BooleanVar(value=False)
        self.ttk.Checkbutton(form, text="Match case", variable=self.match_case).grid(
            row=0, column=3, sticky="w", padx=(10, 0)
        )

        self.scope = self.tk.StringVar(value="view")
        self.ttk.Label(form, text="Search in:").grid(
            row=1, column=0, sticky="nw", pady=(8, 0)
        )
        scope_row = self.ttk.Frame(form)
        scope_row.grid(row=1, column=1, columnspan=2, sticky="w", padx=(6, 0), pady=(8, 0))
        for value, label in (
            ("view", "Current view"),
            ("project", "Whole project"),
            ("selection", "Selection"),
        ):
            self.ttk.Radiobutton(
                scope_row, text=label, value=value, variable=self.scope
            ).pack(side="left", padx=(0, 12))

        self.search_button = self.ttk.Button(
            form, text="Search", command=self._guarded(self.search)
        )
        self.search_button.grid(row=1, column=3, sticky="e", pady=(8, 0))

        self.ttk.Label(
            form,
            text="Labels are matched by the text they display in the view.",
            style="Muted.TLabel",
            justify="left",
        ).grid(row=2, column=0, columnspan=4, sticky="w", pady=(8, 0))

    # -- state ------------------------------------------------------------- #

    def set_status(self, text: str, kind: str = "info") -> None:
        self.status.configure(text=text, foreground=STATUS_COLORS.get(kind, STATUS_COLORS["info"]))
        self.root.update_idletasks()

    def _set_busy(self, busy: bool) -> None:
        for button in (self.search_button, self.select_button):
            if button is not None:
                button.state(["disabled"] if busy else ["!disabled"])
        self.root.configure(cursor="watch" if busy else "")
        self.root.update()

    def _guarded(self, action):
        """Shows an unexpected failure in the status line instead of killing the window."""
        def run():
            try:
                action()
            except ArchicadError as exc:
                self.set_status(str(exc), "error")
            except Exception as exc:  # noqa: BLE001 - the window must stay usable
                traceback.print_exc()
                self.set_status(f"Unexpected error: {type(exc).__name__}: {exc}", "error")
        return run

    # -- search ------------------------------------------------------------ #

    def search(self) -> None:
        scope = self.scope.get()
        self._set_busy(True)
        self.set_status(f"Searching {SCOPE_TEXT[scope]}...")
        try:
            self.results = self.finder.find(
                self.text.get(), bool(self.match_case.get()), scope
            )
        except ArchicadError as exc:
            self.results = []
            self._fill_tree()
            self.summary.configure(text="")
            self.set_status(str(exc), "error")
            return
        finally:
            self._set_busy(False)

        self._fill_tree()
        count = len(self.results)
        phrase = self.text.get().strip()
        summary = (
            f"{count} label(s) found in {SCOPE_TEXT[scope]}"
            + (f" containing {phrase!r}." if phrase else ".")
        )
        outside = sum(
            1
            for label in self.results
            if label.database
            and self.finder.current_database
            and label.database != self.finder.current_database
        )
        if outside:
            summary += (
                f" {outside} result(s) are in another view: open it to highlight "
                "or select them."
            )
        if self.finder.notes:
            summary += " " + " ".join(self.finder.notes)
        self.summary.configure(text=summary)
        if count:
            self.set_status("Select rows to highlight them in the current view.", "ok")
        else:
            self.set_status(
                "No label matched. Symbol labels are matched by the text Archicad "
                "draws for them.",
                "warning",
            )

    def _fill_tree(self) -> None:
        if self._highlight_after is not None:
            self.root.after_cancel(self._highlight_after)
            self._highlight_after = None
        self.tree.delete(*self.tree.get_children())
        for index, label in enumerate(self.results):
            tags = ("symbol",) if label.label_class == "Symbol" else ()
            self.tree.insert(
                "",
                "end",
                iid=str(index),
                values=(label.text, label.label_class, label.location),
                tags=tags,
            )
        try:
            self.finder.clear_highlight()
        except ArchicadError:
            pass

    # -- highlight and selection ------------------------------------------- #

    def _selected_labels(self) -> list[FoundLabel]:
        return [self.results[int(row)] for row in self.tree.selection()]

    def _on_tree_select(self, _event=None) -> None:
        if self._highlight_after is not None:
            self.root.after_cancel(self._highlight_after)
        self._highlight_after = self.root.after(60, self._apply_highlight)

    def _apply_highlight(self) -> None:
        self._highlight_after = None
        try:
            self.finder.highlight(self._selected_labels())
        except ArchicadError as exc:
            self.set_status(str(exc), "error")

    def select_rows(self) -> None:
        labels = self._selected_labels() or self.results
        if not labels:
            self.set_status("Search first; there is nothing to select.", "warning")
            return
        accepted = self.finder.select(labels)
        if accepted:
            scope = "chosen" if self.tree.selection() else "found"
            self.set_status(f"Selected {accepted} {scope} label(s) in Archicad.", "ok")
        else:
            self.set_status("Archicad did not accept the selection.", "warning")

    def select_focused(self) -> None:
        row = self.tree.focus()
        if not row:
            return
        label = self.results[int(row)]
        accepted = self.finder.select([label])
        if accepted:
            self.set_status(f"Added label {label.text!r} to the selection.", "ok")
        else:
            self.set_status("Archicad did not accept the selection.", "warning")

    def _on_double_click(self, event) -> None:
        # A double-click on a heading must not select the row that had focus.
        if self.tree.identify_region(event.x, event.y) != "cell":
            return
        self._guarded(self.select_focused)()

    # -- lifecycle --------------------------------------------------------- #

    def close(self) -> None:
        try:
            self.finder.clear_highlight()
        except ArchicadError:
            pass
        self.root.destroy()

    def run(self) -> None:
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.bind("<Escape>", lambda _event: self.close())
        self.root.mainloop()


# --------------------------------------------------------------------------- #
# Start
# --------------------------------------------------------------------------- #


def main() -> int:
    argv = sys.argv[1:]
    if "--self-check" in argv:
        assert port_from_argv([]) == DEFAULT_PORT
        assert port_from_argv(["--port", "12345"]) == 12345
        assert port_from_argv(["--port=12345"]) == 12345
        assert port_from_argv(["--other", "x", "--port", "1"]) == 1
        return 0
    try:
        port = port_from_argv(argv)
    except ValueError:
        print("The --port argument is not a number.", file=sys.stderr)
        return 1
    try:
        window = LabelFinderWindow(LabelFinder(TapirClient(port=port)))
    except Exception as exc:  # noqa: BLE001 - report the reason instead of a traceback
        print(f"The window could not be opened: {exc}", file=sys.stderr)
        return 1
    window.run()
    return 0


if __name__ == "__main__":
    sys.exit(main())
