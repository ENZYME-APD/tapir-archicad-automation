# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = [
#     "numpy==2.2.6",
#     "shapely==2.1.1",
# ]
# ///

# /// tapir
# category = "zones-areas"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "3.0.0"
# changes = "model"
# ///

"""
Room Heat Load

The design heat load of every heated room, after the method of EN 12831-1 (first national data set:
Germany, DIN/TS 12831-1:2020-04), taken from the zones of the model:

    design heat load = transmission + ventilation + heating-up allowance

- Transmission: for every boundary of the room (wall, window, door, curtain wall, floor, ceiling or
  roof) its area times its U-value times the temperature difference to what is behind it: outside
  air, the ground, an unheated room or a heated room with another temperature. The boundaries are
  found from the model: the zone outlines, the walls and curtain walls along them, the windows and
  doors in those walls, the zones next to, below and above each room, and the slabs and roofs
  over and under them. U-values come from the building materials of the composites and basic
  structures (thermal conductivity, EN ISO 6946 surface resistances), for windows, doors and curtain
  walls from a property of each element, from your entries, or from suggested defaults; the heat loss to the ground follows the EN ISO 13370 equations.
- Ventilation: 0.34 Wh/(m3 K) times the air flow (the larger of infiltration and the minimum air
  change, or both with a heat recovery ventilation) times the temperature difference to outside.
- Heating-up: the room area times the heating-up allowance (0 when the heating is not set back).

Every input says where it came from: the model, your entry, physically derived, norm-based or a
suggested default. Your entries are saved per project in Documents/Tapir/RoomHeatLoad, so running it
again after a plan change asks only for what is new or changed. Nothing in the model changes unless
you press "Write to model".

A planning aid, not a certified heat load calculation.
"""

import json
import math
import re
import sys
import time
import tkinter as tk
from collections import Counter
from pathlib import Path
from tkinter import filedialog, ttk
from tkinter import font as tkfont

import shapely
from shapely.geometry import GeometryCollection, LineString, MultiPolygon, Point, Polygon
from shapely.geometry.polygon import orient
from shapely.ops import unary_union
from shapely.strtree import STRtree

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


SCRIPT_NAME = "Room Heat Load"
EPSILON = 1e-6

# ---- geometry tolerances (metres) ----
SAMPLE_STEP = 0.25      # the zone outline is probed every SAMPLE_STEP for the wall behind it
BACK = 0.35             # a probe starts this far inside the zone (zones drawn to the walls' reference lines)
NEAR = 0.12             # a wall counts when its face is at most this far outside the zone edge
REACH = 1.6             # how far beyond the zone edge a probe looks
PROBES = (0.12, 0.35, 0.8)  # the points beyond a wall's far face where the zone on the other side is looked for
MAX_WALL = 1.2          # a hit thicker than this runs along a wall, not across it
CHAIN_GAP = 0.1         # walls or slabs closer than this to each other form one construction (a lining, a screed)
MIN_AREA = 0.05         # m2: smaller floor and ceiling parts are left out
SLAB_TOLERANCE = 0.6    # a slab is the floor or ceiling of a zone when it is this close to its bottom or top
STACK_GAP = 1.6         # a zone above or below counts when its bottom or top is at most this far from the room's
WALL_GAP = 0.6          # floor or ceiling area this close to a zone above or below lies under that zone's walls
SPAN_OVERLAP = 0.3      # m: zones side by side must share this much of their height to be neighbours
ARC_SEGMENTS = 24

# ---- physics ----
RHO_CP = 0.34                                           # Wh/(m3 K): heat capacity of air, 1.2 kg/m3 x 1005 J/(kg K)
RSI = {"wall": 0.13, "ceiling": 0.10, "floor": 0.17}    # m2K/W, EN ISO 6946: horizontal, upward, downward heat flow
RSE = 0.04                                              # m2K/W, EN ISO 6946: outside surface
DEFAULT_WALL_THICKNESS = 0.3

LANGUAGE = "en"
GERMAN_LANGUAGE_CODES = ("GER", "AUT", "CHE")


def _(text: str, **values) -> str:
    """ The text in the language of the running Archicad (German or English), with its {placeholders} filled. """
    if LANGUAGE == "de":
        text = GERMAN.get(text, text)
    return text.format(**values) if values else text


# ---- where a value comes from ----

SOURCES = {
    "model": "from the model",
    "entry": "your entry",
    "derived": "physically derived",
    "norm": "norm-based",
    "suggested": "suggested default",
    "missing": "missing",
}

DATA_SETS = {
    "DE": {"label": "Germany: DIN/TS 12831-1:2020-04", "measurement": "external"},
    "EN": {"label": "EN 12831-1 without a national annex", "measurement": None},
}

MEASUREMENTS = {
    "internal": "Internal dimensions (zone outline, clear room height)",
    "external": "External dimensions (outer faces, wall axes inside, storey heights)",
}

VENTILATION = {
    "natural": "Window ventilation and infiltration",
    "mechanical": "Ventilation system with heat recovery",
}

LANGUAGES = {"auto": "Automatic (Archicad's language)", "en": "English", "de": "Deutsch"}

ROOM_TYPES = {"heated": "Heated", "unheated": "Unheated", "outside": "Outside (not a room)",
              "ignore": "Not a room: ignored (site, gross area)"}

STORY_WALLS = {"auto": "By the ground level", "outside": "Outside air", "ground": "Ground"}
STORY_FLOOR = {"auto": "By the ground level", "ground": "Ground", "outside": "Outside air"}

GROUND_SOURCES = {"terrain": "From the terrain meshes, else the value below", "value": "The value below"}

PARTS = {"wall": "Wall", "window": "Window", "door": "Door", "glazing": "Curtain wall", "floor": "Floor",
         "ceiling": "Ceiling / roof"}
USES = {"outside": "to outside air", "ground": "to the ground", "inside": "between rooms"}

# The project's inputs: key, label, unit, suggested value (None: you must enter it), its source and reference.
PARAMETERS = [
    {"key": "thetaE", "label": "Design external temperature θe", "unit": "°C", "default": None, "kind": "entry",
     "ref": "Enter the value for the site (DIN/TS 12831-1 lists it per location)."},
    {"key": "thetaMe", "label": "Annual mean external temperature θm,e", "unit": "°C", "default": None,
     "kind": "entry", "ref": "Enter the value for the site; used for the heat loss to the ground."},
    {"key": "deltaUTB", "label": "Thermal bridge allowance ΔU_TB", "unit": "W/(m²K)", "default": 0.10,
     "kind": "suggested", "ref": "GEG §24 without detailed proof (0.05 with details after DIN 4108 Beiblatt 2)"},
    {"key": "n50", "label": "Air change rate at 50 Pa n50", "unit": "1/h", "default": 3.0, "kind": "suggested",
     "ref": "GEG §26 limit for buildings without a ventilation system (1.5 with one)"},
    {"key": "infiltration", "label": "Infiltration air change as a share of n50", "unit": "–", "default": 0.05,
     "kind": "derived", "ref": "n50/20 rule of thumb (Kronvall; Persily): infiltration about 1/20 of n50"},
    {"key": "nMin", "label": "Minimum air change n_min (default of the rooms)", "unit": "1/h", "default": 0.5,
     "kind": "suggested", "ref": "commonly published hygienic minimum for living rooms"},
    {"key": "eta", "label": "Heat recovery efficiency η (ventilation system only)", "unit": "–", "default": 0.0,
     "kind": "suggested", "ref": "no heat recovery"},
    {"key": "fRH", "label": "Heating-up allowance f_RH (default of the rooms)", "unit": "W/m²", "default": 0.0,
     "kind": "suggested", "ref": "no setback: the heating runs continuously"},
    {"key": "fg1", "label": "Annual variation factor of the ground f_g1", "unit": "–", "default": 1.45,
     "kind": "norm", "ref": "EN 12831-1, commonly published value"},
    {"key": "gw", "label": "Groundwater factor G_w", "unit": "–", "default": 1.0, "kind": "suggested",
     "ref": "groundwater deeper than 1 m below the floor (1.15 when it is closer)"},
    {"key": "lambdaGround", "label": "Thermal conductivity of the ground λg", "unit": "W/(mK)", "default": 2.0,
     "kind": "derived", "ref": "EN ISO 13370 default for clay or silt"},
    {"key": "groundLevel", "label": "Ground level (project elevation)", "unit": "m", "default": 0.0,
     "kind": "suggested", "ref": "project zero; used where no terrain mesh reaches the room"},
]
PARAMETER_BY_KEY = {p["key"]: p for p in PARAMETERS}

# Suggested U-values (W/(m²K)) where the model gives none: the reference building of the German Buildings
# Energy Act, GEG 2020 Anlage 1, a published law; rough estimates between rooms.
GEG = "GEG 2020 Anlage 1, reference building"
ROUGH = "rough estimate: enter your value"
SUGGESTED_U = {
    ("wall", "outside"): (0.28, GEG), ("wall", "ground"): (0.35, GEG), ("wall", "inside"): (1.5, ROUGH),
    ("floor", "ground"): (0.35, GEG), ("floor", "outside"): (0.28, GEG), ("floor", "inside"): (1.0, ROUGH),
    ("ceiling", "outside"): (0.20, GEG), ("ceiling", "inside"): (1.0, ROUGH),
    ("window", "outside"): (1.3, GEG), ("window", "inside"): (2.0, ROUGH),
    ("door", "outside"): (1.8, GEG), ("door", "inside"): (2.0, ROUGH),
    ("glazing", "outside"): (1.4, GEG), ("glazing", "inside"): (2.0, ROUGH),
}

# Windows, doors and curtain walls can take their U-value per element from a property you pick. Without a pick, a
# property of these names (the IFC4 name of Pset_WindowCommon, Pset_DoorCommon and Pset_CurtainWallCommon, and the
# German word) is looked up with ResolveNames, never guessed; the words of its group tell which part it is for.
U_PROPERTY_PARTS = ("window", "door", "glazing")
U_PROPERTY_NAMES = ("ThermalTransmittance", "U-Wert")
U_PROPERTY_GROUPS = {"window": re.compile(r"window|fenster", re.IGNORECASE),
                     "door": re.compile(r"door|tür|tuer", re.IGNORECASE),
                     "glazing": re.compile(r"curtain|vorhang|fassade", re.IGNORECASE)}
MAX_U = 10.0  # W/(m²K): a value read from a property must be above 0 and below this to be a U-value

# Suggested room temperatures by words in the zone name; every other heated room gets 20 °C.
ROOM_TEMPERATURE_REF = "commonly published design temperature (24 °C bathrooms, 20 °C other rooms); check it against your national annex"
WARM_ROOMS = re.compile(r"bath|bad\b|bäder|bade|shower|dusch", re.IGNORECASE)
UNHEATED_ROOMS = re.compile(r"garage|carport|unbeheizt|unheated|keller|cellar|dachraum|dachboden|spitzboden|attic|"
                            r"kühlraum|kühlzelle|tiefkühl|cold.?stor|aufzug|schacht|\blift|elevator|shaft",
                            re.IGNORECASE)
OUTSIDE_ROOMS = re.compile(r"balcon|balkon|terrac|terrass|loggia|patio", re.IGNORECASE)

CATEGORIES = ["walls", "openings", "roof", "floor", "ground", "unheated", "heated"]
CATEGORY_LABELS = {"walls": "Walls", "openings": "Windows/doors", "roof": "Roof/ceiling", "floor": "Floor to air",
                   "ground": "Ground", "unheated": "Unheated rooms", "heated": "Heated rooms"}

DISCLAIMER = ("A planning aid, not a certified heat load calculation. Check every input; a heat load that looks "
              "plausible but is wrong sizes the heating wrongly.")


# ---- numbers ----

def parse_number(text) -> float | None:
    if text is None:
        return None
    try:
        value = float(str(text).strip().replace(",", "."))
    except ValueError:
        return None
    return value if math.isfinite(value) else None


def property_u(entry) -> float | None:
    """ The U-value in one element's answer of GetPropertyValuesOfElements: a number above 0 and below MAX_U, also
    the first number of a text such as "1,1 W/m²K". None when the element has no such value. """
    if not isinstance(entry, dict) or "error" in entry:
        return None
    found = (entry.get("propertyValues") or [{}])[0]
    value = found.get("propertyValue") if isinstance(found, dict) else None
    raw = value.get("value") if isinstance(value, dict) else None
    if isinstance(raw, bool) or raw is None:
        return None
    if isinstance(raw, (int, float)):
        number = float(raw) if math.isfinite(raw) else None
    else:
        match = re.search(r"\d+(?:[.,]\d+)?", str(raw))
        number = parse_number(match.group()) if match else None
    return number if number is not None and 0.0 < number < MAX_U else None


def fmt(value: float | None, digits: int = 0) -> str:
    if value is None:
        return ""
    text = f"{value:.{digits}f}"
    return text.replace(".", ",") if LANGUAGE == "de" else text


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


GLOBAL_SETTINGS = settings_folder() / "RoomHeatLoad.json"


# ---- building physics, without Archicad ----

def u_value(resistance: float, part: str, use: str) -> float:
    """ U of a construction from the thermal resistance of its layers and the surface resistances of
    EN ISO 6946: Rsi on the room side, Rse to outside air, none to the ground, Rsi on both sides between rooms. """
    rsi = RSI.get(part, RSI["wall"])
    rse = RSE if use == "outside" else 0.0 if use == "ground" else rsi
    return 1.0 / (rsi + resistance + rse)


def ground_floor_u(b_dash: float, total_thickness: float, depth: float, lam: float) -> float:
    """ U of a floor on the ground or of a basement floor, EN ISO 13370 (steady state): b_dash is the
    characteristic dimension A / (0.5 P), total_thickness the equivalent thickness d_t, depth z below ground. """
    d = total_thickness + 0.5 * max(depth, 0.0)
    if b_dash <= EPSILON:
        return lam / max(d, EPSILON)
    if d < b_dash:
        return 2.0 * lam / (math.pi * b_dash + d) * math.log(math.pi * b_dash / d + 1.0)
    return lam / (0.457 * b_dash + d)


def ground_wall_u(depth: float, wall_thickness: float, floor_thickness: float, lam: float) -> float:
    """ U of a basement wall in the ground, EN ISO 13370: depth z, equivalent thicknesses d_w (wall) and d_t (floor). """
    z = max(depth, 0.1)
    return (2.0 * lam / (math.pi * z) * (1.0 + 0.5 * floor_thickness / (floor_thickness + z))
            * math.log(z / wall_thickness + 1.0))


def characteristic_dimension(footprint) -> float | None:
    """ B' = A / (0.5 P) of a floor slab on the ground: its area over half its exposed perimeter. """
    if footprint is None or footprint.is_empty:
        return None
    perimeter = sum(p.exterior.length for p in polygons_of(footprint))
    return footprint.area / (0.5 * perimeter) if perimeter > EPSILON else None


def ventilation_loss(volume: float, n_min: float, n_infiltration: float, theta_i: float, theta_e: float,
                     mechanical: bool, eta: float) -> float:
    """ The ventilation heat loss in W: natural ventilation takes the larger of infiltration and the minimum
    air change; a ventilation system supplies the minimum air change, warmed to θe + η (θi - θe), on top of
    the infiltration. """
    q_inf = n_infiltration * volume
    q_min = n_min * volume
    if mechanical:
        return RHO_CP * (theta_i - theta_e) * (q_inf + q_min * (1.0 - eta))
    return RHO_CP * max(q_inf, q_min) * (theta_i - theta_e)


# ---- geometry ----

def _xy(point: dict) -> tuple[float, float]:
    return float(point["x"]), float(point["y"])


def read_ring(coordinates) -> list[tuple[float, float]]:
    points = [_xy(p) for p in coordinates or [] if isinstance(p, dict) and "x" in p and "y" in p]
    if len(points) > 1 and math.dist(points[0], points[-1]) < EPSILON:
        points.pop()
    return points


def polygons_of(geometry) -> list[Polygon]:
    if geometry is None or geometry.is_empty:
        return []
    if isinstance(geometry, Polygon):
        return [geometry]
    if isinstance(geometry, (MultiPolygon, GeometryCollection)):
        return [p for g in geometry.geoms for p in polygons_of(g)]
    return []


def lines_of(geometry) -> list[LineString]:
    if geometry is None or geometry.is_empty:
        return []
    if isinstance(geometry, LineString):
        return [geometry]
    if hasattr(geometry, "geoms"):
        return [line for g in geometry.geoms for line in lines_of(g)]
    return []


def make_polygon(outline, holes=()):
    """ A valid polygon (or multipolygon) from rings of points; None when nothing of it is left. """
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


def largest_polygon(geometry) -> Polygon | None:
    parts = polygons_of(geometry)
    return max(parts, key=lambda p: p.area) if parts else None


def element_body(detail: dict):
    """ The union of the floor plan cut fill polygons of an element, or None. """
    parts = [make_polygon(read_ring(item.get("coordinates"))) for item in detail.get("floorPlanPolygons") or []]
    parts = [p for p in parts if p is not None]
    return unary_union(parts) if parts else None


def offset_ring(points: list[tuple[float, float]], distances: list[float]) -> list[tuple[float, float]]:
    """ The corners of a counter-clockwise ring with each edge moved outwards by its own distance. """
    count = len(points)
    lines = []
    for i in range(count):
        a, b = points[i], points[(i + 1) % count]
        length = math.dist(a, b) or EPSILON
        u = ((b[0] - a[0]) / length, (b[1] - a[1]) / length)
        n = (u[1], -u[0])
        lines.append(((a[0] + n[0] * distances[i], a[1] + n[1] * distances[i]), u))
    corners = []
    for i in range(count):
        (p1, d1), (p2, d2) = lines[i - 1], lines[i]
        cross = d1[0] * d2[1] - d1[1] * d2[0]
        if abs(cross) < 1e-6:
            corners.append(p2)
        else:
            t = ((p2[0] - p1[0]) * d2[1] - (p2[1] - p1[1]) * d2[0]) / cross
            corners.append((p1[0] + d1[0] * t, p1[1] + d1[1] * t))
    return corners


class WallAxis:
    """ A straight wall's reference line as the t axis and its left normal as the s axis, with the range of s
    its body covers, so a window or door can be placed on it. """

    def __init__(self, details: dict, body):
        self.beg = _xy(details["begCoordinate"])
        end = _xy(details["endCoordinate"])
        self.length = math.dist(self.beg, end)
        self.u = ((end[0] - self.beg[0]) / self.length, (end[1] - self.beg[1]) / self.length) \
            if self.length > EPSILON else (1.0, 0.0)
        self.n = (-self.u[1], self.u[0])
        self.straight = abs(float(details.get("arcAngle") or 0.0)) < EPSILON and self.length > EPSILON
        local = [self.local(p) for poly in polygons_of(body) for p in poly.exterior.coords]
        self.s_range = (min(p[1] for p in local), max(p[1] for p in local)) if local else (-0.15, 0.15)

    def local(self, p) -> tuple[float, float]:
        dx, dy = p[0] - self.beg[0], p[1] - self.beg[1]
        return dx * self.u[0] + dy * self.u[1], dx * self.n[0] + dy * self.n[1]

    def world(self, t: float, s: float) -> tuple[float, float]:
        return (self.beg[0] + self.u[0] * t + self.n[0] * s, self.beg[1] + self.u[1] * t + self.n[1] * s)


class Stopped(Exception):
    pass


# ---- reading the model ----

