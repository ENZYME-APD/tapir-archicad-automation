# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = [
#     "jupedsim>=1.2,<2",
#     "matplotlib>=3.8,<4",
#     "numpy>=1.26,<3",
#     "shapely>=2.0,<3",
# ]
# ///

# /// tapir
# category = "quality-assurance"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "1.8.1"
# changes = "model"
# ///

"""
Evacuation Simulation

Simulates the evacuation of one story with JuPedSim, the open-source pedestrian dynamics library of
Forschungszentrum Juelich: every person walks to the nearest exit by walking route, and the script
reports how long the story takes to empty, the flow through each exit and the highest density each
part of the floor reached. It is a design-stage study, not a fire engineer's certified analysis.

How it works:
- the walkable floor is the zones of the story joined by the openings of the doors in their walls,
  minus the floor plan cut fill of the walls, columns and curtain walls (as Escape Travel Distances
  reads it);
- the exits are the doors and zones picked with "Use selection as exits", the zones whose name
  contains a given text, and, when ticked, the stairs of the story; a person leaves the story on
  reaching one;
- people are placed at random (with a seed) in each zone, by an area per person or a number of people
  per zone name or zone category, and start after a pre-movement time (one value, or a range drawn
  at random);
- each person is given the exit nearest by walking route (a visibility graph over the corners of the
  walkable floor), and JuPedSim moves everyone with the model picked: the collision-free speed model,
  the generalized centrifugal force model or the social force model;
- the density is counted on a grid every half second of the simulation, and the highest per cell is
  kept.

"Draw density" draws the highest density as coloured fills with a legend on a layer of its own, after
deleting the fills and texts already on that layer of that story, so that running it again replaces
the last drawing. Nothing else in the model is changed.

The settings and the exits are saved in Documents/Tapir/EvacuationSimulation.json.
"""

import dataclasses
import heapq
import inspect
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
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

try:
    from utilities.archicad import ArchicadError, batched, get_details_of_elements, item_errors, run_tapir, \
        select_elements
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

try:
    import jupedsim as jps
except ImportError as error:  # no wheel of JuPedSim for this computer
    jps = None
    JUPEDSIM_ERROR = str(error)
else:
    JUPEDSIM_ERROR = ""

SCRIPT_NAME = "Evacuation Simulation"
DISCLAIMER = "A design-stage study, not a fire engineer's certified analysis."
EPSILON = 1e-6
VISIBILITY_TOLERANCE = 1e-4
OPENING_OVERLAP = 0.03
EXIT_SAMPLE_STEP = 0.3
MIN_AREA = 0.05
ARC_STEP = math.radians(5)  # curved zone edges are followed in chords of this angle
SIMPLIFY = 0.005
# how far a person is placed from a wall, beyond their body, and from another person
WALL_CLEARANCE = 0.05
PERSON_GAP = 0.05
# the simulation's time step (s), how often the density is counted (s), and how often the window is updated
TIME_STEP = 0.01
DENSITY_EVERY = 0.5
# A person is out on reaching the exit, but keeps walking for a while, as people do outside a door: taken away in the
# door itself, they would leave the way free for the next ones and the door would let through about twice as many. Past
# a door they walk EXIT_WALK metres and are taken away in the EXIT_DEPTH metres after that; the floor goes on to
# EXIT_LANDING metres, so that the force models are not pushed back by its end.
EXIT_WALK = 1.0
EXIT_DEPTH = 0.5
EXIT_LANDING = 2.5
# nobody stands longer than this behind an exit they reached, in the way of the others (s)
EXIT_LONGEST = 3.0
# how often it is checked who reached an exit (s)
EXIT_EVERY = 0.1
# People shoulder to shoulder in front of a door can block each other for ever in the speed model, which real people
# solve by turning sideways: when nobody got through an exit for JAM_AFTER seconds, those within JAM_REACH metres of it
# are JAM_FACTOR as wide for JAM_TIME seconds.
JAM_AFTER = 2.0
JAM_REACH = 1.0
JAM_FACTOR = 0.75
JAM_TIME = 1.0
# the specific flow of fire engineering guides (people per metre of width per second), for the hand estimate
SPECIFIC_FLOW = 1.3
ASK_ABOVE_PEOPLE = 5000
MAX_CELLS = 200000
# the walking speed of a person still standing before their pre-movement time is over (m/s): nearly still,
# as a model may refuse a speed of 0
WAITING_SPEED = 1e-3
LEGEND_TEXT_MM = 2.5
FEET = 0.3048
SQFT = FEET * FEET

# the bands of the density map: (upper limit in people per m2, colour)
DENSITY_BANDS = [(1.0, (120, 200, 120)), (2.0, (190, 220, 90)), (3.0, (250, 210, 60)), (4.0, (245, 140, 40)),
                 (math.inf, (220, 40, 40))]

UNITS = {"m": "Metres (m)", "ft": "Feet (ft)"}
MODELS = {
    "cfsm": ("Collision-free speed model", "CollisionFreeSpeedModel", "CollisionFreeSpeedModelAgentParameters",
             "CollisionFreeSpeedModelState"),
    "gcfm": ("Generalized centrifugal force model", "GeneralizedCentrifugalForceModel",
             "GeneralizedCentrifugalForceModelAgentParameters", "GeneralizedCentrifugalForceModelState"),
    "sfm": ("Social force model", "SocialForceModel", "SocialForceModelAgentParameters", "SocialForceModelState"),
}
DEFAULT_LAYER = "Evacuation density"
DEFAULT_RULES = "Office = 10\nAssembly = 1\nCorridor = 0"


class Stopped(Exception):
    pass


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


SETTINGS_FILE = settings_folder() / "EvacuationSimulation.json"


def parse_number(text) -> float | None:
    try:
        value = float(str(text).strip().replace(",", "."))
    except ValueError:
        return None
    return value if math.isfinite(value) else None


# ---- units: everything is computed in metres, shown in the unit picked ----

def length_out(metres: float, unit: str) -> float:
    return metres / FEET if unit == "ft" else metres


def length_in(value: float, unit: str) -> float:
    return value * FEET if unit == "ft" else value


def area_in(value: float, unit: str) -> float:
    return value * SQFT if unit == "ft" else value


def density_out(per_m2: float, unit: str) -> float:
    """ People per m2 shown as people per m2 or per ft2. """
    return per_m2 * SQFT if unit == "ft" else per_m2


def density_label(unit: str) -> str:
    return "people/ft²" if unit == "ft" else "people/m²"


def fmt_seconds(seconds: float | None) -> str:
    if seconds is None:
        return ""
    seconds = round(seconds, 1)  # first, so that 119.97 s reads 2 min 00.0 s and not 1 min 60.0 s
    if seconds < 60:
        return f"{seconds:.1f} s"
    return f"{int(seconds // 60)} min {seconds % 60:04.1f} s"


def rounded(value, digits: int = 2):
    return "" if value is None else round(value, digits)


# ---- geometry (as Escape Travel Distances reads it) ----

def _xy(point: dict) -> tuple[float, float]:
    return float(point["x"]), float(point["y"])


def arc_between(a, b, angle: float) -> list[tuple[float, float]]:
    """ Points along the arc from a to b (angle in radians, counterclockwise when positive), without a and b. """
    if abs(angle) < EPSILON or math.dist(a, b) < EPSILON:
        return []
    h = 0.5 / math.tan(angle / 2.0)
    cx, cy = (a[0] + b[0]) / 2.0 - (b[1] - a[1]) * h, (a[1] + b[1]) / 2.0 + (b[0] - a[0]) * h
    dx, dy = a[0] - cx, a[1] - cy
    steps = math.ceil(abs(angle) / ARC_STEP)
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
    return shapely.Point((x0 + x1) / 2.0, (y0 + y1) / 2.0).buffer((x1 - x0) / 2.0)


def stair_outline(detail: dict):
    """ The floor plan outline of a stair, between its left and right boundary lines, or None. """
    d = detail.get("details") or {}
    left, right = (read_ring((d.get(side) or {}).get("points"), (d.get(side) or {}).get("arcs"))
                   for side in ("leftBoundary", "rightBoundary"))
    return make_polygon(left + right[::-1]) if left and right else None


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
        steps = max(1, math.ceil((last - first) / ARC_STEP))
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

    def opening(self, center: float, width: float, overlap: float = OPENING_OVERLAP) -> Polygon | None:
        """ The opening of a door in this wall: its width along the wall, across the wall's body and a little past
        both faces. """
        if width <= EPSILON or self.curved:
            return None
        low, high = center - width / 2.0, center + width / 2.0
        s_low, s_high = self.s_range[0] - overlap, self.s_range[1] + overlap
        return Polygon([self.world(low, s_low), self.world(high, s_low), self.world(high, s_high),
                        self.world(low, s_high)])

    def outside(self, center: float, width: float, side: int, near: float, far: float) -> Polygon:
        """ The strip in front of a door of this wall, as wide as the door, from near to far metres from the wall's face
        on the given side (1: the side of the s axis, -1: the other). """
        low, high = center - width / 2.0, center + width / 2.0
        face = self.s_range[1] if side > 0 else self.s_range[0]
        return Polygon([self.world(low, face + side * near), self.world(high, face + side * near),
                        self.world(high, face + side * far), self.world(low, face + side * far)])


def convex_parts(polygon: Polygon) -> list[Polygon]:
    """ The polygon as convex pieces, as JuPedSim takes no other exit areas: an L-shaped stair core, or a door of a
    rotated building whose corners are rounded in the 15th digit. """
    hull = polygon.convex_hull
    if not polygon.interiors and hull.area - polygon.area <= 1e-3 * hull.area:
        return [hull.simplify(1e-4)]
    inside = polygon.buffer(EPSILON)
    parts = [t for t in shapely.delaunay_triangles(polygon).geoms if t.area > 0.01 and inside.covers(t)]
    return parts or [polygon.representative_point().buffer(0.1, quad_segs=2).intersection(polygon).convex_hull]


