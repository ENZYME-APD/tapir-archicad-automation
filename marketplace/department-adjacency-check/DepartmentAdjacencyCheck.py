# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = [
#     "matplotlib==3.10.3",
#     "networkx==3.4.2",
#     "numpy==2.2.6",
#     "openpyxl==3.1.5",
#     "scipy==1.15.3",
#     "shapely==2.1.1",
# ]
# ///

# /// tapir
# category = "quality-assurance"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "1.8.1"
# changes = "files"
# ///

"""
Department Adjacency Check

Checks a hospital, school or laboratory plan against its brief: which departments must be next to each other
(or must not), and how far the daily trips between them walk. A planning aid, not a design.

- The brief is an Excel (.xlsx) or CSV file: the departments, an adjacency matrix (required, desirable, neutral,
  avoid) and, optionally, a flow matrix (trips per day). "Write a template..." writes one to fill in.
- The departments are found in the model as zones, by zone category, a property, or a name or number prefix.
- Two departments touch when a door joins a zone of one with a zone of the other (GetRelationsOfElements where
  Archicad gives it, and the zones on the two sides of the door's opening), or, when ticked, when their zones
  meet along an edge with no wall between them.
- The walking distances run over the floor, around walls, columns and curtain walls and through door openings:
  the walkable floor is built as in the Escape Travel Distances script (zones joined by door openings, minus the
  floor plan cut fill of walls, columns and curtain walls), and the shortest routes are found with networkx on a
  visibility graph over its corners. Stair and lift zones join the stories, with a time per story.
- It reports each adjacency of the brief as met or broken, the total travel (trips x distance and x time), an
  adjacency diagram and a heat map of the distances (PNG, matplotlib), and a table for Excel or CSV.
- "Suggest arrangement" treats the departments' current blocks as places and looks for the assignment of
  departments to places with the least total travel (a quadratic assignment problem: every arrangement tried up
  to 8 departments, else scipy.optimize.quadratic_assignment's FAQ and 2-opt methods and a 2-opt search that
  only swaps departments whose areas are within the tolerance). It only reports; it moves nothing.

It only reads the model and highlights zones. It writes its settings to Documents/Tapir/DepartmentAdjacencyCheck.json
and the files you pick. "python DepartmentAdjacencyCheck.py --self-test" checks the numbers without Archicad.
"""

import csv
import itertools
import json
import math
import sys
import time
from pathlib import Path

import networkx as nx
import numpy as np
import shapely
from shapely.geometry import GeometryCollection, MultiPolygon, Polygon
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

SELF_TEST = "--self-test" in sys.argv

try:
    from utilities.archicad import ArchicadError, batched, get_details_of_elements, run_tapir, select_elements
    from utilities.export import FILE_TYPES, write_table, write_workbook
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    if not SELF_TEST:
        sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
                 "utilities and aclib folders of builtin-scripts "
                 "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this "
                 "script.")
    ArchicadError = RuntimeError  # the self-test calls no Archicad

SCRIPT_NAME = "Department Adjacency Check"
EPSILON = 1e-6
# a route may touch the boundary of the walkable floor (run along a wall face, round a corner) within this distance
VISIBILITY_TOLERANCE = 1e-4
# how far a door's opening reaches past the faces of its wall, so it joins the zones on both sides
OPENING_OVERLAP = 0.03
# a way narrower than this (m), between two walls or columns, is closed
CLOSED_GAP = 0.01
# how far (m) the straight pieces that follow a curved edge may lie from it
CURVE_ERROR = 0.005
# how far past a face of the wall the zone on that side of a door is looked for
SIDE_PROBE = 0.3
# parts of the walkable floor smaller than this (m2) are left out
MIN_AREA = 0.05
# zones closer than this meet; a shared edge at least OPEN_EDGE long that no wall covers joins them
MEET_DISTANCE = 0.05
OPEN_EDGE = 0.8
# two stair or lift zones of neighbouring stories are joined when their plans overlap by this much (m2)
SHAFT_OVERLAP = 0.5
# up to this many departments every arrangement is tried
EXHAUSTIVE_LIMIT = 8
FEET = 0.3048
SQUARE_FEET = FEET * FEET

REQUIRED, DESIRABLE, NEUTRAL, AVOID = "required", "desirable", "neutral", "avoid"
# the codes of the adjacency matrix: the words, their first letters, and Muther's closeness letters (A E I O U X)
CODES = {
    "required": REQUIRED, "r": REQUIRED, "must": REQUIRED, "a": REQUIRED,
    "desirable": DESIRABLE, "d": DESIRABLE, "e": DESIRABLE, "i": DESIRABLE,
    "neutral": NEUTRAL, "n": NEUTRAL, "o": NEUTRAL, "u": NEUTRAL, "": NEUTRAL, "-": NEUTRAL,
    "avoid": AVOID, "x": AVOID,
}
SECTIONS = ("departments", "adjacency", "flows")

MET, BROKEN, NOT_MET, KEPT_APART, MISSING = "Met", "Broken", "Not met", "Kept apart", "Not in the model"

MATCH_MODES = {
    "category": "Zone category",
    "property": "Property value",
    "name": "Zone name starts with",
    "number": "Zone number starts with",
}
MEASURE_MODES = {"doors": "Department doors", "centre": "Department centre"}
UNITS = {"m": "Metres (m)", "ft": "Feet (ft)"}

BROKEN_COLOR = [220, 40, 40, 255]
FINE_COLOR = [40, 170, 70, 255]
FOUND_COLOR = [0, 110, 220, 255]
DIMMED_COLOR = [200, 200, 200, 160]


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


SETTINGS_FILE = settings_folder() / "DepartmentAdjacencyCheck.json"


def parse_number(text) -> float | None:
    try:
        value = float(str(text).strip().replace(",", "."))
    except ValueError:
        return None
    return value if math.isfinite(value) else None


def key_of(name) -> str:
    return " ".join(str(name or "").split()).casefold()


def cell_text(value) -> str:
    if value is None:
        return ""
    if isinstance(value, bool):
        return "Yes" if value else "No"
    if isinstance(value, float) and value.is_integer():
        return str(int(value))
    if isinstance(value, list):
        return ", ".join(cell_text(v) for v in value)
    return " ".join(str(value).split())


# ---- the brief ----

class Brief:
    def __init__(self):
        self.departments: list[str] = []
        self.match: list[str] = []
        self.adjacency: dict[tuple[int, int], str] = {}
        self.flows: np.ndarray | None = None
        self.notes: list[str] = []

    def relation(self, i: int, j: int) -> str:
        return self.adjacency.get((min(i, j), max(i, j)), NEUTRAL)

    def trips(self, i: int, j: int) -> float:
        return 0.0 if self.flows is None else float(self.flows[i, j] + self.flows[j, i])


def sections_from_rows(rows: list[list[str]]) -> dict[str, list[list[str]]]:
    """ The tables of one sheet or CSV file: a row holding only Departments, Adjacency or Flows starts that table;
    rows before any such title are the adjacency matrix. """
    tables: dict[str, list[list[str]]] = {}
    current = "adjacency"
    for row in rows:
        filled = [cell for cell in row if cell]
        if len(filled) == 1 and row and row[0] and key_of(row[0]) in SECTIONS:
            current = key_of(row[0])
            tables.setdefault(current, [])
            continue
        tables.setdefault(current, []).append(row)
    return tables


def read_tables(path: str) -> dict[str, list[list[str]]]:
    """ The Departments, Adjacency and Flows tables of a brief: the sheets of those names of a workbook, or the
    titled parts of a CSV file (or of the first sheet of a workbook without such sheets). """
    if path.lower().endswith((".xlsx", ".xlsm")):
        import openpyxl
        workbook = openpyxl.load_workbook(path, read_only=True, data_only=True)
        try:
            sheets = [(key_of(ws.title), [[cell_text(v) for v in row] for row in ws.iter_rows(values_only=True)])
                      for ws in workbook.worksheets]
        finally:
            workbook.close()
        named = {}
        for name, rows in sheets:
            if name in SECTIONS and name not in named:
                named[name] = rows
        return named if named else sections_from_rows(sheets[0][1] if sheets else [])
    with open(path, newline="", encoding="utf-8-sig") as file:
        text = file.read()
    separator = max(",;\t", key=text.count)
    rows = [[cell_text(c) for c in row] for row in csv.reader(text.splitlines(), delimiter=separator)]
    return sections_from_rows(rows)


def parse_matrix(rows: list[list[str]]) -> list[tuple[str, str, str]]:
    """ (row name, column name, cell) of a matrix whose first row names the columns and first column the rows. """
    rows = [r for r in rows if any(r)]
    if not rows:
        return []
    columns = [(k, name) for k, name in enumerate(rows[0]) if k > 0 and name]
    cells = []
    for row in rows[1:]:
        if not row or not row[0]:
            continue
        for k, column in columns:
            cells.append((row[0], column, row[k] if k < len(row) else ""))
    return cells


def parse_brief(tables: dict[str, list[list[str]]]) -> Brief:
    brief = Brief()
    index: dict[str, int] = {}

    def add(name: str, match: str = "") -> int | None:
        k = key_of(name)
        if not k:
            return None
        if k in index:
            return index[k]
        index[k] = len(brief.departments)
        brief.departments.append(" ".join(name.split()))
        brief.match.append(" ".join((match or name).split()))
        return index[k]

    listed = [r for r in tables.get("departments", []) if any(r)]
    if listed:
        header = [key_of(c) for c in listed[0]]
        name_col = next((k for k, h in enumerate(header) if h in ("department", "departments", "dept", "name")), None)
        match_col = next((k for k, h in enumerate(header) if h.startswith("match") or h in ("zones", "zone")), None)
        body = listed[1:] if name_col is not None else listed
        name_col = name_col or 0
        for row in body:
            name = row[name_col] if name_col < len(row) else ""
            match = row[match_col] if match_col is not None and match_col < len(row) else ""
            if key_of(name) in index:
                brief.notes.append(f"{name} is listed twice in Departments; the first is used")
            add(name, match)

    fixed = bool(brief.departments)
    left_out: set[str] = set()

    def department(name: str) -> int | None:
        k = key_of(name)
        if k in index:
            return index[k]
        if fixed:
            if k not in left_out:
                left_out.add(k)
                brief.notes.append(f"{name} is not in the Departments list and is left out")
            return None
        return add(name)

    adjacency = parse_matrix(tables.get("adjacency", []))
    for row, column, value in adjacency:
        department(column)
    given: dict[tuple[int, int], str] = {}
    for row, column, value in adjacency:
        i, j = department(row), department(column)
        if i is None or j is None or i == j:
            continue
        code = CODES.get(key_of(value))
        if code is None:
            brief.notes.append(f"'{value}' for {row} / {column} is not a code (R, D, N or X) and is left out")
            continue
        pair = (min(i, j), max(i, j))
        old = brief.adjacency.get(pair, NEUTRAL)
        if value and pair in given and given[pair] != code and NEUTRAL in (code, given[pair]):
            stated = code if given[pair] == NEUTRAL else given[pair]
            brief.notes.append(f"{row} / {column} is both {given[pair]} and {code}; {stated} is used")
        if value:
            given.setdefault(pair, code)
        if code == NEUTRAL or old == code:
            continue
        if old != NEUTRAL:
            brief.notes.append(f"{row} / {column} is both {old} and {code}; {old} is used")
            continue
        brief.adjacency[pair] = code

    flows = parse_matrix(tables.get("flows", []))
    for row, column, value in flows:
        department(row), department(column)
    if flows:
        matrix = np.zeros((len(brief.departments), len(brief.departments)))
        for row, column, value in flows:
            i, j = department(row), department(column)
            if i is None or j is None or i == j or not value:
                continue
            number = parse_number(value)
            if number is None or number < 0:
                brief.notes.append(f"'{value}' trips for {row} / {column} is not a number of trips and is left out")
                continue
            matrix[i, j] += number
        if matrix.any():
            brief.flows = matrix
    return brief


