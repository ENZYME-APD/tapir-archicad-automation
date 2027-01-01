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
# min-tapir-version = "1.8.1"
# changes = "model"
# ///

"""
Visibility Graph Analysis

Space syntax visibility graph analysis (VGA) of one story: which parts of the plan are central and visible and
which are hidden. The method is the one of Turner, Doxa, O'Sullivan and Penn, "From isovists to visibility
graphs" (2001), with the measures normalised as depthmapX does, so the numbers compare with depthmapX's.

How it works:
- the open space is the floor of the zones of the story (or of the zones picked), joined through the openings of
  the doors in their walls (unless doors are closed), minus what blocks the view at eye height: walls, columns
  and curtain walls whose height spans the eye height, and, when ticked, objects that reach above it;
- a grid of points is laid over the open space (the centre of each grid cell that lies in it);
- two points are joined when the straight line between them crosses no obstacle (shapely), which makes the
  visibility graph;
- per point: connectivity (how many points it sees), visual mean depth (the mean number of visual steps to every
  point it can reach), visual integration [HH] (Hillier and Hanson's normalisation, as depthmapX), the visual
  clustering coefficient and, when ticked, the isovist area, perimeter and the farthest it sees.

"Draw map" colours the plan by the chosen measure with fills on a layer of its own, after deleting the fills,
texts and polylines already on that layer of that story, with a legend from low to high. "Export..." saves the
average and highest value of each measure per zone. "Draw isovist" draws the isovist of a selected Hotspot or
object as a polyline.

The settings are saved in Documents/Tapir/VisibilityGraphAnalysis.json.
"""

import json
import math
import sys
import time
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, ttk

import numpy as np
import shapely
from shapely.geometry import GeometryCollection, MultiPolygon, Polygon, box
from shapely.ops import unary_union

try:
    from utilities.archicad import ArchicadError, batched, get_details_of_elements, item_errors, run_tapir
    from utilities.export import FILE_TYPES, write_table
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


SCRIPT_NAME = "Visibility Graph Analysis"
EPSILON = 1e-6
# a sight line may touch the boundary of the open space (graze a wall corner) within this distance
VISIBILITY_TOLERANCE = 1e-4
# how far a door's opening reaches past the faces of its wall, so it joins the zones on both sides
OPENING_OVERLAP = 0.03
# a way narrower than this (m), between two walls or columns, is closed
CLOSED_GAP = 0.01
# how far (m) the straight pieces that follow a curved edge may lie from it
CURVE_ERROR = 0.005
# parts of the open space smaller than this (m2) are left out
MIN_AREA = 0.05
# the sight lines tested in one call
SIGHT_BATCH = 200_000
# the points whose depths are found in one matrix product
DEPTH_BATCH = 256
# rays cast round a point for its isovist, besides the ones to every corner of the open space
ISOVIST_BASE_RAYS = 360
ISOVIST_ANGLE_STEP = 1e-5
# the most ray and edge pairs tested at once
ISOVIST_CHUNK = 2_000_000
# the most points the script computes at all (the graph needs about 4 bytes per pair of points)
HARD_POINT_LIMIT = 12000
ARC_SEGMENTS = 32
# corners closer than this (m) are drawn as one
DRAWN_GAP = 0.002
FEET = 0.3048

UNITS = {"m": "Metres (m)", "ft": "Feet"}
DEFAULTS = {"m": {"spacing": "0.5", "eye": "1.6"}, "ft": {"spacing": "1.5", "eye": "5.25"}}
DEFAULT_LAYER = "Visibility analysis"
DEFAULT_POINT_LIMIT = 4000
LEGEND_TEXT_MM = 2.5

# the measures: key, label, whether it is a length (L) or an area (A) to convert to the unit, and digits shown
MEASURES = [
    ("connectivity", "Connectivity", None, 0),
    ("integration", "Visual integration [HH]", None, 3),
    ("meanDepth", "Visual mean depth", None, 3),
    ("clustering", "Visual clustering coefficient", None, 3),
    ("isovistArea", "Isovist area", "A", 2),
    ("isovistPerimeter", "Isovist perimeter", "L", 2),
    ("isovistMaxRadial", "Isovist farthest view", "L", 2),
]
MEASURE_LABELS = {key: label for key, label, _kind, _digits in MEASURES}
ISOVIST_KEYS = ("isovistArea", "isovistPerimeter", "isovistMaxRadial")

# the colour scale from low to high (blue, cyan, green, yellow, red), as depthmapX draws it
RAMP = [(0.0, 0.0, 1.0), (0.0, 1.0, 1.0), (0.0, 1.0, 0.0), (1.0, 1.0, 0.0), (1.0, 0.0, 0.0)]
NO_VALUE_COLOR = (0.75, 0.75, 0.75)
SEES_ALL_COLOR = (0.5, 0.0, 0.0)
NO_VALUE_BAND, SEES_ALL_BAND = -1, -2


class Stopped(Exception):
    """ The user pressed Stop. """


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


SETTINGS_FILE = settings_folder() / "VisibilityGraphAnalysis.json"


def parse_number(text) -> float | None:
    try:
        value = float(str(text).strip().replace(",", "."))
    except ValueError:
        return None
    return value if math.isfinite(value) else None


def from_unit(value: float, unit: str) -> float:
    return value * FEET if unit == "ft" else value


def to_unit(value: float, kind: str | None, unit: str) -> float:
    """ A measure in the unit: lengths in m or ft, areas in m2 or ft2, the others as they are. """
    if unit != "ft" or kind is None:
        return value
    return value / FEET if kind == "L" else value / (FEET * FEET)


def unit_suffix(kind: str | None, unit: str) -> str:
    if kind == "L":
        return unit
    if kind == "A":
        return "m²" if unit == "m" else "ft²"
    return ""


def ramp_color(fraction: float) -> tuple[float, float, float]:
    """ The colour of a value fraction of the way from low (0) to high (1). """
    fraction = min(1.0, max(0.0, fraction)) * (len(RAMP) - 1)
    index = min(int(fraction), len(RAMP) - 2)
    rest = fraction - index
    low, high = RAMP[index], RAMP[index + 1]
    return tuple(a + (b - a) * rest for a, b in zip(low, high))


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


def make_polygon(outline, holes=()) -> Polygon | None:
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


def arc_points(primitive: dict) -> list[tuple[float, float]]:
    cx, cy = _xy(primitive["orig"])
    r = float(primitive.get("r", 0.0))
    ratio = float(primitive.get("ratio") or 1.0)
    rotation = float(primitive.get("angle") or 0.0)
    if primitive.get("whole"):
        start, sweep = 0.0, 2 * math.pi
    else:
        start, end = float(primitive.get("begAng", 0.0)), float(primitive.get("endAng", 0.0))
        if primitive.get("reflected"):
            start, end = end, start
        sweep = (end - start) % (2 * math.pi) or 2 * math.pi
    steps = max(2, math.ceil(ARC_SEGMENTS * sweep / (2 * math.pi)))
    cos_r, sin_r = math.cos(rotation), math.sin(rotation)
    result = []
    for i in range(steps + 1):
        angle = start + sweep * i / steps
        x, y = r * math.cos(angle), r * ratio * math.sin(angle)
        result.append((cx + x * cos_r - y * sin_r, cy + x * sin_r + y * cos_r))
    return result


