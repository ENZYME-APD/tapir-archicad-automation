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
attribute only the template has. The decisions are saved so you can go on later, can be exported to
Excel and read back from it. Optionally the template's attributes get the template's indexes, and the
project's attributes in their way move to free indexes. Preview lists every change Apply would make, and
what would fail, from Archicad's dry runs. Nothing changes until you press Apply and confirm that list;
then a report says what was changed and what could not be.

Two more tabs move the values of an old property to another property before the old one is deleted,
and move the elements of an old classification system (for example Archicad Classification 26) to the
items of the same ID in a new one (Archicad Classification 28).

The window is in German when Archicad is, in English otherwise, and can be switched by hand.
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
import xml.etree.ElementTree as ElementTree
import zipfile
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
    ("MEPSystem",        "MEP Systems",         None,                False, False),
]
TYPE_LABELS = {t[0]: t[1] for t in ATTRIBUTE_TYPES}
USAGE_NAMES = {t[0]: t[2] for t in ATTRIBUTE_TYPES if t[2]}
REPLACEABLE = {t[0] for t in ATTRIBUTE_TYPES if t[3]}
FROM_FILE = {t[0] for t in ATTRIBUTE_TYPES if t[4]}
# The order ImportAttributesFromProject needs: lines and fills before what refers to them.
IMPORT_ORDER = ["Line", "Fill", "ZoneCategory", "PenTable", "OperationProfile", "Composite", "Profile", "LayerCombination"]
# Not placed on elements: deleted without a replacement unless a saved view is known to use them.
NOT_ON_ELEMENTS = {"LayerCombination", "OperationProfile"}
# The types that can be moved to another index: ReindexAttributes, and ReindexLayers for Layers.
REINDEXABLE = ["Line", "Fill", "Surface", "BuildingMaterial", "ZoneCategory", "Layer"]
# Index 1 (the Archicad Layer, the solid line, ...) is never moved.
LOWEST_INDEX_TO_MOVE = 2
# "free indexes from" left on this (or empty): per type, just above the highest index of the project and the template,
# so moving an attribute out of the way fills no temporary attributes but the gaps already below it (#4262).
AUTO_START = "auto"
# A typed start this far above the highest index in use is warned about: each move fills every free index below it.
FAR_ABOVE = 50

# What the template has for a row of the project.
SAME, SIMILAR, NONE, TEMPLATE_ONLY, NOT_READ = "same", "similar", "none", "template only", "template not read"
MATCHES = [SAME, SIMILAR, NONE, TEMPLATE_ONLY, NOT_READ]
# How a similar name was found. Only a normalized one (case, spaces and separators differ) is suggested as a
# replacement; one found without a prefix or by a few letters is a candidate the user picks or not.
NORMALIZED, BY_PREFIX, FUZZY = "normalized", "prefix", "fuzzy"
SIMILARITY_CUTOFF = 0.82
# How many close names are offered first in the Replacement box.
MAX_CANDIDATES = 5
# Separators that do not tell two names apart: "Punktlinie, eng" is similar to "Punktlinie eng".
SEPARATORS = re.compile(r"[\s_\-.,;:/|]+")
# A short first word in capitals, as offices put in front of names: "MW Kalksandstein". Letters only, and only a
# space, ":" or "|" after it, so "WU-Beton", "KS-Mauerwerk" and "0.25 Linie" stay whole.
ACRONYM_PREFIX = re.compile(r"^[A-ZÄÖÜ]{1,4}[\s:|]+")
# The numbers of a name: two names with different numbers ("Beton 1", "Beton 2") are never similar.
NUMBERS = re.compile(r"\d+(?:[.,]\d+)?")

# The decisions. A row's decision is one of these; "Replace" and "Delete" of a used attribute name a replacement,
# "Rename" names the new name.
KEEP, TAKE, REPLACE, DELETE, RENAME, IMPORT, SKIP = (
    "Keep", "Take template", "Replace with", "Delete", "Rename (prefix)", "Import", "Leave out")
PROJECT_ACTIONS = [KEEP, TAKE, REPLACE, DELETE, RENAME]
TEMPLATE_ACTIONS = [SKIP, IMPORT]
FROM_TEMPLATE = " (from the template)"
# Shown after Import on a template-only row the comparison set to Import, until you set it yourself.
SUGGESTED = " (suggested)"

# The results of the report. The preview's rows say what Apply would do (WOULD), what would fail (WOULD_FAIL) and
# what would be done but needs a look first (CHECK, also after Apply).
DONE, PARTLY, FAILED, SKIPPED = "done", "partly", "failed", "skipped"
WOULD, WOULD_FAIL, CHECK = "would be done", "would fail", "check"

# The columns of the export, which Read from Excel finds again by their heading (in either language).
EXPORT_COLUMNS = [
    ("type", "Type"), ("name", "Project attribute"), ("index", "Index"), ("folder", "Folder"), ("used", "Used"),
    ("match", "Template has"), ("template", "Template attribute"), ("templateIndex", "Template index"),
    ("decision", "Decision"), ("target", "Replacement / new name"), ("guid", "GUID"),
]

ARCHICAD_PORTS = range(19723, 19744)
DECISIONS_FOLDER = Path.home() / "Documents" / "Tapir" / "template-alignment"
SETTINGS_FILE = Path.home() / "Documents" / "Tapir" / "template-alignment-settings.json"

# The language of the window: "en" or "de". English for every Archicad language but the German ones.
LANGUAGE = "en"
GERMAN_LANGUAGE_CODES = {"GER", "AUT", "CHE"}
LANGUAGE_CHOICES = [("auto", "Like Archicad"), ("en", "English"), ("de", "Deutsch")]


def tr(text: str, **values) -> str:
    """ The text in the window's language, with the values filled in. """
    if LANGUAGE == "de":
        text = GERMAN.get(text, text)
    return text.format(**values) if values else text


class Text:
    """ A text of the report, kept in English with its values and translated each time it is shown, so the report
    follows a change of the window's language. A value may be a Text too; other values are shown as they are. """

    def __init__(self, text: str, **values) -> None:
        self.text, self.values = text, values

    def __str__(self) -> str:
        return tr(self.text, **{k: str(v) if isinstance(v, Text) else v for k, v in self.values.items()})

    def __format__(self, spec: str) -> str:
        return format(str(self), spec)

    def __bool__(self) -> bool:
        return bool(self.text)

    def __add__(self, other) -> "Text":
        return Text("{first}{second}", first=self, second=other)

    def __radd__(self, other) -> "Text":
        return Text("{first}{second}", first=other, second=self)


def named(attribute_type: str, name: str) -> Text:
    """ An attribute of the report: its type in the window's language and its name. """
    return Text("{type} '{name}'", type=Text(TYPE_LABELS.get(attribute_type, attribute_type)), name=name)


# The name kept for an untitled project, also the name of its saved decisions; shown in the window's language.
UNTITLED = "Untitled"


def project_label(name: str) -> str:
    """ The name of a project as the window shows it, "Untitled" in the window's language. """
    return tr(UNTITLED) if name == UNTITLED else name


def both_languages(text: str) -> set[str]:
    """ The text in English and in German (also an earlier version's German), to read back what either wrote. """
    return {text, GERMAN.get(text, text), GERMAN_BEFORE.get(text, text)}


def _now() -> str:
    return datetime.datetime.now().strftime("%Y-%m-%d %H%M")


def _normalized(name: str) -> str:
    """ The name without case, surrounding spaces, repeated spaces and separators, to find similar names. """
    return SEPARATORS.sub(" ", name.casefold()).strip()


def _numbers(name: str) -> list[str]:
    """ The numbers in the name, "0,25" written as "0.25". """
    return [n.replace(",", ".") for n in NUMBERS.findall(name)]


def _without_office_prefix(name: str, prefixes: list[str]) -> str:
    """ The name without the longest of the given prefixes it starts with, or the name itself. """
    for prefix in sorted(prefixes, key=len, reverse=True):
        if prefix and name.casefold().startswith(prefix.casefold()):
            return name[len(prefix):]
    return name


def _same_numbers(name: str, other: str, prefixes: list[str] | None = None) -> bool:
    """ Whether the two names hold the same numbers, apart from one of the given prefixes in front of the first:
    "Beton 1" and "Beton 2", or "24 Wand" and "Wand", do not. """
    return _numbers(_without_office_prefix(name, prefixes or [])) == _numbers(other)


def _without_prefix(name: str, prefixes: list[str]) -> list[str]:
    """ The name without an office prefix: one of the given prefixes, the text before "|", the text before ","
    when it is one of the given prefixes or shorter than the rest ("AB, Beton", not "Beton, rauh"), or a short
    first word in capitals ("MW Kalksandstein"), taken off once or twice. Longest first. """
    known = {p.strip(" \t|,;:-_.").casefold() for p in prefixes}
    found: set[str] = set()
    todo = [name.strip()]
    for _round in range(2):
        shorter = []
        for text in todo:
            for prefix in prefixes:
                if text.casefold().startswith(prefix.casefold()):
                    shorter.append(text[len(prefix):])
            if "|" in text:
                shorter.append(text.split("|", 1)[1])
            if "," in text:
                before, after = (part.strip() for part in text.split(",", 1))
                if before.casefold() in known or len(before) < len(after):
                    shorter.append(after)
            acronym = ACRONYM_PREFIX.match(text)
            if acronym:
                shorter.append(text[acronym.end():])
        shorter = [t.strip(" \t|,;:-_.") for t in shorter]
        shorter = [t for t in shorter if t and t not in found]
        found.update(shorter)
        todo = shorter
    return sorted(found, key=lambda t: (-len(t), t))


def _match_name(name: str, template: list[str], normalized: dict[str, str],
                prefixes: list[str] | None) -> tuple[str, str, str, list[str]]:
    """ What the template has for the name: (match, template name, how a similar one was found, the close names
    to offer, best first). normalized maps the _normalized() template names to the names; prefixes is None when
    names are not matched without an office prefix. A name with other numbers than the project's is never
    similar. Only a NORMALIZED match is ever suggested as a replacement. """
    if name in template:
        return SAME, name, "", []
    key = _normalized(name)
    if key in normalized and _same_numbers(name, normalized[key]):
        return SIMILAR, normalized[key], NORMALIZED, [normalized[key]]
    if prefixes is not None:
        for candidate in _without_prefix(name, prefixes):
            hit = normalized.get(_normalized(candidate))
            if hit and hit != name and _same_numbers(name, hit, prefixes):
                return SIMILAR, hit, BY_PREFIX, [hit]
    close = [t for t in difflib.get_close_matches(name, template, n=4 * MAX_CANDIDATES, cutoff=SIMILARITY_CUTOFF)
             if _same_numbers(name, t)][:MAX_CANDIDATES]
    return (SIMILAR, close[0], FUZZY, close) if close else (NONE, "", "", [])


def _errors_of(results: list) -> list[str]:
    """ The error messages of execution results ({"success": false, "error": ...}) and error items. """
    return item_errors([r for r in results if isinstance(r, dict) and (r.get("success") is False or "error" in r)])


def _property_kind(prop: dict) -> str:
    """ The kind of values a property holds, as GetAllProperties names it, e.g. 'Real Length' or 'String List'. """
    parts = [prop.get("propertyValueType", "")]
    if prop.get("propertyMeasureType") not in (None, "", "Default", "Undefined"):
        parts.append(prop["propertyMeasureType"])
    if prop.get("propertyCollectionType") not in (None, "", "Single", "Undefined"):
        parts.append(prop["propertyCollectionType"])
    return " ".join(p for p in parts if p)


def _enum_key(enum_value_id: dict) -> tuple[str, str]:
    """ An option as GetTypedPropertyValuesOfElements names it ({type, nonLocalizedValue or displayValue}). """
    kind = enum_value_id.get("type", "")
    return kind, enum_value_id.get(kind, "")


def _option_map(source: dict, target: dict) -> dict[tuple[str, str], tuple[dict | None, str]]:
    """ For each option of the old property, the same option of the new one (the same nonLocalizedValue, else the
    same text) as the enumValueId to write, or None when the new property has no such option; with its text. """
    def options(prop: dict) -> list[dict]:
        return [o.get("enumValue", {}) for o in prop.get("possibleEnumValues", [])]

    def enum_value_id(option: dict) -> dict:
        if option.get("nonLocalizedValue"):
            return {"type": "nonLocalizedValue", "nonLocalizedValue": option["nonLocalizedValue"]}
        return {"type": "displayValue", "displayValue": option.get("displayValue", "")}

    target_options = options(target)
    mapping = {}
    for option in options(source):
        match = next((o for o in target_options if option.get("nonLocalizedValue")
                      and o.get("nonLocalizedValue") == option["nonLocalizedValue"]), None)
        if match is None:
            match = next((o for o in target_options if o.get("displayValue") == option.get("displayValue")), None)
        mapping[_enum_key(enum_value_id(option))] = (enum_value_id(match) if match else None,
                                                     option.get("displayValue", ""))
    return mapping


def _chosen_options(value: dict) -> list[dict]:
    """ The enumValueIds an option set's typed value holds: one for a single choice, a list for a multiple one. """
    if value.get("type") == "singleEnum":
        return [value.get("value") or {}]
    if value.get("type") == "multiEnum":
        return [(v or {}).get("enumValueId", {}) for v in value.get("value") or []]
    return []


def _target_value(value: dict, to_target_option: dict) -> dict | None:
    """ The typed value of the old property as the new one takes it (its options named as the new property names
    them), or None when it holds an option the new property does not have. """
    if value.get("type") not in ("singleEnum", "multiEnum"):
        return {"type": value.get("type"), "status": "normal", "value": value.get("value")}
    mapped = [to_target_option.get(_enum_key(o), (None, ""))[0] for o in _chosen_options(value)]
    if any(m is None for m in mapped):
        return None
    if value["type"] == "singleEnum":
        return {"type": "singleEnum", "status": "normal", "value": mapped[0]}
    return {"type": "multiEnum", "status": "normal", "value": [{"enumValueId": m} for m in mapped]}


def _missing_options(value: dict, to_target_option: dict) -> list[str]:
    """ The texts of the options of a typed value that the new property does not have. """
    missing = []
    for option in _chosen_options(value):
        target, text = to_target_option.get(_enum_key(option), (None, _enum_key(option)[1]))
        if target is None:
            missing.append(text or _enum_key(option)[1])
    return missing


def _error_message(item: dict | None) -> str:
    return ((item or {}).get("error") or {}).get("message", "")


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
        raise ArchicadError(tr("The Archicad on port {port} does not answer: {error}", port=port, error=e)) from e
    if not data.get("succeeded"):
        raise ArchicadError(tr("{command} failed in the Archicad on port {port}: {error}", command=command, port=port,
                               error=data.get("error", {}).get("message", "")))
    response = (data.get("result") or {}).get("addOnCommandResponse") or {}
    if "error" in response:
        raise ArchicadError(tr("{command} in the Archicad on port {port}: {error}", command=command, port=port,
                               error=response["error"].get("message", "")))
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
        name = UNTITLED if info.get("isUntitled") else info.get("projectName") or "?"
        found.append((port, name))
    return found


def archicad_language() -> str:
    """ "de" when the running Archicad is a German one, else "en". GetProductVersionInfo needs Archicad 28. """
    try:
        code = run_tapir("GetProductVersionInfo").get("languageCode", "")
    except ArchicadError:
        return "en"
    return "de" if str(code).upper() in GERMAN_LANGUAGE_CODES else "en"


def load_settings() -> dict:
    try:
        data = json.loads(SETTINGS_FILE.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}
    return data if isinstance(data, dict) else {}


def save_settings(settings: dict) -> None:
    try:
        SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
        SETTINGS_FILE.write_text(json.dumps(settings, indent=2), encoding="utf-8")
    except OSError as e:
        print(f"The settings could not be saved to {SETTINGS_FILE}: {e}")


# ---- reading an Excel workbook (standard library only) ----

XLSX_MAIN = "http://schemas.openxmlformats.org/spreadsheetml/2006/main"
XLSX_RELATIONSHIP = "http://schemas.openxmlformats.org/officeDocument/2006/relationships"
XLSX_PACKAGE = "http://schemas.openxmlformats.org/package/2006/relationships"
XLSX_NS = {"m": XLSX_MAIN}


def _xlsx_text(node) -> str:
    """ The text of a shared string or an inline string: plain, or in rich text runs. """
    if node is None:
        return ""
    parts = node.findall("m:t", XLSX_NS) + node.findall("m:r/m:t", XLSX_NS)
    return "".join(part.text or "" for part in parts)


def _xlsx_column(reference: str) -> int:
    """ The 0-based column of a cell reference such as "B12". """
    number = 0
    for character in reference:
        if not character.isalpha():
            break
        number = number * 26 + (ord(character.upper()) - 64)
    return number - 1


def read_xlsx_sheet(path: str, sheet_names: set[str]) -> list[list[str]]:
    """ The cells of the sheet with one of these names (else the first sheet) of an .xlsx workbook, as text,
    row by row; the first row is the headings. Works for the export of this script and for the same
    workbook saved again by Excel. """
    with zipfile.ZipFile(path) as archive:
        workbook = ElementTree.fromstring(archive.read("xl/workbook.xml"))
        sheets = workbook.findall("m:sheets/m:sheet", XLSX_NS)
        if not sheets:
            raise ValueError("the workbook has no sheet")
        wanted = {name.casefold() for name in sheet_names}
        sheet = next((s for s in sheets if s.get("name", "").casefold() in wanted), sheets[0])
        relation_id = sheet.get(f"{{{XLSX_RELATIONSHIP}}}id")
        relations = ElementTree.fromstring(archive.read("xl/_rels/workbook.xml.rels"))
        target = next((r.get("Target", "") for r in relations.findall(f"{{{XLSX_PACKAGE}}}Relationship")
                       if r.get("Id") == relation_id), "")
        if not target:
            raise ValueError("the sheet's part was not found")
        target = target.lstrip("/")
        part = target if target.startswith("xl/") else "xl/" + target
        shared = []
        if "xl/sharedStrings.xml" in archive.namelist():
            strings = ElementTree.fromstring(archive.read("xl/sharedStrings.xml"))
            shared = [_xlsx_text(item) for item in strings.findall("m:si", XLSX_NS)]
        root = ElementTree.fromstring(archive.read(part))
    rows = []
    for row in root.iter(f"{{{XLSX_MAIN}}}row"):
        cells: list[str] = []
        for cell in row.findall("m:c", XLSX_NS):
            reference = cell.get("r", "")
            column = _xlsx_column(reference) if reference else len(cells)
            kind = cell.get("t", "n")
            if kind == "inlineStr":
                text = _xlsx_text(cell.find("m:is", XLSX_NS))
            else:
                value = cell.find("m:v", XLSX_NS)
                raw = (value.text or "") if value is not None else ""
                if kind == "s":
                    text = shared[int(raw)] if raw.isdigit() and int(raw) < len(shared) else ""
                else:
                    text = raw
            while len(cells) <= column:
                cells.append("")
            cells[column] = text
        rows.append(cells)
    return rows