def template_tables() -> dict[str, list[list]]:
    names = ["Emergency", "Imaging", "Theatres", "Intensive care", "Wards", "Kitchen"]
    adjacency = [
        ["", "R", "R", "D", "N", "X"],
        ["R", "", "D", "D", "N", "N"],
        ["R", "D", "", "R", "D", "X"],
        ["D", "D", "R", "", "D", "N"],
        ["N", "N", "D", "D", "", "D"],
        ["X", "N", "X", "N", "D", ""],
    ]
    flows = [
        [0, 60, 25, 10, 15, 0],
        [40, 0, 5, 10, 30, 0],
        [10, 5, 0, 20, 30, 0],
        [5, 10, 15, 0, 10, 0],
        [10, 25, 30, 10, 0, 20],
        [0, 0, 0, 0, 20, 0],
    ]
    return {
        "departments": [["Department", "Match", "Notes"]] + [[n, n, ""] for n in names],
        "adjacency": [[""] + names] + [[n] + row for n, row in zip(names, adjacency)],
        "flows": [[""] + names] + [[n] + row for n, row in zip(names, flows)],
    }


TEMPLATE_HELP = [
    ["How to fill in this brief"],
    ["Departments: one row per department. Match is the zone category, property value or name / number prefix of "
     "its zones in the model (the department's name when empty)."],
    ["Adjacency: R = required, D = desirable, N or empty = neutral, X = avoid. Muther's letters work too "
     "(A = required, E and I = desirable, O and U = neutral, X = avoid). Fill one half of the matrix or both."],
    ["Flows (optional): trips per day from the row's department to the column's department."],
]


def write_template(path: str) -> None:
    tables = template_tables()
    if path.lower().endswith(".xlsx"):
        import openpyxl
        workbook = openpyxl.Workbook()
        first = True
        for title in SECTIONS:
            sheet = workbook.active if first else workbook.create_sheet()
            first = False
            sheet.title = title.capitalize()
            for row in tables[title]:
                sheet.append(row)
        help_sheet = workbook.create_sheet("Read me")
        for row in TEMPLATE_HELP:
            help_sheet.append(row)
        workbook.save(path)
        return
    with open(path, "w", newline="", encoding="utf-8-sig") as file:
        writer = csv.writer(file)
        for title in SECTIONS:
            writer.writerow([title.capitalize()])
            writer.writerows(tables[title])
            writer.writerow([])


# ---- finding the departments ----

def match_zones(brief: Brief, zones: list[dict], mode: str) -> tuple[dict[int, list[dict]], list[str]]:
    """ The zones of each department of the brief. A zone's category, property value, name or number is compared
    with the department's Match text (case and extra spaces ignored); with a prefix, the longest match wins. """
    found: dict[int, list[dict]] = {i: [] for i in range(len(brief.departments))}
    notes = []
    keys = [key_of(m) for m in brief.match]
    if mode in ("category", "property"):
        owner: dict[str, int] = {}
        for i, k in enumerate(keys):
            if k in owner:
                notes.append(f"{brief.departments[i]} has the same match as {brief.departments[owner[k]]}; "
                             "its zones go to the first")
            else:
                owner[k] = i
        for zone in zones:
            i = owner.get(key_of(zone.get(mode)))
            if i is not None:
                found[i].append(zone)
        return found, notes
    field = "name" if mode == "name" else "number"
    order = sorted(range(len(keys)), key=lambda i: -len(keys[i]))
    for zone in zones:
        text = key_of(zone.get(field))
        i = next((i for i in order if keys[i] and text.startswith(keys[i])), None)
        if i is not None:
            found[i].append(zone)
    return found, notes


# ---- geometry ----

def _xy(point: dict) -> tuple[float, float]:
    return float(point["x"]), float(point["y"])


def arc_step(radius: float) -> float:
    """ The angle between the points along an arc, for straight pieces at most CURVE_ERROR away from it. """
    return min(math.pi / 6.0, 2.0 * math.acos(1.0 - min(CURVE_ERROR / max(radius, EPSILON), 1.0)))


def arc_between(a, b, angle: float) -> list[tuple[float, float]]:
    """ Points along the arc from a to b (angle in radians, counterclockwise when positive), without a and b. """
    if abs(angle) < EPSILON or math.dist(a, b) < EPSILON:
        return []
    h = 0.5 / math.tan(angle / 2.0)
    cx, cy = (a[0] + b[0]) / 2.0 - (b[1] - a[1]) * h, (a[1] + b[1]) / 2.0 + (b[0] - a[0]) * h
    dx, dy = a[0] - cx, a[1] - cy
    steps = math.ceil(abs(angle) / arc_step(math.hypot(dx, dy)))
    turns = [angle * i / steps for i in range(1, steps)]
    return [(cx + dx * math.cos(t) - dy * math.sin(t), cy + dx * math.sin(t) + dy * math.cos(t)) for t in turns]


def read_ring(coordinates, arcs=()) -> list[tuple[float, float]]:
    """ The corners of an outline, with points along its curved edges. """
    corners = [_xy(p) for p in coordinates or []]
    angles = {int(arc["begIndex"]): float(arc["arcAngle"]) for arc in arcs or []}
    points = []
    for i, p in enumerate(corners):
        points.append(p)
        if i in angles:
            points += arc_between(p, corners[(i + 1) % len(corners)], angles[i])
    if len(points) > 1 and math.dist(points[0], points[-1]) < EPSILON:
        points.pop()
    return points


def polygons_of(geometry) -> list[Polygon]:
    """ The polygons of a Polygon, MultiPolygon or GeometryCollection. """
    if geometry is None or geometry.is_empty:
        return []
    if isinstance(geometry, Polygon):
        return [geometry]
    if isinstance(geometry, (MultiPolygon, GeometryCollection)):
        return [p for g in geometry.geoms for p in polygons_of(g)]
    return []


def make_polygon(outline, holes=()):
    """ A valid polygon from rings of points; None when nothing of it is left. """
    if len(outline) < 3:
        return None
    try:
        polygon = Polygon(outline, [h for h in holes if len(h) > 2])
        if not polygon.is_valid:
            polygon = shapely.make_valid(polygon)
    except (ValueError, shapely.errors.GEOSException):
        return None
    parts = [p for p in polygons_of(polygon) if p.area > EPSILON]
    if not parts:
        return None
    return parts[0] if len(parts) == 1 else unary_union(parts)


def element_polygons(detail: dict):
    """ The union of the floor plan cut fill polygons of an element, or None. """
    parts = [make_polygon(read_ring(item.get("coordinates"))) for item in detail.get("floorPlanPolygons") or []]
    parts = [p for p in parts if p is not None]
    return unary_union(parts) if parts else None


def column_body(detail: dict):
    """ The floor plan cut fill of a column, or None. Archicad gives a round one by its four outermost points only. """
    body = element_polygons(detail)
    d = detail.get("details") or {}
    if body is None or not d.get("circleBased") or d.get("isSlanted"):
        return body
    x0, y0, x1, y1 = body.bounds
    if abs((x1 - x0) - (y1 - y0)) > 1e-3:
        return body
    radius = (x1 - x0) / 2.0
    return shapely.Point((x0 + x1) / 2.0, (y0 + y1) / 2.0).buffer(
        radius, quad_segs=math.ceil(math.pi / 2.0 / arc_step(radius)))


def without_slits(free):
    """ The open floor without the ways through it that are narrower than CLOSED_GAP: walls that meet end to end or
    at a corner leave gaps of a rounding error, through which a line would pass. Zones that meet stay joined. The
    corners of rooms are cut by a few millimetres, so that parts meeting in one point are apart. """
    half = CLOSED_GAP / 2.0
    grown = free.buffer(VISIBILITY_TOLERANCE, join_style="mitre")
    return grown.buffer(-VISIBILITY_TOLERANCE - half, join_style="mitre").buffer(half, join_style="bevel")


class Wall:
    """ A wall: its reference line (begCoordinate to endCoordinate) as the t axis, its left normal as the s axis, and
    its body, the floor plan cut fill, or a rectangle around the reference line when Archicad gives none. """

    def __init__(self, detail: dict):
        d = detail.get("details") or {}
        self.guid = detail["elementId"]["guid"]
        self.beg = _xy(d["begCoordinate"])
        end = _xy(d["endCoordinate"])
        self.length = math.dist(self.beg, end)
        self.u = ((end[0] - self.beg[0]) / self.length, (end[1] - self.beg[1]) / self.length) \
            if self.length > EPSILON else (1.0, 0.0)
        self.n = (-self.u[1], self.u[0])
        self.curved = abs(float(d.get("arcAngle") or 0.0)) > EPSILON
        begin, finish = float(d.get("begThickness") or 0.0), float(d.get("endThickness") or 0.0)
        begin, finish = begin or finish or 0.3, finish or begin or 0.3
        if self.curved and self.length > EPSILON:
            self.body = self._arc_body(end, float(d["arcAngle"]), self._sides(d, max(begin, finish)), detail)
        else:
            self.body = element_polygons(detail)
        if self.body is None and self.length > EPSILON:
            (low, high), (end_low, end_high) = self._sides(d, begin), self._sides(d, finish)
            self.body = Polygon([self.world(0.0, low), self.world(self.length, end_low),
                                 self.world(self.length, end_high), self.world(0.0, high)])
        local = [self.local(p) for poly in polygons_of(self.body) for p in poly.exterior.coords]
        self.s_range = (min(p[1] for p in local), max(p[1] for p in local)) if local else (-0.15, 0.15)

    @staticmethod
    def _sides(d: dict, thickness: float) -> tuple[float, float]:
        """ Where the two faces of the wall lie on the s axis. """
        location = d.get("referenceLineLocation")
        if location in ("Center", "CoreCenter"):
            return -thickness / 2.0, thickness / 2.0
        if "flipped" not in d:
            return -thickness, thickness
        offset = float(d.get("offset") or 0.0)
        low, high = (-offset, thickness - offset) if location in ("Outside", "CoreOutside") \
            else (offset - thickness, offset)
        return (low, high) if d["flipped"] else (-high, -low)

    def _arc_body(self, end, angle: float, sides: tuple[float, float], detail: dict) -> Polygon:
        """ The body of a curved wall, a sector of a ring. Of the cut fill Archicad gives only the corners of the
        pieces between its doors and windows, not the curves: the corners give the radii and the ends. """
        h = 0.5 / math.tan(angle / 2.0)
        cx, cy = (self.beg[0] + end[0]) / 2.0 - (end[1] - self.beg[1]) * h, \
            (self.beg[1] + end[1]) / 2.0 + (end[0] - self.beg[0]) * h
        radius = math.dist((cx, cy), self.beg)
        middle = math.atan2(self.beg[1] - cy, self.beg[0] - cx) + angle / 2.0
        corners = [_xy(p) for item in detail.get("floorPlanPolygons") or [] for p in item.get("coordinates") or []]
        if corners:
            radii = [math.dist((cx, cy), p) for p in corners]
            turns = [(math.atan2(p[1] - cy, p[0] - cx) - middle + math.pi) % (2.0 * math.pi) - math.pi
                     for p in corners]
        else:
            radii = [radius - math.copysign(s, angle * s) for s in sides]
            turns = [-abs(angle) / 2.0, abs(angle) / 2.0]
        inner, outer, first, last = max(min(radii), 0.0), max(radii), min(turns), max(turns)
        self.arc = (cx, cy, radius, angle, inner, outer)
        steps = max(1, math.ceil((last - first) / arc_step(outer)))
        rays = [middle + first + (last - first) * i / steps for i in range(steps + 1)]
        return make_polygon([(cx + outer * math.cos(t), cy + outer * math.sin(t)) for t in rays]
                            + [(cx + inner * math.cos(t), cy + inner * math.sin(t)) for t in reversed(rays)])

    def across(self, center: float, distance: float) -> list[tuple[float, float]]:
        """ The points this far past the two faces of a curved wall, at a place along its reference line. """
        cx, cy, radius, angle, inner, outer = self.arc
        t = math.atan2(self.beg[1] - cy, self.beg[0] - cx) + math.copysign(center / radius, angle)
        return [(cx + r * math.cos(t), cy + r * math.sin(t)) for r in (max(inner - distance, 0.0), outer + distance)]

    def close(self, center: float, width: float) -> None:
        """ Closes the wall at a window (or a door that is no way through): its cut fill stops at both sides. """
        if self.curved or self.body is None:
            return
        pieces = [[self.local(p)[0] for p in part.exterior.coords] for part in polygons_of(self.body)]
        if any(min(ts) < center < max(ts) for ts in pieces):
            return
        low = max([max(ts) for ts in pieces if max(ts) <= center], default=center - width / 2.0)
        high = min([min(ts) for ts in pieces if min(ts) >= center], default=center + width / 2.0)
        s_low, s_high = self.s_range
        gap = Polygon([self.world(low, s_low), self.world(high, s_low), self.world(high, s_high),
                       self.world(low, s_high)])
        self.body = unary_union([self.body, gap])

    def local(self, p) -> tuple[float, float]:
        dx, dy = p[0] - self.beg[0], p[1] - self.beg[1]
        return dx * self.u[0] + dy * self.u[1], dx * self.n[0] + dy * self.n[1]

    def world(self, t: float, s: float) -> tuple[float, float]:
        return (self.beg[0] + self.u[0] * t + self.n[0] * s, self.beg[1] + self.u[1] * t + self.n[1] * s)

    def opening(self, center: float, width: float):
        """ The opening of a door in this wall: its width along the wall, across the wall's body and a little past
        both faces. """
        if width <= EPSILON or self.curved:
            return None
        low, high = center - width / 2.0, center + width / 2.0
        s_low, s_high = self.s_range[0] - OPENING_OVERLAP, self.s_range[1] + OPENING_OVERLAP
        return Polygon([self.world(low, s_low), self.world(high, s_low), self.world(high, s_high),
                        self.world(low, s_high)])