class ModelReader:
    """ Reads the zones and the elements around them, and finds for every zone what bounds it. The boundaries of a
    zone are found when they are first asked for (bounds), so only the rooms that are calculated cost time. """

    def __init__(self, progress, visible_only: bool = True):
        self.progress = progress
        self.visible_only = visible_only
        self.notes: list[str] = []
        self.stories: dict[int, dict] = {}
        self.zones: dict[str, dict] = {}
        self.walls: list[dict] = []
        self.slabs: list[dict] = []
        self.roofs: list[dict] = []
        self.openings: list[dict] = []
        self.meshes: list[dict] = []
        self.categories: dict[str, dict] = {}
        self.element_base: dict[str, str] = {}
        self.bases: dict[str, dict] = {}
        self.wall_thickness: dict[int, list[float]] = {}
        self.hidden_zones = 0
        self.skipped_openings = 0
        self.ignored: set[str] = set()
        self.analysed: set[str] = set()
        self.volumes: dict[str, float | None] = {}
        self.wall_tree = None
        self.slab_tree = None
        self.rooms: list[dict] = []
        self.room_tree = None
        self._openings_placed = False

    def _of_type(self, element_type: str, fields: list[str], visible: bool | None = None) -> list[dict]:
        """ The details of the elements of a type; with visible (the reader's default) only those that the layer
        combination and the renovation filter of the current view show. """
        visible = self.visible_only if visible is None else visible
        parameters = {"elementType": element_type}
        if visible:
            parameters["filters"] = ["IsVisibleByLayer", "IsVisibleByRenovation"]
        try:
            ids = run_tapir("GetElementsByType", parameters).get("elements", [])
            if visible and element_type == "Zone":
                every = run_tapir("GetElementsByType", {"elementType": "Zone"}).get("elements", [])
                self.hidden_zones = max(0, len(every) - len(ids))
        except ArchicadError as e:
            print(f"Cannot read the {element_type} elements: {e}")
            return []
        details = get_details_of_elements(ids, fields)
        return [{**d, "elementId": i["elementId"]} for i, d in zip(ids, details)
                if isinstance(d, dict) and "error" not in d]

    def read(self) -> None:
        steps = 9
        self.progress(_("Reading the stories..."), 0, steps)
        stories = sorted(run_tapir("GetStories").get("stories", []), key=lambda s: s["index"])
        for position, story in enumerate(stories):
            index = int(story["index"])
            following = stories[position + 1] if position + 1 < len(stories) else None
            self.stories[index] = {"index": index, "name": story.get("name") or f"{index}",
                                   "level": float(story.get("level", 0.0)),
                                   "next": float(following["level"]) if following else None}

        self.progress(_("Reading the zones..."), 1, steps)
        for detail in self._of_type("Zone", ["floorIndex", "details"]):
            self._add_zone(detail)
        self._read_categories()
        self._find_containers()
        self.progress(_("Reading the walls..."), 2, steps)
        for detail in self._of_type("Wall", ["floorIndex", "details", "floorPlanPolygons"]):
            self._add_wall(detail)
        self.progress(_("Reading the curtain walls..."), 3, steps)
        for detail in self._of_type("CurtainWall", ["floorIndex", "floorPlanPolygons"]):
            body = element_body(detail)
            if body is not None:
                self.walls.append({"guid": detail["elementId"]["guid"], "kind": "cw", "body": body,
                                   "floor": int(detail.get("floorIndex", 0)), "bottom": None, "top": None})
        self.progress(_("Reading the windows and doors..."), 4, steps)
        for kind in ("Window", "Door"):
            for detail in self._of_type(kind, ["floorIndex", "details"]):
                self._add_opening(kind.lower(), detail)
        self.progress(_("Reading the slabs and roofs..."), 5, steps)
        for detail in self._of_type("Slab", ["floorIndex", "details"]):
            self._add_slab(detail)
        for detail in self._of_type("Roof", ["floorIndex", "details"]):
            self._add_roof(detail)
        # a shell covering a room is its roof as well
        shells = self._of_type("Shell", ["floorIndex", "details", "floorPlanPolygons"])
        footprints = self._footprints([s["elementId"] for s in shells])
        for detail in shells:
            self._add_shell(detail, footprints.get(detail["elementId"]["guid"]))
        self.progress(_("Reading the terrain..."), 6, steps)
        # the terrain is often on a hidden layer: every mesh is read
        for detail in self._of_type("Mesh", ["floorIndex", "details"], visible=False):
            self._add_mesh(detail)
        self.progress(_("Reading the composites and building materials..."), 7, steps)
        self._read_constructions()
        self.progress(_("Finding the boundaries of the rooms..."), 8, steps)
        self._prepare()

    # -- elements --

    def _story_level(self, floor: int) -> float:
        return self.stories.get(floor, {}).get("level", 0.0)

    def _add_zone(self, detail: dict) -> None:
        d = detail.get("details") or {}
        polygon = make_polygon(read_ring(d.get("polygonOutline")),
                               [read_ring(h.get("polygonOutline")) for h in d.get("holes") or []])
        polygon = largest_polygon(polygon.simplify(0.005)) if polygon is not None else None
        if polygon is None or polygon.area < MIN_AREA:
            return
        floor = int(detail.get("floorIndex", 0))
        story = self.stories.get(floor, {})
        bottom = d.get("zCoordinate")
        bottom = float(bottom) if bottom is not None else story.get("level", 0.0) + float(d.get("bottomOffset") or 0.0)
        height = float(d.get("height") or 0.0)
        if height <= EPSILON:
            height = (story["next"] - story["level"]) if story.get("next") is not None else 2.5
        guid = detail["elementId"]["guid"]
        self.zones[guid] = {
            "guid": guid, "elementId": detail["elementId"], "number": str(d.get("numberStr", "")),
            "name": str(d.get("name", "")), "floor": floor, "polygon": orient(polygon, 1.0),
            "category": str((d.get("categoryAttributeId") or {}).get("guid") or "").lower(),
            "bottom": bottom, "height": height, "top": bottom + height, "area": polygon.area,
            "volume": polygon.area * height, "prismVolume": polygon.area * height, "volumeSource": "prism",
            "container": False, "pieces": [], "openings": [], "below": [], "above": [], "floorStack": [],
            "ceilingStack": [], "roof": None, "restBelow": 0.0, "restAbove": 0.0, "restBelowCovered": 0.0,
            "restAboveCovered": 0.0, "floorThickness": 0.0, "areaExt": polygon.area, "heightExt": height,
            "notes": [], "arcs": bool(d.get("polygonArcs")),
        }

    def _read_categories(self) -> None:
        try:
            attributes = run_tapir("GetAttributesByType", {"attributeType": "ZoneCategory"}).get("attributes", [])
        except ArchicadError as e:
            print(f"Cannot read the zone categories: {e}")
            return
        for a in attributes:
            guid = str((a.get("attributeId") or {}).get("guid") or "").lower()
            if guid:
                self.categories[guid] = {"name": str(a.get("name") or ""), "code": ""}
        if not self.categories:
            return
        try:
            answer = run_tapir("GetZoneCategories", {"attributeIds": [{"attributeId": {"guid": g}}
                                                                      for g in self.categories]})
            for guid, item in zip(list(self.categories), answer.get("zoneCategories", [])):
                if isinstance(item, dict) and "error" not in item:
                    self.categories[guid]["code"] = str(item.get("categoryCode") or "")
        except ArchicadError as e:
            print(f"Cannot read the codes of the zone categories: {e}")

    @staticmethod
    def _share_height(a: dict, b: dict) -> bool:
        overlap = min(a["top"], b["top"]) - max(a["bottom"], b["bottom"])
        return overlap >= min(SPAN_OVERLAP, 0.5 * min(a["height"], b["height"]))

    def _find_containers(self) -> None:
        """ Zones that hold other zones (a plot, the gross area of a building) are not rooms: they are suggested as
        ignored, so they are neither calculated nor taken as any room's neighbour. """
        zones = list(self.zones.values())
        if not zones:
            return
        tree = STRtree([z["polygon"] for z in zones])
        for zone in zones:
            inside = []
            for index in tree.query(zone["polygon"]):
                other = zones[int(index)]
                if other is zone or other["area"] >= 0.9 * zone["area"] or not self._share_height(zone, other):
                    continue
                if zone["polygon"].intersection(other["polygon"]).area >= 0.9 * other["area"]:
                    inside.append(other["polygon"])
            if len(inside) >= 2 and unary_union(inside).intersection(zone["polygon"]).area >= 0.25 * zone["area"]:
                zone["container"] = True

    def _base_of(self, guid: str, d: dict, thickness: float | None) -> str:
        """ The construction of a wall, slab or roof: its composite, its building material and thickness, or its
        profile. """
        structure = d.get("structureType")
        if structure == "Composite" and (d.get("compositeId") or {}).get("guid"):
            base = "comp:" + d["compositeId"]["guid"]
        elif structure == "Basic" and (d.get("buildingMaterialId") or {}).get("guid") and thickness:
            base = f"mat:{d['buildingMaterialId']['guid']}:{round(thickness * 1000)}"
        elif structure == "Profile" and (d.get("profileId") or {}).get("guid"):
            base = "profile:" + d["profileId"]["guid"]
        else:
            base = "unknown"
        self.element_base[guid] = base
        return base

    def _add_wall(self, detail: dict) -> None:
        d = detail.get("details") or {}
        guid = detail["elementId"]["guid"]
        floor = int(detail.get("floorIndex", 0))
        body = element_body(detail)
        thickness = float(d.get("begThickness") or 0.0)
        if body is None and "begCoordinate" in d and "endCoordinate" in d:
            beg, end = _xy(d["begCoordinate"]), _xy(d["endCoordinate"])
            length = math.dist(beg, end)
            if length > EPSILON:
                width = thickness or DEFAULT_WALL_THICKNESS
                body = LineString([beg, end]).buffer(width / 2.0, cap_style="flat")
        if body is None:
            return
        bottom = d.get("zCoordinate")
        bottom = float(bottom) if bottom is not None else self._story_level(floor) + float(d.get("bottomOffset") or 0.0)
        top = bottom + float(d.get("height") or 0.0)
        axis = WallAxis(d, body) if "begCoordinate" in d and "endCoordinate" in d else None
        self.walls.append({"guid": guid, "kind": "wall", "body": body, "floor": floor, "bottom": bottom, "top": top,
                           "axis": axis, "thickness": thickness})
        self._base_of(guid, d, thickness)

    def _add_opening(self, kind: str, detail: dict) -> None:
        d = detail.get("details") or {}
        owner = (d.get("ownerElementId") or {}).get("guid")
        width, height = float(d.get("width") or 0.0), float(d.get("height") or 0.0)
        if not owner or width <= EPSILON or height <= EPSILON or "centerOffset" not in d:
            return
        self.openings.append({"guid": detail["elementId"]["guid"], "kind": kind, "wall": owner,
                              "floor": int(detail.get("floorIndex", 0)), "center": float(d["centerOffset"]),
                              "area": width * height, "width": width, "height": height,
                              "libPart": str((d.get("libPart") or {}).get("name") or kind.title())})

    def _add_slab(self, detail: dict) -> None:
        d = detail.get("details") or {}
        polygon = make_polygon(read_ring(d.get("polygonOutline")),
                               [read_ring(h.get("polygonOutline")) for h in d.get("holes") or []])
        if polygon is None:
            return
        guid = detail["elementId"]["guid"]
        floor = int(detail.get("floorIndex", 0))
        thickness = float(d.get("thickness") or 0.0)
        reference = d.get("zCoordinate")
        reference = float(reference) if reference is not None else self._story_level(floor) + float(d.get("level") or 0.0)
        top = reference + float(d.get("offsetFromTop") or 0.0)
        self.slabs.append({"guid": guid, "kind": "slab", "polygon": polygon, "top": top, "bottom": top - thickness,
                           "thickness": thickness})
        self._base_of(guid, d, thickness)

    def _add_roof(self, detail: dict) -> None:
        d = detail.get("details") or {}
        outline = d.get("polygonOutline") or d.get("pivotPolygonOutline")
        polygon = make_polygon(read_ring(outline), [read_ring(h.get("polygonOutline")) for h in d.get("holes") or []])
        if polygon is None:
            return
        guid = detail["elementId"]["guid"]
        angle = d.get("angle")
        if not isinstance(angle, (int, float)):
            levels = d.get("levels") or []
            first = levels[0] if levels and isinstance(levels[0], dict) else {}
            angle = first.get("angle") if isinstance(first.get("angle"), (int, float)) else 0.0
        slope = 1.0 / math.cos(float(angle)) if abs(float(angle)) < math.radians(80) else 1.0
        thickness = float(d.get("thickness") or 0.0)
        self.roofs.append({"guid": guid, "kind": "roof", "polygon": polygon, "slope": slope, "thickness": thickness,
                           "pitch": math.degrees(float(angle))})
        self._base_of(guid, d, thickness)

    def _footprints(self, ids: list[dict]) -> dict[str, Polygon]:
        """ The plan view of the 3D bounding box of each element, by GUID. A shell over a hall lies above the floor
        plan cut plane, so it has no cut fill to take its outline from. """
        footprints = {}
        for chunk in batched(ids, 200):
            try:
                boxes = run_tapir("Get3DBoundingBoxes", {"elements": [{"elementId": i} for i in chunk]}).get(
                    "boundingBoxes3D", [])
            except ArchicadError as e:
                print(f"Cannot read the 3D bounding boxes: {e}")
                continue
            for element_id, item in zip(chunk, boxes):
                box = item.get("boundingBox3D") if isinstance(item, dict) else None
                if not box:
                    continue
                x0, y0, x1, y1 = (float(box[k]) for k in ("xMin", "yMin", "xMax", "yMax"))
                if x1 - x0 > EPSILON and y1 - y0 > EPSILON:
                    footprints[element_id["guid"]] = Polygon([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])
        return footprints

    def _add_shell(self, detail: dict, footprint: Polygon | None = None) -> None:
        """ A shell as a roof: the plan view of its 3D bounding box (its cut fill when that cannot be read), its
        thickness and construction. Its pitch is not read. """
        d = detail.get("details") or {}
        polygon = footprint
        if polygon is None:
            body = element_body(detail)
            polygon = largest_polygon(body) if body is not None else None
        if polygon is None:
            return
        guid = detail["elementId"]["guid"]
        thickness = float(d.get("thickness") or 0.0)
        self.roofs.append({"guid": guid, "kind": "shell", "polygon": polygon, "slope": 1.0, "thickness": thickness,
                           "pitch": 0.0})
        self._base_of(guid, d, thickness)

    def _add_mesh(self, detail: dict) -> None:
        """ A mesh as terrain: its outline (holes filled, as a building often stands in one) and its points at
        their project elevation: story level + mesh level + the point's z. """
        d = detail.get("details") or {}
        base = self._story_level(int(detail.get("floorIndex", 0))) + float(d.get("level") or 0.0)
        rings = [d.get("polygonCoordinates") or []] + [h.get("polygonCoordinates") or [] for h in d.get("holes") or []
                                                       if isinstance(h, dict)]
        rings += [s.get("coordinates") or [] for s in d.get("sublines") or [] if isinstance(s, dict)]
        points = [(float(p["x"]), float(p["y"]), base + float(p.get("z") or 0.0)) for ring in rings for p in ring
                  if isinstance(p, dict) and "x" in p and "y" in p]
        outline = make_polygon(read_ring(d.get("polygonCoordinates")))
        if outline is None or not points:
            return
        self.meshes.append({"guid": detail["elementId"]["guid"], "polygon": outline, "points": points})

    # -- constructions --

    @staticmethod
    def _unwrap(item: dict, key: str) -> dict:
        if isinstance(item, dict) and key in item and isinstance(item[key], dict):
            return item[key]
        return item if isinstance(item, dict) else {}

    def _read_constructions(self) -> None:
        composites = sorted({b.split(":")[1] for b in self.element_base.values() if b.startswith("comp:")})
        composite_data = {}
        for chunk in batched(composites, 200):
            try:
                answer = run_tapir("GetComposites", {"attributeIds": [{"attributeId": {"guid": g}} for g in chunk]})
            except ArchicadError as e:
                self.notes.append(_("The composites could not be read: {error}", error=e))
                break
            for guid, item in zip(chunk, answer.get("composites", [])):
                item = self._unwrap(item, "composite")
                if "error" not in item:
                    composite_data[guid] = item
        materials = {b.split(":")[1] for b in self.element_base.values() if b.startswith("mat:")}
        for item in composite_data.values():
            for skin in item.get("skins") or []:
                guid = ((skin.get("buildingMaterialId") or {}).get("attributeId") or {}).get("guid")
                if guid:
                    materials.add(guid)
        material_data = {}
        materials = sorted(materials)
        for chunk in batched(materials, 200):
            try:
                answer = run_tapir("GetBuildingMaterials",
                                   {"attributeIds": [{"attributeId": {"guid": g}} for g in chunk]})
            except ArchicadError as e:
                self.notes.append(_("The building materials could not be read: {error}", error=e))
                break
            for guid, item in zip(chunk, answer.get("buildingMaterials", [])):
                item = self._unwrap(item, "buildingMaterial")
                if "error" not in item:
                    material_data[guid] = item

        def layer(material_guid: str, thickness: float) -> tuple[float | None, str]:
            material = material_data.get(material_guid) or {}
            name = str(material.get("name") or "?")
            conductivity = material.get("thermalConductivity")
            if not isinstance(conductivity, (int, float)) or conductivity <= 0:
                return None, name
            return thickness / float(conductivity), name

        for base in set(self.element_base.values()):
            info = {"name": "", "r": None, "thickness": None, "layers": "", "note": ""}
            if base.startswith("comp:"):
                item = composite_data.get(base.split(":")[1]) or {}
                info["name"] = str(item.get("name") or _("Composite"))
                total, layers, missing = 0.0, [], []
                for skin in item.get("skins") or []:
                    thickness = float(skin.get("thickness") or 0.0)
                    guid = ((skin.get("buildingMaterialId") or {}).get("attributeId") or {}).get("guid")
                    r, name = layer(guid, thickness) if guid else (None, "?")
                    layers.append(f"{name} {fmt(thickness * 1000)} mm")
                    if r is None:
                        missing.append(name)
                    else:
                        total += r
                info["thickness"] = sum(float(s.get("thickness") or 0.0) for s in item.get("skins") or []) or None
                info["layers"] = ", ".join(layers)
                if item.get("skins") and not missing:
                    info["r"] = total
                elif missing:
                    info["note"] = _("no thermal conductivity: {materials}", materials=", ".join(sorted(set(missing))))
            elif base.startswith("mat:"):
                _kind, guid, millimetres = base.split(":")
                thickness = int(millimetres) / 1000.0
                r, name = layer(guid, thickness)
                info.update(name=f"{name} {millimetres} mm", r=r, thickness=thickness, layers=f"{name} {millimetres} mm")
                if r is None:
                    info["note"] = _("no thermal conductivity: {materials}", materials=name)
            elif base.startswith("profile:"):
                info["name"] = _("Complex profile")
                info["note"] = _("the layers of a complex profile are not read")
            else:
                info["name"] = _("Unknown construction")
            self.bases[base] = info

    def stack_base(self, elements: list[str]) -> str:
        """ The construction of elements that lie against each other (a wall and its lining, a slab with a screed
        or a plaster slab under it): one key, whose thermal resistance is the sum of theirs. A layer without a
        thermal conductivity is left out of the sum, unless it is the thickest. """
        keys = []
        for guid in elements:
            key = self.element_base.get(guid, "unknown")
            if key not in keys:
                keys.append(key)
        if len(keys) <= 1:
            return keys[0] if keys else "unknown"
        base = "+".join(keys)
        if base not in self.bases:
            infos = [self.bases.get(k) or {"name": _("Unknown construction"), "r": None, "thickness": None,
                                           "layers": "", "note": ""} for k in keys]
            thickest = max(range(len(infos)), key=lambda i: infos[i]["thickness"] or 0.0)
            left_out = [info["name"] for i, info in enumerate(infos) if info["r"] is None and i != thickest]
            r = None if infos[thickest]["r"] is None else sum(info["r"] or 0.0 for info in infos)
            notes = [info["note"] for info in infos if info["note"]]
            if left_out and r is not None:
                notes.append(_("left out of R, as it has no value: {names}", names=", ".join(left_out)))
            thickness = sum(info["thickness"] or 0.0 for info in infos) or None
            self.bases[base] = {"name": " + ".join(info["name"] for info in infos), "r": r, "thickness": thickness,
                                "layers": " | ".join(info["layers"] or info["name"] for info in infos),
                                "note": "; ".join(notes)}
        return base

    # -- terrain --

    def ground_level(self, zone: dict) -> float | None:
        """ The terrain's project elevation at a zone, from the largest mesh under it (at least four times its
        area, so a mesh used as a floor or a plinth does not count): the mesh points nearest to the zone, weighted
        by the inverse square of their distance. None when no such mesh is there. """
        if "groundLevel" in zone:
            return zone["groundLevel"]
        point = zone["polygon"].representative_point()
        under = [m for m in self.meshes if m["polygon"].area >= 4.0 * zone["area"] and m["polygon"].covers(point)]
        level = None
        # the ground stands near the room: from 3 m below its floor to 8 m above it; a mesh that gives another
        # level (a mesh at the wrong height) is not the terrain of this room
        floor = zone.get("bottom")
        for mesh in sorted(under, key=lambda m: -m["polygon"].area):
            nearest = sorted(mesh["points"], key=lambda p: (p[0] - point.x) ** 2 + (p[1] - point.y) ** 2)[:12]
            weights = [1.0 / max((p[0] - point.x) ** 2 + (p[1] - point.y) ** 2, 0.01) for p in nearest]
            candidate = sum(w * p[2] for w, p in zip(weights, nearest)) / sum(weights)
            if floor is None or floor - 3.0 <= candidate <= floor + 8.0:
                level = candidate
                break
        zone["groundLevel"] = level
        return level

    # -- volumes --

    def read_volumes(self, guids) -> None:
        """ Archicad's volume of the zones, which roofs and solid operations cut; the prism of the outline and
        the height stays where Archicad gives none, or not less than the prism. """
        wanted = [g for g in guids if g in self.zones and g not in self.volumes]
        for chunk in batched(wanted, 200):
            try:
                answer = run_tapir("GetQuantitiesOfElements", {
                    "elements": [{"elementId": self.zones[g]["elementId"]} for g in chunk],
                    "calculateInOneCall": True}).get("quantitiesOfElements", [])
            except ArchicadError as e:
                print(f"Cannot read the zone volumes: {e}")
                answer = []
            for guid, item in zip(chunk, answer + [{}] * (len(chunk) - len(answer))):
                volume = (item.get("quantities") or {}).get("volume") if isinstance(item, dict) else None
                self.volumes[guid] = float(volume) if isinstance(volume, (int, float)) else None
                zone = self.zones[guid]
                if self.volumes[guid] is not None and EPSILON < self.volumes[guid] < zone["prismVolume"] * 0.98:
                    zone["volume"] = self.volumes[guid]
                    zone["volumeSource"] = "model"

    # -- boundaries --

    def _prepare(self) -> None:
        bodies = [w["body"] for w in self.walls]
        self.wall_tree = STRtree(bodies) if bodies else None
        self.slab_tree = STRtree([s["polygon"] for s in self.slabs]) if self.slabs else None
        for wall in self.walls:
            if wall["kind"] == "wall" and wall["thickness"]:
                self.wall_thickness.setdefault(wall["floor"], []).append(wall["thickness"])
        self.set_ignored(self.ignored, force=True)
        axes = {w["guid"]: w.get("axis") for w in self.walls if w["kind"] == "wall"}
        skipped = sum(1 for o in self.openings if axes.get(o["wall"]) is None or not axes[o["wall"]].straight)
        if skipped:
            self.notes.append(_("{count} window(s) or door(s) in curved, polygonal or missing walls are not counted",
                                count=skipped))

    def set_ignored(self, ignored: set[str], force: bool = False) -> None:
        """ The zones that are not rooms; the boundaries are found again, as the neighbours change. """
        if not force and set(ignored) == self.ignored:
            return
        self.ignored = set(ignored)
        self.rooms = [z for z in self.zones.values() if z["guid"] not in self.ignored]
        self.room_tree = STRtree([z["polygon"] for z in self.rooms]) if self.rooms else None
        self.analysed = set()
        self._openings_placed = False

    def bounds(self, guid: str) -> dict:
        """ The zone with its boundaries found. """
        if not self._openings_placed:
            self._openings_placed = True
            self._place_openings()
        zone = self.zones[guid]
        if guid not in self.analysed:
            self.analysed.add(guid)
            zone["notes"] = []
            self._sides(zone)
            self._floors_and_ceilings(zone)
        return zone

    def _zones_at(self, point, span: dict | None = None, exclude=None) -> list[dict]:
        """ The rooms (not the ignored zones) that cover a point, the smallest first: where zones overlap, the
        smallest is the room. With span, only those that share enough of its height. """
        if self.room_tree is None:
            return []
        pt = Point(point)
        found = []
        for index in self.room_tree.query(pt):
            zone = self.rooms[int(index)]
            if zone is exclude or (span is not None and not self._share_height(zone, span)):
                continue
            if zone["polygon"].covers(pt):
                found.append(zone)
        return sorted(found, key=lambda z: z["area"])

    def _zone_at(self, point, span: dict | None = None, exclude=None) -> dict | None:
        found = self._zones_at(point, span, exclude)
        return found[0] if found else None

    def _spans(self, wall: dict, zone: dict) -> bool:
        if wall["kind"] == "cw":
            return wall["floor"] == zone["floor"]
        overlap = min(wall["top"], zone["top"]) - max(wall["bottom"], zone["bottom"])
        return overlap >= min(SPAN_OVERLAP, 0.5 * zone["height"])

    def _hit(self, p, n, zone: dict) -> dict | None:
        """ The walls or curtain walls behind a point of the zone outline, looking outwards: the first one and every
        one lying against it (a lining, a plaster wall, an insulation drawn as a wall of its own), and the room on
        the far side of the last. None when nothing is there; ambiguous when the probe runs along a wall. """
        start = (p[0] - n[0] * BACK, p[1] - n[1] * BACK)
        reach = REACH + MAX_WALL
        ray = LineString([start, (p[0] + n[0] * reach, p[1] + n[1] * reach)])
        pieces = []
        for index in self.wall_tree.query(ray):
            wall = self.walls[int(index)]
            if not self._spans(wall, zone):
                continue
            for piece in lines_of(wall["body"].intersection(ray)):
                ts = [(x - start[0]) * n[0] + (y - start[1]) * n[1] for x, y in piece.coords]
                t0, t1 = min(ts), max(ts)
                # a body the probe starts in runs along it (a wall meeting this one at a corner)
                if t1 - t0 < 0.01 or t1 <= BACK + 0.01 or t0 < 0.005:
                    continue
                pieces.append((t0, t1, wall))
        first = [x for x in pieces if x[0] <= BACK + NEAR]
        if not first:
            return None
        first.sort(key=lambda x: (round(abs(x[0] - BACK), 3), 0 if x[2]["kind"] == "wall" else 1))
        t0, t1, wall = first[0]
        if t1 - t0 > MAX_WALL:
            return {"ambiguous": True}
        stack, far = [wall], t1
        for s0, s1, other in sorted(pieces, key=lambda x: x[0]):
            if any(other is w for w in stack) or s1 <= far or s0 > far + CHAIN_GAP:
                continue
            if s1 - s0 > MAX_WALL or s1 - t0 > 1.5 * MAX_WALL:
                break
            stack.append(other)
            far = s1
        neighbour = None
        for probe in PROBES:
            q = (start[0] + n[0] * (far + probe), start[1] + n[1] * (far + probe))
            neighbour = self._zone_at(q, zone)
            if neighbour is not None:
                break
        if neighbour is zone:
            return {"ambiguous": True}
        cw = stack[0]["kind"] == "cw"
        elements = tuple(w["guid"] for w in stack if (w["kind"] == "cw") == cw)
        return {"element": stack[0]["guid"], "elements": elements, "kind": stack[0]["kind"],
                "neighbour": neighbour["guid"] if neighbour else None, "far": far - BACK,
                "mid": (t0 + far) / 2.0 - BACK}

    def _sides(self, zone: dict) -> None:
        polygon = zone["polygon"]
        rings = [polygon.exterior] + list(polygon.interiors)
        totals: dict[tuple, dict] = {}
        for ring_index, ring in enumerate(rings):
            points = list(ring.coords)[:-1]
            edges = []
            for i in range(len(points)):
                a, b = points[i], points[(i + 1) % len(points)]
                length = math.dist(a, b)
                if length < EPSILON:
                    edges.append((length, []))
                    continue
                u = ((b[0] - a[0]) / length, (b[1] - a[1]) / length)
                n = (u[1], -u[0])
                count = max(1, math.ceil(length / SAMPLE_STEP))
                piece = length / count
                hits = [self._hit((a[0] + u[0] * (k + 0.5) * piece, a[1] + u[1] * (k + 0.5) * piece), n, zone)
                        if self.wall_tree is not None else None for k in range(count)]
                found = [h for h in hits if h and not h.get("ambiguous")]
                if found:
                    common = Counter((h["elements"], h["neighbour"]) for h in found).most_common(1)[0][0]
                    fallback = next(h for h in found if (h["elements"], h["neighbour"]) == common)
                    samples = [h if h and not h.get("ambiguous") else fallback for h in hits]
                else:
                    middle = (a[0] + u[0] * length / 2 + n[0] * PROBES[0], a[1] + u[1] * length / 2 + n[1] * PROBES[0])
                    other = self._zone_at(middle, zone, exclude=zone)
                    if other is not None:
                        samples = [{"open": other["guid"]}] * count
                    else:
                        samples = [{"element": None, "elements": (), "kind": "unknown", "neighbour": None,
                                    "far": 0.0, "mid": 0.0}] * count
                edges.append((piece, samples))
            factors = [1.0] * len(edges)
            if ring_index == 0 and edges:
                factors = self._outer_outline(zone, points, edges)
            for (piece, samples), factor in zip(edges, factors):
                for s in samples:
                    if "open" in s:
                        continue
                    key = (s["elements"], s["kind"], s["neighbour"])
                    entry = totals.get(key)
                    if entry is None:
                        base = "cw" if s["kind"] == "cw" else \
                            self.stack_base(list(s["elements"])) if s["elements"] else "unknown"
                        entry = totals[key] = {"element": s["element"], "elements": s["elements"], "kind": s["kind"],
                                               "neighbour": s["neighbour"], "base": base, "length": 0.0,
                                               "lengthExt": 0.0}
                    entry["length"] += piece
                    entry["lengthExt"] += piece * factor
        zone["pieces"] = list(totals.values())
        if any(p["kind"] == "unknown" for p in zone["pieces"]):
            zone["notes"].append(_("parts of the outline have no wall or zone behind them; counted as outside"))
        if zone["arcs"]:
            zone["notes"].append(_("curved zone edges are taken as straight"))

    def _outer_outline(self, zone: dict, points: list, edges: list) -> list[float]:
        """ The outline moved to the outer faces of the exterior walls and to the axes of the walls between rooms:
        its area, and per edge the factor of its length. Where short edges (a pilaster, a niche, a reveal) make the
        moved edges cross, the outline is closed over them instead, and every edge gets the factor of the whole
        perimeter. """
        polygon = zone["polygon"]
        zone.pop("outerPolygon", None)
        distances = []
        for piece, samples in edges:
            weighted = [(s["far"] if s["neighbour"] is None else s["mid"]) for s in samples if "element" in s]
            distances.append(max(0.0, sum(weighted) / len(samples)) if samples and weighted else 0.0)
        holes = sum(Polygon(h).area for h in polygon.interiors)
        shell = Polygon(polygon.exterior)
        corners = offset_ring(points, distances)
        outer = Polygon(corners) if len(corners) >= 3 else None
        if outer is not None and outer.is_valid and polygon.area * 0.8 < outer.area < polygon.area * 3.0 \
                and outer.covers(shell.buffer(-0.01)):
            zone["areaExt"] = outer.area - holes
            zone["outerPolygon"] = outer
            factors = []
            for i in range(len(points)):
                old = math.dist(points[i], points[(i + 1) % len(points)])
                new = math.dist(corners[i], corners[(i + 1) % len(corners)])
                factors.append(min(2.0, max(0.5, new / old)) if old > EPSILON else 1.0)
            return factors
        # every edge as a band of its own depth outwards, closed over the notches between them
        bands = [shell]
        for i, distance in enumerate(distances):
            a, b = points[i], points[(i + 1) % len(points)]
            length = math.dist(a, b)
            if distance <= EPSILON or length < EPSILON:
                continue
            n = ((b[1] - a[1]) / length, -(b[0] - a[0]) / length)
            bands.append(Polygon([a, b, (b[0] + n[0] * distance, b[1] + n[1] * distance),
                                  (a[0] + n[0] * distance, a[1] + n[1] * distance)]))
        gap = max(distances + [0.0]) + 0.05
        outer = largest_polygon(unary_union(bands).buffer(gap, join_style="mitre").buffer(-gap, join_style="mitre"))
        if outer is None or not polygon.area * 0.8 < outer.area < polygon.area * 3.0:
            zone["areaExt"] = polygon.area
            zone["notes"].append(_("the external outline could not be built; internal lengths are used"))
            return [1.0] * len(edges)
        outer = Polygon(outer.exterior)
        zone["areaExt"] = outer.area - holes
        zone["outerPolygon"] = outer
        factor = min(2.0, max(0.5, outer.exterior.length / shell.exterior.length)) \
            if shell.exterior.length > EPSILON else 1.0
        return [factor] * len(edges)

    def _stack(self, zone: dict, upwards: bool) -> list[dict]:
        """ The slabs of the floor (downwards from the zone's bottom) or of the ceiling (upwards from its top): the
        nearest one, and every one lying against it, such as a screed, an insulation or a plaster slab drawn as a
        slab of its own. """
        if self.slab_tree is None:
            return []
        polygon = zone["polygon"]
        level = zone["top"] if upwards else zone["bottom"]
        candidates, overlap = [], {}
        for index in self.slab_tree.query(polygon):
            slab = self.slabs[int(index)]
            area = slab["polygon"].intersection(polygon).area
            if area >= 0.1 * zone["area"]:
                candidates.append(slab)
                overlap[id(slab)] = area

        def gap(slab):
            if slab["bottom"] - 0.05 <= level <= slab["top"] + 0.05:
                return 0.0
            return min(abs(level - slab["bottom"]), abs(level - slab["top"]))

        near = [s for s in candidates if gap(s) <= SLAB_TOLERANCE]
        if not near:
            return []
        first = min(near, key=lambda s: (gap(s), -overlap[id(s)]))
        stack = [first]
        edge = first["top"] if upwards else first["bottom"]
        for slab in sorted(candidates, key=lambda s: s["bottom"] if upwards else -s["top"]):
            if any(slab is s for s in stack):
                continue
            face = slab["bottom"] if upwards else slab["top"]
            if abs(face - edge) <= CHAIN_GAP and slab["thickness"] + sum(s["thickness"] for s in stack) <= MAX_WALL:
                stack.append(slab)
                edge = slab["top"] if upwards else slab["bottom"]
        return stack

    def _covered(self, zone: dict, geometry, level: float, upwards: bool) -> float:
        """ The area of a floor or ceiling part over (or under) which another slab lies within a storey's height,
        where rooms nearby stand on (or reach up to) that floor: a space with no zone of its own, such as a corridor
        among the rooms of the storey above, not outside air. An attic or a crawl space with no rooms at all stays
        outside. """
        if self.slab_tree is None or self.room_tree is None or geometry.is_empty:
            return 0.0
        occupied = False
        for index in self.room_tree.query(zone["polygon"].buffer(10.0)):
            other = self.rooms[int(index)]
            face = other["bottom"] if upwards else other["top"]
            if other is not zone and abs(face - level) <= SPAN_OVERLAP:
                occupied = True
                break
        if not occupied:
            return 0.0
        found = []
        for index in self.slab_tree.query(geometry):
            slab = self.slabs[int(index)]
            if (upwards and level + 0.05 < slab["bottom"] < level + 4.5) or \
                    (not upwards and level - 4.5 < slab["top"] < level - 0.05):
                found.append(slab["polygon"])
        return unary_union(found).intersection(geometry).area if found else 0.0

    def _floors_and_ceilings(self, zone: dict) -> None:
        """ The rooms above and below by their heights, not by the story index: the nearest first, each taking the
        part it covers; then the floor or ceiling area under the walls between them goes to the room it borders. """
        polygon = zone["polygon"]
        nearby = []
        if self.room_tree is not None:
            for index in self.room_tree.query(polygon.buffer(WALL_GAP)):
                other = self.rooms[int(index)]
                if other is not zone:
                    nearby.append(other)
        for key, upwards in (("above", True), ("below", False)):
            def gap_of(other):
                return other["bottom"] - zone["top"] if upwards else zone["bottom"] - other["top"]

            def beyond(other):
                return other["bottom"] > zone["bottom"] + 0.5 if upwards else other["top"] < zone["top"] - 0.5

            found = sorted((o for o in nearby if -SPAN_OVERLAP <= gap_of(o) <= STACK_GAP and beyond(o)),
                           key=lambda o: (abs(gap_of(o)), o["area"]))
            rest = polygon
            parts: dict[str, float] = {}
            for other in found:
                if rest.is_empty or not rest.intersects(other["polygon"]):
                    continue
                piece = rest.intersection(other["polygon"]).area
                if piece > EPSILON:
                    parts[other["guid"]] = parts.get(other["guid"], 0.0) + piece
                    rest = rest.difference(other["polygon"])
            for other in found:
                if rest.is_empty or rest.area <= MIN_AREA:
                    break
                band = other["polygon"].buffer(WALL_GAP, join_style="mitre")
                piece = rest.intersection(band).area
                if piece > EPSILON:
                    parts[other["guid"]] = parts.get(other["guid"], 0.0) + piece
                    rest = rest.difference(band)
            zone[key] = [(g, a) for g, a in parts.items() if a > MIN_AREA]
            stack = self._stack(zone, upwards)
            zone["ceilingStack" if upwards else "floorStack"] = stack
            rest_area = 0.0 if rest.is_empty else rest.area
            if upwards:
                edge = max((s["top"] for s in stack), default=zone["top"])
                zone["restAbove"] = rest_area
                zone["restAboveCovered"] = self._covered(zone, rest, edge, True) \
                    if stack and rest_area > MIN_AREA else 0.0
            else:
                edge = min((s["bottom"] for s in stack), default=zone["bottom"])
                zone["restBelow"] = rest_area
                zone["restBelowCovered"] = self._covered(zone, rest, edge, False) \
                    if stack and rest_area > MIN_AREA else 0.0
        zone["roof"] = None
        if not zone["ceilingStack"]:
            best = None
            for roof in self.roofs:
                if roof["polygon"].intersects(polygon):
                    overlap = roof["polygon"].intersection(polygon).area
                    # a shell wins a near tie: a tiled roof further up lies over it
                    score = overlap * (1.15 if roof["kind"] == "shell" else 1.0)
                    if overlap > 0.1 * zone["area"] and (best is None or score > best[0]):
                        best = (score, roof)
            zone["roof"] = best[1] if best else None
        # the external height runs from the room's floor to the top of its ceiling (level to level)
        ceiling = sum(s["thickness"] for s in zone["ceilingStack"]) if zone["ceilingStack"] else \
            (zone["roof"]["thickness"] if zone["roof"] else None)
        story = self.stories.get(zone["floor"], {})
        if ceiling is not None:
            zone["heightExt"] = zone["height"] + ceiling
        elif story.get("next") is not None and zone["height"] <= story["next"] - story["level"] <= zone["height"] + 1.5:
            zone["heightExt"] = story["next"] - story["level"]
        else:
            zone["heightExt"] = zone["height"]
        zone["floorThickness"] = sum(s["thickness"] for s in zone["floorStack"])

    def _place_openings(self) -> None:
        """ Each window and door to the rooms on its two sides: the smallest room that shares the wall's height,
        looked for a little beyond each face of its wall (further when a lining stands in front of it). """
        for zone in self.zones.values():
            zone["openings"] = []
        walls = {w["guid"]: w for w in self.walls if w["kind"] == "wall"}
        skipped = 0
        for opening in self.openings:
            wall = walls.get(opening["wall"])
            axis = wall.get("axis") if wall else None
            if axis is None or not axis.straight:
                skipped += 1
                continue
            low, high = axis.s_range
            span = {"bottom": wall["bottom"], "top": wall["top"], "height": max(wall["top"] - wall["bottom"], 0.1)}
            sides = []
            for s, sign in ((high, 1.0), (low, -1.0)):
                found = None
                for probe in PROBES:
                    found = self._zone_at(axis.world(opening["center"], s + sign * probe), span)
                    if found is not None:
                        break
                sides.append(found)
            if (sides[0] is None and sides[1] is None) or sides[0] is sides[1]:
                continue
            for this, other in ((sides[0], sides[1]), (sides[1], sides[0])):
                if this is not None:
                    this["openings"].append({**opening, "neighbour": other["guid"] if other else None})
        self.skipped_openings = skipped