def door_landing(door: dict, side: int, obstacles) -> tuple:
    """ Where the people walk on past an exit door on the given side: the floor in front of it, without the walls and
    columns there, and the part of it that ends their walk (None when the door opens onto a wall). """
    wall, center, width = door["wall"], door["center"], door["width"]
    floor = wall.outside(center, width, side, 0.0, EXIT_LANDING).difference(obstacles)
    doorstep = door["region"].buffer(EPSILON)
    parts = [p for p in polygons_of(floor) if p.area > EPSILON and p.intersects(doorstep)]
    if not parts:
        return None, None
    floor = max(parts, key=lambda p: p.area)
    face = wall.s_range[1] if side > 0 else wall.s_range[0]
    depth = max(abs(wall.local(p)[1] - face) for p in floor.exterior.coords)
    near = min(EXIT_WALK, depth / 2.0)
    end = floor.intersection(wall.outside(center, width, side, near, near + EXIT_DEPTH)).buffer(-SIMPLIFY)
    ends = [c for p in polygons_of(end) if p.area > EPSILON for c in convex_parts(p)]
    return (floor, ends) if ends else (None, None)


def zone_ends(region, stair: bool = False) -> list[Polygon]:
    """ Where the people who reached an exit zone end their walk: its inside, up to EXIT_WALK metres from its edge. On a
    stair, which people reach from all sides, it is where they step on it. """
    for inset in (SIMPLIFY, 0.0) if stair else (EXIT_WALK, EXIT_WALK / 2, EXIT_WALK / 4, SIMPLIFY, 0.0):
        smallest = 0.25 if inset > SIMPLIFY else EPSILON  # m2, not the last sliver of a narrow leg
        parts = [p for p in polygons_of(region.buffer(-inset) if inset else region) if p.area > smallest]
        if parts:
            return [c for p in parts for c in convex_parts(p)]
    return []


def reflex_vertices(free) -> list[tuple[float, float]]:
    """ The corners of the walkable floor where it turns inwards: the only places a shortest route bends. """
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


def boundary_samples(region, step: float) -> list[tuple[float, float]]:
    """ Points along the outline of a region (and its corners), every step. """
    result = []
    for polygon in polygons_of(region):
        for ring in [polygon.exterior] + list(polygon.interiors):
            points = list(ring.coords)
            for a, b in zip(points, points[1:]):
                length = math.dist(a, b)
                count = max(1, math.ceil(length / step))
                for k in range(count):
                    r = k / count
                    result.append((a[0] + (b[0] - a[0]) * r, a[1] + (b[1] - a[1]) * r))
    return result


class Router:
    """ Shortest walking routes inside the walkable floor to the nearest of a set of exits: a visibility graph over
    the inward corners of the floor and points along the outline of each exit, solved with Dijkstra. """

    def __init__(self, free, exit_regions: list, progress=None):
        self.progress = progress or (lambda text: None)
        self.check = free.buffer(VISIBILITY_TOLERANCE, join_style="mitre", mitre_limit=2.0)
        shapely.prepare(self.check)
        nodes = [(p, -1) for p in reflex_vertices(free)]
        for index, region in enumerate(exit_regions):
            reachable = region.intersection(free)
            if not reachable.is_empty:
                nodes += [(p, index) for p in boundary_samples(reachable, EXIT_SAMPLE_STEP)]
        self.nodes = np.array([p for p, _ in nodes], dtype=float).reshape(-1, 2)
        self.node_exit = np.array([e for _, e in nodes], dtype=int)
        if len(self.nodes):
            inside = shapely.covers(self.check, shapely.points(self.nodes))
            self.nodes, self.node_exit = self.nodes[inside], self.node_exit[inside]
        count = len(self.nodes)
        self.visibility = np.full((count, count), -1, dtype=np.int8)
        self.reached_exits = sorted({int(e) for e in self.node_exit if e >= 0})
        self.nearest = self._dijkstra()

    def _visible(self, origin, indices: np.ndarray) -> np.ndarray:
        ends = self.nodes[indices]
        starts = np.broadcast_to(np.asarray(origin, dtype=float), ends.shape)
        result = np.hypot(*(ends - starts).T) < EPSILON
        test = ~result
        if test.any():
            lines = shapely.linestrings(np.stack([starts[test], ends[test]], axis=1))
            result[test] = shapely.covers(self.check, lines)
        return result

    def _visible_nodes(self, u: int, indices: np.ndarray) -> np.ndarray:
        known = self.visibility[u, indices]
        result = known == 1
        unknown = known < 0
        if unknown.any():
            found = self._visible(self.nodes[u], indices[unknown])
            result[unknown] = found
            self.visibility[u, indices[unknown]] = found
            self.visibility[indices[unknown], u] = found
        return result

    def _dijkstra(self):
        count = len(self.nodes)
        dist = np.full(count, math.inf)
        pred = np.full(count, -1, dtype=int)
        reached = np.full(count, -1, dtype=int)
        done = np.zeros(count, dtype=bool)
        sources = self.node_exit >= 0
        dist[sources] = 0.0
        reached[sources] = self.node_exit[sources]
        heap = [(0.0, int(i)) for i in np.nonzero(sources)[0]]
        heapq.heapify(heap)
        settled = 0
        last_report = time.monotonic()
        while heap:
            d, u = heapq.heappop(heap)
            if done[u]:
                continue
            done[u] = True
            settled += 1
            if time.monotonic() - last_report > 0.5:
                self.progress(f"Finding the routes to the exits... {settled} / {count} corners")
                last_report = time.monotonic()
            candidates = np.nonzero(~done)[0]
            if not len(candidates):
                break
            lengths = np.hypot(*(self.nodes[candidates] - self.nodes[u]).T)
            better = d + lengths < dist[candidates] - EPSILON
            candidates, lengths = candidates[better], lengths[better]
            if not len(candidates):
                continue
            visible = self._visible_nodes(u, candidates)
            for v, length in zip(candidates[visible], lengths[visible]):
                dist[v] = d + length
                pred[v] = u
                reached[v] = reached[u]
                heapq.heappush(heap, (dist[v], int(v)))
        return dist, pred, reached

    def route(self, point):
        """ (length, exit index, route points) of the shortest route from the point to the nearest exit, or None
        when no exit is in reach. """
        dist, pred, reached = self.nearest
        candidates = np.nonzero(np.isfinite(dist))[0]
        if not len(candidates):
            return None
        estimate = dist[candidates] + np.hypot(*(self.nodes[candidates] - np.asarray(point, dtype=float)).T)
        order = np.argsort(estimate, kind="stable")
        candidates, estimate = candidates[order], estimate[order]
        for start in range(0, len(candidates), 64):
            chunk = candidates[start:start + 64]
            visible = self._visible(point, chunk)
            if visible.any():
                first = int(np.argmax(visible))
                node = int(chunk[first])
                path = [tuple(point)]
                while node >= 0:
                    p = tuple(self.nodes[node])
                    if math.dist(p, path[-1]) > 1e-4:
                        path.append(p)
                    node = int(pred[node])
                return float(estimate[start + first]), int(reached[chunk[first]]), path
        return None


# ---- occupancy ----

def parse_rules(text: str, unit: str) -> tuple[list[dict], list[str]]:
    """ The occupancy rules, one per line: "<text in the zone name or category> = <area per person>" or
    "<text> = <number> people". Returns the rules and the lines that could not be read. """
    rules, wrong = [], []
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if "=" not in line:
            wrong.append(line)
            continue
        key, value = (part.strip() for part in line.rsplit("=", 1))
        words = value.lower().split()
        number = parse_number(words[0]) if words else None
        if not key or number is None or number < 0:
            wrong.append(line)
            continue
        if len(words) > 1 and words[1].startswith(("people", "person", "persons", "p")):
            rules.append({"text": key.lower(), "label": line, "count": int(round(number))})
        else:
            rules.append({"text": key.lower(), "label": line, "areaPerPerson": area_in(number, unit)})
    return rules, wrong


def people_for_area(walkable_area: float, area_per_person: float) -> int:
    """ Not less than the area divided by the area per person, as the occupant load of the building codes: a part of a
    person counts as one, so a 9 m2 office at 10 m2 per person holds one. """
    return max(0, int(math.ceil(walkable_area / area_per_person - 1e-3)))


def people_of_zone(zone: dict, rules: list[dict], default_area: float | None, walkable_area: float) -> tuple[int, str]:
    """ How many people a zone holds, and the rule that says so. """
    haystack = f"{zone['number']}\n{zone['name']}\n{zone['category']}".lower()
    for rule in rules:
        if rule["text"] in haystack:
            if "count" in rule:
                return rule["count"], rule["label"]
            area = rule["areaPerPerson"]
            return (people_for_area(walkable_area, area) if area > EPSILON else 0), rule["label"]
    if default_area and default_area > EPSILON:
        return people_for_area(walkable_area, default_area), "Other zones"
    return 0, "Other zones (nobody)"


def place_people(region, count: int, radius: float, rng: np.random.Generator) -> list[tuple[float, float]]:
    """ Up to count random points in the region, each at least a body away from the walls and from each other. """
    if count <= 0:
        return []
    inner = region.buffer(-(radius + WALL_CLEARANCE), join_style="mitre")
    if inner.is_empty:
        return []
    shapely.prepare(inner)
    x0, y0, x1, y1 = inner.bounds
    spacing = 2 * radius + PERSON_GAP
    placed = np.empty((0, 2))
    attempts = 0
    while len(placed) < count and attempts < 60:
        attempts += 1
        batch = max(64, (count - len(placed)) * 4)
        xs, ys = rng.uniform(x0, x1, batch), rng.uniform(y0, y1, batch)
        inside = shapely.contains_xy(inner, xs, ys)
        for x, y in zip(xs[inside], ys[inside]):
            if len(placed) and np.min(np.hypot(placed[:, 0] - x, placed[:, 1] - y)) < spacing:
                continue
            placed = np.vstack([placed, (x, y)])
            if len(placed) >= count:
                break
    return [tuple(p) for p in placed]