class TemplateAlignment:
    def __init__(self, language_choice: str = "auto", state: dict | None = None):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            tr("Compares the attributes of this project with a template and applies your decisions in one go. "
               "Pick the template, press Compare, set a decision for each row (select several rows to set them "
               "at once), then Apply. Nothing changes before you confirm the list of changes."),
            min_width=1060, min_height=740)
        self.language_choice = language_choice
        self.state = state
        self.switch_to: str | None = None
        self.saved_state: dict | None = None
        self.project_name = UNTITLED
        self.rows: list[dict] = []
        self.rows_by_key: dict[str, dict] = {}
        self.project_attributes: dict[str, list[dict]] = {}
        self.template_names: dict[str, list[str]] = {}
        self.template_indexes: dict[str, dict[str, int]] = {}
        self.report: list[list] = []
        self.properties: list[dict] = []
        self.systems: list[dict] = []
        self.other_ports: list[tuple[int, str]] = []
        self.sort_column: str | None = None
        self.sort_reverse = False
        self._build_body()
        self._translate_helper_widgets()
        self.window.add_button(tr("Export..."), self.export)
        self.window.add_button(tr("Read from Excel..."), self.import_decisions)
        self.window.add_button(tr("Save decisions"), self.save_decisions)
        self.window.add_button(tr("Preview"), self.preview)
        self.window.add_button(tr("Apply..."), self.apply)
        compare = self.window.add_button(tr("Compare"), self.compare, primary=True)
        # Enter runs Compare only in the template's path, not in every field of the window (#4257).
        self.window.root.unbind("<Return>")
        self.template_entry.bind("<Return>", lambda _e: compare.invoke())

    # ---- the window ----

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(1, weight=1)

        source = ttk.LabelFrame(body, text=tr("Template"), padding=(10, 6))
        source.grid(row=0, column=0, sticky="ew")
        source.columnconfigure(1, weight=1)
        ttk.Label(source, text=tr("Template file:")).grid(row=0, column=0, sticky="w")
        self.template_path = tk.StringVar()
        self.template_entry = ttk.Entry(source, textvariable=self.template_path)
        self.template_entry.grid(row=0, column=1, sticky="ew", padx=6)
        ttk.Button(source, text=tr("Browse..."), command=self.window.guarded(self.browse_template)).grid(row=0, column=2)
        ttk.Label(source, text=tr("Language:")).grid(row=0, column=3, sticky="e", padx=(16, 4))
        self.language_box = ttk.Combobox(source, state="readonly", width=16,
                                         values=[tr(label) for _code, label in LANGUAGE_CHOICES])
        codes = [code for code, _label in LANGUAGE_CHOICES]
        self.language_box.current(codes.index(self.language_choice) if self.language_choice in codes else 0)
        self.language_box.grid(row=0, column=4, sticky="w")
        self.language_box.bind("<<ComboboxSelected>>", lambda _e: self.window.guarded(self.change_language)())
        ttk.Label(source, text=tr("Template open in:")).grid(row=1, column=0, sticky="w", pady=(6, 0))
        self.other_archicad = tk.StringVar()
        self.other_box = ttk.Combobox(source, textvariable=self.other_archicad, state="readonly")
        self.other_box.grid(row=1, column=1, sticky="ew", padx=6, pady=(6, 0))
        ttk.Button(source, text=tr("Find"), command=self.window.guarded(self.find_archicads)).grid(row=1, column=2, pady=(6, 0))
        prefixes = ttk.Frame(source)
        prefixes.grid(row=2, column=0, columnspan=5, sticky="ew", pady=(6, 0))
        prefixes.columnconfigure(2, weight=1)
        self.ignore_prefixes = tk.BooleanVar(value=True)
        ttk.Checkbutton(prefixes, variable=self.ignore_prefixes, text=tr(
            "Match names without an office prefix (the text before \" | \", before \", \" when it is shorter than "
            "the rest, a short first word in capitals, or these, separated by ;):")).grid(row=0, column=0, sticky="w")
        self.office_prefixes = tk.StringVar()
        ttk.Entry(prefixes, textvariable=self.office_prefixes, width=24).grid(row=0, column=2, sticky="ew", padx=(6, 0))
        ttk.Label(source, style="Muted.TLabel", wraplength=960, justify="left", text=tr(
            "Archicad reads Layers, Surfaces, Building Materials and MEP Systems only from an open project. To compare "
            "them too, and to know their indexes in the template, open the template in a second Archicad with Tapir "
            "and pick it here; the file above is still used to import the other attribute types. A match without "
            "a prefix is only ever similar. Suggest decisions replaces an attribute only by one whose name differs "
            "in case, spaces or separators; for one found without a prefix or by a close name you pick the "
            "replacement yourself. Names with other numbers are never similar.")).grid(
            row=3, column=0, columnspan=5, sticky="w", pady=(6, 0))

        self.tabs = ttk.Notebook(body)
        self.tabs.grid(row=1, column=0, sticky="nsew", pady=(8, 0))
        self._build_attributes_tab()
        self._build_properties_tab()
        self._build_classifications_tab()
        self._build_report_tab()

    def _translate_helper_widgets(self) -> None:
        """ The helper window's own checkbox is in English; it gets the window's language. """
        def walk(widget) -> None:
            for child in widget.winfo_children():
                if isinstance(child, ttk.Checkbutton) and str(child.cget("text")) == "Keep on top":
                    child.configure(text=tr("Keep on top"))
                walk(child)
        walk(self.window.root)

    def _build_attributes_tab(self) -> None:
        tab = ttk.Frame(self.tabs, padding=8)
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        self.tabs.add(tab, text=tr("Attributes"))

        filters = ttk.Frame(tab)
        filters.grid(row=0, column=0, sticky="ew")
        ttk.Label(filters, text=tr("Type:")).pack(side="left")
        self.type_filter = tk.StringVar(value=tr("All types"))
        type_box = ttk.Combobox(filters, textvariable=self.type_filter, state="readonly", width=24,
                                values=[tr("All types")] + [tr(t[1]) for t in ATTRIBUTE_TYPES])
        type_box.pack(side="left", padx=(4, 12))
        type_box.bind("<<ComboboxSelected>>", lambda _e: self._fill_tree())
        ttk.Label(filters, text=tr("Template has:")).pack(side="left")
        self.match_filter = tk.StringVar(value=tr("Anything"))
        match_box = ttk.Combobox(filters, textvariable=self.match_filter, state="readonly", width=20,
                                 values=[tr("Anything")] + [tr(m) for m in MATCHES])
        match_box.pack(side="left", padx=(4, 12))
        match_box.bind("<<ComboboxSelected>>", lambda _e: self._fill_tree())
        ttk.Label(filters, text=tr("Name:")).pack(side="left")
        self.name_filter = tk.StringVar()
        name_entry = ttk.Entry(filters, textvariable=self.name_filter, width=20)
        name_entry.pack(side="left", padx=(4, 12))
        self.name_filter.trace_add("write", lambda *_a: self._fill_tree())
        self.only_undecided = tk.BooleanVar(value=False)
        ttk.Checkbutton(filters, text=tr("Only rows to decide"), variable=self.only_undecided,
                        command=self._fill_tree).pack(side="left")
        self.count_label = ttk.Label(filters, text="", style="Muted.TLabel")
        self.count_label.pack(side="right")

        columns = [
            ("name", tr("Project attribute"), 200, "w"),
            ("type", tr("Type"), 120, "w"),
            ("index", tr("Index"), 50, "e"),
            ("used", tr("Used"), 50, "center"),
            ("match", tr("Template has"), 110, "w"),
            ("template", tr("Template attribute"), 190, "w"),
            ("templateIndex", tr("Template index"), 70, "e"),
            ("decision", tr("Decision"), 130, "w"),
            ("target", tr("Replacement / new name"), 190, "w"),
        ]
        self.tree = make_tree(tab, columns, height=14)
        self.headings = {column_id: heading for column_id, heading, _width, _anchor in columns}
        for column_id in self.headings:
            self.tree.heading(column_id, command=lambda c=column_id: self.sort_by(c))
        self.tree.container.grid(row=1, column=0, sticky="nsew", pady=(6, 0))
        self.tree.tag_configure("same", foreground="#2e7d32")
        self.tree.tag_configure("similar", foreground="#ef6c00")
        self.tree.tag_configure("template", foreground="#1565c0")
        self.tree.tag_configure("unread", foreground="#777777")
        self.tree.bind("<<TreeviewSelect>>", lambda _e: self._show_selection())

        decide = ttk.LabelFrame(tab, text=tr("Decision for the selected rows"), padding=(10, 6))
        decide.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        decide.columnconfigure(3, weight=1)
        self.decision = tk.StringVar(value=tr(KEEP))
        self.decision_box = ttk.Combobox(decide, textvariable=self.decision, state="readonly", width=22,
                                         values=[tr(d) for d in PROJECT_ACTIONS + TEMPLATE_ACTIONS])
        self.decision_box.grid(row=0, column=0, sticky="w")
        self.decision_box.bind("<<ComboboxSelected>>", lambda _e: self._update_targets())
        ttk.Label(decide, text=tr("Replacement / new name:")).grid(row=0, column=1, sticky="w", padx=(12, 4))
        self.target = tk.StringVar()
        self.target_box = ttk.Combobox(decide, textvariable=self.target, width=40)
        self.target_box.grid(row=0, column=2, columnspan=2, sticky="ew")
        ttk.Button(decide, text=tr("Set"), command=self.window.guarded(self.set_decision)).grid(row=0, column=4, padx=(8, 0))
        ttk.Label(decide, text=tr("Prefix for Rename of several rows:")).grid(row=1, column=0, sticky="w", pady=(6, 0))
        self.prefix = tk.StringVar(value=tr("Own - "))
        ttk.Entry(decide, textvariable=self.prefix, width=16).grid(row=1, column=1, sticky="w", padx=(12, 4), pady=(6, 0))
        ttk.Button(decide, text=tr("Suggest decisions"), command=self.window.guarded(self.suggest)).grid(
            row=1, column=2, sticky="w", pady=(6, 0))
        self.by_index = tk.BooleanVar(value=False)
        ttk.Checkbutton(decide, variable=self.by_index, text=tr(
            "Keep references by index: imported Composites, Profiles and Layer Combinations refer to the Building "
            "Material, Surface and Layer of the same index (only when project and template come from the same "
            "template, or with the next option)")).grid(row=2, column=0, columnspan=5, sticky="w", pady=(6, 0))
        indexes = ttk.Frame(decide)
        indexes.grid(row=3, column=0, columnspan=5, sticky="w", pady=(6, 0))
        self.keep_indexes = tk.BooleanVar(value=False)
        ttk.Checkbutton(indexes, variable=self.keep_indexes, text=tr(
            "Give the template's attributes the template's index, and move the project's attributes in their way "
            "to free indexes from:")).pack(side="left")
        self.index_start = tk.StringVar(value=AUTO_START)
        ttk.Entry(indexes, textvariable=self.index_start, width=7).pack(side="left", padx=(6, 0))

    def _build_properties_tab(self) -> None:
        tab = ttk.Frame(self.tabs, padding=8)
        tab.columnconfigure(1, weight=1)
        self.tabs.add(tab, text=tr("Properties"))
        ttk.Label(tab, wraplength=900, justify="left", text=tr(
            "Moves the values of an old custom property to another property, for every element that has a value "
            "of its own in the old one, before the old property is deleted. Archicad cannot do that when it "
            "deletes a property.")).grid(row=0, column=0, columnspan=3, sticky="w")
        ttk.Label(tab, text=tr("Move the values of:")).grid(row=1, column=0, sticky="w", pady=(10, 0))
        self.source_property = tk.StringVar()
        self.source_property_box = ttk.Combobox(tab, textvariable=self.source_property, state="readonly")
        self.source_property_box.grid(row=1, column=1, sticky="ew", pady=(10, 0), padx=6)
        ttk.Label(tab, text=tr("to:")).grid(row=2, column=0, sticky="w", pady=(6, 0))
        self.target_property = tk.StringVar()
        self.target_property_box = ttk.Combobox(tab, textvariable=self.target_property, state="readonly")
        self.target_property_box.grid(row=2, column=1, sticky="ew", pady=(6, 0), padx=6)
        self.overwrite_values = tk.BooleanVar(value=False)
        ttk.Checkbutton(tab, text=tr("Overwrite values the elements already have in the new property"),
                        variable=self.overwrite_values).grid(row=3, column=1, sticky="w", pady=(6, 0))
        self.delete_property = tk.BooleanVar(value=True)
        ttk.Checkbutton(tab, text=tr("Delete the old property when every value was moved"),
                        variable=self.delete_property).grid(row=4, column=1, sticky="w")
        buttons = ttk.Frame(tab)
        buttons.grid(row=5, column=1, sticky="w", pady=(10, 0))
        ttk.Button(buttons, text=tr("Read properties"), command=self.window.guarded(self.read_properties)).pack(side="left")
        ttk.Button(buttons, text=tr("Move values..."), command=self.window.guarded(self.move_property_values)).pack(
            side="left", padx=(8, 0))

    def _build_classifications_tab(self) -> None:
        tab = ttk.Frame(self.tabs, padding=8)
        tab.columnconfigure(1, weight=1)
        self.tabs.add(tab, text=tr("Classifications"))
        ttk.Label(tab, wraplength=900, justify="left", text=tr(
            "Classifies every element of an old classification system with the item of the same ID in a new "
            "system, for example from Archicad Classification 26 to 28. Import the new system first (Classification "
            "Manager > Import). Items without an item of the same ID are listed and left alone.")).grid(
            row=0, column=0, columnspan=3, sticky="w")
        ttk.Label(tab, text=tr("From the system:")).grid(row=1, column=0, sticky="w", pady=(10, 0))
        self.source_system = tk.StringVar()
        self.source_system_box = ttk.Combobox(tab, textvariable=self.source_system, state="readonly")
        self.source_system_box.grid(row=1, column=1, sticky="ew", pady=(10, 0), padx=6)
        ttk.Label(tab, text=tr("to the system:")).grid(row=2, column=0, sticky="w", pady=(6, 0))
        self.target_system = tk.StringVar()
        self.target_system_box = ttk.Combobox(tab, textvariable=self.target_system, state="readonly")
        self.target_system_box.grid(row=2, column=1, sticky="ew", pady=(6, 0), padx=6)
        self.match_by_name = tk.BooleanVar(value=True)
        ttk.Checkbutton(tab, text=tr("Match an item without the same ID by its name"),
                        variable=self.match_by_name).grid(row=3, column=1, sticky="w", pady=(6, 0))
        self.delete_system = tk.BooleanVar(value=False)
        ttk.Checkbutton(tab, text=tr("Delete the old system when every element was moved"),
                        variable=self.delete_system).grid(row=4, column=1, sticky="w")
        buttons = ttk.Frame(tab)
        buttons.grid(row=5, column=1, sticky="w", pady=(10, 0))
        ttk.Button(buttons, text=tr("Read systems"), command=self.window.guarded(self.read_systems)).pack(side="left")
        ttk.Button(buttons, text=tr("Move elements..."), command=self.window.guarded(self.move_classifications)).pack(
            side="left", padx=(8, 0))

    def _build_report_tab(self) -> None:
        tab = ttk.Frame(self.tabs, padding=8)
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(0, weight=1)
        self.tabs.add(tab, text=tr("Report"))
        self.report_tab = tab
        self.report_tree = make_tree(tab, [
            ("what", tr("What"), 300, "w"),
            ("action", tr("Action"), 170, "w"),
            ("result", tr("Result"), 100, "w"),
            ("details", tr("Details"), 420, "w"),
        ], height=14)
        self.report_tree.container.grid(row=0, column=0, sticky="nsew")
        self.report_tree.tag_configure(FAILED, foreground="#c62828")
        self.report_tree.tag_configure(PARTLY, foreground="#ef6c00")
        self.report_tree.tag_configure(DONE, foreground="#2e7d32")
        self.report_tree.tag_configure(WOULD_FAIL, foreground="#c62828")
        self.report_tree.tag_configure(CHECK, foreground="#ef6c00")
        self.report_tree.tag_configure(WOULD, foreground="#1565c0")

    # ---- the language ----

    def change_language(self) -> None:
        """ Builds the window again in the language picked, keeping what was read and decided. """
        index = self.language_box.current()
        if index < 0 or LANGUAGE_CHOICES[index][0] == self.language_choice:
            return
        self.switch_to = LANGUAGE_CHOICES[index][0]
        # Taken now: the variables and lists cannot be read once the window is gone.
        self.saved_state = self.snapshot()
        settings = load_settings()
        settings["language"] = self.switch_to
        save_settings(settings)
        self.window.root.after(0, self.window.root.destroy)

    def snapshot(self) -> dict:
        """ What the window holds, for the window built again in another language. """
        return {
            "data": {name: getattr(self, name) for name in (
                "project_name", "rows", "rows_by_key", "project_attributes", "template_names", "template_indexes",
                "report", "properties", "systems", "other_ports", "sort_column", "sort_reverse")},
            "vars": {name: getattr(self, name).get() for name in self._kept_variables()},
            "boxes": {name: getattr(self, name).current() for name in (
                "other_box", "source_property_box", "target_property_box", "source_system_box", "target_system_box")},
        }

    @staticmethod
    def _kept_variables() -> list[str]:
        return ["template_path", "prefix", "by_index", "keep_indexes", "index_start", "ignore_prefixes",
                "office_prefixes", "overwrite_values", "delete_property", "match_by_name", "delete_system",
                "only_undecided", "name_filter"]

    def _restore(self, state: dict) -> None:
        for name, value in state.get("data", {}).items():
            setattr(self, name, value)
        for name, value in state.get("vars", {}).items():
            getattr(self, name).set(value)
        self.other_box.configure(values=[tr("(none)")] + [f"{project_label(name)} (port {port})"
                                                          for port, name in self.other_ports])
        self.source_property_box.configure(values=[self._property_label(p) for p in self.properties])
        self.target_property_box.configure(values=[self._property_label(p) for p in self.properties])
        labels = [self._system_label(s) for s in self.systems]
        self.source_system_box.configure(values=labels)
        self.target_system_box.configure(values=labels)
        for name, index in state.get("boxes", {}).items():
            box = getattr(self, name)
            if 0 <= index < len(box.cget("values")):
                box.current(index)
        for line in self.report:
            self._show_report_line(line)
        self._fill_tree()

    # ---- the template ----

    def browse_template(self) -> None:
        path = filedialog.askopenfilename(parent=self.window.root, title=tr("Pick the template"),
                                          filetypes=[(tr("Archicad template or project"), "*.tpl *.pln"),
                                                     (tr("All files"), "*.*")])
        if path:
            self.template_path.set(os.path.normpath(path))

    def find_archicads(self) -> None:
        with self.window.busy(tr("Looking for other running Archicads...")):
            self.other_ports = other_archicads()
        values = [tr("(none)")] + [f"{project_label(name)} (port {port})" for port, name in self.other_ports]
        self.other_box.configure(values=values)
        self.other_box.current(1 if len(values) > 1 else 0)
        if self.other_ports:
            self.window.set_status(tr("Found {count} other Archicad(s) with Tapir.", count=len(self.other_ports)), "ok")
        else:
            self.window.set_status(tr("No other Archicad with Tapir is running."), "warning")

    def _template_port(self) -> int | None:
        index = self.other_box.current()
        return self.other_ports[index - 1][0] if 1 <= index <= len(self.other_ports) else None

    def _read_template(self) -> tuple[dict[str, list[dict]], list[str]]:
        """ The template's attributes by type (name and index), and the types that could not be read. """
        found: dict[str, list[dict]] = {}
        port = self._template_port()
        path = self.template_path.get().strip()
        if port is not None:
            for attribute_type, label in TYPE_LABELS.items():
                try:
                    attributes = run_tapir_at(port, "GetAttributesByType", {"attributeType": attribute_type})
                    found[attribute_type] = [{"name": a.get("name", ""), "index": a.get("index")}
                                             for a in attributes.get("attributes", [])]
                except ArchicadError as e:
                    print(tr("{type} of the open template: {error}", type=tr(label), error=e))
        if path:
            wanted = [t for t in TYPE_LABELS if t in FROM_FILE and t not in found]
            if wanted:
                result = run_tapir("GetAttributesFromProject", {"projectFilePath": path, "attributeTypes": wanted})
                for attribute_type, item in zip(wanted, result.get("attributesByType", [])):
                    if "error" in item:
                        print(tr("{type} of {path}: {error}", type=tr(TYPE_LABELS[attribute_type]), path=path,
                                 error=_error_message(item)))
                    else:
                        found[attribute_type] = [{"name": a.get("name", ""), "index": a.get("index")}
                                                 for a in item.get("attributes", [])]
        unread = [t for t in TYPE_LABELS if t not in found]
        return found, unread

    # ---- comparing ----

    def _template_is_project(self, path: str) -> bool:
        """ Whether the template file is the open project itself: then every import finds nothing (#4218). Says so
        in the status line. """
        if not path:
            return False
        try:
            info = run_tapir("GetProjectInfo")
        except ArchicadError:
            return False
        project = info.get("projectLocation") or ""
        if info.get("isUntitled") or info.get("isTeamwork") or not project:
            return False
        try:
            same = os.path.samefile(path, project)
        except OSError:
            same = os.path.normcase(os.path.abspath(path)) == os.path.normcase(os.path.abspath(project))
        if same:
            self.window.set_status(tr("The template file is the project that is open in this Archicad: pick the "
                                      "template's file (.tpl or .pln) instead."), "error")
        return same

    def compare(self) -> None:
        path = self.template_path.get().strip()
        if not path and self._template_port() is None:
            self.window.set_status(tr("Pick the template file first (or a second Archicad that has it open)."), "warning")
            return
        if path and not os.path.isfile(path):
            self.window.set_status(tr("The template file does not exist: {path}", path=path), "error")
            return
        if self._template_is_project(path):
            return
        compared_project = self.project_name if self.rows else None
        with self.window.busy(tr("Reading the project's attributes...")):
            info = run_tapir("GetProjectInfo")
            self.project_name = UNTITLED if info.get("isUntitled") else info.get("projectName") or UNTITLED
            self._read_project_attributes()
            self.window.set_status(tr("Reading which attributes are used..."))
            unused = self._read_usage()
            view_usage = self._read_view_usage()
            self.window.set_status(tr("Reading the template's attributes..."))
            template, unread = self._read_template()
        self.template_names = {t: [a["name"] for a in attributes] for t, attributes in template.items()}
        self.template_indexes = {}
        for attribute_type, attributes in template.items():
            indexes: dict[str, int] = {}
            for attribute in attributes:
                if isinstance(attribute.get("index"), int):
                    indexes.setdefault(attribute["name"], attribute["index"])
            self.template_indexes[attribute_type] = indexes
        # Comparing the same project again keeps the decisions of this session, saved or not (#4257); they
        # already hold what was restored from the saved file at the first Compare.
        session = ({r["key"]: (r["decision"], r["target"]) for r in self.rows if self._set_by_you(r)}
                   if self.project_name == compared_project else None)
        self._build_rows(unused, view_usage)
        dropped: list[str] = []
        if session is None:
            loaded = self._load_decisions()
        else:
            loaded, dropped = self._reapply_decisions(session)
        self._fill_tree()
        message = tr("Compared {count} rows.", count=len(self.rows))
        by_prefix = sum(1 for r in self.rows if r.get("prefix"))
        if by_prefix:
            message += " " + tr("{count} of them are similar without an office prefix.", count=by_prefix)
        if loaded:
            message += " " + (tr("{count} saved decision(s) restored.", count=loaded) if session is None
                              else tr("{count} decision(s) of this session kept.", count=loaded))
        if dropped:
            message += " " + tr("{count} decision(s) no longer fit the comparison and are back to the default "
                                "(the palette's output lists them).", count=len(dropped))
            for line in dropped:
                print(tr("Decision back to the default: {line}", line=line))
        if unread:
            message += " " + tr("Not read from the template: {types}.",
                                types=", ".join(tr(TYPE_LABELS[t]) for t in unread))
        self.window.set_status(message, "warning" if unread or dropped else "ok")

    def _read_project_attributes(self) -> None:
        self.project_attributes = {}
        for attribute_type, label in TYPE_LABELS.items():
            try:
                self.project_attributes[attribute_type] = run_tapir(
                    "GetAttributesByType", {"attributeType": attribute_type}).get("attributes", [])
            except ArchicadError as e:
                print(tr("Skipping {type}: {error}", type=tr(label), error=e))
                self.project_attributes[attribute_type] = []

    def _read_usage(self, types: list[str] | None = None) -> dict[str, set[str] | None]:
        """ Per type (all, or the given ones) the guids of the unused attributes, or None when the usage is not
        known: GetUnusedAttributes could not read it, or Archicad's own count of the used attributes differs from
        the command's, so Archicad sees a use the command does not (an index typed into a GDL script, ...). """
        types = [t for t in (types or TYPE_LABELS) if t in USAGE_NAMES]
        unused: dict[str, set[str] | None] = {t: None for t in types}
        if not types:
            return unused
        try:
            result = run_tapir("GetUnusedAttributes", {"types": [USAGE_NAMES[t] for t in types]})
        except ArchicadError as e:
            print(tr("Which attributes are used could not be read: {error}", error=e))
            return unused
        by_usage = {v: k for k, v in USAGE_NAMES.items()}
        for summary in result.get("attributeTypes", []):
            attribute_type = by_usage.get(summary.get("type"))
            if attribute_type not in unused:
                continue
            archicad_count = summary.get("archicadUsedCount")
            if archicad_count is not None and archicad_count != summary.get("usedCount"):
                print(tr("{type}: Archicad counts {archicad} used, the check {checked}, so their use is shown as not "
                         "known", type=tr(TYPE_LABELS[attribute_type]), archicad=archicad_count,
                         checked=summary.get("usedCount")))
                continue
            unused[attribute_type] = {a["attributeId"]["guid"] for a in summary.get("unusedAttributes", [])}
        for warning in result.get("warnings", []):
            print(f"GetUnusedAttributes: {warning}")
        return unused

    def _read_view_usage(self) -> dict[str, set[str] | None]:
        """ The names of the Layer Combinations and of the Pen Sets the saved views of the View Map use, by type,
        or None when not every view could be read. GetUnusedAttributes does not cover Layer Combinations, nor the
        Pen Sets saved with views; a view is what uses one. """
        unknown: dict[str, set[str] | None] = {"LayerCombination": None, "PenTable": None}
        try:
            tree = run_tapir("GetNavigatorItemTree", {"navigatorMapId": "PublicViewMap"}).get("navigatorItemTree", {})
        except ArchicadError as e:
            print(tr("The views of the View Map could not be read: {error}", error=e))
            return unknown
        views, stack = [], [tree]
        while stack:
            item = stack.pop()
            for child in item.get("children", []):
                node = child.get("navigatorItem", {})
                if node.get("type") != "FolderItem" and node.get("navigatorItemId"):
                    views.append(node["navigatorItemId"])
                stack.append(node)
        layer_combinations: set[str] = set()
        pen_sets: set[str] = set()
        for chunk in batched(views):
            try:
                settings = run_tapir("GetViewSettings", {"navigatorItemIds": [
                    {"navigatorItemId": v} for v in chunk]}).get("viewSettings", [])
            except ArchicadError as e:
                print(tr("The settings of the views could not be read: {error}", error=e))
                return unknown
            if len(settings) != len(chunk) or any("error" in s for s in settings):
                print(tr("The settings of some views could not be read, so the use of Layer Combinations and Pen Sets "
                         "is not known."))
                return unknown
            for setting in settings:
                layer_combinations.add(setting.get("layerCombination", ""))
                # a view that does not store a pen set (its saveFlags) does not use the one named
                if setting.get("saveFlags", {}).get("penSet", True):
                    pen_sets.add(setting.get("penSetName", ""))
        layer_combinations.discard("")
        pen_sets.discard("")
        return {"LayerCombination": layer_combinations, "PenTable": pen_sets}

    def _office_prefixes(self) -> list[str]:
        return [p.strip() for p in self.office_prefixes.get().split(";") if p.strip()]

    @staticmethod
    def _is_used(attribute_type: str, guid: str, name: str, unused: dict[str, set[str] | None],
                 view_usage: dict[str, set[str] | None]) -> bool | None:
        """ Whether the attribute is used, or None when that is not known. A Layer Combination is used by a view;
        a Pen Set by an element (GetUnusedAttributes) or by a view that stores it. """
        if attribute_type == "LayerCombination":
            names = view_usage.get("LayerCombination")
            return None if names is None else name in names
        unused_guids = unused.get(attribute_type)
        used = None if unused_guids is None else guid not in unused_guids
        if attribute_type == "PenTable" and used is not True:
            names = view_usage.get("PenTable")
            if names is None:
                return None
            if name in names:
                return True
        return used

    def _build_rows(self, unused: dict[str, set[str] | None], view_usage: dict[str, set[str] | None]) -> None:
        self.rows = []
        prefixes = self._office_prefixes() if self.ignore_prefixes.get() else None
        for attribute_type in TYPE_LABELS:
            template = self.template_names.get(attribute_type)
            indexes = self.template_indexes.get(attribute_type, {})
            template_left = list(template or [])
            normalized: dict[str, str] = {}
            for template_name in template or []:
                normalized.setdefault(_normalized(template_name), template_name)
            for attribute in self.project_attributes.get(attribute_type, []):
                name = attribute.get("name", "")
                guid = attribute["attributeId"]["guid"]
                used = self._is_used(attribute_type, guid, name, unused, view_usage)
                row = {"key": f"{attribute_type}\t{name}", "type": attribute_type, "name": name,
                       "attributeId": attribute["attributeId"], "index": attribute.get("index"),
                       "folder": " / ".join(attribute.get("folderPath", [])), "used": used,
                       "match": NOT_READ, "template": "", "templateIndex": None, "prefix": False, "kind": "",
                       "candidates": [], "decision": KEEP, "target": ""}
                if template is not None:
                    row["match"], row["template"], row["kind"], row["candidates"] = _match_name(
                        name, template, normalized, prefixes)
                    row["prefix"] = row["kind"] == BY_PREFIX
                    row["templateIndex"] = indexes.get(row["template"]) if row["template"] else None
                    if row["match"] == SAME and row["template"] in template_left:
                        template_left.remove(row["template"])
                self.rows.append(row)
            project_names = {a.get("name", "") for a in self.project_attributes.get(attribute_type, [])}
            # imported by default only for a name that differs in case, spaces or separators, not a close one
            similar_targets = {r["template"] for r in self.rows if r["type"] == attribute_type
                               and r["match"] == SIMILAR and r["kind"] == NORMALIZED}
            for name in template_left:
                if name in project_names:
                    continue
                self.rows.append({"key": f"{attribute_type}\t{name}\ttemplate", "type": attribute_type, "name": "",
                                  "attributeId": None, "index": None, "folder": "", "used": None,
                                  "match": TEMPLATE_ONLY, "template": name, "templateIndex": indexes.get(name),
                                  "prefix": False, "kind": "", "candidates": [],
                                  "decision": IMPORT if name in similar_targets else SKIP,
                                  "target": ""})
        for number, row in enumerate(self.rows):
            row["iid"] = str(number)
            row["default"] = row["decision"]
            # An Import the comparison chose stays a suggestion, not counted as decided, until you set the row.
            row["suggested"] = row["decision"] == IMPORT
        self.rows_by_key = {r["key"]: r for r in self.rows}

    # ---- the list ----

    @staticmethod
    def _used_text(row: dict) -> str:
        if row["attributeId"] is None:
            return ""
        return "?" if row["used"] is None else tr("yes") if row["used"] else tr("no")

    @staticmethod
    def _match_text(row: dict) -> str:
        note = {BY_PREFIX: "(without prefix)", FUZZY: "(close name)"}.get(row.get("kind") or "")
        return tr(row["match"]) + (" " + tr(note) if note and row["match"] == SIMILAR else "")

    @staticmethod
    def _number_text(value) -> str:
        return "" if value is None else str(value)

    def _visible_rows(self) -> list[dict]:
        type_label = self.type_filter.get()
        match = self.match_filter.get()
        rows = self.rows
        if type_label != tr("All types"):
            rows = [r for r in rows if tr(TYPE_LABELS[r["type"]]) == type_label]
        if match != tr("Anything"):
            rows = [r for r in rows if tr(r["match"]) == match]
        text = self.name_filter.get().strip().casefold()
        if text:
            rows = [r for r in rows if text in r["name"].casefold() or text in r["template"].casefold()]
        if self.only_undecided.get():
            rows = [r for r in rows if (r["match"] in (SIMILAR, NONE) and r["decision"] == KEEP) or r.get("suggested")]
        if self.sort_column:
            rows = sorted(rows, key=lambda r: self._sort_key(r, self.sort_column), reverse=self.sort_reverse)
        return rows

    @staticmethod
    def _decision_text(row: dict) -> str:
        return tr(row["decision"]) + (tr(SUGGESTED) if row.get("suggested") else "")

    def _sort_key(self, row: dict, column: str) -> tuple:
        """ The row's place when the list is sorted by the column: numbers as numbers, the types and matches in
        the order of the filters, names without case; empty cells last. """
        if column == "type":
            return (list(TYPE_LABELS).index(row["type"]),)
        if column == "match":
            return (MATCHES.index(row["match"]) if row["match"] in MATCHES else len(MATCHES), bool(row.get("prefix")))
        if column in ("index", "templateIndex"):
            value = row.get(column)
            return (not isinstance(value, int), value if isinstance(value, int) else 0)
        text = {"used": self._used_text(row), "decision": self._decision_text(row)}.get(column, row.get(column) or "")
        return (not text, str(text).casefold())

    def sort_by(self, column: str) -> None:
        """ Sorts the list by the column whose heading was clicked; a second click sorts it the other way. """
        if self.sort_column == column:
            self.sort_reverse = not self.sort_reverse
        else:
            self.sort_column, self.sort_reverse = column, False
        selection = self.tree.selection()
        self._fill_tree()
        kept = [i for i in selection if self.tree.exists(i)]
        if kept:
            self.tree.selection_set(kept)

    def _show_sort_headings(self) -> None:
        for column_id, heading in self.headings.items():
            mark = (" ▼" if self.sort_reverse else " ▲") if column_id == self.sort_column else ""
            self.tree.heading(column_id, text=heading + mark)

    def _fill_tree(self) -> None:
        self.tree.delete(*self.tree.get_children())
        self._show_sort_headings()
        rows = self._visible_rows()
        for row in rows:
            tag = {SAME: "same", SIMILAR: "similar", TEMPLATE_ONLY: "template", NOT_READ: "unread"}.get(row["match"], "")
            # the row's number as the item id: an attribute name may hold characters Tk reads as list syntax
            self.tree.insert("", "end", iid=row["iid"], tags=(tag,), values=(
                row["name"] or "–", tr(TYPE_LABELS[row["type"]]), self._number_text(row.get("index")),
                self._used_text(row), self._match_text(row), row["template"],
                self._number_text(row.get("templateIndex")), self._decision_text(row), row["target"]))
        decided = sum(1 for r in self.rows if r["decision"] not in (KEEP, SKIP) and not r.get("suggested"))
        text = tr("{shown} of {total} rows shown, {decided} change(s) decided",
                  shown=len(rows), total=len(self.rows), decided=decided)
        suggested = sum(1 for r in self.rows if r.get("suggested"))
        if suggested:
            text += tr(", {count} import(s) suggested", count=suggested)
        self.count_label.configure(text=text)

    def _selected_rows(self) -> list[dict]:
        return [self.rows[int(i)] for i in self.tree.selection() if i.isdigit() and int(i) < len(self.rows)]

    def _chosen_decision(self) -> str:
        """ The decision picked in the window, by its label in either language. """
        label = self.decision.get()
        for decision in PROJECT_ACTIONS + TEMPLATE_ACTIONS:
            if label in both_languages(decision):
                return decision
        return label

    def _possible_decisions(self, row: dict) -> list[str]:
        """ The decisions that can apply to the row, whatever replacement or new name is picked. """
        attribute_type = row["type"]
        if row["attributeId"] is None:
            return [SKIP] + ([IMPORT] if attribute_type in FROM_FILE else [])
        possible = [KEEP]
        if not self._check_decision(row, TAKE, ""):
            possible.append(TAKE)
        if attribute_type in REPLACEABLE:
            possible.append(REPLACE)
        if attribute_type in REPLACEABLE or not self._needs_replacement(row):
            possible.append(DELETE)
        possible.append(RENAME)
        return possible

    def _offer_decisions(self, rows: list[dict]) -> list[str]:
        """ Offers in the decision box only the decisions that can apply to every selected row. """
        offered = PROJECT_ACTIONS + TEMPLATE_ACTIONS
        for row in rows:
            possible = self._possible_decisions(row)
            offered = [d for d in offered if d in possible]
        self.decision_box.configure(values=[tr(d) for d in offered])
        if rows and not offered:
            self.window.set_status(tr("The selection holds rows of the project and rows only the template has: "
                                      "select only one kind to set a decision."), "warning")
        return offered

    def _show_selection(self) -> None:
        rows = self._selected_rows()
        if not rows:
            return
        first = rows[0]
        offered = self._offer_decisions(rows)
        self.decision.set(tr(first["decision"]) if first["decision"] in offered
                          else tr(offered[0]) if offered else "")
        self.target.set(first["target"])
        self._update_targets()

    def _update_targets(self) -> None:
        """ Offers the attributes of the selected rows' type as replacements: the project's and the template's. For
        Rename of one row, puts its new name in the box to be changed. """
        rows = self._selected_rows()
        decision = self._chosen_decision()
        if decision == RENAME:
            self.target_box.configure(values=[])
            if len(rows) == 1:
                row = rows[0]
                self.target.set(row["target"] if row["decision"] == RENAME and row["target"]
                                else self.prefix.get() + row["name"])
            else:
                self.target.set("")
            return
        types = {r["type"] for r in rows}
        if len(types) != 1:
            self.target_box.configure(values=[])
            return
        attribute_type = types.pop()
        project = [a.get("name", "") for a in self.project_attributes.get(attribute_type, [])]
        template = [n for n in self.template_names.get(attribute_type, []) if n not in project]
        values = sorted(project, key=str.casefold) + [n + tr(FROM_TEMPLATE) for n in sorted(template, key=str.casefold)]
        if len(rows) == 1:
            # the template's close names first, best first
            close = [n if n in project else n + tr(FROM_TEMPLATE) for n in rows[0].get("candidates") or []]
            values = close + [v for v in values if v not in close]
        self.target_box.configure(values=values)
        if decision in (REPLACE, DELETE) and self.target.get() and not self._target_available(
                attribute_type, self._without_template_note(self.target.get().strip())):
            # a new name typed for Rename is no replacement
            self.target.set("")
        if decision in (REPLACE, DELETE) and not self.target.get() and len(rows) == 1 and rows[0]["template"]:
            self.target.set(rows[0]["template"] if rows[0]["template"] in project
                            else rows[0]["template"] + tr(FROM_TEMPLATE))

    @staticmethod
    def _without_template_note(target: str) -> str:
        for note in both_languages(FROM_TEMPLATE):
            if target.endswith(note):
                return target[:-len(note)]
        return target

    def set_decision(self) -> None:
        rows = self._selected_rows()
        if not rows:
            self.window.set_status(tr("Select the rows first."), "warning")
            return
        decision = self._chosen_decision()
        target = self._without_template_note(self.target.get().strip())
        skipped = []
        for row in rows:
            if decision in (REPLACE, DELETE):
                row_target = target
            elif decision == RENAME:
                # one row: the new name typed in the box; several: each gets the prefix
                row_target = (target if len(rows) == 1 and target
                              else self.prefix.get() + row["name"] if self.prefix.get() else "")
            else:
                row_target = ""
            problem = self._check_decision(row, decision, row_target)
            if problem:
                skipped.append(f"{row['name'] or row['template']}: {problem}")
                continue
            row["decision"], row["target"], row["suggested"] = decision, row_target, False
        self._fill_tree()
        for line in skipped:
            print(tr("Not set: {line}", line=line))
        if skipped:
            self.window.set_status(tr("{set} row(s) set, {not_set} not: {first}", set=len(rows) - len(skipped),
                                      not_set=len(skipped), first=skipped[0]), "warning")
        else:
            self.window.set_status(tr("{count} row(s) set to {decision}.", count=len(rows), decision=tr(decision)), "ok")

    def _check_decision(self, row: dict, decision: str, target: str) -> Text | str:
        """ Why the decision cannot be set for the row, or "" when it can. For Rename, target is the new name. A Text,
        as the report keeps it. """
        attribute_type = row["type"]
        label = Text(TYPE_LABELS[attribute_type])
        if decision not in PROJECT_ACTIONS + TEMPLATE_ACTIONS:
            return Text("'{decision}' is no decision", decision=decision)
        if row["attributeId"] is None:
            if decision not in TEMPLATE_ACTIONS:
                return Text("the attribute is only in the template; Import or Leave out")
            if decision == IMPORT and attribute_type not in FROM_FILE:
                return Text("Archicad cannot import {type} from a file", type=label)
            return ""
        if decision in TEMPLATE_ACTIONS:
            return Text("the attribute is in the project; Import is for rows only the template has")
        if decision == TAKE:
            if not row["template"]:
                return Text("the template has no attribute to take")
            if attribute_type not in FROM_FILE:
                return Text("Archicad cannot import {type} from a file; use Replace with an attribute of the project",
                            type=label)
            if row["template"] != row["name"] and attribute_type not in REPLACEABLE:
                return Text("Archicad cannot replace {type}; the names differ, so only Keep, Rename or Delete",
                            type=label)
            if not self.template_path.get().strip():
                return Text("pick the template file to import from")
        if decision == REPLACE:
            if attribute_type not in REPLACEABLE:
                return Text("Archicad cannot replace {type} when it deletes them", type=label)
            if not target or target == row["name"]:
                return Text("pick another attribute as the replacement")
            if not self._target_available(attribute_type, target):
                return self._unavailable_target(attribute_type, target)
        if decision == DELETE:
            if self._needs_replacement(row):
                if attribute_type not in REPLACEABLE:
                    return Text("it is used (or its use is not known) and Archicad cannot replace it: delete it by hand")
                if not target or target == row["name"]:
                    return Text("it is used (or its use is not known): pick a replacement")
                if not self._target_available(attribute_type, target):
                    return self._unavailable_target(attribute_type, target)
        if decision == RENAME:
            if not target.strip() or target == row["name"]:
                return Text("type a prefix or a new name")
            if any(a.get("name") == target for a in self.project_attributes.get(attribute_type, [])):
                return Text("the project already has {type} named '{target}'", type=label, target=target)
        return ""

    @staticmethod
    def _needs_replacement(row: dict) -> bool:
        """ Whether deleting the row's attribute needs a replacement: it is used, or its use is not known. Layer
        Combinations and Operation Profiles are not placed on elements, so they need one only when a view is
        known to use them. """
        if row["type"] in NOT_ON_ELEMENTS:
            return row["used"] is True
        return row["used"] is not False

    def _target_available(self, attribute_type: str, name: str) -> bool:
        if any(a.get("name") == name for a in self.project_attributes.get(attribute_type, [])):
            return True
        return (attribute_type in FROM_FILE and bool(self.template_path.get().strip())
                and name in self.template_names.get(attribute_type, []))

    def _unavailable_target(self, attribute_type: str, name: str) -> Text:
        """ Why the name cannot be a replacement, with the names of the project and the template it is close to, so
        a name typed with a typo (in Excel) can be fixed without searching the list. """
        problem = Text("'{target}' is neither in the project nor importable from the template", target=name)
        candidates = [a.get("name", "") for a in self.project_attributes.get(attribute_type, [])]
        if attribute_type in FROM_FILE and self.template_path.get().strip():
            candidates += [n for n in self.template_names.get(attribute_type, []) if n not in candidates]
        close = difflib.get_close_matches(name, candidates, n=3, cutoff=0.6)
        if close:
            problem += "; " + Text("did you mean {names}?", names=", ".join(f"'{n}'" for n in close))
        return problem

    def suggest(self) -> None:
        """ Fills in the usual decisions for the rows still on Keep: the template's version of an attribute of
        the same name, the template's attribute as replacement when the names differ only in case, spaces or
        separators, and unused attributes the template lacks deleted. A name found without a prefix or by a few
        letters stays on Keep: the user picks its replacement among the close names (#4256). """
        count = 0
        for row in self.rows:
            if row["attributeId"] is None or row["decision"] != KEEP:
                continue
            if row["match"] == SAME and not self._check_decision(row, TAKE, ""):
                row["decision"] = TAKE
            elif (row["match"] == SIMILAR and row.get("kind") == NORMALIZED
                  and not self._check_decision(row, REPLACE, row["template"])):
                row["decision"], row["target"] = REPLACE, row["template"]
            elif row["match"] == NONE and row["used"] is False and not self._check_decision(row, DELETE, ""):
                row["decision"] = DELETE
            else:
                continue
            count += 1
        for row in self.rows:
            if row["attributeId"] is None and row["decision"] == SKIP and row["type"] in FROM_FILE and any(
                    r["target"] == row["template"] and r["type"] == row["type"] for r in self.rows):
                row["decision"] = IMPORT
        self._fill_tree()
        self.window.set_status(tr("Suggested {count} decision(s). Check them before you apply them.", count=count), "ok")

    # ---- saving, loading, exporting, reading back ----

    def _decisions_file(self) -> Path:
        safe = re.sub(r'[<>:"/\\|?*]+', "_", self.project_name).strip() or UNTITLED
        return DECISIONS_FOLDER / f"{safe}.json"

    def save_decisions(self) -> None:
        if not self.rows:
            self.window.set_status(tr("Compare first."), "warning")
            return
        DECISIONS_FOLDER.mkdir(parents=True, exist_ok=True)
        data = {"project": self.project_name, "template": self.template_path.get().strip(),
                "prefix": self.prefix.get(), "referencesByIndex": self.by_index.get(),
                "keepTemplateIndexes": self.keep_indexes.get(), "indexFrom": self.index_start.get().strip(),
                "ignorePrefixes": self.ignore_prefixes.get(), "officePrefixes": self.office_prefixes.get(),
                "saved": datetime.datetime.now().isoformat(timespec="seconds"),
                "decisions": {r["key"]: {"decision": r["decision"], "target": r["target"]}
                              for r in self.rows if self._set_by_you(r)}}
        path = self._decisions_file()
        path.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
        self.window.set_status(tr("Saved {count} decision(s) to {path}.", count=len(data["decisions"]), path=path), "ok")

    @staticmethod
    def _set_by_you(row: dict) -> bool:
        """ Whether the row holds a decision of yours to save: another than the comparison's, or its suggested
        Import confirmed. """
        return (row["decision"] != row["default"] or bool(row["target"])
                or (row["default"] == IMPORT and not row.get("suggested")))

    def _saved(self) -> dict:
        path = self._decisions_file()
        if not path.is_file():
            return {}
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, ValueError) as e:
            print(tr("The saved decisions in {path} could not be read: {error}", path=path, error=e))
            return {}
        return data if isinstance(data, dict) else {}

    def _load_options(self, data: dict) -> None:
        """ The options saved with the decisions (files of version 1.0.0 have only the prefix and the template). """
        if data.get("template"):
            self.template_path.set(data["template"])
        if data.get("prefix"):
            self.prefix.set(data["prefix"])
        for key, variable in (("referencesByIndex", self.by_index), ("keepTemplateIndexes", self.keep_indexes),
                              ("ignorePrefixes", self.ignore_prefixes)):
            if isinstance(data.get(key), bool):
                variable.set(data[key])
        if isinstance(data.get("officePrefixes"), str):
            self.office_prefixes.set(data["officePrefixes"])
        # Up to version 1.2.0 the start was saved as indexStart, always, with 1000 as the default: only a start
        # typed by hand is taken from there, so the default becomes "auto".
        start = data.get("indexFrom")
        if not isinstance(start, str) and isinstance(data.get("indexStart"), str) and data["indexStart"] != "1000":
            start = data["indexStart"]
        if isinstance(start, str):
            self.index_start.set(start or AUTO_START)

    def _load_decisions(self) -> int:
        data = self._saved()
        if data.get("prefix"):
            self.prefix.set(data["prefix"])
        loaded = 0
        for key, saved in data.get("decisions", {}).items():
            row = self.rows_by_key.get(key)
            if row and not self._check_decision(row, saved.get("decision", ""), saved.get("target", "")):
                row["decision"], row["target"], row["suggested"] = saved["decision"], saved.get("target", ""), False
                loaded += 1
        return loaded

    def _reapply_decisions(self, session: dict[str, tuple[str, str]]) -> tuple[int, list[str]]:
        """ Puts the decisions of this session back on the rows of a new comparison, checked as the saved ones are.
        Returns how many were kept and the rows whose decision no longer fits (the row is gone, or the template or
        the project changed so that the decision cannot be carried out). """
        kept, dropped = 0, []
        for key, (decision, target) in session.items():
            row = self.rows_by_key.get(key)
            problem = self._check_decision(row, decision, target) if row else tr("not in the comparison")
            if problem:
                attribute_type, name = key.split("\t")[:2]
                dropped.append(f"{tr(TYPE_LABELS.get(attribute_type, attribute_type))} '{name}' ({tr(decision)}): {problem}")
                continue
            row["decision"], row["target"], row["suggested"] = decision, target, False
            kept += 1
        return kept, dropped

    def export(self) -> None:
        if not self.rows and not self.report:
            self.window.set_status(tr("Compare first."), "warning")
            return
        path = filedialog.asksaveasfilename(
            parent=self.window.root, title=tr("Export the comparison and the report"), defaultextension=".xlsx",
            filetypes=[FILE_TYPES[0]], initialfile=f"Template Alignment {project_label(self.project_name)} {_now()}.xlsx")
        if not path:
            return
        sheets = [(tr("Attributes"), [tr(heading) for _key, heading in EXPORT_COLUMNS],
                   [[tr(TYPE_LABELS[r["type"]]), r["name"], self._number_text(r.get("index")), r["folder"],
                     self._used_text(r), self._match_text(r), r["template"], self._number_text(r.get("templateIndex")),
                     self._decision_text(r), r["target"], (r["attributeId"] or {}).get("guid", "")] for r in self.rows])]
        if self.report:
            sheets.append((tr("Report"), [tr("What"), tr("Action"), tr("Result"), tr("Details")],
                           [[str(what), str(action), tr(result), str(details)]
                            for what, action, result, details in self.report]))
        write_workbook(path, sheets)
        self.window.set_status(tr("Exported to {file}.", file=os.path.basename(path)), "ok")

    def import_decisions(self) -> None:
        """ Reads the decisions back from an exported workbook that was edited in Excel: the Decision and the
        Replacement / new name columns, matched by the GUID column, else by type and name. """
        if not self.rows:
            self.window.set_status(tr("Compare first."), "warning")
            return
        path = filedialog.askopenfilename(parent=self.window.root, title=tr("Read the decisions from an exported workbook"),
                                          filetypes=[FILE_TYPES[0], (tr("All files"), "*.*")])
        if not path:
            return
        try:
            table = read_xlsx_sheet(path, both_languages("Attributes"))
        except (OSError, KeyError, ValueError, zipfile.BadZipFile, ElementTree.ParseError) as e:
            self.window.set_status(tr("{file} could not be read: {error}", file=os.path.basename(path), error=e), "error")
            return
        if not table:
            self.window.set_status(tr("{file} has no rows.", file=os.path.basename(path)), "warning")
            return
        headings = {}
        for key, heading in EXPORT_COLUMNS:
            for text in both_languages(heading):
                headings[text.casefold()] = key
        columns = {}
        for number, heading in enumerate(table[0]):
            key = headings.get(heading.strip().casefold())
            if key and key not in columns:
                columns[key] = number
        if "decision" not in columns or ("guid" not in columns and not {"type", "name", "template"} <= set(columns)):
            self.window.set_status(tr("{file} has no Decision column, or no GUID or Type and name columns: is it an "
                                      "export of this script?", file=os.path.basename(path)), "error")
            return

        def cell(cells: list[str], key: str) -> str:
            number = columns.get(key)
            return cells[number].strip() if number is not None and number < len(cells) else ""

        types = {}
        for attribute_type, label in TYPE_LABELS.items():
            for text in both_languages(label):
                types[text.casefold()] = attribute_type
        decisions = {}
        for decision in PROJECT_ACTIONS + TEMPLATE_ACTIONS:
            for text in both_languages(decision):
                decisions[text.casefold()] = decision
        by_guid = {r["attributeId"]["guid"]: r for r in self.rows if r["attributeId"]}
        applied, problems = 0, []
        for line, cells in enumerate(table[1:], start=2):
            text = cell(cells, "decision")
            if not text or any(text.casefold().endswith(s.casefold()) for s in both_languages(SUGGESTED)):
                # still the comparison's suggestion: the row keeps it, not confirmed
                continue
            decision = decisions.get(text.casefold())
            if decision is None:
                problems.append(Text("row {line}: '{decision}' is no decision", line=line, decision=text))
                continue
            row = by_guid.get(cell(cells, "guid"))
            if row is None:
                attribute_type = types.get(cell(cells, "type").casefold())
                name, template = cell(cells, "name"), cell(cells, "template")
                if attribute_type and name and name != "–":
                    row = self.rows_by_key.get(f"{attribute_type}\t{name}")
                elif attribute_type and template:
                    row = self.rows_by_key.get(f"{attribute_type}\t{template}\ttemplate")
            if row is None:
                problems.append(Text("row {line}: not in the comparison (compare again, or the attribute is gone)",
                                     line=line))
                continue
            target = self._without_template_note(cell(cells, "target"))
            if decision == RENAME and not target:
                target = self.prefix.get() + row["name"]
            elif decision not in (REPLACE, DELETE, RENAME):
                target = ""
            problem = self._check_decision(row, decision, target)
            if problem:
                problems.append(Text("row {line} ({name}): {problem}", line=line, name=row["name"] or row["template"],
                                     problem=problem))
                continue
            row["decision"], row["target"], row["suggested"] = decision, target, False
            applied += 1
        self._fill_tree()
        for problem in problems:
            self._report(os.path.basename(path), Text("Read from Excel"), SKIPPED, problem)
        message = tr("Read {count} decision(s) from {file}.", count=applied, file=os.path.basename(path))
        if problems:
            message += " " + tr("{count} row(s) not taken, see the Report tab: {first}", count=len(problems),
                                first=problems[0])
        self.window.set_status(message, "warning" if problems else "ok")

    # ---- the report ----

    def _report(self, what: Text | str, action: Text | str, result: str, details: Text | str = "") -> None:
        """ Adds a line to the report. Its texts are Text, translated when shown, or names and Archicad's messages,
        shown as they are. """
        line = [what, action, result, details]
        self.report.append(line)
        self._show_report_line(line)
        if result == FAILED:
            print(tr("{what}: {action} failed: {details}", what=what, action=action, details=details))

    def _show_report_line(self, line: list) -> None:
        what, action, result, details = line
        self.report_tree.insert("", "end", values=(str(what), str(action), tr(result), str(details)), tags=(result,))

    # ---- applying the attribute decisions ----

    def _plan(self) -> dict:
        plan = {"import": {}, "overwrite": {}, "replace": {}, "delete": [], "rename": [], "problems": []}
        pairs: list[tuple[dict, str]] = []
        for row in self.rows:
            decision, attribute_type = row["decision"], row["type"]
            if decision in (KEEP, SKIP):
                continue
            problem = self._check_decision(row, decision, row["target"])
            if problem:
                plan["problems"].append((row, problem))
                continue
            if decision == IMPORT:
                plan["import"].setdefault(attribute_type, set()).add(row["template"])
            elif decision == TAKE and row["template"] == row["name"]:
                plan["overwrite"].setdefault(attribute_type, set()).add(row["name"])
            elif decision == TAKE:
                pairs.append((row, row["template"]))
            elif decision == REPLACE or (decision == DELETE and self._needs_replacement(row)):
                pairs.append((row, row["target"]))
            elif decision == DELETE:
                plan["delete"].append(row)
            elif decision == RENAME:
                plan["rename"].append(row)
        # What leaves the project in this Apply cannot take another attribute's place: the replacements run before
        # the deletions, so the elements would get an attribute that is deleted (or replaced) right after.
        replaced_by = {(row["type"], row["name"]): target for row, target in pairs}
        deleted = {(row["type"], row["name"]) for row in plan["delete"]}
        for row, target in pairs:
            attribute_type = row["type"]
            key = (attribute_type, target)
            if key in deleted:
                plan["problems"].append((row, Text("'{target}' is deleted in the same Apply; keep it, or pick another "
                                                 "replacement", target=target)))
                continue
            if key in replaced_by:
                further = replaced_by[key]
                if further == row["name"]:
                    problem = Text("'{name}' and '{target}' would replace each other; keep one of them",
                                 name=row["name"], target=target)
                else:
                    problem = Text("'{target}' is itself replaced with '{further}' in the same Apply; pick '{further}' "
                                 "as the replacement, or keep '{target}'", target=target, further=further)
                plan["problems"].append((row, problem))
                continue
            if not any(a.get("name") == target for a in self.project_attributes.get(attribute_type, [])):
                plan["import"].setdefault(attribute_type, set()).add(target)
            plan["replace"].setdefault(attribute_type, []).append((row, target))
        return plan

    def _plan_lines(self, plan: dict) -> list[str]:
        lines = []
        for attribute_type in IMPORT_ORDER:
            label = tr(TYPE_LABELS[attribute_type])
            for name in sorted(plan["import"].get(attribute_type, ())):
                lines.append(tr("Import {type} '{name}' from the template", type=label, name=name))
            for name in sorted(plan["overwrite"].get(attribute_type, ())):
                lines.append(tr("Overwrite {type} '{name}' with the template's version", type=label, name=name))
        for attribute_type, pairs in plan["replace"].items():
            for row, target in pairs:
                lines.append(tr("Delete {type} '{name}' and use '{target}' in its place",
                                type=tr(TYPE_LABELS[attribute_type]), name=row["name"], target=target))
        for row in plan["delete"]:
            text = "Delete the unused {type} '{name}'" if row["used"] is False else "Delete {type} '{name}'"
            lines.append(tr(text, type=tr(TYPE_LABELS[row["type"]]), name=row["name"]))
        for row in plan["rename"]:
            lines.append(tr("Rename {type} '{name}' to '{target}'", type=tr(TYPE_LABELS[row["type"]]),
                            name=row["name"], target=row["target"]))
        return lines

    def _index_start(self) -> tuple[bool, int | None]:
        """ Whether the typed start can be used, and the start: None for "auto" (or empty). """
        text = self.index_start.get().strip()
        if text.casefold() in ("", AUTO_START):
            return True, None
        if text.isdigit() and int(text) >= LOWEST_INDEX_TO_MOVE:
            return True, int(text)
        return False, None

    @staticmethod
    def _highest_index(attributes: list[dict]) -> int:
        return max([a["index"] for a in attributes if isinstance(a.get("index"), int)] + [0])

    def _free_start(self, attributes: list[dict], template: dict[str, int], start: int | None) -> int:
        """ The first index the attributes in the way may go to: the typed start, or with "auto" the index after
        the highest of the project and of the template, so a move fills no temporary attributes but the gaps. """
        if start is not None:
            return start
        return max([self._highest_index(attributes), LOWEST_INDEX_TO_MOVE - 1] + list(template.values())) + 1

    @staticmethod
    def _types_to_reindex(plan: dict) -> list[str]:
        """ The types given the template's indexes: those this apply changes something of, so a type without a
        decision keeps its indexes. Without any decision (only the indexes are to be aligned), every type. """
        decided = (set(plan["import"]) | set(plan["overwrite"]) | set(plan["replace"]) |
                   {r["type"] for r in plan["delete"] + plan["rename"]})
        return [t for t in REINDEXABLE if t in decided] if decided else list(REINDEXABLE)

    def _index_lines(self, plan: dict, start: int | None) -> tuple[list[Text], list[Text], int]:
        """ What giving the template's indexes will about do, per type, from the attributes as they are now, and
        about how many attributes it moves: the lines, the warnings about a typed start among the template's
        indexes or far above the highest index in use, and the number of attributes. """
        lines, warnings, total = [], [], 0
        for attribute_type in self._types_to_reindex(plan):
            label = Text(TYPE_LABELS[attribute_type])
            template = self.template_indexes.get(attribute_type)
            if not template:
                lines.append(Text("{type}: the template's indexes were not read, so they keep their indexes", type=label))
                continue
            attributes = self.project_attributes.get(attribute_type, [])
            moving, wanted = 0, set()
            for attribute in attributes:
                index = template.get(attribute.get("name", ""))
                if index is not None and index >= LOWEST_INDEX_TO_MOVE and index != attribute.get("index"):
                    moving += 1
                    wanted.add(index)
            away = sum(1 for a in attributes if a.get("index") in wanted)
            imported = len(plan["import"].get(attribute_type, ()))
            if moving or away or imported:
                total += moving + away + imported
                free = self._free_start(attributes, template, start)
                lines.append(Text("{type}: about {moving} attribute(s) and {imported} imported one(s) to the template's "
                                "index, {away} in the way to index {start} and up", type=label, moving=moving,
                                imported=imported, away=away, start=free))
                warnings += self._start_warnings(label, attributes, template, start)
        return lines, warnings, total

    def _start_warnings(self, label: Text, attributes: list[dict], template: dict[str, int],
                        start: int | None) -> list[Text]:
        """ A warning when a typed start lies among the template's indexes, or far above the highest index in use. """
        if start is None:
            return []
        auto = self._free_start(attributes, template, None)
        highest_template = max(template.values())
        highest_used = self._highest_index(attributes)
        if start <= highest_template:
            return [Text("Warning: {type}: index {start} is not above the template's highest index {highest}; the "
                       "attributes in the way skip the template's indexes but fill the gaps among them. With 'auto' "
                       "they go to {auto} and up.", type=label, start=start, highest=highest_template, auto=auto)]
        if start > highest_used + FAR_ABOVE:
            return [Text("Warning: {type}: index {start} is {gap} above the highest index in use ({highest}), so each "
                       "move first fills about {gap} temporary attributes. With 'auto' they go to {auto} and up.",
                       type=label, start=start, gap=start - highest_used, highest=highest_used, auto=auto)]
        return []

    def _prepare(self) -> tuple[dict, bool, int | None, list[str]] | None:
        """ The plan of the decisions, whether the template's indexes are kept, the index from which attributes in
        the way go then (None: "auto") and the types given the template's indexes; None, with the reason in the
        status line, when there is nothing to do. """
        if not self.rows:
            self.window.set_status(tr("Compare first."), "warning")
            return None
        if self._template_is_project(self.template_path.get().strip()):
            return None
        plan = self._plan()
        lines = self._plan_lines(plan)
        reindexed = self._types_to_reindex(plan)
        keep_indexes, start = self.keep_indexes.get(), None
        if keep_indexes:
            valid, start = self._index_start()
            if not valid:
                self.window.set_status(tr("Type the index from which the attributes in the way go, 2 or more, or "
                                          "'auto'."), "warning")
                return None
            index_lines, _warnings, moving = self._index_lines(plan, start)
            if moving or lines:
                lines += index_lines
        if not lines:
            message = tr("No row has a decision that changes something.")
            if plan["problems"]:
                row, problem = plan["problems"][0]
                message += " " + tr("{count} decision(s) cannot be carried out and are left out, e.g. {name}: {problem}",
                                    count=len(plan["problems"]), name=row["name"] or row["template"], problem=problem)
            self.window.set_status(message, "warning")
            return None
        return plan, keep_indexes, start, reindexed

    def _clear_report(self) -> None:
        self.tabs.select(self.report_tab)
        self.report_tree.delete(*self.report_tree.get_children())
        self.report = []

    def _preview_counts(self) -> dict[str, int]:
        counts = {WOULD: 0, WOULD_FAIL: 0, CHECK: 0, SKIPPED: 0}
        for line in self.report:
            if line[2] in counts:
                counts[line[2]] += 1
        return counts

    def preview(self) -> None:
        """ Lists in the Report tab what Apply would do, with the commands' dry runs, and changes nothing. """
        prepared = self._prepare()
        if prepared is None:
            return
        self._run_preview(*prepared)
        counts = self._preview_counts()
        self.window.set_status(tr("Preview: {would} change(s) would be done, {failed} would fail, {check} to check, "
                                  "{skipped} decision(s) left out. Nothing was changed; Export... writes the list.",
                                  would=counts[WOULD], failed=counts[WOULD_FAIL], check=counts[CHECK],
                                  skipped=counts[SKIPPED]),
                               "warning" if counts[WOULD_FAIL] or counts[CHECK] else "ok")

    def apply(self) -> None:
        prepared = self._prepare()
        if prepared is None:
            return
        plan, keep_indexes, start, reindexed = prepared
        self._run_preview(plan, keep_indexes, start, reindexed)
        counts = self._preview_counts()
        message = tr("The Report tab lists every change Apply would make: {would} would be done, {failed} would fail "
                     "and {check} need a look (an attribute of another name taken by index, hotlinked elements, "
                     "Archicad's warnings).", would=counts[WOULD], failed=counts[WOULD_FAIL], check=counts[CHECK])
        message += "\n\n"
        if plan["problems"]:
            row, problem = plan["problems"][0]
            message += tr("{count} decision(s) cannot be carried out and are left out, e.g. {name}: {problem}",
                          count=len(plan["problems"]), name=row["name"] or row["template"], problem=problem) + "\n\n"
        if keep_indexes:
            message += tr("Moving attributes to other indexes rewrites every element, view and Favorite that uses them, "
                          "and can take long in a large project.") + "\n\n"
        message += tr("Archicad gets up to two Undo steps per attribute type imported (the imports and the "
                      "overwrites), one per type replaced, one for the deletions, one for the renames and, when the "
                      "template's indexes are kept, up to four per type moved to other indexes. Save the project "
                      "first. Apply?")
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message):
            self.window.set_status(tr("Nothing was changed. The Report tab keeps the preview; Export... writes it."), "ok")
            return
        self.save_decisions()
        self._clear_report()
        for row, problem in plan["problems"]:
            self._report(named(row["type"], row["name"] or row["template"]), Text(row["decision"]), SKIPPED, problem)
        with self.window.busy(tr("Importing from the template...")):
            if keep_indexes:
                self.window.set_status(tr("Moving the project's attributes to the template's indexes..."))
                self._apply_template_indexes(start, self._leaving_guids(), final=False, types=reindexed)
                self._refresh_row_ids()
                self.window.set_status(tr("Importing from the template..."))
            self._apply_imports(plan)
            self.window.set_status(tr("Replacing attributes..."))
            self._refresh_row_ids()
            self._apply_replacements(plan)
            self.window.set_status(tr("Deleting and renaming..."))
            self._apply_deletions(plan)
            self._apply_renames(plan)
            if keep_indexes:
                self.window.set_status(tr("Moving the imported attributes to the template's indexes..."))
                self._apply_template_indexes(start, set(), final=True, types=reindexed)
            self._read_project_attributes()
        failed = sum(1 for r in self.report if r[2] in (FAILED, PARTLY))
        done = sum(1 for r in self.report if r[2] == DONE)
        check = sum(1 for r in self.report if r[2] == CHECK)
        message = tr("Done: {done} change(s) made, {failed} failed or only partly done. Press Compare to see the "
                     "project as it is now.", done=done, failed=failed)
        if check:
            message += " " + tr("{count} made but to check, see the Report tab.", count=check)
        self.window.set_status(message, "warning" if failed or check else "ok")

    def _leaving_guids(self) -> set[str]:
        """ The attributes that are replaced, deleted or renamed later: before the import they are not moved to the
        template's index, nor out of the way, as they leave it anyway. """
        return {r["attributeId"]["guid"] for r in self.rows if r["attributeId"] and (
            r["decision"] in (REPLACE, DELETE, RENAME) or (r["decision"] == TAKE and r["template"] != r["name"]))}

    def _refresh_row_ids(self) -> None:
        """ A moved attribute gets a new id: the rows find theirs again by name. """
        self._read_project_attributes()
        for attribute_type in TYPE_LABELS:
            by_name = {a.get("name", ""): a for a in self.project_attributes.get(attribute_type, [])}
            for row in self.rows:
                if row["type"] == attribute_type and row["attributeId"] is not None and row["name"] in by_name:
                    row["attributeId"] = by_name[row["name"]]["attributeId"]
                    row["index"] = by_name[row["name"]].get("index")

    def _attributes_now(self, attribute_type: str) -> list[dict] | None:
        try:
            return run_tapir("GetAttributesByType", {"attributeType": attribute_type}).get("attributes", [])
        except ArchicadError as e:
            print(tr("Skipping {type}: {error}", type=tr(TYPE_LABELS[attribute_type]), error=e))
            return None

    def _apply_imports(self, plan: dict) -> None:
        path = self.template_path.get().strip()
        # One call per type, in the order references need (lines and fills first), as attributeNames is not per type.
        for attribute_type in IMPORT_ORDER:
            for overwrite, names_by_type in ((False, plan["import"]), (True, plan["overwrite"])):
                wanted = names_by_type.get(attribute_type)
                if not wanted:
                    continue
                label = Text(TYPE_LABELS[attribute_type])
                action = Text("Overwrite from the template") if overwrite else Text("Import from the template")
                try:
                    result = run_tapir("ImportAttributesFromProject", {
                        "projectFilePath": path, "attributeTypes": [attribute_type], "attributeNames": sorted(wanted),
                        "overwriteExisting": overwrite, "referencesByIndex": self.by_index.get()})
                except ArchicadError as e:
                    self._report(label, action, FAILED, str(e))
                    continue
                for item in result.get("attributesByType", []):
                    if "error" in item:
                        self._report(label, action, FAILED, _error_message(item))
                        continue
                    found = set()
                    for imported in item.get("attributes", []):
                        if imported.get("name") not in wanted:
                            continue
                        found.add(imported["name"])
                        outcome = imported.get("result")
                        if outcome == "failed":
                            details = _error_message(imported)
                            missing = self._unmapped_references(imported)
                            if missing:
                                details += " " + Text("Missing in the project: {references}", references=missing)
                            self._report(named(attribute_type, imported["name"]), action, FAILED, details)
                        elif outcome == "skipped":
                            self._report(named(attribute_type, imported["name"]), action, DONE,
                                         Text("already in the project, kept as it is"))
                        else:
                            other = self._index_mismatches(imported, {})
                            what = named(attribute_type, imported["name"])
                            if other:
                                self._report(what, action, CHECK, Text(str(outcome or "")) + "; " + Text(
                                    "refers by index to attributes of another name: {references}", references=other))
                            else:
                                self._report(what, action, DONE, Text(str(outcome or "")))
                    for name in sorted(wanted - found):
                        self._report(named(attribute_type, name), action, FAILED,
                                     Text("not found in the template file"))

    def _unmapped_references(self, imported: dict) -> Text | str:
        """ The references of an attribute that was not imported that the open project has no attribute for, with
        the template's index and, where known, its name: the template file names lines and fills, the template open
        in a second Archicad the other types. """
        seen, text = set(), ""
        for reference in imported.get("references", []):
            if reference.get("mappedBy") != "none":
                continue
            attribute_type, index = reference.get("attributeType", ""), reference.get("sourceIndex")
            name = reference.get("sourceName")
            if not name:
                name = next((n for n, i in self.template_indexes.get(attribute_type, {}).items() if i == index), "")
            if (attribute_type, index, name) in seen:
                continue
            seen.add((attribute_type, index, name))
            one = Text("{type} {index}", type=Text(TYPE_LABELS.get(attribute_type, attribute_type)), index=index)
            if name:
                one += f" '{name}'"
            text = one if not text else text + ", " + one
        return text

    def _template_name_at(self, attribute_type: str, index) -> str:
        """ The name of the template's attribute at the index, when the template's indexes of the type were read. """
        return next((n for n, i in self.template_indexes.get(attribute_type, {}).items() if i == index), "")

    def _moving_names(self, types: list[str]) -> dict[str, set[str]]:
        """ Per type given the template's indexes, the names of the project's attributes that the first pass, before
        the import, gives the template's index: all but those replaced, deleted or renamed later. """
        leaving = self._leaving_guids()
        return {t: {a.get("name", "") for a in self.project_attributes.get(t, [])
                    if a["attributeId"]["guid"] not in leaving} for t in types}

    @staticmethod
    def _moves_to_template_index(attribute_type: str, name: str, moved: dict[str, set[str]]) -> bool:
        """ Whether the project's attribute of this name will be at the template's index when the import runs. """
        return bool(name) and name in moved.get(attribute_type, set())

    def _index_mismatches(self, imported: dict, moved: dict[str, set[str]]) -> Text | str:
        """ The references of an imported attribute that were mapped by index (Keep references by index) to a project
        attribute whose name is not the template's one at that index: the import puts the wrong Building Material,
        Surface or Layer in. Only where the template's name is known (the template open in a second Archicad).
        moved: the names the preview expects at the template's index once the template's indexes are given ({} for
        the attributes as they are). """
        seen, text = set(), ""
        for reference in imported.get("references", []):
            if reference.get("mappedBy") != "index":
                continue
            attribute_type, index = reference.get("attributeType", ""), reference.get("sourceIndex")
            template_name = self._template_name_at(attribute_type, index)
            if not template_name:
                continue
            if self._moves_to_template_index(attribute_type, template_name, moved):
                continue
            project = self.project_attributes.get(attribute_type, [])
            guid = (reference.get("attributeId") or {}).get("guid")
            holder = (next((a for a in project if a["attributeId"]["guid"] == guid), None) if guid else None) or next(
                (a for a in project if a.get("index") == index), None)
            if holder is None or holder.get("name", "") == template_name:
                continue
            seen_key = (attribute_type, index, holder.get("name", ""))
            if seen_key in seen:
                continue
            seen.add(seen_key)
            one = Text("{type} {index}: '{template}' in the template, '{project}' in the project",
                       type=Text(TYPE_LABELS.get(attribute_type, attribute_type)), index=index, template=template_name,
                       project=holder.get("name", ""))
            text = one if not text else text + ", " + one
        return text

    def _unmapped_after_move(self, imported: dict, moved: dict[str, set[str]]) -> bool:
        """ Whether every reference the dry run could not map is a Building Material, Surface or Layer reference that
        the template's indexes, given before the import, put in place: the dry run checks the indexes as they are. """
        unmapped = [r for r in imported.get("references", []) if r.get("mappedBy") == "none"]
        if not unmapped or not self.by_index.get():
            return False
        return all(r.get("attributeType") not in ("Line", "Fill") and self._moves_to_template_index(
            r.get("attributeType", ""), self._template_name_at(r.get("attributeType", ""), r.get("sourceIndex")), moved)
            for r in unmapped)

    # ---- the preview: the commands' dry runs ----

    def _run_preview(self, plan: dict, keep_indexes: bool, start: int | None, reindexed: list[str]) -> None:
        """ Fills the Report tab with what Apply would do, from the commands' dry runs, without changing anything. """
        self._clear_report()
        moved = self._moving_names(reindexed) if keep_indexes else {}
        for row, problem in plan["problems"]:
            self._report(named(row["type"], row["name"] or row["template"]), Text(row["decision"]),
                         SKIPPED, problem)
        with self.window.busy(tr("Asking Archicad what Apply would do...")):
            importable = self._preview_imports(plan, moved)
            self._preview_replacements(plan, importable)
            self._preview_deletions(plan)
            self._preview_renames(plan, importable)
            if keep_indexes:
                lines, warnings, _moving = self._index_lines(plan, start)
                for line in lines:
                    self._report(Text("Indexes"), Text("Move to the template's index"), WOULD, line)
                for warning in warnings:
                    self._report(Text("Indexes"), Text("Move to the template's index"), CHECK, warning)

    def _preview_imports(self, plan: dict, moved: dict[str, set[str]]) -> dict[str, set[str]]:
        """ The import and overwrite rows of the preview, from one dry run of ImportAttributesFromProject for every
        type, in the import order, so a Composite finds the lines and fills the same Apply would import first (a dry
        run creates nothing, so only the same call knows them). The names are not per type in one call, so a line or
        fill that only shares its name with an attribute to import counts as imported too; Apply imports it only when
        it was decided on. Returns per type the names that would be in the project after the import. """
        importable: dict[str, set[str]] = {}
        path = self.template_path.get().strip()
        types = [t for t in IMPORT_ORDER if plan["import"].get(t) or plan["overwrite"].get(t)]
        if not types:
            return importable
        answers: dict[str, dict] = {}
        error = "" if path else Text("pick the template file to import from")
        if path:
            names = sorted({n for t in types for n in plan["import"].get(t, set()) | plan["overwrite"].get(t, set())})
            try:
                result = run_tapir("ImportAttributesFromProject", {
                    "projectFilePath": path, "attributeTypes": types, "attributeNames": names,
                    "overwriteExisting": bool(plan["overwrite"]), "referencesByIndex": self.by_index.get(),
                    "dryRun": True})
                answers = dict(zip(types, result.get("attributesByType", [])))
            except ArchicadError as e:
                error = str(e)
        for attribute_type in types:
            label = Text(TYPE_LABELS[attribute_type])
            existing = {a.get("name", "") for a in self.project_attributes.get(attribute_type, [])}
            importable[attribute_type] = set()
            item = answers.get(attribute_type) or {"error": {"message": error or Text("Archicad gave no answer for it")}}
            by_name = {a.get("name"): a for a in item.get("attributes", [])}
            for overwrite, wanted in ((False, plan["import"].get(attribute_type, set())),
                                      (True, plan["overwrite"].get(attribute_type, set()))):
                action = Text("Overwrite from the template") if overwrite else Text("Import from the template")
                for name in sorted(wanted):
                    what = named(attribute_type, name)
                    if not overwrite and name in existing:
                        # Apply imports without overwriting: an attribute of this name stays as it is.
                        importable[attribute_type].add(name)
                        self._report(what, action, WOULD, Text("already in the project, kept as it is"))
                        continue
                    if "error" in item:
                        self._report(what, action, WOULD_FAIL, _error_message(item))
                        continue
                    imported = by_name.get(name)
                    if imported is None:
                        self._report(what, action, WOULD_FAIL, Text("not found in the template file"))
                        continue
                    if imported.get("result") == "failed":
                        details = _error_message(imported)
                        missing = self._unmapped_references(imported)
                        if missing:
                            details += " " + Text("Missing in the project: {references}", references=missing)
                        if self._unmapped_after_move(imported, moved):
                            importable[attribute_type].add(name)
                            self._report(what, action, CHECK, Text(
                                "would be imported once the template's indexes are given; the dry run checks the "
                                "indexes as they are now") + "; " + details)
                        else:
                            self._report(what, action, WOULD_FAIL, details)
                        continue
                    importable[attribute_type].add(name)
                    other = self._index_mismatches(imported, moved)
                    if other:
                        self._report(what, action, CHECK, Text("refers by index to attributes of another name: "
                                                             "{references}", references=other))
                    else:
                        self._report(what, action, WOULD, Text(str(imported.get("result") or "")))
        return importable

    def _preview_replacements(self, plan: dict, importable: dict[str, set[str]]) -> None:
        """ The Delete and Replace rows: a dry run of DeleteAndReplaceAttributes for the replacements already in the
        project; one to be imported first only says whether its import would work. """
        for attribute_type, pairs in plan["replace"].items():
            label = Text(TYPE_LABELS[attribute_type])
            by_name = {a.get("name"): a["attributeId"] for a in self.project_attributes.get(attribute_type, [])}
            items, rows = [], []
            for row, target in pairs:
                what, action = named(attribute_type, row["name"]), Text("Replace with '{target}'", target=target)
                if target in by_name:
                    items.append({"attributeId": row["attributeId"], "replacementAttributeId": by_name[target]})
                    rows.append((row, target))
                elif target in importable.get(attribute_type, set()):
                    self._report(what, action, WOULD, Text("once '{target}' is imported from the template", target=target))
                else:
                    self._report(what, action, WOULD_FAIL, Text("'{target}' would not be imported, see above",
                                                              target=target))
            if not items:
                continue
            try:
                answers = run_tapir("DeleteAndReplaceAttributes", {"attributeType": attribute_type, "attributes": items,
                                                                   "dryRun": True}).get("attributes", [])
            except ArchicadError as e:
                answers = [{"error": {"message": str(e)}}] * len(rows)
            for number, (row, target) in enumerate(rows):
                item = answers[number] if number < len(answers) else {"error": {"message": Text("Archicad gave no answer for it")}}
                what, action = named(attribute_type, row["name"]), Text("Replace with '{target}'", target=target)
                if "error" in item:
                    self._report(what, action, WOULD_FAIL, _error_message(item))
                    continue
                details = Text("{count} element(s) would change", count=len(item.get("elements", [])))
                hotlinked = [e.get("elementId", {}).get("guid", "") for e in item.get("hotlinkElements", [])]
                if hotlinked:
                    details += "; " + Text("{count} element(s) of hotlinked modules keep the old one, replace it in their "
                                         "module files: {guids}", count=len(hotlinked), guids=", ".join(hotlinked))
                warnings = " ".join(item.get("warnings", []))
                if warnings:
                    details += "; " + warnings
                self._report(what, action, CHECK if hotlinked or warnings else WOULD, details)

    def _preview_deletions(self, plan: dict) -> None:
        rows = plan["delete"]
        if not rows:
            return
        try:
            answers = run_tapir("DeleteAttributes", {"attributesToDelete": [
                {"attributeType": r["type"], "attributeId": {"attributeId": r["attributeId"]}} for r in rows],
                "dryRun": True}).get("executionResults", [])
        except ArchicadError as e:
            answers = [{"success": False, "error": {"message": str(e)}}] * len(rows)
        for number, row in enumerate(rows):
            item = answers[number] if number < len(answers) else {"success": False, "error": {"message": Text(
                "Archicad gave no answer for it")}}
            what = named(row["type"], row["name"])
            if item.get("success") is False or "error" in item:
                self._report(what, Text("Delete"), WOULD_FAIL, _error_message(item))
            else:
                self._report(what, Text("Delete"), WOULD, Text("unused") if row["used"] is False else "")

    def _preview_renames(self, plan: dict, importable: dict[str, set[str]]) -> None:
        """ RenameAttributes has no dry run: a new name another attribute of the type keeps, or one the import brings,
        would be refused. """
        leaving = {r["attributeId"]["guid"] for r in plan["delete"]} | {
            row["attributeId"]["guid"] for pairs in plan["replace"].values() for row, _target in pairs}
        renamed = {r["attributeId"]["guid"] for r in plan["rename"]}
        new_names: dict[tuple[str, str], int] = {}
        for row in plan["rename"]:
            key = (row["type"], row["target"])
            new_names[key] = new_names.get(key, 0) + 1
        for row in plan["rename"]:
            what = named(row["type"], row["name"])
            action = Text("Rename to '{target}'", target=row["target"])
            kept = [a for a in self.project_attributes.get(row["type"], []) if a.get("name") == row["target"]
                    and a["attributeId"]["guid"] not in leaving | renamed]
            if kept or row["target"] in importable.get(row["type"], set()) or new_names[(row["type"], row["target"])] > 1:
                self._report(what, action, WOULD_FAIL, Text("another {type} would already be called '{target}'",
                                                          type=Text(TYPE_LABELS[row["type"]]), target=row["target"]))
            else:
                self._report(what, action, WOULD)

    def _apply_replacements(self, plan: dict) -> None:
        for attribute_type, pairs in plan["replace"].items():
            by_name = {a.get("name"): a["attributeId"] for a in self.project_attributes.get(attribute_type, [])}
            items, rows = [], []
            for row, target in pairs:
                what, action = named(attribute_type, row["name"]), Text("Replace with '{target}'", target=target)
                if target not in by_name:
                    self._report(what, action, FAILED, Text("'{target}' is not in the project: its import failed, see "
                                                            "above", target=target))
                    continue
                items.append({"attributeId": row["attributeId"], "replacementAttributeId": by_name[target]})
                rows.append((row, target))
            if not items:
                continue
            try:
                result = run_tapir("DeleteAndReplaceAttributes", {"attributeType": attribute_type, "attributes": items})
                answers = result.get("attributes", [])
            except ArchicadError as e:
                answers = [{"error": {"message": str(e)}}] * len(rows)
            # Read back: an attribute that is still there was not replaced, whatever the answer says.
            after = self._attributes_now(attribute_type)
            after_guids = {a["attributeId"]["guid"]: a for a in after or []}
            after_names = {a.get("name", ""): a for a in after or []}
            for number, (row, target) in enumerate(rows):
                item = answers[number] if number < len(answers) else {
                    "error": {"message": Text("Archicad gave no answer for it")}}
                what, action = named(attribute_type, row["name"]), Text("Replace with '{target}'", target=target)
                warnings = " ".join(item.get("warnings", []))
                if "error" in item:
                    self._report(what, action, FAILED, _error_message(item))
                    continue
                details = Text("{count} element(s) changed", count=len(item.get("elements", [])))
                hotlinked = [e.get("elementId", {}).get("guid", "") for e in item.get("hotlinkElements", [])]
                if hotlinked:
                    details += "; " + Text("{count} element(s) of hotlinked modules keep the old one, replace it in "
                                           "their module files: {guids}", count=len(hotlinked),
                                           guids=", ".join(hotlinked))
                if warnings:
                    details += "; " + warnings
                if after is not None and row["attributeId"]["guid"] in after_guids:
                    self._report(what, action, FAILED, Text("Archicad did not delete it, it is still in the project") +
                                 "; " + details)
                elif after is not None and row["name"] in after_names:
                    kept = after_names[row["name"]]
                    self._report(what, action, PARTLY, Text(
                        "Archicad kept a copy of '{name}' at index {index}, as it could not put '{target}' in every "
                        "place it was used (see the warnings); delete the copy by hand once those places use another "
                        "one", name=row["name"], index=kept.get("index", "?"), target=target) + "; " + details)
                else:
                    self._report(what, action, DONE, details)

    def _still_unused(self, rows: list[dict]) -> list[dict]:
        """ The rows to delete that are still unused now, read again just before the deletion: elements drawn since
        Compare, or a replacement of this Apply, may use them. The others are reported as skipped. """
        types = sorted({r["type"] for r in rows})
        unused = self._read_usage(types)
        views_needed = any(t in ("LayerCombination", "PenTable") for t in types)
        view_usage = self._read_view_usage() if views_needed else {}
        kept = []
        for row in rows:
            used = self._is_used(row["type"], row["attributeId"]["guid"], row["name"], unused, view_usage)
            # Layer Combinations and Operation Profiles are deleted unless a view is known to use them, as at Compare
            if used is False or (row["type"] in NOT_ON_ELEMENTS and used is None):
                kept.append(row)
                continue
            what = named(row["type"], row["name"])
            self._report(what, Text("Delete"), SKIPPED, Text("it is used now") if used else
                         Text("whether it is used now could not be read again, so it was not deleted"))
        return kept

    def _apply_deletions(self, plan: dict) -> None:
        rows = plan["delete"]
        if not rows:
            return
        rows = self._still_unused(rows)
        if not rows:
            return
        try:
            result = run_tapir("DeleteAttributes", {"attributesToDelete": [
                {"attributeType": r["type"], "attributeId": {"attributeId": r["attributeId"]}} for r in rows]})
            answers = result.get("executionResults", [])
        except ArchicadError as e:
            answers = [{"success": False, "error": {"message": str(e)}}] * len(rows)
        after = {t: self._attributes_now(t) for t in {r["type"] for r in rows}}
        for number, row in enumerate(rows):
            item = answers[number] if number < len(answers) else {"success": False, "error": {"message": Text(
                "Archicad gave no answer for it")}}
            what = named(row["type"], row["name"])
            if item.get("success") is False or "error" in item:
                self._report(what, Text("Delete"), FAILED, _error_message(item))
            elif after[row["type"]] is not None and any(
                    a["attributeId"]["guid"] == row["attributeId"]["guid"] for a in after[row["type"]]):
                self._report(what, Text("Delete"), FAILED, Text("Archicad did not delete it, it is still in the project"))
            else:
                self._report(what, Text("Delete"), DONE)

    def _apply_renames(self, plan: dict) -> None:
        rows = plan["rename"]
        if not rows:
            return
        try:
            result = run_tapir("RenameAttributes", {"attributes": [
                {"attributeId": r["attributeId"], "newName": r["target"]} for r in rows]})
            answers = result.get("executionResults", [])
        except ArchicadError as e:
            answers = [{"success": False, "error": {"message": str(e)}}] * len(rows)
        after = {t: self._attributes_now(t) for t in {r["type"] for r in rows}}
        for number, row in enumerate(rows):
            item = answers[number] if number < len(answers) else {"success": False, "error": {"message": Text(
                "Archicad gave no answer for it")}}
            what = named(row["type"], row["name"])
            action = Text("Rename to '{target}'", target=row["target"])
            if item.get("success") is False or "error" in item:
                self._report(what, action, FAILED, _error_message(item))
            elif after[row["type"]] is not None and not any(a.get("name") == row["target"] for a in after[row["type"]]):
                self._report(what, action, FAILED, Text("Archicad did not keep the new name"))
            else:
                self._report(what, action, DONE)

    # ---- the template's indexes ----

    def _reindex(self, attribute_type: str, moves: list[tuple[dict, int]]) -> list[dict]:
        """ Moves each attribute (by its attributeId) to its new index in one call; one answer per move. """
        highest = max(index for _attribute_id, index in moves)
        parameters = {"maxPlaceholders": max(1000, highest + 10)}
        try:
            if attribute_type == "Layer":
                parameters["layers"] = [{"attributeId": i, "newIndex": n} for i, n in moves]
                answers = run_tapir("ReindexLayers", parameters).get("layers", [])
            else:
                parameters["attributeType"] = attribute_type
                parameters["attributes"] = [{"attributeId": i, "newIndex": n} for i, n in moves]
                answers = run_tapir("ReindexAttributes", parameters).get("attributes", [])
        except ArchicadError as e:
            return [{"error": {"message": str(e)}}] * len(moves)
        missing = {"error": {"message": Text("Archicad gave no answer for it")}}
        return list(answers[:len(moves)]) + [missing] * (len(moves) - len(answers))

    def _apply_template_indexes(self, start: int | None, leaving: set[str], final: bool, types: list[str]) -> None:
        """ Gives the attributes of the given types that have a name of the template the template's index. The
        attributes in the way first move to free indexes from start on (None: "auto", above the highest index of
        the project and the template), never to one of the template's indexes, which a later import may want.
        Before the import (final False) the attributes that leave later are left alone, and an index one of them
        holds waits for the second pass, after the import. """
        for attribute_type in types:
            label = Text(TYPE_LABELS[attribute_type])
            template = self.template_indexes.get(attribute_type)
            if not template:
                if final:
                    self._report(label, Text("Move to the template's index"), SKIPPED,
                                 Text("the template's indexes of this type were not read (open the template in a "
                                      "second Archicad for Layers, Surfaces and Building Materials)"))
                continue
            attributes = self._attributes_now(attribute_type)
            if attributes is None:
                self._report(label, Text("Move to the template's index"), FAILED,
                             Text("the attributes could not be read"))
                continue
            targets: dict[str, tuple[dict, int]] = {}
            for attribute in attributes:
                guid = attribute["attributeId"]["guid"]
                index = template.get(attribute.get("name", ""))
                if guid in leaving or index is None or index == attribute.get("index"):
                    continue
                if index < LOWEST_INDEX_TO_MOVE:
                    if final:
                        self._report(named(attribute_type, attribute.get("name", "")),
                                     Text("Move to the template's index"), SKIPPED, Text("index 1 is left alone"))
                    continue
                targets[guid] = (attribute, index)
            held_by_leaving = {a.get("index") for a in attributes if a["attributeId"]["guid"] in leaving}
            targets = {g: t for g, t in targets.items() if t[1] not in held_by_leaving}
            wanted = {index for _attribute, index in targets.values()}
            if not targets:
                continue
            in_the_way = [a for a in attributes if a.get("index") in wanted]
            taken = {a.get("index") for a in attributes} | wanted | set(template.values())
            moves_out, next_index = [], self._free_start(attributes, template, start)
            for attribute in in_the_way:
                while next_index in taken:
                    next_index += 1
                moves_out.append((attribute, next_index))
                taken.add(next_index)
            new_ids: dict[str, dict] = {}
            stuck: dict[int, str] = {}
            if moves_out:
                answers = self._reindex(attribute_type, [(a["attributeId"], n) for a, n in moves_out])
                for (attribute, index), answer in zip(moves_out, answers):
                    guid = attribute["attributeId"]["guid"]
                    name = attribute.get("name", "")
                    if "error" in answer:
                        stuck[attribute.get("index")] = name
                        self._report(named(attribute_type, name), Text("Move out of the way to index {index}",
                                                                       index=index), FAILED, _error_message(answer))
                        continue
                    new_ids[guid] = answer.get("attributeId", attribute["attributeId"])
                    if guid not in targets:
                        self._report(named(attribute_type, name), Text("Move out of the way to index {index}",
                                                                       index=index), DONE,
                                     Text("from index {old}", old=attribute.get("index")))
            moves_in = []
            for guid, (attribute, index) in sorted(targets.items(), key=lambda item: item[1][1]):
                name = attribute.get("name", "")
                if guid in new_ids or guid not in {a["attributeId"]["guid"] for a, _n in moves_out}:
                    if index in stuck:
                        self._report(named(attribute_type, name), Text("Move to the template's index {index}",
                                                                       index=index), FAILED,
                                     Text("'{other}' holds that index and could not be moved", other=stuck[index]))
                        continue
                    moves_in.append((attribute, new_ids.get(guid, attribute["attributeId"]), index))
            if not moves_in:
                continue
            answers = self._reindex(attribute_type, [(attribute_id, index) for _a, attribute_id, index in moves_in])
            # Read back where each one is now.
            after = {a.get("name", ""): a.get("index") for a in self._attributes_now(attribute_type) or []}
            for (attribute, _attribute_id, index), answer in zip(moves_in, answers):
                name = attribute.get("name", "")
                action = Text("Move to the template's index {index}", index=index)
                if "error" in answer:
                    self._report(named(attribute_type, name), action, FAILED, _error_message(answer))
                elif after.get(name) != index:
                    self._report(named(attribute_type, name), action, FAILED, Text("Archicad has it at index {now}",
                                                                                   now=after.get(name, "?")))
                else:
                    warnings = " ".join(answer.get("warnings", []))
                    self._report(named(attribute_type, name), action, DONE,
                                 Text("from index {old}", old=attribute.get("index")) +
                                 (f"; {warnings}" if warnings else ""))

    # ---- properties ----

    def read_properties(self) -> None:
        with self.window.busy(tr("Reading the custom properties...")):
            properties = run_tapir("GetAllProperties", {"propertyTypes": ["Custom"], "includeAvailability": False})
        self.properties = sorted(properties.get("properties", []),
                                 key=lambda p: (p.get("propertyGroupName", "").casefold(), p.get("propertyName", "").casefold()))
        labels = [self._property_label(p) for p in self.properties]
        self.source_property_box.configure(values=labels)
        self.target_property_box.configure(values=labels)
        self.window.set_status(tr("{count} custom properties.", count=len(self.properties)), "ok")

    @staticmethod
    def _property_label(prop: dict) -> str:
        return f"{prop.get('propertyGroupName', '')} / {prop.get('propertyName', '')} ({prop.get('propertyValueType', '')})"

    def move_property_values(self) -> None:
        source_index, target_index = self.source_property_box.current(), self.target_property_box.current()
        if source_index < 0 or target_index < 0:
            self.window.set_status(tr("Read the properties and pick both of them first."), "warning")
            return
        if source_index == target_index:
            self.window.set_status(tr("Pick two different properties."), "warning")
            return
        source, target = self.properties[source_index], self.properties[target_index]
        if not target.get("propertyIsEditable", True) or target.get("isExpressionBased"):
            self.window.set_status(tr("The new property cannot be written: it is not editable or has an expression."),
                                   "error")
            return
        # The values are moved in their own types (GetTypedPropertyValuesOfElements, the official
        # SetPropertyValuesOfElements), not as display texts, so a number keeps every decimal whatever the
        # project's units. A text cannot go into a number, nor a length into an area: only the same kind.
        kinds = [(p.get("propertyValueType"), p.get("propertyCollectionType"), p.get("propertyMeasureType"))
                 for p in (source, target)]
        if kinds[0] != kinds[1]:
            self.window.set_status(tr("The two properties hold different kinds of values ({source} and {target}); "
                                      "pick a new property of the same kind.",
                                      source=_property_kind(source), target=_property_kind(target)), "error")
            return
        to_target_option = _option_map(source, target)
        with self.window.busy(tr("Reading the values of every element...")):
            elements = run_tapir("GetAllElements").get("elements", [])
            moves, kept, unmovable, missing_options = [], 0, [], {}
            for chunk in batched(elements):
                values = run_tapir("GetTypedPropertyValuesOfElements", {
                    "elements": chunk, "properties": [{"propertyId": source["propertyId"]},
                                                      {"propertyId": target["propertyId"]}]}
                                   ).get("propertyValuesForElements", [])
                if len(values) != len(chunk):
                    # Elements whose values were not answered may hold a value: the old property must stay.
                    unmovable += [e["elementId"].get("guid", "") for e in chunk[len(values):]]
                for element, item in zip(chunk, values):
                    guid = element["elementId"].get("guid", "")
                    pair = item.get("propertyValues", [])
                    if "error" in item or not pair or "error" in pair[0]:
                        # The old value could not be read, so it may be one of the element's own.
                        unmovable.append(guid)
                        continue
                    old = pair[0].get("propertyValue", {})
                    if pair[0].get("isDefault", True) or old.get("status") != "normal":
                        # The default, not available, or set to Undefined: nothing of its own to move.
                        continue
                    if len(pair) != 2 or "error" in pair[1] or pair[1].get("propertyValue", {}).get("status") not in (
                            "normal", "userUndefined"):
                        # A value of its own that the new property cannot take (not available for the element's
                        # classification): it is not moved, so the old property must stay.
                        unmovable.append(guid)
                        continue
                    value = _target_value(old, to_target_option)
                    if value is None:
                        # An option the new property does not have.
                        unmovable.append(guid)
                        for option in _missing_options(old, to_target_option):
                            missing_options[option] = missing_options.get(option, 0) + 1
                        continue
                    new = pair[1].get("propertyValue", {})
                    if new.get("status") == "normal" and new.get("value") == value["value"]:
                        continue
                    if not pair[1].get("isDefault", True) and new.get("status") == "normal" \
                            and not self.overwrite_values.get():
                        kept += 1
                        continue
                    moves.append({"elementId": element["elementId"], "propertyId": target["propertyId"],
                                  "propertyValue": value})
        source_name, target_name = source.get("propertyName", ""), target.get("propertyName", "")
        what = f"{source_name} -> {target_name}"
        options_note = Text("'{target}' has no option {options}, so the elements with it keep their value in the old "
                          "property.", target=target_name,
                          options=", ".join(f"'{o}' ({n})" for o, n in missing_options.items())) if missing_options else ""
        if not moves:
            message = tr("No element has a value of its own in the old property to move.")
            if kept:
                message += " " + tr("{count} kept their value in the new one.", count=kept)
            if unmovable:
                message += " " + tr("{count} cannot take the new one.", count=len(unmovable))
            if options_note:
                message += f" {options_note}"
            self.window.set_status(message, "warning")
            if not self.delete_property.get() or kept or unmovable:
                return
        message = tr("{count} element(s) get the value of '{source}' in '{target}'.", count=len(moves),
                     source=source_name, target=target_name)
        if kept:
            message += "\n" + tr("{count} element(s) already have a value in the new property and keep it.", count=kept)
        if unmovable:
            message += "\n" + tr("{count} element(s) have a value in the old property that cannot be moved, as the new "
                                 "property is not available for them or could not be read; they keep it, e.g. {guids}",
                                 count=len(unmovable), guids=", ".join(unmovable[:5]))
        if options_note:
            message += f"\n{options_note}"
        if self.delete_property.get():
            message += "\n\n" + (tr("Then '{name}' is deleted, if every value was moved.", name=source_name)
                                 if not unmovable and not kept else
                                 tr("'{name}' is kept, as not every value is moved.", name=source_name))
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message + "\n\n" + tr("Apply?")):
            return
        self.tabs.select(self.report_tab)
        if unmovable:
            self._report(Text("Property {what}", what=what), Text("Move values"), SKIPPED,
                         Text("{count} element(s) keep their value in the old property, as the new property is not "
                              "available for them or could not be read: {guids}", count=len(unmovable),
                              guids=", ".join(unmovable)) + (" " + options_note if options_note else ""))
        failures = []
        with self.window.busy(tr("Writing the values...")):
            for chunk in batched(moves):
                # Archicad's own command takes the typed values read above.
                results = run_command("SetPropertyValuesOfElements", {"elementPropertyValues": chunk}).get(
                    "executionResults", [])
                failures += _errors_of(results)
            details = Text("{moved} of {total} value(s) moved", moved=len(moves) - len(failures), total=len(moves))
            if failures:
                details += "; " + Text("first error: {error}", error=failures[0])
            self._report(Text("Property {what}", what=what), Text("Move values"), FAILED if failures else DONE, details)
            if self.delete_property.get() and not failures and not kept and not unmovable:
                result = run_tapir("DeletePropertyDefinitions", {"propertyIds": [{"propertyId": source["propertyId"]}]})
                errors = _errors_of(result.get("executionResults", []))
                self._report(Text("Property {what}", what=source_name), Text("Delete"), FAILED if errors else DONE,
                             errors[0] if errors else "")
            elif self.delete_property.get():
                self._report(Text("Property {what}", what=source_name), Text("Delete"), SKIPPED,
                             Text("Not every value was moved, so the property is kept."))
        if self.delete_property.get():
            self.read_properties()
        self.window.set_status(tr("Done. See the Report tab."), "warning" if failures else "ok")

    # ---- classifications ----

    @staticmethod
    def _system_label(system: dict) -> str:
        return f"{system.get('name', '')} {system.get('version', '')}".strip()

    def read_systems(self) -> None:
        with self.window.busy(tr("Reading the classification systems...")):
            self.systems = run_tapir("GetAllClassificationSystems").get("classificationSystems", [])
        labels = [self._system_label(s) for s in self.systems]
        self.source_system_box.configure(values=labels)
        self.target_system_box.configure(values=labels)
        self.window.set_status(tr("{count} classification system(s).", count=len(self.systems)), "ok")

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
            self.window.set_status(tr("Read the systems and pick both of them first."), "warning")
            return
        if source_index == target_index:
            self.window.set_status(tr("Pick two different systems."), "warning")
            return
        source, target = self.systems[source_index], self.systems[target_index]
        source_name, target_name = source.get("name", ""), target.get("name", "")
        with self.window.busy(tr("Reading the classification items...")):
            source_items = self._flatten(run_command("GetAllClassificationsInSystem", {
                "classificationSystemId": source["classificationSystemId"]}).get("classificationItems", []), [])
            target_items = self._flatten(run_command("GetAllClassificationsInSystem", {
                "classificationSystemId": target["classificationSystemId"]}).get("classificationItems", []), [])
            by_id = {i.get("id", ""): i for i in target_items if i.get("id")}
            # Names repeat in different branches ("Other", "General"): a name only matches when one item has it.
            by_name: dict[str, list[dict]] = {}
            for i in target_items:
                if i.get("name"):
                    by_name.setdefault(i["name"].casefold(), []).append(i)
            elements_of = []
            if source_items:
                elements_of = run_tapir("GetElementsByClassification", {"classificationItemIds": [
                    {"classificationItemId": i["classificationItemId"]} for i in source_items]}
                                        ).get("elementsOfClassificationItems", [])
        moves, unmatched, ambiguous, by_name_matches, unread, matched_items = [], [], [], [], [], 0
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
                candidates = by_name.get(item.get("name", "").casefold(), [])
                if len(candidates) > 1:
                    # Several items of the new system have this name: which one is meant is not guessed.
                    ambiguous.append((item, len(elements), [c.get("id", "") for c in candidates]))
                    continue
                if candidates:
                    match = candidates[0]
                    by_name_matches.append((item, match))
            if match is None:
                unmatched.append((item, len(elements)))
                continue
            matched_items += 1
            for element in elements:
                moves.append({"elementId": element["elementId"], "classificationId": {
                    "classificationSystemId": target["classificationSystemId"],
                    "classificationItemId": match["classificationItemId"]}})
        if not moves and not unmatched and not ambiguous and not unread:
            self.window.set_status(tr("No element is classified in {system}.", system=source_name), "warning")
            return
        message = tr("{count} element(s) of {items} item(s) of {source} get the item of the same ID in {target}.",
                     count=len(moves), items=matched_items, source=source_name, target=target_name)
        if by_name_matches:
            message += "\n\n" + tr("{count} of these item(s) have no item of the same ID and get the one of the same "
                                   "name, e.g. {items}", count=len(by_name_matches),
                                   items=", ".join(f"{i.get('id', '')} {i.get('name', '')} -> {m.get('id', '')}"
                                                   for i, m in by_name_matches[:5]))
        if unmatched:
            message += "\n\n" + tr("{count} item(s) have no match and are left alone, e.g. {items}", count=len(unmatched),
                                   items=", ".join(f"{i.get('id', '')} {i.get('name', '')} ({n})" for i, n in unmatched[:5]))
        if ambiguous:
            message += "\n\n" + tr("{count} item(s) have no item of the same ID, and their name is that of several items "
                                   "of {target}, so they are left alone, e.g. {items}", count=len(ambiguous),
                                   target=target_name,
                                   items=", ".join(f"{i.get('id', '')} {i.get('name', '')} ({n}): {', '.join(c)}"
                                                   for i, n, c in ambiguous[:5]))
        if unread:
            message += "\n\n" + tr("The elements of {count} item(s) could not be read and are left alone, e.g. {items}",
                                   count=len(unread),
                                   items=", ".join(f"{i.get('id', '')} {i.get('name', '')}" for i in unread[:5]))
        if self.delete_system.get():
            message += "\n\n" + (tr("Then {system} is deleted, if every element was moved.", system=source_name)
                                 if not unmatched and not ambiguous and not unread else
                                 tr("{system} is kept, as not every element can be moved.", system=source_name))
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message + "\n\n" + tr("Apply?")):
            return
        self.tabs.select(self.report_tab)
        for item, count in unmatched:
            self._report(Text("Classification {item}", item=f"{item.get('id', '')} {item.get('name', '')}"),
                         Text("Move elements"), SKIPPED,
                         Text("{count} element(s); no item of the same ID in {system}", count=count, system=target_name))
        for item, count, candidates in ambiguous:
            self._report(Text("Classification {item}", item=f"{item.get('id', '')} {item.get('name', '')}"),
                         Text("Move elements"), SKIPPED,
                         Text("{count} element(s); no item of the same ID in {system}, and several of the same name: "
                              "{ids}", count=count, system=target_name, ids=", ".join(candidates)))
        for item in unread:
            self._report(Text("Classification {item}", item=f"{item.get('id', '')} {item.get('name', '')}"),
                         Text("Move elements"), FAILED, Text("its elements could not be read, so they keep it"))
        failures = []
        with self.window.busy(tr("Classifying the elements...")):
            for chunk in batched(moves):
                results = run_tapir("SetClassificationsOfElements", {"elementClassifications": chunk}).get(
                    "executionResults", [])
                failures += _errors_of(results)
            details = Text("{moved} of {total} element(s) moved", moved=len(moves) - len(failures), total=len(moves))
            if failures:
                details += "; " + Text("first error: {error}", error=failures[0])
            self._report(Text("Classification {item}", item=f"{source_name} -> {target_name}"), Text("Move elements"),
                         FAILED if failures else DONE, details)
            for item, match in by_name_matches:
                self._report(Text("Classification {item}", item=f"{item.get('id', '')} {item.get('name', '')}"),
                             Text("Move elements"), FAILED if failures else DONE,
                             Text("matched by its name to {item}", item=f"{match.get('id', '')} {match.get('name', '')}"))
            if self.delete_system.get() and not failures and not unmatched and not ambiguous and not unread:
                result = run_tapir("DeleteClassificationSystems", {"classificationSystemIds": [
                    {"classificationSystemId": source["classificationSystemId"]}]})
                errors = _errors_of(result.get("executionResults", []))
                self._report(Text("Classification system {system}", system=source_name), Text("Delete"),
                             FAILED if errors else DONE, errors[0] if errors else "")
        if self.delete_system.get():
            self.read_systems()
        self.window.set_status(tr("Done. See the Report tab."), "warning" if failures else "ok")

    # ---- start ----

    def start(self) -> None:
        if self.state:
            self._restore(self.state)
            self.state = None
            return
        info = run_tapir("GetProjectInfo")
        self.project_name = UNTITLED if info.get("isUntitled") else info.get("projectName") or UNTITLED
        saved = self._saved()
        if saved:
            self._load_options(saved)
            self.window.set_status(tr("Decisions saved for this project were found; press Compare to go on with them."),
                                   "ok")
        self.other_box.configure(values=[tr("(none)")])
        self.other_box.current(0)
        self.read_properties()
        self.read_systems()


