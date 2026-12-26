# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "element-data-properties"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "3.0.0"
# changes = "model"
# ///

"""
Pen Standard

Sets the pens of the model to one standard: one pen for everything that is cut, one for the view
lines, one for the fill backgrounds, and so on, by pen rules per element type.

- A rule is: element types (all types, or any you pick) + a pen purpose + the pen to use. A rule for
  fewer types overrides one for more types, so "all types: cut fill background -> 12" and "Slab: cut
  fill background -> 19" give every slab pen 19 and everything else pen 12.
- The pen purposes are read from the running Archicad: every pen field of every element type that
  Tapir can write (GetElementFieldDefinitions, Archicad 29 and later) is put under its purpose (cut
  lines, cut fill foreground and background, cover fill foreground and background, view lines,
  hidden lines, outline); a pen field that fits none keeps its own name as its purpose, shown with
  its element type. The pen parameters of placed library parts (objects, lamps, doors, windows,
  skylights) are added by their GDL names, and the ones no name rule sorts are grouped by the name
  the object settings show.
- Nothing is read when the window opens: choose the scope, then press *Read model*. The lists then
  hold only the element types, purposes and pens of the elements in the scope.
- *Pens in use* lists, per type and purpose, which pens the elements use today and how many.
- *Preview* lists every change (type, purpose, from pen, to pen, elements) and what is skipped and
  why. Nothing changes before *Apply*. After Apply the model is read again, to check which pens
  Archicad kept: a second run on the same model says "nothing to do".
- The purposes are a tree, grouped as in Archicad (cut, surface and cover fill, view lines, outline,
  other pen fields per element type, library part parameters); *Pen table...* picks a pen from the
  pens of the active pen table, by colour, as Archicad's own pen palettes do.
- The rules and choices are saved per project in Documents/Tapir/PenStandard, and can be exported
  and imported.

The window follows the language of Archicad (German or English), and can be switched by hand.
"""

import csv
import io
import json
import re
import sys
import tkinter as tk
import xml.etree.ElementTree as ET
import zipfile
from collections import Counter, defaultdict
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

try:
    from utilities.archicad import ArchicadError, batched, get_details_of_elements, run_command, run_tapir, select_elements
    from utilities.export import FILE_TYPES, write_table, write_workbook
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

try:
    from utilities.archicad import end_progress, show_progress
except ImportError:  # helpers older than the palette's progress ring
    def show_progress(text: str, done: int = 0, total: int = 0) -> bool:
        return False

    def end_progress() -> None:
        pass


SCRIPT_NAME = "Pen Standard"
READ_BATCH = 500        # elements per GetElementFields call
GDL_BATCH = 100         # elements per GetGDLParametersOfElements call
APPLY_BATCH = 5000      # elements per change call: each call is one Undo step in Archicad
FILTER_BATCH = 2000

LANGUAGE = "en"
GERMAN_LANGUAGE_CODES = ("GER", "AUT", "CHE")
LANGUAGES = {"auto": "Automatic (Archicad's language)", "en": "English", "de": "Deutsch"}


def _(text: str, **values) -> str:
    """ The text in the language of the window (German or English), with its {placeholders} filled. """
    if LANGUAGE == "de":
        text = GERMAN.get(text, text)
    return text.format(**values) if values else text


# ---- what a pen is for ----

ALL_TYPES = "*"

PURPOSES = {
    "cutLines": "Cut lines",
    "cutFillForeground": "Cut fill foreground",
    "cutFillBackground": "Cut fill background",
    "coverFillForeground": "Cover fill foreground",
    "coverFillBackground": "Cover fill background",
    "viewLines": "View lines (beyond the cut plane)",
    "hiddenLines": "Hidden lines",
    "outline": "Outline (uncut contour)",
}

# The element types whose pens are read, in the order of the lists. Their names in the window come
# from Archicad (GetElementTypeNames, Archicad 27 and later), else from TYPE_NAMES_DE / the API name.
ELEMENT_TYPES = [
    "Wall", "Column", "Beam", "Slab", "Roof", "Shell", "Morph", "Mesh", "CurtainWall", "CurtainWallFrame",
    "CurtainWallPanel", "Stair", "Railing", "Window", "Door", "Skylight", "Object", "Lamp", "Zone", "Hatch",
    "Line", "PolyLine", "Arc", "Circle", "Spline", "Text", "Label", "Hotspot", "Dimension", "RadialDimension",
    "LevelDimension", "AngleDimension", "CutPlane", "Elevation", "InteriorElevation", "Detail", "Worksheet",
    "Drawing",
]
# Placed library parts: their GDL pen parameters are read too.
LIBRARY_PART_TYPES = ("Object", "Lamp", "Door", "Window", "Skylight")
# Types whose pens are sorted into the purposes above. The pens of the other types (texts, labels,
# dimensions, markers, drawings) each keep their own field name as purpose.
CLASSIFIED_TYPES = {"Wall", "Column", "Beam", "Slab", "Roof", "Shell", "Morph", "Mesh", "CurtainWall",
                    "CurtainWallFrame", "CurtainWallPanel", "Stair", "Railing", "Window", "Door", "Skylight",
                    "Object", "Lamp", "Zone", "Hatch", "Line", "PolyLine", "Arc", "Circle", "Spline"}
# The "pen" of these is for internal use in the Archicad API.
INTERNAL_PEN_TYPES = {"CurtainWall", "CurtainWallFrame", "CurtainWallPanel"}

# The name of a pen field (its last part; for API_ExtendedPenType the part before .penIndex) -> purpose.
FIELD_PURPOSES = {
    "cutLinePen": "cutLines", "cutContourLinePen": "cutLines", "sectContPen": "cutLines", "corePen": "cutLines",
    "venLinePen": "cutLines", "frameCutLinePen": "cutLines", "panelCutLinePen": "cutLines",
    "cutFillPen": "cutFillForeground", "sectFillPen": "cutFillForeground",
    "cutFillBackgroundPen": "cutFillBackground", "sectBGPen": "cutFillBackground",
    "floorFillPen": "coverFillForeground", "coverFillForegroundPen": "coverFillForeground",
    "coverFillPen": "coverFillForeground", "fillPen": "coverFillForeground",
    "floorFillBGPen": "coverFillBackground", "coverFillBackgroundPen": "coverFillBackground",
    "coverFillBGPen": "coverFillBackground", "fillBGPen": "coverFillBackground",
    "aboveViewLinePen": "viewLines", "belowViewLinePen": "viewLines", "uncutLinePen": "viewLines",
    "overheadLinePen": "viewLines", "visibleLinePen": "viewLines",
    "hiddenLinePen": "hiddenLines", "hiddenContourLinePen": "hiddenLines",
    "contPen": "outline", "contourLinePen": "outline", "contourPen": "outline", "floorContLPen": "outline",
    "linePen": "outline", "pen": "outline",
    # the names of the typed Modify<Type> commands (Archicad 25 to 28)
    "sectionContourPen": "cutLines", "coreSymbolPen": "cutLines", "veneerLinePen": "cutLines",
    "sectionFillPen": "cutFillForeground", "sectionFillBackgroundPen": "cutFillBackground",
}

# Archicad 25 to 28 have no element field table: the pens come with GetDetailsOfElements and are written
# with the type's Modify command. type -> (command, list key, pen keys of its input schema).
_CUT_FILL = ["cutFillPen", "cutFillBackgroundPen"]
_OPENING_PENS = ["pen", "sectionContourPen", "aboveViewLinePen", "belowViewLinePen", "sectionFillPen",
                 "sectionFillBackgroundPen"]
TYPED_PENS = {
    "Wall": ("ModifyWalls", "wallsWithDetails", ["contourPen", "aboveViewLinePen"] + _CUT_FILL),
    "Slab": ("ModifySlabs", "slabsWithDetails", ["contourPen", "sectionContourPen", "hiddenContourLinePen"] + _CUT_FILL),
    "Column": ("ModifyColumns", "columnsWithDetails",
               ["contourPen", "aboveViewLinePen", "belowViewLinePen", "hiddenLinePen", "veneerLinePen",
                "coreSymbolPen"] + _CUT_FILL),
    "Beam": ("ModifyBeams", "beamsWithDetails",
             ["aboveViewLinePen", "belowViewLinePen", "hiddenLinePen", "cutContourLinePen", "referenceLinePen"]
             + _CUT_FILL),
    "Roof": ("ModifyRoofs", "roofsWithDetails", ["contourPen", "sectionContourPen", "aboveViewLinePen"] + _CUT_FILL),
    "Shell": ("ModifyShells", "shellsWithDetails", ["contourPen", "sectionContourPen", "aboveViewLinePen"] + _CUT_FILL),
    "Morph": ("ModifyMorphs", "morphsWithDetails",
              ["cutLinePen", "uncutLinePen", "overheadLinePen", "coverFillPen", "coverFillBGPen"] + _CUT_FILL),
    "Window": ("ModifyWindows", "windowsWithDetails", _OPENING_PENS),
    "Door": ("ModifyDoors", "doorsWithDetails", _OPENING_PENS),
    "Skylight": ("ModifySkylights", "skylightsWithDetails", _OPENING_PENS),
    "CurtainWall": ("ModifyCurtainWalls", "curtainWallsWithDetails",
                    ["aboveViewLinePen", "belowViewLinePen", "frameCutLinePen", "panelCutLinePen"]),
}


def find_pen_values(details, keys: set[str]) -> dict:
    """ The pen keys found in a details answer, at any depth (the answers group them by dialog panel):
    key -> a pen number, or an {"overridden", "penIndex"} object. """
    found: dict = {}
    children = details.items() if isinstance(details, dict) else enumerate(details) if isinstance(details, list) else ()
    for key, value in children:
        if key in keys and key not in found and (
                (isinstance(value, int) and not isinstance(value, bool))
                or (isinstance(value, dict) and "overridden" in value)):
            found[key] = value
        elif isinstance(value, (dict, list)):
            for k, v in find_pen_values(value, keys).items():
                found.setdefault(k, v)
    return found
# Where one type uses a name for another purpose than the rest.
TYPE_FIELD_PURPOSES = {
    ("Wall", "contPen"): "cutLines",     # a wall's contour on the floor plan is its cut line
    ("Zone", "pen"): None,               # the pen of the zone stamp
    ("Stair", "pen"): None,              # the stair's own line pen, besides its structure and symbol pens
}


def field_name(path: str) -> str:
    """ The name that tells a pen field's purpose: its last part, or the part before .penIndex. """
    parts = path.split(".")
    if parts[-1] == "penIndex" and len(parts) > 1:
        return parts[-2]
    return parts[-1]


def is_pen_field(definition: dict) -> bool:
    """ A writable pen index field: a short or an optional pen whose name ends in Pen (or is pen / penIndex). """
    if definition.get("readOnly") or definition.get("kind") not in ("SignedInt", "OverriddenPen"):
        return False
    last = str(definition.get("path", "")).split(".")[-1]
    if last == "colorOverridePenIndex":
        return False
    return last in ("pen", "penIndex") or last.endswith("Pen")


def classify_field(element_type: str, path: str) -> str | None:
    """ The purpose of a pen field, a key of PURPOSES or "field:<name>"; None for a pen left alone. """
    name = field_name(path)
    if name == "pen" and element_type in INTERNAL_PEN_TYPES:
        return None
    if element_type in CLASSIFIED_TYPES:
        if (element_type, name) in TYPE_FIELD_PURPOSES:
            purpose = TYPE_FIELD_PURPOSES[(element_type, name)]
            return purpose or f"field:{name}"
        if name in FIELD_PURPOSES:
            return FIELD_PURPOSES[name]
    return f"field:{name}"


_GDL_BACKGROUND = re.compile(r"back|bkg|bg")
_GDL_CUT = re.compile(r"cut|sect")
_GDL_VIEW = re.compile(r"above|below|overhead|uncut|view")
_GDL_OUTLINE = re.compile(r"cont|outline")


def classify_gdl_parameter(name: str) -> str:
    """ The purpose of a pen parameter of a library part, by its GDL name (which no language translates):
    e.g. gs_fill_pen -> cover fill foreground, gs_back_pen -> cover fill background, gs_cont_pen -> outline.
    A name that tells nothing keeps its own purpose, "gdl:<name>". """
    lower = name.lower()
    background = bool(_GDL_BACKGROUND.search(lower))
    cut = bool(_GDL_CUT.search(lower))
    if "fill" in lower or (background and "pen" in lower):
        if background:
            return "cutFillBackground" if cut else "coverFillBackground"
        return "cutFillForeground" if cut else "coverFillForeground"
    if "hidden" in lower:
        return "hiddenLines"
    if _GDL_VIEW.search(lower):
        return "viewLines"
    if cut:
        return "cutLines"
    if _GDL_OUTLINE.search(lower):
        return "outline"
    return f"gdl:{name}"


# The standard purposes, grouped as the rule editor shows them, in that order.
PURPOSE_GROUPS = [
    ("Cut", ["cutLines", "cutFillForeground", "cutFillBackground"]),
    ("Surface and cover fill", ["coverFillForeground", "coverFillBackground"]),
    ("View lines", ["viewLines", "hiddenLines"]),
    ("Outline", ["outline"]),
]