# ---- JuPedSim ----

def available_models() -> dict[str, str]:
    if jps is None:
        return {}
    return {key: label for key, (label, model, params, _state) in MODELS.items()
            if hasattr(jps, model) and hasattr(jps, params)}


def parameter_fields(cls) -> dict:
    """ The fields of an agent parameters class with their defaults. """
    if dataclasses.is_dataclass(cls):
        return {f.name: (f.default if f.default is not dataclasses.MISSING else None) for f in dataclasses.fields(cls)}
    return {name: (p.default if p.default is not inspect.Parameter.empty else None)
            for name, p in inspect.signature(cls).parameters.items()}


def speed_field(fields: dict) -> str:
    return "desired_speed" if "desired_speed" in fields else "v0"


def model_defaults(key: str) -> tuple[float | None, float | None]:
    """ The walking speed and body radius the JuPedSim model uses by default. """
    if jps is None or key not in available_models():
        return None, None
    fields = parameter_fields(getattr(jps, MODELS[key][2]))
    speed = fields.get(speed_field(fields))
    radius = fields.get("radius")
    return (float(speed) if isinstance(speed, (int, float)) else None,
            float(radius) if isinstance(radius, (int, float)) else None)


class Simulation:
    """ One connected part of the walkable floor with its people, simulated with JuPedSim. """

    def __init__(self, geometry, people: list[dict], exit_parts: dict[tuple, dict], settings: dict):
        label, model_name, params_name, state_name = MODELS[settings["model"]]
        self.params_cls = getattr(jps, params_name)
        self.fields = parameter_fields(self.params_cls)
        self.speed_key = speed_field(self.fields)
        state_cls = getattr(jps, state_name, None)
        # people wait where they stand until their pre-movement time is over; without a way to change an agent's
        # speed (an older JuPedSim) they are added to the simulation only then
        speed_property = getattr(state_cls, self.speed_key, None) if state_cls is not None else None
        self.wait_in_place = isinstance(speed_property, property) and speed_property.fset is not None
        self.settings = settings
        self.sim = jps.Simulation(model=getattr(jps, model_name)(), geometry=geometry, dt=TIME_STEP)
        self.journeys = {}
        for target, exit_part in exit_parts.items():
            for part_index, part in enumerate(exit_part["ends"]):
                stage = self.sim.add_exit_stage(part)
                journey = self.sim.add_journey(jps.JourneyDescription([stage]))
                self.journeys[(target, part_index)] = (journey, stage)
            shapely.prepare(exit_part["reached"])
        self.exit_parts = exit_parts
        self.people = people
        self.agent_person: dict[int, dict] = {}
        self.pending = []  # people not in the simulation yet (without wait_in_place)
        self.waiting = []  # (start time, agent id) of people standing still
        self.not_added = 0
        self.last_out = dict.fromkeys(exit_parts, 0.0)  # when the last person reached each exit, or a jam was solved
        self.leaving: dict[int, float] = {}  # when the people who reached an exit and still walk there did so
        self.squeezed = []  # (until, agent id, body radius) of people who turned sideways
        for person in sorted(people, key=lambda p: p["start"]):
            if person["start"] > 0 and not self.wait_in_place:
                self.pending.append(person)
            elif not self._add(person, waiting=person["start"] > 0):
                self.not_added += 1
        self.waiting.sort()

    def _parameters(self, person: dict, speed: float):
        target = person["path"][1] if len(person["path"]) > 1 else person["path"][0]
        dx, dy = target[0] - person["position"][0], target[1] - person["position"][1]
        length = math.hypot(dx, dy)
        direction = (dx / length, dy / length) if length > EPSILON else (1.0, 0.0)
        parts = self.exit_parts[person["target"]]["ends"]
        end = shapely.Point(person["path"][-1])
        part_index = min(range(len(parts)), key=lambda i: parts[i].distance(end))
        journey, stage = self.journeys[(person["target"], part_index)]
        kwargs = {"position": tuple(person["position"]), "journey_id": journey, "stage_id": stage,
                  self.speed_key: speed}
        if self.settings["radius"] is not None and "radius" in self.fields:
            kwargs["radius"] = self.settings["radius"]
        for key in ("orientation", "e0"):
            if key in self.fields:
                kwargs[key] = direction
        return self.params_cls(**{k: v for k, v in kwargs.items() if k in self.fields})

    def _speed(self) -> float:
        if self.settings["speed"] is not None:
            return self.settings["speed"]
        default = self.fields.get(self.speed_key)
        return float(default) if isinstance(default, (int, float)) else 1.2

    def _add(self, person: dict, waiting: bool = False) -> bool:
        try:
            agent = self.sim.add_agent(self._parameters(person, WAITING_SPEED if waiting else self._speed()))
        except Exception as e:  # noqa: BLE001 - JuPedSim refuses a position it cannot use
            person["note"] = f"not placed by JuPedSim: {e}"
            return False
        self.agent_person[int(agent)] = person
        if waiting:
            self.waiting.append((person["start"], int(agent)))
        return True

    def step(self, until: float) -> list[tuple[dict, float]]:
        """ Runs the simulation to the time until; returns the people who reached their exit, with their time. """
        left = []
        has_removed = hasattr(self.sim, "removed_agents")
        check_every = max(1, round(EXIT_EVERY / TIME_STEP))
        while self.sim.elapsed_time() < until - TIME_STEP / 2 and not self.done:
            now = self.sim.elapsed_time()
            while self.waiting and self.waiting[0][0] <= now:
                _start, agent = self.waiting.pop(0)
                try:
                    setattr(self.sim.agent(agent).model, self.speed_key, self._speed())
                except Exception:  # noqa: BLE001 - the agent left already
                    pass
            while self.pending and self.pending[0]["start"] <= now:
                if not self._add(self.pending.pop(0)):
                    self.not_added += 1
            before = None if has_removed else {a.id for a in self.sim.agents()}
            self.sim.iterate()
            now = self.sim.elapsed_time()
            gone = self.sim.removed_agents() if has_removed else before - {a.id for a in self.sim.agents()}
            for agent in gone:
                self.leaving.pop(int(agent), None)
                person = self.agent_person.pop(int(agent), None)
                if person is not None:
                    left.append((person, now))
            if self.sim.iteration_count() % check_every == 0:
                left += [(person, now) for person in self._reached(now)]
        return left

    def _solve_jams(self, now: float, waited_for: list[tuple]) -> None:
        """ Lets the people in and in front of an exit nobody gets through turn sideways for a moment (waited_for: the
        exits some people have not reached yet). """
        still = []
        for until, agent, radius in self.squeezed:
            if now < until:
                still.append((until, agent, radius))
                continue
            try:
                self.sim.agent(agent).model.radius = radius
            except Exception:  # noqa: BLE001 - the agent left already
                pass
        self.squeezed = still
        for target in waited_for:
            if now - self.last_out[target] < JAM_AFTER:
                continue
            self.last_out[target] = now + JAM_TIME
            region = self.exit_parts[target]["reached"]
            already = {agent for _, agent, _ in self.squeezed}
            for agent in list(self.sim.agents()):
                if int(agent.id) not in already and hasattr(agent.model, "radius") \
                        and region.dwithin(shapely.Point(agent.position), JAM_REACH):
                    self.squeezed.append((now + JAM_TIME, int(agent.id), agent.model.radius))
                    agent.model.radius = agent.model.radius * JAM_FACTOR

    def _reached(self, now: float) -> list[dict]:
        """ The people who reached their exit since the last time; they walk on, but no longer count as inside. """
        inside: dict[tuple, list] = {}
        for agent in self.sim.agents():
            person = self.agent_person.get(int(agent.id))
            if person is not None:
                inside.setdefault(person["target"], []).append((int(agent.id), tuple(agent.position)))
        result = []
        for target, agents in inside.items():
            points = np.array([position for _, position in agents], dtype=float)
            reached = shapely.contains_xy(self.exit_parts[target]["reached"], points[:, 0], points[:, 1])
            for (agent, _), there in zip(agents, reached):
                if there:
                    result.append(self.agent_person.pop(agent))
                    self.leaving[agent] = now
            if reached.any():
                self.last_out[target] = now
        for agent in [a for a, since in self.leaving.items() if now - since > EXIT_LONGEST]:
            del self.leaving[agent]
            self.sim.mark_agent_for_removal(agent)
        self._solve_jams(now, list(inside))
        return result

    def positions(self) -> np.ndarray:
        """ Where the people are who have not reached their exit yet. """
        points = [tuple(a.position) for a in self.sim.agents() if int(a.id) in self.agent_person]
        return np.array(points, dtype=float).reshape(-1, 2)

    @property
    def done(self) -> bool:
        return not self.agent_person and not self.pending


