# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = [
#     "numpy==2.2.6",
#     "scipy==1.15.3",
#     "shapely==2.1.1",
# ]
# ///

# /// tapir
# category = "quality-assurance"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "1.8.1"
# changes = "model"
# ///

"""
Structural Scheme Check

A scheme-stage estimate of the structure, NOT structural design: an engineer designs the structure.

1. Column loads (load takedown): each slab's area is divided between the columns and load-bearing walls that carry
   it with a Voronoi diagram of the supports (walls sampled along their length), each cell clipped to the slab
   outline and holes. That is each column's tributary area on that floor. Its loads are the slab's self-weight
   (thickness x building material density), a superimposed dead load and the live load of the zones on it (a table
   per zone category or name), factored (default Eurocode 1.35 G + 1.5 Q, optionally with the live load reduction by
   area of EN 1991-1-1 6.3.1.2(10)). The loads are added story by story down the columns (a column continues below
   when one is within a tolerance in plan) to the foundation, with a preliminary square concrete section and a
   footing area.
2. Centres of mass and rigidity per story: the centre of mass of the self-weight of the story's slabs, walls and
   columns plus the superimposed dead load and psi2 times the live load; the centre of rigidity from the lateral
   stiffness of the load-bearing walls (cantilevers with bending and shear deformation) and columns (12 EI / h^3);
   the eccentricity, the torsional radii, the radius of gyration of the floor mass and the Eurocode 8 4.2.3.2(6)
   regularity check in plan (e0 <= 0.30 r, r >= ls), with the 5 % accidental eccentricity.

"Draw" draws the tributary areas as coloured fills with their loads, and both centres with a line between them, on
a layer of its own, after deleting the fills, texts and polylines already on that layer. Nothing else is changed.

The settings are saved in Documents/Tapir/StructuralSchemeCheck.json.
"""

import json
import math
import sys
import time
import tkinter as tk
from functools import partial
from pathlib import Path
from tkinter import filedialog, ttk

import numpy as np
import shapely
from scipy.spatial import Voronoi
from shapely import affinity
from shapely.geometry import GeometryCollection, LineString, MultiPolygon, Point, Polygon
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

try:
    from utilities.archicad import ArchicadError, batched, get_details_of_elements, item_errors, run_tapir
    from utilities.export import FILE_TYPES, write_table, write_workbook
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")


SCRIPT_NAME = "Structural Scheme Check"
DISCLAIMER = ("A scheme-stage estimate, not structural design: an engineer designs the structure. Check every number "
              "before you rely on it.")
EPSILON = 1e-6
GRAVITY = 9.80665  # m/s2: kg/m3 x GRAVITY / 1000 = kN/m3
# a column or wall carries a slab when its top is no more than this below the slab's bottom; a column continues in
# the one below when their ends are no more than this apart in height
HEIGHT_TOLERANCE = 0.5
# EN 1992-1-1: fcd = ALPHA_CC fck / GAMMA_C
ALPHA_CC = 0.85
GAMMA_C = 1.5
POISSON = 0.2  # concrete and masonry; G = E / (2 (1 + nu))
SHEAR_FACTOR = 1.2  # a rectangle's shear area is A / 1.2
PSI0 = 0.7  # EN 1990 Table A1.1, categories A to D: alpha_A = 5/7 psi0 + A0 / A
A0 = 10.0  # m2
MIN_SIDE = {"si": 0.25, "imp": 10 * 0.0254}
SIDE_STEP = {"si": 0.05, "imp": 2 * 0.0254}
FOOTING_STEP = {"si": 0.1, "imp": 3 * 0.0254}
LOAD_BEARING_GUID = "c852bd7d-1198-2802-7e37-e4925b997b8b"  # Structural Function: Load-Bearing, the same in every language
TRUE_TEXTS = {"true", "yes", "1", "x", "ja", "oui", "si", "sì", "да", "igen", "tak", "ano", "load-bearing", "loadbearing"}
ARC_STEP = math.radians(2.0)  # curved edges are read as chords of this angle
TEXT_MM = 2.0
MARKER_MM = 4.0

# units: SI and imperial. Kinds: L length, A area, P area load / pressure, S stress, F force, D density
FT = 0.3048
FACTORS = {"L": FT, "A": FT * FT, "P": 0.04788026, "S": 6.894757, "F": 4.4482216, "D": 16.018463}
UNIT_NAMES = {"si": {"L": "m", "A": "m²", "P": "kN/m²", "S": "MPa", "F": "kN", "D": "kg/m³"},
              "imp": {"L": "ft", "A": "ft²", "P": "psf", "S": "ksi", "F": "kip", "D": "lb/ft³"}}
UNITS = {"si": "Metric (kN, m, MPa)", "imp": "Imperial (kip, ft, ksi)"}

# the number fields of the window: key, label, kind, default (in SI units; converted when imperial is chosen)
FIELDS = [
    ("sdl", "Superimposed dead load", "P", "1.5"),
    ("liveDefault", "Live load where no zone matches", "P", "2.0"),
    ("gammaG", "γG (dead)", None, "1.35"),
    ("gammaQ", "γQ (live)", None, "1.5"),
    ("psi2", "ψ2 (live load in the seismic mass)", None, "0.3"),
    ("density", "Density when a material has none", "D", "2500"),
    ("fck", "Concrete strength fck", "S", "30"),
    ("utilisation", "Utilisation for the suggested section", None, "0.6"),
    ("soil", "Allowable soil pressure", "P", "200"),
    ("loadLimit", "Mark columns above this load (NEd)", "F", ""),
    ("utilLimit", "Mark columns above this utilisation", None, "1.0"),
    ("planTolerance", "Plan tolerance (column below, supports)", "L", "0.3"),
    ("wallSpacing", "Wall sampling along its length", "L", "0.5"),
]
FIELD_KINDS = {key: kind for key, _label, kind, _default in FIELDS}

# the tables' defaults in SI units (kN/m² and MPa), converted when imperial is chosen
LIVE_TABLE = ("residential, dwelling, apartment, bedroom, living = 2.0\noffice = 3.0\n"
              "corridor, circulation, stair = 3.0\nassembly, meeting, restaurant, classroom = 5.0\n"
              "retail, shop = 4.0\nstorage, archive, plant = 7.5\nparking, garage = 2.5")
E_TABLE = ("concrete, beton = 30000\nsteel, stahl, acier = 210000\nmasonry, brick, block, ziegel = 5000\n"
           "timber, wood, clt, glulam, holz = 11000\n* = 30000")

LOAD_BEARING_CHOICES = {"function": "Structural Function is Load-Bearing", "all": "All walls", "none": "No walls"}
DEFAULT_LAYER = "Structural scheme check"
# fills of the tributary areas, cycled per column; marked columns red, walls grey
PALETTE = [(0.62, 0.79, 0.95), (0.70, 0.90, 0.70), (0.99, 0.85, 0.60), (0.84, 0.75, 0.93), (0.98, 0.93, 0.62),
           (0.62, 0.89, 0.87), (0.95, 0.75, 0.85), (0.80, 0.86, 0.66)]
MARKED_COLOR = (1.0, 0.45, 0.45)
WALL_COLOR = (0.82, 0.82, 0.82)


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


SETTINGS_FILE = settings_folder() / "StructuralSchemeCheck.json"


def parse_number(text) -> float | None:
    try:
        value = float(str(text).strip().replace(",", "."))
    except ValueError:
        return None
    return value if math.isfinite(value) else None


def to_si(value: float, kind: str | None, unit: str) -> float:
    return value * FACTORS[kind] if unit == "imp" and kind else value


def from_si(value: float, kind: str | None, unit: str) -> float:
    return value / FACTORS[kind] if unit == "imp" and kind else value


def unit_name(kind: str | None, unit: str) -> str:
    return UNIT_NAMES[unit].get(kind, "") if kind else ""


def parse_table(text: str) -> list[tuple[list[str], float]] | None:
    """ Lines "key, other key = value" (or "key: value") in order; None when a line cannot be read. """
    rows = []
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        separator = "=" if "=" in line else ":"
        if separator not in line:
            return None
        keys, value = line.rsplit(separator, 1)
        number = parse_number(value)
        if number is None or number < 0:
            return None
        names = [k.strip().lower() for k in keys.split(",") if k.strip()]
        if not names:
            return None
        rows.append((names, number))
    return rows


def table_value(table: list[tuple[list[str], float]], *texts: str) -> float | None:
    """ The value of the first row one of whose keys is in one of the texts (in their order); "*" matches all. """
    for text in texts:
        low = (text or "").lower()
        if not low:
            continue
        for names, value in table:
            if any(name != "*" and name in low for name in names):
                return value
    for names, value in table:
        if "*" in names:
            return value
    return None


def convert_table(text: str, kind: str, old: str, new: str) -> str:
    """ The table with its values converted from the unit old to the unit new. """
    lines = []
    for line in text.splitlines():
        separator = "=" if "=" in line else ":"
        if separator in line:
            keys, value = line.rsplit(separator, 1)
            number = parse_number(value)
            if number is not None:
                line = f"{keys.rstrip()} {separator} {from_si(to_si(number, kind, old), kind, new):.4g}"
        lines.append(line)
    return "\n".join(lines)


def round_up(value: float, step: float) -> float:
    return math.ceil(value / step - 1e-9) * step


# ---- geometry ----

def _xy(point: dict) -> tuple[float, float]:
    return float(point["x"]), float(point["y"])