# ---- the window ----

class RoomHeatLoad:
    def __init__(self):
        self.model: ModelReader | None = None
        self.project_name = "Untitled"
        self.data: dict = {"parameters": {}, "stories": {}, "rooms": {}, "constructions": {}, "scope": {},
                           "categories": {}, "uRead": {}}
        self.type_cache: dict[str, tuple[str, str]] = {}
        self.statuses: dict[str, str] = {}
        self.construction_rows: dict[str, dict] = {}
        self.results: list[dict] = []
        self.lines: list[dict] = []
        self.unheated_temperatures: dict[str, float] = {}
        self.properties: dict[str, dict] = {}
        self.readable_properties: dict[str, dict] = {}
        self.property_labels: dict[str, str] = {}
        self.u_lookup: dict[str, dict] = {}
        self.u_values: dict[str, dict[str, float | None]] = {}
        self.archicad_version = ""
        self.conformity: tuple[bool, list[str]] = (False, [])
        self.parameters_used: dict = {}
        self.totals: dict[str, dict] = {}
        self.building_total: dict = {}
        self.window = ScriptWindow(
            _("Room Heat Load (EN 12831-1)"),
            _("The design heat load of every heated room, taken from the zones and the elements around them. It "
              "asks only for what the model cannot tell. ") + _(DISCLAIMER),
            min_width=1180, min_height=760)
        self._build_body()
        self.window.add_button(_("Write to model..."), self.write_back)
        self.window.add_button(_("Export..."), self.export)
        self.window.add_button(_("Read model"), self.read_model)
        self.window.add_button(_("Calculate"), self.calculate, primary=True)

    # -- layout --

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(0, weight=1)
        self.notebook = ttk.Notebook(body)
        self.notebook.grid(row=0, column=0, sticky="nsew")
        self._build_project_tab()
        self._build_rooms_tab()
        self._build_constructions_tab()
        self._build_results_tab()

    def _build_project_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Project"))
        tab.columnconfigure(0, weight=1)
        tab.columnconfigure(1, weight=1)
        tab.rowconfigure(1, weight=1)

        method = ttk.LabelFrame(tab, text=_("Method"), padding=(10, 6))
        method.grid(row=0, column=0, sticky="new", padx=(0, 8))
        self.data_set = tk.StringVar(value=_(DATA_SETS["DE"]["label"]))
        self.measurement = tk.StringVar(value=_(MEASUREMENTS["external"]))
        self.ventilation = tk.StringVar(value=_(VENTILATION["natural"]))
        self.language = tk.StringVar(value=_(LANGUAGES["auto"]))
        self.ground_source = tk.StringVar(value=_(GROUND_SOURCES["terrain"]))
        rows = [(_("National data set"), self.data_set, [_(d["label"]) for d in DATA_SETS.values()]),
                (_("Measurement basis"), self.measurement, [_(m) for m in MEASUREMENTS.values()]),
                (_("Ventilation"), self.ventilation, [_(v) for v in VENTILATION.values()]),
                (_("Ground level"), self.ground_source, [_(v) for v in GROUND_SOURCES.values()]),
                (_("Language (from the next start)"), self.language, [_(v) for v in LANGUAGES.values()])]
        for row, (label, var, values) in enumerate(rows):
            ttk.Label(method, text=label).grid(row=row, column=0, sticky="w", pady=2)
            box = ttk.Combobox(method, textvariable=var, values=values, state="readonly", width=52)
            box.grid(row=row, column=1, sticky="w", padx=(8, 0), pady=2)
            box.bind("<<ComboboxSelected>>", lambda _e: self._inputs_changed())
        self.visible_only = tk.BooleanVar(value=True)
        ttk.Checkbutton(method, text=_("Read only the elements the current view shows (layer combination and "
                                       "renovation filter); applies to Read model"),
                        variable=self.visible_only).grid(row=len(rows), column=0, columnspan=2, sticky="w", pady=2)
        self.basis_note = ttk.Label(method, text="", style="Muted.TLabel", wraplength=520, justify="left")
        self.basis_note.grid(row=len(rows) + 1, column=0, columnspan=2, sticky="w", pady=(4, 0))

        scope = ttk.LabelFrame(tab, text=_("Rooms to calculate"), padding=(10, 6))
        scope.grid(row=0, column=1, sticky="new")
        self.scope = tk.StringVar(value="all")
        ttk.Radiobutton(scope, text=_("Every heated room of the model"), value="all", variable=self.scope,
                        command=self._inputs_changed).grid(row=0, column=0, columnspan=2, sticky="w")
        ttk.Radiobutton(scope, text=_("Only the picked zones (one building or part)"), value="selection",
                        variable=self.scope, command=self._inputs_changed).grid(row=1, column=0, sticky="w")
        ttk.Button(scope, text=_("Use selected zones"), command=self.window.guarded(self.take_scope)).grid(
            row=1, column=1, sticky="w", padx=(8, 0))
        self.scope_note = ttk.Label(scope, text="", style="Muted.TLabel", wraplength=480, justify="left")
        self.scope_note.grid(row=2, column=0, columnspan=2, sticky="w", pady=(4, 0))

        values = ttk.LabelFrame(tab, text=_("Inputs the model cannot tell"), padding=(10, 6))
        values.grid(row=1, column=0, sticky="nsew", padx=(0, 8), pady=(8, 0))
        self.parameter_vars: dict[str, tk.StringVar] = {}
        self.parameter_sources: dict[str, ttk.Label] = {}
        for row, parameter in enumerate(PARAMETERS):
            ttk.Label(values, text=_(parameter["label"])).grid(row=row, column=0, sticky="w", pady=1)
            var = tk.StringVar(value=fmt(parameter["default"], 2) if parameter["default"] is not None else "")
            var.trace_add("write", lambda *_a, key=parameter["key"]: self._show_parameter_source(key))
            self.parameter_vars[parameter["key"]] = var
            ttk.Entry(values, textvariable=var, width=8).grid(row=row, column=1, sticky="w", padx=(8, 0), pady=1)
            ttk.Label(values, text=parameter["unit"]).grid(row=row, column=2, sticky="w", padx=(4, 0))
            source = ttk.Label(values, text="", style="Muted.TLabel")
            source.grid(row=row, column=3, sticky="w", padx=(8, 0))
            self.parameter_sources[parameter["key"]] = source

        right = ttk.Frame(tab)
        right.grid(row=1, column=1, sticky="nsew", pady=(8, 0))
        right.columnconfigure(0, weight=1)
        right.rowconfigure(0, weight=1)
        right.rowconfigure(1, weight=1)
        categories = ttk.LabelFrame(right, text=_("Zone categories: what their zones are"), padding=(10, 6))
        categories.grid(row=0, column=0, sticky="nsew")
        categories.columnconfigure(0, weight=1)
        categories.rowconfigure(0, weight=1)
        self.category_tree = make_tree(categories, [("category", _("Zone category"), 190, "w"),
                                                    ("zones", _("Zones"), 60, "e"),
                                                    ("type", _("Type"), 230, "w")], height=5)
        self.category_tree.container.grid(row=0, column=0, sticky="nsew")
        self.category_tree.bind("<Double-1>", self._edit_category)
        ttk.Label(categories, text=_("Double-click Type to set it for every zone of the category (a room's own type "
                                     "still wins). Zones that hold other zones, such as a plot or the gross area of a "
                                     "building, are suggested as not a room."),
                  style="Muted.TLabel", wraplength=480, justify="left").grid(row=1, column=0, sticky="w", pady=(4, 0))
        stories = ttk.LabelFrame(right, text=_("Storeys: what is outside the rooms"), padding=(10, 6))
        stories.grid(row=1, column=0, sticky="nsew", pady=(8, 0))
        stories.columnconfigure(0, weight=1)
        stories.rowconfigure(0, weight=1)
        self.story_tree = make_tree(stories, [("story", _("Storey"), 160, "w"),
                                              ("walls", _("Exterior walls touch"), 150, "w"),
                                              ("floor", _("Floor with no room below"), 170, "w")], height=5)
        self.story_tree.container.grid(row=0, column=0, sticky="nsew")
        self.story_tree.bind("<Double-1>", self._edit_story)
        ttk.Label(stories, text=_("Double-click a value to change it. By the ground level: below the terrain (or the "
                                  "ground level input) the ground, above it outside air. A room with nothing behind "
                                  "its wall faces outside; unheated spaces need a zone of their own."),
                  style="Muted.TLabel", wraplength=480, justify="left").grid(row=1, column=0, sticky="w", pady=(4, 0))

    def _build_rooms_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Rooms"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        top = ttk.Frame(tab)
        top.grid(row=0, column=0, sticky="ew", pady=(0, 6))
        self.rooms_only_check = tk.BooleanVar(value=False)
        ttk.Checkbutton(top, text=_("Only rooms to check (new, changed or with a suggested type)"),
                        variable=self.rooms_only_check, command=self._show_rooms).pack(side="left")
        ttk.Label(top, text=_("Double-click Type, θint, n_min or f_RH to change it; empty it to go back to the "
                              "suggestion."), style="Muted.TLabel").pack(side="left", padx=(12, 0))
        self.room_tree = make_tree(tab, [("check", _("Check"), 70, "w"), ("story", _("Storey"), 110, "w"),
                                         ("number", _("No."), 60, "w"), ("name", _("Name"), 170, "w"),
                                         ("category", _("Zone category"), 130, "w"),
                                         ("type", _("Type"), 120, "w"), ("theta", "θint °C", 70, "e"),
                                         ("thetaSource", _("Source"), 150, "w"), ("nMin", "n_min 1/h", 70, "e"),
                                         ("fRH", "f_RH W/m²", 70, "e"), ("area", "A m²", 70, "e"),
                                         ("volume", "V m³", 70, "e"), ("notes", _("Notes"), 260, "w")], height=16)
        self.room_tree.container.grid(row=1, column=0, sticky="nsew")
        self.room_tree.tag_configure("check", foreground="#a15c00")
        self.room_tree.bind("<Double-1>", self._edit_room)

    def _build_constructions_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Constructions"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(2, weight=1)
        ttk.Label(tab, text=_("U-values by construction and what is behind it. Double-click Your U to enter a value "
                              "(for example from your licensed copy of the norm or a product data sheet); empty it to "
                              "go back to the derived or suggested one."), style="Muted.TLabel",
                  wraplength=1100, justify="left").grid(row=0, column=0, sticky="w", pady=(0, 6))
        source = ttk.LabelFrame(tab, text=_("U-values of windows, doors and curtain walls read per element from a "
                                            "property"), padding=(10, 6))
        source.grid(row=1, column=0, sticky="ew", pady=(0, 6))
        self.u_read_vars: dict[str, tk.StringVar] = {}
        self.u_read_boxes: list[ttk.Combobox] = []
        for column, part in enumerate(U_PROPERTY_PARTS):
            ttk.Label(source, text=_(PARTS[part])).grid(row=0, column=column * 2, sticky="w",
                                                        padx=(0 if column == 0 else 16, 0))
            var = tk.StringVar(value="")
            box = ttk.Combobox(source, textvariable=var, state="readonly", width=36)
            box.grid(row=0, column=column * 2 + 1, sticky="w", padx=(6, 0))
            box.bind("<<ComboboxSelected>>",
                     lambda _e, part=part: self.window.guarded(lambda: self._u_property_picked(part))())
            self.u_read_vars[part] = var
            self.u_read_boxes.append(box)
        self.u_read_note = ttk.Label(source, text="", style="Muted.TLabel", wraplength=1100, justify="left")
        self.u_read_note.grid(row=1, column=0, columnspan=6, sticky="w", pady=(4, 0))
        self.construction_tree = make_tree(tab, [("check", _("Check"), 60, "w"), ("part", _("Part"), 100, "w"),
                                                 ("use", _("Behind it"), 110, "w"), ("name", _("Construction"), 260, "w"),
                                                 ("r", "R m²K/W", 70, "e"), ("derived", _("Derived U"), 90, "e"),
                                                 ("entry", _("Your U"), 70, "e"), ("used", _("Used U"), 70, "e"),
                                                 ("source", _("Source"), 160, "w"), ("area", "A m²", 70, "e"),
                                                 ("note", _("Notes"), 240, "w")], height=14)
        self.construction_tree.container.grid(row=2, column=0, sticky="nsew")
        self.construction_tree.tag_configure("check", foreground="#a15c00")
        self.construction_tree.bind("<Double-1>", self._edit_construction)

    def _build_results_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Results"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        self.result_note = ttk.Label(tab, text=_("Press Calculate."), wraplength=1100, justify="left")
        self.result_note.grid(row=0, column=0, sticky="w", pady=(0, 6))
        columns = [("number", _("No."), 55, "w"), ("name", _("Name"), 150, "w"), ("story", _("Storey"), 90, "w"),
                   ("theta", "θint", 45, "e"), ("area", "A m²", 55, "e")]
        columns += [(c, _(CATEGORY_LABELS[c]), 75, "e") for c in CATEGORIES]
        columns += [("phiT", "Φ_T W", 65, "e"), ("phiV", "Φ_V W", 65, "e"), ("phiRH", "Φ_RH W", 60, "e"),
                    ("phiHL", "Φ_HL W", 70, "e"), ("specific", "W/m²", 55, "e")]
        self.result_tree = make_tree(tab, columns, height=14)
        self.result_tree.container.grid(row=1, column=0, sticky="nsew")
        bold = tkfont.nametofont("TkDefaultFont").copy()
        bold.configure(weight="bold")
        self.bold_font = bold
        self.result_tree.tag_configure("total", font=bold)
        self.result_tree.tag_configure("check", foreground="#a15c00")
        self.result_tree.bind("<Double-1>", lambda _e: self.window.guarded(self._select_result)())

        write = ttk.LabelFrame(tab, text=_("Write to model (only when you press Write to model)"), padding=(10, 6))
        write.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        self.write_targets: dict[str, tk.StringVar] = {}
        self.write_boxes: list[ttk.Combobox] = []
        for column, (key, label) in enumerate((("phiHL", _("Design heat load (W) to")),
                                               ("specific", _("Specific heat load (W/m²) to")),
                                               ("theta", _("Internal temperature (°C) to")))):
            ttk.Label(write, text=label).grid(row=0, column=column * 2, sticky="w", padx=(0 if column == 0 else 16, 0))
            var = tk.StringVar(value="")
            box = ttk.Combobox(write, textvariable=var, state="readonly", width=34)
            box.grid(row=0, column=column * 2 + 1, sticky="w", padx=(6, 0))
            self.write_targets[key] = var
            self.write_boxes.append(box)
        ttk.Label(write, text=_("Pick editable number or text properties of the zones (create them in the Property "
                                "Manager first). Leave a field empty to skip it."), style="Muted.TLabel").grid(
            row=1, column=0, columnspan=6, sticky="w", pady=(4, 0))

    # -- cell editing --

    def _edit_cell(self, tree, item: str, column: str, value: str, choices: list[str] | None, commit) -> None:
        bbox = tree.bbox(item, column)
        if not bbox:
            return
        x, y, width, height = bbox
        if choices:
            # a menu at the cell: a combobox would lose its focus to its own list and close
            menu = tk.Menu(tree, tearoff=False)
            for choice in choices:
                menu.add_command(label=("✓ " if choice == value else "   ") + choice,
                                 command=lambda c=choice: self.window.guarded(lambda: commit(c))())
            menu.tk_popup(tree.winfo_rootx() + x, tree.winfo_rooty() + y + height)
            return
        widget = ttk.Entry(tree)
        widget.insert(0, value)
        widget.select_range(0, "end")
        widget.place(x=x, y=y, width=max(width, 90), height=height)
        widget.focus_set()
        done = [False]

        def finish(_event=None):
            if done[0]:
                return "break"
            done[0] = True
            text = widget.get()
            widget.destroy()
            self.window.guarded(lambda: commit(text))()
            return "break"

        def cancel(_event=None):
            if not done[0]:
                done[0] = True
                widget.destroy()
            return "break"

        widget.bind("<Return>", finish)
        widget.bind("<KP_Enter>", finish)
        widget.bind("<Escape>", cancel)
        widget.bind("<FocusOut>", finish)

    @staticmethod
    def _clicked(tree, event) -> tuple[str, str] | None:
        item = tree.identify_row(event.y)
        column = tree.identify_column(event.x)
        if not item or not column.startswith("#"):
            return None
        index = int(column[1:]) - 1
        columns = tree["columns"]
        return (item, columns[index]) if 0 <= index < len(columns) else None

    # -- start --

    def load(self) -> None:
        with self.window.busy(_("Reading the project...")):
            try:
                info = run_command("GetProductInfo")
                self.archicad_version = f"Archicad {info.get('version', '')} {info.get('languageCode', '')} " \
                                        f"({info.get('buildNumber', '')})"
            except ArchicadError:
                self.archicad_version = "Archicad"
            try:
                project = run_tapir("GetProjectInfo")
                self.project_name = "Untitled" if project.get("isUntitled") else \
                    str(project.get("projectName") or "Untitled")
            except ArchicadError:
                self.project_name = "Untitled"
            self._load_properties()
            self._lookup_u_properties()
        self._load_data()
        self._apply_u_properties()
        self.read_model()

    def _load_properties(self) -> None:
        try:
            properties = run_tapir("GetAllProperties").get("properties", [])
        except ArchicadError as e:
            print(f"No properties: {e}")
            properties = []
        self.properties, self.readable_properties, self.property_labels = {}, {}, {}
        for p in properties:
            if "propertyId" not in p:
                continue
            if p.get("propertyValueType") not in ("Real", "Integer", "String"):
                continue
            if p.get("propertyCollectionType", "Single") != "Single":
                continue
            label = f"{p.get('propertyGroupName', '')} / {p.get('propertyName', '')}"
            target = {"id": p["propertyId"], "type": p.get("propertyValueType"),
                      "group": str(p.get("propertyGroupName") or "")}
            # every number or text property can hold a U-value; only editable ones can be written to
            self.readable_properties[label] = target
            self.property_labels[str((p["propertyId"] or {}).get("guid") or "").lower()] = label
            if p.get("propertyIsEditable"):
                self.properties[label] = target
        names = [""] + sorted(self.properties, key=str.lower)
        for box in self.write_boxes:
            box.configure(values=names)
        readable = [""] + sorted(self.readable_properties, key=str.lower)
        for box in self.u_read_boxes:
            box.configure(values=readable)

    # -- U-values read per element --

    def _lookup_u_properties(self) -> None:
        """ The property each part's U-value is read from when you have not picked one, looked up by its name with
        ResolveNames, never guessed: exactly one property of that name (of the part's group, such as
        Pset_WindowCommon, when there are several) is preselected; several of them, or only close matches, are offered
        for you to pick; with none, nothing is read. """
        self.u_lookup = {}
        try:
            results = run_tapir("ResolveNames", {"names": [{"name": name, "kind": "Property"}
                                                           for name in U_PROPERTY_NAMES]}).get("results", [])
        except ArchicadError as e:
            print(f"Cannot look up the U-value properties: {e}")
            return
        found, close = [], []
        for result in results:
            if not isinstance(result, dict):
                continue
            for key, labels in (("found", found), ("closeMatches", close)):
                for match in result.get(key) or []:
                    guid = str(((match or {}).get("propertyId") or {}).get("guid") or "").lower()
                    label = self.property_labels.get(guid)
                    if label and label not in found and label not in labels:
                        labels.append(label)
        close = [label for label in close if label not in found]
        for part in U_PROPERTY_PARTS:
            group_of = {label: self.readable_properties[label]["group"] for label in found}
            own = [label for label in found if U_PROPERTY_GROUPS[part].search(group_of[label])]
            # a property whose group names another part (Pset_DoorCommon) is not this part's
            neutral = [label for label in found if not any(U_PROPERTY_GROUPS[other].search(group_of[label])
                                                           for other in U_PROPERTY_PARTS)]
            candidates = own or neutral
            pick = candidates[0] if len(candidates) == 1 else ""
            self.u_lookup[part] = {"pick": pick, "offer": [] if pick else (candidates or found or close),
                                   "close": not found}

    def _apply_u_properties(self) -> None:
        """ Your pick for each part, else the property the lookup found. """
        for part, var in self.u_read_vars.items():
            saved = self.data["uRead"].get(part)
            if isinstance(saved, str):
                var.set(saved if saved in self.readable_properties else "")
            else:
                var.set((self.u_lookup.get(part) or {}).get("pick", ""))
        self._show_u_note()

    def _u_property_picked(self, part: str) -> None:
        self.data["uRead"][part] = self.u_read_vars[part].get()
        self.save_data()
        if self.model is not None:
            with self.window.busy(_("Reading the U-values of the windows, doors and curtain walls...")):
                self._read_u_values()
            self._collect_constructions()
        self._show_u_note()

    def _u_elements(self, part: str) -> list[str]:
        if self.model is None:
            return []
        if part == "glazing":
            guids = [w["guid"] for w in self.model.walls if w["kind"] == "cw"]
        else:
            guids = [o["guid"] for o in self.model.openings if o["kind"] == part]
        return list(dict.fromkeys(guids))

    def _read_u_values(self) -> None:
        """ The U-value of every window, door and curtain wall from the property picked for its part. """
        self.u_values = {}
        for part, var in self.u_read_vars.items():
            target = self.readable_properties.get(var.get())
            if target is None:
                continue
            values: dict[str, float | None] = {}
            guids = self._u_elements(part)
            for chunk in batched(guids, 200):
                try:
                    answer = run_tapir("GetPropertyValuesOfElements", {
                        "elements": [{"elementId": {"guid": g}} for g in chunk],
                        "properties": [{"propertyId": target["id"]}], "useSIUnits": True}).get(
                        "propertyValuesForElements", [])
                except ArchicadError as e:
                    print(f"Cannot read {var.get()}: {e}")
                    answer = []
                answer = answer + [{}] * (len(chunk) - len(answer))
                for guid, entry in zip(chunk, answer):
                    values[guid] = property_u(entry)
            self.u_values[part] = values

    def _model_u(self, part: str, guid: str | None) -> float | None:
        return (self.u_values.get(part) or {}).get(guid) if guid else None

    def _show_u_note(self) -> None:
        names = " / ".join(U_PROPERTY_NAMES)
        lines = []
        for part in U_PROPERTY_PARTS:
            label = self.u_read_vars[part].get()
            name = _(PARTS[part])
            if label:
                values = self.u_values.get(part)
                if values is not None and values:
                    lines.append(_("{part}: {count} of {total} have a U-value in {property}; the others fall back to "
                                   "your entry for their library part (or for all curtain walls), else the suggestion "
                                   "(U?).", part=name, count=sum(1 for v in values.values() if v is not None),
                                   total=len(values), property=label))
                elif not isinstance(self.data["uRead"].get(part), str):
                    lines.append(_("{part}: {property} found by its name.", part=name, property=label))
                continue
            lookup = self.u_lookup.get(part)
            saved = self.data["uRead"].get(part)
            if isinstance(saved, str) or lookup is None:
                continue
            if lookup["offer"] and lookup["close"]:
                lines.append(_("{part}: no property is named {names}; close: {labels}. Pick one if it holds the "
                               "U-value.", part=name, names=names, labels=", ".join(lookup["offer"][:5])))
            elif lookup["offer"]:
                lines.append(_("{part}: no single property named {names} is clearly for it ({labels}); pick the one "
                               "to read.", part=name, names=names, labels=", ".join(lookup["offer"][:5])))
            else:
                lines.append(_("{part}: this project has no property named {names}; no U-values are read. Pick a "
                               "property if one holds them.", part=name, names=names))
        self.u_read_note.configure(text=" ".join(lines) or _(
            "Pick a number or text property to read each element's U-value from; leave it empty to use one value per "
            "library part (curtain walls: one value)."))

    # -- saved entries --

    def _data_file(self) -> Path:
        name = re.sub(r"[^\w\- ]+", "_", self.project_name).strip() or "Untitled"
        return settings_folder() / "RoomHeatLoad" / f"{name}.json"

    def _load_data(self) -> None:
        try:
            with open(self._data_file(), encoding="utf-8") as file:
                data = json.load(file)
        except (OSError, ValueError):
            data = {}
        if isinstance(data, dict):
            for key in self.data:
                if isinstance(data.get(key), dict):
                    self.data[key] = data[key]
        for key, var in self.parameter_vars.items():
            value = self.data["parameters"].get(key)
            if isinstance(value, str):
                var.set(value)
        method = data.get("method") if isinstance(data, dict) and isinstance(data.get("method"), dict) else {}
        if method.get("dataSet") in DATA_SETS:
            self.data_set.set(_(DATA_SETS[method["dataSet"]]["label"]))
        if method.get("measurement") in MEASUREMENTS:
            self.measurement.set(_(MEASUREMENTS[method["measurement"]]))
        if method.get("ventilation") in VENTILATION:
            self.ventilation.set(_(VENTILATION[method["ventilation"]]))
        if method.get("ground") in GROUND_SOURCES:
            self.ground_source.set(_(GROUND_SOURCES[method["ground"]]))
        if isinstance(method.get("visibleOnly"), bool):
            self.visible_only.set(method["visibleOnly"])
        for name, var in self.write_targets.items():
            target = (data.get("write") or {}).get(name) if isinstance(data, dict) else None
            if isinstance(target, str) and target in self.properties:
                var.set(target)
        if self.data["scope"].get("mode") in ("all", "selection"):
            self.scope.set(self.data["scope"]["mode"])
        language = read_global_settings().get("language")
        if language in LANGUAGES:
            self.language.set(_(LANGUAGES[language]))
        for key in self.parameter_vars:
            self._show_parameter_source(key)

    def save_data(self) -> None:
        self.data["parameters"] = {key: var.get() for key, var in self.parameter_vars.items()}
        self.data["method"] = {"dataSet": self._data_set(), "measurement": self._measurement(),
                               "ventilation": self._ventilation(), "ground": self._ground_source(),
                               "visibleOnly": bool(self.visible_only.get())}
        self.data["scope"]["mode"] = self.scope.get()
        self.data["write"] = {name: var.get() for name, var in self.write_targets.items()}
        path = self._data_file()
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            with open(path, "w", encoding="utf-8") as file:
                json.dump(self.data, file, indent=1, ensure_ascii=False)
        except OSError as e:
            print(f"Cannot save the entries to {path}: {e}")
        language = next((key for key, label in LANGUAGES.items() if _(label) == self.language.get()), "auto")
        write_global_settings({"language": language})

    # -- reading the choices --

    def _data_set(self) -> str:
        return next((key for key, d in DATA_SETS.items() if _(d["label"]) == self.data_set.get()), "DE")

    def _measurement(self) -> str:
        return next((key for key, label in MEASUREMENTS.items() if _(label) == self.measurement.get()), "external")

    def _ventilation(self) -> str:
        return next((key for key, label in VENTILATION.items() if _(label) == self.ventilation.get()), "natural")

    def _ground_source(self) -> str:
        return next((key for key, label in GROUND_SOURCES.items() if _(label) == self.ground_source.get()), "terrain")

    def _ground_level(self, zone: dict) -> tuple[float, str]:
        """ The ground level at a room: the terrain mesh's, or the project input. """
        if self._ground_source() == "terrain" and self.model is not None:
            level = self.model.ground_level(zone)
            if level is not None:
                return level, "model"
        value, source, _ref = self._parameter("groundLevel")
        return value or 0.0, source

    def _parameter(self, key: str) -> tuple[float | None, str, str]:
        """ The value of a project input, where it comes from and its reference. """
        parameter = PARAMETER_BY_KEY[key]
        value = parse_number(self.parameter_vars[key].get())
        default = parameter["default"]
        if value is None:
            return None, "missing", _(parameter["ref"])
        if default is not None and abs(value - default) < 1e-9:
            return value, parameter["kind"], _(parameter["ref"])
        return value, "entry", ""

    def _show_parameter_source(self, key: str) -> None:
        value, source, ref = self._parameter(key)
        text = _(SOURCES[source]) + (f": {ref}" if ref else "")
        if source == "missing" and PARAMETER_BY_KEY[key]["default"] is None:
            text = _("required: ") + ref
        self.parameter_sources[key].configure(text=text, foreground="#c62828" if source == "missing" else "#777777")

    def _inputs_changed(self) -> None:
        data_set = DATA_SETS[self._data_set()]
        required = data_set["measurement"]
        text = _("Measurement basis of the report: {basis}.", basis=_(MEASUREMENTS[self._measurement()]))
        if required and required != self._measurement():
            text += " " + _("The data set requires {basis}; the result does not follow it.",
                            basis=_(MEASUREMENTS[required]))
        self.basis_note.configure(text=text)
        picked = self.data["scope"].get("guids") or []
        self.scope_note.configure(text=_("{count} zone(s) picked. Rooms outside the picked ones still count as "
                                         "neighbours.", count=len(picked)))
        if self.model is not None:
            self._collect_constructions()

    # -- reading the model --

    def _progress(self, text: str, done: int = 0, total: int = 0) -> None:
        self.window.set_status(text)
        self.window.root.update()
        if show_progress(text, done, total):
            raise Stopped()

    def read_model(self) -> None:
        reader = ModelReader(self._progress, bool(self.visible_only.get()))
        try:
            with self.window.busy(_("Reading the model...")):
                reader.read()
        except Stopped:
            self.window.set_status(_("Stopped."), "warning")
            return
        finally:
            end_progress()
        self.model = reader
        with self.window.busy(_("Reading the U-values of the windows, doors and curtain walls...")):
            self._read_u_values()
        self._show_u_note()
        self._types_changed(collect=False)
        self._prepare_rooms()
        self._show_stories()
        self._show_categories()
        self._inputs_changed()
        self._show_rooms()
        heated = sum(1 for g in self.model.zones if self._room_type(g)[0] == "heated")
        ignored = len(self.model.ignored)
        to_check = sum(1 for g in self.model.zones if self.statuses.get(g))
        message = _("{zones} zone(s) read, {heated} heated. ", zones=len(self.model.zones), heated=heated)
        if self.model.hidden_zones:
            message += _("{count} zone(s) the current view hides are left out. ", count=self.model.hidden_zones)
        if ignored:
            message += _("{count} zone(s) are not rooms (plot, gross area) and are ignored. ", count=ignored)
        if to_check:
            message += _("{count} room(s) are new or changed: see the Rooms tab. ", count=to_check)
        if self.model.notes:
            message += _("Note: ") + "; ".join(self.model.notes) + "."
        if not self.model.zones:
            self.window.set_status(_("The model has no zones. Every room needs a zone."), "warning")
            return
        self.window.set_status(message, "warning" if to_check or self.model.notes else "ok")

    def _prepare_rooms(self) -> None:
        """ Which rooms are new or changed since the last calculation. """
        self.statuses = {}
        rooms = self.data["rooms"]
        for guid, zone in self.model.zones.items():
            saved = rooms.get(guid)
            if not isinstance(saved, dict):
                self.statuses[guid] = "new"
                continue
            snapshot = saved.get("snapshot") or {}
            area, volume = snapshot.get("area"), snapshot.get("volume")
            if not isinstance(area, (int, float)) or not isinstance(volume, (int, float)) or \
                    abs(area - zone["area"]) > max(0.05, 0.005 * zone["area"]) or \
                    abs(volume - zone["prismVolume"]) > max(0.1, 0.005 * zone["prismVolume"]) or \
                    snapshot.get("name") != zone["name"]:
                self.statuses[guid] = "changed"

    def _show_stories(self) -> None:
        tree = self.story_tree
        tree.delete(*tree.get_children())
        for index in sorted(self.model.stories, reverse=True):
            settings = self._story(index)
            tree.insert("", "end", iid=str(index), values=(
                f"{index}. {self.model.stories[index]['name']}", _(STORY_WALLS[settings["walls"]]),
                _(STORY_FLOOR[settings["floor"]])))

    def _story(self, index: int) -> dict:
        """ What touches the exterior walls and the floors with no room below on a storey: your choice, else the
        ground below the ground level and outside air above it, room by room. """
        saved = self.data["stories"].get(str(index)) or {}
        walls = saved.get("walls") if saved.get("walls") in STORY_WALLS else "auto"
        floor = saved.get("floor") if saved.get("floor") in STORY_FLOOR else "auto"
        return {"walls": walls, "floor": floor}

    def _edit_story(self, event) -> None:
        clicked = self._clicked(self.story_tree, event)
        if not clicked or clicked[1] not in ("walls", "floor"):
            return
        item, column = clicked
        options = STORY_WALLS if column == "walls" else STORY_FLOOR
        current = _(options[self._story(int(item))[column]])

        def commit(text: str) -> None:
            key = next((k for k, label in options.items() if _(label) == text), None)
            if key is None:
                return
            self.data["stories"].setdefault(item, {})[column] = key
            self.save_data()
            self._show_stories()
            self._collect_constructions()

        self._edit_cell(self.story_tree, item, column, current, [_(v) for v in options.values()], commit)

    # -- rooms --

    def _room_type(self, guid: str) -> tuple[str, str]:
        """ What a zone is: your entry for the room, else your entry for its zone category, else a suggestion
        (a zone holding other zones is not a room; else by the words of its name and its category's name). """
        if guid in self.type_cache:
            return self.type_cache[guid]
        result = self._find_room_type(guid)
        self.type_cache[guid] = result
        return result

    def _find_room_type(self, guid: str) -> tuple[str, str]:
        saved = (self.data["rooms"].get(guid) or {}).get("type")
        if saved in ROOM_TYPES:
            return saved, "entry"
        zone = self.model.zones.get(guid) if self.model else None
        if zone is None:
            return "heated", "suggested"
        by_category = (self.data["categories"].get(zone["category"]) or {}).get("type")
        if by_category in ROOM_TYPES:
            return by_category, "category"
        if zone["container"]:
            return "ignore", "suggested"
        category = (self.model.categories.get(zone["category"]) or {}).get("name", "")
        for text in (zone["name"], category):
            if OUTSIDE_ROOMS.search(text):
                return "outside", "suggested"
            if UNHEATED_ROOMS.search(text):
                return "unheated", "suggested"
        return "heated", "suggested"

    def _types_changed(self, collect: bool = True) -> None:
        """ After a type changed: the ignored zones are no rooms, so the boundaries are found again. """
        self.type_cache = {}
        if self.model is None:
            return
        self.model.set_ignored({g for g in self.model.zones if self._room_type(g)[0] == "ignore"})
        if collect:
            self._collect_constructions()

    def _category_name(self, zone: dict) -> str:
        category = self.model.categories.get(zone["category"]) if self.model else None
        if not category:
            return ""
        return f"{category['code']} {category['name']}".strip() if category.get("code") else category["name"]

    def _show_categories(self) -> None:
        tree = self.category_tree
        tree.delete(*tree.get_children())
        counts = Counter(z["category"] for z in self.model.zones.values())
        for guid in sorted(counts, key=lambda g: self._category_name({"category": g}).lower()):
            saved = (self.data["categories"].get(guid) or {}).get("type")
            text = _(ROOM_TYPES[saved]) if saved in ROOM_TYPES else _("per zone (suggested)")
            tree.insert("", "end", iid=guid or "-", values=(self._category_name({"category": guid}) or "–",
                                                            counts[guid], text))

    def _edit_category(self, event) -> None:
        clicked = self._clicked(self.category_tree, event)
        if not clicked or clicked[1] != "type" or clicked[0] == "-":
            return
        guid = clicked[0]
        options = {"": _("per zone (suggested)"), **{k: _(v) for k, v in ROOM_TYPES.items()}}
        saved = (self.data["categories"].get(guid) or {}).get("type") or ""

        def commit(text: str) -> None:
            key = next((k for k, label in options.items() if label == text), None)
            if key is None:
                return
            entry = self.data["categories"].setdefault(guid, {})
            if key:
                entry["type"] = key
            else:
                entry.pop("type", None)
            self.save_data()
            self._types_changed()
            self._show_categories()
            self._show_rooms()

        self._edit_cell(self.category_tree, guid, "type", options.get(saved, ""), list(options.values()), commit)

    def _room_value(self, guid: str, key: str) -> tuple[float | None, str, str]:
        """ θint, n_min or f_RH of a room: your entry, else the derived or suggested value. """
        entry = parse_number((self.data["rooms"].get(guid) or {}).get(key))
        if entry is not None:
            return entry, "entry", ""
        if key == "theta":
            kind = self._room_type(guid)[0]
            if kind == "unheated":
                if guid in self.unheated_temperatures:
                    return self.unheated_temperatures[guid], "derived", _("heat balance of the unheated room")
                return None, "derived", _("worked out by Calculate")
            if kind in ("outside", "ignore"):
                return None, "model", ""
            name = self.model.zones[guid]["name"]
            return (24.0 if WARM_ROOMS.search(name) else 20.0), "suggested", _(ROOM_TEMPERATURE_REF)
        value, source, ref = self._parameter("nMin" if key == "nMin" else "fRH")
        return value, source, _("project default")

    def _room_rows(self) -> list[str]:
        zones = self.model.zones
        order = sorted(zones, key=lambda g: (-zones[g]["floor"], zones[g]["number"], zones[g]["name"]))
        if self.rooms_only_check.get():
            order = [g for g in order if self.statuses.get(g) or self._room_type(g)[1] == "suggested"
                     and self._room_type(g)[0] != "heated"]
        return order

    def _show_rooms(self) -> None:
        if self.model is None:
            return
        tree = self.room_tree
        tree.delete(*tree.get_children())
        for guid in self._room_rows():
            zone = self.model.zones[guid]
            kind, kind_source = self._room_type(guid)
            theta, theta_source, _ref = self._room_value(guid, "theta")
            n_min, _s, _r = self._room_value(guid, "nMin")
            f_rh, _s, _r = self._room_value(guid, "fRH")
            check = _(self.statuses[guid]) if self.statuses.get(guid) else ""
            if kind_source == "suggested" and kind != "heated":
                check = check or _("type?")
            type_text = _(ROOM_TYPES[kind]) + ("*" if kind_source == "suggested" else "")
            room = kind not in ("outside", "ignore")
            tree.insert("", "end", iid=guid, tags=("check",) if check else (), values=(
                check, self.model.stories.get(zone["floor"], {}).get("name", zone["floor"]), zone["number"],
                zone["name"], self._category_name(zone), type_text, fmt(theta, 1) if room else "",
                _(SOURCES[theta_source]) if room else "", fmt(n_min, 2) if room else "",
                fmt(f_rh, 1) if kind == "heated" else "", fmt(zone["area"], 2), fmt(zone["volume"], 2),
                "; ".join(zone["notes"])))

    def _edit_room(self, event) -> None:
        clicked = self._clicked(self.room_tree, event)
        if not clicked or clicked[1] not in ("type", "theta", "nMin", "fRH"):
            return
        guid, column = clicked
        room = self.data["rooms"].setdefault(guid, {})
        if column == "type":
            current = _(ROOM_TYPES[self._room_type(guid)[0]])

            def commit_type(text: str) -> None:
                key = next((k for k, label in ROOM_TYPES.items() if _(label) == text), None)
                if key:
                    room["type"] = key
                    self.save_data()
                    self._types_changed()
                    self._show_rooms()

            self._edit_cell(self.room_tree, guid, column, current, [_(v) for v in ROOM_TYPES.values()], commit_type)
            return
        current = room.get(column) or ""

        def commit_value(text: str) -> None:
            text = text.strip()
            if text and parse_number(text) is None:
                self.window.set_status(_("Enter a number, or nothing to use the suggestion."), "warning")
                return
            if text:
                room[column] = text
            else:
                room.pop(column, None)
            self.save_data()
            self._show_rooms()

        self._edit_cell(self.room_tree, guid, column, current, None, commit_value)

    def take_scope(self) -> None:
        selected = run_tapir("GetSelectedElements").get("elements", [])
        guids = [e["elementId"]["guid"] for e in selected if self.model and e["elementId"]["guid"] in self.model.zones]
        if not guids:
            self.window.set_status(_("Select the zones of the building or part in Archicad first."), "warning")
            return
        self.data["scope"]["guids"] = guids
        self.scope.set("selection")
        self.save_data()
        self._inputs_changed()
        self.window.set_status(_("{count} zone(s) picked.", count=len(guids)), "ok")

    # -- boundaries and constructions --

    def _is_room(self, guid: str | None) -> bool:
        """ Whether a neighbour is a room with a temperature (heated or unheated), not outside or ignored. """
        return bool(guid) and guid in self.model.zones and self._room_type(guid)[0] in ("heated", "unheated")

    def _boundaries(self, guid: str) -> list[dict]:
        """ The boundaries of a zone with what is behind each, for the current story settings and measurement. """
        model = self.model
        zone = model.bounds(guid)
        story = self._story(zone["floor"])
        external = self._measurement() == "external"
        ground, _source = self._ground_level(zone)
        depth = max(0.0, ground - zone["bottom"])
        result = []

        def behind(neighbour_guid: str | None, outside_use: str) -> tuple[str, str | None]:
            return ("inside", neighbour_guid) if self._is_room(neighbour_guid) else (outside_use, None)

        floor_use = story["floor"] if story["floor"] != "auto" else \
            ("ground" if zone["bottom"] <= ground + 0.5 else "outside")
        below = [(g, a) for g, a in zone["below"] if self._is_room(g)]
        above = [(g, a) for g, a in zone["above"] if self._is_room(g)]
        rest_below = max(0.0, zone["area"] - sum(a for _g, a in below))
        rest_above = max(0.0, zone["area"] - sum(a for _g, a in above))
        # a slab under (over) a part with no room there: a space without a zone, not the ground or outside air
        same_below = min(zone["restBelowCovered"], rest_below) if floor_use == "outside" else 0.0
        same_above = min(zone["restAboveCovered"], rest_above)
        exposed_below = rest_below - same_below
        height = zone["height"]
        if external:
            height = zone["heightExt"]
            # external dimensions start at the underside of a floor on the ground or over outside air
            if exposed_below > 0.5 * zone["area"] and zone["floorThickness"] > 0:
                height += zone["floorThickness"]
        if story["walls"] == "auto":
            # the part of the wall between the room's floor and the ground level touches the ground
            ground_height = min(depth, height)
        else:
            ground_height = height if story["walls"] == "ground" else 0.0
        for piece in zone["pieces"]:
            part = "glazing" if piece["kind"] == "cw" else "wall"
            length = piece["lengthExt"] if external else piece["length"]
            common = {"part": part, "base": piece["base"], "element": piece["element"],
                      "elements": piece["elements"], "depth": depth}
            if part == "glazing":
                common["uModel"] = self._model_u(part, piece["element"])
            if self._is_room(piece["neighbour"]):
                result.append({**common, "use": "inside", "neighbour": piece["neighbour"], "area": length * height})
                continue
            if ground_height > EPSILON and part == "wall":
                result.append({**common, "use": "ground", "neighbour": None, "area": length * ground_height})
            result.append({**common, "use": "outside", "neighbour": None,
                           "area": length * (height - (ground_height if part == "wall" else 0.0))})
        for opening in zone["openings"]:
            use, neighbour = behind(opening["neighbour"], "outside")
            walls = [b for b in result if b["part"] == "wall" and opening["wall"] in b["elements"]]
            match = next((b for b in walls if b["neighbour"] == neighbour and b["use"] == use), None) or \
                next((b for b in walls if b["use"] != "ground"), None) or next(iter(walls), None)
            if match is not None:
                match["area"] = max(0.0, match["area"] - opening["area"])
            result.append({"part": opening["kind"], "use": use, "neighbour": neighbour, "area": opening["area"],
                           "base": "lib:" + opening["libPart"], "element": opening["guid"], "elements": (),
                           "depth": 0.0, "uModel": self._model_u(opening["kind"], opening["guid"])})
        scale = zone["areaExt"] / zone["area"] if external and zone["area"] > EPSILON else 1.0
        floor_stack = zone["floorStack"]
        floor_base = model.stack_base([s["guid"] for s in floor_stack]) if floor_stack else "unknown"
        floor = {"part": "floor", "base": floor_base, "element": floor_stack[0]["guid"] if floor_stack else None,
                 "elements": (), "floorBase": floor_base}
        for other, area in below:
            result.append({**floor, "use": "inside", "neighbour": other, "area": area, "depth": 0.0})
        if same_below > MIN_AREA:
            result.append({**floor, "use": "inside", "neighbour": None, "same": True, "area": same_below, "depth": 0.0,
                           "note": _("{area} m² of the floor have no zone below but a slab: taken as a space at the "
                                     "room's temperature; give it a zone if it is not", area=fmt(same_below, 1))})
        if exposed_below > MIN_AREA:
            result.append({**floor, "use": floor_use, "neighbour": None, "area": exposed_below * scale,
                           "depth": depth})
        ceiling_stack = zone["ceilingStack"]
        roof = zone["roof"] if not ceiling_stack else None
        if ceiling_stack:
            ceiling_base, ceiling_element = model.stack_base([s["guid"] for s in ceiling_stack]), ceiling_stack[0]
        else:
            ceiling_base = model.element_base.get(roof["guid"], "unknown") if roof else "unknown"
            ceiling_element = roof
        ceiling = {"part": "ceiling", "base": ceiling_base, "elements": (), "depth": 0.0,
                   "element": ceiling_element["guid"] if ceiling_element else None}
        for other, area in above:
            result.append({**ceiling, "use": "inside", "neighbour": other, "area": area})
        if same_above > MIN_AREA:
            result.append({**ceiling, "use": "inside", "neighbour": None, "same": True, "area": same_above,
                           "note": _("{area} m² of the ceiling have no zone above but a slab: taken as a space at the "
                                     "room's temperature; give it a zone if it is not", area=fmt(same_above, 1))})
        exposed_above = rest_above - same_above
        if exposed_above > MIN_AREA:
            slope = roof["slope"] if roof else 1.0
            result.append({**ceiling, "use": "outside", "neighbour": None, "area": exposed_above * scale * slope})
        for b in result:
            b["key"] = f"{b['part']}|{b['use']}|{b['base']}"
            # an element with its own U-value from a property is a construction of its own: (library part, U)
            if b.get("uModel") is not None:
                b["key"] += f"|U={b['uModel']:g}"
        return [b for b in result if b["area"] > EPSILON]

    def _needed_zones(self) -> list[str]:
        """ The rooms to find the boundaries of: the rooms calculated, and the unheated rooms whose temperature
        their heat balance gives, with the unheated rooms next to those. """
        zones = self.model.zones
        rooms = [g for g in zones if self._is_room(g)]
        if self.scope.get() != "selection":
            return rooms
        picked = [g for g in self.data["scope"].get("guids") or [] if self._is_room(g)]
        needed, queue = set(picked), list(picked)
        while queue:
            for b in self._boundaries(queue.pop()):
                other = b.get("neighbour")
                if other and other not in needed and self._room_type(other)[0] == "unheated":
                    needed.add(other)
                    queue.append(other)
        return [g for g in rooms if g in needed]

    def _base_name(self, base: str) -> str:
        if base == "cw":
            return _("Curtain wall")
        if base.startswith("lib:"):
            return base[4:]
        info = self.model.bases.get(base) if self.model else None
        if info:
            return info["name"]
        return _("Unknown construction (no element found)")

    def _collect_constructions(self) -> None:
        rows: dict[str, dict] = {}
        needed = self._needed_zones()
        last = time.monotonic()
        for number, guid in enumerate(needed, start=1):
            if time.monotonic() - last > 0.5:
                self.window.set_status(_("Finding the boundaries of the rooms... {done} / {total}", done=number,
                                         total=len(needed)))
                self.window.root.update_idletasks()
                last = time.monotonic()
            for b in self._boundaries(guid):
                row = rows.setdefault(b["key"], {"key": b["key"], "part": b["part"], "use": b["use"],
                                                 "base": b["base"], "uModel": b.get("uModel"), "area": 0.0})
                row["area"] += b["area"]
        self.construction_rows = rows
        self._show_constructions()

    def _construction_u(self, b: dict) -> tuple[float | None, str, str]:
        """ The U-value of a construction (not of the ground, which is worked out per room): your entry, else the
        element's property, else the one derived from its building materials, else the suggestion. A window, door or
        curtain wall without a value in its property has the key of its library part (or of every curtain wall), so it
        falls back to your entry for that. """
        part, use, base = b["part"], b["use"], b["base"]
        entry = parse_number((self.data["constructions"].get(b["key"]) or {}).get("u"))
        if entry is not None:
            return entry, "entry", ""
        if b.get("uModel") is not None:
            return b["uModel"], "model", _("property {name}", name=self.u_read_vars[part].get())
        info = self.model.bases.get(base) if self.model else None
        if info and info["r"] is not None and part in ("wall", "floor", "ceiling") and use != "ground":
            return u_value(info["r"], part, use), "model", _("R from the building materials, Rsi/Rse of EN ISO 6946")
        suggestion = SUGGESTED_U.get((part, use))
        if suggestion:
            return suggestion[0], "suggested", _(suggestion[1])
        return None, "missing", ""

    def _show_constructions(self) -> None:
        tree = self.construction_tree
        tree.delete(*tree.get_children())
        saved = self.data["constructions"]
        order = sorted(self.construction_rows.values(), key=lambda r: (list(PARTS).index(r["part"]),
                                                                       list(USES).index(r["use"]),
                                                                       self._base_name(r["base"]),
                                                                       r.get("uModel") or 0.0))
        for row in order:
            info = self.model.bases.get(row["base"]) or {}
            r = info.get("r")
            entry = (saved.get(row["key"]) or {}).get("u") or ""
            if row["use"] == "ground" and not entry:
                derived = _("per room (EN ISO 13370)") if r is not None else ""
                used, source, ref = (None, "derived", "") if r is not None else self._construction_u(row)
            else:
                derived = fmt(u_value(r, row["part"], row["use"]), 3) if r is not None and \
                    row["part"] in ("wall", "floor", "ceiling") and row["use"] != "ground" else ""
                used, source, ref = self._construction_u(row)
            notes = [info.get("note", "")]
            if row.get("uModel") is not None:
                derived = fmt(row["uModel"], 3)
                notes.append(_("property {name}", name=self.u_read_vars[row["part"]].get()))
            elif row["part"] in self.u_values:
                notes.append(_("no value in {name}", name=self.u_read_vars[row["part"]].get()))
            check = _("new") if row["key"] not in saved else ""
            if source in ("suggested", "missing"):
                check = check or _("U?")
            notes.append(ref if source == "suggested" else "")
            note = "; ".join(n for n in notes if n)
            tree.insert("", "end", iid=row["key"], tags=("check",) if check else (), values=(
                check, _(PARTS[row["part"]]), _(USES[row["use"]]), self._base_name(row["base"]),
                fmt(r, 3) if r is not None else "", derived, entry, fmt(used, 3) if used is not None else
                (derived if row["use"] == "ground" else ""), _(SOURCES[source]), fmt(row["area"], 1), note))

    def _edit_construction(self, event) -> None:
        clicked = self._clicked(self.construction_tree, event)
        if not clicked or clicked[1] != "entry":
            return
        key, column = clicked
        current = (self.data["constructions"].get(key) or {}).get("u") or ""

        def commit(text: str) -> None:
            text = text.strip()
            value = parse_number(text)
            if text and (value is None or value <= 0):
                self.window.set_status(_("A U-value must be a positive number, or nothing."), "warning")
                return
            entry = self.data["constructions"].setdefault(key, {})
            if text:
                entry["u"] = text
            else:
                entry.pop("u", None)
            self.save_data()
            self._show_constructions()

        self._edit_cell(self.construction_tree, key, column, current, None, commit)

    # -- calculation --

    def _project(self) -> dict | None:
        """ The parsed project inputs, or None after saying what is missing. """
        values = {}
        for parameter in PARAMETERS:
            value, source, ref = self._parameter(parameter["key"])
            if value is None:
                self.notebook.select(0)
                self.window.set_status(_("Enter {label} on the Project tab.", label=_(parameter["label"])), "warning")
                return None
            if value < 0 and parameter["key"] not in ("thetaE", "thetaMe", "groundLevel"):
                self.notebook.select(0)
                self.window.set_status(_("{label} cannot be negative.", label=_(parameter["label"])), "warning")
                return None
            values[parameter["key"]] = value
        if values["eta"] >= 1:
            self.notebook.select(0)
            self.window.set_status(_("The heat recovery efficiency is a share below 1 (0.8 for 80 %)."), "warning")
            return None
        if self.scope.get() == "selection" and not self.data["scope"].get("guids"):
            self.notebook.select(0)
            self.window.set_status(_("Pick the zones to calculate with Use selected zones, or calculate every room."),
                                   "warning")
            return None
        if values["thetaE"] >= 15:
            self.window.set_status(_("The design external temperature must be below the room temperatures."),
                                   "warning")
            return None
        values["mechanical"] = self._ventilation() == "mechanical"
        values["measurement"] = self._measurement()
        values["dataSet"] = self._data_set()
        return values

    def _u_of(self, guid: str, b: dict, p: dict, b_dash: dict) -> tuple[float | None, str, str]:
        """ The U-value of one boundary, the ground worked out for the room. """
        if b["use"] == "ground":
            entry = parse_number((self.data["constructions"].get(b["key"]) or {}).get("u"))
            if entry is not None:
                return entry, "entry", _("your equivalent U-value to the ground")
            info = self.model.bases.get(b["base"]) or {}
            r = info.get("r")
            if r is None:
                return self._construction_u(b)
            lam = p["lambdaGround"]
            zone = self.model.zones[guid]
            thicknesses = self.model.wall_thickness.get(zone["floor"]) or [DEFAULT_WALL_THICKNESS]
            w = sum(thicknesses) / len(thicknesses)
            floor_base = self.model.stack_base([s["guid"] for s in zone["floorStack"]]) if zone["floorStack"] else ""
            floor_info = self.model.bases.get(floor_base)
            r_floor = floor_info["r"] if floor_info and floor_info["r"] is not None else 1.0 / 0.35 - 0.21
            d_t = w + lam * (RSI["floor"] + r_floor + RSE)
            bd = b_dash.get(guid) or 2.0 * math.sqrt(max(zone["area"], 1.0))
            if b["part"] == "floor":
                return ground_floor_u(bd, d_t, b["depth"], lam), "derived", \
                    _("EN ISO 13370, B' = {b} m, z = {z} m", b=fmt(bd, 2), z=fmt(b["depth"], 2))
            d_w = lam * (RSI["wall"] + r + RSE)
            return ground_wall_u(b["depth"], d_w, d_t, lam), "derived", \
                _("EN ISO 13370 basement wall, z = {z} m", z=fmt(b["depth"], 2))
        return self._construction_u(b)

    def _characteristic_dimensions(self, boundaries: dict[str, list[dict]]) -> dict[str, float]:
        """ B' of every room with a floor on the ground: of the building it belongs to, the rooms at the same level
        whose outlines (closed over the walls between them) touch its own, not of every zone of the storey. """
        result = {}
        external = self._measurement() == "external"
        zones = self.model.zones
        on_ground = [g for g, lines in boundaries.items() if any(b["part"] == "floor" and b["use"] == "ground"
                                                                  for b in lines)]
        groups: dict[tuple, list[str]] = {}
        for g in on_ground:
            groups.setdefault((zones[g]["floor"], round(zones[g]["bottom"] * 2) / 2), []).append(g)
        for (floor, _level), guids in groups.items():
            level = min(zones[g]["bottom"] for g in guids)
            members = [z for z in zones.values() if z["floor"] == floor and self._is_room(z["guid"])
                       and abs(z["bottom"] - level) <= 0.6]
            outlines = [(z.get("outerPolygon") if external and z.get("outerPolygon") is not None else z["polygon"])
                        for z in members]
            if not outlines:
                continue
            # closing the gaps of the walls between the rooms gives the outline of the building's floor
            footprint = unary_union([o.buffer(0.35, join_style="mitre") for o in outlines]).buffer(
                -0.35, join_style="mitre")
            parts = polygons_of(footprint)
            for g in guids:
                point = zones[g]["polygon"].representative_point()
                part = next((p for p in parts if p.covers(point)), None) or \
                    min(parts, key=lambda p: p.distance(point), default=None)
                value = characteristic_dimension(part) if part is not None else None
                if value:
                    result[g] = value
        return result

    def _term(self, guid: str, b: dict, p: dict, b_dash: dict, temperature) -> dict:
        """ The heat transfer coefficient H (W/K) of a boundary and the temperature behind it. """
        u, source, ref = self._u_of(guid, b, p, b_dash)
        line = {"zone": guid, **b, "u": u, "uSource": source, "uRef": ref, "deltaU": 0.0, "factor": 1.0, "h": None,
                "thetaBehind": None}
        if u is None:
            return line
        delta_u = p["deltaUTB"]
        if b["use"] == "outside":
            line.update(deltaU=delta_u, h=b["area"] * (u + delta_u), thetaBehind=p["thetaE"])
        elif b["use"] == "ground":
            factor = p["fg1"] * p["gw"]
            line.update(deltaU=delta_u, factor=factor, h=b["area"] * (u + delta_u) * factor, thetaBehind=p["thetaMe"])
        elif b.get("same"):
            # a space without a zone: at the room's own temperature, so nothing flows through it
            line["neighbourHeated"] = self._room_type(guid)[0] == "heated"
            line.update(h=b["area"] * u, thetaBehind=temperature(guid))
        else:
            heated = self._room_type(b["neighbour"])[0] == "heated"
            line["neighbourHeated"] = heated
            if not heated:
                line["deltaU"] = delta_u
            line.update(h=b["area"] * (u + line["deltaU"]), thetaBehind=temperature(b["neighbour"]))
        return line

    def calculate(self) -> None:
        if self.model is None or not self.model.zones:
            self.window.set_status(_("Read the model first; it needs zones."), "warning")
            return
        p = self._project()
        if p is None:
            return
        self.save_data()
        with self.window.busy(_("Calculating...")):
            self._calculate(p)
        self._show_rooms()
        self._show_constructions()
        self.notebook.select(3)

    def _calculate(self, p: dict) -> None:
        zones = self.model.zones
        types = {g: self._room_type(g)[0] for g in zones}
        needed = self._needed_zones()
        self.window.set_status(_("Reading the zone volumes..."))
        self.window.root.update_idletasks()
        self.model.read_volumes(needed)
        boundaries = {g: self._boundaries(g) for g in needed}
        b_dash = self._characteristic_dimensions(boundaries)
        n_inf = p["n50"] * p["infiltration"]

        heated_temperatures = {}
        for g in zones:
            if types[g] == "heated":
                heated_temperatures[g] = self._room_value(g, "theta")[0]
        fixed = {g: parse_number((self.data["rooms"].get(g) or {}).get("theta")) for g in needed
                 if types[g] == "unheated"}
        in_scope = [heated_temperatures[g] for g in needed if g in heated_temperatures]
        mean_heated = sum(in_scope) / len(in_scope) if in_scope else 20.0
        estimates = {g: (fixed[g] if fixed[g] is not None else (mean_heated + p["thetaE"]) / 2.0)
                     for g in fixed}

        def temperature(g: str | None) -> float:
            if g is None:
                return p["thetaE"]
            if types.get(g) == "heated":
                return heated_temperatures[g]
            if types.get(g) == "unheated":
                return estimates.get(g, (mean_heated + p["thetaE"]) / 2.0)
            return p["thetaE"]

        # the temperatures of the unheated rooms: the balance of their heat flows, repeated until it settles
        for _round in range(50):
            change = 0.0
            for g in estimates:
                if fixed[g] is not None:
                    continue
                n_min = self._room_value(g, "nMin")[0] or 0.0
                total_h = RHO_CP * max(n_min, n_inf) * zones[g]["volume"]
                total = total_h * p["thetaE"]
                for b in boundaries[g]:
                    if b.get("same"):
                        continue
                    line = self._term(g, b, p, b_dash, temperature)
                    if line["h"] is None:
                        continue
                    total_h += line["h"]
                    total += line["h"] * line["thetaBehind"]
                value = total / total_h if total_h > EPSILON else p["thetaE"]
                change = max(change, abs(value - estimates[g]))
                estimates[g] = value
            if change < 0.01:
                break
        self.unheated_temperatures = {g: v for g, v in estimates.items() if fixed[g] is None}

        scope = set(boundaries)
        if self.scope.get() == "selection":
            scope = set(self.data["scope"].get("guids") or []) & scope
        self.results, self.lines = [], []
        missing_u = set()
        for g in sorted(scope, key=lambda g: (-zones[g]["floor"], zones[g]["number"], zones[g]["name"])):
            if types[g] != "heated":
                continue
            zone = zones[g]
            theta, theta_source, theta_ref = self._room_value(g, "theta")
            row = {"guid": g, "elementId": zone["elementId"], "number": zone["number"], "name": zone["name"],
                   "floor": zone["floor"], "story": self.model.stories.get(zone["floor"], {}).get("name", ""),
                   "theta": theta, "thetaSource": theta_source, "area": zone["area"], "volume": zone["volume"],
                   "volumeSource": zone["volumeSource"], "notes": list(zone["notes"]),
                   **{c: 0.0 for c in CATEGORIES}}
            row["groundLevel"], row["groundSource"] = self._ground_level(zone)
            if zone["volumeSource"] == "model":
                row["notes"].append(_("V is Archicad's zone volume, cut by roofs and solid operations"))
            for b in boundaries[g]:
                if b.get("note"):
                    row["notes"].append(b["note"])
                line = self._term(g, b, p, b_dash, temperature)
                if line["h"] is None:
                    missing_u.add(b["key"])
                    row["notes"].append(_("no U-value for {name}", name=self._base_name(b["base"])))
                    continue
                line["phi"] = line["h"] * (theta - line["thetaBehind"])
                row[self._category(line)] += line["phi"]
                self.lines.append(line)
            n_min = self._room_value(g, "nMin")[0] or 0.0
            f_rh = self._room_value(g, "fRH")[0] or 0.0
            row["phiT"] = sum(row[c] for c in CATEGORIES)
            row["phiV"] = ventilation_loss(zone["volume"], n_min, n_inf, theta, p["thetaE"], p["mechanical"], p["eta"])
            row["phiRH"] = zone["area"] * f_rh
            row["phiHL"] = row["phiT"] + row["phiV"] + row["phiRH"]
            row["specific"] = row["phiHL"] / zone["area"] if zone["area"] > EPSILON else None
            row["nMin"], row["fRH"] = n_min, f_rh
            self.results.append(row)

        # what was calculated is acknowledged: the rooms and constructions are no longer new or changed
        for g, zone in zones.items():
            self.data["rooms"].setdefault(g, {})["snapshot"] = {"area": round(zone["area"], 3),
                                                                "volume": round(zone["prismVolume"], 3),
                                                                "name": zone["name"]}
        for key in self.construction_rows:
            self.data["constructions"].setdefault(key, {})
        self.statuses = {}
        self.save_data()
        self.conformity = self._conformity(p)
        self.parameters_used = p
        self._show_results()
        warning = bool(missing_u) or not self.results
        text = _("{count} heated room(s), {total} W in all.", count=len(self.results),
                 total=fmt(sum(r["phiHL"] for r in self.results)))
        if missing_u:
            text += " " + _("{count} construction(s) have no U-value and are left out: see the Constructions tab.",
                            count=len(missing_u))
        self.window.set_status(text, "warning" if warning else "ok")

    @staticmethod
    def _category(line: dict) -> str:
        if line["use"] == "ground":
            return "ground"
        if line["use"] == "inside":
            return "heated" if line.get("neighbourHeated") else "unheated"
        if line["part"] in ("window", "door", "glazing"):
            return "openings"
        if line["part"] == "ceiling":
            return "roof"
        if line["part"] == "floor":
            return "floor"
        return "walls"

    def _conformity(self, p: dict) -> tuple[bool, list[str]]:
        """ Whether the result follows the norm, and why not. """
        reasons = []
        required = DATA_SETS[p["dataSet"]]["measurement"]
        if required and required != p["measurement"]:
            reasons.append(_("the measurement basis is not the one the data set requires ({basis})",
                             basis=_(MEASUREMENTS[required])))
        derived = [_(PARAMETER_BY_KEY[k]["label"]) for k in PARAMETER_BY_KEY
                   if self._parameter(k)[1] == "derived"]
        suggested = [_(PARAMETER_BY_KEY[k]["label"]) for k in PARAMETER_BY_KEY
                     if self._parameter(k)[1] == "suggested"]
        line_sources = Counter(line["uSource"] for line in self.lines)
        if line_sources.get("derived"):
            derived.append(_("U-values to the ground (EN ISO 13370)"))
        if line_sources.get("suggested"):
            suggested.append(_("U-values of {count} boundary part(s)", count=line_sources["suggested"]))
        if any(r["thetaSource"] == "suggested" for r in self.results):
            suggested.append(_("room temperatures"))
        if self.unheated_temperatures:
            derived.append(_("temperatures of unheated rooms (heat balance)"))
        if any(line.get("same") for line in self.lines):
            suggested.append(_("spaces without a zone taken at the room's temperature"))
        involved = {r["guid"] for r in self.results} | {line["neighbour"] for line in self.lines if line.get("neighbour")}
        if any(self._room_type(g)[1] == "suggested" for g in involved):
            suggested.append(_("room types suggested from zone names (heated, unheated)"))
        if derived:
            reasons.append(_("physically derived values are used instead of the norm's: {items}",
                             items=", ".join(derived)))
        if suggested:
            reasons.append(_("suggested defaults are used: {items}", items=", ".join(suggested)))
        return not reasons, reasons

    # -- results --

    def _show_results(self) -> None:
        tree = self.result_tree
        tree.delete(*tree.get_children())
        totals: dict[str, dict] = {}
        for index, row in enumerate(self.results):
            tree.insert("", "end", iid=f"r{index}", tags=("check",) if row["notes"] else (), values=(
                row["number"], row["name"], row["story"], fmt(row["theta"], 1), fmt(row["area"], 1),
                *[fmt(row[c]) for c in CATEGORIES], fmt(row["phiT"]), fmt(row["phiV"]), fmt(row["phiRH"]),
                fmt(row["phiHL"]), fmt(row["specific"], 1)))
            total = totals.setdefault(row["story"], {"area": 0.0, "phiHL": 0.0, "phiT": 0.0, "phiV": 0.0,
                                                     "phiRH": 0.0})
            for key in total:
                total[key] += row[key]
        building = {key: sum(t[key] for t in totals.values()) for key in ("area", "phiHL", "phiT", "phiV", "phiRH")}
        self.totals = totals
        self.building_total = building
        for story, total in list(totals.items()) + [(_("Building"), building)]:
            tree.insert("", "end", tags=("total",), values=(
                "", _("Sum of the rooms"), story, "", fmt(total["area"], 1), *[""] * len(CATEGORIES),
                fmt(total["phiT"]), fmt(total["phiV"]), fmt(total["phiRH"]), fmt(total["phiHL"]),
                fmt(total["phiHL"] / total["area"], 1) if total["area"] > EPSILON else ""))
        follows, reasons = self.conformity
        text = _("Measurement basis: {basis}. ", basis=_(MEASUREMENTS[self._measurement()]))
        if follows:
            text += _("All inputs are your entries, values from the model or norm-based values; the result follows "
                      "the method as far as this script implements it.")
        else:
            text += _("The result does not fully follow the norm: ") + "; ".join(reasons) + "."
        text += " " + _(DISCLAIMER) + " " + _("Double-click a room to select its zone in Archicad.")
        self.result_note.configure(text=text, foreground="#a15c00" if not follows else "#2e7d32")

    def _select_result(self) -> None:
        rows = [self.results[int(i[1:])] for i in self.result_tree.selection() if i.startswith("r")]
        if rows:
            select_elements([{"elementId": r["elementId"]} for r in rows])
            self.window.set_status(_("Selected {count} zone(s) in Archicad.", count=len(rows)), "ok")

    # -- export --

    def _source_text(self, source: str, ref: str = "") -> str:
        return _(SOURCES[source]) + (f" ({ref})" if ref else "")

    def export(self) -> None:
        if not self.results:
            self.window.set_status(_("Press Calculate first; there is nothing to export yet."), "warning")
            return
        stamp = time.strftime("%Y-%m-%d %H%M")
        path = filedialog.asksaveasfilename(parent=self.window.root, title=_("Export the heat load"),
                                            initialfile=_("Heat load {stamp}.xlsx", stamp=stamp),
                                            defaultextension=".xlsx", filetypes=FILE_TYPES)
        if not path:
            return
        p = self.parameters_used
        headers = [_("Storey"), _("No."), _("Name"), "θint °C", _("Source"), "A m²", "V m³"] + \
            [f"{_(CATEGORY_LABELS[c])} W" for c in CATEGORIES] + \
            ["Φ_T W", "n_min 1/h", "Φ_V W", "f_RH W/m²", "Φ_RH W", "Φ_HL W", "W/m²", _("Ground level m"),
             _("Source of the ground level"), _("Notes"), "GUID"]
        rows = [[r["story"], r["number"], r["name"], round(r["theta"], 1), _(SOURCES[r["thetaSource"]]),
                 round(r["area"], 2), round(r["volume"], 2), *[round(r[c]) for c in CATEGORIES], round(r["phiT"]),
                 r["nMin"], round(r["phiV"]), r["fRH"], round(r["phiRH"]), round(r["phiHL"]),
                 round(r["specific"], 1) if r["specific"] is not None else "", round(r["groundLevel"], 2),
                 _(SOURCES[r["groundSource"]]), "; ".join(r["notes"]), r["guid"]]
                for r in self.results]
        if not path.lower().endswith(".xlsx"):
            try:
                write_table(path, headers, rows, _("Rooms"))
            except OSError as e:
                self.window.set_status(_("Cannot write {path}: {error}", path=path, error=e), "error")
                return
            self.window.set_status(_("Exported {count} room(s) to {path}. The Excel workbook also holds the "
                                     "boundaries, inputs and report.", count=len(rows), path=path), "ok")
            return
        zones = self.model.zones
        line_headers = [_("Storey"), _("No."), _("Room"), _("Part"), _("Behind it"), _("Neighbour"),
                        _("Construction"), "A m²", "U W/(m²K)", _("Source of U"), "ΔU_TB", _("Factor"),
                        "θ " + _("behind") + " °C", "Φ W"]
        line_rows = []
        for line in self.lines:
            zone = zones[line["zone"]]
            neighbour = zones.get(line["neighbour"]) if line.get("neighbour") else None
            line_rows.append([self.model.stories.get(zone["floor"], {}).get("name", ""), zone["number"], zone["name"],
                              _(PARTS[line["part"]]), _(USES[line["use"]]),
                              f"{neighbour['number']} {neighbour['name']}".strip() if neighbour else "",
                              self._base_name(line["base"]), round(line["area"], 2), round(line["u"], 3),
                              self._source_text(line["uSource"], line["uRef"]), line["deltaU"],
                              round(line["factor"], 3), round(line["thetaBehind"], 1), round(line["phi"])])
        story_rows = [[story, round(t["area"], 1), round(t["phiT"]), round(t["phiV"]), round(t["phiRH"]),
                       round(t["phiHL"]), round(t["phiHL"] / t["area"], 1) if t["area"] > EPSILON else ""]
                      for story, t in list(self.totals.items()) + [(_("Building (sum of the rooms)"),
                                                                    self.building_total)]]
        story_headers = [_("Storey"), "A m²", "Φ_T W", "Φ_V W", "Φ_RH W", "Φ_HL W", "W/m²"]
        inputs = [[_("National data set"), _(DATA_SETS[p["dataSet"]]["label"]), "", _(SOURCES["entry"]), ""],
                  [_("Measurement basis"), _(MEASUREMENTS[p["measurement"]]), "", _(SOURCES["entry"]), ""],
                  [_("Ventilation"), _(VENTILATION[self._ventilation()]), "", _(SOURCES["entry"]), ""]]
        for parameter in PARAMETERS:
            value, source, ref = self._parameter(parameter["key"])
            inputs.append([_(parameter["label"]), value, parameter["unit"], _(SOURCES[source]), ref])
        for index in sorted(self.model.stories):
            settings = self._story(index)
            inputs.append([_("Storey {name}: exterior walls touch / floor with no room below",
                             name=self.model.stories[index]["name"]),
                           f"{_(STORY_WALLS[settings['walls']])} / {_(STORY_FLOOR[settings['floor']])}", "",
                           _(SOURCES["entry"]) if str(index) in self.data["stories"] else _(SOURCES["suggested"]), ""])
        inputs.append([_("Ground level"), _(GROUND_SOURCES[self._ground_source()]), "", _(SOURCES["entry"]), ""])
        inputs.append([_("Read only the elements the current view shows"),
                       _("yes") if self.model.visible_only else _("no"), "", _(SOURCES["entry"]), ""])
        for guid, entry in sorted(self.data["categories"].items()):
            if isinstance(entry, dict) and entry.get("type") in ROOM_TYPES and guid in self.model.categories:
                inputs.append([_("Zone category {name}", name=self._category_name({"category": guid})),
                               _(ROOM_TYPES[entry["type"]]), "", _(SOURCES["entry"]), ""])
        for part in U_PROPERTY_PARTS:
            label = self.u_read_vars[part].get()
            picked = isinstance(self.data["uRead"].get(part), str)
            inputs.append([_("U-value of each {part} from the property", part=_(PARTS[part])), label or "–", "",
                           _(SOURCES["entry"]) if picked else _(SOURCES["model"]),
                           "" if picked or not label else _("found by its name with ResolveNames")])
        for g, value in sorted(self.unheated_temperatures.items(), key=lambda item: zones[item[0]]["number"]):
            inputs.append([_("Temperature of the unheated room {room}",
                             room=f"{zones[g]['number']} {zones[g]['name']}".strip()), round(value, 1), "°C",
                           _(SOURCES["derived"]), _("heat balance of the unheated room")])
        input_headers = [_("Input"), _("Value"), _("Unit"), _("Source"), _("Reference")]
        construction_rows = []
        for key, row in self.construction_rows.items():
            info = self.model.bases.get(row["base"]) or {}
            used, source, ref = self._construction_u(row)
            if row["use"] == "ground" and source != "entry" and info.get("r") is not None:
                used, source, ref = None, "derived", _("per room (EN ISO 13370), see Boundaries")
            construction_rows.append([_(PARTS[row["part"]]), _(USES[row["use"]]), self._base_name(row["base"]),
                                      info.get("layers", ""), round(info["r"], 3) if info.get("r") is not None else "",
                                      round(used, 3) if used is not None else "", self._source_text(source, ref),
                                      round(row["area"], 1)])
        construction_headers = [_("Part"), _("Behind it"), _("Construction"), _("Layers"), "R m²K/W", "U W/(m²K)",
                                _("Source"), "A m²"]
        follows, reasons = self.conformity
        report = [[_("Project"), self.project_name], [_("Date"), time.strftime("%Y-%m-%d %H:%M")],
                  [_("Archicad"), self.archicad_version], [_("Script"), "Room Heat Load 1.2.0 (Tapir marketplace)"],
                  [_("Method"), _("EN 12831-1: design heat load = transmission + ventilation + heating-up, per room")],
                  [_("National data set"), _(DATA_SETS[p["dataSet"]]["label"])],
                  [_("Measurement basis"), _(MEASUREMENTS[p["measurement"]])],
                  [_("Follows the norm"), _("yes, as far as this script implements it") if follows else _("no")]]
        report += [["", reason] for reason in reasons]
        report += [[_("Note"), _(DISCLAIMER)],
                   [_("Note"), _("Rooms outside the calculated ones count as neighbours with their own temperatures.")],
                   [_("Note"), _("The building total is the sum of the rooms, not the building heat load of the "
                                 "norm.")]]
        try:
            write_workbook(path, [(_("Rooms"), headers, rows), (_("Boundaries"), line_headers, line_rows),
                                  (_("Storeys"), story_headers, story_rows), (_("Inputs"), input_headers, inputs),
                                  (_("Constructions"), construction_headers, construction_rows),
                                  (_("Report"), [_("Item"), _("Value")], report)])
        except OSError as e:
            self.window.set_status(_("Cannot write {path}: {error}", path=path, error=e), "error")
            return
        self.window.set_status(_("Exported {count} room(s) to {path}.", count=len(rows), path=path), "ok")

    # -- write back --

    def write_back(self) -> None:
        if not self.results:
            self.window.set_status(_("Press Calculate first; there is nothing to write yet."), "warning")
            return
        targets = {key: self.properties[var.get()] for key, var in self.write_targets.items()
                   if var.get() and var.get() in self.properties}
        if not targets:
            self.notebook.select(3)
            self.window.set_status(_("Pick at least one property to write to (Results tab)."), "warning")
            return
        names = ", ".join(var.get() for var in self.write_targets.values() if var.get() in self.properties)
        if not self.window.ask_ok_cancel(_("Room Heat Load (EN 12831-1)"), _(
                "Write the results of {count} room(s) into the properties {names} of their zones?\n\n"
                "This can be undone in Archicad with Undo.", count=len(self.results), names=names)):
            return
        values = []
        for row in self.results:
            for key, target in targets.items():
                number = row[key]
                if number is None:
                    continue
                if target["type"] == "Integer":
                    text = str(round(number))
                else:
                    text = f"{number:.0f}" if key == "phiHL" else f"{number:.1f}"
                values.append({"elementId": row["elementId"], "propertyId": target["id"],
                               "propertyValue": {"value": text}})
        results = []
        with self.window.busy(_("Writing the results...")):
            for chunk in batched(values):
                results += run_tapir("SetPropertyValuesOfElements", {"elementPropertyValues": chunk}).get(
                    "executionResults", [])
        failed = [r for r in results if isinstance(r, dict) and ("error" in r or r.get("success") is False)]
        failed_count = len(failed) + max(0, len(values) - len(results))
        for item in failed[:5]:
            print(f"Not written: {item.get('error', item)}")
        if failed_count:
            self.window.set_status(_("{failed} of {count} value(s) were not written: is the property available for "
                                     "zones? See the palette's output.", failed=failed_count, count=len(values)),
                                   "warning")
        else:
            self.window.set_status(_("Wrote {count} value(s) into the zones.", count=len(values)), "ok")

    # -- closing --

    def close(self) -> None:
        self.save_data()

    def run(self) -> None:
        self.window.run(on_start=self.load, on_close=self.close)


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