def outline_from_primitives(primitives: list[dict]):
    """ The convex hull of the lines, arcs, fills and pictures Archicad draws an object from (texts left out), or
    None when it draws none. """
    points = []
    in_text = False
    for primitive in primitives or []:
        kind = primitive.get("type")
        if kind == "Ctrl_TextBeg":
            in_text = True
        elif kind == "Ctrl_TextEnd":
            in_text = False
        elif in_text:
            continue
        elif kind == "Line":
            points += [_xy(primitive["c1"]), _xy(primitive["c2"])]
        elif kind == "Arc":
            points += arc_points(primitive)
        elif kind == "Tri":
            points += [_xy(p) for p in primitive.get("coordinates") or []]
        elif kind == "Poly":
            polygons = primitive.get("polygons") or []
            if polygons:
                points += read_ring(polygons[0].get("coordinates"), primitive.get("arcs"))
        elif kind == "Pict" and primitive.get("destBox"):
            b = primitive["destBox"]
            points += [(b["xMin"], b["yMin"]), (b["xMax"], b["yMax"]), (b["xMin"], b["yMax"]), (b["xMax"], b["yMin"])]
    if len(points) < 3:
        return None
    hull = shapely.MultiPoint(points).convex_hull
    return hull if isinstance(hull, Polygon) and hull.area > EPSILON else None


def spans(bottom: float, height: float, eye: float) -> bool:
    """ Whether an element from bottom to bottom + height (above its story) is cut at eye height. """
    return bottom - EPSILON <= eye <= bottom + height + EPSILON


class Wall:
    """ A wall: its reference line as the t axis, its left normal as the s axis, and its body, the floor plan cut
    fill, or a rectangle around the reference line when Archicad gives none. """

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
        self.bottom = float(d.get("bottomOffset") or 0.0)
        self.height = float(d.get("height") or 0.0)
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
        steps = max(1, math.ceil((last - first) / arc_step(outer)))
        rays = [middle + first + (last - first) * i / steps for i in range(steps + 1)]
        return make_polygon([(cx + outer * math.cos(t), cy + outer * math.sin(t)) for t in rays]
                            + [(cx + inner * math.cos(t), cy + inner * math.sin(t)) for t in reversed(rays)])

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

    def opening(self, center: float, width: float) -> Polygon | None:
        """ The opening of a door in this wall: its width along the wall, across the wall's body and a little past
        both faces. """
        if width <= EPSILON or self.curved:
            return None
        low, high = center - width / 2.0, center + width / 2.0
        s_low, s_high = self.s_range[0] - OPENING_OVERLAP, self.s_range[1] + OPENING_OVERLAP
        return Polygon([self.world(low, s_low), self.world(high, s_low), self.world(high, s_high),
                        self.world(low, s_high)])


def boundary_segments(region) -> np.ndarray:
    """ The edges of the outline and holes of a region, as an (n, 2, 2) array. """
    segments = []
    for polygon in polygons_of(region):
        for ring in [polygon.exterior] + list(polygon.interiors):
            points = np.asarray(ring.coords, dtype=float)
            if len(points) > 1:
                segments.append(np.stack([points[:-1], points[1:]], axis=1))
    return np.concatenate(segments) if segments else np.zeros((0, 2, 2))


def drawable_ring(points) -> list[tuple[float, float]]:
    """ The corners of a closed outline without those that lie on a straight edge or closer than DRAWN_GAP to the
    one before: Archicad does not draw an outline with two corners in one place. """
    ring = [(float(x), float(y)) for x, y in points]
    if len(ring) > 3:
        ring = list(Polygon(ring).exterior.simplify(DRAWN_GAP / 4.0).coords)[:-1]
    result = []
    for p in ring:
        if not result or math.dist(p, result[-1]) > DRAWN_GAP:
            result.append(p)
    while len(result) > 1 and math.dist(result[0], result[-1]) <= DRAWN_GAP:
        result.pop()
    return result


def grid_points(free, spacing: float) -> np.ndarray:
    """ The centres of the grid cells that lie in the open space, as an (n, 2) array. The grid starts at the
    project origin, so the same plan always gets the same points. """
    if free.is_empty:
        return np.zeros((0, 2))
    x0, y0, x1, y1 = free.bounds
    first_x = (math.floor(x0 / spacing) + 0.5) * spacing
    first_y = (math.floor(y0 / spacing) + 0.5) * spacing
    xs, ys = np.meshgrid(np.arange(first_x, x1, spacing), np.arange(first_y, y1, spacing))
    xs, ys = xs.ravel(), ys.ravel()
    if not len(xs):
        return np.zeros((0, 2))
    inside = shapely.contains_xy(free, xs, ys)
    return np.column_stack([xs[inside], ys[inside]])


# ---- the analysis ----

def visibility_matrix(points: np.ndarray, free, progress) -> tuple[np.ndarray, int]:
    """ The visibility graph as a dense 0/1 float32 matrix, and the number of pairs of points that see each other: the
    straight line between them crosses no edge of the open space (grown by a hair, so a line grazing a wall corner
    still sees past it). """
    count = len(points)
    check = free.buffer(VISIBILITY_TOLERANCE, join_style="mitre", mitre_limit=2.0)
    shapely.prepare(check)
    adjacency = np.zeros((count, count), dtype=np.float32)
    pairs = 0
    total = count * (count - 1) // 2
    done = 0
    i = 0
    while i < count - 1:
        # take sources until the batch holds about SIGHT_BATCH sight lines
        starts, ends = [], []
        size = 0
        while i < count - 1 and (size == 0 or size + (count - 1 - i) <= SIGHT_BATCH):
            others = np.arange(i + 1, count)
            starts.append(np.full(len(others), i))
            ends.append(others)
            size += len(others)
            i += 1
        a, b = np.concatenate(starts), np.concatenate(ends)
        visible = shapely.covers(check, shapely.linestrings(np.stack([points[a], points[b]], axis=1)))
        a, b = a[visible], b[visible]
        adjacency[a, b] = 1.0
        adjacency[b, a] = 1.0
        pairs += len(a)
        done += size
        progress(f"Building the visibility graph... {done:,} of {total:,} sight lines", done, total)
    return adjacency, pairs


def depthmap_d_value(nodes: np.ndarray) -> np.ndarray:
    """ The D value of Hillier and Hanson's normalisation for a graph of the given number of nodes, as depthmapX
    computes it: 2 (k (log2((k + 2) / 3) - 1) + 1) / ((k - 1)(k - 2)). """
    k = nodes.astype(float)
    with np.errstate(divide="ignore", invalid="ignore"):
        return 2.0 * (k * (np.log2((k + 2.0) / 3.0) - 1.0) + 1.0) / ((k - 1.0) * (k - 2.0))