def arc_centre(start, end, angle: float) -> tuple[float, float]:
    """ The centre of an arc segment. Tapir's arc angle is positive when the arc lies on the right-hand side of the
    straight line from start to end, so it runs counterclockwise round the centre. """
    dx, dy = end[0] - start[0], end[1] - start[1]
    offset = 0.5 * math.cos(angle / 2.0) / math.sin(angle / 2.0)
    return (start[0] + end[0]) / 2.0 - dy * offset, (start[1] + end[1]) / 2.0 + dx * offset


def arc_points(start, centre, turn: float) -> list[tuple[float, float]]:
    """ The points of an arc from start, turned round the centre by an angle, without its two ends. """
    radius, first = math.dist(start, centre), math.atan2(start[1] - centre[1], start[0] - centre[0])
    steps = math.ceil(abs(turn) / ARC_STEP)
    return [(centre[0] + radius * math.cos(first + turn * k / steps), centre[1] + radius * math.sin(first + turn * k / steps))
            for k in range(1, steps)]


def read_ring(coordinates, arcs=None) -> list[tuple[float, float]]:
    """ A closed outline without its repeated last point, its arcs replaced by short chords. """
    points = [_xy(p) for p in coordinates or []]
    if len(points) > 1 and math.dist(points[0], points[-1]) < EPSILON:
        points.pop()
    angles = {(int(a["begIndex"]) % len(points), int(a["endIndex"]) % len(points)): float(a["arcAngle"])
              for a in arcs or []} if points else {}
    result = []
    for index, start in enumerate(points):
        following = (index + 1) % len(points)
        result.append(start)
        angle = angles.get((index, following)) or 0.0
        if abs(angle) > EPSILON:
            result += arc_points(start, arc_centre(start, points[following], angle), angle)
    return result


def follow_wall_arc(ring, centre, first: float, sweep: float) -> list[tuple[float, float]]:
    """ The outline of a curved wall with its curved sides, of which Archicad's cut fill gives only the ends: a side
    whose ends are equally far from the centre runs along the wall, counterclockwise from first over sweep. """
    before = math.pi - sweep / 2.0  # a mitred end lies a little before the start
    result = []
    for start, end in zip(ring, ring[1:] + ring[:1]):
        result.append(start)
        if abs(math.dist(start, centre) - math.dist(end, centre)) < 0.0001:
            a, b = ((math.atan2(p[1] - centre[1], p[0] - centre[0]) - first + before) % (2.0 * math.pi) for p in (start, end))
            result += arc_points(start, centre, b - a)
    return result


def polygon_with_holes(details: dict):
    """ The outline of a slab or zone, with its holes and curved edges. """
    return make_polygon(read_ring(details.get("polygonOutline"), details.get("polygonArcs")),
                        [read_ring(h.get("polygonOutline"), h.get("polygonArcs")) for h in details.get("holes") or []])


def polygons_of(geometry) -> list[Polygon]:
    if geometry is None or geometry.is_empty:
        return []
    if isinstance(geometry, Polygon):
        return [geometry]
    if isinstance(geometry, (MultiPolygon, GeometryCollection)):
        return [p for g in geometry.geoms for p in polygons_of(g)]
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


def element_polygons(detail: dict, curve=lambda ring: ring):
    parts = [make_polygon(curve(read_ring(item.get("coordinates")))) for item in detail.get("floorPlanPolygons") or []]
    parts = [p for p in parts if p is not None]
    return unary_union(parts) if parts else None


def area_moments(geometry, origin: tuple[float, float]) -> np.ndarray:
    """ [A, ∫x dA, ∫y dA, ∫x² dA, ∫y² dA] of a region, x and y measured from origin. """
    total = np.zeros(5)
    for polygon in polygons_of(geometry):
        polygon = orient(polygon, 1.0)  # outline counter-clockwise, holes clockwise: holes count negative
        for ring in [polygon.exterior] + list(polygon.interiors):
            p = np.asarray(ring.coords, dtype=float) - origin
            x0, y0, x1, y1 = p[:-1, 0], p[:-1, 1], p[1:, 0], p[1:, 1]
            c = x0 * y1 - x1 * y0
            total += [c.sum() / 2.0, ((x0 + x1) * c).sum() / 6.0, ((y0 + y1) * c).sum() / 6.0,
                      ((x0 * x0 + x0 * x1 + x1 * x1) * c).sum() / 12.0, ((y0 * y0 + y0 * y1 + y1 * y1) * c).sum() / 12.0]
    return total


def voronoi_cells(points: np.ndarray, region) -> list:
    """ The Voronoi cell of each point clipped to the region (None for a point that has none): the part of the
    region nearer to that point than to any other. Four points far away make every cell finite. """
    count = len(points)
    if count == 0:
        return []
    if count == 1:
        return [region]
    x0, y0, x1, y1 = region.bounds
    lo, hi = points.min(axis=0), points.max(axis=0)
    x0, y0, x1, y1 = min(x0, lo[0]), min(y0, lo[1]), max(x1, hi[0]), max(y1, hi[1])
    cx, cy = (x0 + x1) / 2.0, (y0 + y1) / 2.0
    far = 10.0 * max(x1 - x0, y1 - y0, 1.0)
    every = np.vstack([points, [[cx - far, cy - far], [cx + far, cy - far], [cx + far, cy + far], [cx - far, cy + far]]])
    diagram = Voronoi(every)
    cells = []
    for index in range(count):
        vertices = diagram.regions[diagram.point_region[index]]
        if not vertices or -1 in vertices:
            cells.append(None)
            continue
        cell = shapely.MultiPoint(diagram.vertices[vertices]).convex_hull  # a Voronoi cell is convex
        clipped = cell.intersection(region) if isinstance(cell, Polygon) else None
        cells.append(clipped if clipped is not None and clipped.area > EPSILON else None)
    return cells


def wall_axis(body) -> tuple[tuple[float, float], tuple[float, float], float]:
    """ The middle line of a wall's body (the long sides of its smallest rectangle) as its two ends, and the
    rectangle's short side, the thickness. """
    rectangle = body.minimum_rotated_rectangle
    if not isinstance(rectangle, Polygon):
        c = body.centroid
        return (c.x, c.y), (c.x, c.y), 0.0
    p = list(rectangle.exterior.coords)[:4]
    a, b = math.dist(p[0], p[1]), math.dist(p[1], p[2])
    if a >= b:
        start = ((p[0][0] + p[3][0]) / 2, (p[0][1] + p[3][1]) / 2)
        end = ((p[1][0] + p[2][0]) / 2, (p[1][1] + p[2][1]) / 2)
        return start, end, b
    start = ((p[0][0] + p[1][0]) / 2, (p[0][1] + p[1][1]) / 2)
    end = ((p[3][0] + p[2][0]) / 2, (p[3][1] + p[2][1]) / 2)
    return start, end, a


def section_stiffness(e_modulus: float, height: float, inertia: float, area: float) -> float:
    """ The lateral stiffness (kN/m) of a wall fixed at its foot and free at its top:
    1 / (h³ / (3 E I) + 1.2 h / (G A)). E in kN/m². """
    shear_modulus = e_modulus / (2.0 * (1.0 + POISSON))
    return 1.0 / (height ** 3 / (3.0 * e_modulus * inertia) + SHEAR_FACTOR * height / (shear_modulus * area))


def cantilever_stiffness(e_modulus: float, height: float, length: float, thickness: float) -> float:
    """ The lateral stiffness of a straight wall of the length in the direction of the push. """
    if height <= EPSILON or length <= EPSILON or thickness <= EPSILON:
        return 0.0
    return section_stiffness(e_modulus, height, thickness * length ** 3 / 12.0, thickness * length)


def fixed_column_stiffness(e_modulus: float, height: float, inertia: float) -> float:
    """ 12 E I / h³ (kN/m): a column fixed at both ends. """
    return 12.0 * e_modulus * inertia / height ** 3 if height > EPSILON else 0.0


def rotated(k_along: float, k_across: float, angle: float) -> tuple[float, float]:
    """ The stiffness in x and in y of an element with k_along in the direction of the angle and k_across normal
    to it. """
    c2, s2 = math.cos(angle) ** 2, math.sin(angle) ** 2
    return k_along * c2 + k_across * s2, k_along * s2 + k_across * c2


def alpha_a(area: float) -> float:
    """ EN 1991-1-1 6.3.1.2(10): alpha_A = 5/7 psi0 + A0 / A <= 1.0. """
    return 1.0 if area <= EPSILON else min(1.0, 5.0 / 7.0 * PSI0 + A0 / area)


# ---- the model ----