def reflex_vertices(free) -> list[tuple[float, float]]:
    """ The corners of the walkable floor where it turns inwards (a wall corner seen from the room): the only places
    a shortest route bends. """
    result = []
    for polygon in polygons_of(free):
        polygon = orient(polygon, 1.0)
        for ring in [polygon.exterior] + list(polygon.interiors):
            points = list(ring.coords)[:-1]
            count = len(points)
            if count < 3:
                continue
            for i in range(count):
                a, b, c = points[i - 1], points[i], points[(i + 1) % count]
                cross = (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0])
                if cross < -EPSILON:
                    result.append(b)
    return result


def inner_point(region):
    """ The centre of the largest part of a region, or a point surely inside it when the centre is not. """
    parts = polygons_of(region)
    if not parts:
        return None
    part = max(parts, key=lambda p: p.area)
    centre = part.centroid
    if not part.covers(centre):
        centre = part.representative_point()
    return (centre.x, centre.y)


class Story:
    """ The walkable floor of one story and the doors on it, with the zones on each side of every door. """

    def __init__(self, floor: int, zones: list[dict], walls: dict[str, Wall], solids: list, doors: list[dict]):
        self.floor = floor
        self.zones = zones
        self.notes: list[str] = []
        self.doors: list[dict] = []
        self.relations: list[tuple[str, str, str]] = []
        openings = []
        skipped = 0
        for door in doors:
            self.relations += [(a, b, door["label"]) for a, b in door.get("relations") or []]
            wall = walls.get(door.get("wall"))
            opening = wall.opening(door["center"], door["width"]) if wall is not None else None
            if opening is None:
                skipped += 1
                if wall is not None and wall.curved:
                    sides = self._zone_at(wall.across(door["center"], SIDE_PROBE))
                    if None not in sides:
                        self.relations.append((sides[0]["guid"], sides[1]["guid"], door["label"]))
                continue
            s_low, s_high = wall.s_range
            c = door["center"]
            self.doors.append({
                **door, "opening": opening,
                # the middle of the opening on each face of the wall, and a point a little past it
                "low": wall.world(c, s_low), "high": wall.world(c, s_high),
                "lowProbe": wall.world(c, s_low - SIDE_PROBE), "highProbe": wall.world(c, s_high + SIDE_PROBE),
            })
            openings.append(opening)
        if skipped:
            self.notes.append(f"{skipped} door(s) not in a straight wall are not walked through")
        door_space = unary_union(openings) if openings else Polygon()
        self.obstacles = unary_union(solids).difference(door_space) if solids else Polygon()
        walkable = unary_union([z["polygon"] for z in zones] + [door_space])
        free = walkable.difference(self.obstacles) if not self.obstacles.is_empty else walkable
        self.free = unary_union([p for p in polygons_of(without_slits(free)) if p.area > MIN_AREA])
        self._find_sides()

    def _zone_at(self, points: list[tuple[float, float]]) -> list[dict | None]:
        result: list[dict | None] = [None] * len(points)
        if not points:
            return result
        xs = np.array([p[0] for p in points])
        ys = np.array([p[1] for p in points])
        for zone in self.zones:
            inside = shapely.contains_xy(zone["polygon"], xs, ys)
            for k in np.nonzero(inside)[0]:
                if result[k] is None:
                    result[k] = zone
        return result

    def _find_sides(self) -> None:
        lows = self._zone_at([d["lowProbe"] for d in self.doors])
        highs = self._zone_at([d["highProbe"] for d in self.doors])
        for door, low, high in zip(self.doors, lows, highs):
            door["lowZone"], door["highZone"] = low, high

    def open_edges(self) -> list[tuple[dict, dict]]:
        """ The pairs of zones that meet along an edge of at least OPEN_EDGE that no wall, column or curtain wall
        covers. """
        if len(self.zones) < 2:
            return []
        polygons = [z["polygon"] for z in self.zones]
        tree = shapely.STRtree(polygons)
        pairs = tree.query(polygons, predicate="dwithin", distance=MEET_DISTANCE)
        # the door openings are left out: a door joins the zones by itself
        blocked = unary_union([self.obstacles] + [d["opening"] for d in self.doors]).buffer(0.02)
        result = []
        for a, b in zip(*pairs):
            if a >= b:
                continue
            shared = polygons[a].boundary.intersection(polygons[b].buffer(MEET_DISTANCE))
            shared = shared.difference(blocked)
            if shared.length >= OPEN_EDGE:
                result.append((self.zones[a], self.zones[b]))
        return result


class Network:
    """ The walking network of the building: per story a visibility graph over the corners of the walkable floor and
    the points that matter (door faces, department centres, stair and lift zones), joined between stories by the
    stair and lift zones. Edges carry their length (m), time (s) and story changes. """

    def __init__(self, speed: float, story_time: float, progress=None):
        self.graph = nx.Graph()
        self.speed = speed
        self.story_time = story_time
        self.progress = progress or (lambda text: None)

    def add_story(self, story: Story, points: list[tuple[float, float]]) -> list:
        """ Adds the story's visibility graph; returns the node of each given point (None when it is not on the
        walkable floor). """
        parts = polygons_of(story.free)
        if not parts:
            return [None] * len(points)
        coordinates: list[tuple[float, float]] = []
        index: dict[tuple[float, float], int] = {}

        def node_of(p) -> int:
            k = (round(p[0], 6), round(p[1], 6))
            if k not in index:
                index[k] = len(coordinates)
                coordinates.append((float(p[0]), float(p[1])))
            return index[k]

        for p in reflex_vertices(story.free):
            node_of(p)
        wanted = [node_of(p) for p in points]
        xy = np.array(coordinates, dtype=float).reshape(-1, 2)
        part_of = np.full(len(xy), -1, dtype=int)
        geometries = shapely.points(xy)
        for k, part in enumerate(parts):
            inside = shapely.covers(part.buffer(2 * VISIBILITY_TOLERANCE), geometries) & (part_of < 0)
            part_of[inside] = k
        check = story.free.buffer(VISIBILITY_TOLERANCE, join_style="mitre", mitre_limit=2.0)
        shapely.prepare(check)
        floor = story.floor
        for i in np.nonzero(part_of >= 0)[0]:
            self.graph.add_node((floor, int(i)), xy=tuple(xy[i]))
        last = time.monotonic()
        count = len(xy)
        for i in range(count - 1):
            if part_of[i] < 0:
                continue
            if time.monotonic() - last > 0.5:
                self.progress(f"Building the walking network of story {floor}... {i} / {count} corners")
                last = time.monotonic()
            js = np.arange(i + 1, count)
            js = js[part_of[js] == part_of[i]]
            if not len(js):
                continue
            lengths = np.hypot(*(xy[js] - xy[i]).T)
            keep = lengths > EPSILON
            js, lengths = js[keep], lengths[keep]
            if not len(js):
                continue
            starts = np.broadcast_to(xy[i], (len(js), 2))
            lines = shapely.linestrings(np.stack([starts, xy[js]], axis=1))
            visible = shapely.covers(check, lines)
            for j, length in zip(js[visible], lengths[visible]):
                self.graph.add_edge((floor, int(i)), (floor, int(j)), length=float(length),
                                    time=float(length) / self.speed, stories=0)
        return [(floor, n) if part_of[n] >= 0 else None for n in wanted]

    def join(self, a, b) -> None:
        """ Joins two nodes of neighbouring stories (a stair or lift). """
        if a is not None and b is not None:
            self.graph.add_edge(a, b, length=0.0, time=self.story_time, stories=1)

    def path_totals(self, path: list) -> tuple[float, float, int]:
        length = sum(self.graph[u][v]["length"] for u, v in zip(path, path[1:]))
        seconds = sum(self.graph[u][v]["time"] for u, v in zip(path, path[1:]))
        stories = sum(self.graph[u][v]["stories"] for u, v in zip(path, path[1:]))
        return length, seconds, stories

    def distances(self, starts: list[list], targets: list[list]):
        """ The length (m), time (s) and story changes of the quickest route from the starts of each department to
        the nearest target of every other; inf when there is none. """
        n = len(starts)
        length = np.full((n, n), math.inf)
        seconds = np.full((n, n), math.inf)
        stories = np.zeros((n, n), dtype=int)
        for a in range(n):
            sources = {s for s in starts[a] if s is not None and s in self.graph}
            if not sources:
                continue
            self.progress(f"Measuring the walking distances... {a + 1} / {n} departments")
            reached, paths = nx.multi_source_dijkstra(self.graph, sources, weight="time")
            for b in range(n):
                if a == b:
                    length[a, b] = seconds[a, b] = 0.0
                    continue
                ends = [t for t in targets[b] if t is not None and t in reached]
                if not ends:
                    continue
                best = min(ends, key=lambda t: reached[t])
                length[a, b], seconds[a, b], stories[a, b] = self.path_totals(paths[best])
        return length, seconds, stories


def symmetric(matrix: np.ndarray) -> np.ndarray:
    """ The mean of the two directions where both have a route, the one that has where only one does. """
    both = np.isfinite(matrix) & np.isfinite(matrix.T)
    result = np.where(both, (matrix + matrix.T) / 2.0, np.minimum(matrix, matrix.T))
    return result


