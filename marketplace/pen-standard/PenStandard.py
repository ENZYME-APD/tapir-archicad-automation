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
  hidden lines, outline, and for the 2D drafting elements drafting lines and drafting fill
  foreground and background, a fill's pens by its fill category); a pen field that fits none keeps
  its own name as its purpose, shown with its element type. The pen parameters of placed library
  parts (objects, lamps, doors, windows, skylights) are sorted by their GDL names when every word
  of the name tells the purpose (marked "by GDL name"), and the others are grouped by the name the
  object settings show.
- Nothing is read when the window opens: choose the scope, then press *Read model*. The lists then
  hold only the element types, purposes and pens of the elements in the scope.
- *Pens in use* lists, per type and purpose, which pens the elements use today and how many.
- *Preview* lists every change (type, purpose, from pen, to pen, elements) and what is skipped and
  why; *Check in Archicad* asks Archicad, without changing anything (dryRun), which of them it
  would refuse. Nothing changes before *Apply*. After Apply the changed elements are read again, to
  check which pens Archicad kept: a second run on the same model says "nothing to do".
- The rules can be moved up and down: of two rules for the same types, the lower one wins, and the
  table says which rule wins over which. A cut fill rule can also give the pen back to the
  building material.
- The purposes are a tree, grouped as in Archicad (cut, surface and cover fill, view lines, outline,
  other pen fields per element type, library part parameters); *Pen table...* picks a pen from the
  pens of the active pen table, by colour, as Archicad's own pen palettes do.
- A transparent (0) or window background (-1) fill background is kept unless a rule sets one of those
  two on purpose (option *Keep transparent and window background fills*, on by default); a rule may set
  them only for a fill background.
- The rules and choices are saved per project file in Documents/Tapir/PenStandard, and can be
  exported and imported. An untitled project asks whether to start from the rules of the last
  untitled project.

The window follows the language of Archicad (German or English), and can be switched by hand.
"""

import contextlib
import csv
import hashlib
import io
import json
import re
import sys
import tkinter as tk
import traceback
import xml.etree.ElementTree as ET
import zipfile
from collections import Counter, defaultdict
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

try:
    from utilities.archicad import ArchicadError, batched, run_command, run_tapir, select_elements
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
FILTER_BATCH = 2000
# Each change command gets all its elements in one call, as each call is one Undo step in Archicad.

# The pen of a rule that gives a cut fill pen back to the building material (hasValue false).
MATERIAL_PEN = "material"
MATERIAL_PURPOSES = ("cutFillForeground", "cutFillBackground")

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
    "draftingLines": "Drafting lines (lines, arcs, polylines, splines, fill contours)",
    "draftingFillForeground": "Drafting fill foreground",
    "draftingFillBackground": "Drafting fill background",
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
# The 2D drafting elements: their lines are drafting lines, not the outline of a model element, and a fill's
# pens follow its fill category (Drafting, Cut or Cover, read per fill), so a rule for the outline or the cover
# fill of the model elements leaves the drafting alone.
DRAFTING_TYPES = {"Hatch", "Line", "PolyLine", "Arc", "Circle", "Spline"}
DRAFTING_PURPOSES = {"outline": "draftingLines", "cutLines": "draftingLines", "viewLines": "draftingLines",
                     "hiddenLines": "draftingLines",
                     "coverFillForeground": "draftingFillForeground", "cutFillForeground": "draftingFillForeground",
                     "coverFillBackground": "draftingFillBackground", "cutFillBackground": "draftingFillBackground"}
# A fill's category (API_HatchType.determination: 0 Drafting, 1 Cut, 2 Cover) -> the purposes of its fill pens.
FILL_CATEGORY_PURPOSES = {
    1: {"draftingFillForeground": "cutFillForeground", "draftingFillBackground": "cutFillBackground"},
    2: {"draftingFillForeground": "coverFillForeground", "draftingFillBackground": "coverFillBackground"},
}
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
    ("Wall", "contourPen"): "cutLines",  # the same pen (API_WallType::contPen) as ModifyWalls names it (Archicad 25 to 28)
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
            purpose = FIELD_PURPOSES[name]
            return DRAFTING_PURPOSES.get(purpose, purpose) if element_type in DRAFTING_TYPES else purpose
    return f"field:{name}"


def fill_category_purpose(purpose: str, category) -> str:
    """ The purpose of a fill's pen by its fill category (determination); a drafting fill keeps its own. """
    if isinstance(category, int) and not isinstance(category, bool):
        return FILL_CATEGORY_PURPOSES.get(category, {}).get(purpose, purpose)
    return purpose


# The words of a GDL pen name that say what the pen is for. A name is sorted only when every word of it (split
# on _ and camelCase) is one of these or a filler word: gs_back_pen is a fill background, but backrest_pen,
# textBgPen or gs_control_pen keep their own name, as a word of theirs says something else.
_GDL_BACKGROUND = {"back", "bg", "bkg", "background", "backgr"}
_GDL_FOREGROUND = {"fg", "fore", "foreground"}
_GDL_FILL = {"fill"}
_GDL_CUT = {"cut", "sect", "section"}
_GDL_VIEW = {"above", "below", "overhead", "uncut", "view"}
_GDL_HIDDEN = {"hidden"}
_GDL_OUTLINE = {"cont", "contour", "outline"}
_GDL_FILLER = {"gs", "pen", "pens", "line", "lines"}
_GDL_WORDS = (_GDL_BACKGROUND | _GDL_FOREGROUND | _GDL_FILL | _GDL_CUT | _GDL_VIEW | _GDL_HIDDEN | _GDL_OUTLINE
              | _GDL_FILLER)
_GDL_WORD = re.compile(r"[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|[0-9]+")


def gdl_words(name: str) -> list[str]:
    """ The words of a GDL name, split on _ (and any other sign) and camelCase, in lower case, without numbers:
    textBgPen -> text, bg, pen; gs_sect_fill_pen2 -> gs, sect, fill, pen. """
    return [w.lower() for w in _GDL_WORD.findall(name) if not w.isdigit()]


def classify_gdl_parameter(name: str) -> str:
    """ The purpose of a pen parameter of a library part, by its GDL name (which no language translates):
    e.g. gs_fill_pen -> cover fill foreground, gs_back_pen -> cover fill background, gs_cont_pen -> outline.
    A name with a word of another meaning, or none that tells a purpose, keeps its own purpose, "gdl:<name>". """
    words = set(gdl_words(name))
    if not words <= _GDL_WORDS:
        return f"gdl:{name}"
    background = bool(words & _GDL_BACKGROUND)
    cut = bool(words & _GDL_CUT)
    if words & (_GDL_FILL | _GDL_FOREGROUND) or background:
        if background:
            return "cutFillBackground" if cut else "coverFillBackground"
        return "cutFillForeground" if cut else "coverFillForeground"
    if words & _GDL_HIDDEN:
        return "hiddenLines"
    if words & _GDL_VIEW:
        return "viewLines"
    if cut:
        return "cutLines"
    if words & _GDL_OUTLINE:
        return "outline"
    return f"gdl:{name}"


# A fill background takes two values that are no pen of the pen table: 0 draws it transparent, -1 in the window's
# background colour. Only a background pen takes them.
SPECIAL_PENS = {0: "Transparent", -1: "Window background"}


def is_background_name(name: str) -> bool:
    """ Whether a pen field or GDL parameter name says it is a fill background, by its words (fillBGPen, gs_back_pen,
    but not backrest_pen). """
    return not _GDL_BACKGROUND.isdisjoint(gdl_words(name))


def purpose_takes_special_pens(purpose: str | None) -> bool:
    """ Whether a purpose is a fill background, which may be transparent (0) or the window background (-1): the
    standard background purposes, and pen fields and library part parameters with the word back, bkg, bg or
    background in their name. """
    if not purpose:
        return False
    if purpose in ("cutFillBackground", "coverFillBackground", "draftingFillBackground"):
        return True
    for prefix in ("field:", "gdl:"):
        if purpose.startswith(prefix):
            return is_background_name(purpose[len(prefix):])
    return False


def slot_takes_special_pens(slot: dict) -> bool:
    """ Whether this pen of an element is a fill background (see purpose_takes_special_pens), by its purpose or by
    its own field or parameter name. """
    if purpose_takes_special_pens(slot["purpose"]):
        return True
    name = slot["key"] if slot["source"] == "gdl" else field_name(slot["key"])
    return is_background_name(name)