class Materials:
    """ Densities (kg/m³) and names of building materials, and composites as their skins. """

    def __init__(self):
        self.materials: dict[str, dict] = {}
        self.composites: dict[str, list[tuple[str, float, str]]] = {}

    @staticmethod
    def _unwrap(item, key: str) -> dict:
        if isinstance(item, dict) and isinstance(item.get(key), dict):
            return item[key]
        return item if isinstance(item, dict) else {}

    def read(self, material_guids: set[str], composite_guids: set[str], notes: list[str]) -> None:
        for chunk in batched(sorted(composite_guids), 200):
            try:
                answer = run_tapir("GetComposites", {"attributeIds": [{"attributeId": {"guid": g}} for g in chunk],
                                                     "fields": ["skins"]})
            except ArchicadError as e:
                notes.append(f"composites not read ({e})")
                break
            for guid, item in zip(chunk, answer.get("composites", [])):
                item = self._unwrap(item, "composite")
                skins = []
                for skin in (item.get("skins") or []) if "error" not in item else []:
                    material = ((skin.get("buildingMaterialId") or {}).get("attributeId") or {}).get("guid")
                    if material:
                        skins.append((material, float(skin.get("thickness") or 0.0), str(skin.get("type") or "")))
                        material_guids.add(material)
                self.composites[guid] = skins
        for chunk in batched(sorted(material_guids), 200):
            try:
                answer = run_tapir("GetBuildingMaterials", {"attributeIds": [{"attributeId": {"guid": g}} for g in chunk]})
            except ArchicadError as e:
                notes.append(f"building materials not read ({e})")
                break
            for guid, item in zip(chunk, answer.get("buildingMaterials", [])):
                item = self._unwrap(item, "buildingMaterial")
                if "error" not in item:
                    self.materials[guid] = item

    def name(self, guid: str | None) -> str:
        return str((self.materials.get(guid or "") or {}).get("name") or "")

    def density(self, guid: str | None, default: float) -> tuple[float, bool]:
        """ The density of a building material, and whether it was the default. """
        value = (self.materials.get(guid or "") or {}).get("density")
        if isinstance(value, (int, float)) and value > 0:
            return float(value), False
        return default, True

    def of_element(self, details: dict, default: float) -> tuple[float, str, bool]:
        """ The density (a composite's skins weighted by their thickness), the name of the material that gives the
        stiffness (a composite's thickest core skin), and whether a default density was used. """
        composite = (details.get("compositeId") or {}).get("guid")
        if details.get("structureType") == "Composite" and composite in self.composites and self.composites[composite]:
            skins = self.composites[composite]
            total = sum(t for _g, t, _k in skins)
            used_default = False
            weighted = 0.0
            for guid, thickness, _kind in skins:
                density, default_used = self.density(guid, default)
                used_default |= default_used
                weighted += density * thickness
            cores = [s for s in skins if s[2] == "Core"] or skins
            core = max(cores, key=lambda s: s[1])
            return (weighted / total if total > EPSILON else default), self.name(core[0]), used_default
        guid = (details.get("buildingMaterialId") or {}).get("guid")
        density, used_default = self.density(guid, default)
        return density, self.name(guid), used_default