def walk_departments(stories: dict[int, Story], members: dict[int, list[dict]], story_order: list[int],
                     vertical_texts: list[str], speed: float, story_time: float, measure: str, progress=None) -> dict:
    """ Touching, entrances and walking distances of the departments.

    members: the zones of each department (each zone with guid, floor, polygon). Returns touching pairs (with the
    doors or open edges that join them), each department's entrances and centre, and the distance, time and story
    change matrices. """
    dept_of = {z["guid"]: i for i, zones in members.items() for z in zones}
    n = len(members)
    touching: dict[tuple[int, int], set[str]] = {}
    entrances: dict[int, list[tuple[int, tuple[float, float]]]] = {i: [] for i in range(n)}

    def touch(a, b, via: str) -> None:
        if a is not None and b is not None and a != b:
            touching.setdefault((min(a, b), max(a, b)), set()).add(via)

    for floor, story in stories.items():
        for door in story.doors:
            low = dept_of.get((door["lowZone"] or {}).get("guid"))
            high = dept_of.get((door["highZone"] or {}).get("guid"))
            # a door to where there is no zone (outside) is no way to another department
            if low == high or door["lowZone"] is None or door["highZone"] is None:
                continue
            # the department on one side leaves it through the face on the other side
            if low is not None:
                entrances[low].append((floor, door["high"]))
            if high is not None:
                entrances[high].append((floor, door["low"]))
            touch(low, high, f"door {door['label']}")
        for guid_a, guid_b, label in story.relations:
            touch(dept_of.get(guid_a), dept_of.get(guid_b), f"door {label}")

    network = Network(speed, story_time, progress)
    centres: dict[int, tuple[int, tuple[float, float]] | None] = {}
    for i, zones in members.items():
        best = None
        for zone in zones:
            story = stories.get(zone["floor"])
            if story is None:
                continue
            region = zone["polygon"].intersection(story.free)
            if region.is_empty:
                continue
            if best is None or region.area > best[1].area:
                best = (zone["floor"], region)
        centres[i] = (best[0], inner_point(best[1])) if best else None

    vertical: dict[int, list[tuple[dict, tuple[float, float]]]] = {}
    for floor, story in stories.items():
        for zone in story.zones:
            name = key_of(zone.get("name"))
            if vertical_texts and any(t in name for t in vertical_texts):
                point = inner_point(zone["polygon"].intersection(story.free))
                if point is not None:
                    vertical.setdefault(floor, []).append((zone, point))

    nodes_of: dict[tuple[int, tuple[float, float]], object] = {}
    for floor, story in stories.items():
        points = [p for i in range(n) for f, p in entrances[i] if f == floor]
        points += [c[1] for c in centres.values() if c and c[0] == floor]
        points += [p for _zone, p in vertical.get(floor, [])]
        nodes = network.add_story(story, points)
        for point, node in zip(points, nodes):
            nodes_of[(floor, point)] = node

    shafts = 0
    for lower, upper in zip(story_order, story_order[1:]):
        # (a story that is not measured leaves its place empty: a stair is only followed story by story)
        for zone_a, point_a in vertical.get(lower, []):
            for zone_b, point_b in vertical.get(upper, []):
                overlap = zone_a["polygon"].intersection(zone_b["polygon"]).area
                if overlap >= min(SHAFT_OVERLAP, 0.5 * min(zone_a["polygon"].area, zone_b["polygon"].area)):
                    network.join(nodes_of.get((lower, point_a)), nodes_of.get((upper, point_b)))
                    shafts += 1

    door_nodes = [[nodes_of.get((f, p)) for f, p in entrances[i]] for i in range(n)]
    centre_nodes = [[nodes_of.get(centres[i])] if centres[i] else [] for i in range(n)]
    door_nodes = [[x for x in nodes if x is not None] for nodes in door_nodes]
    centre_nodes = [[x for x in nodes if x is not None] for nodes in centre_nodes]
    targets = [door_nodes[i] or centre_nodes[i] for i in range(n)]
    starts = targets if measure == "doors" else [centre_nodes[i] or door_nodes[i] for i in range(n)]
    length, seconds, story_changes = network.distances(starts, targets)
    if measure != "doors":
        length, seconds = symmetric(length), symmetric(seconds)
    story_changes = np.maximum(story_changes, story_changes.T)
    return {"touching": touching, "entrances": entrances, "doorNodes": door_nodes, "centres": centres,
            "length": length, "seconds": seconds, "stories": story_changes, "shafts": shafts,
            "verticalZones": sum(len(v) for v in vertical.values()), "nodes": network.graph.number_of_nodes()}


# ---- better arrangements ----

def travel_cost(flows: np.ndarray, distance: np.ndarray, perm) -> float:
    """ The sum of trips x distance when department i is at place perm[i]. """
    perm = np.asarray(perm)
    return float(np.sum(flows * distance[np.ix_(perm, perm)]))


def area_allowed(areas, tolerance: float) -> np.ndarray:
    """ allowed[i, k]: department i may take the place of department k, as their areas differ by at most the
    tolerance (a share of the larger area). """
    areas = np.asarray(areas, dtype=float)
    larger = np.maximum.outer(areas, areas)
    allowed = np.abs(np.subtract.outer(areas, areas)) <= tolerance * larger + EPSILON
    np.fill_diagonal(allowed, True)
    return allowed


def exhaustive_arrangement(flows, distance, allowed) -> tuple[np.ndarray, float]:
    """ The best of every arrangement the areas allow. """
    n = len(flows)
    best, best_cost = np.arange(n), travel_cost(flows, distance, np.arange(n))
    perm = [-1] * n
    used = [False] * n

    def place(i: int) -> None:
        nonlocal best, best_cost
        if i == n:
            cost = travel_cost(flows, distance, perm)
            if cost < best_cost - 1e-9:
                best, best_cost = np.array(perm), cost
            return
        for k in range(n):
            if not used[k] and allowed[i, k]:
                used[k] = True
                perm[i] = k
                place(i + 1)
                used[k] = False
        perm[i] = -1

    place(0)
    return best, best_cost


def two_opt(flows, distance, allowed, perm) -> tuple[np.ndarray, float]:
    """ Swaps two departments' places while that lowers the cost, only where both areas allow it. """
    perm = np.array(perm)
    cost = travel_cost(flows, distance, perm)
    n = len(perm)
    improved = True
    while improved:
        improved = False
        for i in range(n):
            for j in range(i + 1, n):
                if not (allowed[i, perm[j]] and allowed[j, perm[i]]):
                    continue
                trial = perm.copy()
                trial[i], trial[j] = trial[j], trial[i]
                trial_cost = travel_cost(flows, distance, trial)
                if trial_cost < cost - 1e-9:
                    perm, cost, improved = trial, trial_cost, True
    return perm, cost


def heuristic_arrangement(flows, distance, allowed, seed: int = 0, restarts: int = 8) -> tuple[np.ndarray, float]:
    """ scipy's quadratic_assignment (FAQ and 2-opt) and a 2-opt search that keeps to the areas, from several
    starts; the best feasible arrangement found. """
    from scipy.optimize import quadratic_assignment
    n = len(flows)
    rng = np.random.default_rng(seed)
    starts = [np.arange(n)]
    fixed = [i for i in range(n) if allowed[i].sum() == 1]
    partial = np.array([[i, i] for i in fixed], dtype=int).reshape(-1, 2)
    for k in range(restarts):
        for method, options in (("faq", {"P0": "randomized" if k else "barycenter"}), ("2opt", {})):
            options = {**options, "rng": int(rng.integers(1 << 30))}
            if len(partial):
                options["partial_match"] = partial
            try:
                found = quadratic_assignment(flows, distance, method=method, options=options)
            except (ValueError, TypeError) as e:
                print(f"quadratic_assignment ({method}) failed: {e}")
                continue
            col = np.asarray(found.col_ind)
            if all(allowed[i, col[i]] for i in range(n)):
                starts.append(col)
    for _ in range(restarts):
        perm = np.arange(n)
        for _swap in range(3 * n):
            i, j = rng.integers(n, size=2)
            if i != j and allowed[i, perm[j]] and allowed[j, perm[i]]:
                perm[i], perm[j] = perm[j], perm[i]
        starts.append(perm)
    best, best_cost = None, math.inf
    for start in starts:
        perm, cost = two_opt(flows, distance, allowed, start)
        if cost < best_cost - 1e-9:
            best, best_cost = perm, cost
    return best, best_cost


def best_arrangement(flows, distance, allowed, exhaustive_limit: int = EXHAUSTIVE_LIMIT, seed: int = 0):
    """ (perm, cost, how): every arrangement tried up to exhaustive_limit departments, else the heuristic. """
    if len(flows) <= exhaustive_limit:
        perm, cost = exhaustive_arrangement(flows, distance, allowed)
        return perm, cost, "every arrangement tried"
    perm, cost = heuristic_arrangement(flows, distance, allowed, seed)
    return perm, cost, "quadratic assignment (FAQ, 2-opt) and a 2-opt search"


# ---- drawing ----

def pair_colour(status: str) -> tuple[str, str, str]:
    """ (colour, line style, legend text) of a line of the adjacency diagram. """
    return {
        MET: ("#2e7d32", "-", "Required or desirable, touching"),
        BROKEN: ("#c62828", "-", "Broken: required apart, or avoid touching"),
        NOT_MET: ("#ef8f00", "--", "Desirable, apart"),
        KEPT_APART: ("#7a7a7a", ":", "Avoid, kept apart"),
        "": ("#9e9e9e", "-", "Flow only"),
    }[status]


def draw_diagram(path: str, names: list[str], positions: dict[int, tuple[float, float]], areas: dict[int, float],
                 pairs: list[dict], title: str) -> None:
    from matplotlib.figure import Figure
    from matplotlib.lines import Line2D
    figure = Figure(figsize=(11, 8.5), dpi=150)
    axes = figure.add_subplot()
    biggest_flow = max([p["trips"] for p in pairs] + [1.0])
    used = set()
    for pair in pairs:
        i, j = pair["i"], pair["j"]
        if i not in positions or j not in positions:
            continue
        colour, style, _label = pair_colour(pair["status"])
        used.add(pair["status"])
        width = 1.0 + 7.0 * pair["trips"] / biggest_flow
        (x0, y0), (x1, y1) = positions[i], positions[j]
        axes.plot([x0, x1], [y0, y1], color=colour, linestyle=style, linewidth=width, alpha=0.85, zorder=1,
                  solid_capstyle="round")
    biggest_area = max(list(areas.values()) + [1.0])
    for i, (x, y) in positions.items():
        size = 250.0 + 2750.0 * areas.get(i, 0.0) / biggest_area
        axes.scatter([x], [y], s=size, color="#dbe9f6", edgecolor="#28292c", linewidth=1.0, zorder=2)
        axes.annotate(names[i], (x, y), ha="center", va="center", fontsize=8, zorder=3)
    handles = [Line2D([0], [0], color=pair_colour(s)[0], linestyle=pair_colour(s)[1], linewidth=2,
                      label=pair_colour(s)[2]) for s in (MET, BROKEN, NOT_MET, KEPT_APART, "") if s in used]
    if handles:
        axes.legend(handles=handles, loc="upper left", bbox_to_anchor=(1.01, 1.0), fontsize=8, frameon=False)
    axes.set_title(title, fontsize=10)
    axes.text(0.0, -0.06, "Circles: departments, sized by area. Lines: thicker for more trips a day. "
                          "A planning aid, not a design.", transform=axes.transAxes, fontsize=7, color="#555555")
    axes.set_aspect("equal", adjustable="datalim")
    axes.margins(0.12)
    axes.axis("off")
    figure.tight_layout()
    figure.savefig(path)


def draw_heat_map(path: str, names: list[str], matrix: np.ndarray, unit_label: str, title: str) -> None:
    from matplotlib.figure import Figure
    n = len(names)
    size = max(6.0, min(18.0, 2.5 + 0.45 * n))
    figure = Figure(figsize=(size + 1.5, size), dpi=150)
    axes = figure.add_subplot()
    shown = np.where(np.isfinite(matrix), matrix, np.nan)
    image = axes.imshow(shown, cmap="viridis")
    axes.set_xticks(range(n), labels=names, rotation=60, ha="right", fontsize=7)
    axes.set_yticks(range(n), labels=names, fontsize=7)
    if n <= 20:
        top = np.nanmax(shown) if np.isfinite(shown).any() else 1.0
        for i in range(n):
            for j in range(n):
                value = shown[i, j]
                text = "-" if np.isnan(value) else f"{value:.0f}"
                light = np.isnan(value) or value < 0.6 * top
                axes.text(j, i, text, ha="center", va="center", fontsize=6, color="white" if light else "black")
    figure.colorbar(image, ax=axes, label=unit_label, shrink=0.8)
    axes.set_title(title, fontsize=10)
    figure.tight_layout()
    figure.savefig(path)


