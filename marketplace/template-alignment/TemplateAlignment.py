# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "classification-attributes"
# archicad-versions = [27, 28, 29, 30]
# min-tapir-version = "2.2.0"
# changes = "model"
# ///

"""
Template Alignment

Brings a project that was upgraded from an older Archicad onto the template of the new version in one
pass. It lists the attributes of the project next to those of a template you pick, says for each one
whether the template has the same, something similar or nothing, and whether the project uses it. You
decide per row, or for many rows at once, what happens: keep it, take the template's version, replace
it with another attribute, delete it, rename it so it does not clash with the template, or import an
attribute only the template has. The decisions are saved so you can go on later, and can be exported to
Excel. Nothing changes until you press Apply and confirm the list of changes; then a report says what
was changed and what could not be.

Two more tabs move the values of an old property to another property before the old one is deleted,
and move the elements of an old classification system (for example Archicad Classification 26) to the
items of the same ID in a new one (Archicad Classification 28).
"""

import datetime
import difflib
import json
import os
import re
import sys
import tkinter as tk
import urllib.error
import urllib.request
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

try:
    import aclib
    from utilities.archicad import ArchicadError, batched, item_errors, run_command, run_tapir
    from utilities.export import FILE_TYPES, write_workbook
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

SCRIPT_NAME = "Template Alignment"

# The attribute types, in the order they are listed and handled. Per type: its label, its name in
# GetUnusedAttributes (None: the usage is not known), whether DeleteAndReplaceAttributes can replace it,
# and whether ImportAttributesFromProject / GetAttributesFromProject read it from a closed file.
ATTRIBUTE_TYPES = [
    # type,              label,                 usage name,          replace, from a closed file
    ("Line",             "Line Types",          "lineType",          True,  True),
    ("Fill",             "Fill Types",          "fill",              True,  True),
    ("Surface",          "Surfaces",            "surface",           True,  False),
    ("BuildingMaterial", "Building Materials",  "buildingMaterial",  True,  False),
    ("Composite",        "Composites",          "composite",         False, True),
    ("Profile",          "Profiles",            "profile",           True,  True),
    ("Layer",            "Layers",              "layer",             True,  False),
    ("LayerCombination", "Layer Combinations",  None,                False, True),
    ("PenTable",         "Pen Sets",            "penTable",          False, True),
    ("ZoneCategory",     "Zone Categories",     "zoneCategory",      True,  True),
    ("OperationProfile", "Operation Profiles",  None,                False, True),
]
TYPE_LABELS = {t[0]: t[1] for t in ATTRIBUTE_TYPES}
USAGE_NAMES = {t[0]: t[2] for t in ATTRIBUTE_TYPES if t[2]}
REPLACEABLE = {t[0] for t in ATTRIBUTE_TYPES if t[3]}
FROM_FILE = {t[0] for t in ATTRIBUTE_TYPES if t[4]}
# The order ImportAttributesFromProject needs: lines and fills before what refers to them.
IMPORT_ORDER = ["Line", "Fill", "ZoneCategory", "PenTable", "OperationProfile", "Composite", "Profile", "LayerCombination"]

# What the template has for a row of the project.
SAME, SIMILAR, NONE, TEMPLATE_ONLY, NOT_READ = "same", "similar", "none", "template only", "template not read"
SIMILARITY_CUTOFF = 0.82

# The decisions. A row's decision is one of these; "Replace" and "Delete" of a used attribute name a replacement.
KEEP, TAKE, REPLACE, DELETE, RENAME, IMPORT, SKIP = (
    "Keep", "Take template", "Replace with", "Delete", "Rename (prefix)", "Import", "Leave out")
PROJECT_ACTIONS = [KEEP, TAKE, REPLACE, DELETE, RENAME]
TEMPLATE_ACTIONS = [SKIP, IMPORT]

ARCHICAD_PORTS = range(19723, 19744)
DECISIONS_FOLDER = Path.home() / "Documents" / "Tapir" / "template-alignment"
PREVIEW_LINES = 40


def _now() -> str:
    return datetime.datetime.now().strftime("%Y-%m-%d %H%M")


def _normalized(name: str) -> str:
    """ The name without case, surrounding spaces, repeated spaces and separators, to find similar names. """
    return re.sub(r"[\s_\-.]+", " ", name.casefold()).strip()


def _errors_of(results: list) -> list[str]:
    """ The error messages of execution results ({"success": false, "error": ...}) and error items. """
    return item_errors([r for r in results if isinstance(r, dict) and (r.get("success") is False or "error" in r)])


