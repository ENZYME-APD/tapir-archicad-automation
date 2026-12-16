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
  structures (thermal conductivity, EN ISO 6946 surface resistances), from your entries, or from
  suggested defaults; the heat loss to the ground follows the EN ISO 13370 equations.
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
PROBES = (0.12, 0.35)   # the points beyond a wall's far face where the zone on the other side is looked for
MAX_WALL = 1.2          # a hit thicker than this runs along a wall, not across it
MIN_AREA = 0.05         # m2: smaller floor and ceiling parts are left out
SLAB_TOLERANCE = 0.6    # a slab is the floor or ceiling of a zone when it is this close to its bottom or top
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

ROOM_TYPES = {"heated": "Heated", "unheated": "Unheated", "outside": "Outside (not a room)"}

STORY_WALLS = {"outside": "Outside air", "ground": "Ground"}
STORY_FLOOR = {"ground": "Ground", "outside": "Outside air"}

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
     "kind": "suggested", "ref": "project zero"},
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

# Suggested room temperatures by words in the zone name; every other heated room gets 20 °C.
ROOM_TEMPERATURE_REF = "commonly published design temperature (24 °C bathrooms, 20 °C other rooms); check it against your national annex"
WARM_ROOMS = re.compile(r"bath|bad\b|bäder|bade|shower|dusch", re.IGNORECASE)
UNHEATED_ROOMS = re.compile(r"garage|carport|unbeheizt|unheated", re.IGNORECASE)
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
    """ Reads the zones and the elements around them, and finds for every zone what bounds it. """

    def __init__(self, progress):
        self.progress = progress
        self.notes: list[str] = []
        self.stories: dict[int, dict] = {}
        self.zones: dict[str, dict] = {}
        self.walls: list[dict] = []
        self.slabs: list[dict] = []
        self.roofs: list[dict] = []
        self.openings: list[dict] = []
        self.element_base: dict[str, str] = {}
        self.bases: dict[str, dict] = {}
        self.wall_thickness: dict[int, list[float]] = {}

    @staticmethod
    def _of_type(element_type: str, fields: list[str]) -> list[dict]:
        try:
            ids = run_tapir("GetElementsByType", {"elementType": element_type}).get("elements", [])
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
        self.progress(_("Reading the composites and building materials..."), 6, steps)
        self._read_constructions()
        self.progress(_("Finding the boundaries of the rooms..."), 7, steps)
        self._analyse()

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
            "bottom": bottom, "height": height, "area": polygon.area, "volume": polygon.area * height,
            "pieces": [], "openings": [], "below": [], "above": [], "floorSlab": None, "ceilingSlab": None,
            "roof": None, "areaExt": polygon.area, "heightExt": height, "notes": [],
            "arcs": bool(d.get("polygonArcs")),
        }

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
        self.slabs.append({"guid": guid, "polygon": polygon, "top": top, "bottom": top - thickness,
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
        self.roofs.append({"guid": guid, "polygon": polygon, "slope": slope, "thickness": thickness,
                           "pitch": math.degrees(float(angle))})
        self._base_of(guid, d, thickness)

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

    # -- boundaries --

    def _spans(self, wall: dict, zone: dict) -> bool:
        if wall["kind"] == "cw":
            return wall["floor"] == zone["floor"]
        top = zone["bottom"] + zone["height"]
        overlap = min(wall["top"], top) - max(wall["bottom"], zone["bottom"])
        return overlap >= min(0.3, 0.5 * zone["height"])

    def _zone_at(self, point, floor: int) -> dict | None:
        tree, items = self.zone_trees.get(floor, (None, []))
        if tree is None:
            return None
        pt = Point(point)
        for index in tree.query(pt):
            zone = items[int(index)]
            if zone["polygon"].covers(pt):
                return zone
        return None

    def _hit(self, p, n, zone: dict) -> dict | None:
        """ The wall or curtain wall behind a point of the zone outline, looking outwards, and the zone on its
        other side. None when nothing is there; ambiguous when the probe runs along a wall. """
        start = (p[0] - n[0] * BACK, p[1] - n[1] * BACK)
        ray = LineString([start, (p[0] + n[0] * REACH, p[1] + n[1] * REACH)])
        best = None
        for index in self.wall_tree.query(ray):
            wall = self.walls[int(index)]
            if not self._spans(wall, zone):
                continue
            for piece in lines_of(wall["body"].intersection(ray)):
                ts = [(x - start[0]) * n[0] + (y - start[1]) * n[1] for x, y in piece.coords]
                t0, t1 = min(ts), max(ts)
                # a body the probe starts in runs along it (a wall meeting this one at a corner)
                if t1 - t0 < 0.01 or t1 <= BACK + 0.01 or t0 > BACK + NEAR or t0 < 0.005:
                    continue
                rank = (round(abs(t0 - BACK), 3), 0 if wall["kind"] == "wall" else 1)
                if best is None or rank < best[0]:
                    best = (rank, wall, t0, t1)
        if best is None:
            return None
        _rank, wall, t0, t1 = best
        if t1 - t0 > MAX_WALL:
            return {"ambiguous": True}
        other = None
        for probe in PROBES:
            q = (start[0] + n[0] * (t1 + probe), start[1] + n[1] * (t1 + probe))
            other = self._zone_at(q, zone["floor"])
            if other is not None:
                break
        if other is zone:
            return {"ambiguous": True}
        return {"element": wall["guid"], "kind": wall["kind"], "neighbour": other["guid"] if other else None,
                "far": t1 - BACK, "mid": (t0 + t1) / 2.0 - BACK}

    def _analyse(self) -> None:
        bodies = [w["body"] for w in self.walls]
        self.wall_tree = STRtree(bodies) if bodies else None
        by_floor: dict[int, list[dict]] = {}
        for zone in self.zones.values():
            by_floor.setdefault(zone["floor"], []).append(zone)
        self.zone_trees = {floor: (STRtree([z["polygon"] for z in items]), items) for floor, items in by_floor.items()}
        for wall in self.walls:
            if wall["kind"] == "wall" and wall["thickness"]:
                self.wall_thickness.setdefault(wall["floor"], []).append(wall["thickness"])

        zones = list(self.zones.values())
        last = time.monotonic()
        for number, zone in enumerate(zones, start=1):
            if time.monotonic() - last > 0.3:
                self.progress(_("Finding the boundaries of the rooms... {done} / {total}", done=number,
                                total=len(zones)), number, len(zones))
                last = time.monotonic()
            self._sides(zone)
            self._floors_and_ceilings(zone, by_floor)
        self._place_openings()

    def _sides(self, zone: dict) -> None:
        polygon = zone["polygon"]
        rings = [polygon.exterior] + list(polygon.interiors)
        totals: dict[tuple, dict] = {}
        offsets = []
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
                    common = Counter((h["element"], h["neighbour"]) for h in found).most_common(1)[0][0]
                    fallback = next(h for h in found if (h["element"], h["neighbour"]) == common)
                    samples = [h if h and not h.get("ambiguous") else fallback for h in hits]
                else:
                    middle = (a[0] + u[0] * length / 2 + n[0] * PROBES[0], a[1] + u[1] * length / 2 + n[1] * PROBES[0])
                    other = self._zone_at(middle, zone["floor"])
                    if other is not None and other is not zone:
                        samples = [{"open": other["guid"]}] * count
                    else:
                        samples = [{"element": None, "kind": "unknown", "neighbour": None, "far": 0.0, "mid": 0.0}] * count
                edges.append((piece, samples))
            if ring_index == 0:
                distances = []
                for piece, samples in edges:
                    weighted = [(s["far"] if s["neighbour"] is None else s["mid"]) for s in samples if "element" in s]
                    distances.append(max(0.0, sum(weighted) / len(samples)) if samples and weighted else 0.0)
                offsets = distances
            factors = [1.0] * len(edges)
            if ring_index == 0 and edges:
                corners = offset_ring(points, offsets)
                outer = Polygon(corners) if len(corners) >= 3 else None
                if outer is not None and outer.is_valid and polygon.area * 0.8 < outer.area < polygon.area * 3.0:
                    zone["areaExt"] = outer.area - sum(Polygon(h).area for h in polygon.interiors)
                    zone["outerPolygon"] = outer
                    for i in range(len(points)):
                        old = math.dist(points[i], points[(i + 1) % len(points)])
                        new = math.dist(corners[i], corners[(i + 1) % len(corners)])
                        factors[i] = min(2.0, max(0.5, new / old)) if old > EPSILON else 1.0
                else:
                    zone["notes"].append(_("the external outline could not be built; internal lengths are used"))
            for (piece, samples), factor in zip(edges, factors):
                for s in samples:
                    if "open" in s:
                        continue
                    key = (s["element"], s["kind"], s["neighbour"])
                    entry = totals.setdefault(key, {"element": s["element"], "kind": s["kind"],
                                                    "neighbour": s["neighbour"], "length": 0.0, "lengthExt": 0.0})
                    entry["length"] += piece
                    entry["lengthExt"] += piece * factor
        zone["pieces"] = list(totals.values())
        if any(p["kind"] == "unknown" for p in zone["pieces"]):
            zone["notes"].append(_("parts of the outline have no wall or zone behind them; counted as outside"))
        if zone["arcs"]:
            zone["notes"].append(_("curved zone edges are taken as straight"))

    def _floors_and_ceilings(self, zone: dict, by_floor: dict) -> None:
        polygon = zone["polygon"]
        for key, floor in (("below", zone["floor"] - 1), ("above", zone["floor"] + 1)):
            for other in by_floor.get(floor, []):
                if not polygon.intersects(other["polygon"]):
                    continue
                area = polygon.intersection(other["polygon"]).area
                if area > MIN_AREA:
                    zone[key].append((other["guid"], area))
        bottom, top = zone["bottom"], zone["bottom"] + zone["height"]

        def nearest(distance_of):
            best = None
            for slab in self.slabs:
                if not slab["polygon"].intersects(polygon):
                    continue
                overlap = slab["polygon"].intersection(polygon).area
                if overlap < 0.1 * zone["area"]:
                    continue
                distance = distance_of(slab)
                if distance <= SLAB_TOLERANCE and (best is None or (distance, -overlap) < best[0]):
                    best = ((distance, -overlap), slab)
            return best[1] if best else None

        def gap(level, slab):
            return 0.0 if slab["bottom"] - 0.05 <= level <= slab["top"] + 0.05 else min(abs(level - slab["bottom"]),
                                                                                       abs(level - slab["top"]))

        zone["floorSlab"] = nearest(lambda slab: gap(bottom, slab))
        zone["ceilingSlab"] = nearest(lambda slab: gap(top, slab))
        if zone["ceilingSlab"] is None:
            best = None
            for roof in self.roofs:
                if roof["polygon"].intersects(polygon):
                    overlap = roof["polygon"].intersection(polygon).area
                    if overlap > 0.1 * zone["area"] and (best is None or overlap > best[0]):
                        best = (overlap, roof)
            zone["roof"] = best[1] if best else None
        story = self.stories.get(zone["floor"], {})
        ceiling = zone["ceilingSlab"] or zone["roof"]
        if story.get("next") is not None:
            zone["heightExt"] = story["next"] - story["level"]
        else:
            zone["heightExt"] = zone["height"] + (ceiling["thickness"] if ceiling else 0.0)

    def _place_openings(self) -> None:
        walls = {w["guid"]: w for w in self.walls if w["kind"] == "wall"}
        skipped = 0
        for opening in self.openings:
            wall = walls.get(opening["wall"])
            axis = wall.get("axis") if wall else None
            if axis is None or not axis.straight:
                skipped += 1
                continue
            low, high = axis.s_range
            sides = [self._zone_at(axis.world(opening["center"], s), opening["floor"])
                     for s in (high + PROBES[0], low - PROBES[0])]
            if sides[0] is None and sides[1] is None:
                continue
            for this, other in ((sides[0], sides[1]), (sides[1], sides[0])):
                if this is None:
                    continue
                this["openings"].append({**opening, "neighbour": other["guid"] if other else None})
        if skipped:
            self.notes.append(_("{count} window(s) or door(s) in curved, polygonal or missing walls are not counted",
                                count=skipped))


# ---- the window ----

class RoomHeatLoad:
    def __init__(self):
        self.model: ModelReader | None = None
        self.project_name = "Untitled"
        self.data: dict = {"parameters": {}, "stories": {}, "rooms": {}, "constructions": {}, "scope": {}}
        self.statuses: dict[str, str] = {}
        self.construction_rows: dict[str, dict] = {}
        self.results: list[dict] = []
        self.lines: list[dict] = []
        self.unheated_temperatures: dict[str, float] = {}
        self.properties: dict[str, dict] = {}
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
        rows = [(_("National data set"), self.data_set, [_(d["label"]) for d in DATA_SETS.values()]),
                (_("Measurement basis"), self.measurement, [_(m) for m in MEASUREMENTS.values()]),
                (_("Ventilation"), self.ventilation, [_(v) for v in VENTILATION.values()]),
                (_("Language (from the next start)"), self.language, [_(v) for v in LANGUAGES.values()])]
        for row, (label, var, values) in enumerate(rows):
            ttk.Label(method, text=label).grid(row=row, column=0, sticky="w", pady=2)
            box = ttk.Combobox(method, textvariable=var, values=values, state="readonly", width=52)
            box.grid(row=row, column=1, sticky="w", padx=(8, 0), pady=2)
            box.bind("<<ComboboxSelected>>", lambda _e: self._inputs_changed())
        self.basis_note = ttk.Label(method, text="", style="Muted.TLabel", wraplength=520, justify="left")
        self.basis_note.grid(row=len(rows), column=0, columnspan=2, sticky="w", pady=(4, 0))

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

        stories = ttk.LabelFrame(tab, text=_("Storeys: what is outside the rooms"), padding=(10, 6))
        stories.grid(row=1, column=1, sticky="nsew", pady=(8, 0))
        stories.columnconfigure(0, weight=1)
        stories.rowconfigure(0, weight=1)
        self.story_tree = make_tree(stories, [("story", _("Storey"), 160, "w"),
                                              ("walls", _("Exterior walls touch"), 130, "w"),
                                              ("floor", _("Floor with no room below"), 160, "w")], height=8)
        self.story_tree.container.grid(row=0, column=0, sticky="nsew")
        self.story_tree.bind("<Double-1>", self._edit_story)
        ttk.Label(stories, text=_("Double-click a value to change it. A zone with nothing behind its wall is outside "
                                  "air (or ground); unheated spaces need a zone of their own."),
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
        tab.rowconfigure(1, weight=1)
        ttk.Label(tab, text=_("U-values by construction and what is behind it. Double-click Your U to enter a value "
                              "(for example from your licensed copy of the norm or a product data sheet); empty it to "
                              "go back to the derived or suggested one."), style="Muted.TLabel",
                  wraplength=1100, justify="left").grid(row=0, column=0, sticky="w", pady=(0, 6))
        self.construction_tree = make_tree(tab, [("check", _("Check"), 60, "w"), ("part", _("Part"), 100, "w"),
                                                 ("use", _("Behind it"), 110, "w"), ("name", _("Construction"), 260, "w"),
                                                 ("r", "R m²K/W", 70, "e"), ("derived", _("Derived U"), 90, "e"),
                                                 ("entry", _("Your U"), 70, "e"), ("used", _("Used U"), 70, "e"),
                                                 ("source", _("Source"), 160, "w"), ("area", "A m²", 70, "e"),
                                                 ("note", _("Notes"), 240, "w")], height=16)
        self.construction_tree.container.grid(row=1, column=0, sticky="nsew")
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
        self._load_data()
        self.read_model()

    def _load_properties(self) -> None:
        try:
            properties = run_tapir("GetAllProperties").get("properties", [])
        except ArchicadError as e:
            print(f"No properties: {e}")
            properties = []
        self.properties = {}
        for p in properties:
            if "propertyId" not in p or not p.get("propertyIsEditable"):
                continue
            if p.get("propertyValueType") not in ("Real", "Integer", "String"):
                continue
            if p.get("propertyCollectionType", "Single") != "Single":
                continue
            label = f"{p.get('propertyGroupName', '')} / {p.get('propertyName', '')}"
            self.properties[label] = {"id": p["propertyId"], "type": p.get("propertyValueType")}
        names = [""] + sorted(self.properties, key=str.lower)
        for box in self.write_boxes:
            box.configure(values=names)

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
                               "ventilation": self._ventilation()}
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
        reader = ModelReader(self._progress)
        try:
            with self.window.busy(_("Reading the model...")):
                reader.read()
        except Stopped:
            self.window.set_status(_("Stopped."), "warning")
            return
        finally:
            end_progress()
        self.model = reader
        self._prepare_rooms()
        self._show_stories()
        self._inputs_changed()
        self._show_rooms()
        heated = sum(1 for g in self.model.zones if self._room_type(g)[0] == "heated")
        to_check = sum(1 for g in self.model.zones if self.statuses.get(g))
        message = _("{zones} zone(s) read, {heated} heated. ", zones=len(self.model.zones), heated=heated)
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
                    abs(volume - zone["volume"]) > max(0.1, 0.005 * zone["volume"]) or \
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
        saved = self.data["stories"].get(str(index)) or {}
        floors_with_rooms = sorted({z["floor"] for z in self.model.zones.values()}) if self.model else []
        lowest = floors_with_rooms[0] if floors_with_rooms else 0
        walls = saved.get("walls") if saved.get("walls") in STORY_WALLS else ("ground" if index < 0 else "outside")
        # the lowest storey with rooms and every storey up to the ground floor rest on the ground
        floor = saved.get("floor") if saved.get("floor") in STORY_FLOOR else \
            ("ground" if index <= max(lowest, 0) else "outside")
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
        saved = (self.data["rooms"].get(guid) or {}).get("type")
        if saved in ROOM_TYPES:
            return saved, "entry"
        name = self.model.zones[guid]["name"] if self.model and guid in self.model.zones else ""
        if OUTSIDE_ROOMS.search(name):
            return "outside", "suggested"
        if UNHEATED_ROOMS.search(name):
            return "unheated", "suggested"
        return "heated", "suggested"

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
            if kind == "outside":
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
            tree.insert("", "end", iid=guid, tags=("check",) if check else (), values=(
                check, self.model.stories.get(zone["floor"], {}).get("name", zone["floor"]), zone["number"],
                zone["name"], type_text, fmt(theta, 1) if kind != "outside" else "",
                _(SOURCES[theta_source]) if kind != "outside" else "", fmt(n_min, 2) if kind != "outside" else "",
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
                    self._show_rooms()
                    self._collect_constructions()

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

    def _boundaries(self, guid: str) -> list[dict]:
        """ The boundaries of a zone with what is behind each, for the current story settings and measurement. """
        model = self.model
        zone = model.zones[guid]
        story = self._story(zone["floor"])
        external = self._measurement() == "external"
        ground_level, _s, _r = self._parameter("groundLevel")
        depth = max(0.0, (ground_level or 0.0) - zone["bottom"])
        result = []

        def behind(neighbour_guid: str | None, outside_use: str) -> tuple[str, str | None]:
            if neighbour_guid and neighbour_guid in model.zones and self._room_type(neighbour_guid)[0] != "outside":
                return "inside", neighbour_guid
            return outside_use, None

        floor_rest = zone["area"] - sum(a for _g, a in zone["below"] if self._room_type(_g)[0] != "outside")
        floor_slab = zone["floorSlab"]
        height = zone["height"]
        if external:
            height = zone["heightExt"]
            # external dimensions start at the underside of a floor slab on the ground or over outside air
            if floor_rest > 0.5 * zone["area"] and floor_slab is not None:
                height += floor_slab["thickness"]
        wall_use = "ground" if story["walls"] == "ground" and depth > 0 else "outside"
        for piece in zone["pieces"]:
            use, neighbour = behind(piece["neighbour"], wall_use)
            part = "glazing" if piece["kind"] == "cw" else "wall"
            base = "cw" if piece["kind"] == "cw" else model.element_base.get(piece["element"], "unknown") \
                if piece["element"] else "unknown"
            length = piece["lengthExt"] if external else piece["length"]
            result.append({"part": part, "use": use, "neighbour": neighbour, "area": length * height, "base": base,
                           "element": piece["element"], "depth": depth})
        for opening in zone["openings"]:
            use, neighbour = behind(opening["neighbour"], "outside")
            match = next((b for b in result if b["part"] == "wall" and b["element"] == opening["wall"]
                          and b["neighbour"] == neighbour), None) or \
                next((b for b in result if b["part"] == "wall" and b["element"] == opening["wall"]), None)
            if match is not None:
                match["area"] = max(0.0, match["area"] - opening["area"])
            result.append({"part": opening["kind"], "use": use, "neighbour": neighbour, "area": opening["area"],
                           "base": "lib:" + opening["libPart"], "element": opening["guid"], "depth": 0.0})
        scale = zone["areaExt"] / zone["area"] if external and zone["area"] > EPSILON else 1.0
        floor_base = model.element_base.get(floor_slab["guid"], "unknown") if floor_slab else "unknown"
        covered = 0.0
        for other, area in zone["below"]:
            if self._room_type(other)[0] == "outside":
                continue
            covered += area
            result.append({"part": "floor", "use": "inside", "neighbour": other, "area": area, "base": floor_base,
                           "element": floor_slab["guid"] if floor_slab else None, "depth": 0.0})
        rest = zone["area"] - covered
        if rest > MIN_AREA:
            use = "ground" if story["floor"] == "ground" else "outside"
            result.append({"part": "floor", "use": use, "neighbour": None, "area": rest * scale, "base": floor_base,
                           "element": floor_slab["guid"] if floor_slab else None, "depth": depth})
        ceiling = zone["ceilingSlab"]
        roof = zone["roof"] if ceiling is None else None
        ceiling_element = ceiling or roof
        ceiling_base = model.element_base.get(ceiling_element["guid"], "unknown") if ceiling_element else "unknown"
        covered = 0.0
        for other, area in zone["above"]:
            if self._room_type(other)[0] == "outside":
                continue
            covered += area
            result.append({"part": "ceiling", "use": "inside", "neighbour": other, "area": area,
                           "base": ceiling_base, "element": ceiling_element["guid"] if ceiling_element else None,
                           "depth": 0.0})
        rest = zone["area"] - covered
        if rest > MIN_AREA:
            slope = roof["slope"] if roof else 1.0
            result.append({"part": "ceiling", "use": "outside", "neighbour": None, "area": rest * scale * slope,
                           "base": ceiling_base, "element": ceiling_element["guid"] if ceiling_element else None,
                           "depth": 0.0})
        for b in result:
            b["key"] = f"{b['part']}|{b['use']}|{b['base']}"
        return [b for b in result if b["area"] > EPSILON]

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
        for guid in self.model.zones:
            if self._room_type(guid)[0] == "outside":
                continue
            for b in self._boundaries(guid):
                row = rows.setdefault(b["key"], {"key": b["key"], "part": b["part"], "use": b["use"],
                                                 "base": b["base"], "area": 0.0})
                row["area"] += b["area"]
        self.construction_rows = rows
        self._show_constructions()

    def _construction_u(self, key: str, part: str, use: str, base: str) -> tuple[float | None, str, str]:
        """ The U-value of a construction (not of the ground, which is worked out per room). """
        entry = parse_number((self.data["constructions"].get(key) or {}).get("u"))
        if entry is not None:
            return entry, "entry", ""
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
                                                                       self._base_name(r["base"])))
        for row in order:
            info = self.model.bases.get(row["base"]) or {}
            r = info.get("r")
            entry = (saved.get(row["key"]) or {}).get("u") or ""
            if row["use"] == "ground" and not entry:
                derived = _("per room (EN ISO 13370)") if r is not None else ""
                used, source, ref = (None, "derived", "") if r is not None else \
                    self._construction_u(row["key"], row["part"], row["use"], row["base"])
            else:
                derived = fmt(u_value(r, row["part"], row["use"]), 3) if r is not None and \
                    row["part"] in ("wall", "floor", "ceiling") and row["use"] != "ground" else ""
                used, source, ref = self._construction_u(row["key"], row["part"], row["use"], row["base"])
            check = _("new") if row["key"] not in saved else ""
            if source in ("suggested", "missing"):
                check = check or _("U?")
            note = "; ".join(n for n in (info.get("note", ""), ref if source == "suggested" else "") if n)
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
                return self._construction_u(b["key"], b["part"], b["use"], b["base"])
            lam = p["lambdaGround"]
            zone = self.model.zones[guid]
            thicknesses = self.model.wall_thickness.get(zone["floor"]) or [DEFAULT_WALL_THICKNESS]
            w = sum(thicknesses) / len(thicknesses)
            floor_info = self.model.bases.get(self.model.element_base.get((zone["floorSlab"] or {}).get("guid"), ""))
            r_floor = floor_info["r"] if floor_info and floor_info["r"] is not None else 1.0 / 0.35 - 0.21
            d_t = w + lam * (RSI["floor"] + r_floor + RSE)
            bd = b_dash.get(zone["floor"]) or 2.0 * math.sqrt(max(zone["area"], 1.0))
            if b["part"] == "floor":
                return ground_floor_u(bd, d_t, b["depth"], lam), "derived", \
                    _("EN ISO 13370, B' = {b} m, z = {z} m", b=fmt(bd, 2), z=fmt(b["depth"], 2))
            d_w = lam * (RSI["wall"] + r + RSE)
            return ground_wall_u(b["depth"], d_w, d_t, lam), "derived", \
                _("EN ISO 13370 basement wall, z = {z} m", z=fmt(b["depth"], 2))
        return self._construction_u(b["key"], b["part"], b["use"], b["base"])

    def _characteristic_dimensions(self) -> dict[int, float]:
        result = {}
        external = self._measurement() == "external"
        floors = {z["floor"] for z in self.model.zones.values()}
        for floor in floors:
            if self._story(floor)["floor"] != "ground":
                continue
            outlines = [(z.get("outerPolygon") if external and z.get("outerPolygon") is not None else z["polygon"])
                        for z in self.model.zones.values()
                        if z["floor"] == floor and self._room_type(z["guid"])[0] != "outside"]
            if outlines:
                # closing the gaps of the walls between the rooms gives the slab's outline
                footprint = unary_union([o.buffer(0.3, join_style="mitre") for o in outlines]).buffer(
                    -0.3, join_style="mitre")
                value = characteristic_dimension(footprint)
                if value:
                    result[floor] = value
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
        b_dash = self._characteristic_dimensions()
        boundaries = {g: self._boundaries(g) for g in zones if types[g] != "outside"}
        n_inf = p["n50"] * p["infiltration"]

        heated_temperatures = {}
        for g in zones:
            if types[g] == "heated":
                heated_temperatures[g] = self._room_value(g, "theta")[0]
        fixed = {g: parse_number((self.data["rooms"].get(g) or {}).get("theta")) for g in zones
                 if types[g] == "unheated"}
        mean_heated = sum(heated_temperatures.values()) / len(heated_temperatures) if heated_temperatures else 20.0
        estimates = {g: (fixed[g] if fixed[g] is not None else (mean_heated + p["thetaE"]) / 2.0)
                     for g in fixed}

        def temperature(g: str | None) -> float:
            if g is None:
                return p["thetaE"]
            if types.get(g) == "heated":
                return heated_temperatures[g]
            if types.get(g) == "unheated":
                return estimates[g]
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

        scope = set(zones)
        if self.scope.get() == "selection":
            scope = set(self.data["scope"].get("guids") or []) & set(zones)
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
                   "notes": list(zone["notes"]), **{c: 0.0 for c in CATEGORIES}}
            for b in boundaries[g]:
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
                                                                "volume": round(zone["volume"], 3),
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
            ["Φ_T W", "n_min 1/h", "Φ_V W", "f_RH W/m²", "Φ_RH W", "Φ_HL W", "W/m²", _("Notes"), "GUID"]
        rows = [[r["story"], r["number"], r["name"], round(r["theta"], 1), _(SOURCES[r["thetaSource"]]),
                 round(r["area"], 2), round(r["volume"], 2), *[round(r[c]) for c in CATEGORIES], round(r["phiT"]),
                 r["nMin"], round(r["phiV"]), r["fRH"], round(r["phiRH"]), round(r["phiHL"]),
                 round(r["specific"], 1) if r["specific"] is not None else "", "; ".join(r["notes"]), r["guid"]]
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
        for g, value in sorted(self.unheated_temperatures.items(), key=lambda item: zones[item[0]]["number"]):
            inputs.append([_("Temperature of the unheated room {room}",
                             room=f"{zones[g]['number']} {zones[g]['name']}".strip()), round(value, 1), "°C",
                           _(SOURCES["derived"]), _("heat balance of the unheated room")])
        input_headers = [_("Input"), _("Value"), _("Unit"), _("Source"), _("Reference")]
        construction_rows = []
        for key, row in self.construction_rows.items():
            info = self.model.bases.get(row["base"]) or {}
            used, source, ref = self._construction_u(key, row["part"], row["use"], row["base"])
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
                  [_("Archicad"), self.archicad_version], [_("Script"), "Room Heat Load 1.0.0 (Tapir marketplace)"],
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
    "project zero": "Projektnullpunkt",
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
    "Double-click a value to change it. A zone with nothing behind its wall is outside air (or ground); unheated "
    "spaces need a zone of their own.":
        "Doppelklick ändert einen Wert. Hinter einer Wand ohne Zone liegt Außenluft (oder Erdreich); unbeheizte "
        "Räume brauchen eine eigene Zone.",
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
}


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    LANGUAGE = pick_language()
    RoomHeatLoad().run()