# The German texts of the window, the messages and the report, by their English text.
GERMAN = {
    # attribute types
    "Line Types": "Linientypen",
    "Fill Types": "Schraffurtypen",
    "Surfaces": "Oberflächen",
    "Building Materials": "Baustoffe",
    "Composites": "Mehrschichtige Bauteile",
    "Profiles": "Profile",
    "Layers": "Ebenen",
    "Layer Combinations": "Ebenenkombinationen",
    "Pen Sets": "Stiftsätze",
    "Zone Categories": "Zonenkategorien",
    "Operation Profiles": "Betriebsprofile",
    "MEP Systems": "MEP-Systeme",
    # what the template has
    "same": "gleich",
    "similar": "ähnlich",
    "none": "keine",
    "template only": "nur Vorlage",
    "template not read": "Vorlage nicht gelesen",
    "(without prefix)": "(ohne Präfix)",
    "(close name)": "(ähnlicher Name)",
    # decisions
    "Keep": "Behalten",
    "Take template": "Aus Vorlage übernehmen",
    "Replace with": "Ersetzen durch",
    "Delete": "Löschen",
    "Rename (prefix)": "Umbenennen (Präfix)",
    "Import": "Importieren",
    "Leave out": "Nicht übernehmen",
    " (from the template)": " (aus der Vorlage)",
    " (suggested)": " (vorgeschlagen)",
    # results
    "done": "erledigt",
    "partly": "teilweise",
    "failed": "fehlgeschlagen",
    "skipped": "übersprungen",
    "would be done": "würde ausgeführt",
    "would fail": "würde fehlschlagen",
    "check": "prüfen",
    "yes": "ja",
    "no": "nein",
    # the window
    "Compares the attributes of this project with a template and applies your decisions in one go. Pick the "
    "template, press Compare, set a decision for each row (select several rows to set them at once), then Apply. "
    "Nothing changes before you confirm the list of changes.":
        "Vergleicht die Attribute dieses Projekts mit einer Vorlage und setzt Ihre Entscheidungen in einem Durchgang "
        "um. Vorlage wählen, Vergleichen klicken, je Zeile eine Entscheidung festlegen (mehrere Zeilen lassen sich "
        "gemeinsam markieren), dann Anwenden. Das Projekt ändert sich erst, wenn Sie die Liste der Änderungen "
        "bestätigen.",
    "Keep on top": "Immer im Vordergrund",
    "Export...": "Exportieren...",
    "Read from Excel...": "Aus Excel lesen...",
    "Save decisions": "Entscheidungen speichern",
    "Apply...": "Anwenden...",
    "Preview": "Vorschau",
    "Compare": "Vergleichen",
    "Template": "Vorlage",
    "Template file:": "Vorlagendatei:",
    "Browse...": "Durchsuchen...",
    "Language:": "Sprache:",
    "Like Archicad": "Wie Archicad",
    "Template open in:": "Vorlage geöffnet im Archicad:",
    "Find": "Suchen",
    "Match names without an office prefix (the text before \" | \", before \", \" when it is shorter than the "
    "rest, a short first word in capitals, or these, separated by ;):":
        "Büro-Präfixe beim Vergleich ignorieren (Text vor „ | “, vor „, “ wenn er kürzer als der Rest ist, ein "
        "kurzes erstes Wort in Großbuchstaben wie „MW“, oder diese Präfixe, getrennt durch ;):",
    "Archicad reads Layers, Surfaces, Building Materials and MEP Systems only from an open project. To compare them "
    "too, and to know their indexes in the template, open the template in a second Archicad with Tapir and pick it "
    "here; the file above is still used to import the other attribute types. A match without a prefix is only ever "
    "similar. Suggest decisions replaces an attribute only by one whose name differs in case, spaces or separators; "
    "for one found without a prefix or by a close name you pick the replacement yourself. Names with other numbers "
    "are never similar.":
        "Ebenen, Oberflächen, Baustoffe und MEP-Systeme liest Archicad nur aus einem geöffneten Projekt. Damit auch "
        "diese Typen verglichen werden und ihr Index aus der Vorlage bekannt ist, die Vorlage in einem zweiten "
        "Archicad mit Tapir öffnen und hier auswählen. Die anderen Attributtypen werden weiter aus der Vorlagendatei "
        "oben importiert. Ein Treffer nach Weglassen des Präfixes gilt immer nur als ähnlich. Entscheidungen "
        "vorschlagen ersetzt ein Attribut nur durch eines, dessen Name sich in Groß-/Kleinschreibung, Leerzeichen "
        "oder Trennzeichen unterscheidet; für einen Treffer ohne Präfix oder einen ähnlichen Namen wählen Sie den "
        "Ersatz selbst. Namen mit anderen Zahlen sind nie ähnlich.",
    "Attributes": "Attribute",
    "Type:": "Typ:",
    "All types": "Alle Typen",
    "Template has:": "Vorlage hat:",
    "Anything": "Alles",
    "Name:": "Name:",
    "Only rows to decide": "Nur Zeilen ohne Entscheidung",
    "Project attribute": "Projektattribut",
    "Type": "Typ",
    "Index": "Index",
    "Used": "Verwendet",
    "Template has": "Vorlage hat",
    "Template attribute": "Vorlagenattribut",
    "Template index": "Index in der Vorlage",
    "Decision": "Entscheidung",
    "Replacement / new name": "Ersatz / neuer Name",
    "Folder": "Ordner",
    "GUID": "GUID",
    "Decision for the selected rows": "Entscheidung für die ausgewählten Zeilen",
    "Replacement / new name:": "Ersatz / neuer Name:",
    "Set": "Festlegen",
    "Prefix for Rename of several rows:": "Präfix beim Umbenennen mehrerer Zeilen:",
    "Own - ": "Eigen - ",
    "Suggest decisions": "Entscheidungen vorschlagen",
    "Keep references by index: imported Composites, Profiles and Layer Combinations refer to the Building Material, "
    "Surface and Layer of the same index (only when project and template come from the same template, or with the "
    "next option)":
        "Verweise über den Index zuordnen: Importierte Mehrschichtige Bauteile, Profile und Ebenenkombinationen "
        "verwenden den Baustoff, die Oberfläche und die Ebene mit demselben Index. Nur sinnvoll, wenn Projekt und "
        "Vorlage auf derselben Vorlage beruhen oder die nächste Option aktiv ist.",
    "Give the template's attributes the template's index, and move the project's attributes in their way to free "
    "indexes from:":
        "Attribute der Vorlage auf ihren Original-Index setzen; Projektattribute, die diesen Index belegen, wandern "
        "auf freie Indizes ab:",
    "Properties": "Eigenschaften",
    "Moves the values of an old custom property to another property, for every element that has a value of its own "
    "in the old one, before the old property is deleted. Archicad cannot do that when it deletes a property.":
        "Überträgt die Werte einer eigenen Eigenschaft in eine andere, bevor die alte gelöscht wird. Betroffen sind "
        "alle Elemente, die in der alten Eigenschaft einen eigenen Wert haben. Der Eigenschaften-Manager kann das "
        "beim Löschen nicht.",
    "Move the values of:": "Werte übertragen von:",
    "to:": "nach:",
    "Overwrite values the elements already have in the new property":
        "Vorhandene Werte in der neuen Eigenschaft überschreiben",
    "Delete the old property when every value was moved":
        "Alte Eigenschaft löschen, sobald alle Werte übertragen sind",
    "Read properties": "Eigenschaften lesen",
    "Move values...": "Werte übertragen...",
    "Classifications": "Klassifizierungen",
    "Classifies every element of an old classification system with the item of the same ID in a new system, for "
    "example from Archicad Classification 26 to 28. Import the new system first (Classification Manager > Import). "
    "Items without an item of the same ID are listed and left alone.":
        "Weist jedem Element eines alten Klassifizierungssystems die Position mit derselben ID im neuen System zu, "
        "etwa von „ARCHICAD Klassifizierung - 26“ nach „- 28“. Das neue System vorher im Klassifizierungs-Manager "
        "importieren. Positionen ohne passende ID werden aufgelistet und bleiben unverändert.",
    "From the system:": "Vom System:",
    "to the system:": "in das System:",
    "Match an item without the same ID by its name": "Positionen ohne passende ID über den Namen zuordnen",
    "Delete the old system when every element was moved":
        "Altes System löschen, sobald alle Elemente übertragen sind",
    "Read systems": "Systeme lesen",
    "Move elements...": "Elemente übertragen...",
    "Report": "Bericht",
    "What": "Was",
    "Action": "Aktion",
    "Result": "Ergebnis",
    "Details": "Details",
    "Pick the template": "Vorlage wählen",
    "Archicad template or project": "Archicad-Vorlage oder -Projekt",
    "All files": "Alle Dateien",
    # the template
    "Looking for other running Archicads...": "Weitere laufende Archicads werden gesucht ...",
    "Found {count} other Archicad(s) with Tapir.": "Weitere Archicads mit Tapir gefunden: {count}.",
    "No other Archicad with Tapir is running.": "Kein weiteres Archicad mit Tapir gefunden.",
    "The Archicad on port {port} does not answer: {error}": "Das Archicad auf Port {port} antwortet nicht: {error}",
    "{command} failed in the Archicad on port {port}: {error}":
        "{command} ist im Archicad auf Port {port} fehlgeschlagen: {error}",
    "{command} in the Archicad on port {port}: {error}": "{command} im Archicad auf Port {port}: {error}",
    "{type} of the open template: {error}": "{type} der geöffneten Vorlage: {error}",
    "{type} of {path}: {error}": "{type} von {path}: {error}",
    # comparing
    "Pick the template file first (or a second Archicad that has it open).":
        "Wählen Sie zuerst die Vorlagendatei (oder ein zweites Archicad, in dem sie geöffnet ist).",
    "The template file does not exist: {path}": "Die Vorlagendatei gibt es nicht: {path}",
    "The template file is the project that is open in this Archicad: pick the template's file (.tpl or .pln) "
    "instead.":
        "Die Vorlagendatei ist das Projekt, das in diesem Archicad geöffnet ist: stattdessen die Datei der Vorlage "
        "(.tpl oder .pln) wählen.",
    "Reading the project's attributes...": "Attribute des Projekts werden gelesen ...",
    "Reading which attributes are used...": "Verwendete Attribute werden ermittelt ...",
    "Reading the template's attributes...": "Attribute der Vorlage werden gelesen ...",
    "Compared {count} rows.": "{count} Zeilen verglichen.",
    "{count} of them are similar without an office prefix.":
        "{count} davon sind nach Weglassen des Büro-Präfixes ähnlich.",
    "{count} saved decision(s) restored.": "{count} gespeicherte Entscheidung(en) wiederhergestellt.",
    "{count} decision(s) of this session kept.": "{count} Entscheidung(en) dieser Sitzung beibehalten.",
    "{count} decision(s) no longer fit the comparison and are back to the default (the palette's output lists them).":
        "{count} Entscheidung(en) passen nicht mehr zum Vergleich und sind wieder auf dem Standard (vollständige "
        "Liste in der Ausgabe der Tapir-Palette).",
    "Decision back to the default: {line}": "Entscheidung wieder auf dem Standard: {line}",
    "not in the comparison": "nicht im Vergleich",
    "Not read from the template: {types}.": "Nicht aus der Vorlage gelesen: {types}.",
    "Skipping {type}: {error}": "{type} übersprungen: {error}",
    "Which attributes are used could not be read: {error}":
        "Welche Attribute verwendet werden, konnte nicht gelesen werden: {error}",
    "The views of the View Map could not be read: {error}":
        "Die Ansichten der Ansichtsmappe konnten nicht gelesen werden: {error}",
    "The settings of the views could not be read: {error}":
        "Die Einstellungen der Ansichten konnten nicht gelesen werden: {error}",
    "The settings of some views could not be read, so the use of Layer Combinations and Pen Sets is not known.":
        "Die Einstellungen einiger Ansichten konnten nicht gelesen werden, daher ist die Verwendung der "
        "Ebenenkombinationen und Stiftsätze nicht bekannt.",
    "{type}: Archicad counts {archicad} used, the check {checked}, so their use is shown as not known":
        "{type}: Archicad zählt {archicad} verwendete, die Prüfung {checked}, daher wird ihre Verwendung als "
        "unbekannt angezeigt",
    # conflicting decisions, usage read again
    "did you mean {names}?": "meinten Sie {names}?",
    "'{target}' is deleted in the same Apply; keep it, or pick another replacement":
        "'{target}' wird beim selben Anwenden gelöscht; behalten Sie es oder wählen Sie einen anderen Ersatz",
    "'{name}' and '{target}' would replace each other; keep one of them":
        "'{name}' und '{target}' würden einander ersetzen; behalten Sie eines davon",
    "'{target}' is itself replaced with '{further}' in the same Apply; pick '{further}' as the replacement, or keep "
    "'{target}'":
        "'{target}' wird beim selben Anwenden selbst durch '{further}' ersetzt; wählen Sie '{further}' als Ersatz "
        "oder behalten Sie '{target}'",
    "it is used now": "wird inzwischen verwendet",
    "whether it is used now could not be read again, so it was not deleted":
        "ob es inzwischen verwendet wird, konnte nicht erneut gelesen werden, daher nicht gelöscht",
    # the list
    "{shown} of {total} rows shown, {decided} change(s) decided":
        "{shown} von {total} Zeilen angezeigt, {decided} Änderung(en) festgelegt",
    ", {count} import(s) suggested": ", {count} Import(e) vorgeschlagen",
    "The selection holds rows of the project and rows only the template has: select only one kind to set a decision.":
        "Die Auswahl enthält Zeilen des Projekts und Zeilen, die es nur in der Vorlage gibt: für eine Entscheidung "
        "nur eine der beiden Arten auswählen.",
    "Select the rows first.": "Wählen Sie zuerst die Zeilen aus.",
    "Not set: {line}": "Nicht festgelegt: {line}",
    "{set} row(s) set, {not_set} not: {first}": "{set} Zeile(n) festgelegt, {not_set} nicht: {first}",
    "{count} row(s) set to {decision}.": "{count} Zeile(n) auf {decision} gesetzt.",
    "'{decision}' is no decision": "'{decision}' ist keine Entscheidung",
    "the attribute is only in the template; Import or Leave out":
        "Attribut gibt es nur in der Vorlage: Importieren oder Nicht übernehmen wählen",
    "Archicad cannot import {type} from a file": "Archicad kann {type} nicht aus einer Datei importieren",
    "the attribute is in the project; Import is for rows only the template has":
        "Attribut ist schon im Projekt; Importieren gilt nur für Attribute, die es nur in der Vorlage gibt",
    "the template has no attribute to take": "Die Vorlage hat kein passendes Attribut",
    "Archicad cannot import {type} from a file; use Replace with an attribute of the project":
        "Archicad kann {type} nicht aus einer Datei importieren; stattdessen „Ersetzen durch“ mit einem Attribut "
        "des Projekts wählen",
    "Archicad cannot replace {type}; the names differ, so only Keep, Rename or Delete":
        "Archicad kann {type} nicht per Löschen und Ersetzen tauschen; da die Namen abweichen, bleiben Behalten, "
        "Umbenennen oder Löschen",
    "pick the template file to import from": "wählen Sie die Vorlagendatei, aus der importiert wird",
    "Archicad cannot replace {type} when it deletes them": "Archicad kann {type} beim Löschen nicht ersetzen",
    "pick another attribute as the replacement": "wählen Sie ein anderes Attribut als Ersatz",
    "'{target}' is neither in the project nor importable from the template":
        "'{target}' ist weder im Projekt noch aus der Vorlage importierbar",
    "it is used (or its use is not known) and Archicad cannot replace it: delete it by hand":
        "Wird verwendet (oder Verwendung unbekannt) und lässt sich nicht ersetzen: im Attribut-Manager von Hand "
        "löschen",
    "it is used (or its use is not known): pick a replacement":
        "Wird verwendet (oder Verwendung unbekannt): Ersatz wählen",
    "type a prefix or a new name": "geben Sie ein Präfix oder einen neuen Namen ein",
    "the project already has {type} named '{target}'": "im Projekt gibt es schon {type} mit dem Namen „{target}“",
    "Suggested {count} decision(s). Check them before you apply them.":
        "{count} Entscheidung(en) vorgeschlagen. Prüfen Sie sie, bevor Sie sie anwenden.",
    # saving, exporting, reading back
    "Compare first.": "Zuerst vergleichen.",
    "Saved {count} decision(s) to {path}.": "{count} Entscheidung(en) in {path} gespeichert.",
    "The saved decisions in {path} could not be read: {error}":
        "Die gespeicherten Entscheidungen in {path} konnten nicht gelesen werden: {error}",
    "Export the comparison and the report": "Vergleich und Bericht exportieren",
    "Exported to {file}.": "Nach {file} exportiert.",
    "Read the decisions from an exported workbook": "Die Entscheidungen aus einer exportierten Arbeitsmappe lesen",
    "{file} could not be read: {error}": "{file} konnte nicht gelesen werden: {error}",
    "{file} has no rows.": "{file} hat keine Zeilen.",
    "{file} has no Decision column, or no GUID or Type and name columns: is it an export of this script?":
        "{file} hat keine Spalte „Entscheidung“ oder weder „GUID“ noch „Typ“ und „Name“. Stammt die Datei aus dem "
        "Export dieses Skripts?",
    "row {line}: '{decision}' is no decision": "Zeile {line}: '{decision}' ist keine Entscheidung",
    "row {line}: not in the comparison (compare again, or the attribute is gone)":
        "Zeile {line}: nicht im Vergleich (neu vergleichen, oder das Attribut wurde inzwischen gelöscht)",
    "row {line} ({name}): {problem}": "Zeile {line} ({name}): {problem}",
    "Read from Excel": "Aus Excel lesen",
    "(none)": "(keine)",
    "Untitled": "Unbenannt",
    "Read {count} decision(s) from {file}.": "{count} Entscheidung(en) aus {file} gelesen.",
    "{count} row(s) not taken, see the Report tab: {first}":
        "{count} Zeile(n) nicht übernommen, siehe Registerkarte Bericht: {first}",
    "{what}: {action} failed: {details}": "{what}: {action} fehlgeschlagen: {details}",
    # applying
    "Import {type} '{name}' from the template": "{type} '{name}' aus der Vorlage importieren",
    "Overwrite {type} '{name}' with the template's version": "{type} '{name}' mit der Version der Vorlage überschreiben",
    "Delete {type} '{name}' and use '{target}' in its place": "{type} „{name}“ löschen und durch „{target}“ ersetzen",
    "Delete the unused {type} '{name}'": "Nicht verwendete {type} '{name}' löschen",
    "Delete {type} '{name}'": "{type} '{name}' löschen",
    "Rename {type} '{name}' to '{target}'": "{type} '{name}' in '{target}' umbenennen",
    "{type}: the template's indexes were not read, so they keep their indexes":
        "{type}: die Indizes der Vorlage wurden nicht gelesen, sie behalten ihre Indizes",
    "{type}: about {moving} attribute(s) and {imported} imported one(s) to the template's index, {away} in the way to "
    "index {start} and up":
        "{type}: etwa {moving} vorhandene und {imported} importierte Attribute auf den Index der Vorlage, {away} "
        "belegende ab Index {start}",
    "Type the index from which the attributes in the way go, 2 or more, or 'auto'.":
        "Startindex für verdrängte Attribute eingeben (2 oder höher) oder 'auto'.",
    "Warning: {type}: index {start} is not above the template's highest index {highest}; the attributes in the way "
    "skip the template's indexes but fill the gaps among them. With 'auto' they go to {auto} and up.":
        "Achtung: {type}: Index {start} liegt nicht über dem höchsten Index der Vorlage ({highest}); verdrängte "
        "Attribute überspringen die Indizes der Vorlage, füllen aber die Lücken dazwischen. Mit 'auto' wandern sie "
        "ab Index {auto}.",
    "Warning: {type}: index {start} is {gap} above the highest index in use ({highest}), so each move first fills "
    "about {gap} temporary attributes. With 'auto' they go to {auto} and up.":
        "Achtung: {type}: Index {start} liegt {gap} über dem höchsten belegten Index ({highest}); jedes Umnummerieren "
        "legt zuerst etwa {gap} temporäre Attribute an. Mit 'auto' wandern sie ab Index {auto}.",
    "No row has a decision that changes something.": "Keine Zeile hat eine Entscheidung, die etwas ändert.",
    "Preview: {would} change(s) would be done, {failed} would fail, {check} to check, {skipped} decision(s) left out. "
    "Nothing was changed; Export... writes the list.":
        "Vorschau: {would} Änderung(en) würden ausgeführt, {failed} würden fehlschlagen, {check} zu prüfen, "
        "{skipped} Entscheidung(en) ausgelassen. Nichts wurde geändert; Exportieren... schreibt die Liste.",
    "The Report tab lists every change Apply would make: {would} would be done, {failed} would fail and {check} need "
    "a look (an attribute of another name taken by index, hotlinked elements, Archicad's warnings).":
        "Die Registerkarte Bericht listet jede Änderung, die Anwenden vornehmen würde: {would} würden ausgeführt, "
        "{failed} würden fehlschlagen und {check} sind zu prüfen (über den Index ein Attribut anderen Namens, "
        "Elemente aus Hotlink-Modulen, Warnungen von Archicad).",
    "Nothing was changed. The Report tab keeps the preview; Export... writes it.":
        "Nichts wurde geändert. Die Registerkarte Bericht behält die Vorschau; Exportieren... schreibt sie.",
    "{count} made but to check, see the Report tab.":
        "{count} ausgeführt, aber zu prüfen, siehe Registerkarte Bericht.",
    "Asking Archicad what Apply would do...": "Archicad wird gefragt, was Anwenden tun würde ...",
    "Indexes": "Indizes",
    "created": "neu angelegt",
    "overwritten": "überschrieben",
    "unused": "nicht verwendet",
    "refers by index to attributes of another name: {references}":
        "verweist über den Index auf Attribute anderen Namens: {references}",
    "{type} {index}: '{template}' in the template, '{project}' in the project":
        "{type} {index}: „{template}“ in der Vorlage, „{project}“ im Projekt",
    "would be imported once the template's indexes are given; the dry run checks the indexes as they are now":
        "würde importiert, sobald die Indizes der Vorlage gesetzt sind; die Vorschau prüft die heutigen Indizes",
    "once '{target}' is imported from the template": "sobald „{target}“ aus der Vorlage importiert ist",
    "'{target}' would not be imported, see above": "„{target}“ würde nicht importiert, siehe oben",
    "{count} element(s) would change": "{count} Element(e) würden geändert",
    "another {type} would already be called '{target}'": "„{target}“ wäre schon der Name eines anderen Attributs ({type})",
    "{count} decision(s) cannot be carried out and are left out, e.g. {name}: {problem}":
        "{count} Entscheidung(en) können nicht ausgeführt werden und werden ausgelassen, z. B. {name}: {problem}",
    "Moving attributes to other indexes rewrites every element, view and Favorite that uses them, and can take long "
    "in a large project.":
        "Beim Umnummerieren passt Archicad alle Elemente, Ausschnitte und Favoriten an, die das Attribut verwenden. "
        "In großen Projekten kann das lange dauern.",
    "Archicad gets up to two Undo steps per attribute type imported (the imports and the overwrites), one per type "
    "replaced, one for the deletions, one for the renames and, when the template's indexes are kept, up to four per "
    "type moved to other indexes. Save the project first. Apply?":
        "Archicad legt dabei mehrere Rückgängig-Schritte an: je importiertem Attributtyp bis zu zwei (Importieren und "
        "Überschreiben), je ersetztem Attributtyp einen, je einen für Löschen und Umbenennen, beim Umnummerieren bis "
        "zu vier je Typ. Projekt vorher sichern. Jetzt anwenden?",
    "Importing from the template...": "Import aus der Vorlage ...",
    "Moving the project's attributes to the template's indexes...":
        "Projektattribute werden auf die Indizes der Vorlage umnummeriert ...",
    "Replacing attributes...": "Attribute werden ersetzt ...",
    "Deleting and renaming...": "Löschen und Umbenennen ...",
    "Moving the imported attributes to the template's indexes...":
        "Importierte Attribute werden auf die Indizes der Vorlage umnummeriert ...",
    "Done: {done} change(s) made, {failed} failed or only partly done. Press Compare to see the project as it is now.":
        "Fertig: {done} Änderung(en) ausgeführt, {failed} fehlgeschlagen oder nur teilweise. Vergleichen zeigt den "
        "neuen Stand.",
    "Overwrite from the template": "Aus der Vorlage überschreiben",
    "Import from the template": "Aus der Vorlage importieren",
    "already in the project, kept as it is": "schon im Projekt, bleibt unverändert",
    "not found in the template file": "nicht in der Vorlagendatei gefunden",
    "Missing in the project: {references}": "Fehlt im Projekt: {references}",
    "Replace with '{target}'": "Ersetzen durch „{target}“",
    "'{target}' is not in the project: its import failed, see above":
        "„{target}“ fehlt im Projekt, weil der Import fehlgeschlagen ist (siehe oben)",
    "Archicad gave no answer for it": "Keine Antwort von Archicad",
    "{count} element(s) changed": "{count} Element(e) geändert",
    "{count} element(s) of hotlinked modules keep the old one, replace it in their module files: {guids}":
        "{count} Element(e) aus Hotlink-Modulen behalten das alte Attribut; dort in der Moduldatei ersetzen: {guids}",
    "Archicad did not delete it, it is still in the project": "Nicht gelöscht, Attribut ist noch im Projekt",
    "Archicad kept a copy of '{name}' at index {index}, as it could not put '{target}' in every place it was used (see "
    "the warnings); delete the copy by hand once those places use another one":
        "Archicad hat eine Kopie von „{name}“ auf Index {index} behalten, weil „{target}“ nicht überall eingesetzt "
        "werden konnte (siehe Warnungen). Die Kopie von Hand löschen, sobald dort ein anderes Attribut verwendet wird",
    "Rename to '{target}'": "Umbenennen in „{target}“",
    "Archicad did not keep the new name": "Neuer Name wurde nicht übernommen",
    "Move to the template's index": "Auf Index der Vorlage umnummerieren",
    "Move to the template's index {index}": "Auf Index {index} der Vorlage umnummerieren",
    "the template's indexes of this type were not read (open the template in a second Archicad for Layers, Surfaces "
    "and Building Materials)":
        "Indizes der Vorlage für diesen Typ nicht gelesen (für Ebenen, Oberflächen und Baustoffe die Vorlage in einem "
        "zweiten Archicad öffnen)",
    "the attributes could not be read": "die Attribute konnten nicht gelesen werden",
    "index 1 is left alone": "Index 1 bleibt unverändert",
    "Move out of the way to index {index}": "Platz machen: auf Index {index} umnummerieren",
    "from index {old}": "von Index {old}",
    "'{other}' holds that index and could not be moved": "„{other}“ belegt diesen Index und ließ sich nicht "
                                                         "umnummerieren",
    "Archicad has it at index {now}": "liegt jetzt auf Index {now}",
    # properties
    "Reading the custom properties...": "Die eigenen Eigenschaften werden gelesen...",
    "{count} custom properties.": "{count} eigene Eigenschaften.",
    "Read the properties and pick both of them first.": "Lesen Sie die Eigenschaften und wählen Sie zuerst beide aus.",
    "Pick two different properties.": "Wählen Sie zwei verschiedene Eigenschaften.",
    "The new property cannot be written: it is not editable or has an expression.":
        "In die neue Eigenschaft lässt sich nicht schreiben: Sie ist schreibgeschützt oder hat einen Ausdruck.",
    "The two properties hold different kinds of values ({source} and {target}); pick a new property of the same kind.":
        "Die beiden Eigenschaften haben verschiedene Werttypen ({source} und {target}); wählen Sie eine neue "
        "Eigenschaft desselben Typs.",
    "'{target}' has no option {options}, so the elements with it keep their value in the old property.":
        "„{target}“ hat keine Option {options}, daher behalten die Elemente damit ihren Wert in der alten Eigenschaft.",
    "Reading the values of every element...": "Die Werte aller Elemente werden gelesen...",
    "No element has a value of its own in the old property to move.":
        "Kein Element hat einen eigenen Wert in der alten Eigenschaft, der zu übertragen wäre.",
    "{count} kept their value in the new one.": "{count} behalten ihren Wert in der neuen.",
    "{count} cannot take the new one.": "{count} können die neue nicht übernehmen.",
    "{count} element(s) get the value of '{source}' in '{target}'.":
        "{count} Element(e) erhalten den Wert von '{source}' in '{target}'.",
    "{count} element(s) already have a value in the new property and keep it.":
        "{count} Element(e) haben schon einen Wert in der neuen Eigenschaft und behalten ihn.",
    "{count} element(s) have a value in the old property that cannot be moved, as the new property is not available "
    "for them or could not be read; they keep it, e.g. {guids}":
        "{count} Element(e) behalten ihren Wert in der alten Eigenschaft, weil die neue für sie nicht verfügbar oder "
        "nicht lesbar ist, z. B. {guids}",
    "Then '{name}' is deleted, if every value was moved.":
        "Danach wird „{name}“ gelöscht, sofern alle Werte übertragen sind.",
    "'{name}' is kept, as not every value is moved.": "„{name}“ bleibt erhalten, weil nicht alle Werte übertragen werden.",
    "Apply?": "Anwenden?",
    "Property {what}": "Eigenschaft {what}",
    "Move values": "Werte übertragen",
    "{count} element(s) keep their value in the old property, as the new property is not available for them or could "
    "not be read: {guids}":
        "{count} Element(e) behalten ihren Wert in der alten Eigenschaft, weil die neue für sie nicht verfügbar oder "
        "nicht lesbar ist: {guids}",
    "Writing the values...": "Die Werte werden geschrieben...",
    "{moved} of {total} value(s) moved": "{moved} von {total} Wert(en) übertragen",
    "first error: {error}": "erster Fehler: {error}",
    "Not every value was moved, so the property is kept.":
        "Nicht alle Werte wurden übertragen, die Eigenschaft bleibt erhalten.",
    "Done. See the Report tab.": "Fertig. Siehe Registerkarte Bericht.",
    # classifications
    "Reading the classification systems...": "Die Klassifizierungssysteme werden gelesen...",
    "{count} classification system(s).": "{count} Klassifizierungssystem(e).",
    "Read the systems and pick both of them first.": "Lesen Sie die Systeme und wählen Sie zuerst beide aus.",
    "Pick two different systems.": "Wählen Sie zwei verschiedene Systeme.",
    "Reading the classification items...": "Die Klassifizierungspositionen werden gelesen...",
    "No element is classified in {system}.": "Kein Element ist in {system} klassifiziert.",
    "{count} element(s) of {items} item(s) of {source} get the item of the same ID in {target}.":
        "{count} Element(e) aus {items} Position(en) in {source} erhalten die Position mit derselben ID in {target}.",
    "{count} item(s) have no match and are left alone, e.g. {items}":
        "{count} Position(en) ohne Entsprechung bleiben unverändert, z. B. {items}",
    "{count} of these item(s) have no item of the same ID and get the one of the same name, e.g. {items}":
        "{count} dieser Position(en) haben keine Position mit derselben ID und erhalten die mit demselben Namen, "
        "z. B. {items}",
    "{count} item(s) have no item of the same ID, and their name is that of several items of {target}, so they are "
    "left alone, e.g. {items}":
        "{count} Position(en) haben keine Position mit derselben ID, und ihren Namen tragen mehrere Positionen in "
        "{target}; sie bleiben unverändert, z. B. {items}",
    "{count} element(s); no item of the same ID in {system}, and several of the same name: {ids}":
        "{count} Element(e); keine Position mit derselben ID in {system}, und mehrere mit demselben Namen: {ids}",
    "matched by its name to {item}": "über den Namen zugeordnet zu {item}",
    "The elements of {count} item(s) could not be read and are left alone, e.g. {items}":
        "Die Elemente von {count} Position(en) konnten nicht gelesen werden und bleiben unverändert, z. B. {items}",
    "Then {system} is deleted, if every element was moved.":
        "Danach wird {system} gelöscht, sofern alle Elemente übertragen sind.",
    "{system} is kept, as not every element can be moved.":
        "{system} bleibt erhalten, weil nicht alle Elemente übertragen werden können.",
    "Classification {item}": "Klassifizierung {item}",
    "Move elements": "Elemente übertragen",
    "{count} element(s); no item of the same ID in {system}": "{count} Element(e); keine Position mit derselben ID in "
                                                               "{system}",
    "its elements could not be read, so they keep it": "Elemente nicht lesbar, Klassifizierung bleibt",
    "Classifying the elements...": "Die Elemente werden klassifiziert...",
    "{moved} of {total} element(s) moved": "{moved} von {total} Element(en) übertragen",
    "Classification system {system}": "Klassifizierungssystem {system}",
    # start and close
    "Save the decisions before closing?": "Entscheidungen vor dem Schließen speichern?",
    "Decisions saved for this project were found; press Compare to go on with them.":
        "Für dieses Projekt gibt es gespeicherte Entscheidungen. Mit Vergleichen geht es dort weiter.",
}

# German texts of earlier versions that Read from Excel still knows in a workbook exported with them.
GERMAN_BEFORE = {
    "Leave out": "Weglassen",
    "Template index": "Index Vorlage",
}


def main() -> None:
    global LANGUAGE
    require_archicad(SCRIPT_NAME)
    choice = load_settings().get("language", "auto")
    if choice not in [code for code, _label in LANGUAGE_CHOICES]:
        choice = "auto"
    from_archicad = archicad_language()
    state = None
    while True:
        LANGUAGE = from_archicad if choice == "auto" else choice
        app = TemplateAlignment(choice, state)

        def can_close(app: TemplateAlignment = app) -> bool:
            if any(r["decision"] != r["default"] or (r["default"] == IMPORT and not r.get("suggested"))
                   for r in app.rows):
                answer = messagebox.askyesnocancel(SCRIPT_NAME, tr("Save the decisions before closing?"),
                                                   parent=app.window.root)
                if answer is None:
                    return False
                if answer:
                    app.window.guarded(app.save_decisions)()
            return True

        app.window.run(on_start=app.start, can_close=can_close)
        if app.switch_to is None:
            break
        choice, state = app.switch_to, app.saved_state


if __name__ == "__main__":
    main()