# The pen fields that keep their own purpose ("field:<name>"), named in the words of the element
# settings: (English, German). TYPE_FIELD_LABELS first, for a name that means something else in one type.
FIELD_LABELS = {
    "pen": ("Pen", "Stift"),
    "arrowPen": ("Arrowhead pen", "Stift Pfeilspitze"),
    "notePen": ("Text pen", "Textstift"),
    "textPen": ("Text pen", "Textstift"),
    "backgroundPen": ("Text background pen", "Stift Texthintergrund"),
    "framePen": ("Text frame pen", "Stift Textrahmen"),
    "contourPen": ("Text frame pen", "Stift Textrahmen"),
    "fillPen": ("Text background fill pen", "Stift Texthintergrund-Füllung"),
    "fillBgPen": ("Text background fill, background pen", "Texthintergrund-Füllung, Hintergrundstift"),
    "leaderPen": ("Leader line pen", "Stift Hinweislinie"),
    "linPen": ("Dimension line pen", "Stift Maßlinie"),
    "defWitnessExtensionLinePen": ("Witness line pen", "Stift Maßhilfslinie"),
    "markerPen": ("Marker pen", "Stift Marker"),
    "sectContPen": ("Cut contour pen", "Stift Schnittkontur"),
    "sectFillPen": ("Cut fill foreground pen", "Vordergrundstift Schnittfüllung"),
    "sectBGPen": ("Cut fill background pen", "Hintergrundstift Schnittfüllung"),
    "refPen": ("Reference line pen", "Stift Referenzlinie"),
    "referenceLinePen": ("Reference line pen", "Stift Referenzlinie"),
    "levelPen": ("Level line pen", "Stift Höhenlinien"),
    "symbolFillPen": ("Symbol fill foreground pen", "Vordergrundstift Symbolfüllung"),
    "symbolFillBkgPen": ("Symbol fill background pen", "Hintergrundstift Symbolfüllung"),
    "boundaryPen": ("Boundary contour pen", "Stift Begrenzungskontur"),
    "sectPen": ("Cut elements: line pen", "Geschnittene Elemente: Linienstift"),
    "sectFillBGPen": ("Cut elements: fill background pen", "Geschnittene Elemente: Hintergrundstift Füllung"),
    "modelElemPen": ("Uncut elements: uniform pen", "Ungeschnittene Elemente: einheitlicher Stift"),
    "modelUncutSurfBGPen": ("Uncut surfaces: uniform fill pen", "Ungeschnittene Oberflächen: einheitlicher Füllstift"),
    "shadFillPen": ("Shadow fill foreground pen", "Vordergrundstift Schattenfüllung"),
    "shadFillBGPen": ("Shadow fill background pen", "Hintergrundstift Schattenfüllung"),
    "distAreaElemPen": ("Distant area: uniform pen", "Fernbereich: einheitlicher Stift"),
    "distAreaShadFillPen": ("Distant area: shadow fill foreground pen", "Fernbereich: Vordergrundstift Schattenfüllung"),
    "distAreaShadFillBGPen": ("Distant area: shadow fill background pen",
                              "Fernbereich: Hintergrundstift Schattenfüllung"),
    "distAreaUncutSurfBGPen": ("Distant area: uniform fill pen of uncut surfaces",
                               "Fernbereich: einheitlicher Füllstift ungeschnittener Oberflächen"),
    "limitLinePen": ("Horizontal limit line pen", "Stift horizontale Begrenzungslinie"),
    "shLinePen": ("Story level line pen", "Stift Geschosslinie"),
    "shMarkerPen": ("Story level marker pen", "Stift Geschossmarker"),
    "linePen": ("Line pen", "Linienstift"),
    "borderPen": ("Frame pen", "Stift Rahmen"),
}
_MARKER_TYPES = ("CutPlane", "Elevation", "InteriorElevation")
TYPE_FIELD_LABELS = {
    ("Text", "pen"): ("Text pen", "Textstift"),
    ("Label", "pen"): ("Label pen", "Stift Beschriftung"),
    ("Hotspot", "pen"): ("Hotspot pen", "Stift Hotspot"),
    ("Zone", "pen"): ("Zone stamp pen", "Stift Zonenstempel"),
    ("Stair", "pen"): ("Symbol line pen", "Stift Symbollinien"),
    ("LevelDimension", "pen"): ("Level dimension pen", "Stift Höhenkote"),
    ("Detail", "pen"): ("Marker pen", "Stift Marker"),
    ("Worksheet", "pen"): ("Marker pen", "Stift Marker"),
    ("Drawing", "pen"): ("Title pen", "Stift Titel"),
    ("Drawing", "textPen"): ("Title text pen", "Textstift Titel"),
    **{(t, "sectFillPen"): ("Cut elements: fill foreground pen", "Geschnittene Elemente: Vordergrundstift Füllung")
       for t in _MARKER_TYPES},
    **{(t, "linePen"): ("Marker line pen", "Stift Markerlinie") for t in _MARKER_TYPES},
    **{(t, "textPen"): ("Marker text pen", "Textstift Marker") for t in _MARKER_TYPES},
}


def field_label(name: str, element_type: str | None = None) -> str | None:
    """ The name of a pen field in the language of the window, None for a field no table names. """
    pair = TYPE_FIELD_LABELS.get((element_type, name)) or FIELD_LABELS.get(name)
    if not pair:
        return None
    return pair[1] if LANGUAGE == "de" else pair[0]


def slot_purposes(slot: dict) -> list[str]:
    """ The purposes a rule may name for this pen, the most precise first: a library part parameter's
    own GDL name ("gdl:<name>"), then the name its object settings show ("gdlshown:<name>"). """
    return [slot["purpose"]] + ([slot["group"]] if slot.get("group") else [])


def slot_group(slot: dict) -> str:
    """ The purpose the lists show a pen under: the shown name of a library part parameter, else its purpose. """
    return slot.get("group") or slot["purpose"]


# ---- rules ----

def rule_specificity(rule: dict) -> int:
    """ A rule for fewer types wins over one for more types; "all types" is the most general. """
    types = rule.get("types") or [ALL_TYPES]
    return 0 if ALL_TYPES in types else 1000 - len(types)


def pick_rule(rules: list[dict], element_type: str, purposes: str | list[str]) -> dict | None:
    """ The rule that sets the pen of this type and purpose: the most specific one, the later one of two
    equally specific ones. purposes: the pen's purposes, the most precise first (slot_purposes); a rule
    for a more precise one wins, then the one for fewer types. """
    if isinstance(purposes, str):
        purposes = [purposes]
    best = None
    best_score = -1
    for rule in rules:
        purpose = rule.get("purpose")
        if purpose not in purposes:
            continue
        types = rule.get("types") or [ALL_TYPES]
        if ALL_TYPES not in types and element_type not in types:
            continue
        score = (len(purposes) - purposes.index(purpose)) * 10000 + rule_specificity(rule)
        if score >= best_score:
            best, best_score = rule, score
    return best


def valid_rule(rule) -> bool:
    return (isinstance(rule, dict) and isinstance(rule.get("purpose"), str) and isinstance(rule.get("pen"), int)
            and isinstance(rule.get("types"), list) and all(isinstance(t, str) for t in rule["types"]))


# ---- importing rules ----

SPREADSHEET_NS = "{http://schemas.openxmlformats.org/spreadsheetml/2006/main}"
RELATIONSHIP_NS = "{http://schemas.openxmlformats.org/officeDocument/2006/relationships}"
PACKAGE_RELATIONSHIP_NS = "{http://schemas.openxmlformats.org/package/2006/relationships}"
# Between the element types of one rule: | is written, ; and , are read too (files of version 1.1.0 and
# hand-made ones).
TYPE_SEPARATOR = "|"
_TYPE_SEPARATORS = re.compile(r"[|;,]")
_SPECIAL_PURPOSE = re.compile(r"(field|gdl|gdlshown):\S.*")


def read_text(path: str) -> str:
    """ A text file as UTF-8 (with or without BOM), else as Windows-1252, which Excel writes in Western Europe. """
    with open(path, "rb") as file:
        data = file.read()
    if data.startswith((b"\xff\xfe", b"\xfe\xff")):  # Excel's "Unicode text"
        return data.decode("utf-16")
    try:
        return data.decode("utf-8-sig")
    except UnicodeDecodeError:
        return data.decode("cp1252", errors="replace")


def parse_pen(value) -> int | None:
    """ A pen number from a cell or a JSON value: 12, "12", "12.0" or "12,0" (Excel in German); None otherwise. """
    if isinstance(value, bool):
        return None
    if isinstance(value, int):
        return value
    try:
        number = float(str(value).strip().replace(",", "."))
    except ValueError:
        return None
    return int(number) if number.is_integer() else None


def read_csv_rows(path: str) -> list[list[str]]:
    """ The rows of a CSV file separated by commas, semicolons (Excel in German and other languages) or tabs:
    the separator that gives the most rows with a pen number in the third column. """
    text = read_text(path)
    first_line = text.split("\n", 1)[0]

    def rows_with(delimiter: str) -> list[list[str]]:
        return list(csv.reader(io.StringIO(text, newline=""), delimiter=delimiter))

    def score(delimiter: str) -> tuple[int, int]:
        rows = rows_with(delimiter)
        return sum(1 for row in rows if len(row) >= 3 and parse_pen(row[2]) is not None), first_line.count(delimiter)

    return rows_with(max((",", ";", "\t"), key=score))


def _text_of(element) -> str:
    if element is None:
        return ""
    return "".join(t.text or "" for t in element.iter(f"{SPREADSHEET_NS}t"))


def _column_index(reference: str) -> int:
    letters = re.match(r"[A-Za-z]+", reference)
    index = 0
    for char in (letters.group(0).upper() if letters else "A"):
        index = index * 26 + ord(char) - 64
    return index - 1


def read_xlsx_rows(path: str) -> list[list[str]]:
    """ The first sheet of an Excel workbook as rows of text. """
    with zipfile.ZipFile(path) as archive:
        names = set(archive.namelist())
        shared: list[str] = []
        if "xl/sharedStrings.xml" in names:
            shared = [_text_of(si) for si in ET.fromstring(archive.read("xl/sharedStrings.xml")).iter(f"{SPREADSHEET_NS}si")]
        sheet_path = None
        if "xl/workbook.xml" in names and "xl/_rels/workbook.xml.rels" in names:
            first = next(ET.fromstring(archive.read("xl/workbook.xml")).iter(f"{SPREADSHEET_NS}sheet"), None)
            if first is not None:
                relationship_id = first.get(f"{RELATIONSHIP_NS}id")
                for rel in ET.fromstring(archive.read("xl/_rels/workbook.xml.rels")).iter(
                        f"{PACKAGE_RELATIONSHIP_NS}Relationship"):
                    if rel.get("Id") == relationship_id:
                        target = rel.get("Target", "").lstrip("/")
                        sheet_path = target if target.startswith("xl/") else f"xl/{target}"
        if sheet_path not in names:
            sheets = sorted(n for n in names if n.startswith("xl/worksheets/") and n.endswith(".xml"))
            if not sheets:
                raise ValueError(_("The workbook has no sheet."))
            sheet_path = sheets[0]
        rows: list[list[str]] = []
        for row in ET.fromstring(archive.read(sheet_path)).iter(f"{SPREADSHEET_NS}row"):
            cells: dict[int, str] = {}
            for position, cell in enumerate(row.iter(f"{SPREADSHEET_NS}c")):
                column = _column_index(cell.get("r", "")) if cell.get("r") else position
                kind = cell.get("t")
                if kind == "inlineStr":
                    value = _text_of(cell.find(f"{SPREADSHEET_NS}is"))
                else:
                    v = cell.find(f"{SPREADSHEET_NS}v")
                    value = (v.text or "") if v is not None else ""
                    if kind == "s":
                        value = shared[int(value)] if value.isdigit() and int(value) < len(shared) else ""
                cells[column] = value
            rows.append([cells.get(i, "") for i in range(max(cells, default=-1) + 1)])
        return rows


def rules_from_rows(rows: list[list[str]]) -> list[dict]:
    """ The rules of a table, unchecked: {"where", "types" (the words of the first column), "purpose", "pen"}.
    The heading row and empty rows are left out. """
    candidates = []
    for number, row in enumerate(rows, start=1):
        cells = [str(cell).strip() for cell in row]
        if not any(cells) or (number == 1 and cells[0].lower() == "types"):
            continue
        cells += [""] * (3 - len(cells))
        candidates.append({"where": _("Row {number}", number=number),
                           "types": [t.strip() for t in _TYPE_SEPARATORS.split(cells[0]) if t.strip()],
                           "purpose": cells[1], "pen": cells[2]})
    return candidates


def rules_from_json(data) -> list[dict]:
    """ The rules of an exported .json file ({"penStandardRules": [...]} or the list alone), unchecked. """
    rules = data.get("penStandardRules") if isinstance(data, dict) else data
    if not isinstance(rules, list):
        raise ValueError(_("The file holds no list of pen rules (penStandardRules)."))
    candidates = []
    for number, rule in enumerate(rules, start=1):
        rule = rule if isinstance(rule, dict) else {}
        types = rule.get("types")
        candidates.append({"where": _("Rule {number}", number=number),
                           "types": types if isinstance(types, list) else None,
                           "purpose": rule.get("purpose"), "pen": rule.get("pen")})
    return candidates


def check_rules(candidates: list[dict], known_types: dict[str, str], resolve) -> tuple[list[dict], list[str]]:
    """ The valid rules, and one line per rule left out, saying why. known_types: a name in lower case ->
    its API element type (or ALL_TYPES). resolve(names) -> {name: (API types found, close matches)}, for the
    names known_types lacks (ResolveNames in Archicad). """
    purposes = {key.lower(): key for key in PURPOSES}
    for key, label in PURPOSES.items():
        purposes.setdefault(label.lower(), key)
        purposes.setdefault(GERMAN.get(label, label).lower(), key)
    unknown = sorted({str(name).strip() for c in candidates if isinstance(c["types"], list) for name in c["types"]
                      if str(name).strip() and str(name).strip().lower() not in known_types})
    resolved = resolve(unknown) if unknown else {}

    rules, problems = [], []
    for candidate in candidates:
        where = candidate["where"]
        faults = []
        types = []
        if not isinstance(candidate["types"], list):
            faults.append(_("the element types are not a list of names"))
        else:
            for name in candidate["types"]:
                name = str(name).strip()
                if not name:
                    continue
                if name.lower() in known_types:
                    types.append(known_types[name.lower()])
                    continue
                found, close = resolved.get(name, ([], []))
                usable = [t for t in found if t in ELEMENT_TYPES]
                if usable:
                    types.append(usable[0])
                elif found:
                    faults.append(_("the element type \"{name}\" has no pens Pen Standard sets", name=name))
                elif close:
                    faults.append(_("the element type \"{name}\" is not clear, close names: {names}", name=name,
                                    names=short_list(close, 3)))
                else:
                    faults.append(_("no such element type \"{name}\"", name=name))
        purpose = str(candidate["purpose"] or "").strip()
        if purpose.lower() in purposes:
            purpose = purposes[purpose.lower()]
        elif not _SPECIAL_PURPOSE.fullmatch(purpose):
            faults.append(_("unknown purpose \"{purpose}\"", purpose=purpose) if purpose else _("no purpose"))
        pen = parse_pen(candidate["pen"])
        if pen is None or not 1 <= pen <= 255:
            faults.append(_("the pen \"{pen}\" is not a number from 1 to 255",
                            pen="" if candidate["pen"] is None else candidate["pen"]))
        if faults:
            problems.append(f"{where}: " + "; ".join(faults))
            continue
        types = list(dict.fromkeys(types))
        rules.append({"types": [ALL_TYPES] if not types or ALL_TYPES in types else types, "purpose": purpose,
                      "pen": pen})
    return rules, problems


def plan_changes(slots: list[dict], rules: list[dict], blocked: dict[str, str], override_material: bool,
                 pen_count: int | None) -> tuple[list[dict], list[dict], int]:
    """ What the rules change: the slots to change (each with "to"), the skipped ones (each with "reason")
    and the number of slots a rule covers that already have the right pen. A slot is one pen of one
    element: {"guid", "type", "source" ("field" or "gdl"), "key", "purpose", "pen" (None: from the
    building material), "optional" (an OverriddenPen field)}. """
    changes, skipped, unchanged = [], [], 0
    for slot in slots:
        rule = pick_rule(rules, slot["type"], slot_purposes(slot))
        if rule is None:
            continue
        target = rule["pen"]
        reason = None
        if target < 1 or target > (pen_count or 255):
            reason = _("pen {pen} is not in the active pen table", pen=target)
        elif slot["guid"] in blocked:
            reason = blocked[slot["guid"]]
        elif slot["pen"] is None and not override_material:
            reason = _("follows its building material")
        if slot["pen"] == target:
            unchanged += 1
            continue
        if reason:
            skipped.append({**slot, "to": target, "reason": reason})
        else:
            changes.append({**slot, "to": target})
    return changes, skipped, unchanged