# ---- the window ----

if not SELF_TEST:
    import tkinter as tk
    from tkinter import filedialog, ttk


class DepartmentAdjacencyCheck:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Checks the plan against its brief: which departments must touch (or must not), how far the daily trips "
            "walk, and which swaps of departments would shorten them. Pick the brief, find the departments' zones, "
            "then press Check. A planning aid, not a design: it only reads the model and highlights zones.",
            min_width=1100, min_height=820)
        self.properties: dict[str, dict] = {}
        self.story_names: dict[int, str] = {}
        self.story_order: list[int] = []
        self.brief: Brief | None = None
        self.zones: list[dict] = []
        self.members: dict[int, list[dict]] = {}
        self.result: dict | None = None
        self.suggestion: dict | None = None
        self._build_body()
        self.window.add_button("Clear highlight", self.clear_highlight)
        self.window.add_button("Select in Archicad", self.select_rows)
        self.window.add_button("Export table...", self.export)
        self.window.add_button("Save heat map...", self.save_heat_map)
        self.window.add_button("Save diagram...", self.save_diagram)
        self.window.add_button("Suggest arrangement", self.suggest)
        self.window.add_button("Check", self.check, primary=True)

    # ---- window ----

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(3, weight=1)

        brief = ttk.LabelFrame(body, text="Brief", padding=(10, 6))
        brief.grid(row=0, column=0, sticky="ew")
        brief.columnconfigure(1, weight=1)
        ttk.Label(brief, text="File (.xlsx or .csv):").grid(row=0, column=0, sticky="w")
        self.brief_path = tk.StringVar()
        ttk.Entry(brief, textvariable=self.brief_path).grid(row=0, column=1, sticky="ew", padx=(6, 0))
        ttk.Button(brief, text="Browse...", command=self.window.guarded(self.browse)).grid(row=0, column=2, padx=(6, 0))
        ttk.Button(brief, text="Write a template...", command=self.window.guarded(self.template)).grid(
            row=0, column=3, padx=(6, 0))
        self.brief_summary = ttk.Label(brief, text="Pick the brief, or write a template to fill in.",
                                       style="Muted.TLabel")
        self.brief_summary.grid(row=1, column=0, columnspan=4, sticky="w", pady=(4, 0))

        find = ttk.LabelFrame(body, text="Departments in the model", padding=(10, 6))
        find.grid(row=1, column=0, sticky="ew", pady=(8, 0))
        ttk.Label(find, text="Find the zones by:").grid(row=0, column=0, sticky="w")
        self.match_mode = tk.StringVar(value=MATCH_MODES["category"])
        mode_box = ttk.Combobox(find, textvariable=self.match_mode, values=list(MATCH_MODES.values()),
                                state="readonly", width=24)
        mode_box.grid(row=0, column=1, sticky="w", padx=(6, 0))
        mode_box.bind("<<ComboboxSelected>>", lambda _e: self._mode_changed())
        ttk.Label(find, text="Property:").grid(row=0, column=2, sticky="w", padx=(16, 0))
        self.property = tk.StringVar()
        self.property_box = ttk.Combobox(find, textvariable=self.property, state="disabled", width=44)
        self.property_box.grid(row=0, column=3, sticky="w", padx=(6, 0))
        ttk.Button(find, text="Preview", command=self.window.guarded(self.preview)).grid(row=0, column=4,
                                                                                          padx=(16, 0))
        ttk.Label(find, text="Each department's Match text in the brief (its name when empty) is compared with the "
                             "zones' category, property value, or the start of their name or number.",
                  style="Muted.TLabel").grid(row=1, column=0, columnspan=5, sticky="w", pady=(4, 0))

        walking = ttk.LabelFrame(body, text="Walking", padding=(10, 6))
        walking.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        ttk.Label(walking, text="Measure from:").grid(row=0, column=0, sticky="w")
        self.measure = tk.StringVar(value=MEASURE_MODES["doors"])
        ttk.Combobox(walking, textvariable=self.measure, values=list(MEASURE_MODES.values()), state="readonly",
                     width=18).grid(row=0, column=1, sticky="w", padx=(6, 0))
        ttk.Label(walking, text="Units:").grid(row=0, column=2, sticky="w", padx=(16, 0))
        self.unit = tk.StringVar(value=UNITS["m"])
        unit_box = ttk.Combobox(walking, textvariable=self.unit, values=list(UNITS.values()), state="readonly",
                                width=12)
        unit_box.grid(row=0, column=3, sticky="w", padx=(6, 0))
        unit_box.bind("<<ComboboxSelected>>", lambda _e: self._show_all())
        ttk.Label(walking, text="Walking speed (m/s):").grid(row=0, column=4, sticky="w", padx=(16, 0))
        self.speed = tk.StringVar(value="1.2")
        ttk.Entry(walking, textvariable=self.speed, width=6).grid(row=0, column=5, sticky="w", padx=(6, 0))
        ttk.Label(walking, text="Time per story (s):").grid(row=0, column=6, sticky="w", padx=(16, 0))
        self.story_time = tk.StringVar(value="30")
        ttk.Entry(walking, textvariable=self.story_time, width=6).grid(row=0, column=7, sticky="w", padx=(6, 0))
        ttk.Label(walking, text="Stair and lift zones: names containing").grid(row=1, column=0, columnspan=2,
                                                                                sticky="w", pady=(6, 0))
        self.vertical_text = tk.StringVar(value="stair; lift; elevator")
        ttk.Entry(walking, textvariable=self.vertical_text, width=28).grid(row=1, column=2, columnspan=2, sticky="w",
                                                                         padx=(6, 0), pady=(6, 0))
        self.open_edges = tk.BooleanVar(value=True)
        ttk.Checkbutton(walking, text="Zones meeting with no wall between them touch", variable=self.open_edges).grid(
            row=1, column=4, columnspan=2, sticky="w", padx=(16, 0), pady=(6, 0))
        ttk.Label(walking, text="Swap areas within (%):").grid(row=1, column=6, sticky="w", padx=(16, 0), pady=(6, 0))
        self.tolerance = tk.StringVar(value="20")
        ttk.Entry(walking, textvariable=self.tolerance, width=6).grid(row=1, column=7, sticky="w", padx=(6, 0),
                                                                    pady=(6, 0))

        results = ttk.Frame(body, padding=(0, 8, 0, 0))
        results.grid(row=3, column=0, sticky="nsew")
        results.columnconfigure(0, weight=1)
        results.rowconfigure(1, weight=1)
        self.summary = ttk.Label(results, text="Pick the brief and press Preview or Check.", justify="left")
        self.summary.grid(row=0, column=0, sticky="w", pady=(0, 4))
        self.tabs = ttk.Notebook(results)
        self.tabs.grid(row=1, column=0, sticky="nsew")
        self.trees = {}
        for key, title, columns in (
                ("departments", "Departments", [("name", "Department", 170, "w"), ("match", "Match", 140, "w"),
                                                ("zones", "Zones", 60, "e"), ("area", "Area", 90, "e"),
                                                ("stories", "Stories", 130, "w"), ("doors", "Doors out", 70, "e"),
                                                ("list", "Zones found", 380, "w")]),
                ("adjacency", "Adjacencies", [("a", "Department", 170, "w"), ("b", "Department", 170, "w"),
                                              ("brief", "Brief", 90, "w"), ("touch", "Touching", 240, "w"),
                                              ("result", "Result", 160, "w")]),
                ("travel", "Travel", [("a", "Department", 160, "w"), ("b", "Department", 160, "w"),
                                      ("trips", "Trips/day", 80, "e"), ("distance", "Distance", 90, "e"),
                                      ("time", "Time", 80, "e"), ("stories", "Stories", 60, "e"),
                                      ("tripdist", "Trips x distance", 120, "e"), ("triptime", "Trips x time", 110, "e")]),
                ("suggestion", "Suggestion", [("name", "Department", 180, "w"), ("area", "Area", 90, "e"),
                                              ("now", "Change", 90, "w"), ("place", "Suggested place: the block of", 220, "w"),
                                              ("placearea", "Its area", 90, "e")])):
            frame = ttk.Frame(self.tabs, padding=(0, 4, 0, 0))
            frame.columnconfigure(0, weight=1)
            frame.rowconfigure(0, weight=1)
            tree = make_tree(frame, columns, height=12)
            tree.container.grid(row=0, column=0, sticky="nsew")
            for tag, colour in (("broken", "#c62828"), ("met", "#2e7d32"), ("open", "#a15c00"), ("muted", "#777777"),
                                ("moved", "#0060a0")):
                tree.tag_configure(tag, foreground=colour)
            tree.bind("<Double-1>", lambda _e: self.window.guarded(self.select_rows)())
            self.tabs.add(frame, text=title)
            self.trees[key] = tree

    def _mode(self) -> str:
        return next((k for k, label in MATCH_MODES.items() if label == self.match_mode.get()), "category")

    def _measure(self) -> str:
        return next((k for k, label in MEASURE_MODES.items() if label == self.measure.get()), "doors")

    def _unit(self) -> str:
        return next((k for k, label in UNITS.items() if label == self.unit.get()), "m")

    def _mode_changed(self) -> None:
        self.property_box.configure(state="readonly" if self._mode() == "property" else "disabled")

    def length_text(self, metres: float) -> str:
        if not math.isfinite(metres):
            return "no route"
        return f"{metres / FEET:.0f} ft" if self._unit() == "ft" else f"{metres:.1f} m"

    def area_text(self, m2: float) -> str:
        return f"{m2 / SQUARE_FEET:.0f} ft2" if self._unit() == "ft" else f"{m2:.1f} m2"

    @staticmethod
    def time_text(seconds: float) -> str:
        if not math.isfinite(seconds):
            return ""
        return f"{seconds / 60:.1f} min" if seconds >= 120 else f"{seconds:.0f} s"

    # ---- settings ----

    def _settings_data(self) -> dict:
        prop = self.properties.get(self.property.get())
        return {
            "brief": self.brief_path.get(), "matchMode": self._mode(),
            "property": prop["propertyId"]["guid"] if prop else "", "measure": self._measure(), "unit": self._unit(),
            "speed": self.speed.get(), "storyTime": self.story_time.get(), "vertical": self.vertical_text.get(),
            "openEdges": self.open_edges.get(), "tolerance": self.tolerance.get(),
        }

    def load_settings(self) -> None:
        try:
            with open(SETTINGS_FILE, encoding="utf-8") as file:
                data = json.load(file)
        except (OSError, ValueError):
            return
        if not isinstance(data, dict):
            return
        for key, var in (("brief", self.brief_path), ("speed", self.speed), ("storyTime", self.story_time),
                         ("vertical", self.vertical_text), ("tolerance", self.tolerance)):
            if isinstance(data.get(key), (str, int, float)):
                var.set(str(data[key]))
        if data.get("matchMode") in MATCH_MODES:
            self.match_mode.set(MATCH_MODES[data["matchMode"]])
        if data.get("measure") in MEASURE_MODES:
            self.measure.set(MEASURE_MODES[data["measure"]])
        if data.get("unit") in UNITS:
            self.unit.set(UNITS[data["unit"]])
        if "openEdges" in data:
            self.open_edges.set(bool(data["openEdges"]))
        for label, prop in self.properties.items():
            if prop["propertyId"]["guid"] == data.get("property"):
                self.property.set(label)
        self._mode_changed()

    def save_settings(self) -> None:
        try:
            SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
            with open(SETTINGS_FILE, "w", encoding="utf-8") as file:
                json.dump(self._settings_data(), file, indent=2, ensure_ascii=False)
        except OSError as e:
            print(f"Cannot save the settings to {SETTINGS_FILE}: {e}")

    # ---- start ----

    def load(self) -> None:
        with self.window.busy("Reading the stories and properties..."):
            stories = sorted(run_tapir("GetStories").get("stories", []), key=lambda s: s["index"])
            self.story_names = {s["index"]: s.get("name") or f"Story {s['index']}" for s in stories}
            self.story_order = [s["index"] for s in stories]
            try:
                properties = run_tapir("GetAllProperties").get("properties", [])
            except ArchicadError as e:
                print(f"Cannot read the properties: {e}")
                properties = []
            custom = sorted((p for p in properties if "propertyId" in p and p.get("propertyType") == "Custom"),
                            key=lambda p: (p.get("propertyGroupName", "").lower(), p.get("propertyName", "").lower()))
            self.properties = {}
            for prop in custom:
                label = f"{prop.get('propertyGroupName', '')} / {prop.get('propertyName', '')}"
                if label in self.properties:
                    label += f" ({prop['propertyId']['guid'][:8]})"
                self.properties[label] = prop
            self.property_box.configure(values=list(self.properties))
        self.load_settings()
        if self.brief_path.get() and Path(self.brief_path.get()).is_file():
            self._read_brief(quiet=True)
        self.window.set_status("Pick the brief, then press Preview to see the zones of each department, or Check.")

    # ---- the brief ----

    def browse(self) -> None:
        path = filedialog.askopenfilename(parent=self.window.root, title="Pick the brief",
                                          filetypes=[("Excel workbook or CSV", "*.xlsx *.csv"),
                                                     ("Excel workbook", "*.xlsx"), ("CSV", "*.csv")])
        if path:
            self.brief_path.set(path)
            self._read_brief()

    def template(self) -> None:
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Write a brief template",
                                            initialfile="Department brief.xlsx", defaultextension=".xlsx",
                                            filetypes=[("Excel workbook", "*.xlsx"), ("CSV", "*.csv")])
        if not path:
            return
        try:
            write_template(path)
        except OSError as e:
            self.window.set_status(f"Cannot write {path}: {e}", "error")
            return
        self.brief_path.set(path)
        self.save_settings()
        self.window.set_status(f"Wrote the template to {path}. Fill it in, save it, then press Preview.", "ok")

    def _read_brief(self, quiet: bool = False) -> bool:
        path = self.brief_path.get().strip()
        if not path:
            self.window.set_status("Pick the brief first (Browse...), or write a template.", "warning")
            return False
        try:
            brief = parse_brief(read_tables(path))
        except (OSError, ValueError, KeyError, csv.Error) as e:
            self.window.set_status(f"Cannot read the brief {path}: {e}", "error")
            return False
        except Exception as e:  # noqa: BLE001 - openpyxl raises its own errors for a file that is no workbook
            self.window.set_status(f"Cannot read the brief {path}: {type(e).__name__}: {e}", "error")
            return False
        if len(brief.departments) < 2:
            self.window.set_status("The brief names fewer than two departments: see Write a template... for the "
                                   "layout.", "warning")
            return False
        self.brief = brief
        counts = {code: sum(1 for c in brief.adjacency.values() if c == code) for code in (REQUIRED, DESIRABLE, AVOID)}
        text = (f"{len(brief.departments)} departments, {counts[REQUIRED]} required, {counts[DESIRABLE]} desirable "
                f"and {counts[AVOID]} avoid pair(s); "
                + (f"{int(brief.flows.sum())} trips a day." if brief.flows is not None else "no flows."))
        if brief.notes:
            text += " Note: " + "; ".join(brief.notes[:4]) + ("; ..." if len(brief.notes) > 4 else "") + "."
            for note in brief.notes:
                print(f"Brief: {note}")
        self.brief_summary.configure(text=text)
        if not quiet:
            self.save_settings()
        return True

    # ---- reading the model ----

    @staticmethod
    def _elements(element_type: str, fields: list[str]) -> list[dict]:
        """ The details of every element of the type, each with its elementId. """
        try:
            ids = run_tapir("GetElementsByType", {"elementType": element_type}).get("elements", [])
        except ArchicadError as e:
            print(f"Cannot read the {element_type} elements: {e}")
            return []
        details = get_details_of_elements(ids, list(dict.fromkeys(["type", "floorIndex"] + fields)))
        return [{**detail, "elementId": element["elementId"]} for element, detail in zip(ids, details)
                if "error" not in detail]

    def _read_zones(self) -> list[dict]:
        mode = self._mode()
        categories = {}
        if mode == "category":
            try:
                attributes = run_tapir("GetAttributesByType", {"attributeType": "ZoneCategory"}).get("attributes", [])
            except ArchicadError as e:
                raise ArchicadError(f"The zone categories cannot be read: {e}") from None
            categories = {a["attributeId"]["guid"].lower(): cell_text(a.get("name")) for a in attributes
                          if "attributeId" in a}
        zones = []
        for detail in self._elements("Zone", ["details"]):
            d = detail.get("details") or {}
            polygon = make_polygon(read_ring(d.get("polygonOutline"), d.get("polygonArcs")),
                                   [read_ring(h.get("polygonOutline"), h.get("polygonArcs"))
                                    for h in d.get("holes") or []])
            if polygon is None:
                continue
            zones.append({"elementId": detail["elementId"], "guid": detail["elementId"]["guid"].lower(),
                          "floor": int(detail.get("floorIndex", 0)), "polygon": polygon,
                          "name": cell_text(d.get("name")), "number": cell_text(d.get("numberStr")),
                          "category": categories.get(((d.get("categoryAttributeId") or {}).get("guid") or "").lower(),
                                                     "")})
        if mode == "property":
            prop = self.properties.get(self.property.get())
            if prop is None:
                raise ArchicadError("Pick the property whose value names the department.")
            for chunk in batched(zones):
                answer = run_tapir("GetPropertyValuesOfElements", {
                    "elements": [{"elementId": z["elementId"]} for z in chunk],
                    "properties": [{"propertyId": prop["propertyId"]}]}).get("propertyValuesForElements", [])
                for zone, entry in zip(chunk, answer):
                    items = (entry.get("propertyValues") or []) if "error" not in entry else []
                    item = items[0] if items else {}
                    zone["property"] = cell_text((item.get("propertyValue") or {}).get("value"))
        return zones

    def preview(self) -> bool:
        if not self._read_brief():
            return False
        self.save_settings()
        with self.window.busy("Reading the zones..."):
            self.zones = self._read_zones()
            self.members, notes = match_zones(self.brief, self.zones, self._mode())
        self.result = None
        self.suggestion = None
        self._show_all()
        found = [i for i, zones in self.members.items() if zones]
        missing = len(self.brief.departments) - len(found)
        if not found:
            self.clear_highlight()
            self.window.set_status(f"No department of the brief has a zone ({len(self.zones)} zones read): check the "
                                   "Match texts and how the zones are found.", "warning")
            return False
        elements, colours = [], []
        for i in found:
            for zone in self.members[i]:
                elements.append({"elementId": zone["elementId"]})
                colours.append(FOUND_COLOR)
        run_tapir("HighlightElements", {"elements": elements, "highlightedColors": colours,
                                        "nonHighlightedColor": DIMMED_COLOR})
        message = (f"{len(found)} of {len(self.brief.departments)} departments have zones ({len(elements)} zones, "
                   f"highlighted blue)" + (f"; {missing} have none (listed first)." if missing else "."))
        if notes:
            message += " Note: " + "; ".join(notes) + "."
        self.tabs.select(0)
        self.window.set_status(message, "warning" if missing else "ok")
        return True

    def _read_plan(self, floors: set[int]) -> dict[int, Story]:
        status = self.window.set_status
        status("Reading the walls, columns and curtain walls...")
        walls: dict[int, dict[str, Wall]] = {}
        solids: dict[int, list] = {}
        for detail in self._elements("Wall", ["details", "floorPlanPolygons"]):
            floor = int(detail.get("floorIndex", 0))
            d = detail.get("details") or {}
            if floor in floors and "begCoordinate" in d and "endCoordinate" in d:
                wall = Wall(detail)
                if wall.body is not None:
                    walls.setdefault(floor, {})[wall.guid] = wall
        for detail in self._elements("Window", ["details"]):
            d = detail.get("details") or {}
            wall = walls.get(int(detail.get("floorIndex", 0)), {}).get((d.get("ownerElementId") or {}).get("guid"))
            if wall is not None and "centerOffset" in d:
                wall.close(float(d["centerOffset"]), float(d.get("width") or 0.0))
        for floor, by_guid in walls.items():
            solids[floor] = [wall.body for wall in by_guid.values()]
        for kind, body_of in (("Column", column_body), ("CurtainWall", element_polygons)):
            for detail in self._elements(kind, ["details", "floorPlanPolygons"]):
                floor = int(detail.get("floorIndex", 0))
                body = body_of(detail)
                if floor in floors and body is not None:
                    solids.setdefault(floor, []).append(body)

        status("Reading the doors...")
        doors_by_floor: dict[int, list[dict]] = {}
        doors = [d for d in self._elements("Door", ["id", "details"]) if int(d.get("floorIndex", 0)) in floors]
        relations = []
        try:
            for chunk in batched([{"elementId": d["elementId"]} for d in doors]):
                relations += run_tapir("GetRelationsOfElements", {"elements": chunk}).get("relations", [])
        except ArchicadError as e:
            print(f"The zones of the doors are found by their position only: {e}")
            relations = []
        relations += [{}] * (len(doors) - len(relations))
        for detail, relation in zip(doors, relations):
            d = detail.get("details") or {}
            if "centerOffset" not in d:
                continue
            sides = (relation or {}).get("openingRelations") if isinstance(relation, dict) else None
            pairs = []
            if isinstance(sides, dict):
                a = ((sides.get("fromRoom") or {}).get("guid") or "").lower()
                b = ((sides.get("toRoom") or {}).get("guid") or "").lower()
                if a and b:
                    pairs.append((a, b))
            doors_by_floor.setdefault(int(detail.get("floorIndex", 0)), []).append({
                "guid": detail["elementId"]["guid"], "label": detail.get("id") or "Door",
                "wall": (d.get("ownerElementId") or {}).get("guid"), "center": float(d["centerOffset"]),
                "width": float(d.get("width") or 0.0), "relations": pairs})

        stories = {}
        for floor in sorted(floors):
            status(f"Building the walkable floor of {self.story_names.get(floor, floor)}...")
            stories[floor] = Story(floor, [z for z in self.zones if z["floor"] == floor], walls.get(floor, {}),
                                   solids.get(floor, []), doors_by_floor.get(floor, []))
        return stories

    def _numbers(self) -> dict | None:
        speed = parse_number(self.speed.get())
        story_time = parse_number(self.story_time.get())
        tolerance = parse_number(self.tolerance.get())
        if speed is None or speed <= 0:
            self.window.set_status("The walking speed must be a positive number of metres a second.", "warning")
            return None
        if story_time is None or story_time < 0:
            self.window.set_status("The time per story must be a number of seconds, 0 or more.", "warning")
            return None
        if tolerance is None or tolerance < 0:
            self.window.set_status("The swap tolerance must be a percentage, 0 or more.", "warning")
            return None
        return {"speed": speed, "storyTime": story_time, "tolerance": tolerance / 100.0}

    # ---- checking ----

    def check(self) -> None:
        numbers = self._numbers()
        if numbers is None or not self.preview():
            return
        brief = self.brief
        n = len(brief.departments)
        vertical = [key_of(t) for t in self.vertical_text.get().split(";") if key_of(t)]
        with self.window.busy("Reading the plan..."):
            used_floors = {z["floor"] for zones in self.members.values() for z in zones}
            vertical_floors = {z["floor"] for z in self.zones if any(t in key_of(z["name"]) for t in vertical)}
            floors = used_floors | vertical_floors if len(used_floors) > 1 else used_floors
            if len(used_floors) > 1:
                low, high = min(used_floors), max(used_floors)
                floors = {f for f in floors if low <= f <= high}
            stories = self._read_plan(floors)
            members = {i: [z for z in self.members.get(i, [])] for i in range(n)}
            walked = walk_departments(stories, members, self.story_order, vertical,
                                      numbers["speed"], numbers["storyTime"], self._measure(),
                                      progress=self.window.set_status)
            if self.open_edges.get():
                dept_of = {z["guid"]: i for i, zones in members.items() for z in zones}
                for story in stories.values():
                    for a, b in story.open_edges():
                        i, j = dept_of.get(a["guid"]), dept_of.get(b["guid"])
                        if i is not None and j is not None and i != j:
                            walked["touching"].setdefault((min(i, j), max(i, j)), set()).add("open edge")
        notes = [note for story in stories.values() for note in story.notes]
        self.result = {"walked": walked, "numbers": numbers, "notes": notes, "floors": sorted(floors)}
        self.suggestion = None
        self._evaluate()
        self._show_all()
        self._highlight()
        self.tabs.select(1)
        self._report()

    def _evaluate(self) -> None:
        brief, walked = self.brief, self.result["walked"]
        n = len(brief.departments)
        found = {i for i, zones in self.members.items() if zones}
        pairs = []
        for i in range(n):
            for j in range(i + 1, n):
                relation = brief.relation(i, j)
                trips = brief.trips(i, j)
                if relation == NEUTRAL and trips <= 0:
                    continue
                via = sorted(walked["touching"].get((i, j), set()))
                if i not in found or j not in found:
                    status = MISSING
                elif relation in (REQUIRED, DESIRABLE):
                    status = MET if via else (BROKEN if relation == REQUIRED else NOT_MET)
                elif relation == AVOID:
                    status = BROKEN if via else KEPT_APART
                else:
                    status = ""
                length, seconds = walked["length"][i, j], walked["seconds"][i, j]
                pairs.append({"i": i, "j": j, "relation": relation, "trips": trips, "via": via, "status": status,
                              "length": length, "seconds": seconds, "stories": int(walked["stories"][i, j])})
        self.result["pairs"] = pairs

    def _report(self) -> None:
        pairs = self.result["pairs"]
        required = [p for p in pairs if p["relation"] == REQUIRED and p["status"] != MISSING]
        met = sum(1 for p in required if p["status"] == MET)
        desirable = [p for p in pairs if p["relation"] == DESIRABLE and p["status"] != MISSING]
        avoid_broken = sum(1 for p in pairs if p["relation"] == AVOID and p["status"] == BROKEN)
        flows = [p for p in pairs if p["trips"] > 0 and p["status"] != MISSING]
        total_length = sum(p["trips"] * p["length"] for p in flows if math.isfinite(p["length"]))
        total_time = sum(p["trips"] * p["seconds"] for p in flows if math.isfinite(p["seconds"]))
        no_route = sum(1 for p in flows if not math.isfinite(p["length"]))
        lines = []
        if required:
            lines.append(f"Required adjacencies met: {met} of {len(required)} ({100.0 * met / len(required):.0f}%).")
        if desirable:
            lines.append(f"Desirable met: {sum(1 for p in desirable if p['status'] == MET)} of {len(desirable)}.")
        lines.append(f"Avoid pairs touching: {avoid_broken}.")
        if flows:
            lines.append(f"Total travel: {self.length_text(total_length)} a day, {total_time / 3600.0:.1f} hours of "
                         "walking" + (f"; {no_route} pair(s) with trips have no route and are left out."
                                      if no_route else "."))
        self.summary.configure(text=" ".join(lines) + " A planning aid, not a design.")
        warn = (required and met < len(required)) or avoid_broken or no_route
        message = (f"Checked {sum(1 for z in self.members.values() if z)} departments on "
                   f"{len(self.result['floors'])} story(ies); broken adjacencies are highlighted red.")
        walked = self.result["walked"]
        if len(self.result["floors"]) > 1:
            message += f" {walked['verticalZones']} stair or lift zone(s), {walked['shafts']} link(s) between stories."
        if self.result["notes"]:
            message += " Note: " + "; ".join(self.result["notes"]) + "."
        self.window.set_status(message, "warning" if warn else "ok")

    # ---- showing ----

    def _show_all(self) -> None:
        for tree in self.trees.values():
            tree.delete(*tree.get_children())
        if self.brief is None:
            return
        self._show_departments()
        if self.result and "pairs" in self.result:
            self._show_pairs()
        if self.suggestion:
            self._show_suggestion()

    def _department_area(self, i: int) -> float:
        return sum(z["polygon"].area for z in self.members.get(i, []))

    def _show_departments(self) -> None:
        tree = self.trees["departments"]
        brief = self.brief
        entrances = (self.result or {}).get("walked", {}).get("entrances", {})
        order = sorted(range(len(brief.departments)), key=lambda i: (bool(self.members.get(i)), i))
        for i in order:
            zones = self.members.get(i, [])
            stories = sorted({z["floor"] for z in zones})
            listed = ", ".join(f"{z['number']} {z['name']}".strip() for z in zones[:12]) + (" ..." if len(zones) > 12
                                                                                            else "")
            tree.insert("", "end", iid=f"d{i}", tags=("met" if zones else "broken",), values=(
                brief.departments[i], brief.match[i], len(zones), self.area_text(self._department_area(i)) if zones
                else "", ", ".join(self.story_names.get(f, str(f)) for f in stories) if zones else "No zones found",
                len(entrances.get(i, [])) if self.result else "", listed))

    def _show_pairs(self) -> None:
        names = self.brief.departments
        tags = {MET: "met", BROKEN: "broken", NOT_MET: "open", KEPT_APART: "met", MISSING: "muted", "": ""}
        tree = self.trees["adjacency"]
        rank = {BROKEN: 0, NOT_MET: 1, MISSING: 2, MET: 3, KEPT_APART: 4}
        for k, pair in sorted(enumerate(self.result["pairs"]), key=lambda e: (rank.get(e[1]["status"], 5), e[0])):
            if pair["relation"] == NEUTRAL:
                continue
            tree.insert("", "end", iid=f"a{k}", tags=(tags[pair["status"]],), values=(
                names[pair["i"]], names[pair["j"]], pair["relation"],
                ", ".join(pair["via"][:4]) + (" ..." if len(pair["via"]) > 4 else "") if pair["via"] else "No",
                pair["status"]))
        tree = self.trees["travel"]
        flows = [(k, p) for k, p in enumerate(self.result["pairs"]) if p["trips"] > 0]
        flows.sort(key=lambda e: -(e[1]["trips"] * e[1]["length"]) if math.isfinite(e[1]["length"]) else 1.0)
        for k, pair in flows:
            finite = math.isfinite(pair["length"])
            tree.insert("", "end", iid=f"t{k}", tags=() if finite else ("open",), values=(
                names[pair["i"]], names[pair["j"]], f"{pair['trips']:g}", self.length_text(pair["length"]),
                self.time_text(pair["seconds"]), pair["stories"] if finite else "",
                self.length_text(pair["trips"] * pair["length"]) if finite else "",
                self.time_text(pair["trips"] * pair["seconds"]) if finite else ""))

    def _show_suggestion(self) -> None:
        tree = self.trees["suggestion"]
        names = self.brief.departments
        for i, k in self.suggestion["moves"]:
            tree.insert("", "end", iid=f"s{i}", tags=("moved" if i != k else "muted",), values=(
                names[i], self.area_text(self._department_area(i)), "stays" if i == k else "moves",
                names[k], self.area_text(self._department_area(k))))

    def _highlight(self) -> None:
        bad = set()
        for pair in self.result["pairs"]:
            if pair["status"] == BROKEN:
                bad |= {pair["i"], pair["j"]}
        elements, colours = [], []
        for i, zones in self.members.items():
            for zone in zones:
                elements.append({"elementId": zone["elementId"]})
                colours.append(BROKEN_COLOR if i in bad else FINE_COLOR)
        run_tapir("HighlightElements", {"elements": elements, "highlightedColors": colours,
                                        "nonHighlightedColor": DIMMED_COLOR})

    def select_rows(self) -> None:
        tab = ["departments", "adjacency", "travel", "suggestion"][self.tabs.index(self.tabs.select())]
        departments = set()
        for iid in self.trees[tab].selection():
            if tab == "departments":
                departments.add(int(iid[1:]))
            elif tab == "suggestion":
                i = int(iid[1:])
                departments |= {i, dict(self.suggestion["moves"])[i]}
            else:
                pair = self.result["pairs"][int(iid[1:])]
                departments |= {pair["i"], pair["j"]}
        zones = [{"elementId": z["elementId"]} for i in sorted(departments) for z in self.members.get(i, [])]
        if not zones:
            self.window.set_status("Pick one or more rows with zones first.", "warning")
            return
        select_elements(zones)
        self.window.set_status(f"Selected the {len(zones)} zone(s) of {len(departments)} department(s) in Archicad.",
                               "ok")

    def clear_highlight(self) -> None:
        run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
        self.window.set_status("The highlight is cleared.")

    # ---- suggesting ----

    def suggest(self) -> None:
        if not self.result:
            self.window.set_status("Press Check first.", "warning")
            return
        if self.brief.flows is None:
            self.window.set_status("The brief has no flows (trips per day): there is no travel to lower.", "warning")
            return
        numbers = self._numbers()
        if numbers is None:
            return
        walked = self.result["walked"]
        places = [i for i, zones in self.members.items() if zones and np.isfinite(walked["seconds"][i]).sum() > 1]
        if len(places) < 2:
            self.window.set_status("Fewer than two departments have zones and routes to others.", "warning")
            return
        index = np.array(places)
        flows = self.brief.flows[np.ix_(index, index)]
        seconds = walked["seconds"][np.ix_(index, index)]
        finite = seconds[np.isfinite(seconds)]
        big = 10.0 * (finite.max() if len(finite) else 1.0) + 1.0
        cost_matrix = np.where(np.isfinite(seconds), seconds, big)
        lengths = walked["length"][np.ix_(index, index)]
        finite_lengths = lengths[np.isfinite(lengths)]
        lengths = np.where(np.isfinite(lengths), lengths,
                           10.0 * (finite_lengths.max() if len(finite_lengths) else 1.0) + 1.0)
        areas = [self._department_area(i) for i in places]
        allowed = area_allowed(areas, numbers["tolerance"])
        with self.window.busy(f"Looking for a better arrangement of {len(places)} departments..."):
            perm, cost, how = best_arrangement(flows, cost_matrix, allowed)
        now = travel_cost(flows, cost_matrix, np.arange(len(places)))
        if cost > now - 1e-6:
            perm = np.arange(len(places))
        # the totals shown leave out the trips with no route, as those of Check do
        no_route = (~np.isfinite(seconds)).astype(float)
        cost_matrix, lengths = np.where(no_route > 0, 0.0, cost_matrix), np.where(no_route > 0, 0.0, lengths)
        now, cost = (travel_cost(flows, cost_matrix, p) for p in (np.arange(len(places)), perm))
        now_length, new_length = (travel_cost(flows, lengths, p) for p in (np.arange(len(places)), perm))
        lost_now, lost_new = (travel_cost(flows, no_route, p) for p in (np.arange(len(places)), perm))
        moves = [(places[a], places[int(perm[a])]) for a in range(len(places))]
        self.suggestion = {"moves": moves, "now": now, "cost": cost, "nowLength": now_length, "newLength": new_length,
                           "how": how, "tolerance": numbers["tolerance"]}
        self._show_all()
        self.tabs.select(3)
        moved = sum(1 for i, k in moves if i != k)
        if moved == 0:
            self.window.set_status(f"No swap within {numbers['tolerance'] * 100:g}% of area lowers the travel ({how}). "
                                   "Nothing is moved in the model.", "ok")
            return
        saving = 100.0 * (now - cost) / now if now > 0 else 0.0
        self.window.set_status(
            f"{moved} department(s) change place: the daily walking time goes from {now / 3600.0:.1f} to "
            f"{cost / 3600.0:.1f} hours" + (f" ({saving:.0f}% less)" if saving > 0 else "") + f", the distance from {now_length / 1000.0:.1f} to "
            f"{new_length / 1000.0:.1f} km ({how})."
            + (f" Left out: trips with no route, {lost_now:g} a day now and {lost_new:g} then." if lost_now or lost_new
               else "") + " A suggestion only: nothing is moved in the model.", "ok")

    # ---- files ----

    def _need_result(self) -> bool:
        if not self.result:
            self.window.set_status("Press Check first; there is nothing to save yet.", "warning")
            return False
        return True

    def _positions(self) -> dict[int, tuple[float, float]]:
        """ The plan centre of each department's zones, the stories stacked one above the other. """
        centres = {}
        for i, zones in self.members.items():
            if not zones:
                continue
            area = sum(z["polygon"].area for z in zones) or 1.0
            x = sum(z["polygon"].centroid.x * z["polygon"].area for z in zones) / area
            y = sum(z["polygon"].centroid.y * z["polygon"].area for z in zones) / area
            floor = max({z["floor"] for z in zones}, key=lambda f: sum(z["polygon"].area for z in zones
                                                                     if z["floor"] == f))
            centres[i] = (x, y, floor)
        if not centres:
            return {}
        floors = sorted({c[2] for c in centres.values()})
        ys = [c[1] for c in centres.values()]
        step = (max(ys) - min(ys)) * 1.3 + 20.0
        return {i: (x, y + floors.index(f) * step) for i, (x, y, f) in centres.items()}

    def save_diagram(self) -> None:
        if not self._need_result():
            return
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Save the adjacency diagram",
                                            initialfile=f"Adjacency diagram {time.strftime('%Y-%m-%d %H%M')}.png",
                                            defaultextension=".png", filetypes=[("PNG image", "*.png")])
        if not path:
            return
        areas = {i: self._department_area(i) for i in self.members}
        floors = self.result["floors"]
        title = "Adjacencies of the brief" + (" (stories stacked bottom to top)" if len(floors) > 1 else "")
        with self.window.busy("Drawing the adjacency diagram..."):
            try:
                draw_diagram(path, self.brief.departments, self._positions(), areas, self.result["pairs"], title)
            except OSError as e:
                self.window.set_status(f"Cannot write {path}: {e}", "error")
                return
        self.window.set_status(f"Saved the adjacency diagram to {path}.", "ok")

    def save_heat_map(self) -> None:
        if not self._need_result():
            return
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Save the heat map of the distances",
                                            initialfile=f"Walking distances {time.strftime('%Y-%m-%d %H%M')}.png",
                                            defaultextension=".png", filetypes=[("PNG image", "*.png")])
        if not path:
            return
        found = [i for i, zones in self.members.items() if zones]
        matrix = self.result["walked"]["length"][np.ix_(found, found)]
        unit = self._unit()
        if unit == "ft":
            matrix = matrix / FEET
        with self.window.busy("Drawing the heat map..."):
            try:
                draw_heat_map(path, [self.brief.departments[i] for i in found], matrix,
                              f"Walking distance ({unit})", f"Walking distances between departments ({unit}); "
                              f"measured from the {MEASURE_MODES[self._measure()].lower()}")
            except OSError as e:
                self.window.set_status(f"Cannot write {path}: {e}", "error")
                return
        self.window.set_status(f"Saved the heat map to {path}.", "ok")

    def export(self) -> None:
        if not self._need_result():
            return
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the check",
                                            initialfile=f"Department adjacency check {time.strftime('%Y-%m-%d %H%M')}"
                                                        ".xlsx", defaultextension=".xlsx", filetypes=FILE_TYPES)
        if not path:
            return
        unit = self._unit()
        factor = FEET if unit == "ft" else 1.0
        names = self.brief.departments

        def number(value, digits=1):
            return round(value, digits) if math.isfinite(value) else ""

        pair_headers = ["Department", "Department", "Brief", "Touching", "Result", "Trips per day",
                        f"Distance ({unit})", "Time (s)", "Story changes", f"Trips x distance ({unit})",
                        "Trips x time (s)"]
        pair_rows = [[names[p["i"]], names[p["j"]], p["relation"], ", ".join(p["via"]) or "No", p["status"],
                      p["trips"], number(p["length"] / factor), number(p["seconds"]),
                      p["stories"] if math.isfinite(p["length"]) else "", number(p["trips"] * p["length"] / factor),
                      number(p["trips"] * p["seconds"])] for p in self.result["pairs"]]
        try:
            if not path.lower().endswith(".xlsx"):
                write_table(path, pair_headers, pair_rows, "Pairs")
                self.window.set_status(f"Exported {len(pair_rows)} pair(s) to {path}.", "ok")
                return
            area_unit = "ft2" if unit == "ft" else "m2"
            area_factor = SQUARE_FEET if unit == "ft" else 1.0
            entrances = self.result["walked"]["entrances"]
            department_rows = [[names[i], self.brief.match[i], len(self.members.get(i, [])),
                                round(self._department_area(i) / area_factor, 1),
                                ", ".join(self.story_names.get(f, str(f)) for f in
                                          sorted({z["floor"] for z in self.members.get(i, [])})),
                                len(entrances.get(i, [])),
                                ", ".join(f"{z['number']} {z['name']}".strip() for z in self.members.get(i, []))]
                               for i in range(len(names))]
            length = self.result["walked"]["length"]
            matrix_rows = [[names[i]] + [number(length[i, j] / factor) for j in range(len(names))]
                           for i in range(len(names))]
            sheets = [
                ("Pairs", pair_headers, pair_rows),
                ("Departments", ["Department", "Match", "Zones", f"Area ({area_unit})", "Stories", "Doors out",
                                 "Zones found"], department_rows),
                (f"Distances ({unit})", [""] + names, matrix_rows),
            ]
            if self.suggestion:
                sheets.append(("Suggestion", ["Department", "Suggested place: the block of", "Moves"],
                               [[names[i], names[k], "Yes" if i != k else "No"] for i, k in self.suggestion["moves"]]))
            write_workbook(path, sheets)
        except OSError as e:
            self.window.set_status(f"Cannot write {path}: {e}", "error")
            return
        self.window.set_status(f"Exported the check to {path}.", "ok")

    # ---- closing ----

    def close(self) -> None:
        self.save_settings()
        self.clear_highlight()

    def run(self) -> None:
        self.window.run(on_start=self.load, on_close=self.close)