def run_tapir_at(port: int, command: str, parameters: dict | None = None, timeout: float = 60) -> dict:
    """ Runs a Tapir command in another Archicad, the one that has the template open. """
    body = {"command": "API.ExecuteAddOnCommand", "parameters": {
        "addOnCommandId": {"commandNamespace": "TapirCommand", "commandName": command},
        "addOnCommandParameters": parameters or {}}}
    request = urllib.request.Request(f"http://127.0.0.1:{port}", json.dumps(body).encode("utf-8"),
                                     {"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(request, timeout=timeout) as answer:
            data = json.loads(answer.read())
    except (urllib.error.URLError, ConnectionError, OSError, ValueError) as e:
        raise ArchicadError(f"The Archicad on port {port} does not answer: {e}") from e
    if not data.get("succeeded"):
        raise ArchicadError(f"{command} failed in the Archicad on port {port}: {data.get('error', {}).get('message', '')}")
    response = (data.get("result") or {}).get("addOnCommandResponse") or {}
    if "error" in response:
        raise ArchicadError(f"{command} in the Archicad on port {port}: {response['error'].get('message', '')}")
    return response


def other_archicads() -> list[tuple[int, str]]:
    """ The other running Archicads with Tapir, by port, with the name of their project. """
    found = []
    for port in ARCHICAD_PORTS:
        if port == aclib.port:
            continue
        try:
            info = run_tapir_at(port, "GetProjectInfo", timeout=0.5)
        except ArchicadError:
            continue
        name = "Untitled" if info.get("isUntitled") else info.get("projectName") or "?"
        found.append((port, name))
    return found


class TemplateAlignment:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Compares the attributes of this project with a template and applies your decisions in one go. "
            "Pick the template, press Compare, set a decision for each row (select several rows to set them "
            "at once), then Apply. Nothing changes before you confirm the list of changes.",
            min_width=980, min_height=700)
        self.project_name = "Untitled"
        self.rows: list[dict] = []
        self.rows_by_key: dict[str, dict] = {}
        self.project_attributes: dict[str, list[dict]] = {}
        self.template_names: dict[str, list[str]] = {}
        self.report: list[list] = []
        self.properties: list[dict] = []
        self.systems: list[dict] = []
        self.other_ports: list[tuple[int, str]] = []
        self._build_body()
        self.window.add_button("Export...", self.export)
        self.window.add_button("Save decisions", self.save_decisions)
        self.window.add_button("Apply...", self.apply)
        self.window.add_button("Compare", self.compare, primary=True)

    # ---- the window ----

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(1, weight=1)

        source = ttk.LabelFrame(body, text="Template", padding=(10, 6))
        source.grid(row=0, column=0, sticky="ew")
        source.columnconfigure(1, weight=1)
        ttk.Label(source, text="Template file:").grid(row=0, column=0, sticky="w")
        self.template_path = tk.StringVar()
        ttk.Entry(source, textvariable=self.template_path).grid(row=0, column=1, sticky="ew", padx=6)
        ttk.Button(source, text="Browse...", command=self.window.guarded(self.browse_template)).grid(row=0, column=2)
        ttk.Label(source, text="Template open in:").grid(row=1, column=0, sticky="w", pady=(6, 0))
        self.other_archicad = tk.StringVar()
        self.other_box = ttk.Combobox(source, textvariable=self.other_archicad, state="readonly")
        self.other_box.grid(row=1, column=1, sticky="ew", padx=6, pady=(6, 0))
        ttk.Button(source, text="Find", command=self.window.guarded(self.find_archicads)).grid(row=1, column=2, pady=(6, 0))
        ttk.Label(source, style="Muted.TLabel", wraplength=900, justify="left", text=(
            "Archicad reads Layers, Surfaces and Building Materials only from an open project. To compare them too, "
            "open the template in a second Archicad with Tapir and pick it here; the file above is still used to "
            "import the other attribute types.")).grid(row=2, column=0, columnspan=3, sticky="w", pady=(6, 0))

        self.tabs = ttk.Notebook(body)
        self.tabs.grid(row=1, column=0, sticky="nsew", pady=(8, 0))
        self._build_attributes_tab()
        self._build_properties_tab()
        self._build_classifications_tab()
        self._build_report_tab()

    def _build_attributes_tab(self) -> None:
        tab = ttk.Frame(self.tabs, padding=8)
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        self.tabs.add(tab, text="Attributes")

        filters = ttk.Frame(tab)
        filters.grid(row=0, column=0, sticky="ew")
        ttk.Label(filters, text="Type:").pack(side="left")
        self.type_filter = tk.StringVar(value="All types")
        type_box = ttk.Combobox(filters, textvariable=self.type_filter, state="readonly", width=20,
                                values=["All types"] + [t[1] for t in ATTRIBUTE_TYPES])
        type_box.pack(side="left", padx=(4, 12))
        type_box.bind("<<ComboboxSelected>>", lambda _e: self._fill_tree())
        ttk.Label(filters, text="Template has:").pack(side="left")
        self.match_filter = tk.StringVar(value="Anything")
        match_box = ttk.Combobox(filters, textvariable=self.match_filter, state="readonly", width=16,
                                 values=["Anything", SAME, SIMILAR, NONE, TEMPLATE_ONLY, NOT_READ])
        match_box.pack(side="left", padx=(4, 12))
        match_box.bind("<<ComboboxSelected>>", lambda _e: self._fill_tree())
        self.only_undecided = tk.BooleanVar(value=False)
        ttk.Checkbutton(filters, text="Only rows to decide", variable=self.only_undecided,
                        command=self._fill_tree).pack(side="left")
        self.count_label = ttk.Label(filters, text="", style="Muted.TLabel")
        self.count_label.pack(side="right")

        self.tree = make_tree(tab, [
            ("name", "Project attribute", 220, "w"),
            ("type", "Type", 120, "w"),
            ("used", "Used", 50, "center"),
            ("match", "Template has", 100, "w"),
            ("template", "Template attribute", 200, "w"),
            ("decision", "Decision", 110, "w"),
            ("target", "Replacement / new name", 200, "w"),
        ], height=14)
        self.tree.container.grid(row=1, column=0, sticky="nsew", pady=(6, 0))
        self.tree.tag_configure("same", foreground="#2e7d32")
        self.tree.tag_configure("similar", foreground="#ef6c00")
        self.tree.tag_configure("template", foreground="#1565c0")
        self.tree.tag_configure("unread", foreground="#777777")
        self.tree.bind("<<TreeviewSelect>>", lambda _e: self._show_selection())

        decide = ttk.LabelFrame(tab, text="Decision for the selected rows", padding=(10, 6))
        decide.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        decide.columnconfigure(3, weight=1)
        self.decision = tk.StringVar(value=KEEP)
        self.decision_box = ttk.Combobox(decide, textvariable=self.decision, state="readonly", width=16,
                                         values=PROJECT_ACTIONS + TEMPLATE_ACTIONS)
        self.decision_box.grid(row=0, column=0, sticky="w")
        self.decision_box.bind("<<ComboboxSelected>>", lambda _e: self._update_targets())
        ttk.Label(decide, text="Replacement:").grid(row=0, column=1, sticky="w", padx=(12, 4))
        self.target = tk.StringVar()
        self.target_box = ttk.Combobox(decide, textvariable=self.target, width=40)
        self.target_box.grid(row=0, column=2, columnspan=2, sticky="ew")
        ttk.Button(decide, text="Set", command=self.window.guarded(self.set_decision)).grid(row=0, column=4, padx=(8, 0))
        ttk.Label(decide, text="Prefix for Rename:").grid(row=1, column=0, sticky="w", pady=(6, 0))
        self.prefix = tk.StringVar(value="Own - ")
        ttk.Entry(decide, textvariable=self.prefix, width=16).grid(row=1, column=1, sticky="w", padx=(12, 4), pady=(6, 0))
        ttk.Button(decide, text="Suggest decisions", command=self.window.guarded(self.suggest)).grid(
            row=1, column=2, sticky="w", pady=(6, 0))
        self.by_index = tk.BooleanVar(value=False)
        ttk.Checkbutton(decide, variable=self.by_index, text=(
            "Keep references by index: imported Composites, Profiles and Layer Combinations refer to the Building "
            "Material, Surface and Layer of the same index (only when project and template come from the same "
            "template)")).grid(
            row=2, column=0, columnspan=5, sticky="w", pady=(6, 0))

    def _build_properties_tab(self) -> None:
        tab = ttk.Frame(self.tabs, padding=8)
        tab.columnconfigure(1, weight=1)
        self.tabs.add(tab, text="Properties")
        ttk.Label(tab, wraplength=900, justify="left", text=(
            "Moves the values of an old custom property to another property, for every element that has a value "
            "of its own in the old one, before the old property is deleted. Archicad cannot do that when it "
            "deletes a property.")).grid(row=0, column=0, columnspan=3, sticky="w")
        ttk.Label(tab, text="Move the values of:").grid(row=1, column=0, sticky="w", pady=(10, 0))
        self.source_property = tk.StringVar()
        self.source_property_box = ttk.Combobox(tab, textvariable=self.source_property, state="readonly")
        self.source_property_box.grid(row=1, column=1, sticky="ew", pady=(10, 0), padx=6)
        ttk.Label(tab, text="to:").grid(row=2, column=0, sticky="w", pady=(6, 0))
        self.target_property = tk.StringVar()
        self.target_property_box = ttk.Combobox(tab, textvariable=self.target_property, state="readonly")
        self.target_property_box.grid(row=2, column=1, sticky="ew", pady=(6, 0), padx=6)
        self.overwrite_values = tk.BooleanVar(value=False)
        ttk.Checkbutton(tab, text="Overwrite values the elements already have in the new property",
                        variable=self.overwrite_values).grid(row=3, column=1, sticky="w", pady=(6, 0))
        self.delete_property = tk.BooleanVar(value=True)
        ttk.Checkbutton(tab, text="Delete the old property when every value was moved",
                        variable=self.delete_property).grid(row=4, column=1, sticky="w")
        buttons = ttk.Frame(tab)
        buttons.grid(row=5, column=1, sticky="w", pady=(10, 0))
        ttk.Button(buttons, text="Read properties", command=self.window.guarded(self.read_properties)).pack(side="left")
        ttk.Button(buttons, text="Move values...", command=self.window.guarded(self.move_property_values)).pack(
            side="left", padx=(8, 0))

    def _build_classifications_tab(self) -> None:
        tab = ttk.Frame(self.tabs, padding=8)
        tab.columnconfigure(1, weight=1)
        self.tabs.add(tab, text="Classifications")
        ttk.Label(tab, wraplength=900, justify="left", text=(
            "Classifies every element of an old classification system with the item of the same ID in a new "
            "system, for example from Archicad Classification 26 to 28. Import the new system first (Classification "
            "Manager > Import). Items without an item of the same ID are listed and left alone.")).grid(
            row=0, column=0, columnspan=3, sticky="w")
        ttk.Label(tab, text="From the system:").grid(row=1, column=0, sticky="w", pady=(10, 0))
        self.source_system = tk.StringVar()
        self.source_system_box = ttk.Combobox(tab, textvariable=self.source_system, state="readonly")
        self.source_system_box.grid(row=1, column=1, sticky="ew", pady=(10, 0), padx=6)
        ttk.Label(tab, text="to the system:").grid(row=2, column=0, sticky="w", pady=(6, 0))
        self.target_system = tk.StringVar()
        self.target_system_box = ttk.Combobox(tab, textvariable=self.target_system, state="readonly")
        self.target_system_box.grid(row=2, column=1, sticky="ew", pady=(6, 0), padx=6)
        self.match_by_name = tk.BooleanVar(value=True)
        ttk.Checkbutton(tab, text="Match an item without the same ID by its name",
                        variable=self.match_by_name).grid(row=3, column=1, sticky="w", pady=(6, 0))
        self.delete_system = tk.BooleanVar(value=False)
        ttk.Checkbutton(tab, text="Delete the old system when every element was moved",
                        variable=self.delete_system).grid(row=4, column=1, sticky="w")
        buttons = ttk.Frame(tab)
        buttons.grid(row=5, column=1, sticky="w", pady=(10, 0))
        ttk.Button(buttons, text="Read systems", command=self.window.guarded(self.read_systems)).pack(side="left")
        ttk.Button(buttons, text="Move elements...", command=self.window.guarded(self.move_classifications)).pack(
            side="left", padx=(8, 0))

    def _build_report_tab(self) -> None:
        tab = ttk.Frame(self.tabs, padding=8)
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(0, weight=1)
        self.tabs.add(tab, text="Report")
        self.report_tree = make_tree(tab, [
            ("what", "What", 300, "w"),
            ("action", "Action", 140, "w"),
            ("result", "Result", 90, "w"),
            ("details", "Details", 420, "w"),
        ], height=14)
        self.report_tree.container.grid(row=0, column=0, sticky="nsew")
        self.report_tree.tag_configure("failed", foreground="#c62828")
        self.report_tree.tag_configure("done", foreground="#2e7d32")

    # ---- the template ----

    def browse_template(self) -> None:
        path = filedialog.askopenfilename(parent=self.window.root, title="Pick the template",
                                          filetypes=[("Archicad template or project", "*.tpl *.pln"),
                                                     ("All files", "*.*")])
        if path:
            self.template_path.set(os.path.normpath(path))

    def find_archicads(self) -> None:
        with self.window.busy("Looking for other running Archicads..."):
            self.other_ports = other_archicads()
        values = ["(none)"] + [f"{name} (port {port})" for port, name in self.other_ports]
        self.other_box.configure(values=values)
        self.other_box.current(1 if len(values) > 1 else 0)
        if self.other_ports:
            self.window.set_status(f"Found {len(self.other_ports)} other Archicad(s) with Tapir.", "ok")
        else:
            self.window.set_status("No other Archicad with Tapir is running.", "warning")

    def _template_port(self) -> int | None:
        index = self.other_box.current()
        return self.other_ports[index - 1][0] if 1 <= index <= len(self.other_ports) else None

    def _read_template(self) -> tuple[dict[str, list[str]], list[str]]:
        """ The names of the template's attributes by type, and the types that could not be read. """
        names: dict[str, list[str]] = {}
        port = self._template_port()
        path = self.template_path.get().strip()
        if port is not None:
            for attribute_type, label, *_ in ATTRIBUTE_TYPES:
                try:
                    attributes = run_tapir_at(port, "GetAttributesByType", {"attributeType": attribute_type})
                    names[attribute_type] = [a.get("name", "") for a in attributes.get("attributes", [])]
                except ArchicadError as e:
                    print(f"{label} of the open template: {e}")
        if path:
            wanted = [t for t in FROM_FILE if t not in names]
            if wanted:
                result = run_tapir("GetAttributesFromProject", {"projectFilePath": path, "attributeTypes": wanted})
                for attribute_type, item in zip(wanted, result.get("attributesByType", [])):
                    if "error" in item:
                        print(f"{TYPE_LABELS[attribute_type]} of {path}: {item['error'].get('message', '')}")
                    else:
                        names[attribute_type] = [a.get("name", "") for a in item.get("attributes", [])]
        unread = [t for t, *_ in ATTRIBUTE_TYPES if t not in names]
        return names, unread

    # ---- comparing ----

    def compare(self) -> None:
        path = self.template_path.get().strip()
        if not path and self._template_port() is None:
            self.window.set_status("Pick the template file first (or a second Archicad that has it open).", "warning")
            return
        if path and not os.path.isfile(path):
            self.window.set_status(f"The template file does not exist: {path}", "error")
            return
        with self.window.busy("Reading the project's attributes..."):
            info = run_tapir("GetProjectInfo")
            self.project_name = "Untitled" if info.get("isUntitled") else info.get("projectName") or "Untitled"
            self._read_project_attributes()
            self.window.set_status("Reading which attributes are used...")
            used = self._read_usage()
            self.window.set_status("Reading the template's attributes...")
            self.template_names, unread = self._read_template()
        self._build_rows(used)
        loaded = self._load_decisions()
        self._fill_tree()
        message = f"Compared {len(self.rows)} rows."
        if loaded:
            message += f" {loaded} saved decision(s) restored."
        if unread:
            message += " Not read from the template: " + ", ".join(TYPE_LABELS[t] for t in unread) + "."
            self.window.set_status(message, "warning")
        else:
            self.window.set_status(message, "ok")

    def _read_project_attributes(self) -> None:
        self.project_attributes = {}
        for attribute_type, label, *_ in ATTRIBUTE_TYPES:
            try:
                self.project_attributes[attribute_type] = run_tapir(
                    "GetAttributesByType", {"attributeType": attribute_type}).get("attributes", [])
            except ArchicadError as e:
                print(f"Skipping {label}: {e}")
                self.project_attributes[attribute_type] = []

    def _read_usage(self) -> dict[str, set[str] | None]:
        """ Per type the guids of the unused attributes, or None when the usage is not known. """
        unused: dict[str, set[str] | None] = {t: None for t, *_ in ATTRIBUTE_TYPES}
        try:
            result = run_tapir("GetUnusedAttributes")
        except ArchicadError as e:
            print(f"Which attributes are used could not be read: {e}")
            return unused
        by_usage = {v: k for k, v in USAGE_NAMES.items()}
        for summary in result.get("attributeTypes", []):
            attribute_type = by_usage.get(summary.get("type"))
            if attribute_type:
                unused[attribute_type] = {a["attributeId"]["guid"] for a in summary.get("unusedAttributes", [])}
        for warning in result.get("warnings", []):
            print(f"GetUnusedAttributes: {warning}")
        return unused

    def _build_rows(self, unused: dict[str, set[str] | None]) -> None:
        self.rows = []
        for attribute_type, *_ in ATTRIBUTE_TYPES:
            template = self.template_names.get(attribute_type)
            template_left = list(template or [])
            normalized = {_normalized(n): n for n in template or []}
            for attribute in self.project_attributes.get(attribute_type, []):
                name = attribute.get("name", "")
                guid = attribute["attributeId"]["guid"]
                unused_guids = unused.get(attribute_type)
                row = {"key": f"{attribute_type}\t{name}", "type": attribute_type, "name": name,
                       "attributeId": attribute["attributeId"],
                       "folder": " / ".join(attribute.get("folderPath", [])),
                       "used": None if unused_guids is None else guid not in unused_guids,
                       "match": NOT_READ, "template": "", "decision": KEEP, "target": ""}
                if template is not None:
                    if name in template:
                        row["match"], row["template"] = SAME, name
                    elif _normalized(name) in normalized:
                        row["match"], row["template"] = SIMILAR, normalized[_normalized(name)]
                    else:
                        close = difflib.get_close_matches(name, template, n=1, cutoff=SIMILARITY_CUTOFF)
                        row["match"], row["template"] = (SIMILAR, close[0]) if close else (NONE, "")
                    if row["template"] in template_left and row["match"] == SAME:
                        template_left.remove(row["template"])
                self.rows.append(row)
            project_names = {a.get("name", "") for a in self.project_attributes.get(attribute_type, [])}
            similar_targets = {r["template"] for r in self.rows if r["type"] == attribute_type and r["match"] == SIMILAR}
            for name in template_left:
                if name in project_names:
                    continue
                self.rows.append({"key": f"{attribute_type}\t{name}\ttemplate", "type": attribute_type, "name": "",
                                  "attributeId": None, "folder": "", "used": None, "match": TEMPLATE_ONLY,
                                  "template": name, "decision": IMPORT if name in similar_targets else SKIP,
                                  "target": ""})
        for number, row in enumerate(self.rows):
            row["iid"] = str(number)
            row["default"] = row["decision"]
        self.rows_by_key = {r["key"]: r for r in self.rows}

    # ---- the list ----

    def _visible_rows(self) -> list[dict]:
        type_label = self.type_filter.get()
        match = self.match_filter.get()
        rows = self.rows
        if type_label != "All types":
            rows = [r for r in rows if TYPE_LABELS[r["type"]] == type_label]
        if match != "Anything":
            rows = [r for r in rows if r["match"] == match]
        if self.only_undecided.get():
            rows = [r for r in rows if r["match"] in (SIMILAR, NONE) and r["decision"] == KEEP]
        return rows

    def _fill_tree(self) -> None:
        self.tree.delete(*self.tree.get_children())
        rows = self._visible_rows()
        for row in rows:
            used = "" if row["used"] is None else ("yes" if row["used"] else "no")
            tag = {SAME: "same", SIMILAR: "similar", TEMPLATE_ONLY: "template", NOT_READ: "unread"}.get(row["match"], "")
            # the row's number as the item id: an attribute name may hold characters Tk reads as list syntax
            self.tree.insert("", "end", iid=row["iid"], tags=(tag,), values=(
                row["name"] or "–", TYPE_LABELS[row["type"]], used, row["match"], row["template"],
                row["decision"], row["target"]))
        decided = sum(1 for r in self.rows if r["decision"] not in (KEEP, SKIP))
        self.count_label.configure(text=f"{len(rows)} of {len(self.rows)} rows shown, {decided} change(s) decided")

    def _selected_rows(self) -> list[dict]:
        return [self.rows[int(i)] for i in self.tree.selection() if i.isdigit() and int(i) < len(self.rows)]

    def _show_selection(self) -> None:
        rows = self._selected_rows()
        if not rows:
            return
        first = rows[0]
        self.decision.set(first["decision"])
        self.target.set(first["target"])
        self._update_targets()

    def _update_targets(self) -> None:
        """ Offers the attributes of the selected rows' type as replacements: the project's and the template's. """
        rows = self._selected_rows()
        types = {r["type"] for r in rows}
        if len(types) != 1:
            self.target_box.configure(values=[])
            return
        attribute_type = types.pop()
        project = [a.get("name", "") for a in self.project_attributes.get(attribute_type, [])]
        template = [n for n in self.template_names.get(attribute_type, []) if n not in project]
        values = sorted(project, key=str.casefold) + [f"{n} (from the template)" for n in sorted(template, key=str.casefold)]
        self.target_box.configure(values=values)
        if self.decision.get() in (REPLACE, DELETE) and not self.target.get() and len(rows) == 1 and rows[0]["template"]:
            self.target.set(rows[0]["template"] if rows[0]["template"] in project
                            else f"{rows[0]['template']} (from the template)")

    def set_decision(self) -> None:
        rows = self._selected_rows()
        if not rows:
            self.window.set_status("Select the rows first.", "warning")
            return
        decision = self.decision.get()
        target = self.target.get().strip()
        if target.endswith(" (from the template)"):
            target = target[:-len(" (from the template)")]
        skipped = []
        for row in rows:
            problem = self._check_decision(row, decision, target)
            if problem:
                skipped.append(f"{row['name'] or row['template']}: {problem}")
                continue
            row["decision"] = decision
            row["target"] = (target if decision in (REPLACE, DELETE)
                             else self.prefix.get() + row["name"] if decision == RENAME else "")
        self._fill_tree()
        for line in skipped:
            print(f"Not set: {line}")
        if skipped:
            self.window.set_status(f"{len(rows) - len(skipped)} row(s) set, {len(skipped)} not: {skipped[0]}", "warning")
        else:
            self.window.set_status(f"{len(rows)} row(s) set to {decision}.", "ok")

    def _check_decision(self, row: dict, decision: str, target: str) -> str:
        """ Why the decision cannot be set for the row, or "" when it can. """
        attribute_type = row["type"]
        if decision not in PROJECT_ACTIONS + TEMPLATE_ACTIONS:
            return f"'{decision}' is no decision"
        if row["attributeId"] is None:
            if decision not in TEMPLATE_ACTIONS:
                return "the attribute is only in the template; Import or Leave out"
            if decision == IMPORT and attribute_type not in FROM_FILE:
                return f"Archicad cannot import {TYPE_LABELS[attribute_type]} from a file"
            return ""
        if decision in TEMPLATE_ACTIONS:
            return "the attribute is in the project; Import is for rows only the template has"
        if decision == TAKE:
            if not row["template"]:
                return "the template has no attribute to take"
            if attribute_type not in FROM_FILE:
                return f"Archicad cannot import {TYPE_LABELS[attribute_type]} from a file; use Replace with an attribute of the project"
            if row["template"] != row["name"] and attribute_type not in REPLACEABLE:
                return f"Archicad cannot replace {TYPE_LABELS[attribute_type]}; the names differ, so only Keep, Rename or Delete"
            if not self.template_path.get().strip():
                return "pick the template file to import from"
        if decision == REPLACE:
            if attribute_type not in REPLACEABLE:
                return f"Archicad cannot replace {TYPE_LABELS[attribute_type]} when it deletes them"
            if not target or target == row["name"]:
                return "pick another attribute as the replacement"
            if not self._target_available(attribute_type, target):
                return f"'{target}' is neither in the project nor importable from the template"
        if decision == DELETE:
            if self._needs_replacement(row):
                if attribute_type not in REPLACEABLE:
                    return "it is used (or its use is not known) and Archicad cannot replace it: delete it by hand"
                if not target or target == row["name"]:
                    return "it is used (or its use is not known): pick a replacement"
                if not self._target_available(attribute_type, target):
                    return f"'{target}' is neither in the project nor importable from the template"
        if decision == RENAME and not self.prefix.get():
            return "type a prefix"
        return ""

    @staticmethod
    def _needs_replacement(row: dict) -> bool:
        """ Whether deleting the row's attribute needs a replacement: it is used, or its use is not known. Layer
        Combinations and Operation Profiles are not placed on elements, so they are deleted without one. """
        return row["type"] in USAGE_NAMES and row["used"] is not False

    def _target_available(self, attribute_type: str, name: str) -> bool:
        if any(a.get("name") == name for a in self.project_attributes.get(attribute_type, [])):
            return True
        return (attribute_type in FROM_FILE and bool(self.template_path.get().strip())
                and name in self.template_names.get(attribute_type, []))

    def suggest(self) -> None:
        """ Fills in the usual decisions for the rows still on Keep: the template's version of an attribute of
        the same name, its similar attribute as replacement, and unused attributes the template lacks deleted. """
        count = 0
        for row in self.rows:
            if row["attributeId"] is None or row["decision"] != KEEP:
                continue
            if row["match"] == SAME and not self._check_decision(row, TAKE, ""):
                row["decision"] = TAKE
            elif row["match"] == SIMILAR and not self._check_decision(row, REPLACE, row["template"]):
                row["decision"], row["target"] = REPLACE, row["template"]
            elif row["match"] == NONE and row["used"] is False:
                row["decision"] = DELETE
            else:
                continue
            count += 1
        for row in self.rows:
            if row["attributeId"] is None and row["decision"] == SKIP and row["type"] in FROM_FILE and any(
                    r["target"] == row["template"] and r["type"] == row["type"] for r in self.rows):
                row["decision"] = IMPORT
        self._fill_tree()
        self.window.set_status(f"Suggested {count} decision(s). Check them before you apply them.", "ok")

    # ---- saving, loading, exporting ----

    def _decisions_file(self) -> Path:
        safe = re.sub(r'[<>:"/\\|?*]+', "_", self.project_name).strip() or "Untitled"
        return DECISIONS_FOLDER / f"{safe}.json"

    def save_decisions(self) -> None:
        if not self.rows:
            self.window.set_status("Compare first.", "warning")
            return
        DECISIONS_FOLDER.mkdir(parents=True, exist_ok=True)
        data = {"project": self.project_name, "template": self.template_path.get().strip(),
                "prefix": self.prefix.get(), "saved": datetime.datetime.now().isoformat(timespec="seconds"),
                "decisions": {r["key"]: {"decision": r["decision"], "target": r["target"]}
                              for r in self.rows if r["decision"] != r["default"] or r["target"]}}
        path = self._decisions_file()
        path.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
        self.window.set_status(f"Saved {len(data['decisions'])} decision(s) to {path}.", "ok")

    def _load_decisions(self) -> int:
        path = self._decisions_file()
        if not path.is_file():
            return 0
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, ValueError) as e:
            print(f"The saved decisions in {path} could not be read: {e}")
            return 0
        if data.get("prefix"):
            self.prefix.set(data["prefix"])
        loaded = 0
        for key, saved in data.get("decisions", {}).items():
            row = self.rows_by_key.get(key)
            if row and not self._check_decision(row, saved.get("decision", ""), saved.get("target", "")):
                row["decision"], row["target"] = saved["decision"], saved.get("target", "")
                loaded += 1
        return loaded

    def export(self) -> None:
        if not self.rows and not self.report:
            self.window.set_status("Compare first.", "warning")
            return
        path = filedialog.asksaveasfilename(
            parent=self.window.root, title="Export the comparison and the report", defaultextension=".xlsx",
            filetypes=[FILE_TYPES[0]], initialfile=f"Template Alignment {self.project_name} {_now()}.xlsx")
        if not path:
            return
        sheets = [("Attributes", ["Type", "Project attribute", "Folder", "Used", "Template has", "Template attribute",
                                  "Decision", "Replacement / new name"],
                   [[TYPE_LABELS[r["type"]], r["name"], r["folder"],
                     "" if r["used"] is None else ("yes" if r["used"] else "no"),
                     r["match"], r["template"], r["decision"], r["target"]] for r in self.rows])]
        if self.report:
            sheets.append(("Report", ["What", "Action", "Result", "Details"], self.report))
        write_workbook(path, sheets)
        self.window.set_status(f"Exported to {os.path.basename(path)}.", "ok")

    # ---- the report ----

    def _report(self, what: str, action: str, result: str, details: str = "") -> None:
        self.report.append([what, action, result, details])
        self.report_tree.insert("", "end", values=(what, action, result, details),
                                tags=("failed" if result == "failed" else "done" if result == "done" else "",))
        if result == "failed":
            print(f"{what}: {action} failed: {details}")

    # ---- applying the attribute decisions ----

    def _plan(self) -> dict:
        plan = {"import": {}, "overwrite": {}, "replace": {}, "delete": [], "rename": []}
        for row in self.rows:
            decision, attribute_type = row["decision"], row["type"]
            if decision in (KEEP, SKIP):
                continue
            if self._check_decision(row, decision, row["target"]):
                continue
            if decision == IMPORT:
                plan["import"].setdefault(attribute_type, set()).add(row["template"])
            elif decision == TAKE and row["template"] == row["name"]:
                plan["overwrite"].setdefault(attribute_type, set()).add(row["name"])
            elif decision == TAKE:
                plan["import"].setdefault(attribute_type, set()).add(row["template"])
                plan["replace"].setdefault(attribute_type, []).append((row, row["template"]))
            elif decision == REPLACE or (decision == DELETE and self._needs_replacement(row)):
                if not any(a.get("name") == row["target"] for a in self.project_attributes.get(attribute_type, [])):
                    plan["import"].setdefault(attribute_type, set()).add(row["target"])
                plan["replace"].setdefault(attribute_type, []).append((row, row["target"]))
            elif decision == DELETE:
                plan["delete"].append(row)
            elif decision == RENAME:
                plan["rename"].append(row)
        return plan

    def _plan_lines(self, plan: dict) -> list[str]:
        lines = []
        for attribute_type in IMPORT_ORDER:
            for name in sorted(plan["import"].get(attribute_type, ())):
                lines.append(f"Import {TYPE_LABELS[attribute_type]} '{name}' from the template")
            for name in sorted(plan["overwrite"].get(attribute_type, ())):
                lines.append(f"Overwrite {TYPE_LABELS[attribute_type]} '{name}' with the template's version")
        for attribute_type, pairs in plan["replace"].items():
            for row, target in pairs:
                lines.append(f"Delete {TYPE_LABELS[attribute_type]} '{row['name']}' and use '{target}' in its place")
        for row in plan["delete"]:
            lines.append(f"Delete {'the unused ' if row['used'] is False else ''}{TYPE_LABELS[row['type']]} '{row['name']}'")
        for row in plan["rename"]:
            lines.append(f"Rename {TYPE_LABELS[row['type']]} '{row['name']}' to '{row['target']}'")
        return lines

    def apply(self) -> None:
        if not self.rows:
            self.window.set_status("Compare first.", "warning")
            return
        plan = self._plan()
        lines = self._plan_lines(plan)
        if not lines:
            self.window.set_status("No row has a decision that changes something.", "warning")
            return
        shown = "\n".join(lines[:PREVIEW_LINES])
        if len(lines) > PREVIEW_LINES:
            shown += f"\n... and {len(lines) - PREVIEW_LINES} more (the palette's output lists all)."
        for line in lines:
            print(f"Planned: {line}")
        if not self.window.ask_ok_cancel(SCRIPT_NAME, f"{len(lines)} change(s) to the project:\n\n{shown}\n\n"
                                         "Archicad gets one Undo step per attribute type imported, one per type replaced, "
                                         "one for the deletions and one for the renames. Save the project first. Apply?"):
            return
        self.save_decisions()
        self.tabs.select(3)
        self.report_tree.delete(*self.report_tree.get_children())
        self.report = []
        with self.window.busy("Importing from the template..."):
            self._apply_imports(plan)
            self.window.set_status("Replacing attributes...")
            self._read_project_attributes()
            self._apply_replacements(plan)
            self.window.set_status("Deleting and renaming...")
            self._apply_deletions(plan)
            self._apply_renames(plan)
        failed = sum(1 for r in self.report if r[2] == "failed")
        self.window.set_status(f"Done: {len(self.report) - failed} change(s) made, {failed} failed. "
                               "Press Compare to see the project as it is now.", "warning" if failed else "ok")

    def _apply_imports(self, plan: dict) -> None:
        path = self.template_path.get().strip()
        # One call per type, in the order references need (lines and fills first), as attributeNames is not per type.
        for attribute_type in IMPORT_ORDER:
            for overwrite, names_by_type in ((False, plan["import"]), (True, plan["overwrite"])):
                wanted = names_by_type.get(attribute_type)
                if not wanted:
                    continue
                label = TYPE_LABELS[attribute_type]
                action = "Overwrite from the template" if overwrite else "Import from the template"
                try:
                    result = run_tapir("ImportAttributesFromProject", {
                        "projectFilePath": path, "attributeTypes": [attribute_type], "attributeNames": sorted(wanted),
                        "overwriteExisting": overwrite, "referencesByIndex": self.by_index.get()})
                except ArchicadError as e:
                    self._report(label, action, "failed", str(e))
                    continue
                for item in result.get("attributesByType", []):
                    if "error" in item:
                        self._report(label, action, "failed", item["error"].get("message", ""))
                        continue
                    found = set()
                    for imported in item.get("attributes", []):
                        if imported.get("name") not in wanted:
                            continue
                        found.add(imported["name"])
                        outcome = imported.get("result")
                        details = {"failed": (imported.get("error") or {}).get("message", ""),
                                   "skipped": "already in the project, kept as it is"}.get(outcome, outcome)
                        self._report(f"{label} '{imported['name']}'", action,
                                     "failed" if outcome == "failed" else "done", details)
                    for name in sorted(wanted - found):
                        self._report(f"{label} '{name}'", action, "failed", "not found in the template file")

    def _apply_replacements(self, plan: dict) -> None:
        for attribute_type, pairs in plan["replace"].items():
            label = TYPE_LABELS[attribute_type]
            by_name = {a.get("name"): a["attributeId"] for a in self.project_attributes.get(attribute_type, [])}
            items, rows = [], []
            for row, target in pairs:
                if target not in by_name:
                    self._report(f"{label} '{row['name']}'", f"Replace with '{target}'", "failed",
                                 f"'{target}' is not in the project: its import failed, see above")
                    continue
                items.append({"attributeId": row["attributeId"], "replacementAttributeId": by_name[target]})
                rows.append((row, target))
            if not items:
                continue
            try:
                result = run_tapir("DeleteAndReplaceAttributes", {"attributeType": attribute_type, "attributes": items})
            except ArchicadError as e:
                for row, target in rows:
                    self._report(f"{label} '{row['name']}'", f"Replace with '{target}'", "failed", str(e))
                continue
            for (row, target), item in zip(rows, result.get("attributes", [])):
                what, action = f"{label} '{row['name']}'", f"Replace with '{target}'"
                if "error" in item:
                    self._report(what, action, "failed", item["error"].get("message", ""))
                    continue
                details = f"{len(item.get('elements', []))} element(s) changed"
                hotlinked = [e.get("elementId", {}).get("guid", "") for e in item.get("hotlinkElements", [])]
                if hotlinked:
                    details += (f"; {len(hotlinked)} element(s) of hotlinked modules keep the old one, replace it in "
                                "their module files: " + ", ".join(hotlinked))
                if item.get("warnings"):
                    details += "; " + " ".join(item["warnings"])
                self._report(what, action, "done", details)

    def _apply_deletions(self, plan: dict) -> None:
        rows = plan["delete"]
        if not rows:
            return
        try:
            result = run_tapir("DeleteAttributes", {"attributesToDelete": [
                {"attributeType": r["type"], "attributeId": {"attributeId": r["attributeId"]}} for r in rows]})
        except ArchicadError as e:
            for row in rows:
                self._report(f"{TYPE_LABELS[row['type']]} '{row['name']}'", "Delete", "failed", str(e))
            return
        for row, item in zip(rows, result.get("executionResults", [])):
            failed = item.get("success") is False or "error" in item
            self._report(f"{TYPE_LABELS[row['type']]} '{row['name']}'", "Delete", "failed" if failed else "done",
                         (item.get("error") or {}).get("message", "") if failed else "")

    def _apply_renames(self, plan: dict) -> None:
        rows = plan["rename"]
        if not rows:
            return
        try:
            result = run_tapir("RenameAttributes", {"attributes": [
                {"attributeId": r["attributeId"], "newName": r["target"]} for r in rows]})
        except ArchicadError as e:
            for row in rows:
                self._report(f"{TYPE_LABELS[row['type']]} '{row['name']}'", "Rename", "failed", str(e))
            return
        for row, item in zip(rows, result.get("executionResults", [])):
            failed = item.get("success") is False
            self._report(f"{TYPE_LABELS[row['type']]} '{row['name']}'", f"Rename to '{row['target']}'",
                         "failed" if failed else "done", (item.get("error") or {}).get("message", "") if failed else "")

    # ---- properties ----

    def read_properties(self) -> None:
        with self.window.busy("Reading the custom properties..."):
            properties = run_tapir("GetAllProperties", {"propertyTypes": ["Custom"], "includeAvailability": False})
        self.properties = sorted(properties.get("properties", []),
                                 key=lambda p: (p.get("propertyGroupName", "").casefold(), p.get("propertyName", "").casefold()))
        labels = [self._property_label(p) for p in self.properties]
        self.source_property_box.configure(values=labels)
        self.target_property_box.configure(values=labels)
        self.window.set_status(f"{len(self.properties)} custom properties.", "ok")

    @staticmethod
    def _property_label(prop: dict) -> str:
        return f"{prop.get('propertyGroupName', '')} / {prop.get('propertyName', '')} ({prop.get('propertyValueType', '')})"

    def move_property_values(self) -> None:
        source_index, target_index = self.source_property_box.current(), self.target_property_box.current()
        if source_index < 0 or target_index < 0:
            self.window.set_status("Read the properties and pick both of them first.", "warning")
            return
        if source_index == target_index:
            self.window.set_status("Pick two different properties.", "warning")
            return
        source, target = self.properties[source_index], self.properties[target_index]
        if not target.get("propertyIsEditable", True) or target.get("isExpressionBased"):
            self.window.set_status("The new property cannot be written: it is not editable or has an expression.", "error")
            return
        default = source.get("defaultValueDisplay", "")
        with self.window.busy("Reading the values of every element..."):
            elements = run_tapir("GetAllElements").get("elements", [])
            moves, kept, unmovable = [], 0, []
            for chunk in batched(elements):
                values = run_tapir("GetPropertyValuesOfElements", {
                    "elements": chunk, "properties": [{"propertyId": source["propertyId"]},
                                                      {"propertyId": target["propertyId"]}]}
                                   ).get("propertyValuesForElements", [])
                if len(values) != len(chunk):
                    # Elements whose values were not answered may hold a value: the old property must stay.
                    unmovable += [e["elementId"].get("guid", "") for e in chunk[len(values):]]
                for element, item in zip(chunk, values):
                    pair = item.get("propertyValues", [])
                    if "error" in item or not pair or "error" in pair[0]:
                        if "error" in item or not pair:
                            unmovable.append(element["elementId"].get("guid", ""))
                        continue
                    old = pair[0].get("propertyValue", {}).get("value", "")
                    if old in ("", default):
                        continue
                    if len(pair) != 2 or "error" in pair[1]:
                        # A value of its own that the new property cannot take (not available for the element's
                        # classification): it is not moved, so the old property must stay.
                        unmovable.append(element["elementId"].get("guid", ""))
                        continue
                    new = pair[1].get("propertyValue", {}).get("value", "")
                    if old == new:
                        continue
                    if new and not self.overwrite_values.get():
                        kept += 1
                        continue
                    moves.append({"elementId": element["elementId"], "propertyId": target["propertyId"],
                                  "propertyValue": {"value": old}})
        what = f"{source.get('propertyName')} -> {target.get('propertyName')}"
        if not moves:
            self.window.set_status(f"No element has a value of its own in the old property to move"
                                   f"{f' ({kept} kept their value in the new one)' if kept else ''}"
                                   f"{f' ({len(unmovable)} cannot take the new one)' if unmovable else ''}.", "warning")
            if not self.delete_property.get() or kept or unmovable:
                return
        message = (f"{len(moves)} element(s) get the value of '{source.get('propertyName')}' in "
                   f"'{target.get('propertyName')}'.")
        if kept:
            message += f"\n{kept} element(s) already have a value in the new property and keep it."
        if unmovable:
            message += (f"\n{len(unmovable)} element(s) have a value in the old property that cannot be moved, as the new "
                        f"property is not available for them or could not be read; they keep it, e.g. "
                        + ", ".join(unmovable[:5]))
        if self.delete_property.get():
            message += (f"\n\nThen '{source.get('propertyName')}' is deleted, if every value was moved."
                        if not unmovable and not kept else f"\n\n'{source.get('propertyName')}' is kept, "
                        "as not every value is moved.")
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message + "\n\nApply?"):
            return
        self.tabs.select(3)
        if unmovable:
            self._report(f"Property {what}", "Move values", "skipped",
                         f"{len(unmovable)} element(s) keep their value in the old property, as the new property is "
                         f"not available for them or could not be read: " + ", ".join(unmovable))
        failures = []
        with self.window.busy("Writing the values..."):
            for chunk in batched(moves):
                results = run_tapir("SetPropertyValuesOfElements", {"elementPropertyValues": chunk}).get("executionResults", [])
                failures += _errors_of(results)
            self._report(f"Property {what}", "Move values", "failed" if failures else "done",
                         f"{len(moves) - len(failures)} of {len(moves)} value(s) moved"
                         + (f"; first error: {failures[0]}" if failures else ""))
            if self.delete_property.get() and not failures and not kept and not unmovable:
                result = run_tapir("DeletePropertyDefinitions", {"propertyIds": [{"propertyId": source["propertyId"]}]})
                errors = _errors_of(result.get("executionResults", []))
                self._report(f"Property {source.get('propertyName')}", "Delete", "failed" if errors else "done",
                             errors[0] if errors else "")
            elif self.delete_property.get():
                self._report(f"Property {source.get('propertyName')}", "Delete", "skipped",
                             "Not every value was moved, so the property is kept.")
        if self.delete_property.get():
            self.read_properties()
        self.window.set_status("Done. See the Report tab.", "warning" if failures else "ok")

    # ---- classifications ----

    def read_systems(self) -> None:
        with self.window.busy("Reading the classification systems..."):
            self.systems = run_tapir("GetAllClassificationSystems").get("classificationSystems", [])
        labels = [f"{s.get('name', '')} {s.get('version', '')}".strip() for s in self.systems]
        self.source_system_box.configure(values=labels)
        self.target_system_box.configure(values=labels)
        self.window.set_status(f"{len(self.systems)} classification system(s).", "ok")

    @staticmethod
    def _flatten(items: list[dict], out: list[dict]) -> list[dict]:
        for wrapper in items:
            item = wrapper["classificationItem"]
            out.append(item)
            TemplateAlignment._flatten(item.get("children", []), out)
        return out

    def move_classifications(self) -> None:
        source_index, target_index = self.source_system_box.current(), self.target_system_box.current()
        if source_index < 0 or target_index < 0:
            self.window.set_status("Read the systems and pick both of them first.", "warning")
            return
        if source_index == target_index:
            self.window.set_status("Pick two different systems.", "warning")
            return
        source, target = self.systems[source_index], self.systems[target_index]
        with self.window.busy("Reading the classification items..."):
            source_items = self._flatten(run_command("GetAllClassificationsInSystem", {
                "classificationSystemId": source["classificationSystemId"]}).get("classificationItems", []), [])
            target_items = self._flatten(run_command("GetAllClassificationsInSystem", {
                "classificationSystemId": target["classificationSystemId"]}).get("classificationItems", []), [])
            by_id = {i.get("id", ""): i for i in target_items if i.get("id")}
            by_name = {i.get("name", "").casefold(): i for i in target_items if i.get("name")}
            elements_of = []
            if source_items:
                elements_of = run_tapir("GetElementsByClassification", {"classificationItemIds": [
                    {"classificationItemId": i["classificationItemId"]} for i in source_items]}
                                        ).get("elementsOfClassificationItems", [])
        moves, unmatched, unread, matched_items = [], [], [], 0
        # An item whose elements could not be read may still classify elements: it is never taken for empty.
        unread += source_items[len(elements_of):]
        for item, result in zip(source_items, elements_of):
            if "error" in result:
                unread.append(item)
                continue
            elements = result.get("elements", [])
            if not elements:
                continue
            match = by_id.get(item.get("id", ""))
            if match is None and self.match_by_name.get():
                match = by_name.get(item.get("name", "").casefold())
            if match is None:
                unmatched.append((item, len(elements)))
                continue
            matched_items += 1
            for element in elements:
                moves.append({"elementId": element["elementId"], "classificationId": {
                    "classificationSystemId": target["classificationSystemId"],
                    "classificationItemId": match["classificationItemId"]}})
        if not moves and not unmatched and not unread:
            self.window.set_status(f"No element is classified in {source.get('name', '')}.", "warning")
            return
        message = (f"{len(moves)} element(s) of {matched_items} item(s) of {source.get('name', '')} get the item of the "
                   f"same ID in {target.get('name', '')}.")
        if unmatched:
            message += (f"\n\n{len(unmatched)} item(s) have no match and are left alone, e.g. "
                        + ", ".join(f"{i.get('id', '')} {i.get('name', '')} ({n})" for i, n in unmatched[:5]))
        if unread:
            message += (f"\n\nThe elements of {len(unread)} item(s) could not be read and are left alone, e.g. "
                        + ", ".join(f"{i.get('id', '')} {i.get('name', '')}" for i in unread[:5]))
        if self.delete_system.get():
            message += (f"\n\nThen {source.get('name', '')} is deleted, if every element was moved."
                        if not unmatched and not unread else
                        f"\n\n{source.get('name', '')} is kept, as not every element can be moved.")
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message + "\n\nApply?"):
            return
        self.tabs.select(3)
        for item, count in unmatched:
            self._report(f"Classification {item.get('id', '')} {item.get('name', '')}", "Move elements", "skipped",
                         f"{count} element(s); no item of the same ID in {target.get('name', '')}")
        for item in unread:
            self._report(f"Classification {item.get('id', '')} {item.get('name', '')}", "Move elements", "failed",
                         "its elements could not be read, so they keep it")
        failures = []
        with self.window.busy("Classifying the elements..."):
            for chunk in batched(moves):
                results = run_tapir("SetClassificationsOfElements", {"elementClassifications": chunk}).get(
                    "executionResults", [])
                failures += _errors_of(results)
            self._report(f"Classification {source.get('name', '')} -> {target.get('name', '')}", "Move elements",
                         "failed" if failures else "done",
                         f"{len(moves) - len(failures)} of {len(moves)} element(s) moved"
                         + (f"; first error: {failures[0]}" if failures else ""))
            if self.delete_system.get() and not failures and not unmatched and not unread:
                result = run_tapir("DeleteClassificationSystems", {"classificationSystemIds": [
                    {"classificationSystemId": source["classificationSystemId"]}]})
                errors = _errors_of(result.get("executionResults", []))
                self._report(f"Classification system {source.get('name', '')}", "Delete",
                             "failed" if errors else "done", errors[0] if errors else "")
        if self.delete_system.get():
            self.read_systems()
        self.window.set_status("Done. See the Report tab.", "warning" if failures else "ok")

    # ---- start ----

    def start(self) -> None:
        info = run_tapir("GetProjectInfo")
        self.project_name = "Untitled" if info.get("isUntitled") else info.get("projectName") or "Untitled"
        saved = self._decisions_file()
        if saved.is_file():
            try:
                template = json.loads(saved.read_text(encoding="utf-8")).get("template", "")
            except (OSError, ValueError):
                template = ""
            if template:
                self.template_path.set(template)
            self.window.set_status("Decisions saved for this project were found; press Compare to go on with them.", "ok")
        self.other_box.configure(values=["(none)"])
        self.other_box.current(0)
        self.read_properties()
        self.read_systems()


def main() -> None:
    require_archicad(SCRIPT_NAME)
    app = TemplateAlignment()

    def can_close() -> bool:
        if any(r["decision"] != r["default"] for r in app.rows):
            answer = messagebox.askyesnocancel(SCRIPT_NAME, "Save the decisions before closing?", parent=app.window.root)
            if answer is None:
                return False
            if answer:
                app.window.guarded(app.save_decisions)()
        return True

    app.window.run(on_start=app.start, can_close=can_close)


if __name__ == "__main__":
    main()