# ---- settings ----

def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


GLOBAL_SETTINGS = settings_folder() / "PenStandard.json"


def read_global_settings() -> dict:
    try:
        with open(GLOBAL_SETTINGS, encoding="utf-8") as file:
            data = json.load(file)
    except (OSError, ValueError):
        return {}
    return data if isinstance(data, dict) else {}


def write_global_settings(data: dict) -> None:
    try:
        GLOBAL_SETTINGS.parent.mkdir(parents=True, exist_ok=True)
        with open(GLOBAL_SETTINGS, "w", encoding="utf-8") as file:
            json.dump(data, file, indent=1)
    except OSError as e:
        print(f"Cannot save {GLOBAL_SETTINGS}: {e}")


def pick_language() -> str:
    chosen = read_global_settings().get("language")
    if chosen in ("en", "de"):
        return chosen
    try:
        code = str(run_command("GetProductInfo").get("languageCode") or "")
    except ArchicadError:
        return "en"
    return "de" if code.upper()[:3] in GERMAN_LANGUAGE_CODES else "en"


class Cancelled(Exception):
    pass


def resizable_columns(tree: ttk.Treeview) -> ttk.Treeview:
    """ Each column keeps the width it is dragged to, while the window stays open; a horizontal scrollbar
    shows what no longer fits. """
    for column in tree["columns"]:
        tree.column(column, stretch=False)
    scrollbar = ttk.Scrollbar(tree.container, orient="horizontal", command=tree.xview)
    tree.configure(xscrollcommand=scrollbar.set)
    scrollbar.grid(row=1, column=0, sticky="ew")
    return tree


def text_color_on(background: str) -> str:
    """ Black or white, whichever reads better on the colour #rrggbb. """
    try:
        r, g, b = (int(background[i:i + 2], 16) for i in (1, 3, 5))
    except (ValueError, IndexError):
        return "#000000"
    return "#000000" if 0.299 * r + 0.587 * g + 0.114 * b > 140 else "#ffffff"


def short_list(names, limit: int = 3) -> str:
    names = list(names)
    return ", ".join(names[:limit]) + (", …" if len(names) > limit else "")


# ---- the window ----