# ---- the self-test (no Archicad needed) ----

def _rectangle(x0, y0, x1, y1) -> Polygon:
    return Polygon([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])


def _zone(guid: str, name: str, floor: int, polygon: Polygon) -> dict:
    return {"guid": guid, "name": name, "number": "", "floor": floor, "polygon": polygon}


def _corridor_case(measure: str) -> np.ndarray:
    """ Three rooms of 10 x 6 m, 2 m apart, along a 2 m wide corridor, behind a 0.2 m wall with a 1 m door in the
    middle of each room. """
    wall = Wall({"elementId": {"guid": "wall"}, "details": {
        "begCoordinate": {"x": 0.0, "y": 2.1}, "endCoordinate": {"x": 34.0, "y": 2.1}, "begThickness": 0.2,
        "referenceLineLocation": "Center"}})
    rooms = [_zone(g, g, 0, _rectangle(x, 2.2, x + 10.0, 8.2)) for g, x in (("A", 0.0), ("B", 12.0), ("C", 24.0))]
    corridor = _zone("corridor", "Corridor", 0, _rectangle(0.0, 0.0, 34.0, 2.0))
    doors = [{"guid": f"door{k}", "label": f"D{k}", "wall": "wall", "center": c, "width": 1.0}
             for k, c in enumerate((5.0, 17.0, 29.0))]
    story = Story(0, rooms + [corridor], {"wall": wall}, [wall.body], doors)
    members = {i: [room] for i, room in enumerate(rooms)}
    walked = walk_departments({0: story}, members, [0], [], 1.2, 30.0, measure)
    return walked["length"]