class DensityGrid:
    """ The highest density each cell of a grid over the walkable floor reached. """

    def __init__(self, free, size: float):
        x0, y0, x1, y1 = free.bounds
        # at most MAX_CELLS cells: a very fine grid over a large floor is coarsened
        size = max(size, math.sqrt(max((x1 - x0) * (y1 - y0), EPSILON) / MAX_CELLS))
        self.size = size
        self.x0, self.y0 = x0, y0
        self.columns = max(1, math.ceil((x1 - x0) / size))
        self.rows = max(1, math.ceil((y1 - y0) / size))
        xs = x0 + np.arange(self.columns) * size
        ys = y0 + np.arange(self.rows) * size
        gx, gy = np.meshgrid(xs, ys)
        cells = shapely.box(gx.ravel(), gy.ravel(), gx.ravel() + size, gy.ravel() + size)
        self.cells = shapely.intersection(cells, free)
        areas = shapely.area(self.cells)
        # a cell only partly on the floor counts at least half a cell, so a sliver does not read as a crowd
        self.areas = np.maximum(areas, 0.5 * size * size)
        self.on_floor = areas > 0.05 * size * size
        self.highest = np.zeros(self.rows * self.columns)

    def count(self, positions: np.ndarray) -> None:
        if not len(positions):
            return
        column = np.clip(((positions[:, 0] - self.x0) / self.size).astype(int), 0, self.columns - 1)
        row = np.clip(((positions[:, 1] - self.y0) / self.size).astype(int), 0, self.rows - 1)
        counts = np.zeros(self.rows * self.columns)
        np.add.at(counts, row * self.columns + column, 1)
        density = np.where(self.on_floor, counts / self.areas, 0.0)
        np.maximum(self.highest, density, out=self.highest)

    def bands(self) -> list[tuple[int, object]]:
        """ (band index, polygon) of the cells in each band of DENSITY_BANDS. """
        result = []
        low = 0.0
        for index, (high, _color) in enumerate(DENSITY_BANDS):
            chosen = (self.highest > max(low, EPSILON)) & (self.highest <= high)
            if chosen.any():
                shape = unary_union(list(self.cells[chosen]))
                if not shape.is_empty:
                    result.append((index, shape))
            low = high
        return result