def graph_measures(adjacency: np.ndarray, progress) -> dict[str, np.ndarray]:
    """ Connectivity, visual mean depth, visual integration [HH] and the visual clustering coefficient of every
    point, from the visibility graph as a dense 0/1 float32 matrix. The depths are found breadth first, a step at a
    time for DEPTH_BATCH points at once, with matrix products. A value that is not defined is NaN. """
    count = len(adjacency)
    connectivity = adjacency.sum(axis=1, dtype=np.float64)
    total_depth = np.zeros(count)
    reached = np.zeros(count)
    triangles = np.zeros(count)
    for start in range(0, count, DEPTH_BATCH):
        chunk = np.arange(start, min(count, start + DEPTH_BATCH))
        progress(f"Finding the visual depths... {start:,} of {count:,} points", start, count)
        rows = adjacency[chunk]
        # the clustering coefficient: the edges among each point's neighbours
        triangles[chunk] = ((rows @ adjacency) * rows).sum(axis=1, dtype=np.float64)
        visited = np.zeros((len(chunk), count), dtype=bool)
        visited[np.arange(len(chunk)), chunk] = True
        frontier = visited.astype(np.float32)
        depth = 0
        depths = np.zeros(len(chunk))
        nodes = np.ones(len(chunk))
        while True:
            depth += 1
            step = ((frontier @ adjacency) > 0.5) & ~visited
            new = step.sum(axis=1)
            if not new.any():
                break
            depths += depth * new
            nodes += new
            visited |= step
            frontier = step.astype(np.float32)
        total_depth[chunk] = depths
        reached[chunk] = nodes
    with np.errstate(divide="ignore", invalid="ignore"):
        mean_depth = np.where(reached > 1, total_depth / (reached - 1), np.nan)
        relative = np.where(reached > 2, 2.0 * (mean_depth - 1.0) / (reached - 2.0), np.nan)
        integration = np.where((reached > 2) & (mean_depth > 1.0 + EPSILON), depthmap_d_value(reached) / relative,
                               np.nan)
        clustering = np.where(connectivity > 1, triangles / (connectivity * (connectivity - 1.0)), np.nan)
    return {"connectivity": connectivity, "meanDepth": mean_depth, "integration": integration,
            "clustering": clustering, "reached": reached}