def _two_story_case() -> dict:
    """ A department and a stair zone on story 0, the stair zone and a department on story 1. """
    lower = [_zone("P", "Department P", 0, _rectangle(0.0, 0.0, 10.0, 2.0)),
             _zone("S0", "Stair", 0, _rectangle(10.0, 0.0, 12.0, 2.0))]
    upper = [_zone("S1", "Stair", 1, _rectangle(10.0, 0.0, 12.0, 2.0)),
             _zone("Q", "Department Q", 1, _rectangle(12.0, 0.0, 22.0, 2.0))]
    stories = {0: Story(0, lower, {}, [], []), 1: Story(1, upper, {}, [], [])}
    members = {0: [lower[0]], 1: [upper[1]]}
    return walk_departments(stories, members, [0, 1], ["stair"], 1.2, 30.0, "doors")


def self_test() -> int:
    failures = 0

    def expect(label: str, got: float, wanted: float) -> None:
        nonlocal failures
        ok = abs(got - wanted) < 0.01
        failures += 0 if ok else 1
        print(f"  {'ok  ' if ok else 'FAIL'} {label}: {got:.2f} (expected {wanted:.2f})")

    print("Three departments along a corridor, measured from the department doors:")
    length = _corridor_case("doors")
    expect("A to B", length[0, 1], 12.0)
    expect("B to C", length[1, 2], 12.0)
    expect("A to C", length[0, 2], 24.0)
    print("The same, measured from the department centres (straight to the corridor-side jamb of the room's door, "
          "then along the corridor):")
    length = _corridor_case("centre")
    to_jamb = math.hypot(0.5, 3.2)
    expect("A to B", length[0, 1], to_jamb + 11.5)
    expect("A to C", length[0, 2], to_jamb + 23.5)
    print("Two stories joined by a stair zone (12 m on the flat, 30 s per story, 1.2 m/s):")
    walked = _two_story_case()
    expect("distance P to Q", walked["length"][0, 1], 12.0)
    expect("time P to Q (s)", walked["seconds"][0, 1], 12.0 / 1.2 + 30.0)
    expect("story changes", walked["stories"][0, 1], 1)

    print("Suggested arrangements against trying every arrangement (random cases, areas within 20%):")
    rng = np.random.default_rng(7)
    for n in range(3, 8):
        same = 0
        cases = 12
        for _case in range(cases):
            points = rng.uniform(0.0, 100.0, size=(n, 2))
            distance = np.hypot(*(points[:, None, :] - points[None, :, :]).transpose(2, 0, 1))
            flows = rng.integers(0, 40, size=(n, n)).astype(float)
            np.fill_diagonal(flows, 0.0)
            areas = rng.choice([100.0, 110.0, 150.0, 300.0], size=n)
            allowed = area_allowed(areas, 0.2)
            _perm, best = exhaustive_arrangement(flows, distance, allowed)
            perm, suggested, _how = best_arrangement(flows, distance, allowed)
            _hperm, heuristic = heuristic_arrangement(flows, distance, allowed)
            if not all(allowed[i, perm[i]] for i in range(n)) or abs(suggested - best) > 1e-6:
                failures += 1
                print(f"  FAIL {n} departments: the suggestion {suggested:.1f} is not the best {best:.1f}")
            same += abs(heuristic - best) < 1e-6
        print(f"  ok   {n} departments: the suggestion is the best in {cases} of {cases} cases; the search used "
              f"above {EXHAUSTIVE_LIMIT} departments finds it in {same} of {cases}")
    print("All checks passed." if not failures else f"{failures} check(s) failed.")
    return 1 if failures else 0


if __name__ == "__main__":
    if SELF_TEST:
        sys.exit(self_test())
    require_archicad(SCRIPT_NAME)
    DepartmentAdjacencyCheck().run()