class EvacuationSimulation:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Simulates every person of one story walking out with JuPedSim: how long the story takes to empty, "
            "the flow through each exit and where crowds form. Pick the exits, set the people, press Simulate. "
            + DISCLAIMER,
            min_width=1040, min_height=820)
        self.stories: dict[str, int] = {}
        self.story_names: dict[int, str] = {}
        self.layers: dict[str, int] = {}
        self.exits: list[dict] = []
        self.result: dict | None = None
        self.models = available_models()
        self._build_body()
        self.window.add_button("Export...", self.export)
        self.window.add_button("Draw density", self.draw)
        self.window.add_button("Simulate", self.simulate, primary=True)

    # ---- window ----

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(4, weight=1)

        where = ttk.LabelFrame(body, text="Story and exits", padding=(10, 6))
        where.grid(row=0, column=0, sticky="ew")
        where.columnconfigure(5, weight=1)
        ttk.Label(where, text="Story:").grid(row=0, column=0, sticky="w")
        self.story = tk.StringVar()
        self.story_box = ttk.Combobox(where, textvariable=self.story, state="readonly", width=30)
        self.story_box.grid(row=0, column=1, sticky="w", padx=(6, 0))
        ttk.Button(where, text="Use selection as exits", command=self.window.guarded(self.take_exits)).grid(
            row=0, column=2, sticky="w", padx=(16, 0))
        ttk.Button(where, text="Show exits", command=self.window.guarded(self.show_exits)).grid(
            row=0, column=3, sticky="w", padx=(6, 0))
        self.exit_summary = ttk.Label(where, text="No exits picked.", style="Muted.TLabel")
        self.exit_summary.grid(row=0, column=4, columnspan=2, sticky="w", padx=(10, 0))
        ttk.Label(where, text="Also exits: zones whose name contains").grid(row=1, column=0, columnspan=2, sticky="w",
                                                                            pady=(6, 0))
        self.exit_zone_text = tk.StringVar()
        ttk.Entry(where, textvariable=self.exit_zone_text, width=24).grid(row=1, column=2, sticky="w", padx=(16, 0),
                                                                          pady=(6, 0))
        self.stairs_are_exits = tk.BooleanVar(value=True)
        ttk.Checkbutton(where, text="Stairs of the story", variable=self.stairs_are_exits).grid(
            row=1, column=3, columnspan=2, sticky="w", padx=(6, 0), pady=(6, 0))

        people = ttk.LabelFrame(body, text="People", padding=(10, 6))
        people.grid(row=1, column=0, sticky="ew", pady=(8, 0))
        people.columnconfigure(1, weight=1)
        ttk.Label(people, text="By zone name or category, one per line:\n<text> = <area per person>\n"
                               "or <text> = <number> people\n(first match wins; 0 = nobody)",
                  justify="left").grid(row=0, column=0, rowspan=3, sticky="nw")
        self.rules = tk.Text(people, height=4, width=36, wrap="none")
        self.rules.grid(row=0, column=1, rowspan=3, sticky="nsew", padx=(8, 0))
        self.rules.insert("1.0", DEFAULT_RULES)
        options = ttk.Frame(people)
        options.grid(row=0, column=2, rowspan=3, sticky="nw", padx=(16, 0))
        ttk.Label(options, text="Units:").grid(row=0, column=0, sticky="w")
        self.unit = tk.StringVar(value=UNITS["m"])
        unit_box = ttk.Combobox(options, textvariable=self.unit, values=list(UNITS.values()), state="readonly",
                                width=14)
        unit_box.grid(row=0, column=1, columnspan=3, sticky="w", padx=(6, 0))
        unit_box.bind("<<ComboboxSelected>>", lambda _e: self._unit_changed())
        self.current_unit = "m"
        ttk.Label(options, text="Other zones, area per person:").grid(row=1, column=0, sticky="w", pady=(4, 0))
        self.default_area = tk.StringVar(value="10")
        ttk.Entry(options, textvariable=self.default_area, width=7).grid(row=1, column=1, sticky="w", padx=(6, 0),
                                                                         pady=(4, 0))
        self.area_unit = ttk.Label(options, text="m²")
        self.area_unit.grid(row=1, column=2, sticky="w", padx=(4, 0), pady=(4, 0))
        ttk.Label(options, text="Pre-movement time from:").grid(row=2, column=0, sticky="w", pady=(4, 0))
        self.pre_from = tk.StringVar(value="0")
        ttk.Entry(options, textvariable=self.pre_from, width=7).grid(row=2, column=1, sticky="w", padx=(6, 0),
                                                                     pady=(4, 0))
        ttk.Label(options, text="to:").grid(row=2, column=2, sticky="w", padx=(4, 0), pady=(4, 0))
        self.pre_to = tk.StringVar(value="0")
        ttk.Entry(options, textvariable=self.pre_to, width=7).grid(row=2, column=3, sticky="w", padx=(4, 0),
                                                                   pady=(4, 0))
        ttk.Label(options, text="s").grid(row=2, column=4, sticky="w", padx=(4, 0), pady=(4, 0))
        ttk.Label(options, text="Random seed:").grid(row=3, column=0, sticky="w", pady=(4, 0))
        self.seed = tk.StringVar(value="1")
        ttk.Entry(options, textvariable=self.seed, width=7).grid(row=3, column=1, sticky="w", padx=(6, 0), pady=(4, 0))

        model = ttk.LabelFrame(body, text="Simulation", padding=(10, 6))
        model.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        ttk.Label(model, text="Model:").grid(row=0, column=0, sticky="w")
        self.model = tk.StringVar(value=self.models.get("cfsm", ""))
        model_box = ttk.Combobox(model, textvariable=self.model, values=list(self.models.values()), state="readonly",
                                 width=34)
        model_box.grid(row=0, column=1, sticky="w", padx=(6, 0))
        model_box.bind("<<ComboboxSelected>>", lambda _e: self._show_model_defaults())
        ttk.Label(model, text="Walking speed:").grid(row=0, column=2, sticky="w", padx=(16, 0))
        self.speed = tk.StringVar()
        ttk.Entry(model, textvariable=self.speed, width=7).grid(row=0, column=3, sticky="w", padx=(6, 0))
        self.speed_unit = ttk.Label(model, text="m/s")
        self.speed_unit.grid(row=0, column=4, sticky="w", padx=(4, 0))
        ttk.Label(model, text="Body radius:").grid(row=0, column=5, sticky="w", padx=(16, 0))
        self.radius = tk.StringVar()
        ttk.Entry(model, textvariable=self.radius, width=7).grid(row=0, column=6, sticky="w", padx=(6, 0))
        self.radius_unit = ttk.Label(model, text="m")
        self.radius_unit.grid(row=0, column=7, sticky="w", padx=(4, 0))
        ttk.Label(model, text="Time limit:").grid(row=1, column=0, sticky="w", pady=(4, 0))
        self.time_limit = tk.StringVar(value="1800")
        ttk.Entry(model, textvariable=self.time_limit, width=7).grid(row=1, column=1, sticky="w", padx=(6, 0),
                                                                     pady=(4, 0))
        ttk.Label(model, text="Density grid:").grid(row=1, column=2, sticky="w", padx=(16, 0), pady=(4, 0))
        self.cell = tk.StringVar(value="1")
        ttk.Entry(model, textvariable=self.cell, width=7).grid(row=1, column=3, sticky="w", padx=(6, 0), pady=(4, 0))
        self.cell_unit = ttk.Label(model, text="m")
        self.cell_unit.grid(row=1, column=4, sticky="w", padx=(4, 0), pady=(4, 0))
        self.model_note = ttk.Label(model, text="", style="Muted.TLabel")
        self.model_note.grid(row=2, column=0, columnspan=8, sticky="w", pady=(4, 0))

        output = ttk.LabelFrame(body, text="Drawing and images", padding=(10, 6))
        output.grid(row=3, column=0, sticky="ew", pady=(8, 0))
        output.columnconfigure(7, weight=1)
        ttk.Label(output, text="Layer:").grid(row=0, column=0, sticky="w")
        self.layer = tk.StringVar(value=DEFAULT_LAYER)
        self.layer_box = ttk.Combobox(output, textvariable=self.layer, width=28)
        self.layer_box.grid(row=0, column=1, sticky="w", padx=(6, 0))
        self.images = tk.BooleanVar(value=False)
        ttk.Checkbutton(output, text="Save a PNG image every", variable=self.images).grid(
            row=0, column=2, sticky="w", padx=(16, 0))
        self.image_every = tk.StringVar(value="5")
        ttk.Entry(output, textvariable=self.image_every, width=5).grid(row=0, column=3, sticky="w", padx=(4, 0))
        ttk.Label(output, text="s in").grid(row=0, column=4, sticky="w", padx=(4, 0))
        self.image_folder = tk.StringVar()
        ttk.Entry(output, textvariable=self.image_folder, width=30).grid(row=0, column=5, sticky="ew", padx=(4, 0))
        ttk.Button(output, text="Browse...", command=self.window.guarded(self.pick_folder)).grid(
            row=0, column=6, sticky="w", padx=(4, 0))
        ttk.Label(output, text="Draw density replaces the fills and texts on that layer of that story; a layer that "
                               "does not exist is created. The images go into a new folder inside the one picked.",
                  style="Muted.TLabel").grid(row=1, column=0, columnspan=8, sticky="w")

        results = ttk.Frame(body, padding=(0, 8, 0, 0))
        results.grid(row=4, column=0, sticky="nsew")
        results.columnconfigure(0, weight=1)
        results.rowconfigure(1, weight=1)
        self.summary = ttk.Label(results, text="Pick the exits and press Simulate.", justify="left")
        self.summary.grid(row=0, column=0, sticky="w", pady=(0, 4))
        self.tree = make_tree(results, [("exit", "Exit", 160, "w"), ("people", "People", 70, "e"),
                                        ("first", "First out", 90, "e"), ("last", "Last out", 100, "e"),
                                        ("flow", "Flow (people/s)", 110, "e"), ("width", "Width", 80, "e"),
                                        ("specific", "Per width", 110, "e"),
                                        ("estimate", "Hand estimate N/(1.3 w)", 160, "e")], height=7)
        self.tree.container.grid(row=1, column=0, sticky="nsew")
        self._show_model_defaults()

    def _unit(self) -> str:
        return next((key for key, label in UNITS.items() if label == self.unit.get()), "m")

    def _unit_changed(self) -> None:
        new = self._unit()
        if new == self.current_unit:
            return
        old = self.current_unit
        for var, area in ((self.default_area, True), (self.speed, False), (self.radius, False), (self.cell, False)):
            value = parse_number(var.get())
            if value is not None:
                if area:
                    converted = area_in(value, old) / (SQFT if new == "ft" else 1.0)
                else:
                    converted = length_out(length_in(value, old), new)
                var.set(f"{converted:.4g}")
        self.current_unit = new
        self._show_units()
        if self.result:
            self._show_result()

    def _show_units(self) -> None:
        unit = self._unit()
        self.area_unit.configure(text="ft²" if unit == "ft" else "m²")
        self.speed_unit.configure(text=f"{unit}/s")
        self.radius_unit.configure(text=unit)
        self.cell_unit.configure(text=unit)

    def _model_key(self) -> str | None:
        return next((key for key, label in self.models.items() if label == self.model.get()), None)

    def _show_model_defaults(self) -> None:
        if jps is None:
            self.model_note.configure(text=f"JuPedSim cannot be loaded on this computer ({JUPEDSIM_ERROR}). See the "
                                           "README for the platforms it runs on.")
            return
        speed, radius = model_defaults(self._model_key() or "")
        unit = self._unit()
        parts = []
        if speed is not None:
            parts.append(f"walking speed {length_out(speed, unit):.2f} {unit}/s")
        if radius is not None:
            parts.append(f"body radius {length_out(radius, unit):.2f} {unit}")
        text = "Empty fields use the model's defaults" + (f": {', '.join(parts)}." if parts else ".")
        if radius is None:
            text += " This model sets the body size itself; the body radius only spaces the people at the start."
        if self._model_key() == "sfm":
            text += "\nGive 0.25 m as body radius: with 0.30 m a person who is alone gets stuck in front of a 1 m door."
        elif self._model_key() == "gcfm":
            text += "\nIts queues at a door are several times slower than the hand estimate."
        self.model_note.configure(text=text + f" JuPedSim {getattr(jps, '__version__', '')}.")

    def pick_folder(self) -> None:
        folder = filedialog.askdirectory(parent=self.window.root, title="The folder for the images")
        if folder:
            self.image_folder.set(folder)
            self.images.set(True)

    # ---- settings ----

    def _settings_data(self) -> dict:
        return {
            "exits": self.exits, "exitZoneText": self.exit_zone_text.get(), "stairsAreExits": self.stairs_are_exits.get(),
            "rules": self.rules.get("1.0", "end").rstrip("\n"), "unit": self._unit(),
            "defaultArea": self.default_area.get(), "preFrom": self.pre_from.get(), "preTo": self.pre_to.get(),
            "seed": self.seed.get(), "model": self._model_key(), "speed": self.speed.get(), "radius": self.radius.get(),
            "timeLimit": self.time_limit.get(), "cell": self.cell.get(), "layer": self.layer.get(),
            "images": self.images.get(), "imageEvery": self.image_every.get(), "imageFolder": self.image_folder.get(),
        }

    def load_settings(self) -> None:
        try:
            with open(SETTINGS_FILE, encoding="utf-8") as file:
                data = json.load(file)
        except (OSError, ValueError):
            return
        if not isinstance(data, dict):
            return
        self.exits = [e for e in data.get("exits") or []
                      if isinstance(e, dict) and isinstance(e.get("guid"), str) and e.get("type") in ("Door", "Zone")]
        for key, var in (("exitZoneText", self.exit_zone_text), ("defaultArea", self.default_area),
                         ("preFrom", self.pre_from), ("preTo", self.pre_to), ("seed", self.seed),
                         ("speed", self.speed), ("radius", self.radius), ("timeLimit", self.time_limit),
                         ("cell", self.cell), ("layer", self.layer), ("imageEvery", self.image_every),
                         ("imageFolder", self.image_folder)):
            if isinstance(data.get(key), (str, int, float)):
                var.set(str(data[key]))
        for key, var in (("stairsAreExits", self.stairs_are_exits), ("images", self.images)):
            if key in data:
                var.set(bool(data[key]))
        if isinstance(data.get("rules"), str):
            self.rules.delete("1.0", "end")
            self.rules.insert("1.0", data["rules"])
        if data.get("unit") in UNITS:
            self.unit.set(UNITS[data["unit"]])
            self.current_unit = data["unit"]
        if data.get("model") in self.models:
            self.model.set(self.models[data["model"]])
        self._show_units()
        self._show_model_defaults()
        self._show_exit_summary()

    def save_settings(self) -> None:
        try:
            SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
            with open(SETTINGS_FILE, "w", encoding="utf-8") as file:
                json.dump(self._settings_data(), file, indent=2, ensure_ascii=False)
        except OSError as e:
            print(f"Cannot save the settings to {SETTINGS_FILE}: {e}")

    def _read_settings(self) -> dict | None:
        """ The parsed settings in metres and seconds, or None after showing what is wrong. """
        warn = lambda text: self.window.set_status(text, "warning")  # noqa: E731
        if jps is None:
            warn(f"JuPedSim cannot be loaded on this computer: {JUPEDSIM_ERROR}")
            return None
        if self.story.get() not in self.stories:
            warn("Pick a story.")
            return None
        model = self._model_key()
        if model is None:
            warn("Pick a model.")
            return None
        unit = self._unit()
        rules, wrong = parse_rules(self.rules.get("1.0", "end"), unit)
        if wrong:
            warn(f"This occupancy line cannot be read: {wrong[0]}  (write e.g. Office = 10, or Meeting = 12 people)")
            return None
        values = {}
        for key, var, label, empty_ok, low in (
                ("defaultArea", self.default_area, "the area per person of other zones", True, 0.0),
                ("preFrom", self.pre_from, "the pre-movement time", False, 0.0),
                ("preTo", self.pre_to, "the pre-movement time", True, 0.0),
                ("speed", self.speed, "the walking speed", True, EPSILON),
                ("radius", self.radius, "the body radius", True, EPSILON),
                ("timeLimit", self.time_limit, "the time limit", False, 1.0),
                ("cell", self.cell, "the density grid", False, EPSILON),
                ("imageEvery", self.image_every, "the time between images", not self.images.get(), 0.1)):
            text = var.get().strip()
            value = parse_number(text) if text else None
            if (value is None and not (empty_ok and not text)) or (value is not None and value < low):
                warn(f"Give {label} as a number" + (f" of at least {low:g}." if low > EPSILON else "."))
                return None
            values[key] = value
        pre_from = values["preFrom"]
        pre_to = values["preTo"] if values["preTo"] is not None else pre_from
        if pre_to < pre_from:
            warn("The pre-movement time 'to' must not be less than 'from'.")
            return None
        seed = parse_number(self.seed.get())
        folder = self.image_folder.get().strip()
        if self.images.get() and not (folder and Path(folder).is_dir()):
            warn("Pick an existing folder for the images, or untick the images.")
            return None
        speed = length_in(values["speed"], unit) if values["speed"] is not None else None
        radius = length_in(values["radius"], unit) if values["radius"] is not None else None
        _default_speed, default_radius = model_defaults(model)
        return {
            "floorIndex": self.stories[self.story.get()], "unit": unit, "rules": rules,
            "defaultArea": area_in(values["defaultArea"], unit) if values["defaultArea"] is not None else None,
            "preMovement": (pre_from, pre_to), "seed": int(seed) if seed is not None else 1, "model": model,
            "speed": speed, "radius": radius, "spacingRadius": radius or default_radius or 0.25,
            "timeLimit": values["timeLimit"], "cell": length_in(values["cell"], unit),
            "exitZoneTexts": [t.strip().lower() for t in self.exit_zone_text.get().split(";") if t.strip()],
            "stairsAreExits": self.stairs_are_exits.get(),
            "imageEvery": values["imageEvery"] if self.images.get() else None, "imageFolder": folder,
        }

    # ---- start ----

    def load(self) -> None:
        with self.window.busy("Reading the stories and layers..."):
            answer = run_tapir("GetStories")
            stories = sorted(answer.get("stories", []), key=lambda s: s["index"])
            self.story_names = {s["index"]: s.get("name") or f"Story {s['index']}" for s in stories}
            self.stories = {f"{s['index']}. {self.story_names[s['index']]}": s["index"] for s in stories}
            self.story_box.configure(values=list(self.stories))
            current = answer.get("actStory", 0)
            for label, index in self.stories.items():
                if index == current:
                    self.story.set(label)
            self._load_layers()
        self.load_settings()
        if jps is None:
            self.window.set_status(f"JuPedSim cannot be loaded on this computer: {JUPEDSIM_ERROR}", "error")
        else:
            self.window.set_status("Pick the exits, set the people and press Simulate.")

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

    # ---- exits ----

    def take_exits(self) -> None:
        selected = run_tapir("GetSelectedElements").get("elements", [])
        details = get_details_of_elements(selected, ["type", "id", "details"])
        exits = []
        for element, detail in zip(selected, details):
            if detail.get("type") not in ("Door", "Zone"):
                continue
            d = detail.get("details") or {}
            if detail["type"] == "Zone":
                label = f"{d.get('numberStr', '')} {d.get('name', '')}".strip() or "Zone"
            else:
                label = detail.get("id") or "Door"
            exits.append({"guid": element["elementId"]["guid"], "type": detail["type"], "label": label})
        if not exits:
            self.window.set_status("Select the exit doors and the zones that count as exits (stair cores) in Archicad "
                                   "first. Nothing else is taken.", "warning")
            return
        self.exits = exits
        self.save_settings()
        self._show_exit_summary()
        self.window.set_status(f"{len(exits)} exit(s) taken from the selection. Press Simulate.", "ok")

    def _show_exit_summary(self) -> None:
        doors = sum(1 for e in self.exits if e["type"] == "Door")
        self.exit_summary.configure(text=f"Picked: {doors} door(s), {len(self.exits) - doors} zone(s)." if self.exits
                                    else "No exits picked.")

    def show_exits(self) -> None:
        if not self.exits:
            self.window.set_status("No exits are picked.", "warning")
            return
        select_elements([{"elementId": {"guid": e["guid"]}} for e in self.exits])
        self.window.set_status(f"Selected the {len(self.exits)} picked exit(s) in Archicad.", "ok")

    # ---- reading ----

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

    def _zone_categories(self) -> dict[str, str]:
        categories = {}
        try:
            for attribute in run_tapir("GetAttributesByType", {"attributeType": "ZoneCategory"}).get("attributes", []):
                if "attributeId" in attribute:
                    categories[attribute["attributeId"]["guid"].lower()] = str(attribute.get("name") or "")
        except ArchicadError as e:
            print(f"Cannot read the zone categories: {e}")
        return categories

    def _read_plan(self, settings: dict) -> dict:
        floor = settings["floorIndex"]
        status = self._progress
        notes = []

        status("Reading the zones...")
        categories = self._zone_categories()
        zones = []
        for detail in self._on_story("Zone", floor, ["details"]):
            d = detail.get("details") or {}
            polygon = make_polygon(read_ring(d.get("polygonOutline"), d.get("polygonArcs")),
                                   [read_ring(h.get("polygonOutline"), h.get("polygonArcs"))
                                    for h in d.get("holes") or []])
            if polygon is None:
                continue
            category = categories.get(((d.get("categoryAttributeId") or {}).get("guid") or "").lower(), "")
            zones.append({"elementId": detail["elementId"], "number": str(d.get("numberStr", "")),
                          "name": str(d.get("name", "")), "category": category, "polygon": polygon})

        status("Reading the walls, columns and curtain walls...")
        walls = {}
        for detail in self._on_story("Wall", floor, ["details", "floorPlanPolygons"]):
            d = detail.get("details") or {}
            if "begCoordinate" in d and "endCoordinate" in d:
                wall = Wall(detail)
                if wall.body is not None:
                    walls[wall.guid] = wall
        for detail in self._on_story("Window", floor, ["details"]):
            d = detail.get("details") or {}
            wall = walls.get((d.get("ownerElementId") or {}).get("guid"))
            if wall is not None and "centerOffset" in d:
                wall.close(float(d["centerOffset"]), float(d.get("width") or 0.0))
        solids = [w.body for w in walls.values()]
        for kind, body_of in (("Column", column_body), ("CurtainWall", element_polygons)):
            for detail in self._on_story(kind, floor, ["details", "floorPlanPolygons"]):
                body = body_of(detail)
                if body is not None:
                    solids.append(body)

        status("Reading the doors...")
        openings = {}
        skipped_doors = 0
        for detail in self._on_story("Door", floor, ["id", "details"]):
            d = detail.get("details") or {}
            wall = walls.get((d.get("ownerElementId") or {}).get("guid"))
            width = float(d.get("width") or 0.0)
            opening = wall.opening(float(d["centerOffset"]), width) \
                if wall is not None and "centerOffset" in d else None
            if opening is None:
                skipped_doors += 1
                continue
            openings[detail["elementId"]["guid"]] = {"polygon": opening, "label": detail.get("id") or "Door",
                                                     "width": width, "wall": wall,
                                                     "center": float(d["centerOffset"])}
        if skipped_doors:
            notes.append(f"{skipped_doors} door(s) not in a straight wall are not walked through")

        door_space = unary_union([o["polygon"] for o in openings.values()]) if openings else Polygon()
        obstacles = unary_union(solids).difference(door_space) if solids else Polygon()
        walkable = unary_union([z["polygon"] for z in zones] + [door_space])
        free = walkable.difference(obstacles) if not obstacles.is_empty else walkable
        free = free.simplify(SIMPLIFY, preserve_topology=True)
        free = unary_union([p for p in polygons_of(free) if p.area > MIN_AREA])

        status("Finding the exits...")
        exits = []
        exit_guids = set()
        missing = 0
        for exit_ in self.exits:
            guid = exit_["guid"]
            if exit_["type"] == "Door":
                if guid in openings:
                    o = openings[guid]
                    exits.append({"label": o["label"], "region": o["polygon"], "width": o["width"], "kind": "Door",
                                  "wall": o["wall"], "center": o["center"]})
                    exit_guids.add(guid)
                else:
                    missing += 1
            else:
                zone = next((z for z in zones if z["elementId"]["guid"] == guid), None)
                if zone is not None:
                    exits.append({"label": f"{zone['number']} {zone['name']}".strip() or "Zone",
                                  "region": zone["polygon"], "width": None, "kind": "Zone"})
                    exit_guids.add(guid)
                else:
                    missing += 1
        if missing:
            notes.append(f"{missing} picked exit(s) are not on this story or not in a straight wall")
        for zone in zones:
            name = zone["name"].lower()
            if zone["elementId"]["guid"] not in exit_guids and any(t in name for t in settings["exitZoneTexts"]):
                exits.append({"label": f"{zone['number']} {zone['name']}".strip(), "region": zone["polygon"],
                              "width": None, "kind": "Zone"})
                exit_guids.add(zone["elementId"]["guid"])
        if settings["stairsAreExits"]:
            unread = 0
            for detail in self._on_story("Stair", floor, ["id", "details", "floorPlanPolygons"]):
                body = stair_outline(detail) or element_polygons(detail)
                if body is None:
                    unread += 1
                else:
                    exits.append({"label": detail.get("id") or "Stair", "region": body.buffer(0.05).buffer(-0.05),
                                  "width": None, "kind": "Stair"})
                    exit_guids.add(detail["elementId"]["guid"])
            if unread:
                notes.append(f"{unread} stair(s) have no outline on the floor plan and do not count as exits")
        return {"zones": zones, "free": free, "obstacles": obstacles, "exits": exits, "exitGuids": exit_guids,
                "notes": notes}

    # ---- simulating ----

    def _progress(self, text: str, done: int = 0, total: int = 0) -> None:
        self.window.set_status(text)
        self.window.root.update()
        if show_progress(text, done, total):
            raise Stopped()

    def simulate(self) -> None:
        settings = self._read_settings()
        if settings is None:
            return
        self.save_settings()
        try:
            with self.window.busy("Reading the plan..."):
                result = self._simulate(settings)
        except Stopped:
            self.window.set_status("Stopped. Nothing was kept of this run.", "warning")
            return
        finally:
            end_progress()
        if result is None:
            return
        self.result = result
        self._show_result()

    def _simulate(self, settings: dict) -> dict | None:
        plan = self._read_plan(settings)
        zones, free, exits = plan["zones"], plan["free"], plan["exits"]
        warn = lambda text: self.window.set_status(text, "warning")  # noqa: E731
        if not zones:
            warn("There is no zone on this story. Each room needs a zone.")
            return None
        if not exits:
            warn("There is no exit on this story: pick exit doors or zones, give a zone name, or tick Stairs.")
            return None
        if free.is_empty:
            warn("No walkable floor was found on this story.")
            return None

        self._progress("Finding the routes to the exits...")
        router = Router(free, [e["region"] for e in exits], progress=self._progress)
        if not router.reached_exits:
            warn("No exit touches the walkable floor: an exit must be a door in a wall of a zone, or a zone or stair "
                 "on this story.")
            return None

        # the people of each zone
        rng = np.random.default_rng(settings["seed"])
        # nobody walks through an exit door to the room behind it, so the floor ends there: the people of the two rooms
        # of an exit door do not meet in it
        exit_doors = [e["region"] for e in exits if e["kind"] == "Door"]
        components = [c for c in polygons_of(free.difference(unary_union(exit_doors)) if exit_doors else free)
                      if c.area > MIN_AREA]
        # nobody starts on a stair or in an exit zone that lies inside another zone: they would be out already
        outside = unary_union([e["region"] for e in exits if e["kind"] != "Door"])
        people, zone_rows = [], []
        for number, zone in enumerate(zones, start=1):
            self._progress(f"Placing the people... zone {number} / {len(zones)}", number, len(zones))
            row = {"zone": zone, "rule": "", "wanted": 0, "placed": 0, "noRoute": 0, "lastOut": None, "people": []}
            zone_rows.append(row)
            if zone["elementId"]["guid"] in plan["exitGuids"]:
                row["rule"] = "An exit itself (nobody)"
                continue
            region = unary_union(polygons_of(zone["polygon"].intersection(free).difference(outside)))
            row["wanted"], row["rule"] = people_of_zone(zone, settings["rules"], settings["defaultArea"], region.area)
            low, high = settings["preMovement"]
            for position in place_people(region, row["wanted"], settings["spacingRadius"], rng):
                route = router.route(position)
                if route is None:
                    row["noRoute"] += 1
                    continue
                component = next((i for i, c in enumerate(components) if c.covers(shapely.Point(position))), None)
                if component is None:
                    row["noRoute"] += 1
                    continue
                person = {"position": position, "exit": route[1], "path": route[2], "routeLength": route[0],
                          "start": float(rng.uniform(low, high)) if high > low else low, "component": component,
                          "zoneRow": row, "left": None}
                people.append(person)
                row["people"].append(person)
                row["placed"] += 1
        if not people:
            warn("Nobody was placed: check the occupancy lines and the area per person of other zones.")
            return None
        if len(people) > ASK_ABOVE_PEOPLE and not self.window.ask_ok_cancel(
                SCRIPT_NAME, f"{len(people):,} people are to be simulated, which can take long. Simulate anyway?"):
            return None

        # one JuPedSim simulation per connected part of the floor
        simulations, notes = [], list(plan["notes"])
        for index, component in enumerate(components):
            own = [p for p in people if p["component"] == index]
            if not own:
                continue
            exit_parts, landings = {}, []
            for person in own:
                exit_ = exits[person["exit"]]
                side = 0
                if exit_["kind"] == "Door":  # out on the other side of the wall than the one they come from
                    wall = exit_["wall"]
                    side = 1 if wall.local(person["path"][-1])[1] < sum(wall.s_range) / 2.0 else -1
                person["target"] = (person["exit"], side)
            for target in sorted({p["target"] for p in own}):
                exit_index, side = target
                region = exits[exit_index]["region"].intersection(free if side else component)
                landing, ends = door_landing(exits[exit_index], side, plan["obstacles"]) if side else (None, None)
                if side:
                    landings += [region] if landing is None else [region, landing]
                ends = ends or zone_ends(region, exits[exit_index]["kind"] == "Stair")
                if ends:
                    exit_parts[target] = {"reached": region, "ends": ends}
            own = [p for p in own if p["target"] in exit_parts]
            if not own:
                continue
            floor = component
            if landings:
                # closed over the few millimetres the floor was simplified by, so no sliver stands in the doorway
                joined = unary_union([component] + landings).buffer(SIMPLIFY, join_style="mitre")
                floor = max(polygons_of(joined.buffer(-SIMPLIFY, join_style="mitre")), key=lambda p: p.area)
            try:
                simulations.append(Simulation(floor, own, exit_parts, settings))
            except Exception as e:  # noqa: BLE001 - JuPedSim refuses a geometry it cannot use
                notes.append(f"JuPedSim could not use part {index + 1} of the floor ({len(own)} people): {e}")
        if not simulations:
            self.window.set_status("JuPedSim could not simulate the floor. " + "; ".join(notes), "error")
            return None

        grid = DensityGrid(free, settings["cell"])
        frames = []
        image_every = settings["imageEvery"]
        next_image = 0.0
        total = sum(len(s.people) for s in simulations)
        out = 0
        now = 0.0
        last_update = 0.0
        while now < settings["timeLimit"] and not all(s.done for s in simulations):
            now = min(now + DENSITY_EVERY, settings["timeLimit"])
            positions = []
            for sim in simulations:
                if sim.done:
                    continue
                for person, at in sim.step(now):
                    person["left"] = at
                    out += 1
                positions.append(sim.positions())
            positions = np.vstack(positions) if positions else np.empty((0, 2))
            grid.count(positions)
            if image_every is not None and now + EPSILON >= next_image:
                frames.append((now, positions.copy()))
                next_image += image_every
            if time.monotonic() - last_update > 0.3:
                last_update = time.monotonic()
                self._progress(f"Simulating... {fmt_seconds(now)}, {out:,} of {total:,} people out", out, total)
        if image_every is not None:
            frames.append((now, np.empty((0, 2)) if all(s.done for s in simulations) else positions.copy()))

        # results
        placed = [p for s in simulations for p in s.people]
        not_added = sum(s.not_added for s in simulations)
        left = [p for p in placed if p["left"] is not None]
        inside = len(placed) - len(left) - not_added
        exit_rows = []
        for exit_index, exit_ in enumerate(exits):
            times = sorted(p["left"] for p in left if p["exit"] == exit_index)
            count = len(times)
            flow = (count - 1) / (times[-1] - times[0]) if count > 1 and times[-1] - times[0] > EPSILON else None
            width = exit_["width"]
            exit_rows.append({"label": exit_["label"], "kind": exit_["kind"], "people": count,
                              "first": times[0] if times else None, "last": times[-1] if times else None,
                              "flow": flow, "width": width,
                              "specific": flow / width if flow is not None and width else None,
                              "estimate": count / (SPECIFIC_FLOW * width) if count and width else None})
        for row in zone_rows:
            times = [p["left"] for p in row["people"] if p["left"] is not None]
            row["lastOut"] = max(times) if times else None
            row["notOut"] = row["placed"] - len(times)
        short = sum(max(0, r["wanted"] - r["placed"] - r["noRoute"]) for r in zone_rows)
        if short:
            notes.append(f"{short} people did not fit in their zones at the spacing of their bodies")
        unplaced = sum(r["noRoute"] for r in zone_rows)
        if unplaced:
            notes.append(f"{unplaced} people have no route to an exit and are left out")
        if not_added:
            notes.append(f"JuPedSim did not take {not_added} people at their places")
        result = {
            "floorIndex": settings["floorIndex"], "settings": settings, "exits": exit_rows, "zones": zone_rows,
            "people": len(placed), "out": len(left), "inside": inside,
            "total": max((p["left"] for p in left), default=None), "notes": notes, "grid": grid,
            "free": free, "exitRegions": [e["region"] for e in exits], "stamp": time.strftime("%Y-%m-%d %H:%M"),
            "model": MODELS[settings["model"]][0], "imagesFolder": None,
        }
        if image_every is not None and frames:
            result["imagesFolder"] = self._write_images(result, frames, settings)
        return result

    def _write_images(self, result: dict, frames: list, settings: dict) -> str | None:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt

        folder = Path(settings["imageFolder"]) / f"Evacuation {time.strftime('%Y-%m-%d %H%M%S')}"
        folder.mkdir(parents=True, exist_ok=False)
        unit = settings["unit"]
        scale = 1.0 / FEET if unit == "ft" else 1.0
        x0, y0, x1, y1 = result["free"].bounds
        figure, axes = plt.subplots(figsize=(10, 10 * max(0.3, min(3.0, (y1 - y0) / max(x1 - x0, EPSILON)))), dpi=110)
        axes.set_aspect("equal")
        axes.set_axis_off()
        for polygon in polygons_of(result["free"]):
            xs, ys = polygon.exterior.xy
            axes.fill(np.array(xs) * scale, np.array(ys) * scale, color="#e8e8e8", zorder=0)
            axes.plot(np.array(xs) * scale, np.array(ys) * scale, color="#333333", linewidth=0.8, zorder=1)
            for hole in polygon.interiors:
                hx, hy = hole.xy
                axes.fill(np.array(hx) * scale, np.array(hy) * scale, color="white", zorder=0)
                axes.plot(np.array(hx) * scale, np.array(hy) * scale, color="#333333", linewidth=0.8, zorder=1)
        for region in result["exitRegions"]:
            for polygon in polygons_of(region.intersection(result["free"])):
                xs, ys = polygon.exterior.xy
                axes.fill(np.array(xs) * scale, np.array(ys) * scale, color="#7fb2e5", zorder=1)
        scatter = axes.scatter([], [], s=12, color="#c62828", zorder=2)
        title = axes.set_title("")
        figure.text(0.01, 0.01, f"{SCRIPT_NAME}, {result['model']}. {DISCLAIMER}", fontsize=7, color="#777777")
        try:
            for number, (at, positions) in enumerate(frames, start=1):
                self._progress(f"Saving the images... {number} / {len(frames)}", number, len(frames))
                scatter.set_offsets(positions * scale if len(positions) else np.empty((0, 2)))
                title.set_text(f"{fmt_seconds(at)}: {len(positions):,} people inside")
                figure.savefig(folder / f"evacuation_{number:04d}.png")
        finally:
            plt.close(figure)
        return str(folder)

    # ---- showing ----

    def _show_result(self) -> None:
        result = self.result
        unit = self._unit()
        self.tree.delete(*self.tree.get_children())
        for index, row in enumerate(result["exits"]):
            width = f"{length_out(row['width'], unit):.2f} {unit}" if row["width"] else ""
            specific = f"{row['specific'] * (FEET if unit == 'ft' else 1):.2f} /{unit}/s" if row["specific"] else ""
            self.tree.insert("", "end", iid=str(index), values=(
                f"{row['label']} ({row['kind'].lower()})", row["people"], fmt_seconds(row["first"]),
                fmt_seconds(row["last"]), f"{row['flow']:.2f}" if row["flow"] else "", width, specific,
                fmt_seconds(row["estimate"])))
        highest = float(result["grid"].highest.max()) if result["grid"].highest.size else 0.0
        lines = [f"{result['people']:,} people on {self.story_names.get(result['floorIndex'], '')}: "
                 f"{result['out']:,} out" + (f" in {fmt_seconds(result['total'])}" if result["total"] else "")
                 + (f", {result['inside']:,} still inside at the time limit" if result["inside"] else "") + ".",
                 f"Highest density {density_out(highest, unit):.2f} {density_label(unit)} "
                 f"(on a {length_out(result['grid'].size, unit):.3g} {unit} grid). {result['model']}. "
                 + DISCLAIMER]
        if result["imagesFolder"]:
            lines.append(f"Images saved in {result['imagesFolder']}.")
        self.summary.configure(text="\n".join(lines))
        message = "Done. Draw density draws the highest density on the plan; Export... saves the tables."
        if result["notes"]:
            message += " Note: " + "; ".join(result["notes"]) + "."
        self.window.set_status(message, "warning" if result["notes"] or result["inside"] else "ok")

    # ---- export ----

    def export(self) -> None:
        if not self.result:
            self.window.set_status("Press Simulate first; there is nothing to export yet.", "warning")
            return
        stamp = time.strftime("%Y-%m-%d %H%M")
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the evacuation results",
                                            initialfile=f"Evacuation simulation {stamp}.xlsx",
                                            defaultextension=".xlsx", filetypes=FILE_TYPES)
        if not path:
            return
        result, unit = self.result, self._unit()
        story = self.story_names.get(result["floorIndex"], str(result["floorIndex"]))
        width = lambda v: rounded(length_out(v, unit)) if v else ""  # noqa: E731
        exit_headers = ["Story", "Exit", "Kind", "People", "First out (s)", "Last out (s)", "Flow (people/s)",
                        f"Width ({unit})", f"Flow per width (people/{unit}/s)", "Hand estimate N/(1.3 w) (s)"]
        exit_rows = [[story, r["label"], r["kind"], r["people"], rounded(r["first"], 1), rounded(r["last"], 1),
                      rounded(r["flow"]), width(r["width"]),
                      rounded(r["specific"] * (FEET if unit == "ft" else 1)) if r["specific"] else "",
                      rounded(r["estimate"], 1)] for r in result["exits"]]
        zone_headers = ["Story", "Zone number", "Zone name", "Zone category", "Occupancy rule", "People asked for",
                        "People placed", "Without a route", "Not out at the time limit", "Last out (s)", "Zone GUID"]
        zone_rows = [[story, r["zone"]["number"], r["zone"]["name"], r["zone"]["category"], r["rule"], r["wanted"],
                      r["placed"], r["noRoute"], r["notOut"], rounded(r["lastOut"], 1), r["zone"]["elementId"]["guid"]]
                     for r in result["zones"]]
        settings = result["settings"]
        highest = float(result["grid"].highest.max()) if result["grid"].highest.size else 0.0
        summary_rows = [["Story", story], ["Simulated", result["stamp"]], ["Model", result["model"]],
                        ["People", result["people"]], ["Out", result["out"]], ["Still inside at the time limit",
                                                                               result["inside"]],
                        ["Total evacuation time (s)", rounded(result["total"], 1)],
                        [f"Highest density ({density_label(unit)})", rounded(density_out(highest, unit))],
                        ["Pre-movement time (s)", f"{settings['preMovement'][0]:g} - {settings['preMovement'][1]:g}"],
                        ["Random seed", settings["seed"]], ["Notes", "; ".join(result["notes"])],
                        ["", DISCLAIMER]]
        try:
            if path.lower().endswith(".xlsx"):
                write_workbook(path, [("Summary", ["Item", "Value"], summary_rows), ("Exits", exit_headers, exit_rows),
                                      ("Zones", zone_headers, zone_rows)])
                written = path
            else:
                write_table(path, exit_headers, exit_rows)
                zones_path = str(Path(path).with_name(Path(path).stem + " - zones" + Path(path).suffix))
                write_table(zones_path, zone_headers, zone_rows)
                written = f"{path} and {zones_path}"
        except OSError as e:
            self.window.set_status(f"Cannot write {path}: {e}", "error")
            return
        self.window.set_status(f"Exported the results to {written}.", "ok")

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
        for kind in ("Hatch", "Text"):
            for detail in self._on_story(kind, floor, ["layerIndex"]):
                if int(detail.get("layerIndex", -1)) == layer_index:
                    found.append({"elementId": detail["elementId"], "type": kind})
        return found

    def draw(self) -> None:
        if not self.result:
            self.window.set_status("Press Simulate first.", "warning")
            return
        bands = self.result["grid"].bands()
        if not bands:
            self.window.set_status("No part of the floor had anyone on it; there is nothing to draw.", "warning")
            return
        name = self.layer.get().strip()
        if not name:
            self.window.set_status("Give the layer to draw on.", "warning")
            return
        self.save_settings()
        floor = self.result["floorIndex"]
        unit = self._unit()
        story = self.story_names.get(floor, str(floor))
        old = self._on_layer(floor, self.layers[name]) if name in self.layers else []
        message = f"Draw the highest density as coloured fills with a legend on the layer {name} of {story}?"
        if name not in self.layers:
            message += f"\n\nThe layer {name} is created."
        if old:
            fills = sum(1 for o in old if o["type"] == "Hatch")
            message += (f"\n\nFirst the {fills} fill(s) and {len(old) - fills} text(s) already on that layer of that "
                        "story are deleted.")
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message + "\n\nNothing else in the model is changed."):
            return

        with self.window.busy("Drawing the density..."):
            layer_index = self._layer_index(name)
            if layer_index is None:
                self.window.set_status(f"The layer {name} cannot be found or created.", "error")
                return
            errors = []
            for chunk in batched([{"elementId": o["elementId"]} for o in old]):
                errors += item_errors(run_tapir("DeleteElements", {"elements": chunk}).get("executionResults", []))
            not_deleted = len(errors)
            for error in errors[:5]:
                print(f"Not deleted: {error}")

            def rgb(color):
                return {"red": color[0] / 255, "green": color[1] / 255, "blue": color[2] / 255}

            def ring(coords):
                return [{"x": x, "y": y} for x, y in list(coords)[:-1]]

            hatches = []
            for index, shape in bands:
                color = DENSITY_BANDS[index][1]
                for polygon in polygons_of(shape):
                    hatch = {"coordinates": ring(polygon.exterior.coords), "floorInd": floor, "layerIndex": layer_index,
                             "contourPenIndex": 0, "foregroundColor": rgb(color), "backgroundColor": rgb(color)}
                    holes = [{"polygonOutline": ring(h.coords)} for h in polygon.interiors if len(h.coords) > 3]
                    if holes:
                        hatch["holes"] = holes
                    hatches.append(hatch)

            # the legend, right of the floor, sized for the drawing scale of the floor plan
            try:
                scale = float(run_tapir("GetCurrentWindowDrawingScale").get("scale") or 100.0)
            except ArchicadError:
                scale = 100.0
            text_height = LEGEND_TEXT_MM * scale / 1000.0
            step = text_height * 2.2
            x0, y0, x1, y1 = self.result["free"].bounds
            x, y = x1 + text_height * 4, y1
            texts = []

            def text(content: str, at_y: float, indent: float = 0.0):
                texts.append({"coordinate": {"x": x + indent, "y": at_y, "z": 0.0}, "text": content,
                              "height": LEGEND_TEXT_MM, "floorIndex": floor, "layerIndex": layer_index})

            result = self.result
            text(f"Evacuation simulation, highest density ({density_label(unit)})", y)
            y -= step
            low = 0.0
            for index, (high, color) in enumerate(DENSITY_BANDS):
                swatch = text_height * 1.6
                hatches.append({"coordinates": [{"x": x, "y": y - swatch * 0.2}, {"x": x + swatch, "y": y - swatch * 0.2},
                                                {"x": x + swatch, "y": y + swatch * 0.8}, {"x": x, "y": y + swatch * 0.8}],
                                "floorInd": floor, "layerIndex": layer_index, "contourPenIndex": 0,
                                "foregroundColor": rgb(color), "backgroundColor": rgb(color)})
                label = f"over {density_out(low, unit):.2f}" if high == math.inf else \
                    f"{density_out(low, unit):.2f} - {density_out(high, unit):.2f}"
                text(label, y, swatch + text_height)
                low = high
                y -= step
            y -= step * 0.5
            total = fmt_seconds(result["total"]) or "-"
            text(f"{result['people']:,} people, all out in {total}" if not result["inside"] else
                 f"{result['people']:,} people, {result['inside']:,} still inside after "
                 f"{fmt_seconds(result['settings']['timeLimit'])}", y)
            text(f"{result['model']}, {result['stamp']}", y - step)
            text(DISCLAIMER, y - 2 * step)

            created = 0
            for chunk in batched(hatches, 1000):
                answer = run_tapir("CreateHatches", {"hatchesData": chunk}).get("elements", [])
                created += sum(1 for item in answer if isinstance(item, dict) and "elementId" in item)
                errors = item_errors(answer)
                for error in errors[:5]:
                    print(f"Fill not drawn: {error}")
            answer = run_tapir("CreateTexts", {"textsData": texts}).get("elements", [])
            text_errors = item_errors(answer)
        failed = len(hatches) - created
        if failed or text_errors:
            self.window.set_status(f"Drew {created} of {len(hatches)} fill(s); {failed} fill(s) and {len(text_errors)} "
                                   "text(s) failed (see the palette's output). The floor plan must be the current "
                                   "window.", "warning")
        elif not_deleted:
            self.window.set_status(f"Drew {created} fill(s) and {len(texts)} text(s) on the layer {name} of {story}, "
                                   f"but {not_deleted} fill(s) or text(s) of the drawing before could not be deleted "
                                   "(see the palette's output).", "warning")
        else:
            self.window.set_status(f"Drew {created} fill(s) and {len(texts)} text(s) on the layer {name} of {story}.",
                                   "ok")

    # ---- closing ----

    def run(self) -> None:
        self.window.run(on_start=self.load, on_close=self.save_settings)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    EvacuationSimulation().run()