# ---- German ----
# The wording follows DIN/TS 12831-1 and DIN EN 12831-1.

GERMAN = {
    # sources
    "from the model": "aus dem Modell",
    "your entry": "Ihre Eingabe",
    "physically derived": "physikalisch hergeleitet",
    "norm-based": "normbasiert",
    "suggested default": "Vorschlagswert",
    "missing": "fehlt",
    # choices
    "Germany: DIN/TS 12831-1:2020-04": "Deutschland: DIN/TS 12831-1:2020-04",
    "EN 12831-1 without a national annex": "DIN EN 12831-1 ohne nationalen Anhang",
    "Internal dimensions (zone outline, clear room height)": "Innenmaße (Zonenumriss, lichte Raumhöhe)",
    "External dimensions (outer faces, wall axes inside, storey heights)":
        "Außenmaße (Außenflächen, innen Wandachsen, Geschosshöhen)",
    "Window ventilation and infiltration": "Fensterlüftung und Infiltration",
    "Ventilation system with heat recovery": "Lüftungsanlage mit Wärmerückgewinnung",
    "Automatic (Archicad's language)": "Automatisch (Sprache von Archicad)",
    "Heated": "Beheizt",
    "Unheated": "Unbeheizt",
    "Outside (not a room)": "Außen (kein Raum)",
    "Not a room: ignored (site, gross area)": "Kein Raum: ignoriert (Grundstück, Bruttofläche)",
    "By the ground level": "Nach der Geländehöhe",
    "From the terrain meshes, else the value below": "Aus den Geländenetzen, sonst der Wert unten",
    "The value below": "Der Wert unten",
    "Ground level": "Geländehöhe",
    "Outside air": "Außenluft",
    "Ground": "Erdreich",
    "Wall": "Wand",
    "Window": "Fenster",
    "Door": "Tür",
    "Curtain wall": "Vorhangfassade",
    "Floor": "Boden",
    "Ceiling / roof": "Decke / Dach",
    "to outside air": "gegen Außenluft",
    "to the ground": "gegen Erdreich",
    "between rooms": "zwischen Räumen",
    "Walls": "Wände",
    "Windows/doors": "Fenster/Türen",
    "Roof/ceiling": "Dach/Decke",
    "Floor to air": "Boden gg. Außenluft",
    "Unheated rooms": "Unbeheizte Räume",
    "Heated rooms": "Beheizte Räume",
    # parameters
    "Design external temperature θe": "Norm-Außentemperatur θe",
    "Annual mean external temperature θm,e": "Jahresmittel der Außentemperatur θm,e",
    "Thermal bridge allowance ΔU_TB": "Wärmebrückenzuschlag ΔU_WB",
    "Air change rate at 50 Pa n50": "Luftwechselrate bei 50 Pa n50",
    "Infiltration air change as a share of n50": "Infiltrationsluftwechsel als Anteil von n50",
    "Minimum air change n_min (default of the rooms)": "Mindestluftwechsel n_min (Vorgabe der Räume)",
    "Heat recovery efficiency η (ventilation system only)": "Wärmebereitstellungsgrad η (nur Lüftungsanlage)",
    "Heating-up allowance f_RH (default of the rooms)": "Aufheizzuschlag f_RH (Vorgabe der Räume)",
    "Annual variation factor of the ground f_g1": "Korrekturfaktor Jahresschwankung f_g1",
    "Groundwater factor G_w": "Grundwasserfaktor G_w",
    "Thermal conductivity of the ground λg": "Wärmeleitfähigkeit des Erdreichs λg",
    "Ground level (project elevation)": "Geländehöhe (Projekthöhe)",
    "Enter the value for the site (DIN/TS 12831-1 lists it per location).":
        "Wert des Standorts eingeben (DIN/TS 12831-1 nennt ihn je Ort).",
    "Enter the value for the site; used for the heat loss to the ground.":
        "Wert des Standorts eingeben; für den Wärmeverlust an das Erdreich.",
    "GEG §24 without detailed proof (0.05 with details after DIN 4108 Beiblatt 2)":
        "GEG §24 ohne Nachweis (0,05 mit Details nach DIN 4108 Beiblatt 2)",
    "GEG §26 limit for buildings without a ventilation system (1.5 with one)":
        "GEG §26 Grenzwert ohne Lüftungsanlage (1,5 mit Anlage)",
    "n50/20 rule of thumb (Kronvall; Persily): infiltration about 1/20 of n50":
        "Faustregel n50/20 (Kronvall; Persily): Infiltration etwa 1/20 von n50",
    "commonly published hygienic minimum for living rooms": "üblich veröffentlichter hygienischer Mindestwert für Wohnräume",
    "no heat recovery": "keine Wärmerückgewinnung",
    "no setback: the heating runs continuously": "keine Absenkung: durchgehender Heizbetrieb",
    "EN 12831-1, commonly published value": "DIN EN 12831-1, üblich veröffentlichter Wert",
    "groundwater deeper than 1 m below the floor (1.15 when it is closer)":
        "Grundwasser tiefer als 1 m unter dem Boden (1,15 wenn höher)",
    "EN ISO 13370 default for clay or silt": "DIN EN ISO 13370, Vorgabe für Ton oder Schluff",
    "project zero; used where no terrain mesh reaches the room":
        "Projektnullpunkt; gilt, wo kein Geländenetz den Raum erreicht",
    "GEG 2020 Anlage 1, reference building": "GEG 2020 Anlage 1, Referenzgebäude",
    "rough estimate: enter your value": "grobe Schätzung: eigenen Wert eingeben",
    "commonly published design temperature (24 °C bathrooms, 20 °C other rooms); check it against your national annex":
        "üblich veröffentlichte Norm-Innentemperatur (24 °C Bäder, 20 °C sonstige Räume); mit dem nationalen Anhang prüfen",
    "A planning aid, not a certified heat load calculation. Check every input; a heat load that looks plausible but "
    "is wrong sizes the heating wrongly.":
        "Eine Planungshilfe, keine geprüfte Heizlastberechnung. Prüfen Sie jede Eingabe; eine plausibel wirkende, "
        "aber falsche Heizlast führt zu falsch ausgelegten Heizflächen.",
    # window
    "Room Heat Load (EN 12831-1)": "Raumweise Heizlast (DIN EN 12831-1)",
    "The design heat load of every heated room, taken from the zones and the elements around them. It asks only "
    "for what the model cannot tell. ":
        "Die Norm-Heizlast jedes beheizten Raums, aus den Zonen und den Bauteilen um sie herum. Gefragt wird nur, was "
        "das Modell nicht weiß. ",
    "Write to model...": "In Modell schreiben...",
    "Export...": "Exportieren...",
    "Read model": "Modell lesen",
    "Calculate": "Berechnen",
    "Project": "Projekt",
    "Method": "Verfahren",
    "National data set": "Nationaler Datensatz",
    "Measurement basis": "Maßbezug",
    "Ventilation": "Lüftung",
    "Language (from the next start)": "Sprache (ab dem nächsten Start)",
    "Rooms to calculate": "Zu berechnende Räume",
    "Every heated room of the model": "Alle beheizten Räume des Modells",
    "Only the picked zones (one building or part)": "Nur die gewählten Zonen (ein Gebäude oder Teil)",
    "Use selected zones": "Ausgewählte Zonen übernehmen",
    "Inputs the model cannot tell": "Eingaben, die das Modell nicht kennt",
    "Storeys: what is outside the rooms": "Geschosse: was außerhalb der Räume liegt",
    "Storey": "Geschoss",
    "Exterior walls touch": "Außenwände grenzen an",
    "Floor with no room below": "Boden ohne Raum darunter",
    "Double-click a value to change it. By the ground level: below the terrain (or the ground level input) the "
    "ground, above it outside air. A room with nothing behind its wall faces outside; unheated spaces need a zone of "
    "their own.":
        "Doppelklick ändert einen Wert. Nach der Geländehöhe: unter dem Gelände (oder der eingegebenen Geländehöhe) "
        "Erdreich, darüber Außenluft. Hinter einer Wand ohne Zone liegt außen; unbeheizte Räume brauchen eine eigene "
        "Zone.",
    "Read only the elements the current view shows (layer combination and renovation filter); applies to Read model":
        "Nur die Bauteile lesen, die die aktuelle Ansicht zeigt (Ebenenkombination und Renovierungsfilter); gilt für "
        "Modell lesen",
    "Read only the elements the current view shows": "Nur die Bauteile lesen, die die aktuelle Ansicht zeigt",
    "Zone categories: what their zones are": "Zonenkategorien: was ihre Zonen sind",
    "Zone category": "Zonenkategorie",
    "Zone category {name}": "Zonenkategorie {name}",
    "Zones": "Zonen",
    "per zone (suggested)": "je Zone (Vorschlag)",
    "Double-click Type to set it for every zone of the category (a room's own type still wins). Zones that hold "
    "other zones, such as a plot or the gross area of a building, are suggested as not a room.":
        "Doppelklick auf Art setzt sie für jede Zone der Kategorie (die Art eines einzelnen Raums hat Vorrang). Zonen, "
        "die andere Zonen enthalten, etwa ein Flurstück oder die Bruttofläche eines Gebäudes, werden als kein Raum "
        "vorgeschlagen.",
    "{count} zone(s) the current view hides are left out. ":
        "{count} Zone(n), die die aktuelle Ansicht ausblendet, bleiben unberücksichtigt. ",
    "{count} zone(s) are not rooms (plot, gross area) and are ignored. ":
        "{count} Zone(n) sind keine Räume (Grundstück, Bruttofläche) und werden ignoriert. ",
    "Reading the terrain...": "Gelände wird gelesen...",
    "Reading the zone volumes...": "Zonenvolumen werden gelesen...",
    "left out of R, as it has no value: {names}": "ohne Wert, daher nicht in R: {names}",
    "{area} m² of the floor have no zone below but a slab: taken as a space at the room's temperature; give it a "
    "zone if it is not":
        "{area} m² des Bodens haben keine Zone darunter, aber eine Decke: als Raum mit der Raumtemperatur gerechnet; "
        "sonst dort eine Zone anlegen",
    "{area} m² of the ceiling have no zone above but a slab: taken as a space at the room's temperature; give it a "
    "zone if it is not":
        "{area} m² der Decke haben keine Zone darüber, aber eine Decke: als Raum mit der Raumtemperatur gerechnet; "
        "sonst dort eine Zone anlegen",
    "V is Archicad's zone volume, cut by roofs and solid operations":
        "V ist das Zonenvolumen von Archicad, beschnitten durch Dächer und Solid-Operationen",
    "spaces without a zone taken at the room's temperature": "Bereiche ohne Zone mit der Raumtemperatur gerechnet",
    "room types suggested from zone names (heated, unheated)":
        "Raumarten aus den Zonennamen vorgeschlagen (beheizt, unbeheizt)",
    "Ground level m": "Geländehöhe m",
    "Source of the ground level": "Herkunft der Geländehöhe",
    "yes": "ja",
    "Rooms": "Räume",
    "Only rooms to check (new, changed or with a suggested type)":
        "Nur zu prüfende Räume (neu, geändert oder mit vorgeschlagener Art)",
    "Double-click Type, θint, n_min or f_RH to change it; empty it to go back to the suggestion.":
        "Doppelklick auf Art, θint, n_min oder f_RH ändert den Wert; leer lassen für den Vorschlag.",
    "Check": "Prüfen",
    "No.": "Nr.",
    "Name": "Name",
    "Type": "Art",
    "Source": "Herkunft",
    "Notes": "Hinweise",
    "Constructions": "Bauteile",
    "U-values by construction and what is behind it. Double-click Your U to enter a value (for example from your "
    "licensed copy of the norm or a product data sheet); empty it to go back to the derived or suggested one.":
        "U-Werte je Aufbau und angrenzendem Bereich. Doppelklick auf Ihr U, um einen Wert einzugeben (etwa aus Ihrer "
        "lizenzierten Norm oder einem Produktdatenblatt); leer lassen für den hergeleiteten oder vorgeschlagenen.",
    "Part": "Bauteil",
    "Behind it": "Grenzt an",
    "Construction": "Aufbau",
    "Derived U": "Hergeleitetes U",
    "Your U": "Ihr U",
    "Used U": "Verwendetes U",
    "Results": "Ergebnisse",
    "Press Calculate.": "Berechnen drücken.",
    "Write to model (only when you press Write to model)": "In Modell schreiben (nur mit In Modell schreiben)",
    "Design heat load (W) to": "Norm-Heizlast (W) in",
    "Specific heat load (W/m²) to": "Spezifische Heizlast (W/m²) in",
    "Internal temperature (°C) to": "Norm-Innentemperatur (°C) in",
    "Pick editable number or text properties of the zones (create them in the Property Manager first). Leave a "
    "field empty to skip it.":
        "Bearbeitbare Zahl- oder Texteigenschaften der Zonen wählen (vorher im Eigenschaften-Manager anlegen). Leer "
        "lassen, um ein Feld zu überspringen.",
    # messages
    "Reading the project...": "Projekt wird gelesen...",
    "Reading the model...": "Modell wird gelesen...",
    "Reading the stories...": "Geschosse werden gelesen...",
    "Reading the zones...": "Zonen werden gelesen...",
    "Reading the walls...": "Wände werden gelesen...",
    "Reading the curtain walls...": "Vorhangfassaden werden gelesen...",
    "Reading the windows and doors...": "Fenster und Türen werden gelesen...",
    "Reading the slabs and roofs...": "Decken und Dächer werden gelesen...",
    "Reading the composites and building materials...": "Mehrschichtige Bauteile und Baustoffe werden gelesen...",
    "Finding the boundaries of the rooms...": "Raumumschließende Bauteile werden ermittelt...",
    "Finding the boundaries of the rooms... {done} / {total}": "Raumumschließende Bauteile werden ermittelt... {done} / {total}",
    "The composites could not be read: {error}": "Die mehrschichtigen Bauteile konnten nicht gelesen werden: {error}",
    "The building materials could not be read: {error}": "Die Baustoffe konnten nicht gelesen werden: {error}",
    "Composite": "Mehrschichtiges Bauteil",
    "no thermal conductivity: {materials}": "keine Wärmeleitfähigkeit: {materials}",
    "Complex profile": "Komplexes Profil",
    "the layers of a complex profile are not read": "die Schichten eines komplexen Profils werden nicht gelesen",
    "Unknown construction": "Unbekannter Aufbau",
    "Unknown construction (no element found)": "Unbekannter Aufbau (kein Bauteil gefunden)",
    "the external outline could not be built; internal lengths are used":
        "der Außenumriss ließ sich nicht bilden; es werden Innenmaße verwendet",
    "parts of the outline have no wall or zone behind them; counted as outside":
        "Teile des Umrisses haben keine Wand oder Zone dahinter; als außen gerechnet",
    "curved zone edges are taken as straight": "gekrümmte Zonenkanten werden gerade gerechnet",
    "{count} window(s) or door(s) in curved, polygonal or missing walls are not counted":
        "{count} Fenster oder Türen in gekrümmten, polygonalen oder fehlenden Wänden werden nicht gerechnet",
    "Measurement basis of the report: {basis}.": "Maßbezug des Berichts: {basis}.",
    "The data set requires {basis}; the result does not follow it.":
        "Der Datensatz verlangt {basis}; das Ergebnis folgt ihm nicht.",
    "{count} zone(s) picked. Rooms outside the picked ones still count as neighbours.":
        "{count} Zone(n) gewählt. Räume außerhalb zählen weiter als Nachbarn.",
    "Stopped.": "Abgebrochen.",
    "{zones} zone(s) read, {heated} heated. ": "{zones} Zone(n) gelesen, {heated} beheizt. ",
    "{count} room(s) are new or changed: see the Rooms tab. ":
        "{count} Raum/Räume sind neu oder geändert: siehe Registerkarte Räume. ",
    "Note: ": "Hinweis: ",
    "The model has no zones. Every room needs a zone.": "Das Modell hat keine Zonen. Jeder Raum braucht eine Zone.",
    "new": "neu",
    "changed": "geändert",
    "type?": "Art?",
    "U?": "U?",
    "heat balance of the unheated room": "Wärmebilanz des unbeheizten Raums",
    "worked out by Calculate": "wird mit Berechnen ermittelt",
    "project default": "Projektvorgabe",
    "Enter a number, or nothing to use the suggestion.": "Eine Zahl eingeben, oder nichts für den Vorschlag.",
    "Select the zones of the building or part in Archicad first.":
        "Wählen Sie zuerst die Zonen des Gebäudes oder Teils in Archicad aus.",
    "{count} zone(s) picked.": "{count} Zone(n) gewählt.",
    "per room (EN ISO 13370)": "je Raum (DIN EN ISO 13370)",
    "R from the building materials, Rsi/Rse of EN ISO 6946":
        "R aus den Baustoffen, Rsi/Rse nach DIN EN ISO 6946",
    "A U-value must be a positive number, or nothing.": "Ein U-Wert muss eine positive Zahl sein, oder leer.",
    "Enter {label} on the Project tab.": "{label} auf der Registerkarte Projekt eingeben.",
    "The design external temperature must be below the room temperatures.":
        "Die Norm-Außentemperatur muss unter den Raumtemperaturen liegen.",
    "your equivalent U-value to the ground": "Ihr äquivalenter U-Wert gegen Erdreich",
    "EN ISO 13370, B' = {b} m, z = {z} m": "DIN EN ISO 13370, B' = {b} m, z = {z} m",
    "EN ISO 13370 basement wall, z = {z} m": "DIN EN ISO 13370 Kellerwand, z = {z} m",
    "Read the model first; it needs zones.": "Zuerst das Modell lesen; es braucht Zonen.",
    "Calculating...": "Wird berechnet...",
    "no U-value for {name}": "kein U-Wert für {name}",
    "{count} heated room(s), {total} W in all.": "{count} beheizte(r) Raum/Räume, zusammen {total} W.",
    "{count} construction(s) have no U-value and are left out: see the Constructions tab.":
        "{count} Aufbau/Aufbauten ohne U-Wert bleiben unberücksichtigt: siehe Registerkarte Bauteile.",
    "the measurement basis is not the one the data set requires ({basis})":
        "der Maßbezug ist nicht der vom Datensatz verlangte ({basis})",
    "U-values to the ground (EN ISO 13370)": "U-Werte gegen Erdreich (DIN EN ISO 13370)",
    "U-values of {count} boundary part(s)": "U-Werte von {count} Bauteilfläche(n)",
    "room temperatures": "Raumtemperaturen",
    "temperatures of unheated rooms (heat balance)": "Temperaturen unbeheizter Räume (Wärmebilanz)",
    "physically derived values are used instead of the norm's: {items}":
        "statt der Normwerte werden physikalisch hergeleitete Werte verwendet: {items}",
    "suggested defaults are used: {items}": "es werden Vorschlagswerte verwendet: {items}",
    "Building": "Gebäude",
    "Sum of the rooms": "Summe der Räume",
    "Measurement basis: {basis}. ": "Maßbezug: {basis}. ",
    "All inputs are your entries, values from the model or norm-based values; the result follows the method as far "
    "as this script implements it.":
        "Alle Eingaben sind Ihre Eingaben, Modellwerte oder normbasierte Werte; das Ergebnis folgt dem Verfahren, "
        "soweit dieses Skript es umsetzt.",
    "The result does not fully follow the norm: ": "Das Ergebnis folgt der Norm nicht vollständig: ",
    "Double-click a room to select its zone in Archicad.": "Doppelklick auf einen Raum wählt seine Zone in Archicad.",
    "Selected {count} zone(s) in Archicad.": "{count} Zone(n) in Archicad ausgewählt.",
    "Press Calculate first; there is nothing to export yet.": "Zuerst Berechnen drücken; es gibt noch nichts zu exportieren.",
    "Export the heat load": "Heizlast exportieren",
    "Heat load {stamp}.xlsx": "Heizlast {stamp}.xlsx",
    "Cannot write {path}: {error}": "{path} kann nicht geschrieben werden: {error}",
    "Exported {count} room(s) to {path}. The Excel workbook also holds the boundaries, inputs and report.":
        "{count} Raum/Räume nach {path} exportiert. Die Excel-Arbeitsmappe enthält auch Bauteilflächen, Eingaben und Bericht.",
    "Exported {count} room(s) to {path}.": "{count} Raum/Räume nach {path} exportiert.",
    "Room": "Raum",
    "Neighbour": "Nachbarraum",
    "Source of U": "Herkunft von U",
    "Factor": "Faktor",
    "behind": "dahinter",
    "Building (sum of the rooms)": "Gebäude (Summe der Räume)",
    "Storey {name}: exterior walls touch / floor with no room below":
        "Geschoss {name}: Außenwände grenzen an / Boden ohne Raum darunter",
    "Temperature of the unheated room {room}": "Temperatur des unbeheizten Raums {room}",
    "Input": "Eingabe",
    "Value": "Wert",
    "Unit": "Einheit",
    "Reference": "Quelle",
    "Layers": "Schichten",
    "per room (EN ISO 13370), see Boundaries": "je Raum (DIN EN ISO 13370), siehe Bauteilflächen",
    "Date": "Datum",
    "Script": "Skript",
    "EN 12831-1: design heat load = transmission + ventilation + heating-up, per room":
        "DIN EN 12831-1: Norm-Heizlast = Transmission + Lüftung + Aufheizleistung, je Raum",
    "Follows the norm": "Normgerecht",
    "yes, as far as this script implements it": "ja, soweit dieses Skript das Verfahren umsetzt",
    "no": "nein",
    "Note": "Hinweis",
    "Rooms outside the calculated ones count as neighbours with their own temperatures.":
        "Räume außerhalb der berechneten zählen als Nachbarn mit ihren eigenen Temperaturen.",
    "The building total is the sum of the rooms, not the building heat load of the norm.":
        "Die Gebäudesumme ist die Summe der Räume, nicht die Gebäude-Heizlast der Norm.",
    "Boundaries": "Bauteilflächen",
    "Storeys": "Geschosse",
    "Inputs": "Eingaben",
    "Report": "Bericht",
    "Item": "Punkt",
    "Press Calculate first; there is nothing to write yet.": "Zuerst Berechnen drücken; es gibt noch nichts zu schreiben.",
    "Pick at least one property to write to (Results tab).":
        "Mindestens eine Eigenschaft zum Schreiben wählen (Registerkarte Ergebnisse).",
    "Write the results of {count} room(s) into the properties {names} of their zones?\n\nThis can be undone in "
    "Archicad with Undo.":
        "Die Ergebnisse von {count} Raum/Räumen in die Eigenschaften {names} ihrer Zonen schreiben?\n\nDas lässt "
        "sich in Archicad mit Rückgängig zurücknehmen.",
    "Writing the results...": "Ergebnisse werden geschrieben...",
    "{failed} of {count} value(s) were not written: is the property available for zones? See the palette's output.":
        "{failed} von {count} Wert(en) wurden nicht geschrieben: ist die Eigenschaft für Zonen verfügbar? Siehe die "
        "Ausgabe der Palette.",
    "Wrote {count} value(s) into the zones.": "{count} Wert(e) in die Zonen geschrieben.",
    "required: ": "erforderlich: ",
    "{label} cannot be negative.": "{label} kann nicht negativ sein.",
    "The heat recovery efficiency is a share below 1 (0.8 for 80 %).":
        "Der Wärmebereitstellungsgrad ist ein Anteil unter 1 (0,8 für 80 %).",
    "Pick the zones to calculate with Use selected zones, or calculate every room.":
        "Die zu berechnenden Zonen mit Ausgewählte Zonen übernehmen wählen, oder alle Räume berechnen.",
    # U-values read per element
    "U-values of windows, doors and curtain walls read per element from a property":
        "U-Werte von Fenstern, Türen und Vorhangfassaden je Bauteil aus einer Eigenschaft",
    "Reading the U-values of the windows, doors and curtain walls...":
        "U-Werte der Fenster, Türen und Vorhangfassaden werden gelesen...",
    "{part}: {count} of {total} have a U-value in {property}; the others fall back to your entry for their library "
    "part (or for all curtain walls), else the suggestion (U?).":
        "{part}: {count} von {total} haben einen U-Wert in {property}; die übrigen nehmen Ihre Eingabe für ihr "
        "Bibliothekselement (oder für alle Vorhangfassaden), sonst den Vorschlag (U?).",
    "{part}: {property} found by its name.": "{part}: {property} über den Namen gefunden.",
    "{part}: no property is named {names}; close: {labels}. Pick one if it holds the U-value.":
        "{part}: keine Eigenschaft heißt {names}; ähnlich: {labels}. Eine wählen, wenn sie den U-Wert enthält.",
    "{part}: no single property named {names} is clearly for it ({labels}); pick the one to read.":
        "{part}: keine einzelne Eigenschaft namens {names} gehört eindeutig dazu ({labels}); die zu lesende wählen.",
    "{part}: this project has no property named {names}; no U-values are read. Pick a property if one holds them.":
        "{part}: dieses Projekt hat keine Eigenschaft namens {names}; es werden keine U-Werte gelesen. Eine "
        "Eigenschaft wählen, wenn eine sie enthält.",
    "Pick a number or text property to read each element's U-value from; leave it empty to use one value per library "
    "part (curtain walls: one value).":
        "Eine Zahl- oder Texteigenschaft wählen, aus der der U-Wert jedes Bauteils gelesen wird; leer lassen für einen "
        "Wert je Bibliothekselement (Vorhangfassaden: ein Wert).",
    "property {name}": "Eigenschaft {name}",
    "no value in {name}": "kein Wert in {name}",
    "U-value of each {part} from the property": "U-Wert je {part} aus der Eigenschaft",
    "found by its name with ResolveNames": "über den Namen mit ResolveNames gefunden",
}


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    LANGUAGE = pick_language()
    RoomHeatLoad().run()