class StructuralSchemeCheck:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Column loads by Voronoi tributary areas, taken down to the foundation, and the centres of mass and "
            "rigidity of each story with the Eurocode 8 regularity check in plan. " + DISCLAIMER,
            min_width=1150, min_height=860)
        self.stories: list[dict] = []
        self.story_names: dict[int, str] = {}
        self.layers: dict[str, int] = {}
        self.properties: dict[str, dict] = {}
        self.vars: dict[str, tk.StringVar] = {}
        self.current_unit = "si"
        self.result: dict | None = None
        self._build_body()
        self.window.add_button("Export...", self.export)
        self.window.add_button("Draw", self.draw)
        self.window.add_button("Calculate", self.calculate, primary=True)

    # ---- the window ----

    def _build_body(self) -> None:
        body = self.window.body
        body.columnconfigure(0, weight=1)
        body.rowconfigure(3, weight=1)

        warning = ttk.Label(body, text=DISCLAIMER, foreground="#b00020", wraplength=1000)
        warning.grid(row=0, column=0, sticky="w", pady=(0, 6))

        top = ttk.LabelFrame(body, text="What to check", padding=(10, 6))
        top.grid(row=1, column=0, sticky="ew")
        self.do_loads = tk.BooleanVar(value=True)
        ttk.Checkbutton(top, text="1. Column loads (load takedown)", variable=self.do_loads).grid(
            row=0, column=0, sticky="w")
        self.do_centres = tk.BooleanVar(value=True)
        ttk.Checkbutton(top, text="2. Centres of mass and rigidity per story", variable=self.do_centres).grid(
            row=0, column=1, sticky="w", padx=(16, 0))
        ttk.Label(top, text="Units:").grid(row=0, column=2, sticky="e", padx=(16, 0))
        self.unit = tk.StringVar(value=UNITS["si"])
        unit_box = ttk.Combobox(top, textvariable=self.unit, values=list(UNITS.values()), state="readonly", width=22)
        unit_box.grid(row=0, column=3, sticky="w", padx=(6, 0))
        unit_box.bind("<<ComboboxSelected>>", lambda _e: self._unit_changed())
        ttk.Label(top, text="Load-bearing walls:").grid(row=1, column=0, sticky="w", pady=(6, 0))
        self.bearing = tk.StringVar(value=LOAD_BEARING_CHOICES["function"])
        self.bearing_box = ttk.Combobox(top, textvariable=self.bearing, state="readonly", width=48)
        self.bearing_box.grid(row=1, column=1, columnspan=2, sticky="w", pady=(6, 0))
        self.with_columns = tk.BooleanVar(value=True)
        ttk.Checkbutton(top, text="Columns add to the stiffness (12 EI/h³)", variable=self.with_columns).grid(
            row=1, column=3, sticky="w", padx=(6, 0), pady=(6, 0))
        self.reduce_live = tk.BooleanVar(value=False)
        ttk.Checkbutton(top, text="Live load reduction by area (EN 1991-1-1 αA)", variable=self.reduce_live).grid(
            row=2, column=0, columnspan=2, sticky="w", pady=(6, 0))
        ttk.Label(top, text="Layer:").grid(row=2, column=2, sticky="e", padx=(16, 0), pady=(6, 0))
        self.layer = tk.StringVar(value=DEFAULT_LAYER)
        self.layer_box = ttk.Combobox(top, textvariable=self.layer, width=28)
        self.layer_box.grid(row=2, column=3, sticky="w", padx=(6, 0), pady=(6, 0))

        settings = ttk.Frame(body)
        settings.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        settings.columnconfigure(2, weight=1)
        settings.columnconfigure(3, weight=1)
        numbers = ttk.LabelFrame(settings, text="Loads, sizes and tolerances", padding=(10, 6))
        numbers.grid(row=0, column=0, columnspan=2, sticky="nsew")
        self.unit_labels: dict[str, ttk.Label] = {}
        half = (len(FIELDS) + 1) // 2
        for index, (key, label, kind, si_default) in enumerate(FIELDS):
            row, column = index % half, (index // half) * 3
            ttk.Label(numbers, text=label + ":").grid(row=row, column=column, sticky="w", padx=(0 if column == 0 else 16, 0))
            var = tk.StringVar(value=si_default)
            self.vars[key] = var
            ttk.Entry(numbers, textvariable=var, width=8).grid(row=row, column=column + 1, sticky="w", padx=(6, 0))
            unit_label = ttk.Label(numbers, text=unit_name(kind, "si"), style="Muted.TLabel")
            unit_label.grid(row=row, column=column + 2, sticky="w", padx=(4, 0))
            self.unit_labels[key] = unit_label

        live = ttk.LabelFrame(settings, text="Live load per zone category or name", padding=(10, 6))
        live.grid(row=0, column=2, sticky="nsew", padx=(8, 0))
        live.columnconfigure(0, weight=1)
        self.live_unit = ttk.Label(live, text="", style="Muted.TLabel")
        self.live_unit.grid(row=0, column=0, sticky="w")
        self.live_text = tk.Text(live, width=34, height=8, wrap="none")
        self.live_text.grid(row=1, column=0, sticky="nsew")
        self.live_text.insert("1.0", LIVE_TABLE)

        stiffness = ttk.LabelFrame(settings, text="E per building material name", padding=(10, 6))
        stiffness.grid(row=0, column=3, sticky="nsew", padx=(8, 0))
        stiffness.columnconfigure(0, weight=1)
        self.e_unit = ttk.Label(stiffness, text="", style="Muted.TLabel")
        self.e_unit.grid(row=0, column=0, sticky="w")
        self.e_text = tk.Text(stiffness, width=34, height=8, wrap="none")
        self.e_text.grid(row=1, column=0, sticky="nsew")
        self.e_text.insert("1.0", E_TABLE)
        self._show_table_units()

        results = ttk.Notebook(body)
        results.grid(row=3, column=0, sticky="nsew", pady=(8, 0))
        column_page = ttk.Frame(results, padding=4)
        column_page.columnconfigure(0, weight=1)
        column_page.rowconfigure(0, weight=1)
        results.add(column_page, text="Column loads")
        self.column_tree = make_tree(column_page, [
            ("story", "Story", 110, "w"), ("column", "Column", 90, "w"), ("area", "Tributary area", 100, "e"),
            ("g", "G on it", 80, "e"), ("q", "Q on it", 80, "e"), ("ned", "NEd from here", 95, "e"),
            ("total", "NEd at its foot", 100, "e"), ("size", "Suggested side", 95, "e"),
            ("util", "Utilisation now", 95, "e"), ("below", "Continues in", 120, "w"),
            ("footing", "Footing side", 90, "e")], height=10)
        self.column_tree.container.grid(row=0, column=0, sticky="nsew")
        self.column_tree.tag_configure("marked", foreground="#b00020")
        story_page = ttk.Frame(results, padding=4)
        story_page.columnconfigure(0, weight=1)
        story_page.rowconfigure(0, weight=1)
        results.add(story_page, text="Centres of mass and rigidity")
        self.story_tree = make_tree(story_page, [
            ("story", "Story", 110, "w"), ("weight", "Seismic weight", 100, "e"), ("cm", "Centre of mass x, y", 140, "e"),
            ("cr", "Centre of rigidity x, y", 150, "e"), ("e", "e0x, e0y", 110, "e"), ("r", "rx, ry", 110, "e"),
            ("ls", "ls", 70, "e"), ("ea", "eax, eay (5 %)", 110, "e"), ("ec8", "EC8 regular in plan", 200, "w")],
            height=10)
        self.story_tree.container.grid(row=0, column=0, sticky="nsew")
        self.story_tree.tag_configure("marked", foreground="#b00020")
        self.summary = ttk.Label(body, text="Press Calculate.")
        self.summary.grid(row=4, column=0, sticky="w", pady=(6, 0))

    def _unit(self) -> str:
        return next((key for key, label in UNITS.items() if label == self.unit.get()), "si")

    def _show_table_units(self) -> None:
        unit = self._unit()
        self.live_unit.configure(text=f"name, other name = load in {unit_name('P', unit)}; first match wins")
        self.e_unit.configure(text=f"name, other name = E in {unit_name('S', unit)}; * for the rest")

    def _unit_changed(self) -> None:
        new = self._unit()
        old = self.current_unit
        if new == old:
            return
        for key, var in self.vars.items():
            kind = FIELD_KINDS[key]
            value = parse_number(var.get())
            if kind and value is not None:
                var.set(f"{from_si(to_si(value, kind, old), kind, new):.4g}")
            self.unit_labels[key].configure(text=unit_name(kind, new))
        for widget, kind in ((self.live_text, "P"), (self.e_text, "S")):
            text = convert_table(widget.get("1.0", "end").rstrip("\n"), kind, old, new)
            widget.delete("1.0", "end")
            widget.insert("1.0", text)
        self.current_unit = new
        self._show_table_units()
        if self.result:
            self._show_results()

    # ---- settings ----

    def _settings_data(self) -> dict:
        return {"unit": self._unit(), "fields": {k: v.get() for k, v in self.vars.items()},
                "liveTable": self.live_text.get("1.0", "end").rstrip("\n"),
                "eTable": self.e_text.get("1.0", "end").rstrip("\n"), "loads": self.do_loads.get(),
                "centres": self.do_centres.get(), "bearing": self.bearing.get(), "withColumns": self.with_columns.get(),
                "reduceLive": self.reduce_live.get(), "layer": self.layer.get()}

    def load_settings(self) -> None:
        try:
            with open(SETTINGS_FILE, encoding="utf-8") as file:
                data = json.load(file)
        except (OSError, ValueError):
            return
        if not isinstance(data, dict):
            return
        if data.get("unit") in UNITS:
            self.unit.set(UNITS[data["unit"]])
            self.current_unit = data["unit"]
            for key, label in self.unit_labels.items():
                label.configure(text=unit_name(FIELD_KINDS[key], self.current_unit))
        for key, value in (data.get("fields") or {}).items():
            if key in self.vars and isinstance(value, (str, int, float)):
                self.vars[key].set(str(value))
        for key, widget in (("liveTable", self.live_text), ("eTable", self.e_text)):
            if isinstance(data.get(key), str) and data[key].strip():
                widget.delete("1.0", "end")
                widget.insert("1.0", data[key])
        for key, var in (("loads", self.do_loads), ("centres", self.do_centres), ("withColumns", self.with_columns),
                         ("reduceLive", self.reduce_live)):
            if key in data:
                var.set(bool(data[key]))
        if data.get("bearing") in self.bearing_box.cget("values"):
            self.bearing.set(data["bearing"])
        if isinstance(data.get("layer"), str) and data["layer"].strip():
            self.layer.set(data["layer"])
        self._show_table_units()

    def save_settings(self) -> None:
        try:
            SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
            with open(SETTINGS_FILE, "w", encoding="utf-8") as file:
                json.dump(self._settings_data(), file, indent=2, ensure_ascii=False)
        except OSError as e:
            print(f"Cannot save the settings to {SETTINGS_FILE}: {e}")

    def _read_settings(self) -> dict | None:
        """ The settings in SI units, or None after saying what is wrong. """
        if not self.do_loads.get() and not self.do_centres.get():
            self.window.set_status("Tick the column loads, the centres of mass and rigidity, or both.", "warning")
            return None
        unit = self._unit()
        settings = {"unit": unit}
        for key, label, kind, _default in FIELDS:
            text = self.vars[key].get().strip()
            if key == "loadLimit" and not text:
                settings[key] = None
                continue
            value = parse_number(text)
            if value is None or value < 0:
                self.window.set_status(f"{label} must be a number of 0 or more.", "warning")
                return None
            settings[key] = to_si(value, kind, unit)
        for key in ("fck", "utilisation", "soil", "wallSpacing", "density"):
            if settings[key] <= 0:
                label = next(f[1] for f in FIELDS if f[0] == key)
                self.window.set_status(f"{label} must be more than 0.", "warning")
                return None
        settings["wallSpacing"] = max(settings["wallSpacing"], 0.05)
        live = parse_table(self.live_text.get("1.0", "end"))
        if live is None:
            self.window.set_status("A line of the live load table cannot be read: write it as "
                                   "\"office, studio = 3.0\".", "warning")
            return None
        settings["liveTable"] = [(names, to_si(value, "P", unit)) for names, value in live]
        e_table = parse_table(self.e_text.get("1.0", "end"))
        if e_table is None:
            self.window.set_status("A line of the E table cannot be read: write it as \"concrete = 30000\".", "warning")
            return None
        settings["eTable"] = [(names, to_si(value, "S", unit)) for names, value in e_table]
        settings["bearing"] = self.bearing.get()
        settings["withColumns"] = self.with_columns.get()
        settings["reduceLive"] = self.reduce_live.get()
        settings["loads"] = self.do_loads.get()
        settings["centres"] = self.do_centres.get()
        return settings

    # ---- start ----

    def load(self) -> None:
        with self.window.busy("Reading the stories, layers and properties..."):
            answer = run_tapir("GetStories")
            self.stories = sorted(answer.get("stories", []), key=lambda s: s["index"])
            self.story_names = {s["index"]: s.get("name") or f"Story {s['index']}" for s in self.stories}
            self._load_layers()
            try:
                properties = run_tapir("GetAllProperties").get("properties", [])
            except ArchicadError as e:
                print(f"Cannot read the properties: {e}")
                properties = []
        self.properties = {}
        for p in sorted((p for p in properties if "propertyId" in p and p.get("propertyType") == "Custom"),
                        key=lambda p: (p.get("propertyGroupName", "").lower(), p.get("propertyName", "").lower())):
            label = f"Property {p.get('propertyGroupName', '')} / {p.get('propertyName', '')} is true"
            if label in self.properties:
                label = f"{label} ({p['propertyId']['guid'][:8]})"
            self.properties[label] = p
        self.bearing_box.configure(values=list(LOAD_BEARING_CHOICES.values()) + list(self.properties))
        self.load_settings()
        self.window.set_status("Set the loads and press Calculate.")

    def _load_layers(self) -> None:
        try:
            layers = run_tapir("GetAttributesByType", {"attributeType": "Layer"}).get("attributes", [])
        except ArchicadError as e:
            print(f"No layers: {e}")
            layers = []
        self.layers = {}
        for layer in sorted(layers, key=lambda a: str(a.get("name", "")).lower()):
            name = str(layer.get("name", ""))
            if name and name not in self.layers:
                self.layers[name] = int(layer["index"])
        self.layer_box.configure(values=list(self.layers))

    # ---- reading the model ----

    def _level(self, floor: int) -> float:
        return next((float(s.get("level") or 0.0) for s in self.stories if s["index"] == floor), 0.0)

    @staticmethod
    def _all(element_type: str, fields: list[str]) -> list[dict]:
        """ The details of every element of the type, each with its elementId. """
        try:
            ids = run_tapir("GetElementsByType", {"elementType": element_type}).get("elements", [])
        except ArchicadError as e:
            print(f"Cannot read the {element_type} elements: {e}")
            return []
        details = get_details_of_elements(ids, list(dict.fromkeys(["type", "id", "floorIndex"] + fields)))
        return [{**detail, "elementId": element_id["elementId"]}
                for element_id, detail in zip(ids, details) if "error" not in detail and detail.get("type") == element_type]

    def _load_bearing(self, walls: list[dict], choice: str, notes: list[str]) -> list[bool]:
        if choice == LOAD_BEARING_CHOICES["all"]:
            return [True] * len(walls)
        if choice == LOAD_BEARING_CHOICES["none"] or not walls:
            return [False] * len(walls)
        flags = []
        if choice in self.properties:
            property_id = self.properties[choice]["propertyId"]
            for chunk in batched([{"elementId": w["elementId"]} for w in walls]):
                answer = run_tapir("GetPropertyValuesOfElements", {"elements": chunk, "properties": [{"propertyId": property_id}]})
                for entry in answer.get("propertyValuesForElements", []):
                    item = (entry.get("propertyValues") or [{}])[0] if "error" not in entry else {}
                    value = (item.get("propertyValue") or {}).get("value", "")
                    flags.append(str(value).strip().lower() in TRUE_TEXTS or value is True)
        else:
            for chunk in batched([{"elementId": w["elementId"]} for w in walls]):
                answer = run_tapir("GetCategoryValuesOfElements", {"elements": chunk, "categories": ["StructuralFunction"]})
                for entry in answer.get("categoryValuesOfElements", []):
                    values = (entry.get("categoryValues") or []) if "error" not in entry else []
                    flags.append(any(str((v.get("categoryValueId") or {}).get("guid", "")).lower() == LOAD_BEARING_GUID
                                     for v in values))
        if len(flags) != len(walls):
            raise ArchicadError("Archicad returned a different number of results than walls asked for.")
        if not any(flags):
            notes.append("no wall is load-bearing by the setting chosen")
        return flags

    def _read_model(self, settings: dict) -> dict:
        notes: list[str] = []
        status = self.window.set_status
        status("Reading the columns...")
        columns = self._all("Column", ["details", "floorPlanPolygons"])
        status("Reading the walls...")
        walls = self._all("Wall", ["details", "floorPlanPolygons"])
        status("Reading the slabs...")
        slabs = self._all("Slab", ["details"])
        status("Reading the zones...")
        zones_raw = self._all("Zone", ["details"])
        bearing = self._load_bearing(walls, settings["bearing"], notes)

        material_guids, composite_guids = set(), set()
        for element in columns + walls + slabs:
            d = element.get("details") or {}
            if (d.get("buildingMaterialId") or {}).get("guid"):
                material_guids.add(d["buildingMaterialId"]["guid"])
            if d.get("structureType") == "Composite" and (d.get("compositeId") or {}).get("guid"):
                composite_guids.add(d["compositeId"]["guid"])
        status("Reading the building materials...")
        materials = Materials()
        materials.read(material_guids, composite_guids, notes)

        categories = {}
        try:
            for attribute in run_tapir("GetAttributesByType", {"attributeType": "ZoneCategory"}).get("attributes", []):
                if "attributeId" in attribute:
                    categories[attribute["attributeId"]["guid"].lower()] = str(attribute.get("name") or "")
        except ArchicadError as e:
            notes.append(f"zone categories not read ({e})")

        default_density = settings["density"]
        defaults_used = 0
        model = {"columns": [], "walls": [], "slabs": [], "zones": [], "notes": notes}
        for element in columns:
            d = element.get("details") or {}
            if "origin" not in d:
                continue
            floor = int(element.get("floorIndex", 0))
            bottom = self._level(floor) + float(d.get("bottomOffset") or 0.0)
            height = float(d.get("height") or 0.0)
            width, depth = float(d.get("width") or 0.0), float(d.get("depth") or 0.0)
            body = element_polygons(element)
            circle = bool(d.get("circleBased"))
            if width > EPSILON and (depth > EPSILON or circle):
                area = math.pi * width * width / 4.0 if circle else width * depth
            elif body is not None:
                area = body.area
                x0, y0, x1, y1 = body.bounds
                width, depth = x1 - x0, y1 - y0
            else:
                area = 0.0
            density, material, used = materials.of_element(d, default_density)
            defaults_used += used
            model["columns"].append({
                "guid": element["elementId"]["guid"], "elementId": element["elementId"], "id": str(element.get("id") or ""),
                "floor": floor, "xy": _xy(d["origin"]), "bottom": bottom, "top": bottom + height, "height": height,
                "width": width, "depth": depth, "circle": circle, "area": area,
                "angle": float(d.get("axisRotationAngle") or 0.0), "density": density, "material": material,
                "slanted": bool(d.get("isSlanted"))})
        for element, load_bearing in zip(walls, bearing):
            d = element.get("details") or {}
            floor = int(element.get("floorIndex", 0))
            line, curve, angle = None, lambda ring: ring, float(d.get("arcAngle") or 0.0)
            if "begCoordinate" in d and "endCoordinate" in d:
                ends = [_xy(d["begCoordinate"]), _xy(d["endCoordinate"])]
                line = LineString(ends)
                if abs(angle) > EPSILON and line.length > EPSILON:
                    centre = arc_centre(*ends, angle)
                    line = LineString([ends[0], *arc_points(ends[0], centre, angle), ends[1]])
                    x, y = ends[0] if angle > 0 else ends[1]
                    curve = partial(follow_wall_arc, centre=centre, first=math.atan2(y - centre[1], x - centre[0]),
                                    sweep=abs(angle))
                else:
                    angle = 0.0
            body = element_polygons(element, curve)
            if body is None and line is not None:
                thickness = max(float(d.get("begThickness") or 0.0), float(d.get("endThickness") or 0.0)) or 0.2
                body = line.buffer(thickness / 2.0, cap_style="flat") if line.length > EPSILON else None
            if body is None or body.area <= EPSILON:
                continue
            bottom = self._level(floor) + float(d.get("bottomOffset") or 0.0)
            height = float(d.get("height") or 0.0)
            density, material, used = materials.of_element(d, default_density)
            defaults_used += used
            start, end, thickness = wall_axis(body)
            axis = LineString([start, end])
            if line is not None and angle:
                # the arc in the middle of a curved wall: its reference line may be at a face
                radii = shapely.distance(Point(centre), shapely.points(shapely.get_coordinates(body)))
                scale = (radii.min() + radii.max()) / 2.0 / math.dist(line.coords[0], centre)
                axis = affinity.scale(line, scale, scale, origin=centre)
                start, end = axis.coords[0], axis.coords[-1]
            model["walls"].append({
                "guid": element["elementId"]["guid"], "id": str(element.get("id") or ""), "floor": floor,
                "body": body, "start": start, "end": end, "axis": axis, "curved": bool(line is not None and angle),
                "thickness": thickness, "bottom": bottom,
                "top": bottom + height, "height": height, "density": density, "material": material,
                "bearing": load_bearing})
        for element in slabs:
            d = element.get("details") or {}
            polygon = polygon_with_holes(d)
            if polygon is None:
                continue
            floor = int(element.get("floorIndex", 0))
            thickness = float(d.get("thickness") or 0.0)
            density, _material, used = materials.of_element(d, default_density)
            defaults_used += used
            # an older Add-On does not give the distance to the top: the reference plane is taken as the top
            top = self._level(floor) + float(d.get("level") or 0.0) + float(d.get("offsetFromTop") or 0.0)
            model["slabs"].append({
                "guid": element["elementId"]["guid"], "id": str(element.get("id") or ""), "floor": floor,
                "polygon": polygon, "thickness": thickness, "top": top,
                "selfWeight": thickness * density * GRAVITY / 1000.0})
        for element in zones_raw:
            d = element.get("details") or {}
            polygon = polygon_with_holes(d)
            if polygon is None:
                continue
            category = categories.get(((d.get("categoryAttributeId") or {}).get("guid") or "").lower(), "")
            name = str(d.get("name") or "")
            live = table_value(settings["liveTable"], category, name)
            model["zones"].append({"floor": int(element.get("floorIndex", 0)), "polygon": polygon,
                                   "live": settings["liveDefault"] if live is None else live,
                                   "label": f"{d.get('numberStr', '')} {name}".strip()})
        if defaults_used:
            notes.append(f"{defaults_used} element(s) use the default density, as their building material has none")
        slanted = sum(1 for c in model["columns"] if c["slanted"])
        if slanted:
            notes.append(f"{slanted} slanted column(s) are taken at their base point")
        return model

    # ---- part 1: column loads ----

    @staticmethod
    def _carries(bottom: float, top: float, slab: dict) -> bool:
        """ Whether an element from bottom to top carries the slab: it comes from below the slab's middle and
        reaches its underside. """
        slab_top, thickness = slab["top"], slab["thickness"]
        return bottom <= slab_top - thickness / 2.0 + EPSILON and top >= slab_top - thickness - HEIGHT_TOLERANCE - EPSILON

    def _live_pieces(self, cell, zones: list[dict], default: float) -> float:
        """ The live load (kN) on a region: the zones' loads on their parts, the default elsewhere. """
        total, covered = 0.0, 0.0
        for zone in zones:
            overlap = cell.intersection(zone["polygon"]).area
            if overlap > EPSILON:
                total += overlap * zone["live"]
                covered += overlap
        return total + max(0.0, cell.area - covered) * default

    def _column_loads(self, model: dict, settings: dict) -> dict:
        columns, notes = model["columns"], model["notes"]
        tolerance = settings["planTolerance"]
        records: dict[tuple[str, int], dict] = {}
        drawn: list[dict] = []
        unsupported, ground = 0, 0
        lowest_floor = min((s["index"] for s in self.stories), default=0)
        for number, slab in enumerate(model["slabs"]):
            self.window.set_status(f"Dividing the slabs between their supports... {number + 1} of {len(model['slabs'])}")
            self.window.root.update()
            reach = slab["polygon"].buffer(tolerance)
            points, owners = [], []
            for column in columns:
                if self._carries(column["bottom"], column["top"], slab) and shapely.contains_xy(reach, *column["xy"]):
                    points.append(column["xy"])
                    owners.append(("column", column))
            for wall in model["walls"]:
                if not wall["bearing"] or not self._carries(wall["bottom"], wall["top"], slab):
                    continue
                axis = wall["axis"]
                if not axis.intersects(reach):
                    continue
                count = max(2, int(math.ceil(axis.length / settings["wallSpacing"])) + 1)
                for t in np.linspace(0.0, 1.0, count):
                    p = axis.interpolate(t, normalized=True)
                    if shapely.contains_xy(reach, p.x, p.y):
                        points.append((p.x, p.y))
                        owners.append(("wall", wall))
            if not points:
                if slab["floor"] == lowest_floor:
                    ground += 1
                else:
                    unsupported += 1
                continue
            # two supports at one point: the first gets the cell
            seen, kept_points, kept_owners = set(), [], []
            for p, owner in zip(points, owners):
                key = (round(p[0], 3), round(p[1], 3))
                if key not in seen:
                    seen.add(key)
                    kept_points.append(p)
                    kept_owners.append(owner)
            cells = voronoi_cells(np.asarray(kept_points, dtype=float), slab["polygon"])
            zones = [z for z in model["zones"] if z["floor"] == slab["floor"]]
            by_column: dict[str, list] = {}
            wall_cells = []
            for (kind, owner), cell in zip(kept_owners, cells):
                if cell is None:
                    continue
                if kind == "column":
                    by_column.setdefault(owner["guid"], []).append(cell)
                else:
                    wall_cells.append(cell)
            for guid, parts in by_column.items():
                cell = unary_union(parts)
                area = cell.area
                record = records.setdefault((guid, slab["floor"]), {"guid": guid, "floor": slab["floor"], "area": 0.0,
                                                                     "g": 0.0, "q": 0.0, "cells": []})
                record["area"] += area
                record["g"] += area * (slab["selfWeight"] + settings["sdl"])
                record["q"] += self._live_pieces(cell, zones, settings["liveDefault"])
                record["cells"].append(cell)
            if wall_cells:
                drawn.append({"floor": slab["floor"], "cell": unary_union(wall_cells)})

        by_guid = {c["guid"]: c for c in columns}
        # the column's own weight on its home story
        for column in columns:
            record = records.setdefault((column["guid"], column["floor"]), {"guid": column["guid"], "floor": column["floor"],
                                                                             "area": 0.0, "g": 0.0, "q": 0.0, "cells": []})
            record["g"] += column["area"] * column["height"] * column["density"] * GRAVITY / 1000.0
        for record in records.values():
            reduction = alpha_a(record["area"]) if settings["reduceLive"] else 1.0
            record["alpha"] = reduction
            record["ned"] = settings["gammaG"] * record["g"] + settings["gammaQ"] * reduction * record["q"]

        # the column each one continues in, and the takedown from the top down
        lowest = min((c["bottom"] for c in columns), default=0.0)
        below: dict[str, str | None] = {}
        lands: dict[str, str] = {}
        for column in columns:
            best, best_distance = None, None
            for other in columns:
                if other is column or abs(other["top"] - column["bottom"]) > HEIGHT_TOLERANCE:
                    continue
                distance = math.dist(other["xy"], column["xy"])
                if distance <= tolerance and (best_distance is None or distance < best_distance):
                    best, best_distance = other, distance
            below[column["guid"]] = best["guid"] if best else None
            if best:
                lands[column["guid"]] = f"column {best['id'] or best['guid'][:8]}"
            elif column["bottom"] <= lowest + HEIGHT_TOLERANCE:
                lands[column["guid"]] = "foundation"
            else:
                wall = next((w for w in model["walls"] if abs(w["top"] - column["bottom"]) <= HEIGHT_TOLERANCE
                             and w["body"].buffer(tolerance).contains(Point(column["xy"]))), None)
                lands[column["guid"]] = f"wall {wall['id'] or wall['guid'][:8]}" if wall else "nothing found (transfer?)"
        totals = {c["guid"]: {"ned": 0.0, "g": 0.0, "q": 0.0} for c in columns}
        for record in records.values():
            totals[record["guid"]]["ned"] += record["ned"]
            totals[record["guid"]]["g"] += record["g"]
            totals[record["guid"]]["q"] += record["q"]
        for column in sorted(columns, key=lambda c: -c["top"]):
            target = below[column["guid"]]
            if target:
                for key in ("ned", "g", "q"):
                    totals[target][key] += totals[column["guid"]][key]

        fcd = ALPHA_CC * settings["fck"] / GAMMA_C * 1000.0  # kN/m2
        unit = settings["unit"]
        rows = []
        for column in sorted(columns, key=lambda c: (-c["floor"], c["id"], c["guid"])):
            total = totals[column["guid"]]
            ned = total["ned"]
            required = ned / (settings["utilisation"] * fcd)
            side = max(MIN_SIDE[unit], round_up(math.sqrt(required), SIDE_STEP[unit]))
            utilisation = ned / (fcd * column["area"]) if column["area"] > EPSILON else None
            footing = None
            if lands[column["guid"]] == "foundation":
                footing = round_up(math.sqrt((total["g"] + total["q"]) / settings["soil"]), FOOTING_STEP[unit])
            # the floors whose slabs it carries, and its own story
            carried = sorted({floor for (guid, floor) in records if guid == column["guid"]})
            record = max((records[(column["guid"], f)] for f in carried), key=lambda r: r["area"], default={})
            area = sum(records[(column["guid"], f)]["area"] for f in carried)
            g = sum(records[(column["guid"], f)]["g"] for f in carried)
            q = sum(records[(column["guid"], f)]["q"] for f in carried)
            own_ned = sum(records[(column["guid"], f)]["ned"] for f in carried)
            marked = (settings["loadLimit"] is not None and ned > settings["loadLimit"]) or \
                     (utilisation is not None and utilisation > settings["utilLimit"])
            rows.append({"column": column, "floors": carried, "area": area, "g": g, "q": q, "nedHere": own_ned,
                         "ned": ned, "gTotal": total["g"], "qTotal": total["q"], "side": side,
                         "utilisation": utilisation, "below": lands[column["guid"]], "footing": footing,
                         "marked": marked, "alpha": record.get("alpha", 1.0)})
        if unsupported:
            notes.append(f"{unsupported} slab(s) above the lowest story have no column or load-bearing wall under "
                         "them; their load is not counted")
        if ground:
            notes.append(f"{ground} slab(s) of the lowest story rest on the ground")
        transfers = sum(1 for r in rows if r["below"].startswith("nothing"))
        if transfers:
            notes.append(f"{transfers} column(s) have no column or wall below them (a transfer?)")
        cells = [{"floor": floor, "guid": guid, "cell": unary_union(record["cells"])}
                 for (guid, floor), record in records.items() if record["cells"]]
        return {"rows": rows, "cells": cells, "wallCells": drawn, "records": records}

    # ---- part 2: centres of mass and rigidity ----

    def _centres(self, model: dict, settings: dict) -> list[dict]:
        results = []
        e_table = settings["eTable"]
        default_e = table_value(e_table, "") or 30000.0
        levels = {s["index"]: float(s.get("level") or 0.0) for s in self.stories}
        for story in self.stories:
            floor = story["index"]
            slabs = [s for s in model["slabs"] if s["floor"] == floor]
            walls = [w for w in model["walls"] if w["floor"] == floor]
            columns = [c for c in model["columns"] if c["floor"] == floor]
            if not slabs and not walls and not columns:
                continue
            zones = [z for z in model["zones"] if z["floor"] == floor]
            shapes = [s["polygon"] for s in slabs] + [w["body"] for w in walls] + \
                [Point(c["xy"]).buffer(0.01) for c in columns]
            x0, y0, x1, y1 = unary_union(shapes).bounds
            origin = ((x0 + x1) / 2.0, (y0 + y1) / 2.0)
            sums = np.zeros(5)  # weight, ∫x, ∫y, ∫x², ∫y² weighted by kN/m² (relative to origin)
            for slab in slabs:
                load = slab["selfWeight"] + settings["sdl"] + settings["psi2"] * settings["liveDefault"]
                sums += load * area_moments(slab["polygon"], origin)
                for zone in zones:
                    overlap = slab["polygon"].intersection(zone["polygon"])
                    if not overlap.is_empty:
                        sums += settings["psi2"] * (zone["live"] - settings["liveDefault"]) * area_moments(overlap, origin)
            for wall in walls:
                sums += wall["height"] * wall["density"] * GRAVITY / 1000.0 * area_moments(wall["body"], origin)
            for column in columns:
                weight = column["area"] * column["height"] * column["density"] * GRAVITY / 1000.0
                dx, dy = column["xy"][0] - origin[0], column["xy"][1] - origin[1]
                sums += weight * np.array([1.0, dx, dy, dx * dx, dy * dy])
            weight = sums[0]
            if weight <= EPSILON:
                continue
            cmx, cmy = sums[1] / weight, sums[2] / weight
            ls = math.sqrt(max(0.0, (sums[3] + sums[4]) / weight - cmx * cmx - cmy * cmy))

            stiff = []  # (x, y, kx, ky) relative to origin
            for wall in walls:
                if not wall["bearing"]:
                    continue
                e_modulus = (table_value(e_table, wall["material"]) or default_e) * 1000.0
                length = math.dist(wall["start"], wall["end"])
                angle = math.atan2(wall["end"][1] - wall["start"][1], wall["end"][0] - wall["start"][0])
                c = wall["body"].centroid
                if wall["curved"] and wall["height"] > EPSILON:
                    # the whole curved section bends as one, along the line between its ends and across it
                    section = area_moments(affinity.rotate(wall["body"], -angle, origin=c, use_radians=True), (c.x, c.y))
                    along, across = (section_stiffness(e_modulus, wall["height"], inertia, section[0]) for inertia in section[3:])
                else:
                    along = cantilever_stiffness(e_modulus, wall["height"], length, wall["thickness"])
                    across = cantilever_stiffness(e_modulus, wall["height"], wall["thickness"], length)
                kx, ky = rotated(along, across, angle)
                stiff.append((c.x - origin[0], c.y - origin[1], kx, ky))
            if settings["withColumns"]:
                for column in columns:
                    if column["width"] <= EPSILON:
                        continue
                    e_modulus = (table_value(e_table, column["material"]) or default_e) * 1000.0
                    if column["circle"]:
                        inertia = math.pi * column["width"] ** 4 / 64.0
                        along = across = fixed_column_stiffness(e_modulus, column["height"], inertia)
                    else:
                        w, d = column["width"], column["depth"] or column["width"]
                        along = fixed_column_stiffness(e_modulus, column["height"], d * w ** 3 / 12.0)
                        across = fixed_column_stiffness(e_modulus, column["height"], w * d ** 3 / 12.0)
                    kx, ky = rotated(along, across, column["angle"])
                    stiff.append((column["xy"][0] - origin[0], column["xy"][1] - origin[1], kx, ky))
            result = {"floor": floor, "weight": weight, "cm": (cmx + origin[0], cmy + origin[1]), "ls": ls,
                      "lx": x1 - x0, "ly": y1 - y0, "cr": None, "level": levels.get(floor, 0.0)}
            kx_sum = sum(s[2] for s in stiff)
            ky_sum = sum(s[3] for s in stiff)
            if kx_sum > EPSILON and ky_sum > EPSILON:
                crx = sum(s[0] * s[3] for s in stiff) / ky_sum
                cry = sum(s[1] * s[2] for s in stiff) / kx_sum
                torsion = sum(s[2] * (s[1] - cry) ** 2 + s[3] * (s[0] - crx) ** 2 for s in stiff)
                rx, ry = math.sqrt(torsion / ky_sum), math.sqrt(torsion / kx_sum)
                e0x, e0y = abs(cmx - crx), abs(cmy - cry)
                result.update({"cr": (crx + origin[0], cry + origin[1]), "e0x": e0x, "e0y": e0y, "rx": rx, "ry": ry,
                               "regularX": e0x <= 0.30 * rx + EPSILON and rx >= ls - EPSILON,
                               "regularY": e0y <= 0.30 * ry + EPSILON and ry >= ls - EPSILON})
            results.append(result)
        return results

    # ---- calculating ----

    def calculate(self) -> None:
        settings = self._read_settings()
        if settings is None:
            return
        self.save_settings()
        started = time.monotonic()
        with self.window.busy("Reading the model..."):
            model = self._read_model(settings)
            if settings["loads"] and not model["columns"]:
                model["notes"].append("there are no columns, so no column loads")
            loads = self._column_loads(model, settings) if settings["loads"] and model["columns"] else None
            self.window.set_status("Finding the centres of mass and rigidity...")
            centres = self._centres(model, settings) if settings["centres"] else None
        self.result = {"settings": settings, "loads": loads, "centres": centres}
        self._show_results()
        message = f"Calculated in {time.monotonic() - started:,.1f} s."
        if loads:
            marked = sum(1 for r in loads["rows"] if r["marked"])
            message += f" {len(loads['rows'])} column(s)"
            message += f", {marked} above the limits (red)." if marked else "."
        if centres:
            irregular = sum(1 for c in centres if c.get("cr") and not (c["regularX"] and c["regularY"]))
            message += f" {len(centres)} story(ies) for the centres"
            message += f", {irregular} not regular in plan by EC8." if irregular else "."
        if model["notes"]:
            message += " Note: " + "; ".join(model["notes"]) + "."
        self.window.set_status(message, "warning" if model["notes"] else "ok")

    # ---- showing ----

    def _fmt(self, value, kind: str | None, digits: int = 1) -> str:
        if value is None:
            return ""
        return f"{from_si(value, kind, self._unit()):,.{digits}f}"

    def _show_results(self) -> None:
        unit = self._unit()
        u = UNIT_NAMES[unit]
        self.column_tree.delete(*self.column_tree.get_children())
        self.story_tree.delete(*self.story_tree.get_children())
        loads = self.result.get("loads") if self.result else None
        centres = self.result.get("centres") if self.result else None
        for index, row in enumerate(loads["rows"] if loads else []):
            column = row["column"]
            self.column_tree.insert("", "end", iid=f"c{index}", tags=("marked",) if row["marked"] else (), values=(
                self.story_names.get(column["floor"], column["floor"]), column["id"] or column["guid"][:8],
                f"{self._fmt(row['area'], 'A')} {u['A']}", f"{self._fmt(row['g'], 'F')} {u['F']}",
                f"{self._fmt(row['q'], 'F')} {u['F']}", f"{self._fmt(row['nedHere'], 'F')} {u['F']}",
                f"{self._fmt(row['ned'], 'F')} {u['F']}", f"{self._fmt(row['side'], 'L', 2)} {u['L']}",
                "" if row["utilisation"] is None else f"{row['utilisation']:.2f}", row["below"],
                "" if row["footing"] is None else f"{self._fmt(row['footing'], 'L', 2)} {u['L']}"))
        for index, c in enumerate(centres or []):
            cr = c.get("cr")
            if cr:
                ec8 = f"x: {'yes' if c['regularX'] else 'NO'}, y: {'yes' if c['regularY'] else 'NO'}"
            else:
                ec8 = "no stiffness in x or y"
            self.story_tree.insert("", "end", iid=f"s{index}",
                                   tags=("marked",) if cr and not (c["regularX"] and c["regularY"]) else (), values=(
                self.story_names.get(c["floor"], c["floor"]), f"{self._fmt(c['weight'], 'F', 0)} {u['F']}",
                f"{self._fmt(c['cm'][0], 'L', 2)}, {self._fmt(c['cm'][1], 'L', 2)}",
                f"{self._fmt(cr[0], 'L', 2)}, {self._fmt(cr[1], 'L', 2)}" if cr else "",
                f"{self._fmt(c['e0x'], 'L', 2)}, {self._fmt(c['e0y'], 'L', 2)}" if cr else "",
                f"{self._fmt(c['rx'], 'L', 2)}, {self._fmt(c['ry'], 'L', 2)}" if cr else "",
                self._fmt(c["ls"], "L", 2), f"±{self._fmt(0.05 * c['lx'], 'L', 2)}, ±{self._fmt(0.05 * c['ly'], 'L', 2)}",
                ec8))
        self.summary.configure(text=f"Lengths in {u['L']}, areas in {u['A']}, loads in {u['F']}. G and Q are "
                                    "characteristic; NEd = γG G + γQ Q. " + DISCLAIMER)

    # ---- export ----

    def _tables(self) -> list[tuple[str, list[str], list[list]]]:
        unit = self._unit()
        u = UNIT_NAMES[unit]

        def num(value, kind, digits=3):
            return "" if value is None else round(from_si(value, kind, unit), digits)

        tables = []
        loads = self.result.get("loads")
        if loads:
            headers = ["Story", "Column ID", f"Tributary area ({u['A']})", f"G on it ({u['F']})", f"Q on it ({u['F']})",
                       "αA", f"NEd from its floors ({u['F']})", f"G down to its foot ({u['F']})",
                       f"Q down to its foot ({u['F']})", f"NEd at its foot ({u['F']})", f"Suggested side ({u['L']})",
                       f"Section now ({u['A']})", "Utilisation now", "Continues in", f"Footing side ({u['L']})",
                       "Above the limits", "Column GUID"]
            rows = [[self.story_names.get(r["column"]["floor"], r["column"]["floor"]), r["column"]["id"],
                     num(r["area"], "A"), num(r["g"], "F"), num(r["q"], "F"), round(r["alpha"], 3),
                     num(r["nedHere"], "F"), num(r["gTotal"], "F"), num(r["qTotal"], "F"), num(r["ned"], "F"),
                     num(r["side"], "L"), num(r["column"]["area"], "A", 4),
                     "" if r["utilisation"] is None else round(r["utilisation"], 3), r["below"],
                     num(r["footing"], "L"), "yes" if r["marked"] else "", r["column"]["guid"]]
                    for r in loads["rows"]]
            tables.append(("Column loads", headers, rows))
        centres = self.result.get("centres")
        if centres:
            headers = ["Story", f"Seismic weight ({u['F']})", f"CM x ({u['L']})", f"CM y ({u['L']})",
                       f"CR x ({u['L']})", f"CR y ({u['L']})", f"e0x ({u['L']})", f"e0y ({u['L']})", f"rx ({u['L']})",
                       f"ry ({u['L']})", f"ls ({u['L']})", f"Accidental eax ({u['L']})", f"Accidental eay ({u['L']})",
                       "e0x <= 0.30 rx", "rx >= ls", "e0y <= 0.30 ry", "ry >= ls"]
            rows = []
            for c in centres:
                cr = c.get("cr")
                rows.append([self.story_names.get(c["floor"], c["floor"]), num(c["weight"], "F", 1),
                             num(c["cm"][0], "L"), num(c["cm"][1], "L"),
                             num(cr[0], "L") if cr else "", num(cr[1], "L") if cr else "",
                             num(c.get("e0x"), "L"), num(c.get("e0y"), "L"), num(c.get("rx"), "L"),
                             num(c.get("ry"), "L"), num(c["ls"], "L"), num(0.05 * c["lx"], "L"),
                             num(0.05 * c["ly"], "L")] +
                            (["yes" if c["e0x"] <= 0.30 * c["rx"] + EPSILON else "no",
                              "yes" if c["rx"] >= c["ls"] - EPSILON else "no",
                              "yes" if c["e0y"] <= 0.30 * c["ry"] + EPSILON else "no",
                              "yes" if c["ry"] >= c["ls"] - EPSILON else "no"] if cr else ["", "", "", ""]))
            tables.append(("Centres per story", headers, rows))
        return tables

    def export(self) -> None:
        if not self.result:
            self.window.set_status("Press Calculate first; there is nothing to export yet.", "warning")
            return
        tables = self._tables()
        if not tables:
            self.window.set_status("Nothing to export.", "warning")
            return
        stamp = time.strftime("%Y-%m-%d %H%M")
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the structural scheme check",
                                            initialfile=f"Structural scheme check {stamp}.xlsx",
                                            defaultextension=".xlsx", filetypes=FILE_TYPES)
        if not path:
            return
        written = [path]
        try:
            if path.lower().endswith(".xlsx"):
                write_workbook(path, tables)
            else:
                # a CSV file holds one table: the second goes next to it
                write_table(path, tables[0][1], tables[0][2])
                for name, headers, rows in tables[1:]:
                    other = str(Path(path).with_name(f"{Path(path).stem} {name.lower()}{Path(path).suffix}"))
                    write_table(other, headers, rows)
                    written.append(other)
        except OSError as e:
            self.window.set_status(f"Cannot write {path}: {e}", "error")
            return
        self.window.set_status(f"Exported to {' and '.join(written)}.", "ok")

    # ---- drawing ----

    def _layer_index(self, name: str) -> int | None:
        if name in self.layers:
            return self.layers[name]
        answer = run_tapir("CreateLayers", {"layerDataArray": [{"name": name}]}).get("attributeIds", [])
        if answer and isinstance(answer[0], dict) and "error" in answer[0]:
            raise ArchicadError(f"Cannot create the layer {name}: {answer[0]['error'].get('message', '')}")
        self._load_layers()
        return self.layers.get(name)

    def _on_layer(self, layer_index: int) -> list[dict]:
        found = []
        for kind in ("Hatch", "Text", "PolyLine"):
            try:
                ids = run_tapir("GetElementsByType", {"elementType": kind}).get("elements", [])
            except ArchicadError as e:
                print(f"Cannot read the {kind} elements: {e}")
                continue
            for element_id, detail in zip(ids, get_details_of_elements(ids, ["layerIndex"])):
                if "error" not in detail and int(detail.get("layerIndex", -1)) == layer_index:
                    found.append({"elementId": element_id["elementId"]})
        return found

    @staticmethod
    def _hatch(polygon: Polygon, color, floor: int) -> dict:
        def ring(coords):
            return [{"x": x, "y": y} for x, y in list(coords)[:-1]]

        rgb = {"red": color[0], "green": color[1], "blue": color[2]}
        hatch = {"coordinates": ring(polygon.exterior.coords), "floorInd": floor, "contourPenIndex": 0,
                 "foregroundColor": rgb, "backgroundColor": rgb}
        holes = [{"polygonOutline": ring(h.coords)} for h in polygon.interiors if len(h.coords) > 3]
        if holes:
            hatch["holes"] = holes
        return hatch

    @staticmethod
    def _polyline(points: list[tuple[float, float]], floor: int) -> dict:
        return {"coordinates": [{"x": x, "y": y} for x, y in points], "floorInd": floor}

    def _create(self, command: str, key: str, items: list[dict]) -> tuple[int, list[str]]:
        made, errors = 0, []
        for chunk in batched(items, 500):
            answer = run_tapir(command, {key: chunk}).get("elements", [])
            made += sum(1 for item in answer if isinstance(item, dict) and "elementId" in item)
            errors += item_errors(answer)
        return made, errors

    def _drawing(self, scale: float) -> tuple[list[dict], list[dict], list[dict]]:
        """ The fills, polylines and texts to draw, without their layer. """
        unit = self._unit()
        u = UNIT_NAMES[unit]
        text_size = TEXT_MM * scale / 1000.0
        hatches, polylines, texts = [], [], []
        loads = self.result.get("loads")
        if loads:
            rows = {r["column"]["guid"]: r for r in loads["rows"]}
            colours = {guid: PALETTE[index % len(PALETTE)] for index, guid in enumerate(rows)}
            for item in loads["wallCells"]:
                hatches += [self._hatch(p, WALL_COLOR, item["floor"]) for p in polygons_of(item["cell"]) if p.area > EPSILON]
            for item in loads["cells"]:
                row = rows.get(item["guid"])
                if row is None:
                    continue
                colour = MARKED_COLOR if row["marked"] else colours[item["guid"]]
                hatches += [self._hatch(p, colour, item["floor"]) for p in polygons_of(item["cell"]) if p.area > EPSILON]
                record = loads["records"][(item["guid"], item["floor"])]
                anchor = item["cell"].representative_point()
                name = row["column"]["id"] or row["column"]["guid"][:8]
                texts.append({"x": anchor.x, "y": anchor.y, "floor": item["floor"],
                              "text": f"{name}: {self._fmt(record['area'], 'A')} {u['A']}, NEd "
                                      f"{self._fmt(record['ned'], 'F', 0)} {u['F']}"})
            for row in loads["rows"]:
                column = row["column"]
                name = column["id"] or column["guid"][:8]
                text = f"{name}: NEd {self._fmt(row['ned'], 'F', 0)} {u['F']} at its foot, side {self._fmt(row['side'], 'L', 2)} {u['L']}"
                if row["footing"] is not None:
                    text += f", footing {self._fmt(row['footing'], 'L', 2)} {u['L']}"
                if row["marked"]:
                    text += " (above the limits)"
                texts.append({"x": column["xy"][0] + text_size, "y": column["xy"][1] - 1.5 * text_size,
                              "floor": column["floor"], "text": text})
        for c in self.result.get("centres") or []:
            size = MARKER_MM * scale / 1000.0
            floor = c["floor"]
            x, y = c["cm"]
            polylines.append(self._polyline([(x - size, y), (x + size, y)], floor))
            polylines.append(self._polyline([(x, y - size), (x, y + size)], floor))
            texts.append({"x": x + size, "y": y + size / 2, "floor": floor, "text": "CM"})
            if c.get("cr"):
                rx_, ry_ = c["cr"]
                polylines.append(self._polyline([(rx_ - size, ry_ - size), (rx_ + size, ry_ - size), (rx_ + size, ry_ + size),
                                                  (rx_ - size, ry_ + size), (rx_ - size, ry_ - size)], floor))
                if math.dist(c["cm"], c["cr"]) > EPSILON:
                    polylines.append(self._polyline([c["cm"], c["cr"]], floor))
                texts.append({"x": rx_ + size, "y": ry_ - size, "floor": floor,
                              "text": f"CR  e0x {self._fmt(c['e0x'], 'L', 2)}, e0y {self._fmt(c['e0y'], 'L', 2)}, "
                                      f"rx {self._fmt(c['rx'], 'L', 2)}, ry {self._fmt(c['ry'], 'L', 2)}, "
                                      f"ls {self._fmt(c['ls'], 'L', 2)} {u['L']}; EC8 regular in plan: x "
                                      f"{'yes' if c['regularX'] else 'NO'}, y {'yes' if c['regularY'] else 'NO'}"})
        return hatches, polylines, texts

    def draw(self) -> None:
        if not self.result:
            self.window.set_status("Press Calculate first.", "warning")
            return
        name = self.layer.get().strip()
        if not name:
            self.window.set_status("Give the layer to draw on.", "warning")
            return
        self.save_settings()
        try:
            scale = float(run_tapir("GetCurrentWindowDrawingScale").get("scale") or 100.0)
        except ArchicadError:
            scale = 100.0
        hatches, polylines, texts = self._drawing(scale)
        if not hatches and not polylines and not texts:
            self.window.set_status("Nothing to draw.", "warning")
            return
        with self.window.busy("Reading the layer..."):
            old = self._on_layer(self.layers[name]) if name in self.layers else []
        message = (f"Draw {len(hatches):,} fill(s), {len(polylines):,} polyline(s) and {len(texts):,} text(s) on the "
                   f"layer {name}?")
        if name not in self.layers:
            message += f"\n\nThe layer {name} is created."
        if old:
            message += f"\n\nFirst the {len(old):,} fill(s), text(s) and polyline(s) already on that layer, on every " \
                       "story, are deleted."
        message += "\n\nNothing else in the model is changed."
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message):
            return
        with self.window.busy("Drawing..."):
            layer_index = self._layer_index(name)
            if layer_index is None:
                self.window.set_status(f"The layer {name} cannot be found or created.", "error")
                return
            kept = []
            for chunk in batched(old):
                kept += item_errors(run_tapir("DeleteElements", {"elements": chunk}).get("executionResults", []))
            for error in kept[:5]:
                print(f"Not deleted: {error}")
            for item in hatches + polylines:
                item["layerIndex"] = layer_index
            text_data = [{"coordinate": {"x": t["x"], "y": t["y"], "z": 0.0}, "text": t["text"], "floorIndex": t["floor"],
                          "layerIndex": layer_index, "height": TEXT_MM} for t in texts]
            made, errors = self._create("CreateHatches", "hatchesData", hatches)
            made_lines, line_errors = self._create("CreatePolylines", "polylinesData", polylines)
            made_texts, text_errors = self._create("CreateTexts", "textsData", text_data)
        errors += line_errors + text_errors
        for error in errors[:10]:
            print(f"Not drawn: {error}")
        if errors:
            self.window.set_status(f"Drew {made:,} fill(s), {made_lines:,} polyline(s) and {made_texts:,} text(s); "
                                   f"{len(errors)} failed, the first: {errors[0]}. The floor plan must be the current "
                                   "window.", "warning")
        elif kept:
            self.window.set_status(f"Drew {made:,} fill(s), {made_lines:,} polyline(s) and {made_texts:,} text(s), but "
                                   f"{len(kept)} item(s) of the earlier drawing could not be deleted, the first: {kept[0]}.",
                                   "warning")
        else:
            self.window.set_status(f"Drew {made:,} fill(s), {made_lines:,} polyline(s) and {made_texts:,} text(s) on "
                                   f"the layer {name}.", "ok")

    # ---- closing ----

    def close(self) -> None:
        self.save_settings()

    def run(self) -> None:
        self.window.run(on_start=self.load, on_close=self.close)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    StructuralSchemeCheck().run()