class Isovists:
    """ The isovist (the polygon a point sees) of points in the open space: rays cast to every corner of the open
    space, a hair to either side, and ISOVIST_BASE_RAYS more all round, each stopped at the nearest edge. """

    def __init__(self, free):
        self.segments = boundary_segments(free)
        corners = self.segments[:, 0, :] if len(self.segments) else np.zeros((0, 2))
        self.corners = corners
        self.base = np.linspace(-math.pi, math.pi, ISOVIST_BASE_RAYS, endpoint=False)
        if len(self.segments):
            self.a = self.segments[:, 0, :]
            self.e = self.segments[:, 1, :] - self.segments[:, 0, :]

    def polygon(self, point) -> np.ndarray | None:
        """ The isovist of the point as an (n, 2) array of its corners in angle order, or None. """
        if not len(self.segments):
            return None
        p = np.asarray(point, dtype=float)
        to_corners = self.corners - p
        angles = np.arctan2(to_corners[:, 1], to_corners[:, 0])
        angles = np.concatenate([self.base, angles - ISOVIST_ANGLE_STEP, angles, angles + ISOVIST_ANGLE_STEP])
        angles = np.unique(np.round(angles, 9))
        d = np.column_stack([np.cos(angles), np.sin(angles)])
        ap = self.a - p
        # p + t d = a + u e: t = (ap x e) / (d x e), u = (ap x d) / (d x e)
        cross_ap_e = ap[:, 0] * self.e[:, 1] - ap[:, 1] * self.e[:, 0]
        t = np.full(len(d), np.inf)
        rays_per_chunk = max(1, ISOVIST_CHUNK // len(self.segments))
        for start in range(0, len(d), rays_per_chunk):
            part = d[start:start + rays_per_chunk]
            denominator = part[:, 0:1] * self.e[None, :, 1] - part[:, 1:2] * self.e[None, :, 0]
            cross_ap_d = ap[None, :, 0] * part[:, 1:2] - ap[None, :, 1] * part[:, 0:1]
            with np.errstate(divide="ignore", invalid="ignore"):
                distance = cross_ap_e[None, :] / denominator
                u = cross_ap_d / denominator
            hit = (np.abs(denominator) > 1e-12) & (distance > 1e-9) & (u >= -1e-9) & (u <= 1.0 + 1e-9)
            t[start:start + rays_per_chunk] = np.where(hit, distance, np.inf).min(axis=1)
        keep = np.isfinite(t)
        if keep.sum() < 3:
            return None
        return p + d[keep] * t[keep, None]

    def measures(self, point) -> tuple[float, float, float]:
        """ (area, perimeter, farthest view) of the isovist of the point; NaN when it has none. """
        ring = self.polygon(point)
        if ring is None:
            return math.nan, math.nan, math.nan
        x, y = ring[:, 0], ring[:, 1]
        area = 0.5 * abs(float(np.dot(x, np.roll(y, -1)) - np.dot(y, np.roll(x, -1))))
        perimeter = float(np.hypot(*(np.roll(ring, -1, axis=0) - ring).T).sum())
        farthest = float(np.hypot(*(ring - np.asarray(point, dtype=float)).T).max())
        return area, perimeter, farthest


# ---- the window ----

class VisibilityGraphAnalysis:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Space syntax visibility graph analysis (VGA) of a story: lays a grid of points over the zones, joins "
            "every two points that see each other and measures connectivity, visual integration, mean depth and "
            "clustering per point. Press Count points, then Analyse, then Draw map.",
            min_width=1050, min_height=780)
        self.stories: dict[str, int] = {}
        self.story_names: dict[int, str] = {}
        self.story_levels: dict[int, float] = {}
        self.layers: dict[str, int] = {}
        self.picked_zones: list[str] = []
        self.result: dict | None = None
        self.rows: list[dict] = []
        self.stop_requested = False
        self.not_deleted = ""
        self._build_body()
        self.window.add_button("Draw isovist", self.draw_isovist)
        self.window.add_button("Export...", self.export)
        self.window.add_button("Draw map", self.draw_map)
        self.window.add_button("Count points", self.count_points)
        self.window.add_button("Analyse", self.analyse, primary=True)

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(3, weight=1)

        where = ttk.LabelFrame(body, text="Plan and grid", padding=(10, 6))
        where.grid(row=0, column=0, sticky="ew")
        ttk.Label(where, text="Story:").grid(row=0, column=0, sticky="w")
        self.story = tk.StringVar()
        self.story_box = ttk.Combobox(where, textvariable=self.story, state="readonly", width=28)
        self.story_box.grid(row=0, column=1, sticky="w", padx=(6, 0))
        self.scope = tk.StringVar(value="story")
        ttk.Radiobutton(where, text="All zones of the story", variable=self.scope, value="story").grid(
            row=0, column=2, sticky="w", padx=(16, 0))
        ttk.Radiobutton(where, text="Picked zones", variable=self.scope, value="picked").grid(
            row=0, column=3, sticky="w", padx=(10, 0))
        ttk.Button(where, text="Use selected zones", command=self.window.guarded(self.take_zones)).grid(
            row=0, column=4, sticky="w", padx=(6, 0))
        self.zone_note = ttk.Label(where, text="No zones picked.", style="Muted.TLabel")
        self.zone_note.grid(row=0, column=5, sticky="w", padx=(8, 0))

        ttk.Label(where, text="Units:").grid(row=1, column=0, sticky="w", pady=(6, 0))
        self.unit = tk.StringVar(value=UNITS["m"])
        unit_box = ttk.Combobox(where, textvariable=self.unit, values=list(UNITS.values()), state="readonly",
                                width=14)
        unit_box.grid(row=1, column=1, sticky="w", padx=(6, 0), pady=(6, 0))
        unit_box.bind("<<ComboboxSelected>>", lambda _e: self._unit_changed())
        self.current_unit = "m"
        ttk.Label(where, text="Grid spacing:").grid(row=1, column=2, sticky="e", padx=(16, 0), pady=(6, 0))
        self.spacing = tk.StringVar(value=DEFAULTS["m"]["spacing"])
        ttk.Entry(where, textvariable=self.spacing, width=7).grid(row=1, column=3, sticky="w", padx=(6, 0),
                                                                  pady=(6, 0))
        ttk.Label(where, text="Eye height:").grid(row=1, column=4, sticky="e", padx=(16, 0), pady=(6, 0))
        self.eye = tk.StringVar(value=DEFAULTS["m"]["eye"])
        ttk.Entry(where, textvariable=self.eye, width=7).grid(row=1, column=5, sticky="w", padx=(6, 0), pady=(6, 0))
        ttk.Label(where, text="Ask above:").grid(row=1, column=6, sticky="e", padx=(16, 0), pady=(6, 0))
        self.point_limit = tk.StringVar(value=str(DEFAULT_POINT_LIMIT))
        ttk.Entry(where, textvariable=self.point_limit, width=7).grid(row=1, column=7, sticky="w", padx=(6, 0),
                                                                      pady=(6, 0))
        ttk.Label(where, text="points").grid(row=1, column=8, sticky="w", padx=(4, 0), pady=(6, 0))

        self.doors_closed = tk.BooleanVar(value=False)
        ttk.Checkbutton(where, text="Doors are closed", variable=self.doors_closed).grid(
            row=2, column=0, columnspan=2, sticky="w", pady=(6, 0))
        self.objects_block = tk.BooleanVar(value=False)
        ttk.Checkbutton(where, text="Objects taller than eye height block the view", variable=self.objects_block).grid(
            row=2, column=2, columnspan=3, sticky="w", padx=(16, 0), pady=(6, 0))
        self.with_isovists = tk.BooleanVar(value=False)
        ttk.Checkbutton(where, text="Isovist area, perimeter and farthest view (slower)",
                        variable=self.with_isovists).grid(row=2, column=5, columnspan=4, sticky="w", padx=(16, 0),
                                                          pady=(6, 0))

        drawing = ttk.LabelFrame(body, text="Colour map", padding=(10, 6))
        drawing.grid(row=1, column=0, sticky="ew", pady=(8, 0))
        ttk.Label(drawing, text="Measure:").grid(row=0, column=0, sticky="w")
        self.measure = tk.StringVar(value=MEASURE_LABELS["integration"])
        ttk.Combobox(drawing, textvariable=self.measure, values=[label for _k, label, _u, _d in MEASURES],
                     state="readonly", width=28).grid(row=0, column=1, sticky="w", padx=(6, 0))
        ttk.Label(drawing, text="Colour bands:").grid(row=0, column=2, sticky="w", padx=(16, 0))
        self.bands = tk.StringVar(value="10")
        ttk.Entry(drawing, textvariable=self.bands, width=5).grid(row=0, column=3, sticky="w", padx=(6, 0))
        self.merge = tk.BooleanVar(value=True)
        ttk.Checkbutton(drawing, text="Merge the cells of a band into one fill", variable=self.merge).grid(
            row=0, column=4, sticky="w", padx=(16, 0))
        ttk.Label(drawing, text="Layer:").grid(row=1, column=0, sticky="w", pady=(6, 0))
        self.layer = tk.StringVar(value=DEFAULT_LAYER)
        self.layer_box = ttk.Combobox(drawing, textvariable=self.layer, width=28)
        self.layer_box.grid(row=1, column=1, sticky="w", padx=(6, 0), pady=(6, 0))
        ttk.Label(drawing, text="A layer that does not exist is created. The fills, texts and polylines already on "
                                "it on that story are replaced.", style="Muted.TLabel").grid(
            row=1, column=2, columnspan=3, sticky="w", padx=(16, 0), pady=(6, 0))

        results = ttk.Frame(body, padding=(0, 8, 0, 0))
        results.grid(row=3, column=0, sticky="nsew")
        results.columnconfigure(0, weight=1)
        results.rowconfigure(1, weight=1)
        top = ttk.Frame(results)
        top.grid(row=0, column=0, sticky="ew", pady=(0, 4))
        top.columnconfigure(0, weight=1)
        self.summary = ttk.Label(top, text="Press Count points to see how large the graph is, then Analyse.")
        self.summary.grid(row=0, column=0, sticky="w")
        self.stop_button = ttk.Button(top, text="Stop", command=self._request_stop, state="disabled")
        self.stop_button.grid(row=0, column=1, sticky="e")
        columns = [("number", "Zone", 70, "w"), ("name", "Name", 160, "w"), ("points", "Points", 60, "e"),
                   ("connectivity", "Connectivity avg / max", 140, "e"),
                   ("integration", "Integration [HH] avg / max", 150, "e"),
                   ("meanDepth", "Mean depth avg / max", 140, "e"),
                   ("clustering", "Clustering avg / max", 130, "e"),
                   ("isovistArea", "Isovist area avg / max", 150, "e")]
        self.tree = make_tree(results, columns, height=10)
        self.tree.container.grid(row=1, column=0, sticky="nsew")

    # ---- small helpers ----

    def _unit(self) -> str:
        return next((key for key, label in UNITS.items() if label == self.unit.get()), "m")

    def _unit_changed(self) -> None:
        new = self._unit()
        if new == self.current_unit:
            return
        for var in (self.spacing, self.eye):
            value = parse_number(var.get())
            if value is not None:
                metres = from_unit(value, self.current_unit)
                var.set(f"{(metres / FEET if new == 'ft' else metres):.4g}")
        self.current_unit = new
        if self.rows:
            self._show_rows()

    def _request_stop(self) -> None:
        self.stop_requested = True
        self.stop_button.state(["disabled"])

    def _progress(self, text: str, done: int = 0, total: int = 0) -> None:
        """ Shows the progress in the window and the palette's ring; raises Stopped once Stop was pressed in
        either. """
        self.window.set_status(text)
        self.window.root.update()
        if show_progress(text, done, total) or self.stop_requested:
            raise Stopped()

    def _measure_key(self) -> str:
        return next((key for key, label, _u, _d in MEASURES if label == self.measure.get()), "integration")

    # ---- settings ----

    def _settings_data(self) -> dict:
        return {"unit": self._unit(), "spacing": self.spacing.get(), "eye": self.eye.get(),
                "pointLimit": self.point_limit.get(), "scope": self.scope.get(), "pickedZones": self.picked_zones,
                "doorsClosed": self.doors_closed.get(), "objectsBlock": self.objects_block.get(),
                "withIsovists": self.with_isovists.get(), "measure": self._measure_key(), "bands": self.bands.get(),
                "merge": self.merge.get(), "layer": self.layer.get()}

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
        for key, var in (("spacing", self.spacing), ("eye", self.eye), ("pointLimit", self.point_limit),
                         ("bands", self.bands), ("layer", self.layer)):
            if isinstance(data.get(key), (str, int, float)):
                var.set(str(data[key]))
        for key, var in (("doorsClosed", self.doors_closed), ("objectsBlock", self.objects_block),
                         ("withIsovists", self.with_isovists), ("merge", self.merge)):
            if key in data:
                var.set(bool(data[key]))
        if data.get("scope") in ("story", "picked"):
            self.scope.set(data["scope"])
        if data.get("measure") in MEASURE_LABELS:
            self.measure.set(MEASURE_LABELS[data["measure"]])
        self.picked_zones = [g for g in data.get("pickedZones") or [] if isinstance(g, str)]
        self._show_zone_note()

    def save_settings(self) -> None:
        try:
            SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
            with open(SETTINGS_FILE, "w", encoding="utf-8") as file:
                json.dump(self._settings_data(), file, indent=2, ensure_ascii=False)
        except OSError as e:
            print(f"Cannot save the settings to {SETTINGS_FILE}: {e}")

    def _read_settings(self) -> dict | None:
        """ The parsed settings, or None after showing what is wrong. """
        if self.story.get() not in self.stories:
            self.window.set_status("Pick a story.", "warning")
            return None
        unit = self._unit()
        spacing = parse_number(self.spacing.get())
        if spacing is None or from_unit(spacing, unit) < 0.05:
            self.window.set_status("The grid spacing must be a number of at least 0.05 m (2 in).", "warning")
            return None
        eye = parse_number(self.eye.get())
        if eye is None or eye <= 0:
            self.window.set_status("The eye height must be a positive number.", "warning")
            return None
        limit = parse_number(self.point_limit.get())
        if limit is None or limit < 10:
            self.window.set_status("The number of points to ask above must be a number of at least 10.", "warning")
            return None
        if self.scope.get() == "picked" and not self.picked_zones:
            self.window.set_status("Select zones in Archicad and press Use selected zones, or analyse all zones of "
                                   "the story.", "warning")
            return None
        return {"floorIndex": self.stories[self.story.get()], "unit": unit, "spacing": from_unit(spacing, unit),
                "eye": from_unit(eye, unit), "pointLimit": int(limit),
                "zoneGuids": set(self.picked_zones) if self.scope.get() == "picked" else None,
                "doorsClosed": self.doors_closed.get(), "objectsBlock": self.objects_block.get(),
                "withIsovists": self.with_isovists.get()}

    # ---- start ----

    def load(self) -> None:
        with self.window.busy("Reading the stories and layers..."):
            answer = run_tapir("GetStories")
            stories = sorted(answer.get("stories", []), key=lambda s: s["index"])
            self.story_names = {s["index"]: s.get("name") or f"Story {s['index']}" for s in stories}
            self.story_levels = {s["index"]: float(s.get("level") or 0.0) for s in stories}
            self.stories = {f"{s['index']}. {self.story_names[s['index']]}": s["index"] for s in stories}
            self.story_box.configure(values=list(self.stories))
            current = answer.get("actStory", 0)
            for label, index in self.stories.items():
                if index == current:
                    self.story.set(label)
            self._load_layers()
        self.load_settings()
        self.window.set_status("Press Count points to see how large the graph is, then Analyse.")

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

    # ---- zones ----

    def take_zones(self) -> None:
        selected = run_tapir("GetSelectedElements").get("elements", [])
        details = get_details_of_elements(selected, ["type", "floorIndex"])
        zones = [(e["elementId"]["guid"], d.get("floorIndex")) for e, d in zip(selected, details)
                 if d.get("type") == "Zone"]
        if not zones:
            self.window.set_status("Select the zones to analyse in Archicad first.", "warning")
            return
        self.picked_zones = [guid for guid, _floor in zones]
        self.scope.set("picked")
        floors = {floor for _guid, floor in zones if floor is not None}
        if len(floors) == 1:
            floor = floors.pop()
            for label, index in self.stories.items():
                if index == floor:
                    self.story.set(label)
        self._show_zone_note()
        self.save_settings()
        message = f"{len(zones)} zone(s) picked."
        if len(floors) > 1:
            message += " They are on several stories: only those on the story chosen are analysed."
        self.window.set_status(message, "ok")

    def _show_zone_note(self) -> None:
        self.zone_note.configure(text=f"{len(self.picked_zones)} zone(s) picked." if self.picked_zones
                                 else "No zones picked.")

    # ---- reading the plan ----

    @staticmethod
    def _on_story(element_type: str, floor: int, fields: list[str]) -> list[dict]:
        """ The details of the elements of the type on the story, each with its elementId. """
        try:
            ids = run_tapir("GetElementsByType", {"elementType": element_type}).get("elements", [])
        except ArchicadError as e:
            print(f"Cannot read the {element_type} elements: {e}")
            return []
        floors = get_details_of_elements(ids, ["floorIndex"])
        ids = [i for i, d in zip(ids, floors) if "error" not in d and int(d.get("floorIndex", -999)) == floor]
        details = get_details_of_elements(ids, list(dict.fromkeys(["type", "floorIndex"] + fields)))
        return [{**detail, "elementId": element_id["elementId"]}
                for element_id, detail in zip(ids, details) if "error" not in detail]

    def _objects(self, floor: int, eye: float) -> tuple[list, int]:
        """ The outlines of the objects on the story that reach from below to above eye height, and how many
        objects were left out because they do not. """
        level = self.story_levels.get(floor, 0.0)
        objects = self._on_story("Object", floor, ["details"])
        tall, low = [], 0
        for o in objects:
            d = o.get("details") or {}
            bottom = float((d.get("origin") or {}).get("z") or 0.0) - level
            height = float((d.get("dimensions") or {}).get("z") or 0.0)
            if spans(bottom, height, eye):
                tall.append(o)
            else:
                low += 1
        outlines = []
        for chunk in batched([{"elementId": o["elementId"]} for o in tall]):
            items = run_tapir("GetDrawingPrimitivesOfElements", {"elements": chunk}).get(
                "drawingPrimitivesOfElements", [])
            for item in items:
                if isinstance(item, dict) and "error" not in item:
                    outline = outline_from_primitives(item.get("primitives"))
                    if outline is not None:
                        outlines.append(outline)
        return outlines, low

    def _read_plan(self, settings: dict) -> dict:
        floor, eye = settings["floorIndex"], settings["eye"]
        status = self.window.set_status
        notes = []

        status("Reading the zones...")
        zones = []
        for detail in self._on_story("Zone", floor, ["details"]):
            if settings["zoneGuids"] is not None and detail["elementId"]["guid"] not in settings["zoneGuids"]:
                continue
            d = detail.get("details") or {}
            polygon = make_polygon(read_ring(d.get("polygonOutline"), d.get("polygonArcs")),
                                   [read_ring(h.get("polygonOutline"), h.get("polygonArcs"))
                                    for h in d.get("holes") or []])
            if polygon is None:
                continue
            zones.append({"elementId": detail["elementId"], "number": str(d.get("numberStr", "")),
                          "name": str(d.get("name", "")), "polygon": polygon})

        status("Reading the walls, columns and curtain walls...")
        walls = {}
        blocking = []
        solids = []
        below_or_above = 0
        for detail in self._on_story("Wall", floor, ["details", "floorPlanPolygons"]):
            d = detail.get("details") or {}
            if "begCoordinate" not in d or "endCoordinate" not in d:
                continue
            wall = Wall(detail)
            if wall.body is None:
                continue
            walls[wall.guid] = wall
            if spans(wall.bottom, wall.height, eye):
                blocking.append(wall)
            else:
                below_or_above += 1
        for detail in self._on_story("Column", floor, ["details", "floorPlanPolygons"]):
            d = detail.get("details") or {}
            body = column_body(detail)
            if body is None:
                continue
            if spans(float(d.get("bottomOffset") or 0.0), float(d.get("height") or 0.0), eye):
                solids.append(body)
            else:
                below_or_above += 1
        level = self.story_levels.get(floor, 0.0)
        for detail in self._on_story("CurtainWall", floor, ["details", "floorPlanPolygons"]):
            d = detail.get("details") or {}
            body = element_polygons(detail)
            if body is None:
                continue
            if "height" not in d or spans(float(d.get("zCoordinate") or level) - level, float(d["height"]), eye):
                solids.append(body)
            else:
                below_or_above += 1
        if below_or_above:
            notes.append(f"{below_or_above} wall(s), curtain wall(s) or column(s) below or above eye height do not block the view")

        openings = []
        status("Reading the doors and windows...")
        skipped = 0
        for kind in ("Window", "Door"):
            for detail in self._on_story(kind, floor, ["details"]):
                d = detail.get("details") or {}
                wall = walls.get((d.get("ownerElementId") or {}).get("guid"))
                if wall is None or "centerOffset" not in d:
                    skipped += kind == "Door"
                    continue
                center, width = float(d["centerOffset"]), float(d.get("width") or 0.0)
                wall.close(center, width)
                if kind == "Door" and not settings["doorsClosed"]:
                    opening = wall.opening(center, width)
                    if opening is None:
                        skipped += 1
                    else:
                        openings.append(opening)
        if skipped and not settings["doorsClosed"]:
            notes.append(f"{skipped} door(s) not in a straight wall are closed")
        solids += [wall.body for wall in blocking]

        if settings["objectsBlock"]:
            status("Reading the objects...")
            try:
                outlines, low = self._objects(floor, eye)
                solids += outlines
                if low:
                    notes.append(f"{low} object(s) lower than eye height (or above it) do not block the view")
            except ArchicadError as e:
                notes.append(f"objects not read ({e}); is the floor plan the current window?")

        door_space = unary_union(openings) if openings else Polygon()
        obstacles = unary_union(solids) if solids else Polygon()
        if not door_space.is_empty and not obstacles.is_empty:
            obstacles = obstacles.difference(door_space)
        walkable = unary_union([z["polygon"] for z in zones] + ([door_space] if not door_space.is_empty else []))
        free = walkable.difference(obstacles) if not obstacles.is_empty else walkable
        if not free.is_empty:
            free = unary_union([p for p in polygons_of(without_slits(free)) if p.area > MIN_AREA])
        return {"zones": zones, "free": free, "notes": notes}

    # ---- counting and analysing ----

    def _prepare(self, settings: dict) -> dict | None:
        with self.window.busy("Reading the plan..."):
            plan = self._read_plan(settings)
        if not plan["zones"]:
            self.window.set_status("There is no zone to analyse on this story. The open space is the floor of the "
                                   "zones: give every room and corridor a zone.", "warning")
            return None
        if plan["free"].is_empty:
            self.window.set_status("No open space was found: the zones are covered by walls.", "warning")
            return None
        plan["points"] = grid_points(plan["free"], settings["spacing"])
        if not len(plan["points"]):
            self.window.set_status("No grid point falls in the open space: make the grid spacing smaller.", "warning")
            return None
        return plan

    @staticmethod
    def _size_text(count: int) -> str:
        megabytes = count * count * 4 / 1e6
        return (f"{count:,} points, {count * (count - 1) // 2:,} sight lines to test, about {megabytes:,.0f} MB of "
                "memory for the graph")

    def count_points(self) -> None:
        settings = self._read_settings()
        if settings is None:
            return
        self.save_settings()
        plan = self._prepare(settings)
        if plan is None:
            return
        count = len(plan["points"])
        message = f"{self._size_text(count)}."
        kind = "ok"
        if count > HARD_POINT_LIMIT:
            message += f" That is more than the {HARD_POINT_LIMIT:,} points this script computes: make the grid " \
                       "spacing larger or pick fewer zones."
            kind = "warning"
        elif count > settings["pointLimit"]:
            message += " Analyse asks before it starts, as it may take long."
            kind = "warning"
        if plan["notes"]:
            message += " Note: " + "; ".join(plan["notes"]) + "."
        self.window.set_status(message, kind)

    def analyse(self) -> None:
        settings = self._read_settings()
        if settings is None:
            return
        self.save_settings()
        plan = self._prepare(settings)
        if plan is None:
            return
        points = plan["points"]
        count = len(points)
        if count > HARD_POINT_LIMIT:
            self.window.set_status(f"{self._size_text(count)}: more than the {HARD_POINT_LIMIT:,} points this script "
                                   "computes. Make the grid spacing larger or pick fewer zones.", "warning")
            return
        if count > settings["pointLimit"] and not self.window.ask_ok_cancel(
                SCRIPT_NAME, f"{self._size_text(count)}.\n\nThe graph grows with the square of the number of points, "
                             f"so this may take several minutes. You can stop it with Stop.\n\nGo on?"):
            self.window.set_status("Not started. Make the grid spacing larger to have fewer points.")
            return

        self.stop_requested = False
        self.stop_button.state(["!disabled"])
        started = time.monotonic()
        try:
            with self.window.busy("Building the visibility graph..."):
                adjacency, pairs = visibility_matrix(points, plan["free"], self._progress)
                values = graph_measures(adjacency, self._progress)
                # each point of a part reaches all of that part, so its points add up to one
                parts = round(float((1.0 / values["reached"]).sum()))
                del adjacency
                if settings["withIsovists"]:
                    isovists = Isovists(plan["free"])
                    found = np.full((count, 3), np.nan)
                    for index, point in enumerate(points):
                        if index % 50 == 0:
                            self._progress(f"Measuring the isovists... {index:,} of {count:,} points", index, count)
                        found[index] = isovists.measures(point)
                    values["isovistArea"], values["isovistPerimeter"], values["isovistMaxRadial"] = found.T
        except Stopped:
            self.window.set_status("Stopped. Nothing was kept of this run.", "warning")
            return
        except MemoryError:
            self.window.set_status("Not enough memory for a graph of this size: make the grid spacing larger.",
                                   "error")
            return
        finally:
            self.stop_button.state(["disabled"])
            end_progress()

        self.result = {"floorIndex": settings["floorIndex"], "spacing": settings["spacing"], "points": points,
                       "values": values, "free": plan["free"], "zones": plan["zones"], "parts": parts,
                       "withIsovists": settings["withIsovists"], "eye": settings["eye"]}
        self.rows = self._zone_rows()
        self._show_rows()
        seconds = time.monotonic() - started
        message = (f"Analysed {count:,} points and {pairs:,} pairs that see each other in {seconds:,.1f} s. "
                   "Pick a measure and press Draw map.")
        if parts > 1:
            message += (f" The open space falls into {parts} parts that do not see each other; each is measured on "
                        "its own.")
        if plan["notes"]:
            message += " Note: " + "; ".join(plan["notes"]) + "."
        self.window.set_status(message, "ok")

    def _zone_rows(self) -> list[dict]:
        """ Per zone, the average and the highest value of each measure over the grid points in it. """
        points, values = self.result["points"], self.result["values"]
        taken = np.zeros(len(points), dtype=bool)
        rows = []
        for zone in self.result["zones"]:
            inside = shapely.contains_xy(zone["polygon"], points[:, 0], points[:, 1]) & ~taken
            taken |= inside
            row = {"elementId": zone["elementId"], "number": zone["number"], "name": zone["name"],
                   "points": int(inside.sum())}
            for key, *_rest in MEASURES:
                data = values.get(key)
                data = data[inside] if data is not None else np.zeros(0)
                data = data[np.isfinite(data)]
                row[key] = (float(data.mean()), float(data.max())) if len(data) else None
            rows.append(row)
        return sorted(rows, key=lambda r: (r["number"], r["name"]))

    # ---- showing ----

    def _format(self, key: str, value: float | None) -> str:
        if value is None or not math.isfinite(value):
            return ""
        _k, _label, kind, digits = next(m for m in MEASURES if m[0] == key)
        return f"{to_unit(value, kind, self._unit()):.{digits}f}"

    def _show_rows(self) -> None:
        self.tree.delete(*self.tree.get_children())
        for index, row in enumerate(self.rows):
            cells = []
            for key in ("connectivity", "integration", "meanDepth", "clustering", "isovistArea"):
                pair = row.get(key)
                cells.append("" if pair is None else f"{self._format(key, pair[0])} / {self._format(key, pair[1])}")
            self.tree.insert("", "end", iid=str(index), values=(row["number"], row["name"], row["points"], *cells))
        unit = self._unit()
        self.summary.configure(text=f"Per zone: the average and the highest value over its grid points "
                                    f"(isovist area in {unit_suffix('A', unit)})." if self.rows else "Nothing to list.")

    # ---- export ----

    def export(self) -> None:
        if not self.rows:
            self.window.set_status("Press Analyse first; there is nothing to export yet.", "warning")
            return
        stamp = time.strftime("%Y-%m-%d %H%M")
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the visibility measures per zone",
                                            initialfile=f"Visibility graph analysis {stamp}.xlsx",
                                            defaultextension=".xlsx", filetypes=FILE_TYPES)
        if not path:
            return
        unit = self._unit()
        story = self.story_names.get(self.result["floorIndex"], str(self.result["floorIndex"]))
        keys = [m for m in MEASURES if self.result["withIsovists"] or m[0] not in ISOVIST_KEYS]
        headers = ["Story", "Zone number", "Zone name", "Grid points"]
        for _key, label, kind, _digits in keys:
            suffix = unit_suffix(kind, unit)
            suffix = f" ({suffix})" if suffix else ""
            headers += [f"{label} average{suffix}", f"{label} highest{suffix}"]
        headers.append("Zone GUID")
        rows = []
        for r in self.rows:
            line = [story, r["number"], r["name"], r["points"]]
            for key, _label, kind, digits in keys:
                pair = r.get(key)
                line += ["", ""] if pair is None else [round(to_unit(v, kind, unit), max(digits, 3)) for v in pair]
            line.append(r["elementId"]["guid"])
            rows.append(line)
        try:
            write_table(path, headers, rows, "Visibility per zone")
        except OSError as e:
            self.window.set_status(f"Cannot write {path}: {e}", "error")
            return
        self.window.set_status(f"Exported {len(rows)} zone(s) to {path}.", "ok")

    # ---- drawing ----

    def _layer_index(self, name: str) -> int | None:
        if name in self.layers:
            return self.layers[name]
        answer = run_tapir("CreateLayers", {"layerDataArray": [{"name": name}]}).get("attributeIds", [])
        if answer and isinstance(answer[0], dict) and "error" in answer[0]:
            raise ArchicadError(f"Cannot create the layer {name}: {answer[0]['error'].get('message', '')}")
        self._load_layers()
        return self.layers.get(name)

    def _on_layer(self, floor: int, layer_index: int) -> list[dict]:
        found = []
        for kind in ("Hatch", "Text", "PolyLine"):
            for detail in self._on_story(kind, floor, ["layerIndex"]):
                if int(detail.get("layerIndex", -1)) == layer_index:
                    found.append({"elementId": detail["elementId"], "type": kind})
        return found

    def _ask_and_clear(self, floor: int, what: str) -> int | None:
        """ Asks before drawing, deletes what the last run drew on the layer of the story, and returns the
        layer's index; None when the user cancelled or the layer cannot be made. """
        name = self.layer.get().strip()
        if not name:
            self.window.set_status("Give the layer to draw on.", "warning")
            return None
        story = self.story_names.get(floor, str(floor))
        old = self._on_layer(floor, self.layers[name]) if name in self.layers else []
        message = f"Draw {what} on the layer {name} of {story}?"
        if name not in self.layers:
            message += f"\n\nThe layer {name} is created."
        if old:
            message += (f"\n\nFirst the {len(old)} fill(s), text(s) and polyline(s) already on that layer of that "
                        "story are deleted.")
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message):
            return None
        layer_index = self._layer_index(name)
        if layer_index is None:
            self.window.set_status(f"The layer {name} cannot be found or created.", "error")
            return None
        errors = []
        for chunk in batched([{"elementId": o["elementId"]} for o in old]):
            errors += item_errors(run_tapir("DeleteElements", {"elements": chunk}).get("executionResults", []))
        for error in errors[:5]:
            print(f"Not deleted: {error}")
        self.not_deleted = f" {len(errors)} old element(s) could not be deleted: {errors[0]}." if errors else ""
        return layer_index

    @staticmethod
    def _hatch(polygon: Polygon, color, floor: int, layer_index: int) -> dict:
        def ring(coords):
            return [{"x": x, "y": y} for x, y in drawable_ring(list(coords)[:-1])]

        rgb = {"red": color[0], "green": color[1], "blue": color[2]}
        hatch = {"coordinates": ring(polygon.exterior.coords), "floorInd": floor, "layerIndex": layer_index,
                 "contourPenIndex": 0, "foregroundColor": rgb, "backgroundColor": rgb}
        holes = [{"polygonOutline": h} for h in (ring(i.coords) for i in polygon.interiors) if len(h) > 2]
        if holes:
            hatch["holes"] = holes
        return hatch

    def _create(self, command: str, key: str, items: list[dict]) -> tuple[int, list[str]]:
        made, errors = 0, []
        for chunk in batched(items, 500):
            answer = run_tapir(command, {key: chunk}).get("elements", [])
            made += sum(1 for item in answer if isinstance(item, dict) and "elementId" in item)
            errors += item_errors(answer)
        return made, errors

    def draw_map(self) -> None:
        if not self.result:
            self.window.set_status("Press Analyse first.", "warning")
            return
        key = self._measure_key()
        values = self.result["values"].get(key)
        if values is None:
            self.window.set_status(f"{MEASURE_LABELS[key]} was not measured: tick the isovist option and press "
                                   "Analyse again.", "warning")
            return
        bands = parse_number(self.bands.get())
        if bands is None or bands != int(bands) or not 2 <= bands <= 30:
            self.window.set_status("The number of colour bands must be a whole number from 2 to 30.", "warning")
            return
        bands = int(bands)
        self.save_settings()
        floor, spacing = self.result["floorIndex"], self.result["spacing"]
        points, free = self.result["points"], self.result["free"]
        unit = self._unit()
        _k, label, kind, digits = next(m for m in MEASURES if m[0] == key)

        finite = np.isfinite(values)
        low = float(values[finite].min()) if finite.any() else 0.0
        high = float(values[finite].max()) if finite.any() else 0.0
        width = (high - low) / bands
        band = np.full(len(points), NO_VALUE_BAND)
        if key == "integration":
            # a point that sees every point it can reach has mean depth 1: its integration is not defined (depthmapX
            # leaves it at -1), but it lies above every value that is
            values_all = self.result["values"]
            band[(values_all["reached"] > 2) & (values_all["meanDepth"] <= 1.0 + EPSILON)] = SEES_ALL_BAND
        if finite.any():
            band[finite] = np.minimum(bands - 1, ((values[finite] - low) / width).astype(int)) if width > 0 else 0
        used = sorted(set(band.tolist()))
        special = {NO_VALUE_BAND: NO_VALUE_COLOR, SEES_ALL_BAND: SEES_ALL_COLOR}
        colors = {b: special.get(b) or ramp_color((b + 0.5) / bands if width > 0 else 0.5) for b in used}

        half = spacing / 2.0
        cells = [box(x - half, y - half, x + half, y + half) for x, y in points]
        hatches = []
        for b in used:
            members = [cells[i] for i in np.nonzero(band == b)[0]]
            if self.merge.get():
                shapes = polygons_of(unary_union(members).intersection(free))
            else:
                shapes = [p for c in members for p in polygons_of(c.intersection(free))]
            drawn = [self._hatch(p, colors[b], floor, 0) for p in shapes if p.area > EPSILON]
            hatches += [h for h in drawn if len(h["coordinates"]) > 2]

        # the legend, right of the plan, sized for the drawing scale of the floor plan
        try:
            scale = float(run_tapir("GetCurrentWindowDrawingScale").get("scale") or 100.0)
        except ArchicadError:
            scale = 100.0
        text_height = LEGEND_TEXT_MM * scale / 1000.0
        step = text_height * 2.0
        swatch = text_height * 1.6
        _x0, _y0, x1, y1 = free.bounds
        x = x1 + text_height * 4
        y = y1
        texts = [{"text": label + (f" ({unit_suffix(kind, unit)})" if unit_suffix(kind, unit) else ""),
                  "x": x, "y": y}]
        texts.append({"text": f"Grid {to_unit(spacing, 'L', unit):g} {unit}, eye height "
                              f"{to_unit(self.result['eye'], 'L', unit):.2f} {unit}", "x": x, "y": y - step})
        y -= 2.5 * step
        if SEES_ALL_BAND in used:
            hatches.append(self._hatch(box(x, y - swatch * 0.2, x + swatch, y + swatch * 0.8), SEES_ALL_COLOR,
                                       floor, 0))
            texts.append({"text": "sees every point it can reach: above the highest (not defined)",
                          "x": x + swatch + text_height, "y": y})
            y -= step
        for b in sorted(used, reverse=True):
            if b < 0:
                continue
            hatches.append(self._hatch(box(x, y - swatch * 0.2, x + swatch, y + swatch * 0.8), colors[b], floor, 0))
            if width > 0:
                text = (f"{to_unit(low + b * width, kind, unit):.{digits}f} - "
                        f"{to_unit(low + (b + 1) * width, kind, unit):.{digits}f}")
            else:
                text = f"{to_unit(low, kind, unit):.{digits}f} (the same everywhere)"
            texts.append({"text": text, "x": x + swatch + text_height, "y": y})
            y -= step
        if NO_VALUE_BAND in used:
            hatches.append(self._hatch(box(x, y - swatch * 0.2, x + swatch, y + swatch * 0.8), NO_VALUE_COLOR,
                                       floor, 0))
            texts.append({"text": "no value (sees too few points)", "x": x + swatch + text_height, "y": y})

        layer_index = self._ask_and_clear(floor, f"{len(hatches):,} fill(s) of {label} with a legend")
        if layer_index is None:
            return
        for hatch in hatches:
            hatch["layerIndex"] = layer_index
        text_data = [{"coordinate": {"x": t["x"], "y": t["y"], "z": 0.0}, "text": t["text"], "floorIndex": floor,
                      "layerIndex": layer_index, "height": LEGEND_TEXT_MM} for t in texts]
        with self.window.busy(f"Drawing {len(hatches):,} fill(s)..."):
            made, errors = self._create("CreateHatches", "hatchesData", hatches)
            made_texts, text_errors = self._create("CreateTexts", "textsData", text_data)
        errors += text_errors
        for error in errors[:10]:
            print(f"Not drawn: {error}")
        if errors:
            self.window.set_status(f"Drew {made:,} of {len(hatches):,} fill(s) and {made_texts} text(s); "
                                   f"{len(errors)} failed, the first: {errors[0]}. The floor plan must be the "
                                   "current window.", "warning")
        else:
            self.window.set_status(f"Drew {made:,} fill(s) of {label} and the legend on the layer "
                                   f"{self.layer.get().strip()}.{self.not_deleted}",
                                   "warning" if self.not_deleted else "ok")

    def draw_isovist(self) -> None:
        if not self.result:
            self.window.set_status("Press Analyse first.", "warning")
            return
        selected = run_tapir("GetSelectedElements").get("elements", [])
        details = get_details_of_elements(selected, ["type", "floorIndex", "details"])
        point = None
        for detail in details:
            d = detail.get("details") or {}
            if detail.get("type") == "Hotspot" and "position" in d:
                point = _xy(d["position"])
            elif detail.get("type") in ("Object", "Lamp") and "origin" in d:
                point = _xy(d["origin"])
            if point is not None:
                break
        if point is None:
            self.window.set_status("Place a Hotspot (or an object) where the viewer stands, select it and press "
                                   "Draw isovist.", "warning")
            return
        free = self.result["free"]
        if not shapely.contains_xy(free, *point):
            self.window.set_status("The selected point is not in the open space of the analysis (it is in a wall, "
                                   "an obstacle or outside the zones).", "warning")
            return
        isovists = Isovists(free)
        ring = isovists.polygon(point)
        if ring is None:
            self.window.set_status("No isovist could be found for the selected point.", "warning")
            return
        area, perimeter, farthest = isovists.measures(point)
        unit = self._unit()
        floor = self.result["floorIndex"]
        layer_index = self._ask_and_clear(floor, "the isovist of the selected point")
        if layer_index is None:
            return
        coordinates = [{"x": x, "y": y} for x, y in drawable_ring(ring)]
        coordinates.append(dict(coordinates[0]))
        text = (f"Isovist: area {to_unit(area, 'A', unit):.2f} {unit_suffix('A', unit)}, perimeter "
                f"{to_unit(perimeter, 'L', unit):.2f} {unit}, farthest view {to_unit(farthest, 'L', unit):.2f} {unit}")
        with self.window.busy("Drawing the isovist..."):
            made, errors = self._create("CreatePolylines", "polylinesData", [
                {"coordinates": coordinates, "floorInd": floor, "layerIndex": layer_index}])
            made_text, text_errors = self._create("CreateTexts", "textsData", [
                {"coordinate": {"x": point[0], "y": point[1], "z": 0.0}, "text": text, "floorIndex": floor,
                 "layerIndex": layer_index, "height": LEGEND_TEXT_MM}])
        errors += text_errors
        if errors:
            self.window.set_status(f"The isovist was not drawn: {errors[0]}. The floor plan must be the current "
                                   "window.", "warning")
        else:
            self.window.set_status(f"Drew the isovist. {text}.{self.not_deleted}",
                                   "warning" if self.not_deleted else "ok")

    # ---- closing ----

    def close(self) -> None:
        self.save_settings()

    def run(self) -> None:
        self.window.run(on_start=self.load, on_close=self.close)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    VisibilityGraphAnalysis().run()