# The standard purposes, grouped as the rule editor shows them, in that order.
PURPOSE_GROUPS = [
    ("Cut", ["cutLines", "cutFillForeground", "cutFillBackground"]),
    ("Surface and cover fill", ["coverFillForeground", "coverFillBackground"]),
    ("View lines", ["viewLines", "hiddenLines"]),
    ("Outline", ["outline"]),
    ("Drafting", ["draftingLines", "draftingFillForeground", "draftingFillBackground"]),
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


BY_GDL_NAME = "byname:"


def slot_group(slot: dict) -> str:
    """ The purpose the lists show a pen under: the shown name of a library part parameter; a library part
    parameter sorted into a purpose by its GDL name as "byname:<purpose>", so the lists say that the purpose
    was read from the name; else its purpose. """
    if slot.get("group"):
        return slot["group"]
    if slot.get("source") == "gdl" and not slot["purpose"].startswith("gdl:"):
        return BY_GDL_NAME + slot["purpose"]
    return slot["purpose"]


def group_purpose(group: str) -> str:
    """ The purpose a rule names for a group of slot_group. """
    return group[len(BY_GDL_NAME):] if group.startswith(BY_GDL_NAME) else group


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


def rule_ties(rules: list[dict]) -> dict[int, tuple[list[int], list[int]]]:
    """ Rules that cover the same pens equally specifically: rule number -> (the earlier rules it wins over,
    the later rules it loses to). Of two such rules the later one (lower in the list) wins. """
    ties: dict[int, tuple[list[int], list[int]]] = {i: ([], []) for i in range(len(rules))}
    for i, first in enumerate(rules):
        first_types = set(first.get("types") or [ALL_TYPES])
        for j in range(i + 1, len(rules)):
            second = rules[j]
            if second.get("purpose") != first.get("purpose") or rule_specificity(second) != rule_specificity(first):
                continue
            second_types = set(second.get("types") or [ALL_TYPES])
            if ALL_TYPES in first_types or ALL_TYPES in second_types or first_types & second_types:
                ties[j][0].append(i)
                ties[i][1].append(j)
    return ties


def valid_rule(rule) -> bool:
    pen = rule.get("pen") if isinstance(rule, dict) else None
    return (isinstance(rule, dict) and isinstance(rule.get("purpose"), str)
            and ((isinstance(pen, int) and not isinstance(pen, bool))
                 or (pen == MATERIAL_PEN and rule.get("purpose") in MATERIAL_PURPOSES))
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


def parse_pen(value) -> int | str | None:
    """ A pen number from a cell or a JSON value: 12, "12", "12.0" or "12,0" (Excel in German), or MATERIAL_PEN;
    None otherwise. """
    if isinstance(value, bool):
        return None
    if isinstance(value, int):
        return value
    if str(value).strip().lower() == MATERIAL_PEN:
        return MATERIAL_PEN
    try:
        number = float(str(value).strip().replace(",", "."))
    except ValueError:
        return None
    return int(number) if number.is_integer() else None


def read_csv_rows(path: str) -> list[list[str]]:
    """ The rows of a CSV file separated by commas, semicolons (Excel in German and other languages) or tabs:
    the separator that gives the most rows with a pen in the third column. """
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
        if pen == MATERIAL_PEN:
            if purpose not in MATERIAL_PURPOSES:
                faults.append(_("only a cut fill pen (cutFillForeground, cutFillBackground) can follow the building "
                                "material"))
        elif pen in SPECIAL_PENS:
            # Which GDL names are behind a shown name is known only once the model is read: the preview checks those.
            if not purpose.startswith("gdlshown:") and not purpose_takes_special_pens(purpose):
                faults.append(_("{pen} is only for fill backgrounds", pen=_(SPECIAL_PENS[pen])))
        elif pen is None or not 1 <= pen <= 255:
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
                 pen_count: int | None, keep_special: bool = True) -> tuple[list[dict], list[dict], int]:
    """ What the rules change: the slots to change (each with "to"), the skipped ones (each with "reason")
    and the number of slots a rule covers that already have the right pen. A slot is one pen of one
    element: {"guid", "type", "source" ("field", "typed" or "gdl"), "key", "purpose", "pen" (None: from
    the building material), "optional" (a pen that can follow the building material)}. A change's "to"
    is None when the rule gives the pen back to the building material (MATERIAL_PEN). keep_special: a
    transparent (0) or window background (-1) fill background is skipped, unless its rule sets one of
    those two on purpose. """
    changes, skipped, unchanged = [], [], 0
    for slot in slots:
        rule = pick_rule(rules, slot["type"], slot_purposes(slot))
        if rule is None:
            continue
        target = None if rule["pen"] == MATERIAL_PEN else rule["pen"]
        reason = None
        if target is None and not slot["optional"]:
            reason = _("this pen cannot follow a building material")
        elif target in SPECIAL_PENS and not slot_takes_special_pens(slot):
            reason = _("{pen} is only for fill backgrounds", pen=_(SPECIAL_PENS[target]))
        elif target is not None and target not in SPECIAL_PENS and (target < 1 or target > (pen_count or 255)):
            reason = _("pen {pen} is not in the active pen table", pen=target)
        elif keep_special and slot["pen"] in SPECIAL_PENS and target not in SPECIAL_PENS:
            reason = _("{pen} is kept (option Keep transparent and window background fills)",
                       pen=_(SPECIAL_PENS[slot["pen"]]))
        elif slot["guid"] in blocked:
            reason = blocked[slot["guid"]]
        elif target is not None and slot["pen"] is None and not override_material:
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


def read_tapir(command: str, parameters: dict | None = None) -> dict:
    """ run_tapir for a command that reads. Stopped with Esc in Archicad or the Stop button of the palette, such a
    command answers only what it had read until then, with "cancelled": true (shorter lists than asked for); that
    answer is never taken as complete, it stops the read with Cancelled. """
    answer = run_tapir(command, parameters)
    if answer.get("cancelled") is True:
        raise Cancelled()
    return answer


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
        self.working = False
        self.project_name = "Untitled"
        self.project_location = ""                    # the project file or BIMcloud project; "" when untitled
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
        self.material_pens: set[int] | None = None    # the pens of the building materials; None when not read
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
        self._change_rows: dict[str, list] = {}      # tree item -> guids
        self._type_keys: list[str] = [ALL_TYPES]
        self._purpose_items: dict[str, tuple] = {}   # purpose tree item -> (purpose, element type or None)
        self._selected_by_script: str | None = None  # the purpose item the script itself selected last
        self._suggested_pen: str | None = None       # the pen text the script put in, which a pick may replace
        self.checked = False                         # the preview was checked in Archicad (dry run)

        self.scope = tk.StringVar(value="project")
        self.story = tk.StringVar()
        self.visible_only = tk.BooleanVar(value=False)
        self.override_material = tk.BooleanVar(value=False)
        self.include_library_parts = tk.BooleanVar(value=True)
        self.keep_special = tk.BooleanVar(value=True)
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
        ttk.Checkbutton(top, text=_("Keep transparent and window background fills (unless a rule sets one of them)"),
                        variable=self.keep_special).grid(row=4, column=0, columnspan=6, sticky="w")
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
            tab, [("number", "#", 40, "e"), ("types", _("Element types"), 260, "w"), ("purpose", _("Purpose"), 300, "w"),
                  ("pen", _("Pen"), 200, "w"), ("tie", _("On a tie (same purpose, as many types)"), 280, "w")], height=7))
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
        # A purpose picked by mouse or keyboard; the script's own selections are told apart in _purpose_picked.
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
        ttk.Button(buttons, text=_("Move up"), command=self.window.guarded(lambda: self.move_rule(-1))).pack(
            side="left", padx=(12, 0))
        ttk.Button(buttons, text=_("Move down"), command=self.window.guarded(lambda: self.move_rule(1))).pack(
            side="left", padx=(6, 0))
        ttk.Button(buttons, text=_("Import rules..."), command=self.window.guarded(self.import_rules)).pack(side="right")
        ttk.Button(buttons, text=_("Export rules..."), command=self.window.guarded(self.export_rules)).pack(side="right",
                                                                                                         padx=(0, 6))
        note = ttk.Label(tab, style="Muted.TLabel", justify="left", text=_(
            "A rule for fewer element types overrides one for more types; of two rules for the same number of types, "
            "the lower one in the list wins (Move up, Move down). For a cut fill, the pen Building material gives the "
            "pen back to the building material. The script changes which pen an element "
            "uses; to change the colour or weight of a pen everywhere, change the pen in the pen set instead (Options > "
            "Element Attributes > Pens & Colors). The pen table itself is never changed."))
        note.grid(row=2, column=0, sticky="ew", pady=(6, 0))
        tab.bind("<Configure>", lambda e: note.configure(wraplength=max(300, e.width - 24)))

    def _build_preview(self) -> None:
        tab = ttk.Frame(self.notebook, padding=8)
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        tab.rowconfigure(4, weight=1)
        self.notebook.add(tab, text=_("Preview and report"))
        self.preview_note = ttk.Label(tab, text=_("Press Preview to see what the rules change."), justify="left")
        self.preview_note.grid(row=0, column=0, sticky="ew", pady=(0, 6))
        tab.bind("<Configure>", lambda e: self.preview_note.configure(wraplength=max(300, e.width - 24)))
        self.changes_tree = resizable_columns(make_tree(
            tab, [("type", _("Element type"), 160, "w"), ("purpose", _("Purpose"), 280, "w"),
                  ("from", _("From pen"), 110, "e"), ("to", _("To pen"), 90, "e"), ("elements", _("Elements"), 80, "e")],
            height=9))
        self.changes_tree.container.grid(row=1, column=0, sticky="nsew")
        change_buttons = ttk.Frame(tab)
        change_buttons.grid(row=2, column=0, sticky="ew", pady=(6, 0))
        ttk.Button(change_buttons, text=_("Select these elements"),
                   command=self.window.guarded(self.select_changes)).pack(side="left")
        ttk.Button(change_buttons, text=_("Check in Archicad (nothing changes)"),
                   command=self.window.guarded(self.check_in_archicad)).pack(side="left", padx=(6, 0))
        ttk.Label(tab, text=_("Skipped, with the reason")).grid(row=3, column=0, sticky="w", pady=(8, 4))
        self.skipped_tree = resizable_columns(make_tree(
            tab, [("type", _("Element type"), 160, "w"), ("purpose", _("Purpose"), 280, "w"),
                  ("reason", _("Reason"), 380, "w"), ("elements", _("Elements"), 80, "e")], height=6))
        self.skipped_tree.container.grid(row=4, column=0, sticky="nsew")
        buttons = ttk.Frame(tab)
        buttons.grid(row=5, column=0, sticky="ew", pady=(6, 0))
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

    @contextlib.contextmanager
    def _working(self, text: str):
        """ While reading or applying only Cancel works: the scope, the options, the rules and every other control
        are locked, so what is read or changed is what was chosen when it started. """
        self.cancel_requested = False
        self.working = True
        unlock = self._lock_controls()
        self.cancel_button.state(["!disabled"])
        try:
            with self.window.busy(text):
                yield
        finally:
            self.working = False
            if self.cancel_button.winfo_exists():
                self.cancel_button.state(["disabled"])
            unlock()
            end_progress()

    def _lock_controls(self):
        """ Disables the controls of the window above the bottom buttons (which busy disables); returns what
        enables them again as they were. The scrollbars and the tabs keep working, as they change nothing. """
        restore = []
        widgets = list(self.window.body.winfo_children())
        while widgets:
            widget = widgets.pop()
            widgets += widget.winfo_children()
            if widget is self.cancel_button:
                continue
            if isinstance(widget, (ttk.Button, ttk.Checkbutton, ttk.Radiobutton, ttk.Combobox, ttk.Entry)):
                if not widget.instate(["disabled"]):
                    widget.state(["disabled"])
                    restore.append(lambda w=widget: w.state(["!disabled"]))
            elif isinstance(widget, tk.Listbox):
                state = str(widget.cget("state"))
                widget.configure(state="disabled")
                restore.append(lambda w=widget, s=state: w.configure(state=s))
            elif isinstance(widget, ttk.Treeview):
                mode = str(widget.cget("selectmode"))
                widget.configure(selectmode="none")
                restore.append(lambda w=widget, m=mode: w.configure(selectmode=m))

        def unlock() -> None:
            for action in restore:
                try:
                    action()
                except tk.TclError:  # the window is gone
                    pass
        return unlock

    def _can_close(self) -> bool:
        """ Esc or closing the window while reading or applying means Cancel: the window stays open until the
        running step has stopped and said what it did. """
        if self.working:
            self._request_cancel()
            return False
        return True

    # -- names --

    def type_label(self, element_type: str) -> str:
        if element_type == ALL_TYPES:
            return _("All types")
        return self.type_names.get(element_type) or (TYPE_NAMES_DE.get(element_type) if LANGUAGE == "de" else None) \
            or element_type

    def purpose_label(self, purpose: str, element_type: str | None = None) -> str:
        """ The name of a purpose. A pen field of its own is named for element_type, or, without one, with
        the element types that have it. """
        if purpose.startswith(BY_GDL_NAME):
            return _("{purpose} (by GDL name)", purpose=self.purpose_label(group_purpose(purpose)))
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
        # the pens of a fill are under the purposes of its fill category
        names |= {field_name(s["key"]) for s in self.slots if s["source"] != "gdl" and s["purpose"] == purpose
                  and (element_type in (None, ALL_TYPES) or s["type"] == element_type)}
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

    def pen_label(self, pen: int | str | None) -> str:
        if pen == MATERIAL_PEN:
            return _("Building material (follow it)")
        if pen is None:
            return _("building material")
        if pen in SPECIAL_PENS:
            return f"{pen} – {_(SPECIAL_PENS[pen])}"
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
                self.project_location = "" if project.get("isUntitled") else str(
                    project.get("projectLocation") or project.get("projectPath") or "")
            except ArchicadError:
                self.project_name = "Untitled"
                self.project_location = ""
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
        self._fill_pen_values()

    def _purpose_takes_special_pens(self, purpose: str | None) -> bool:
        """ Whether a rule for this purpose may set transparent (0) or the window background (-1): a fill background,
        or a library part pen whose GDL names include a background one. """
        if purpose and purpose.startswith("gdlshown:"):
            return any(is_background_name(n) for n in self.gdl_names.get(purpose[9:], ()))
        return purpose_takes_special_pens(purpose)

    def _fill_pen_values(self) -> None:
        """ The pens of the list: those of the pen table, after Building material, and Transparent and Window
        background for a fill background purpose. """
        special = [self.pen_label(p) for p in SPECIAL_PENS] \
            if self._purpose_takes_special_pens(self._chosen_purpose()) else []
        self.pen_box.configure(values=[self.pen_label(MATERIAL_PEN)] + special
                               + [self.pen_label(i) for i in sorted(self.pens)])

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

    def _name_file(self) -> Path:
        """ The file of the rules of version 1.1.0 and before, by project name alone. """
        name = re.sub(r"[^\w\- ]+", "_", self.project_name).strip() or "Untitled"
        return settings_folder() / "PenStandard" / f"{name}.json"

    def _data_file(self) -> Path:
        """ The rules of this project file: its name and a short hash of its location, so projects of the same name in
        different folders keep their own rules. Every untitled project uses Untitled.json. """
        if not self.project_location:
            return self._name_file()
        name = re.sub(r"[^\w\- ]+", "_", self.project_name).strip() or "Project"
        digest = hashlib.sha256(self.project_location.encode("utf-8")).hexdigest()[:10]
        return settings_folder() / "PenStandard" / f"{name} {digest}.json"

    @staticmethod
    def _read_data(path: Path) -> dict:
        try:
            with open(path, encoding="utf-8") as file:
                data = json.load(file)
        except (OSError, ValueError):
            return {}
        return data if isinstance(data, dict) else {}

    def _load_data(self) -> None:
        path = self._data_file()
        data = self._read_data(path)
        if not data and self.project_location and not path.exists():
            # A project saved with version 1.1.0 or before kept its rules by its name alone.
            data = self._read_data(self._name_file())
        if not self.project_location and [r for r in data.get("rules", []) if valid_rule(r)]:
            # Every untitled project shares one file: ask before taking the rules of another one.
            if not self.window.ask_ok_cancel(_(SCRIPT_NAME), _(
                    "This project is not saved yet. Start from the {count} rule(s) of the last untitled project?\n\n"
                    "Cancel starts without rules. Save the project to keep its own rules.",
                    count=len([r for r in data["rules"] if valid_rule(r)]))):
                data = {}
        self.rules = [r for r in data.get("rules", []) if valid_rule(r)]
        options = data.get("options") if isinstance(data.get("options"), dict) else {}
        if options.get("scope") in ("project", "selection", "currentStory", "story"):
            self.scope.set(options["scope"])
        if isinstance(options.get("story"), int) and options["story"] in self.stories:
            self.story.set(f"{options['story']}: {self.stories[options['story']]}")
        for key, var in (("visibleOnly", self.visible_only), ("overrideMaterial", self.override_material),
                         ("libraryParts", self.include_library_parts), ("keepSpecialPens", self.keep_special)):
            if isinstance(options.get(key), bool):
                var.set(options[key])
        language = read_global_settings().get("language")
        if language in LANGUAGES:
            self.language.set(_(LANGUAGES[language]))

    def save_data(self) -> None:
        data = {"rules": self.rules, "options": {
            "scope": self.scope.get(), "story": self._story_index(), "visibleOnly": bool(self.visible_only.get()),
            "overrideMaterial": bool(self.override_material.get()), "libraryParts": bool(self.include_library_parts.get()),
            "keepSpecialPens": bool(self.keep_special.get())}}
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

    def _filters(self, options: tuple) -> list[str]:
        scope, _story, visible_only, _library_parts = options
        filters = []
        if visible_only:
            filters += ["IsVisibleByLayer", "IsVisibleByRenovation"]
        if scope == "currentStory":
            filters.append("OnActualFloor")
        return filters

    def _elements_by_type(self, types: list[str], options: tuple) -> dict[str, list[dict]]:
        """ The elements of the scope of options (taken by read_model when the read started), per type. """
        result: dict[str, list[dict]] = {}
        scope, story_index = options[0], options[1]
        if scope == "selection":
            selected = read_tapir("GetSelectedElements").get("elements", [])
            if not selected:
                raise ArchicadError(_("Nothing is selected. Select the elements first, or pick another scope."))
            filters = self._filters(options)
            if filters:
                # Only the elements the current view shows, as for the other scopes.
                kept = []
                for chunk in batched(selected, FILTER_BATCH):
                    kept += read_tapir("FilterElements", {"elements": chunk, "filters": filters}).get("elements", [])
                selected = kept
                if not selected:
                    raise ArchicadError(_("The current view shows none of the selected elements (layers, renovation "
                                          "filter)."))
            details = []
            for chunk in batched(selected, READ_BATCH):
                details += read_tapir("GetDetailsOfElements", {"elements": chunk, "fields": ["type"]}) \
                    .get("detailsOfElements", [])
            for element, detail in zip(selected, details):
                element_type = detail.get("type") if isinstance(detail, dict) else None
                if element_type in types:
                    result.setdefault(element_type, []).append(element)
            return result
        if scope == "story" and story_index is None:
            raise ArchicadError(_("Pick the story first."))
        filters = self._filters(options)
        for number, element_type in enumerate(types):
            self._step(_("Listing the elements..."), number, len(types))
            parameters = {"elementType": element_type}
            if filters:
                parameters["filters"] = filters
            try:
                elements = read_tapir("GetElementsByType", parameters).get("elements", [])
            except ArchicadError as e:
                print(f"Skipping {element_type}: {e}")
                continue
            if scope == "story" and elements:
                kept = []
                for chunk in batched(elements, FILTER_BATCH):
                    kept += read_tapir("FilterElements", {"elements": chunk, "floorIndices": [story_index]}) \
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
            hotlinked = read_tapir("FilterElements", {"elements": chunk, "fromHotlink": True}).get("elements", [])
            editable = read_tapir("FilterElements", {"elements": chunk, "filters": ["IsEditable"]}).get("elements", [])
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
        # The options of this read, taken once: the pens read are those of this scope, whatever changes later.
        options = self._read_options()
        scope_text = self._scope_text()
        text = reason or _("Reading the pens of {scope}...", scope=scope_text)
        try:
            with self._working(text):
                self._read_model(options)
        except Cancelled:
            self.window.set_status(_("Cancelled."), "warning")
            return
        self.model_read = True
        self.read_with = options
        self._index_purposes()
        self._fill_in_use()
        self._fill_types()
        self._fill_purposes()
        self._fill_rules()
        self.window.set_status(_("Read {slots} pen(s) of {elements} element(s) in {scope}.", slots=len(self.slots),
                                 elements=self.element_count, scope=scope_text), "success")

    def _read_model(self, options: tuple) -> None:
        library_parts = options[3]
        types = list(self.pen_fields)
        if library_parts:
            types += [t for t in LIBRARY_PART_TYPES if t not in types]
        if not self.fields_available:
            # Archicad 25 to 28: no element fields; the elements of the other types are named as not reachable,
            # except the library parts, which are left out only when the user unticked their pen parameters
            types_without = [t for t in ELEMENT_TYPES if t not in types and t not in LIBRARY_PART_TYPES]
        else:
            types_without = []
        by_type = self._elements_by_type(types + types_without, options)
        self.slots = []
        self.not_reachable = []
        self.material_pens = None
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
        self._read_slot_pens(types, by_type, library_parts)
        if options[0] == "project":
            # for the pen set hint: an element whose cut fill pens come from its building material uses them too
            self.material_pens = self._read_material_pens()

    def _read_slot_pens(self, types: list[str], by_type: dict[str, list[dict]], library_parts: bool) -> None:
        """ Adds the pens of the given elements, per type, to the slots; library_parts: the pen parameters of
        placed library parts too. """
        # A type with pen fields and library part pens is read twice: the progress counts each reading of an
        # element, so it never runs past the total.
        total = sum(len(by_type.get(t, [])) * ((1 if self.pen_fields.get(t) else 0) +
                                               (1 if library_parts and t in LIBRARY_PART_TYPES else 0)) for t in types)
        done = 0
        for element_type in types:
            elements = by_type.get(element_type, [])
            fields = self.pen_fields.get(element_type, [])
            if fields and not self.fields_available:
                self._read_typed_pens(element_type, elements, fields, done, total)
                done += len(elements)
            elif fields:
                paths = [f["path"] for f in fields]
                if element_type == "Hatch":
                    paths.append("determination")   # the fill category, which decides the purpose of the fill pens
                by_path = {f["path"]: f for f in fields}
                for chunk in batched(elements, READ_BATCH):
                    self._step(_("Reading the pens of {type}...", type=self.type_label(element_type)), done, total)
                    answers = read_tapir("GetElementFields", {"elements": chunk, "fields": paths}).get("elementFields", [])
                    for element, answer in zip(chunk, answers):
                        if not isinstance(answer, dict) or "fields" not in answer:
                            continue
                        category = answer["fields"].get("determination") if element_type == "Hatch" else None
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
                                               "key": path, "purpose": fill_category_purpose(field["purpose"], category),
                                               "pen": pen, "optional": optional})
                    done += len(chunk)
            if element_type in LIBRARY_PART_TYPES and library_parts:
                self._read_gdl_pens(element_type, elements, done, total)
                done += len(elements)

    def _read_material_pens(self) -> set[int] | None:
        """ The cut fill pens of every building material, or None when they cannot be read. """
        self._step(_("Reading the pens of the building materials..."), 0, 0)
        try:
            ids = run_command("GetAttributesByType", {"attributeType": "BuildingMaterial"}).get("attributeIds", [])
            pens = set()
            for chunk in batched(ids, READ_BATCH):
                answers = read_tapir("GetBuildingMaterials", {"attributeIds": chunk}).get("buildingMaterials", [])
                if len(answers) != len(chunk):
                    return None
                for answer in answers:
                    if not isinstance(answer, dict) or "cutFillPen" not in answer:
                        return None
                    for key in ("cutFillPen", "cutFillBackgroundPen"):
                        if isinstance(answer.get(key), int):
                            pens.add(answer[key])
            return pens
        except ArchicadError as e:
            print(f"Cannot read the pens of the building materials: {e}")
            return None

    def _read_typed_pens(self, element_type: str, elements: list[dict], fields: list[dict], done: int, total: int) -> None:
        """ Archicad 25 to 28: the pens of a type from GetDetailsOfElements (written later by its Modify command). """
        by_key = {f["path"]: f for f in fields}
        for chunk in batched(elements, READ_BATCH):
            self._step(_("Reading the pens of {type}...", type=self.type_label(element_type)), done, total)
            try:
                answers = read_tapir("GetDetailsOfElements", {"elements": chunk, "fields": ["details"]}) \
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
                answers = read_tapir("GetGDLParametersOfElements", {"elements": chunk, "includePossibleValues": False}) \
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
            answers = read_tapir("GetMissingLibPartNames", {"elements": chunk}).get("libPartNames", [])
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
                groups.items(), key=lambda g: (order.get(g[0][0], 99), purpose_order.get(group_purpose(g[0][1]), 99),
                                               self.purpose_label(g[0][1], g[0][0]).lower())):
            pens = ", ".join(f"{self._short_pen(pen)}: {count}" for pen, count in counter.most_common())
            # the most frequent pen of the pen table: the building material, transparent and the window background
            # are no pen a rule could set for every element of the row
            ordinary = [pen for pen, _count in counter.most_common() if pen is not None and pen not in SPECIAL_PENS]
            most = ordinary[0] if ordinary else None
            item = tree.insert("", "end", values=(self.type_label(element_type), self.purpose_label(purpose, element_type),
                                                  pens, len(guids), self._short_pen(most) if ordinary else "–",
                                                  ", ".join(sorted(keys))))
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
        if pen in SPECIAL_PENS:
            return f"{pen} ({_(SPECIAL_PENS[pen])})"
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
            purpose = group_purpose(purpose)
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
        # <<TreeviewSelect>> comes later, from the event queue: _purpose_picked tells it from a user's pick by this.
        self._selected_by_script = item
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
        if self.working:  # the rule editor is locked while reading or applying
            return
        item = self._chosen_purpose_item()
        if not item or not item[1] or ALL_TYPES not in self._chosen_types() or item[1] not in self._type_keys:
            return
        self.types_list.selection_clear(0, "end")
        self.types_list.selection_set(self._type_keys.index(item[1]))
        self._fill_purposes(keep=item)
        self.window.set_status(_("Element types set to {type}: this pen field belongs to {type}.",
                                 type=self.type_label(item[1])))

    def _purpose_picked(self) -> None:
        """ A purpose selected, by mouse, by keyboard or by the script itself (which sets no element type). """
        selection = self.purpose_tree.selection()
        # Tk may send the event more than once for one selection: the mark stays until another item is selected.
        by_script = bool(selection) and selection[0] == self._selected_by_script
        if selection and not by_script:
            self._selected_by_script = None
        self._fill_pen_values()
        self._suggest_pen()
        if selection and not by_script:
            self._purpose_clicked()

    def _typed_pen(self) -> int | None:
        """ The pen number of the pen box, also for Transparent (0) and Window background (-1) typed as words. """
        text = self.pen.get().strip()
        match = re.match(r"-?\d+", text)
        if match:
            return int(match.group(0))
        lower = text.lower()
        for pen, name in SPECIAL_PENS.items():
            if lower and lower in (name.lower(), _(name).lower()):
                return pen
        return None

    def _chosen_pen(self) -> int | str:
        if self.pen.get().strip().lower() in (self.pen_label(MATERIAL_PEN).lower(), _("building material").lower(),
                                              MATERIAL_PEN):
            return MATERIAL_PEN
        pen = self._typed_pen()
        if pen is None:
            raise ArchicadError(_("Enter a pen number, or pick a pen of the list."))
        if pen in SPECIAL_PENS:
            if not self._purpose_takes_special_pens(self._chosen_purpose()):
                raise ArchicadError(_("{pen} is only for fill backgrounds: pick a fill background purpose, or a pen "
                                      "between 1 and 255.", pen=_(SPECIAL_PENS[pen])))
            return pen
        if pen < 1 or pen > 255:
            raise ArchicadError(_("A pen number is between 1 and 255."))
        if self.pen_count and pen > self.pen_count:
            raise ArchicadError(_("The active pen table has no pen {pen} (it has {count}).", pen=pen, count=self.pen_count))
        return pen

    def _show_pen(self) -> None:
        number = self._typed_pen()
        pen = self.pens.get(number) if number is not None else None
        if number in SPECIAL_PENS:
            self.pen_swatch.configure(background=self.root.cget("background"))
            self.pen_info.configure(text=_(SPECIAL_PENS[number]))
        elif pen:
            self.pen_swatch.configure(background=pen["color"])
            width = pen.get("width")
            self.pen_info.configure(text=f"{pen['description']}  {width:.2f} mm" if isinstance(width, (int, float))
                                    else pen["description"])
        else:
            self.pen_swatch.configure(background=self.root.cget("background"))
            if number is None and self.pen.get().strip().lower() == self.pen_label(MATERIAL_PEN).lower():
                self.pen_info.configure(text=_("cut fill pens only: the element follows its building material again"))
            else:
                self.pen_info.configure(text=_("not in the active pen table") if number is not None and self.pens else "")

    def _suggest_pen(self) -> None:
        """ The pen most elements of the chosen types use for the chosen purpose, as a start: while the pen field is
        empty or still holds the script's own suggestion (or the pen of the rule just added), not over a pen typed
        or picked for this rule. """
        purpose = self._chosen_purpose()
        types = self._chosen_types()
        counter = Counter(s["pen"] for s in self.slots if purpose in slot_purposes(s) and s["pen"] is not None
                          and s["pen"] not in SPECIAL_PENS and (ALL_TYPES in types or s["type"] in types))
        text = self.pen.get().strip()
        if counter and (not text or text == self._suggested_pen):
            self.pen.set(self.pen_label(counter.most_common(1)[0][0]))
            self._suggested_pen = self.pen.get().strip()

    def open_pen_table(self) -> None:
        """ The pens of the active pen table as a matrix of their colours with their numbers, as Archicad's pen
        palettes show them: the current pen is framed, a click picks a pen. """
        if not self.pens:
            self.window.set_status(_("The pen table cannot be read here (Archicad 27 and later): enter the pen number."),
                                   "warning")
            return
        current = self._typed_pen()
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
        if self._purpose_takes_special_pens(self._chosen_purpose()):
            # a fill background may also be transparent or take the window's background colour
            special_row = ttk.Frame(top)
            special_row.pack(fill="x", padx=8, pady=(0, 8))

            def pick_special(pen: int) -> None:
                self.pen.set(self.pen_label(pen))
                top.destroy()

            for pen, name in SPECIAL_PENS.items():
                ttk.Button(special_row, text=f"{_(name)} ({pen})" + ("  ✓" if pen == current else ""),
                           command=lambda p=pen: pick_special(p)).pack(side="left", padx=(0, 6))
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
        pen = self._chosen_pen()
        if pen == MATERIAL_PEN and purpose not in MATERIAL_PURPOSES:
            raise ArchicadError(_("Only a cut fill pen (Cut fill foreground or background) can follow the building "
                                  "material."))
        return {"types": self._chosen_types(), "purpose": purpose, "pen": pen}

    def _fill_rules(self, select: int | None = None) -> None:
        tree = self.rules_tree
        tree.delete(*tree.get_children())
        ties = rule_ties(self.rules)
        for number, rule in enumerate(self.rules):
            types = [t for t in rule["types"] if t != ALL_TYPES]
            wins, loses = ties.get(number, ([], []))
            tie = []
            if wins:
                tie.append(_("wins over {rules}", rules=", ".join(str(n + 1) for n in wins)))
            if loses:
                tie.append(_("loses to {rules}", rules=", ".join(str(n + 1) for n in loses)))
            tree.insert("", "end", iid=str(number), values=(
                number + 1,
                ", ".join(self.type_label(t) for t in rule["types"]),
                self.purpose_label(rule["purpose"], types[0] if len(types) == 1 else None),
                self.pen_label(rule["pen"]), "; ".join(tie)))
        if select is not None and 0 <= select < len(self.rules):
            tree.selection_set(str(select))
            tree.see(str(select))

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
        self._suggested_pen = None

    def add_rule(self) -> None:
        self.rules.append(self._rule_from_editor())
        self._fill_rules()
        self.save_data()
        # The next purpose picked suggests its own most frequent pen again instead of keeping this one.
        self._suggested_pen = self.pen.get().strip()
        self.window.set_status(_("Rule added."), "success")

    def change_rule(self) -> None:
        selection = self.rules_tree.selection()
        if not selection:
            self.window.set_status(_("Select the rule to change first."), "warning")
            return
        number = int(selection[0])
        self.rules[number] = self._rule_from_editor()
        self._fill_rules(select=number)
        self.save_data()
        self.window.set_status(_("Rule changed."), "success")

    def move_rule(self, step: int) -> None:
        """ Moves the selected rule one place up (-1) or down (1): of two equally specific rules, the lower one wins. """
        selection = self.rules_tree.selection()
        if not selection:
            self.window.set_status(_("Select the rule to move first."), "warning")
            return
        number = int(selection[0])
        other = number + step
        if not 0 <= other < len(self.rules):
            return
        self.rules[number], self.rules[other] = self.rules[other], self.rules[number]
        self._fill_rules(select=other)
        self.save_data()
        self.window.set_status(_("Rule moved to place {place}.", place=other + 1), "success")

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
        """ The rules as a table, in their order. The first three columns are what Import reads back, in no language
        (the pen "material" gives a cut fill pen back to the building material); the element types are separated by
        |, which no CSV separator of Excel uses. """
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
                                                                  bool(self.override_material.get()), self.pen_count,
                                                                  bool(self.keep_special.get()))
        locked_ids = {(s["guid"], s["key"]) for s in locked}
        for change in [c for c in self.changes if (c["guid"], c["key"]) in locked_ids]:
            self.changes.remove(change)
            self.skipped.append({**change, "reason": _("the library part locks this parameter")})
        self.checked = False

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

    def _fill_preview(self, report: list[str] | None = None, summary: bool = True) -> None:
        """ Lists the changes and skipped pens; summary=False leaves out what they add up to, when the model was
        not read again after Apply and they are not known. """
        tree = self.changes_tree
        tree.delete(*tree.get_children())
        self._change_rows = {}
        groups: dict[tuple, set] = defaultdict(set)
        for change in self.changes:
            groups[(change["type"], slot_group(change), change["pen"], change["to"])].add(change["guid"])
        order = {t: i for i, t in enumerate(ELEMENT_TYPES)}
        for (element_type, purpose, old, new), guids in sorted(
                groups.items(), key=lambda g: (order.get(g[0][0], 99), g[0][1], str(g[0][2]), str(g[0][3]))):
            item = tree.insert("", "end", values=(self.type_label(element_type), self.purpose_label(purpose, element_type),
                                                  self._short_pen(old), self._short_pen(new), len(guids)))
            self._change_rows[item] = sorted(guids)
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
        if summary and not self.changes:
            lines.append(_("Nothing to do: every element the rules cover already has its pen ({count} pen(s) checked).",
                           count=self.unchanged))
        elif summary:
            lines.append(_("{pens} pen(s) of {elements} element(s) would change; {unchanged} already have the pen of their "
                           "rule. Nothing changes before Apply.", pens=len(self.changes), elements=elements,
                           unchanged=self.unchanged))
            if not report and not self.checked:
                lines.append(_("Check in Archicad asks Archicad, without changing anything, which of these changes it "
                               "would refuse."))
        lines += self._pen_set_hints()
        self.report_lines = lines
        self.preview_note.configure(text="\n".join(lines))

    def _pen_set_hints(self) -> list[str]:
        """ Where a rule moves every element it covers from one pen that nothing else uses, changing that pen in
        the pen set would look the same without changing elements. Only said when every element of the model was
        read (the whole project, hidden ones too, library parts too, no type left unread) and the building materials,
        whose cut fill pens the elements without a pen of their own use, are known not to use that pen. """
        hints = []
        if not self.model_read or len(self.read_with) != 4:
            return hints
        scope, _story, visible_only, library_parts = self.read_with
        if scope != "project" or visible_only or not library_parts or self.not_reachable or self.material_pens is None:
            return hints
        # every pen of every element read, also the ones skipped (a locked element keeps its pen)
        used_by: dict[int, set] = defaultdict(set)
        for slot in self.slots:
            if slot["pen"] is not None:
                used_by[slot["pen"]].add((slot["guid"], slot["source"], slot["key"]))
        by_rule: dict[int, list[dict]] = defaultdict(list)
        for change in self.changes:
            by_rule[id(pick_rule(self.rules, change["type"], slot_purposes(change)))].append(change)
        for changes in by_rule.values():
            olds = {c["pen"] for c in changes}
            if len(olds) != 1 or None in olds or changes[0]["to"] is None:
                continue
            old = olds.pop()
            if old in SPECIAL_PENS or changes[0]["to"] in SPECIAL_PENS:
                continue  # transparent and the window background are no pen of the pen set
            if old in self.material_pens:
                continue
            covered = {(c["guid"], c["source"], c["key"]) for c in changes}
            if used_by[old] <= covered:
                hints.append(_("Pen {old} is used only where it changes to pen {new}, in the elements of the model and "
                               "the building materials: changing pen {old} in the pen set would give the same look "
                               "without changing elements. Check first that no other attribute (composite, profile, "
                               "line type, zone category) and no drawing on a worksheet, detail or layout uses it.",
                               old=old, new=changes[0]["to"]))
        return hints

    def select_skipped(self) -> None:
        guids = sorted({g for i in self.skipped_tree.selection() for g in self._skipped_rows.get(i, [])})
        self._select(guids)

    def select_changes(self) -> None:
        guids = sorted({g for i in self.changes_tree.selection() for g in self._change_rows.get(i, [])})
        self._select(guids)

    # -- check and apply --

    def _change_requests(self, changes: list[dict]) -> tuple[dict, list[dict], list[dict]]:
        """ The changes as the parameters of the change commands: (type -> the items of its Modify<Type> command,
        the items of SetElementFields, the items of SetGDLParametersOfElements). A pen given back to the building
        material ("to" None) is written as not overridden. """
        field_changes: dict[str, dict] = defaultdict(dict)
        gdl_changes: dict[str, list] = defaultdict(list)
        typed_changes: dict[str, dict[str, dict]] = defaultdict(lambda: defaultdict(dict))
        for change in changes:
            to = change["to"]
            if change["source"] == "typed":
                if change["optional"]:
                    value = {"overridden": False} if to is None else {"overridden": True, "penIndex": to}
                else:
                    value = to
                typed_changes[change["type"]][change["guid"]][change["key"]] = value
            elif change["source"] == "field":
                if change["optional"]:
                    value = {"hasValue": False} if to is None else {"hasValue": True, "value": to}
                else:
                    value = to
                field_changes[change["guid"]][change["key"]] = value
            else:
                gdl_changes[change["guid"]].append({"name": change["key"], "value": to})
        typed = {t: [{"elementId": {"guid": g}, **pens} for g, pens in by_guid.items()]
                 for t, by_guid in typed_changes.items()}
        fields = [{"elementId": {"guid": g}, "fields": f} for g, f in field_changes.items()]
        gdl = [{"elementId": {"guid": g}, "gdlParameters": p} for g, p in gdl_changes.items()]
        return typed, fields, gdl

    @staticmethod
    def _result_error(result) -> str | None:
        """ The error message of an execution result, None for a success. """
        if isinstance(result, dict) and result.get("success"):
            return None
        error = result.get("error") if isinstance(result, dict) else None
        if isinstance(error, dict):
            return str(error.get("message") or error)
        return str(error or result)

    def check_in_archicad(self, report: list[str] | None = None) -> bool:
        """ Sends the planned changes to SetElementFields and SetGDLParametersOfElements with dryRun: Archicad checks
        them and changes nothing. A change it would refuse moves to Skipped with Archicad's reason, as does a library
        part pen its Parameter Script would set to another pen. Returns False when the check did not finish. """
        if not self.preview():
            return False
        if not self.changes:
            self.window.set_status(_("Nothing to do."), "success")
            return True
        typed, fields, gdl = self._change_requests(self.changes)
        refused: dict[str, str] = {}             # guid -> reason, for the field changes
        gdl_refused: dict[tuple, str] = {}       # (guid, GDL name) -> reason
        try:
            with self._working(_("Checking the changes in Archicad...")):
                if fields:
                    self._step(_("Checking the changes in Archicad..."), 0, 2)
                    results = run_tapir("SetElementFields", {"elementsWithFields": fields, "dryRun": True}) \
                        .get("executionResults", [])
                    for item, result in zip(fields, results):
                        error = self._result_error(result)
                        if error:
                            refused[item["elementId"]["guid"]] = _("Archicad would refuse it: {error}", error=error)
                if gdl:
                    self._step(_("Checking the changes in Archicad..."), 1, 2)
                    results = run_tapir("SetGDLParametersOfElements",
                                        {"elementsWithGDLParameters": gdl, "dryRun": True}).get("executionResults", [])
                    for item, result in zip(gdl, results):
                        guid = item["elementId"]["guid"]
                        wanted = {p["name"]: p["value"] for p in item["gdlParameters"]}
                        error = self._result_error(result)
                        if error:
                            for name in wanted:
                                gdl_refused[(guid, name)] = _("Archicad would refuse it: {error}", error=error)
                            continue
                        # The Parameter Script runs in the dry run too: a pen it sets to another value is not kept.
                        for value in (result.get("wouldChange") or {}).get("newValue") or []:
                            if not isinstance(value, dict):
                                continue
                            name, got = value.get("name"), value.get("value")
                            if name in wanted and isinstance(got, (int, float)) and not isinstance(got, bool) \
                                    and int(got) != wanted[name]:
                                gdl_refused[(guid, name)] = _(
                                    "the library part's Parameter Script would set it to pen {pen}", pen=int(got))
        except Cancelled:
            self.window.set_status(_("Cancelled."), "warning")
            return False
        kept = []
        for change in self.changes:
            reason = None
            if change["source"] == "field":
                reason = refused.get(change["guid"])
            elif change["source"] == "gdl":
                reason = gdl_refused.get((change["guid"], change["key"]))
            if reason:
                self.skipped.append({**change, "reason": reason})
            else:
                kept.append(change)
        moved = len(self.changes) - len(kept)
        self.changes = kept
        self.checked = True
        lines = [_("Checked in Archicad, nothing was changed: {moved} pen(s) Archicad would not take moved to Skipped.",
                   moved=moved)]
        if typed:
            lines.append(_("The pens written with the Modify commands of Archicad 25 to 28 cannot be checked "
                           "beforehand: Apply reports what Archicad did not keep."))
        self._fill_preview(lines + list(report or []))
        self.window.set_status(lines[0], "warning" if moved else "success")
        return True

    def apply(self) -> None:
        checked = self.checked
        if not self.preview():
            return
        if checked and not self.check_in_archicad():
            # The changes Archicad would refuse stay out, as the check listed them; a cancelled check applies nothing.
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
        typed, fields, gdl = self._change_requests(self.changes)
        # guid -> what each command did to the element ("ok", "partly", "failed"): a door can be changed by
        # SetElementFields and by SetGDLParametersOfElements, and is one element all the same
        outcomes: dict[str, set] = defaultdict(set)
        failures: list[tuple[str, str]] = []   # (guid, the line that says why)
        steps = 0
        cancelled = False
        stopped = None
        try:
            with self._working(_("Changing the pens...")):
                # One call per command, as each call is one Undo step.
                total = len(typed) + bool(fields) + bool(gdl)
                done = 0
                for element_type, items in typed.items():
                    command, list_key, _keys = TYPED_PENS[element_type]
                    self._step(_("Changing the pens..."), done, total)
                    results = run_tapir(command, {list_key: items}).get("executionResults", [])
                    steps += 1
                    self._count_results(items, results, outcomes, failures)
                    done += 1
                if fields:
                    self._step(_("Changing the pens..."), done, total)
                    results = run_tapir("SetElementFields", {"elementsWithFields": fields}).get("executionResults", [])
                    steps += 1
                    self._count_results(fields, results, outcomes, failures)
                    done += 1
                if gdl:
                    self._step(_("Changing the library part pens..."), done, total)
                    results = run_tapir("SetGDLParametersOfElements", {"elementsWithGDLParameters": gdl}) \
                        .get("executionResults", [])
                    steps += 1
                    self._count_results(gdl, results, outcomes, failures)
        except Cancelled:
            cancelled = True
        except Exception as e:  # noqa: BLE001 - the steps already made stay made, so their report must be shown
            stopped = self._error_text(e)
        before = len(self.changes)
        read_error = None
        try:
            self._read_again(self.changes)
        except Exception as e:  # noqa: BLE001 - the report of Apply is shown however the read ended
            read_error = self._error_text(e)
        if self.model_read:
            self._plan()
        else:
            self.changes, self.skipped, self.unchanged = [], [], 0
            if read_error is None:
                cancelled = True
        # each element once: changed when every command changed all it was given, not changed when none changed
        # anything, partly changed otherwise
        changed = {g for g, o in outcomes.items() if o == {"ok"}}
        not_changed = {g for g, o in outcomes.items() if not o & {"ok", "partly"}}
        partly = set(outcomes) - changed - not_changed
        report = [_("Changed {changed} element(s) in {steps} Undo step(s) (Edit > Undo in Archicad takes back one at a "
                    "time).", changed=len(changed), steps=steps)]
        if self.model_read:
            report.append(_("The pens of the {elements} element(s) that were to change were read again after Apply, to "
                            "check which ones Archicad kept.", elements=elements))
        if stopped:
            report.append(_("Stopped; the pens changed before that stay changed: {error}", error=stopped))
        if read_error:
            report.append(_("Reading the pens again after Apply failed, so Read model shows which pens Archicad kept: "
                            "{error}", error=read_error))
        if cancelled:
            report.append(_("Cancelled: the pens changed before that stay changed."))
        for guids, heading in ((partly, _("{count} element(s) were partly changed: Archicad did not keep some of their "
                                          "pens, the others were changed:", count=len(partly))),
                               (not_changed, _("{count} element(s) were not changed:", count=len(not_changed)))):
            if not guids:
                continue
            lines = [line for guid, line in failures if guid in guids]
            report.append(heading)
            report += [f"  {line}" for line in lines[:20]]
            if len(lines) > 20:
                report.append(_("  ... and {count} more (see the palette's output).", count=len(lines) - 20))
        for _guid, line in failures:
            print(line)
        if self.changes:
            report.append(_("After reading them again, {count} of {before} pen(s) still differ from the rules: "
                            "Archicad did not keep them.", count=len(self.changes), before=before))
        self._fill_preview(report, summary=self.model_read)
        self.notebook.select(2)
        self.window.set_status(report[0], "warning" if failures or cancelled or stopped or read_error or self.changes
                               else "success")

    @staticmethod
    def _error_text(error: Exception) -> str:
        """ The text of an error that stopped Apply; one that is not Archicad's goes to the palette's output too. """
        if isinstance(error, ArchicadError):
            return str(error)
        traceback.print_exc()
        return f"{type(error).__name__}: {error}"

    def _read_again(self, changes: list[dict]) -> None:
        """ Reads the pens of the elements of changes again, in place of what was read of them before, so the next
        preview shows what Archicad kept; the rest of the scope is not read again. When it is cancelled or fails,
        model_read is False: the pens of these elements are not known then. """
        by_type: dict[str, list[dict]] = defaultdict(list)
        seen = set()
        for change in changes:
            if change["guid"] not in seen:
                seen.add(change["guid"])
                by_type[change["type"]].append({"elementId": {"guid": change["guid"]}})
        self.model_read = False
        self.slots = [s for s in self.slots if s["guid"] not in seen]
        try:
            with self._working(_("Reading the pens of the changed elements again, to check which ones Archicad "
                                 "kept...")):
                self._read_slot_pens(list(by_type), by_type, self.read_with[3])
        except Cancelled:
            return
        self.model_read = True
        self._index_purposes()
        self._fill_in_use()

    def _count_results(self, chunk: list[dict], results: list, outcomes: dict[str, set],
                       failures: list[tuple[str, str]]) -> None:
        types = {s["guid"]: s["type"] for s in self.slots}
        for item, result in zip(chunk, results):
            guid = item["elementId"]["guid"]
            if isinstance(result, dict) and result.get("success"):
                outcomes[guid].add("ok")
                continue
            error = (result or {}).get("error") if isinstance(result, dict) else None
            message = error.get("message") if isinstance(error, dict) else str(error or result)
            outcomes[guid].add("partly" if self._partly_kept(item, str(message)) else "failed")
            failures.append((guid, f"{self.type_label(types.get(guid, ''))} {guid}: {message}"))

    @staticmethod
    def _partly_kept(item: dict, message: str) -> bool:
        """ Whether SetElementFields changed some of the fields of the element: it fails an element when Archicad did
        not keep every value, naming each field not kept (" path is value."), and changes the other fields. """
        fields = item.get("fields")
        if not isinstance(fields, dict) or not message.startswith("Archicad did not keep every value:"):
            return False
        return any(f" {path} is " not in message for path in fields)

    # -- export --

    def export_report(self) -> None:
        path = filedialog.asksaveasfilename(parent=self.root, title=_("Export report"), defaultextension=".xlsx",
                                            filetypes=FILE_TYPES)
        if not path:
            return
        change_headers = [_("Element type"), _("Purpose"), _("From pen"), _("To pen"), _("Element GUID")]
        change_rows = [[self.type_label(c["type"]), self.purpose_label(slot_group(c), c["type"]), self._short_pen(c["pen"]), self._short_pen(c["to"]),
                        c["guid"]] for c in self.changes]
        if not path.lower().endswith(".xlsx"):
            write_table(path, change_headers, change_rows)
        else:
            in_use_rows = []
            for (element_type, purpose), (counter, _guids, keys) in sorted(self._in_use().items()):
                for pen, count in counter.most_common():
                    in_use_rows.append([self.type_label(element_type), self.purpose_label(purpose, element_type),
                                        self._short_pen(pen), count, ", ".join(sorted(keys))])
            skipped_rows = [[self.type_label(s["type"]), self.purpose_label(slot_group(s), s["type"]), self._short_pen(s["pen"]),
                             self._short_pen(s["to"]), s["reason"], s["guid"]] for s in self.skipped]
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
        self.window.run(on_start=self.load, on_close=self.save_data, can_close=self._can_close)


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
    "Drafting lines (lines, arcs, polylines, splines, fill contours)":
        "Zeichnungslinien (Linien, Bögen, Polylinien, Splines, Füllungskonturen)",
    "Drafting fill foreground": "Zeichnungsfüllung Vordergrundstift",
    "Drafting fill background": "Zeichnungsfüllung Hintergrundstift",
    "Drafting": "Zeichnung",
    "{purpose} (by GDL name)": "{purpose} (nach GDL-Name)",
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
    "A rule for fewer element types overrides one for more types; of two rules for the same number of types, the lower "
    "one in the list wins (Move up, Move down). For a cut fill, the pen Building material gives the pen back to the "
    "building material. The script changes which pen an element uses; to "
    "change the colour or weight of a pen everywhere, change the pen in the pen set instead (Options > Element "
    "Attributes > Pens & Colors). The pen table itself is never changed.":
        "Eine Regel für weniger Elementtypen geht einer für mehr Typen vor; von zwei Regeln für gleich viele Typen gilt "
        "die untere in der Liste (Nach oben, Nach unten). Für eine Schnittfüllung gibt der Stift Baustoff den Stift an "
        "den Baustoff zurück. Das Skript ändert, welchen Stift ein "
        "Element verwendet; um Farbe oder Stärke eines Stifts überall zu ändern, ändern Sie stattdessen den Stift im "
        "Stiftsatz (Optionen > Element-Attribute > Stifte & Farben). Die Stifttabelle selbst wird nie geändert.",
    "On a tie (same purpose, as many types)": "Bei Gleichstand (gleicher Zweck, gleich viele Typen)",
    "Move up": "Nach oben",
    "Move down": "Nach unten",
    "wins over {rules}": "gilt vor {rules}",
    "loses to {rules}": "weicht {rules}",
    "Select the rule to move first.": "Zuerst die zu verschiebende Regel auswählen.",
    "Rule moved to place {place}.": "Regel an Stelle {place} verschoben.",
    "Building material (follow it)": "Baustoff (ihm folgen)",
    "cut fill pens only: the element follows its building material again":
        "nur für Schnittfüllungen: das Element folgt wieder seinem Baustoff",
    "Only a cut fill pen (Cut fill foreground or background) can follow the building material.":
        "Nur ein Stift der Schnittfüllung (Vorder- oder Hintergrundstift) kann dem Baustoff folgen.",
    "this pen cannot follow a building material": "dieser Stift kann keinem Baustoff folgen",
    "This project is not saved yet. Start from the {count} rule(s) of the last untitled project?\n\n"
    "Cancel starts without rules. Save the project to keep its own rules.":
        "Dieses Projekt ist noch nicht gesichert. Mit den {count} Regel(n) des letzten unbenannten Projekts beginnen?"
        "\n\nAbbrechen beginnt ohne Regeln. Sichern Sie das Projekt, damit es eigene Regeln behält.",
    "The current view shows none of the selected elements (layers, renovation filter).":
        "Die aktuelle Ansicht zeigt keines der ausgewählten Elemente (Ebenen, Renovierungsfilter).",
    "Check in Archicad (nothing changes)": "In Archicad prüfen (nichts ändert sich)",
    "Check in Archicad asks Archicad, without changing anything, which of these changes it would refuse.":
        "In Archicad prüfen fragt Archicad, ohne etwas zu ändern, welche dieser Änderungen es ablehnen würde.",
    "Checking the changes in Archicad...": "Die Änderungen werden in Archicad geprüft...",
    "Archicad would refuse it: {error}": "Archicad würde es ablehnen: {error}",
    "the library part's Parameter Script would set it to pen {pen}":
        "das Parameter-Skript des Bibliotheksteils würde ihn auf Stift {pen} setzen",
    "Checked in Archicad, nothing was changed: {moved} pen(s) Archicad would not take moved to Skipped.":
        "In Archicad geprüft, nichts wurde geändert: {moved} Stift(e), die Archicad nicht übernähme, stehen nun unter "
        "Übersprungen.",
    "The pens written with the Modify commands of Archicad 25 to 28 cannot be checked beforehand: Apply reports what "
    "Archicad did not keep.":
        "Die Stifte, die mit den Modify-Befehlen von Archicad 25 bis 28 geschrieben werden, lassen sich nicht vorab "
        "prüfen: Anwenden meldet, was Archicad nicht übernommen hat.",
    "The pens of the {elements} element(s) that were to change were read again after Apply, to check which ones "
    "Archicad kept.":
        "Die Stifte der {elements} zu ändernden Element(e) wurden nach Anwenden erneut gelesen, um zu prüfen, welche "
        "Archicad übernommen hat.",
    "After reading them again, {count} of {before} pen(s) still differ from the rules: Archicad did not keep them.":
        "Nach dem erneuten Lesen weichen {count} von {before} Stift(en) noch von den Regeln ab: Archicad hat sie nicht "
        "übernommen.",
    "Reading the pens of the changed elements again, to check which ones Archicad kept...":
        "Die Stifte der geänderten Elemente werden erneut gelesen, um zu prüfen, welche Archicad übernommen hat...",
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
    "Transparent": "Transparent",
    "Window background": "Fensterhintergrund",
    "{pen} is only for fill backgrounds": "{pen} gibt es nur für Füllungshintergründe",
    "{pen} is kept (option Keep transparent and window background fills)":
        "{pen} bleibt (Option Transparente Füllungen und Fensterhintergrund beibehalten)",
    "Keep transparent and window background fills (unless a rule sets one of them)":
        "Transparente Füllungen und Fensterhintergrund beibehalten (außer eine Regel setzt eines davon)",
    "{pen} is only for fill backgrounds: pick a fill background purpose, or a pen between 1 and 255.":
        "{pen} gibt es nur für Füllungshintergründe: einen Hintergrund-Zweck wählen oder einen Stift zwischen 1 und 255.",
    "Nothing is selected. Select the elements first, or pick another scope.":
        "Nichts ist ausgewählt. Zuerst Elemente auswählen oder einen anderen Bereich wählen.",
    "Pick the story first.": "Zuerst das Geschoss wählen.",
    "Listing the elements...": "Elemente werden aufgelistet...",
    "in a hotlinked module": "in einem Hotlink-Modul",
    "not editable: locked, on a locked or hidden layer, or not reserved in Teamwork":
        "nicht bearbeitbar: gesperrt, auf einer gesperrten oder ausgeblendeten Ebene oder in Teamwork nicht reserviert",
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
    "only a cut fill pen (cutFillForeground, cutFillBackground) can follow the building material":
        "nur ein Stift der Schnittfüllung (cutFillForeground, cutFillBackground) kann dem Baustoff folgen",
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
    "Pen {old} is used only where it changes to pen {new}, in the elements of the model and the building materials: "
    "changing pen {old} in the pen set would give the same look without changing elements. Check first that no other "
    "attribute (composite, profile, line type, zone category) and no drawing on a worksheet, detail or layout uses it.":
        "Stift {old} wird in den Elementen des Modells und den Baustoffen nur dort verwendet, wo er zu Stift {new} wird: "
        "Stift {old} im Stiftsatz zu ändern, ergäbe dasselbe Bild, ohne Elemente zu ändern. Vorher prüfen, dass kein "
        "anderes Attribut (Mehrschichtiger Aufbau, Profil, Linientyp, Zonenkategorie) und keine Zeichnung auf einem "
        "Arbeitsblatt, Detail oder Layout ihn verwendet.",
    "Reading the pens of the building materials...": "Die Stifte der Baustoffe werden gelesen...",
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
    "Stopped; the pens changed before that stay changed: {error}":
        "Angehalten; die bis dahin geänderten Stifte bleiben geändert: {error}",
    "Reading the pens again after Apply failed, so Read model shows which pens Archicad kept: {error}":
        "Das erneute Lesen der Stifte nach dem Anwenden ist fehlgeschlagen; Modell lesen zeigt, welche Stifte "
        "Archicad übernommen hat: {error}",
    "{count} element(s) were not changed:": "{count} Element(e) wurden nicht geändert:",
    "{count} element(s) were partly changed: Archicad did not keep some of their pens, the others were changed:":
        "{count} Element(e) wurden teilweise geändert: Archicad hat einige ihrer Stifte nicht übernommen, die anderen "
        "wurden geändert:",
    "  ... and {count} more (see the palette's output).": "  ... und {count} weitere (siehe die Ausgabe der Palette).",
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