class PenStandard:
    def __init__(self):
        self.window = ScriptWindow(
            _(SCRIPT_NAME),
            _("Sets the pens of the elements to one standard by rules per element type and pen purpose. Choose the "
              "scope and read the model, look at the pens in use, write the rules, check the preview, then Apply."),
            min_width=900, min_height=620)
        self.root = self.window.root
        self.cancel_requested = False
        self.project_name = "Untitled"
        self.archicad_version = 0
        self.fields_available = True
        self.type_names: dict[str, str] = {}
        self.pens: dict[int, dict] = {}         # index -> {"description", "color" (#rrggbb)}
        self.pen_count: int | None = None
        self.stories: dict[int, str] = {}
        self.pen_fields: dict[str, list[dict]] = {}   # element type -> pen field definitions
        self.purpose_labels: dict[str, str] = {}      # purpose key -> label, also of "field:" and "gdl:" ones
        self.field_types: dict[str, set] = {}         # "field:<name>" -> the element types with that pen field
        self.gdl_names: dict[str, set] = {}           # shown name of a library part pen -> its GDL names
        self.gdl_parts: dict[str, set] = {}           # GDL name -> the library parts that have it
        self.gdl_elements: dict[str, set] = {}        # GDL name -> the elements that have it
        self.slots: list[dict] = []
        self.blocked: dict[str, str] = {}
        self.not_reachable: list[tuple[str, str, int]] = []   # (type, reason, elements)
        self.element_count = 0
        self.rules: list[dict] = []
        self.changes: list[dict] = []
        self.skipped: list[dict] = []
        self.unchanged = 0
        self.report_lines: list[str] = []
        self.model_read = False
        self.read_with: tuple = ()
        self._in_use_rows: dict[str, tuple] = {}     # tree item -> (type, purpose, most frequent pen, guids)
        self._skipped_rows: dict[str, list] = {}     # tree item -> guids
        self._type_keys: list[str] = [ALL_TYPES]
        self._purpose_items: dict[str, tuple] = {}   # purpose tree item -> (purpose, element type or None)

        self.scope = tk.StringVar(value="project")
        self.story = tk.StringVar()
        self.visible_only = tk.BooleanVar(value=False)
        self.override_material = tk.BooleanVar(value=False)
        self.include_library_parts = tk.BooleanVar(value=True)
        self.language = tk.StringVar(value=_(LANGUAGES["auto"]))

        self._build()
        self.window.add_button(_("Read model"), self.read_model)
        self.window.add_button(_("Preview"), self.preview)
        self.window.add_button(_("Apply..."), self.apply, primary=True)

    # -- layout --

    def _build(self) -> None:
        body = self.window.body
        body.rowconfigure(1, weight=1)

        top = ttk.Frame(body)
        top.grid(row=0, column=0, sticky="ew", pady=(0, 8))
        top.columnconfigure(6, weight=1)
        ttk.Label(top, text=_("Scope:")).grid(row=0, column=0, sticky="w", padx=(0, 6))
        for column, (value, label) in enumerate([("project", "Whole project"), ("selection", "Selection"),
                                                 ("currentStory", "Current story"), ("story", "Story:")], start=1):
            ttk.Radiobutton(top, text=_(label), value=value, variable=self.scope).grid(row=0, column=column, sticky="w",
                                                                                       padx=(0, 8))
        self.story_box = ttk.Combobox(top, textvariable=self.story, state="readonly", width=24)
        self.story_box.grid(row=0, column=5, sticky="w")
        self.story_box.bind("<<ComboboxSelected>>", lambda _e: self.scope.set("story"))
        self.cancel_button = ttk.Button(top, text=_("Cancel"), command=self._request_cancel, state="disabled")
        self.cancel_button.grid(row=0, column=7, sticky="e")
        ttk.Checkbutton(top, text=_("Only the elements the current view shows (layers, renovation filter)"),
                        variable=self.visible_only).grid(row=1, column=0, columnspan=6, sticky="w", pady=(4, 0))
        ttk.Checkbutton(top, text=_("Pen parameters of placed library parts follow the rules too"),
                        variable=self.include_library_parts).grid(row=2, column=0, columnspan=6, sticky="w")
        ttk.Checkbutton(top, text=_("Override the pens that follow the building material (cut fills)"),
                        variable=self.override_material).grid(row=3, column=0, columnspan=6, sticky="w")
        language_row = ttk.Frame(top)
        language_row.grid(row=1, column=6, columnspan=2, sticky="e")
        ttk.Label(language_row, text=_("Language (from the next start)")).pack(side="left", padx=(0, 6))
        ttk.Combobox(language_row, textvariable=self.language, state="readonly", width=26,
                     values=[_(v) for v in LANGUAGES.values()]).pack(side="left")

        self.notebook = ttk.Notebook(body)
        self.notebook.grid(row=1, column=0, sticky="nsew")
        self._build_in_use()
        self._build_rules()
        self._build_preview()

    def _build_in_use(self) -> None:
        tab = ttk.Frame(self.notebook, padding=8)
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        self.notebook.add(tab, text=_("Pens in use"))
        self.in_use_note = ttk.Label(tab, text=_(
            "Nothing is read yet. Choose the scope above (whole project, selection, current story or one story), "
            "then press Read model to list the pens the elements of that scope use."),
                                     style="Muted.TLabel", justify="left")
        self.in_use_note.grid(row=0, column=0, sticky="ew", pady=(0, 6))
        tab.bind("<Configure>", lambda e: self.in_use_note.configure(wraplength=max(300, e.width - 24)))
        self.in_use_tree = resizable_columns(make_tree(
            tab, [("type", _("Element type"), 160, "w"), ("purpose", _("Purpose"), 260, "w"),
                  ("pens", _("Pens in use (pen: elements)"), 240, "w"), ("elements", _("Elements"), 80, "e"),
                  ("most", _("Most frequent"), 100, "e"), ("api", _("API name"), 220, "w")], height=14))
        self.in_use_tree.container.grid(row=1, column=0, sticky="nsew")
        buttons = ttk.Frame(tab)
        buttons.grid(row=2, column=0, sticky="ew", pady=(6, 0))
        ttk.Button(buttons, text=_("Rule from the most frequent pen"),
                   command=self.window.guarded(self.rules_from_most_frequent)).pack(side="left")
        ttk.Button(buttons, text=_("Select these elements"),
                   command=self.window.guarded(self.select_in_use)).pack(side="left", padx=(6, 0))
        ttk.Button(buttons, text=_("Export..."), command=self.window.guarded(self.export_report)).pack(side="right")

    def _build_rules(self) -> None:
        tab = ttk.Frame(self.notebook, padding=8)
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(0, weight=1)
        self.notebook.add(tab, text=_("Rules"))
        self.rules_tree = resizable_columns(make_tree(
            tab, [("types", _("Element types"), 300, "w"), ("purpose", _("Purpose"), 330, "w"),
                  ("pen", _("Pen"), 240, "w")], height=7))
        self.rules_tree.container.grid(row=0, column=0, sticky="nsew")
        self.rules_tree.bind("<<TreeviewSelect>>", lambda _e: self._rule_to_editor())

        editor = ttk.LabelFrame(tab, text=_("Rule"), padding=8)
        editor.grid(row=1, column=0, sticky="ew", pady=(8, 0))
        editor.columnconfigure(1, weight=1)
        editor.columnconfigure(3, weight=3)
        ttk.Label(editor, text=_("Element types")).grid(row=0, column=0, sticky="nw", padx=(0, 8))
        types_frame = ttk.Frame(editor)
        types_frame.grid(row=0, column=1, sticky="nsew")
        types_frame.columnconfigure(0, weight=1)
        types_frame.rowconfigure(0, weight=1)
        self.types_list = tk.Listbox(types_frame, selectmode="extended", height=8, width=24, exportselection=False)
        self.types_list.grid(row=0, column=0, sticky="nsew")
        scrollbar = ttk.Scrollbar(types_frame, orient="vertical", command=self.types_list.yview)
        scrollbar.grid(row=0, column=1, sticky="ns")
        self.types_list.configure(yscrollcommand=scrollbar.set)
        self.types_list.bind("<<ListboxSelect>>", lambda _e: self._fill_purposes())

        ttk.Label(editor, text=_("Purpose")).grid(row=0, column=2, sticky="nw", padx=(12, 8))
        purpose_frame = ttk.Frame(editor)
        purpose_frame.grid(row=0, column=3, sticky="nsew")
        purpose_frame.columnconfigure(0, weight=1)
        purpose_frame.rowconfigure(0, weight=1)
        self.purpose_tree = ttk.Treeview(purpose_frame, columns=("api",), height=8, show="tree headings",
                                         selectmode="browse")
        self.purpose_tree.heading("#0", text=_("Purpose"), anchor="w")
        self.purpose_tree.heading("api", text=_("API name"), anchor="w")
        self.purpose_tree.column("#0", width=360, stretch=False)
        self.purpose_tree.column("api", width=220, stretch=False)
        self.purpose_tree.grid(row=0, column=0, sticky="nsew")
        scrollbar = ttk.Scrollbar(purpose_frame, orient="vertical", command=self.purpose_tree.yview)
        scrollbar.grid(row=0, column=1, sticky="ns")
        xscrollbar = ttk.Scrollbar(purpose_frame, orient="horizontal", command=self.purpose_tree.xview)
        xscrollbar.grid(row=1, column=0, sticky="ew")
        self.purpose_tree.configure(yscrollcommand=scrollbar.set, xscrollcommand=xscrollbar.set)
        self.purpose_tree.bind("<<TreeviewSelect>>", lambda _e: self._purpose_picked())
        self.purpose_tree.bind("<ButtonRelease-1>", self._purpose_clicked)

        ttk.Label(editor, text=_("Pen")).grid(row=1, column=0, sticky="w", padx=(0, 8), pady=(6, 0))
        pen_row = ttk.Frame(editor)
        pen_row.grid(row=1, column=1, columnspan=3, sticky="w", pady=(6, 0))
        self.pen = tk.StringVar()
        self.pen_box = ttk.Combobox(pen_row, textvariable=self.pen, width=34)
        self.pen_box.pack(side="left")
        self.pen_table_button = ttk.Button(pen_row, text=_("Pen table..."),
                                           command=self.window.guarded(self.open_pen_table))
        self.pen_table_button.pack(side="left", padx=(6, 0))
        self.pen_swatch = tk.Label(pen_row, width=3, relief="solid", borderwidth=1)
        self.pen_swatch.pack(side="left", padx=(6, 0))
        self.pen_info = ttk.Label(pen_row, text="", style="Muted.TLabel")
        self.pen_info.pack(side="left", padx=(6, 0))
        self.pen.trace_add("write", lambda *_a: self._show_pen())

        buttons = ttk.Frame(editor)
        buttons.grid(row=2, column=0, columnspan=4, sticky="ew", pady=(8, 0))
        ttk.Button(buttons, text=_("Add rule"), command=self.window.guarded(self.add_rule)).pack(side="left")
        ttk.Button(buttons, text=_("Change rule"), command=self.window.guarded(self.change_rule)).pack(side="left",
                                                                                                    padx=(6, 0))
        ttk.Button(buttons, text=_("Remove rule"), command=self.window.guarded(self.remove_rule)).pack(side="left",
                                                                                                    padx=(6, 0))
        ttk.Button(buttons, text=_("Import rules..."), command=self.window.guarded(self.import_rules)).pack(side="right")
        ttk.Button(buttons, text=_("Export rules..."), command=self.window.guarded(self.export_rules)).pack(side="right",
                                                                                                         padx=(0, 6))
        note = ttk.Label(tab, style="Muted.TLabel", justify="left", text=_(
            "A rule for fewer element types overrides one for more types. The script changes which pen an element "
            "uses; to change the colour or weight of a pen everywhere, change the pen in the pen set instead (Options > "
            "Element Attributes > Pens & Colors). The pen table itself is never changed."))
        note.grid(row=2, column=0, sticky="ew", pady=(6, 0))
        tab.bind("<Configure>", lambda e: note.configure(wraplength=max(300, e.width - 24)))

    def _build_preview(self) -> None:
        tab = ttk.Frame(self.notebook, padding=8)
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        tab.rowconfigure(3, weight=1)
        self.notebook.add(tab, text=_("Preview and report"))
        self.preview_note = ttk.Label(tab, text=_("Press Preview to see what the rules change."), justify="left")
        self.preview_note.grid(row=0, column=0, sticky="ew", pady=(0, 6))
        tab.bind("<Configure>", lambda e: self.preview_note.configure(wraplength=max(300, e.width - 24)))
        self.changes_tree = resizable_columns(make_tree(
            tab, [("type", _("Element type"), 160, "w"), ("purpose", _("Purpose"), 280, "w"),
                  ("from", _("From pen"), 110, "e"), ("to", _("To pen"), 90, "e"), ("elements", _("Elements"), 80, "e")],
            height=9))
        self.changes_tree.container.grid(row=1, column=0, sticky="nsew")
        ttk.Label(tab, text=_("Skipped, with the reason")).grid(row=2, column=0, sticky="w", pady=(8, 4))
        self.skipped_tree = resizable_columns(make_tree(
            tab, [("type", _("Element type"), 160, "w"), ("purpose", _("Purpose"), 280, "w"),
                  ("reason", _("Reason"), 380, "w"), ("elements", _("Elements"), 80, "e")], height=6))
        self.skipped_tree.container.grid(row=3, column=0, sticky="nsew")
        buttons = ttk.Frame(tab)
        buttons.grid(row=4, column=0, sticky="ew", pady=(6, 0))
        ttk.Button(buttons, text=_("Select these elements"),
                   command=self.window.guarded(self.select_skipped)).pack(side="left")
        ttk.Button(buttons, text=_("Export report..."), command=self.window.guarded(self.export_report)).pack(side="right")

    # -- progress and cancelling --

    def _request_cancel(self) -> None:
        self.cancel_requested = True

    def _step(self, text: str, done: int, total: int) -> None:
        """ Shows the progress in the window and the palette; raises Cancelled once the user asked to stop. """
        self.window.set_status(f"{text} {done}/{total}" if total else text)
        self.root.update()
        if show_progress(text, done, total):
            self.cancel_requested = True
        if self.cancel_requested:
            raise Cancelled()

    def _working(self, text: str):
        self.cancel_requested = False
        self.cancel_button.state(["!disabled"])
        return self.window.busy(text)

    def _done_working(self) -> None:
        self.cancel_button.state(["disabled"])
        end_progress()

    # -- names --

    def type_label(self, element_type: str) -> str:
        if element_type == ALL_TYPES:
            return _("All types")
        return self.type_names.get(element_type) or (TYPE_NAMES_DE.get(element_type) if LANGUAGE == "de" else None) \
            or element_type

    def purpose_label(self, purpose: str, element_type: str | None = None) -> str:
        """ The name of a purpose. A pen field of its own is named for element_type, or, without one, with
        the element types that have it. """
        if purpose in PURPOSES:
            return _(PURPOSES[purpose])
        if purpose.startswith("field:"):
            name = purpose[6:]
            if element_type and element_type != ALL_TYPES:
                return field_label(name, element_type) or _("Pen field {name}", name=name)
            types = [t for t in ELEMENT_TYPES if t in self.field_types.get(purpose, ())]
            label = field_label(name, types[0] if len(types) == 1 else None) or _("Pen field {name}", name=name)
            return f"{label} ({short_list(self.type_label(t) for t in types)})" if types else label
        if purpose.startswith("gdlshown:"):
            return _("Library part: {shown}", shown=purpose[9:])
        if purpose in self.purpose_labels:
            return self.purpose_labels[purpose]
        if purpose.startswith("gdl:"):
            return _("Library part parameter {name}", name=purpose[4:])
        return purpose

    def purpose_api_names(self, purpose: str, element_type: str | None = None) -> str:
        """ The Archicad API names behind a purpose: pen fields, or GDL parameter names. """
        if purpose.startswith("field:"):
            return purpose[6:]
        if purpose.startswith("gdl:"):
            return purpose[4:]
        if purpose.startswith("gdlshown:"):
            return ", ".join(sorted(self.gdl_names.get(purpose[9:], ())))
        names = {field_name(f["path"]) for t, fields in self.pen_fields.items() for f in fields
                 if f["purpose"] == purpose and (element_type in (None, ALL_TYPES) or t == element_type)}
        return ", ".join(sorted(names))

    def _index_purposes(self) -> None:
        """ Which element types have each pen field of its own, from the field definitions and what was read. """
        types: dict[str, set] = defaultdict(set)
        for element_type, fields in self.pen_fields.items():
            for field in fields:
                if field["purpose"].startswith("field:"):
                    types[field["purpose"]].add(element_type)
        for slot in self.slots:
            if slot["purpose"].startswith("field:"):
                types[slot["purpose"]].add(slot["type"])
        self.field_types = dict(types)

    def pen_label(self, pen: int | None) -> str:
        if pen is None:
            return _("building material")
        description = (self.pens.get(pen) or {}).get("description")
        return f"{pen} – {description}" if description else str(pen)

    # -- start --

    def load(self) -> None:
        with self.window.busy(_("Reading the project...")):
            try:
                info = run_command("GetProductInfo")
                self.archicad_version = int(info.get("version") or 0)
            except (ArchicadError, ValueError, TypeError):
                self.archicad_version = 0
            try:
                project = run_tapir("GetProjectInfo")
                self.project_name = "Untitled" if project.get("isUntitled") else str(project.get("projectName") or "Untitled")
            except ArchicadError:
                self.project_name = "Untitled"
            self._read_type_names()
            self._read_pens()
            self._read_stories()
            self._read_field_definitions()
            self._index_purposes()
        self._load_data()
        self._fill_types()
        self._fill_purposes()
        self._fill_rules()
        # Nothing is read before the user chose the scope and pressed Read model: a large model takes long.
        self.window.set_status(_("Choose the scope, then press Read model."))

    def _read_type_names(self) -> None:
        try:
            names = run_tapir("GetElementTypeNames", {"elementTypes": ELEMENT_TYPES}).get("names", [])
        except ArchicadError:
            return  # Archicad 25 and 26: the names of TYPE_NAMES_DE / the API names
        for element_type, item in zip(ELEMENT_TYPES, names):
            if isinstance(item, dict) and item.get("name"):
                self.type_names[element_type] = str(item["name"])

    def _read_pens(self) -> None:
        self.pens = {}
        try:
            pens = run_tapir("GetPens").get("pens", [])
        except ArchicadError as e:
            print(f"The pens of the pen table cannot be read here (Archicad 27 and later): {e}")
            pens = []
        for pen in pens:
            if not isinstance(pen, dict) or "index" not in pen:
                continue
            color = pen.get("color") or {}
            rgb = "#{:02x}{:02x}{:02x}".format(*(max(0, min(255, round(float(color.get(c, 0)) * 255)))
                                                 for c in ("red", "green", "blue")))
            self.pens[int(pen["index"])] = {"description": str(pen.get("description") or ""), "color": rgb,
                                            "width": pen.get("width")}
        self.pen_count = max(self.pens) if self.pens else None
        self.pen_box.configure(values=[self.pen_label(i) for i in sorted(self.pens)])

    def _read_stories(self) -> None:
        try:
            stories = run_tapir("GetStories").get("stories", [])
        except ArchicadError:
            stories = []
        self.stories = {int(s["index"]): str(s.get("name") or "") for s in stories if "index" in s}
        labels = [f"{index}: {name}" for index, name in sorted(self.stories.items(), reverse=True)]
        self.story_box.configure(values=labels)

    def _read_field_definitions(self) -> None:
        """ The pen fields Tapir can write for each element type (Archicad 29 and later). """
        self.pen_fields = {}
        self.fields_available = True
        for element_type in ELEMENT_TYPES:
            try:
                definitions = run_tapir("GetElementFieldDefinitions", {"elementType": element_type}).get("fields", [])
            except ArchicadError as e:
                if "not available in this Archicad version" in str(e) or "is not supported" in str(e).lower() \
                        or self.archicad_version and self.archicad_version < 29:
                    self.fields_available = False
                    print(f"The element fields are not available here: {e}")
                    self._typed_pen_fields()
                    return
                print(f"No pen fields for {element_type}: {e}")
                continue
            fields = []
            for definition in definitions:
                if not is_pen_field(definition):
                    continue
                purpose = classify_field(element_type, definition["path"])
                if purpose:
                    fields.append({"path": definition["path"], "kind": definition["kind"], "purpose": purpose})
            if fields:
                self.pen_fields[element_type] = fields

    def _typed_pen_fields(self) -> None:
        """ Archicad 25 to 28: the pen keys of the Modify<Type> commands stand in for the field table. """
        self.pen_fields = {}
        for element_type, (_command, _list_key, keys) in TYPED_PENS.items():
            fields = []
            for key in keys:
                purpose = classify_field(element_type, key)
                if purpose:
                    fields.append({"path": key, "kind": "SignedInt", "purpose": purpose})
            if fields:
                self.pen_fields[element_type] = fields

    # -- saved data --

    def _data_file(self) -> Path:
        name = re.sub(r"[^\w\- ]+", "_", self.project_name).strip() or "Untitled"
        return settings_folder() / "PenStandard" / f"{name}.json"

    def _load_data(self) -> None:
        try:
            with open(self._data_file(), encoding="utf-8") as file:
                data = json.load(file)
        except (OSError, ValueError):
            data = {}
        if not isinstance(data, dict):
            data = {}
        self.rules = [r for r in data.get("rules", []) if valid_rule(r)]
        options = data.get("options") if isinstance(data.get("options"), dict) else {}
        if options.get("scope") in ("project", "selection", "currentStory", "story"):
            self.scope.set(options["scope"])
        if isinstance(options.get("story"), int) and options["story"] in self.stories:
            self.story.set(f"{options['story']}: {self.stories[options['story']]}")
        for key, var in (("visibleOnly", self.visible_only), ("overrideMaterial", self.override_material),
                         ("libraryParts", self.include_library_parts)):
            if isinstance(options.get(key), bool):
                var.set(options[key])
        language = read_global_settings().get("language")
        if language in LANGUAGES:
            self.language.set(_(LANGUAGES[language]))

    def save_data(self) -> None:
        data = {"rules": self.rules, "options": {
            "scope": self.scope.get(), "story": self._story_index(), "visibleOnly": bool(self.visible_only.get()),
            "overrideMaterial": bool(self.override_material.get()), "libraryParts": bool(self.include_library_parts.get())}}
        path = self._data_file()
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            with open(path, "w", encoding="utf-8") as file:
                json.dump(data, file, indent=1, ensure_ascii=False)
        except OSError as e:
            print(f"Cannot save the rules to {path}: {e}")
        language = next((key for key, label in LANGUAGES.items() if _(label) == self.language.get()), "auto")
        write_global_settings({**read_global_settings(), "language": language})

    def _story_index(self) -> int | None:
        text = self.story.get()
        try:
            return int(text.split(":", 1)[0]) if text else None
        except ValueError:
            return None

    # -- reading the model --

    def _read_options(self) -> tuple:
        return (self.scope.get(), self._story_index(), bool(self.visible_only.get()),
                bool(self.include_library_parts.get()))

    def _filters(self) -> list[str]:
        filters = []
        if self.visible_only.get():
            filters += ["IsVisibleByLayer", "IsVisibleByRenovation"]
        if self.scope.get() == "currentStory":
            filters.append("OnActualFloor")
        return filters

    def _elements_by_type(self, types: list[str]) -> dict[str, list[dict]]:
        """ The elements of the scope, per type. """
        result: dict[str, list[dict]] = {}
        scope = self.scope.get()
        if scope == "selection":
            selected = run_tapir("GetSelectedElements").get("elements", [])
            if not selected:
                raise ArchicadError(_("Nothing is selected. Select the elements first, or pick another scope."))
            details = get_details_of_elements(selected, ["type"])
            for element, detail in zip(selected, details):
                element_type = detail.get("type") if isinstance(detail, dict) else None
                if element_type in types:
                    result.setdefault(element_type, []).append(element)
            return result
        if scope == "story" and self._story_index() is None:
            raise ArchicadError(_("Pick the story first."))
        filters = self._filters()
        for number, element_type in enumerate(types):
            self._step(_("Listing the elements..."), number, len(types))
            parameters = {"elementType": element_type}
            if filters:
                parameters["filters"] = filters
            try:
                elements = run_tapir("GetElementsByType", parameters).get("elements", [])
            except ArchicadError as e:
                print(f"Skipping {element_type}: {e}")
                continue
            if scope == "story" and elements:
                kept = []
                for chunk in batched(elements, FILTER_BATCH):
                    kept += run_tapir("FilterElements", {"elements": chunk, "floorIndices": [self._story_index()]}) \
                        .get("elements", [])
                elements = kept
            if elements:
                result[element_type] = elements
        return result

    def _find_blocked(self, elements: list[dict]) -> dict[str, str]:
        """ The elements a pen change cannot reach, with the reason: from a hotlinked module, or not editable
        (locked, on a locked or hidden layer, or in Teamwork not reserved by you). """
        blocked = {}
        for chunk in batched(elements, FILTER_BATCH):
            hotlinked = run_tapir("FilterElements", {"elements": chunk, "fromHotlink": True}).get("elements", [])
            editable = run_tapir("FilterElements", {"elements": chunk, "filters": ["IsEditable"]}).get("elements", [])
            hotlinked_ids = {e["elementId"]["guid"] for e in hotlinked}
            editable_ids = {e["elementId"]["guid"] for e in editable}
            for element in chunk:
                guid = element["elementId"]["guid"]
                if guid in hotlinked_ids:
                    blocked[guid] = _("in a hotlinked module")
                elif guid not in editable_ids:
                    blocked[guid] = _("not editable: locked, on a locked or hidden layer, or not reserved in Teamwork")
        return blocked

    def _scope_text(self) -> str:
        scope = self.scope.get()
        if scope == "story":
            return _("story {story}", story=self.story.get() or "?")
        return {"project": _("the whole project"), "selection": _("the selection"),
                "currentStory": _("the current story")}.get(scope, scope)

    def read_model(self, reason: str | None = None) -> None:
        """ Reads the pens of the elements of the scope; reason says why, when it is not the Read model button. """
        self.save_data()
        self.model_read = False
        text = reason or _("Reading the pens of {scope}...", scope=self._scope_text())
        try:
            with self._working(text):
                self._read_model()
        except Cancelled:
            self.window.set_status(_("Cancelled."), "warning")
            return
        finally:
            self._done_working()
        self.model_read = True
        self.read_with = self._read_options()
        self._index_purposes()
        self._fill_in_use()
        self._fill_types()
        self._fill_purposes()
        self._fill_rules()
        self.window.set_status(_("Read {slots} pen(s) of {elements} element(s) in {scope}.", slots=len(self.slots),
                                 elements=self.element_count, scope=self._scope_text()), "success")

    def _read_model(self) -> None:
        types = list(self.pen_fields)
        if self.include_library_parts.get():
            types += [t for t in LIBRARY_PART_TYPES if t not in types]
        if not self.fields_available:
            # Archicad 25 to 28: no element fields; the elements of the other types are named as not reachable
            types_without = [t for t in ELEMENT_TYPES if t not in types]
        else:
            types_without = []
        by_type = self._elements_by_type(types + types_without)
        self.slots = []
        self.not_reachable = []
        self.purpose_labels = {}
        self.gdl_names = defaultdict(set)
        self.gdl_parts = defaultdict(set)
        self.gdl_elements = defaultdict(set)
        all_elements = [e for t in types for e in by_type.get(t, [])]
        self.element_count = len(all_elements)
        for element_type in types_without:
            count = len(by_type.get(element_type, []))
            if count:
                self.not_reachable.append((element_type, _(
                    "Archicad {version}: Tapir has no command for the pens of this type (element fields: Archicad 29 and later)",
                    version=self.archicad_version),
                    count))
        self._step(_("Checking which elements can be changed..."), 0, 0)
        self.blocked = self._find_blocked(all_elements)

        total = len(all_elements)
        done = 0
        for element_type in types:
            elements = by_type.get(element_type, [])
            fields = self.pen_fields.get(element_type, [])
            if fields and not self.fields_available:
                self._read_typed_pens(element_type, elements, fields, done, total)
                done += len(elements)
            elif fields:
                paths = [f["path"] for f in fields]
                by_path = {f["path"]: f for f in fields}
                for chunk in batched(elements, READ_BATCH):
                    self._step(_("Reading the pens of {type}...", type=self.type_label(element_type)), done, total)
                    answers = run_tapir("GetElementFields", {"elements": chunk, "fields": paths}).get("elementFields", [])
                    for element, answer in zip(chunk, answers):
                        if not isinstance(answer, dict) or "fields" not in answer:
                            continue
                        for path, value in answer["fields"].items():
                            field = by_path.get(path)
                            if field is None:
                                continue
                            optional = field["kind"] == "OverriddenPen"
                            if optional:
                                pen = int(value.get("value", 0)) if isinstance(value, dict) and value.get("hasValue") else None
                            elif isinstance(value, int) and not isinstance(value, bool):
                                pen = value
                            else:
                                continue
                            self.slots.append({"guid": element["elementId"]["guid"], "type": element_type, "source": "field",
                                               "key": path, "purpose": field["purpose"], "pen": pen, "optional": optional})
                    done += len(chunk)
            if element_type in LIBRARY_PART_TYPES and self.include_library_parts.get():
                self._read_gdl_pens(element_type, elements, done, total)
                if not fields:
                    done += len(elements)

    def _read_typed_pens(self, element_type: str, elements: list[dict], fields: list[dict], done: int, total: int) -> None:
        """ Archicad 25 to 28: the pens of a type from GetDetailsOfElements (written later by its Modify command). """
        by_key = {f["path"]: f for f in fields}
        for chunk in batched(elements, READ_BATCH):
            self._step(_("Reading the pens of {type}...", type=self.type_label(element_type)), done, total)
            try:
                answers = run_tapir("GetDetailsOfElements", {"elements": chunk, "fields": ["details"]}) \
                    .get("detailsOfElements", [])
            except ArchicadError as e:
                print(f"Cannot read the pens of {element_type}: {e}")
                self.not_reachable.append((element_type, _("the pens cannot be read"), len(chunk)))
                continue
            for element, answer in zip(chunk, answers):
                if not isinstance(answer, dict) or "details" not in answer:
                    continue
                for key, value in find_pen_values(answer["details"], set(by_key)).items():
                    optional = isinstance(value, dict)
                    if optional:
                        pen = int(value["penIndex"]) if value.get("overridden") and "penIndex" in value else None
                    else:
                        pen = value
                    self.slots.append({"guid": element["elementId"]["guid"], "type": element_type, "source": "typed",
                                       "key": key, "purpose": by_key[key]["purpose"], "pen": pen, "optional": optional})
            done += len(chunk)

    def _read_gdl_pens(self, element_type: str, elements: list[dict], done: int, total: int) -> None:
        for chunk in batched(elements, GDL_BATCH):
            self._step(_("Reading the library part pens of {type}...", type=self.type_label(element_type)), done, total)
            try:
                answers = run_tapir("GetGDLParametersOfElements", {"elements": chunk, "includePossibleValues": False}) \
                    .get("gdlParametersOfElements", [])
            except ArchicadError as e:
                print(f"Cannot read the parameters of {element_type}: {e}")
                self.not_reachable.append((element_type, _("the library part parameters cannot be read"), len(chunk)))
                continue
            parts = self._library_part_names(element_type, chunk)
            for element, answer in zip(chunk, answers):
                if not isinstance(answer, dict) or "parameters" not in answer:
                    continue
                guid = element["elementId"]["guid"]
                for parameter in answer["parameters"]:
                    if parameter.get("type") != "PenColor" or "dimension1" in parameter:
                        continue
                    flags = parameter.get("flags") or []
                    if "Hidden" in flags:
                        continue
                    value = parameter.get("value")
                    if not isinstance(value, (int, float)) or isinstance(value, bool):
                        continue
                    name = str(parameter.get("name") or "")
                    purpose = classify_gdl_parameter(name)
                    slot = {"guid": guid, "type": element_type, "source": "gdl", "key": name,
                            "purpose": purpose, "pen": int(value), "optional": False}
                    if purpose.startswith("gdl:"):
                        # One pen has a different GDL name in each part (Pen-Font, T-Pen, ...): such pens are listed
                        # under the name the object settings show, with the GDL names behind it.
                        shown = str(parameter.get("displayName") or "").strip() or name
                        self.purpose_labels[purpose] = _("Library part: {shown} ({name})", shown=shown, name=name)
                        slot["group"] = f"gdlshown:{shown}"
                        self.gdl_names[shown].add(name)
                        self.gdl_elements[name].add(guid)
                        if guid in parts:
                            self.gdl_parts[name].add(parts[guid])
                    if "Disabled" in flags or parameter.get("isLocked"):
                        slot["locked"] = True
                    self.slots.append(slot)
            done += len(chunk)

    def _library_part_names(self, element_type: str, chunk: list[dict]) -> dict[str, str]:
        """ guid -> the name of the element's library part, to count the parts behind a pen parameter. Skylights
        are not answered (the elements are counted then). """
        if element_type not in ("Object", "Lamp", "Window", "Door"):
            return {}
        try:
            answers = run_tapir("GetMissingLibPartNames", {"elements": chunk}).get("libPartNames", [])
        except ArchicadError as e:
            print(f"The library part names of {element_type} cannot be read: {e}")
            return {}
        return {element["elementId"]["guid"]: str(answer["libPartName"]) for element, answer in zip(chunk, answers)
                if isinstance(answer, dict) and answer.get("libPartName")}

    # -- pens in use --

    def _in_use(self) -> dict[tuple[str, str], tuple[Counter, set, set]]:
        """ (type, purpose) -> (pen -> count, element guids, API names of the pen fields or parameters). """
        groups: dict[tuple[str, str], tuple[Counter, set, set]] = {}
        for slot in self.slots:
            counter, guids, keys = groups.setdefault((slot["type"], slot_group(slot)), (Counter(), set(), set()))
            counter[slot["pen"]] += 1
            guids.add(slot["guid"])
            keys.add(slot["key"] if slot["source"] == "gdl" else field_name(slot["key"]))
        return groups

    def _fill_in_use(self) -> None:
        tree = self.in_use_tree
        tree.delete(*tree.get_children())
        self._in_use_rows = {}
        groups = self._in_use()
        order = {t: i for i, t in enumerate(ELEMENT_TYPES)}
        purpose_order = {p: i for i, p in enumerate(PURPOSES)}
        for (element_type, purpose), (counter, guids, keys) in sorted(
                groups.items(), key=lambda g: (order.get(g[0][0], 99), purpose_order.get(g[0][1], 99),
                                               self.purpose_label(g[0][1], g[0][0]).lower())):
            pens = ", ".join(f"{self._short_pen(pen)}: {count}" for pen, count in counter.most_common())
            most = counter.most_common(1)[0][0]
            item = tree.insert("", "end", values=(self.type_label(element_type), self.purpose_label(purpose, element_type),
                                                  pens, len(guids), self._short_pen(most), ", ".join(sorted(keys))))
            self._in_use_rows[item] = (element_type, purpose, most, sorted(guids))
        notes = []
        if not self.fields_available:
            notes.append(_("This Archicad ({version}) has no element field table (Archicad 29 and later): the pens of "
                           "walls, slabs, columns, beams, roofs, shells, morphs, curtain walls, doors, windows and "
                           "skylights are read and written with their own commands, and the library part pens too. "
                           "Other types are not reachable.", version=self.archicad_version or "?"))
        for element_type, reason, count in self.not_reachable:
            notes.append(f"{self.type_label(element_type)}: {count} × {reason}")
        if self.blocked:
            notes.append(_("{count} element(s) cannot be changed (see the preview for why).", count=len(self.blocked)))
        if not self.pens:
            notes.append(_("The pen table cannot be read here (Archicad 27 and later): pens are picked by number."))
        notes.insert(0, _(
            "Pens of {elements} element(s) in {scope}. Select rows and press Rule from the most frequent pen to start "
            "the rules from what the model mostly uses.", elements=self.element_count, scope=self._scope_text()))
        self.in_use_note.configure(text="\n".join(notes))

    def _short_pen(self, pen: int | None) -> str:
        return _("BM") if pen is None else str(pen)

    def rules_from_most_frequent(self) -> None:
        rows = [self._in_use_rows[i] for i in self.in_use_tree.selection() if i in self._in_use_rows]
        if not rows:
            self.window.set_status(_("Select one or more rows first."), "warning")
            return
        added = 0
        for element_type, purpose, most, _guids in rows:
            if most is None:
                continue
            self.rules = [r for r in self.rules if not (r["purpose"] == purpose and r["types"] == [element_type])]
            self.rules.append({"types": [element_type], "purpose": purpose, "pen": most})
            added += 1
        self._fill_rules()
        self.save_data()
        self.notebook.select(1)
        self.window.set_status(_("{count} rule(s) added. Change the pens there, or merge them into rules for all types.",
                                 count=added), "success")

    def select_in_use(self) -> None:
        guids = sorted({g for i in self.in_use_tree.selection() if i in self._in_use_rows
                        for g in self._in_use_rows[i][3]})
        self._select(guids)

    def _select(self, guids: list[str]) -> None:
        if not guids:
            self.window.set_status(_("Select one or more rows first."), "warning")
            return
        select_elements([{"elementId": {"guid": g}} for g in guids])
        self.window.set_status(_("Selected {count} element(s) in Archicad.", count=len(guids)), "success")

    # -- rules --

    def _fill_types(self, extra: list[str] | tuple = ()) -> None:
        """ The element types of the rule editor: once the model is read, only the types the scope has (and extra,
        the types of the rule being edited); before, every type the script can read. """
        chosen = set(self._chosen_types())
        if self.model_read:
            present = {s["type"] for s in self.slots}
        else:
            present = set(self.pen_fields) | set(LIBRARY_PART_TYPES)
        keys = [t for t in ELEMENT_TYPES if t in present or t in extra]
        keys += [t for t in extra if t not in keys and t != ALL_TYPES]
        self._type_keys = [ALL_TYPES] + keys
        self.types_list.delete(0, "end")
        for number, key in enumerate(self._type_keys):
            label = self.type_label(key)
            if key != ALL_TYPES and key not in present:
                label += "  " + _("(not in the scope)")
            self.types_list.insert("end", label)
            if key in chosen and chosen != {ALL_TYPES}:
                self.types_list.selection_set(number)

    def _chosen_types(self) -> list[str]:
        chosen = [self._type_keys[i] for i in self.types_list.curselection() if i < len(self._type_keys)]
        return [ALL_TYPES] if not chosen or ALL_TYPES in chosen else chosen

    def _available_purposes(self, types: list[str]) -> dict[str, set]:
        """ purpose -> the chosen element types that have it: once the model is read, only what the elements of the
        scope have (library part pens also under their shown name); before, every pen field Tapir can write. """
        found: dict[str, set] = defaultdict(set)
        every = ALL_TYPES in types
        if self.model_read:
            for slot in self.slots:
                if every or slot["type"] in types:
                    for purpose in slot_purposes(slot):
                        found[purpose].add(slot["type"])
        else:
            for element_type, fields in self.pen_fields.items():
                if every or element_type in types:
                    for field in fields:
                        found[field["purpose"]].add(element_type)
        return found

    def _fill_purposes(self, keep: tuple | None = None) -> None:
        """ The purposes as a tree: the standard ones by group first, then the pen fields of their own per element
        type, then the library part parameters by the name the object settings show. keep: (purpose, type) to
        select, by default the one selected now. """
        tree = self.purpose_tree
        keep = keep or self._chosen_purpose_item()
        tree.delete(*tree.get_children())
        self._purpose_items = {}
        types = self._chosen_types()
        found = self._available_purposes(types)

        def add(parent: str, purpose: str, element_type: str | None, text: str, api: str, is_open: bool = False) -> str:
            item = tree.insert(parent, "end", text=text, values=(api,), open=is_open)
            self._purpose_items[item] = (purpose, element_type)
            return item

        for title, purposes in PURPOSE_GROUPS:
            present = [p for p in purposes if p in found]
            if present:
                group = tree.insert("", "end", text=_(title), open=True)
                for purpose in present:
                    add(group, purpose, None, self.purpose_label(purpose), self.purpose_api_names(purpose))
        own = [p for p in found if p.startswith("field:")]
        if own:
            group = tree.insert("", "end", text=_("Other pen fields of the element"), open=True)
            shown_types = [t for t in ELEMENT_TYPES if any(t in found[p] for p in own)]
            for element_type in shown_types:
                node = tree.insert(group, "end", text=self.type_label(element_type), open=len(shown_types) <= 3)
                for purpose in sorted((p for p in own if element_type in found[p]),
                                      key=lambda p: self.purpose_label(p, element_type).lower()):
                    add(node, purpose, element_type, self.purpose_label(purpose, element_type), purpose[6:])
        shown_names = sorted((p for p in found if p.startswith("gdlshown:")), key=lambda p: p.lower())
        lone = sorted((p for p in found if p.startswith("gdl:")
                       and not any(p[4:] in self.gdl_names.get(s[9:], ()) for s in shown_names)), key=str.lower)
        if shown_names or lone:
            group = tree.insert("", "end", text=_("Library part parameters"), open=True)
            for shown in shown_names:
                names = sorted(n for n in self.gdl_names.get(shown[9:], ()) if f"gdl:{n}" in found)
                node = add(group, shown, None, f"{shown[9:]}  ({self._count_parts(names)})", ", ".join(names))
                if len(names) > 1:
                    # one step below, for when two GDL names under one shown name mean different pens
                    for name in names:
                        parts = sorted(self.gdl_parts.get(name, ()))
                        add(node, f"gdl:{name}", None, _("only {name}: {parts}", name=name, parts=(
                            short_list(parts) if parts else self._count_parts([name]))), name)
            for purpose in lone:
                add(group, purpose, None, self.purpose_label(purpose), purpose[4:])

        if keep and keep[0] and not self._select_purpose(keep):
            # the purpose of a rule that the scope does not have
            add("", keep[0], keep[1], self.purpose_label(keep[0], keep[1]) + "  " + _("(not in the scope)"),
                self.purpose_api_names(keep[0], keep[1]))
            self._select_purpose(keep)

    def _count_parts(self, names: list[str]) -> str:
        parts = set().union(*(self.gdl_parts.get(n, set()) for n in names)) if names else set()
        if parts:
            return _("{count} library part(s)", count=len(parts))
        elements = set().union(*(self.gdl_elements.get(n, set()) for n in names)) if names else set()
        return _("{count} element(s)", count=len(elements))

    def _select_purpose(self, keep: tuple) -> bool:
        """ Selects the item of (purpose, type), or else the first item of the purpose. """
        purpose, element_type = keep
        items = [i for i, (p, t) in self._purpose_items.items() if p == purpose]
        exact = [i for i in items if self._purpose_items[i][1] == element_type]
        item = (exact or items or [None])[0]
        if item is None:
            return False
        parent = self.purpose_tree.parent(item)
        while parent:
            self.purpose_tree.item(parent, open=True)
            parent = self.purpose_tree.parent(parent)
        self.purpose_tree.selection_set(item)
        self.purpose_tree.see(item)
        return True

    def _chosen_purpose_item(self) -> tuple | None:
        selection = self.purpose_tree.selection()
        return self._purpose_items.get(selection[0]) if selection else None

    def _chosen_purpose(self) -> str | None:
        item = self._chosen_purpose_item()
        return item[0] if item else None

    def _purpose_clicked(self, _event=None) -> None:
        """ A pen field of its own picked under its element type while the rule is for all types: the rule is for
        that type, as another type's field of the same API name (pen, textPen, ...) is another pen. """
        item = self._chosen_purpose_item()
        if not item or not item[1] or ALL_TYPES not in self._chosen_types() or item[1] not in self._type_keys:
            return
        self.types_list.selection_clear(0, "end")
        self.types_list.selection_set(self._type_keys.index(item[1]))
        self._fill_purposes(keep=item)
        self.window.set_status(_("Element types set to {type}: this pen field belongs to {type}.",
                                 type=self.type_label(item[1])))

    def _purpose_picked(self) -> None:
        self._suggest_pen()

    def _chosen_pen(self) -> int:
        text = self.pen.get().strip()
        match = re.match(r"\d+", text)
        if not match:
            raise ArchicadError(_("Enter a pen number, or pick a pen of the list."))
        pen = int(match.group(0))
        if pen < 1 or pen > 255:
            raise ArchicadError(_("A pen number is between 1 and 255."))
        if self.pen_count and pen > self.pen_count:
            raise ArchicadError(_("The active pen table has no pen {pen} (it has {count}).", pen=pen, count=self.pen_count))
        return pen

    def _show_pen(self) -> None:
        match = re.match(r"\s*(\d+)", self.pen.get())
        pen = self.pens.get(int(match.group(1))) if match else None
        if pen:
            self.pen_swatch.configure(background=pen["color"])
            width = pen.get("width")
            self.pen_info.configure(text=f"{pen['description']}  {width:.2f} mm" if isinstance(width, (int, float))
                                    else pen["description"])
        else:
            self.pen_swatch.configure(background=self.root.cget("background"))
            self.pen_info.configure(text=_("not in the active pen table") if match and self.pens else "")

    def _suggest_pen(self) -> None:
        """ The pen most elements of the chosen types use for the chosen purpose, as a start. """
        purpose = self._chosen_purpose()
        types = self._chosen_types()
        counter = Counter(s["pen"] for s in self.slots if purpose in slot_purposes(s) and s["pen"] is not None
                          and (ALL_TYPES in types or s["type"] in types))
        if counter and not self.pen.get().strip():
            self.pen.set(self.pen_label(counter.most_common(1)[0][0]))

    def open_pen_table(self) -> None:
        """ The pens of the active pen table as a matrix of their colours with their numbers, as Archicad's pen
        palettes show them: the current pen is framed, a click picks a pen. """
        if not self.pens:
            self.window.set_status(_("The pen table cannot be read here (Archicad 27 and later): enter the pen number."),
                                   "warning")
            return
        match = re.match(r"\s*(\d+)", self.pen.get())
        current = int(match.group(1)) if match else None
        count = max(self.pens)
        columns, size = 16, 30
        rows = (count + columns - 1) // columns
        top = tk.Toplevel(self.root)
        top.title(_("Pen table"))
        top.transient(self.root)
        top.resizable(False, False)
        canvas = tk.Canvas(top, width=columns * size + 2, height=rows * size + 2, highlightthickness=0,
                           background="#ffffff")
        canvas.pack(padx=8, pady=(8, 4))
        info = ttk.Label(top, text=_("Click a pen to pick it."), style="Muted.TLabel")
        info.pack(fill="x", padx=8, pady=(0, 8))
        for index in range(1, count + 1):
            row, column = divmod(index - 1, columns)
            x, y = column * size + 1, row * size + 1
            color = (self.pens.get(index) or {}).get("color") or "#ffffff"
            canvas.create_rectangle(x + 1, y + 1, x + size - 1, y + size - 1, fill=color, outline="#9e9e9e")
            canvas.create_text(x + size / 2, y + size / 2, text=str(index), fill=text_color_on(color),
                               font=("TkDefaultFont", 8))
            if index == current:
                canvas.create_rectangle(x, y, x + size, y + size, outline="#000000", width=3)
                canvas.create_rectangle(x + 2, y + 2, x + size - 2, y + size - 2, outline="#ffffff", width=1)

        def pen_at(event) -> int | None:
            column, row = int(event.x // size), int(event.y // size)
            index = row * columns + column + 1
            return index if 0 <= column < columns and 1 <= index <= count else None

        def hover(event) -> None:
            index = pen_at(event)
            pen = self.pens.get(index) if index else None
            if pen is None:
                info.configure(text=_("Click a pen to pick it."))
                return
            width = pen.get("width")
            info.configure(text=f"{index} – {pen['description']}" +
                           (f"  {width:.2f} mm" if isinstance(width, (int, float)) else ""))

        def pick(event) -> None:
            index = pen_at(event)
            if index and index in self.pens:
                self.pen.set(self.pen_label(index))
                top.destroy()

        canvas.bind("<Motion>", hover)
        canvas.bind("<Button-1>", pick)
        top.bind("<Escape>", lambda _e: top.destroy())
        button = self.pen_table_button
        x = max(0, min(button.winfo_rootx(), top.winfo_screenwidth() - columns * size - 40))
        y = max(0, min(button.winfo_rooty() + button.winfo_height() + 4, top.winfo_screenheight() - rows * size - 100))
        top.geometry(f"+{x}+{y}")
        top.focus_set()
        top.grab_set()

    def _rule_from_editor(self) -> dict:
        purpose = self._chosen_purpose()
        if purpose is None:
            raise ArchicadError(_("Pick the purpose of the pen."))
        return {"types": self._chosen_types(), "purpose": purpose, "pen": self._chosen_pen()}

    def _fill_rules(self) -> None:
        tree = self.rules_tree
        tree.delete(*tree.get_children())
        for number, rule in enumerate(self.rules):
            types = [t for t in rule["types"] if t != ALL_TYPES]
            tree.insert("", "end", iid=str(number), values=(
                ", ".join(self.type_label(t) for t in rule["types"]),
                self.purpose_label(rule["purpose"], types[0] if len(types) == 1 else None),
                self.pen_label(rule["pen"])))

    def _rule_to_editor(self) -> None:
        selection = self.rules_tree.selection()
        if not selection:
            return
        rule = self.rules[int(selection[0])]
        self.types_list.selection_clear(0, "end")
        self._fill_types(extra=[t for t in rule["types"] if t != ALL_TYPES])
        for i, key in enumerate(self._type_keys):
            if key in rule["types"] and ALL_TYPES not in rule["types"]:
                self.types_list.selection_set(i)
        types = [t for t in rule["types"] if t != ALL_TYPES]
        self._fill_purposes(keep=(rule["purpose"], types[0] if len(types) == 1 else None))
        self.pen.set(self.pen_label(rule["pen"]))

    def add_rule(self) -> None:
        self.rules.append(self._rule_from_editor())
        self._fill_rules()
        self.save_data()
        self.window.set_status(_("Rule added."), "success")

    def change_rule(self) -> None:
        selection = self.rules_tree.selection()
        if not selection:
            self.window.set_status(_("Select the rule to change first."), "warning")
            return
        self.rules[int(selection[0])] = self._rule_from_editor()
        self._fill_rules()
        self.save_data()
        self.window.set_status(_("Rule changed."), "success")

    def remove_rule(self) -> None:
        selection = sorted((int(i) for i in self.rules_tree.selection()), reverse=True)
        for number in selection:
            del self.rules[number]
        self._fill_rules()
        self.save_data()

    def export_rules(self) -> None:
        path = filedialog.asksaveasfilename(parent=self.root, title=_("Export rules"), defaultextension=".json",
                                            filetypes=[(_("Pen rules"), "*.json")] + FILE_TYPES)
        if not path:
            return
        if path.lower().endswith(".json"):
            with open(path, "w", encoding="utf-8") as file:
                json.dump({"penStandardRules": self.rules}, file, indent=1, ensure_ascii=False)
        else:
            write_table(path, *self._rules_table(), sheet_name=_("Rules"))
        self.window.set_status(_("Exported {count} rule(s) to {path}.", count=len(self.rules), path=path), "success")

    def _rules_table(self) -> tuple[list[str], list[list]]:
        """ The rules as a table. The first three columns are what Import reads back, in no language; the
        element types are separated by |, which no CSV separator of Excel uses. """
        headers = ["types", "purpose", "pen", _("Element types"), _("Purpose"), _("Pen")]
        rows = [[TYPE_SEPARATOR.join(r["types"]), r["purpose"], r["pen"],
                 ", ".join(self.type_label(t) for t in r["types"]), self.purpose_label(r["purpose"]),
                 self.pen_label(r["pen"])] for r in self.rules]
        return headers, rows

    def _known_type_names(self) -> dict[str, str]:
        """ The element type names Import takes without asking Archicad, in lower case: the API names, the names
        Archicad shows, the German names and the words for all types. """
        known = {name.lower(): ALL_TYPES for name in (ALL_TYPES, "All types", GERMAN["All types"])}
        for element_type in ELEMENT_TYPES:
            for name in (element_type, self.type_names.get(element_type), TYPE_NAMES_DE.get(element_type)):
                if name:
                    known.setdefault(name.strip().lower(), element_type)
        return known

    def _resolve_type_names(self, names: list[str]) -> dict[str, tuple[list[str], list[str]]]:
        """ Looks the names up among the element types with ResolveNames, which also knows the names the
        Archicad interface shows in its language (Archicad 27 and later): name -> (API types found, close
        matches as "name (API type)"). """
        try:
            answer = run_tapir("ResolveNames", {"names": [{"name": n, "kind": "ElementType"} for n in names],
                                                "maxCloseMatches": 3})
        except ArchicadError as e:
            print(f"The element type names cannot be looked up in Archicad: {e}")
            return {}
        resolved = {}
        for name, result in zip(names, answer.get("results") or []):
            if not isinstance(result, dict):
                continue
            found = [m.get("elementType") for m in result.get("found") or [] if isinstance(m, dict) and m.get("elementType")]
            close = [f"{m.get('name')} ({m.get('elementType')})" if m.get("name") != m.get("elementType")
                     else str(m.get("name")) for m in result.get("closeMatches") or []
                     if isinstance(m, dict) and m.get("elementType") in ELEMENT_TYPES]
            resolved[name] = (found, close)
        return resolved

    def _read_rule_file(self, path: str) -> list[dict]:
        if path.lower().endswith(".json"):
            try:
                data = json.loads(read_text(path))
            except json.JSONDecodeError as e:
                raise ValueError(_("the file is not valid JSON (line {line}, column {column}: {error}).",
                                   line=e.lineno, column=e.colno, error=e.msg)) from None
            return rules_from_json(data)
        if path.lower().endswith(".xlsx"):
            return rules_from_rows(read_xlsx_rows(path))
        return rules_from_rows(read_csv_rows(path))

    def import_rules(self) -> None:
        path = filedialog.askopenfilename(parent=self.root, title=_("Import rules"), filetypes=[
            (_("Pen rules, Excel or CSV"), "*.json *.xlsx *.csv"), (_("Pen rules"), "*.json"),
            (_("Excel workbook"), "*.xlsx"), ("CSV", "*.csv")])
        if not path:
            return
        try:
            candidates = self._read_rule_file(path)
        except (OSError, ValueError, zipfile.BadZipFile, ET.ParseError, csv.Error) as e:
            self.window.set_status(_("Cannot read {path}: {error}", path=path, error=e), "error")
            return
        rules, problems = check_rules(candidates, self._known_type_names(), self._resolve_type_names)
        if problems:
            print(_("Not imported from {path}:", path=path))
            for line in problems:
                print(f"  {line}")
        problem_text = ""
        if problems:
            problem_text = "\n\n" + _("{count} rule(s) are not imported:", count=len(problems)) + "\n" + "\n".join(
                problems[:12]) + ("\n" + _("... and {count} more (see the palette's output).",
                                           count=len(problems) - 12) if len(problems) > 12 else "")
        if not rules:
            messagebox.showwarning(_("Import rules"), _("No valid rules found in {path}.", path=path) + problem_text,
                                   parent=self.root)
            self.window.set_status(_("No valid rules found in {path}.", path=path), "warning")
            return
        replace = True
        if self.rules:
            replace = messagebox.askyesnocancel(_("Import rules"), _(
                "Replace the {old} rule(s) with the {new} imported one(s)?\n\nYes replaces them, No adds the imported "
                "rules to them, Cancel imports nothing.", old=len(self.rules), new=len(rules)) + problem_text,
                                                parent=self.root)
            if replace is None:
                self.window.set_status(_("Import cancelled: the rules are unchanged."))
                return
        elif problems:
            messagebox.showwarning(_("Import rules"), _("{count} rule(s) are imported.", count=len(rules)) + problem_text,
                                   parent=self.root)
        self.rules = rules if replace else self.rules + rules
        self._fill_rules()
        self.save_data()
        if problems:
            self.window.set_status(_("Imported {count} rule(s); {left} left out, each named in the palette's output.",
                                     count=len(rules), left=len(problems)), "warning")
        else:
            self.window.set_status(_("Imported {count} rule(s).", count=len(rules)), "success")

    # -- preview --

    def _plan(self) -> None:
        slots = [s for s in self.slots if s["source"] != "gdl" or self.include_library_parts.get()]
        blocked = dict(self.blocked)
        locked = [s for s in slots if s.get("locked")]
        self.changes, self.skipped, self.unchanged = plan_changes(slots, self.rules, blocked,
                                                                  bool(self.override_material.get()), self.pen_count)
        locked_ids = {(s["guid"], s["key"]) for s in locked}
        for change in [c for c in self.changes if (c["guid"], c["key"]) in locked_ids]:
            self.changes.remove(change)
            self.skipped.append({**change, "reason": _("the library part locks this parameter")})

    def preview(self) -> bool:
        """ Plans the changes of the rules on the pens read; True when it did. It never reads the model itself. """
        self.save_data()
        self.changes = []
        if not self.model_read:
            self.window.set_status(_("Press Read model first: the pens are read only then, for the scope chosen "
                                     "above."), "warning")
            return False
        if self.read_with != self._read_options():
            self.window.set_status(_("The scope or the options changed since the model was read. Press Read model "
                                     "to read the elements of the new scope."), "warning")
            return False
        if not self.rules:
            self.window.set_status(_("Write at least one rule first (Rules tab)."), "warning")
            self.notebook.select(1)
            return False
        self._plan()
        self._fill_preview()
        self.notebook.select(2)
        return True

    def _fill_preview(self, report: list[str] | None = None) -> None:
        tree = self.changes_tree
        tree.delete(*tree.get_children())
        groups: dict[tuple, set] = defaultdict(set)
        for change in self.changes:
            groups[(change["type"], slot_group(change), change["pen"], change["to"])].add(change["guid"])
        order = {t: i for i, t in enumerate(ELEMENT_TYPES)}
        for (element_type, purpose, old, new), guids in sorted(
                groups.items(), key=lambda g: (order.get(g[0][0], 99), g[0][1], str(g[0][2]))):
            tree.insert("", "end", values=(self.type_label(element_type), self.purpose_label(purpose, element_type),
                                           self._short_pen(old), new, len(guids)))
        tree = self.skipped_tree
        tree.delete(*tree.get_children())
        self._skipped_rows = {}
        skipped: dict[tuple, set] = defaultdict(set)
        for slot in self.skipped:
            skipped[(slot["type"], slot_group(slot), slot["reason"])].add(slot["guid"])
        for element_type, reason, count in self.not_reachable:
            item = tree.insert("", "end", values=(self.type_label(element_type), "", reason, count))
            self._skipped_rows[item] = []
        for (element_type, purpose, reason), guids in sorted(skipped.items(), key=lambda g: (order.get(g[0][0], 99), g[0][1])):
            item = tree.insert("", "end", values=(self.type_label(element_type), self.purpose_label(purpose, element_type),
                                                  reason, len(guids)))
            self._skipped_rows[item] = sorted(guids)
        elements = len({c["guid"] for c in self.changes})
        lines = list(report or [])
        if not self.changes:
            lines.append(_("Nothing to do: every element the rules cover already has its pen ({count} pen(s) checked).",
                           count=self.unchanged))
        else:
            lines.append(_("{pens} pen(s) of {elements} element(s) would change; {unchanged} already have the pen of their "
                           "rule. Nothing changes before Apply.", pens=len(self.changes), elements=elements,
                           unchanged=self.unchanged))
        lines += self._pen_set_hints()
        self.report_lines = lines
        self.preview_note.configure(text="\n".join(lines))

    def _pen_set_hints(self) -> list[str]:
        """ Where a rule moves every element it covers from one pen that nothing else uses, changing that pen in
        the pen set would look the same without changing elements. """
        hints = []
        used_by: dict[int, set] = defaultdict(set)
        for slot in self.slots:
            if slot["pen"] is not None:
                used_by[slot["pen"]].add((slot["type"], slot["purpose"]))
        by_rule: dict[int, list[dict]] = defaultdict(list)
        for change in self.changes:
            by_rule[id(pick_rule(self.rules, change["type"], slot_purposes(change)))].append(change)
        for changes in by_rule.values():
            olds = {c["pen"] for c in changes}
            if len(olds) != 1 or None in olds:
                continue
            old = olds.pop()
            covered = {(c["type"], c["purpose"]) for c in changes}
            if used_by[old] <= covered:
                hints.append(_("Pen {old} is used only where it changes to pen {new}: changing pen {old} in the pen set "
                               "would give the same look without changing elements.", old=old, new=changes[0]["to"]))
        return hints

    def select_skipped(self) -> None:
        guids = sorted({g for i in self.skipped_tree.selection() for g in self._skipped_rows.get(i, [])})
        self._select(guids)

    # -- apply --

    def apply(self) -> None:
        if not self.preview():
            return
        if not self.changes:
            self.window.set_status(_("Nothing to do."), "success")
            return
        elements = len({c["guid"] for c in self.changes})
        if not self.window.ask_ok_cancel(_("Apply"), _(
                "Change {pens} pen(s) of {elements} element(s), as the preview lists them?\n\n{skipped} pen(s) are "
                "skipped. Archicad's Undo takes the change back.", pens=len(self.changes), elements=elements,
                skipped=len(self.skipped))):
            return
        field_changes: dict[str, dict] = defaultdict(dict)
        gdl_changes: dict[str, list] = defaultdict(list)
        typed_changes: dict[str, dict[str, dict]] = defaultdict(lambda: defaultdict(dict))
        for change in self.changes:
            if change["source"] == "typed":
                typed_changes[change["type"]][change["guid"]][change["key"]] = \
                    {"overridden": True, "penIndex": change["to"]} if change["optional"] else change["to"]
            elif change["source"] == "field":
                field_changes[change["guid"]][change["key"]] = {"hasValue": True, "value": change["to"]} \
                    if change["optional"] else change["to"]
            else:
                gdl_changes[change["guid"]].append({"name": change["key"], "value": change["to"]})
        failures: list[str] = []
        steps = 0
        changed = 0
        cancelled = False
        try:
            with self._working(_("Changing the pens...")):
                total = len(field_changes) + len(gdl_changes) + sum(len(g) for g in typed_changes.values())
                done = 0
                for element_type, by_guid in typed_changes.items():
                    command, list_key, _keys = TYPED_PENS[element_type]
                    items = [{"elementId": {"guid": g}, **pens} for g, pens in by_guid.items()]
                    for chunk in batched(items, APPLY_BATCH):
                        self._step(_("Changing the pens..."), done, total)
                        results = run_tapir(command, {list_key: chunk}).get("executionResults", [])
                        steps += 1
                        changed += self._count_results(chunk, results, failures)
                        done += len(chunk)
                items = [{"elementId": {"guid": g}, "fields": f} for g, f in field_changes.items()]
                for chunk in batched(items, APPLY_BATCH):
                    self._step(_("Changing the pens..."), done, total)
                    results = run_tapir("SetElementFields", {"elementsWithFields": chunk}).get("executionResults", [])
                    steps += 1
                    changed += self._count_results(chunk, results, failures)
                    done += len(chunk)
                items = [{"elementId": {"guid": g}, "gdlParameters": p} for g, p in gdl_changes.items()]
                for chunk in batched(items, APPLY_BATCH):
                    self._step(_("Changing the library part pens..."), done, total)
                    results = run_tapir("SetGDLParametersOfElements", {"elementsWithGDLParameters": chunk}) \
                        .get("executionResults", [])
                    steps += 1
                    changed += self._count_results(chunk, results, failures)
                    done += len(chunk)
        except Cancelled:
            cancelled = True
        finally:
            self._done_working()
        before = len(self.changes)
        self.read_model(_("Reading the pens of {scope} again, to check which ones Archicad kept...",
                          scope=self._scope_text()))
        if self.model_read:
            self._plan()
        else:
            self.changes, self.skipped, self.unchanged = [], [], 0
            cancelled = True
        report = [_("Changed {changed} element(s) in {steps} Undo step(s) (Edit > Undo in Archicad takes back one at a "
                    "time).", changed=changed, steps=steps),
                  _("The pens of {scope} were read again after Apply, to check which ones Archicad kept.",
                    scope=self._scope_text())]
        if cancelled:
            report.append(_("Cancelled: the pens changed before that stay changed."))
        if failures:
            report.append(_("{count} element(s) were not changed:", count=len(failures)))
            report += [f"  {line}" for line in failures[:20]]
            if len(failures) > 20:
                report.append(_("  ... and {count} more (see the palette's output).", count=len(failures) - 20))
            for line in failures:
                print(line)
        if self.changes:
            report.append(_("After reading the model again, {count} of {before} pen(s) still differ from the rules: "
                            "Archicad did not keep them.", count=len(self.changes), before=before))
        self._fill_preview(report)
        self.notebook.select(2)
        self.window.set_status(report[0], "warning" if failures or cancelled or self.changes else "success")

    def _count_results(self, chunk: list[dict], results: list, failures: list[str]) -> int:
        changed = 0
        types = {s["guid"]: s["type"] for s in self.slots}
        for item, result in zip(chunk, results):
            if isinstance(result, dict) and result.get("success"):
                changed += 1
                continue
            error = (result or {}).get("error") if isinstance(result, dict) else None
            message = error.get("message") if isinstance(error, dict) else str(error or result)
            guid = item["elementId"]["guid"]
            failures.append(f"{self.type_label(types.get(guid, ''))} {guid}: {message}")
        return changed

    # -- export --

    def export_report(self) -> None:
        path = filedialog.asksaveasfilename(parent=self.root, title=_("Export report"), defaultextension=".xlsx",
                                            filetypes=FILE_TYPES)
        if not path:
            return
        change_headers = [_("Element type"), _("Purpose"), _("From pen"), _("To pen"), _("Element GUID")]
        change_rows = [[self.type_label(c["type"]), self.purpose_label(c["purpose"], c["type"]), self._short_pen(c["pen"]), c["to"],
                        c["guid"]] for c in self.changes]
        if not path.lower().endswith(".xlsx"):
            write_table(path, change_headers, change_rows)
        else:
            in_use_rows = []
            for (element_type, purpose), (counter, _guids, keys) in sorted(self._in_use().items()):
                for pen, count in counter.most_common():
                    in_use_rows.append([self.type_label(element_type), self.purpose_label(purpose, element_type),
                                        self._short_pen(pen), count, ", ".join(sorted(keys))])
            skipped_rows = [[self.type_label(s["type"]), self.purpose_label(s["purpose"], s["type"]), self._short_pen(s["pen"]),
                             s["to"], s["reason"], s["guid"]] for s in self.skipped]
            skipped_rows += [[self.type_label(t), "", "", "", reason, f"{count} ×"] for t, reason, count in self.not_reachable]
            write_workbook(path, [
                (_("Report"), [_("Report")], [[line] for line in self.report_lines]),
                (_("Rules"), *self._rules_table()),
                (_("Changes"), change_headers, change_rows),
                (_("Skipped"), [_("Element type"), _("Purpose"), _("From pen"), _("To pen"), _("Reason"), _("Element GUID")],
                 skipped_rows),
                (_("Pens in use"), [_("Element type"), _("Purpose"), _("Pen"), _("Pens"), _("API name")], in_use_rows),
            ])
        self.window.set_status(_("Exported to {path}.", path=path), "success")

    def run(self) -> None:
        self.window.run(on_start=self.load, on_close=self.save_data)


# ---- German ----

TYPE_NAMES_DE = {
    "Wall": "Wand", "Column": "Stütze", "Beam": "Unterzug", "Slab": "Decke", "Roof": "Dach", "Shell": "Schale",
    "Morph": "Morph", "Mesh": "Netz", "CurtainWall": "Fassade", "CurtainWallFrame": "Fassadenprofil",
    "CurtainWallPanel": "Fassadenpaneel", "Stair": "Treppe", "Railing": "Geländer", "Window": "Fenster", "Door": "Tür",
    "Skylight": "Dachfenster", "Object": "Objekt", "Lamp": "Lampe", "Zone": "Zone", "Hatch": "Schraffur", "Line": "Linie",
    "PolyLine": "Polylinie", "Arc": "Bogen", "Circle": "Kreis", "Spline": "Spline", "Text": "Text", "Label": "Beschriftung",
    "Hotspot": "Hotspot", "Dimension": "Bemaßung", "RadialDimension": "Radiusbemaßung", "LevelDimension": "Höhenkote",
    "AngleDimension": "Winkelbemaßung", "CutPlane": "Schnitt", "Elevation": "Ansicht",
    "InteriorElevation": "Abwicklung", "Detail": "Detail", "Worksheet": "Arbeitsblatt", "Drawing": "Zeichnung",
}

GERMAN = {
    "Pen Standard": "Stiftstandard",
    "Sets the pens of the elements to one standard by rules per element type and pen purpose. Choose the scope and "
    "read the model, look at the pens in use, write the rules, check the preview, then Apply.":
        "Setzt die Stifte der Elemente nach Regeln je Elementtyp und Stiftzweck auf einen Standard. Bereich wählen und "
        "Modell lesen, verwendete Stifte ansehen, Regeln schreiben, Vorschau prüfen, dann Anwenden.",
    "Nothing is read yet. Choose the scope above (whole project, selection, current story or one story), then press "
    "Read model to list the pens the elements of that scope use.":
        "Noch ist nichts gelesen. Oben den Bereich wählen (ganzes Projekt, Auswahl, aktuelles Geschoss oder ein "
        "Geschoss), dann Modell lesen drücken, um die Stifte der Elemente dieses Bereichs aufzulisten.",
    "Choose the scope, then press Read model.": "Bereich wählen, dann Modell lesen drücken.",
    "API name": "API-Name",
    "Pen table...": "Stifttabelle...",
    "Pen table": "Stifttabelle",
    "Click a pen to pick it.": "Einen Stift anklicken, um ihn zu wählen.",
    "The pen table cannot be read here (Archicad 27 and later): enter the pen number.":
        "Die Stifttabelle lässt sich hier nicht lesen (ab Archicad 27): die Stiftnummer eingeben.",
    "the whole project": "dem ganzen Projekt",
    "the selection": "der Auswahl",
    "the current story": "dem aktuellen Geschoss",
    "story {story}": "Geschoss {story}",
    "Reading the pens of {scope}...": "Die Stifte in {scope} werden gelesen...",
    "Read {slots} pen(s) of {elements} element(s) in {scope}.":
        "{slots} Stift(e) von {elements} Element(en) in {scope} gelesen.",
    "Pens of {elements} element(s) in {scope}. Select rows and press Rule from the most frequent pen to start the "
    "rules from what the model mostly uses.":
        "Stifte von {elements} Element(en) in {scope}. Zeilen auswählen und Regel aus dem häufigsten Stift drücken, "
        "um die Regeln mit dem zu beginnen, was das Modell meist verwendet.",
    "Press Read model first: the pens are read only then, for the scope chosen above.":
        "Zuerst Modell lesen drücken: erst dann werden die Stifte gelesen, für den oben gewählten Bereich.",
    "The scope or the options changed since the model was read. Press Read model to read the elements of the new "
    "scope.":
        "Bereich oder Optionen haben sich seit dem Lesen des Modells geändert. Modell lesen drücken, um die Elemente "
        "des neuen Bereichs zu lesen.",
    "Reading the pens of {scope} again, to check which ones Archicad kept...":
        "Die Stifte in {scope} werden erneut gelesen, um zu prüfen, welche Archicad übernommen hat...",
    "The pens of {scope} were read again after Apply, to check which ones Archicad kept.":
        "Die Stifte in {scope} wurden nach Anwenden erneut gelesen, um zu prüfen, welche Archicad übernommen hat.",
    "Cut": "Schnitt",
    "Surface and cover fill": "Oberfläche und Deckfüllung",
    "View lines": "Ansichtslinien",
    "Outline": "Umriss",
    "Other pen fields of the element": "Weitere Stiftfelder des Elements",
    "Library part parameters": "Parameter der Bibliotheksteile",
    "Library part: {shown}": "Bibliotheksteil: {shown}",
    "only {name}: {parts}": "nur {name}: {parts}",
    "{count} library part(s)": "{count} Bibliotheksteil(e)",
    "{count} element(s)": "{count} Element(e)",
    "(not in the scope)": "(nicht im Bereich)",
    "Element types set to {type}: this pen field belongs to {type}.":
        "Elementtypen auf {type} gesetzt: dieses Stiftfeld gehört zu {type}.",
    "Automatic (Archicad's language)": "Automatisch (Sprache von Archicad)",
    "Read model": "Modell lesen",
    "Preview": "Vorschau",
    "Apply...": "Anwenden...",
    "Apply": "Anwenden",
    "Scope:": "Bereich:",
    "Whole project": "Ganzes Projekt",
    "Selection": "Auswahl",
    "Current story": "Aktuelles Geschoss",
    "Story:": "Geschoss:",
    "Cancel": "Abbrechen",
    "Only the elements the current view shows (layers, renovation filter)":
        "Nur die Elemente, die die aktuelle Ansicht zeigt (Ebenen, Renovierungsfilter)",
    "Pen parameters of placed library parts follow the rules too":
        "Stiftparameter platzierter Bibliotheksteile folgen den Regeln auch",
    "Override the pens that follow the building material (cut fills)":
        "Stifte überschreiben, die dem Baustoff folgen (Schnittfüllungen)",
    "Language (from the next start)": "Sprache (ab dem nächsten Start)",
    "Cut lines": "Schnittlinien",
    "Cut fill foreground": "Schnittfüllung Vordergrundstift",
    "Cut fill background": "Schnittfüllung Hintergrundstift",
    "Cover fill foreground": "Deckfüllung Vordergrundstift",
    "Cover fill background": "Deckfüllung Hintergrundstift",
    "View lines (beyond the cut plane)": "Ansichtslinien (jenseits der Schnittebene)",
    "Hidden lines": "Verdeckte Linien",
    "Outline (uncut contour)": "Umriss (ungeschnittene Kontur)",
    "Pens in use": "Verwendete Stifte",
    "Element type": "Elementtyp",
    "Element types": "Elementtypen",
    "Purpose": "Zweck",
    "Pens in use (pen: elements)": "Verwendete Stifte (Stift: Elemente)",
    "Elements": "Elemente",
    "Most frequent": "Häufigster",
    "Rule from the most frequent pen": "Regel aus dem häufigsten Stift",
    "Select these elements": "Diese Elemente auswählen",
    "Export...": "Exportieren...",
    "Rules": "Regeln",
    "Rule": "Regel",
    "Pen": "Stift",
    "Pens": "Stifte",
    "Add rule": "Regel hinzufügen",
    "Change rule": "Regel ändern",
    "Remove rule": "Regel entfernen",
    "Import rules...": "Regeln importieren...",
    "Export rules...": "Regeln exportieren...",
    "A rule for fewer element types overrides one for more types. The script changes which pen an element uses; to "
    "change the colour or weight of a pen everywhere, change the pen in the pen set instead (Options > Element "
    "Attributes > Pens & Colors). The pen table itself is never changed.":
        "Eine Regel für weniger Elementtypen geht einer für mehr Typen vor. Das Skript ändert, welchen Stift ein "
        "Element verwendet; um Farbe oder Stärke eines Stifts überall zu ändern, ändern Sie stattdessen den Stift im "
        "Stiftsatz (Optionen > Element-Attribute > Stifte & Farben). Die Stifttabelle selbst wird nie geändert.",
    "Preview and report": "Vorschau und Bericht",
    "Press Preview to see what the rules change.": "Vorschau drücken, um zu sehen, was die Regeln ändern.",
    "From pen": "Von Stift",
    "To pen": "Zu Stift",
    "Skipped, with the reason": "Übersprungen, mit Grund",
    "Reason": "Grund",
    "Export report...": "Bericht exportieren...",
    "All types": "Alle Typen",
    "Pen field {name}": "Stiftfeld {name}",
    "Library part parameter {name}": "Bibliotheksteil-Parameter {name}",
    "Library part: {shown} ({name})": "Bibliotheksteil: {shown} ({name})",
    "building material": "Baustoff",
    "BM": "Baustoff",
    "Reading the project...": "Projekt wird gelesen...",
    "pen {pen} is not in the active pen table": "Stift {pen} ist nicht in der aktiven Stifttabelle",
    "follows its building material": "folgt seinem Baustoff",
    "Nothing is selected. Select the elements first, or pick another scope.":
        "Nichts ist ausgewählt. Zuerst Elemente auswählen oder einen anderen Bereich wählen.",
    "Pick the story first.": "Zuerst das Geschoss wählen.",
    "Listing the elements...": "Elemente werden aufgelistet...",
    "in a hotlinked module": "in einem Hotlink-Modul",
    "not editable: locked, on a locked or hidden layer, or not reserved in Teamwork":
        "nicht bearbeitbar: gesperrt, auf einer gesperrten oder ausgeblendeten Ebene oder in Teamwork nicht reserviert",
    "Reading the model...": "Modell wird gelesen...",
    "Cancelled.": "Abgebrochen.",
    "Archicad {version}: Tapir has no command for the pens of this type (element fields: Archicad 29 and later)":
        "Archicad {version}: Tapir hat keinen Befehl für die Stifte dieses Typs (Elementfelder: ab Archicad 29)",
    "the pens cannot be read": "die Stifte lassen sich nicht lesen",
    "Checking which elements can be changed...": "Es wird geprüft, welche Elemente geändert werden können...",
    "Reading the pens of {type}...": "Stifte von {type} werden gelesen...",
    "Reading the library part pens of {type}...": "Bibliotheksteil-Stifte von {type} werden gelesen...",
    "the library part parameters cannot be read": "die Parameter des Bibliotheksteils lassen sich nicht lesen",
    "This Archicad ({version}) has no element field table (Archicad 29 and later): the pens of walls, slabs, columns, "
    "beams, roofs, shells, morphs, curtain walls, doors, windows and skylights are read and written with their own "
    "commands, and the library part pens too. Other types are not reachable.":
        "Dieses Archicad ({version}) hat keine Elementfeld-Tabelle (ab Archicad 29): die Stifte von Wänden, Decken, "
        "Stützen, Unterzügen, Dächern, Schalen, Morphs, Fassaden, Türen, Fenstern und Dachfenstern werden mit ihren "
        "eigenen Befehlen gelesen und geschrieben, ebenso die Stifte der Bibliotheksteile. Andere Typen sind nicht "
        "erreichbar.",
    "{count} element(s) cannot be changed (see the preview for why).":
        "{count} Element(e) können nicht geändert werden (Grund in der Vorschau).",
    "The pen table cannot be read here (Archicad 27 and later): pens are picked by number.":
        "Die Stifttabelle lässt sich hier nicht lesen (ab Archicad 27): Stifte werden per Nummer gewählt.",
    "Select one or more rows first.": "Zuerst eine oder mehrere Zeilen auswählen.",
    "{count} rule(s) added. Change the pens there, or merge them into rules for all types.":
        "{count} Regel(n) hinzugefügt. Dort die Stifte ändern oder sie zu Regeln für alle Typen zusammenfassen.",
    "Selected {count} element(s) in Archicad.": "{count} Element(e) in Archicad ausgewählt.",
    "Enter a pen number, or pick a pen of the list.": "Eine Stiftnummer eingeben oder einen Stift der Liste wählen.",
    "A pen number is between 1 and 255.": "Eine Stiftnummer liegt zwischen 1 und 255.",
    "The active pen table has no pen {pen} (it has {count}).":
        "Die aktive Stifttabelle hat keinen Stift {pen} (sie hat {count}).",
    "not in the active pen table": "nicht in der aktiven Stifttabelle",
    "Pick the purpose of the pen.": "Den Zweck des Stifts wählen.",
    "Rule added.": "Regel hinzugefügt.",
    "Select the rule to change first.": "Zuerst die zu ändernde Regel auswählen.",
    "Rule changed.": "Regel geändert.",
    "Export rules": "Regeln exportieren",
    "Pen rules": "Stiftregeln",
    "Exported {count} rule(s) to {path}.": "{count} Regel(n) nach {path} exportiert.",
    "Import rules": "Regeln importieren",
    "Pen rules, Excel or CSV": "Stiftregeln, Excel oder CSV",
    "Excel workbook": "Excel-Arbeitsmappe",
    "The workbook has no sheet.": "Die Arbeitsmappe hat kein Tabellenblatt.",
    "Row {number}": "Zeile {number}",
    "Rule {number}": "Regel {number}",
    "The file holds no list of pen rules (penStandardRules).":
        "Die Datei enthält keine Liste von Stiftregeln (penStandardRules).",
    "the element types are not a list of names": "die Elementtypen sind keine Liste von Namen",
    "the element type \"{name}\" has no pens Pen Standard sets":
        "der Elementtyp \"{name}\" hat keine Stifte, die Pen Standard setzt",
    "the element type \"{name}\" is not clear, close names: {names}":
        "der Elementtyp \"{name}\" ist nicht eindeutig, ähnliche Namen: {names}",
    "no such element type \"{name}\"": "es gibt keinen Elementtyp \"{name}\"",
    "unknown purpose \"{purpose}\"": "unbekannter Zweck \"{purpose}\"",
    "no purpose": "kein Zweck",
    "the pen \"{pen}\" is not a number from 1 to 255": "der Stift \"{pen}\" ist keine Zahl von 1 bis 255",
    "the file is not valid JSON (line {line}, column {column}: {error}).":
        "die Datei ist kein gültiges JSON (Zeile {line}, Spalte {column}: {error}).",
    "Cannot read {path}: {error}": "{path} kann nicht gelesen werden: {error}",
    "Not imported from {path}:": "Nicht aus {path} importiert:",
    "{count} rule(s) are not imported:": "{count} Regel(n) werden nicht importiert:",
    "... and {count} more (see the palette's output).": "... und {count} weitere (siehe die Ausgabe der Palette).",
    "No valid rules found in {path}.": "Keine gültigen Regeln in {path} gefunden.",
    "Replace the {old} rule(s) with the {new} imported one(s)?\n\nYes replaces them, No adds the imported rules to "
    "them, Cancel imports nothing.":
        "Die {old} Regel(n) durch die {new} importierte(n) ersetzen?\n\nJa ersetzt sie, Nein fügt die importierten "
        "Regeln hinzu, Abbrechen importiert nichts.",
    "Import cancelled: the rules are unchanged.": "Import abgebrochen: die Regeln sind unverändert.",
    "{count} rule(s) are imported.": "{count} Regel(n) werden importiert.",
    "Imported {count} rule(s); {left} left out, each named in the palette's output.":
        "{count} Regel(n) importiert; {left} ausgelassen, jede in der Ausgabe der Palette genannt.",
    "Imported {count} rule(s).": "{count} Regel(n) importiert.",
    "the library part locks this parameter": "das Bibliotheksteil sperrt diesen Parameter",
    "Write at least one rule first (Rules tab).": "Zuerst mindestens eine Regel schreiben (Registerkarte Regeln).",
    "Nothing to do: every element the rules cover already has its pen ({count} pen(s) checked).":
        "Nichts zu tun: jedes Element, das die Regeln erfassen, hat schon seinen Stift ({count} Stift(e) geprüft).",
    "{pens} pen(s) of {elements} element(s) would change; {unchanged} already have the pen of their rule. Nothing "
    "changes before Apply.":
        "{pens} Stift(e) von {elements} Element(en) würden sich ändern; {unchanged} haben schon den Stift ihrer Regel. "
        "Vor Anwenden ändert sich nichts.",
    "Pen {old} is used only where it changes to pen {new}: changing pen {old} in the pen set would give the same look "
    "without changing elements.":
        "Stift {old} wird nur dort verwendet, wo er zu Stift {new} wird: Stift {old} im Stiftsatz zu ändern, ergäbe "
        "dasselbe Bild, ohne Elemente zu ändern.",
    "Nothing to do.": "Nichts zu tun.",
    "Change {pens} pen(s) of {elements} element(s), as the preview lists them?\n\n{skipped} pen(s) are skipped. "
    "Archicad's Undo takes the change back.":
        "{pens} Stift(e) von {elements} Element(en) ändern, wie die Vorschau sie auflistet?\n\n{skipped} Stift(e) "
        "werden übersprungen. Rückgängig in Archicad nimmt die Änderung zurück.",
    "Changing the pens...": "Stifte werden geändert...",
    "Changing the library part pens...": "Bibliotheksteil-Stifte werden geändert...",
    "Changed {changed} element(s) in {steps} Undo step(s) (Edit > Undo in Archicad takes back one at a time).":
        "{changed} Element(e) in {steps} Rückgängig-Schritt(en) geändert (Bearbeiten > Rückgängig in Archicad nimmt "
        "jeweils einen zurück).",
    "Cancelled: the pens changed before that stay changed.":
        "Abgebrochen: die bis dahin geänderten Stifte bleiben geändert.",
    "{count} element(s) were not changed:": "{count} Element(e) wurden nicht geändert:",
    "  ... and {count} more (see the palette's output).": "  ... und {count} weitere (siehe die Ausgabe der Palette).",
    "After reading the model again, {count} of {before} pen(s) still differ from the rules: Archicad did not keep them.":
        "Nach dem erneuten Lesen weichen {count} von {before} Stift(en) noch von den Regeln ab: Archicad hat sie nicht "
        "übernommen.",
    "Export report": "Bericht exportieren",
    "Report": "Bericht",
    "Changes": "Änderungen",
    "Skipped": "Übersprungen",
    "Element GUID": "Element-GUID",
    "Exported to {path}.": "Nach {path} exportiert.",
}


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    LANGUAGE = pick_language()
    PenStandard().run()
