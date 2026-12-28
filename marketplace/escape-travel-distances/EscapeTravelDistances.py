# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = [
#     "numpy==2.2.6",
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
Escape Travel Distances

For every zone (room) of one story, finds the point farthest from an exit and the
shortest walking route from it to the nearest exit: around walls, columns, curtain
walls (and, when ticked, objects) and through door openings, never through a wall.
It is a design check, not a sign-off.

How it measures:
- the walkable floor is the zones of the story joined by the openings of the doors
  in their walls (and, when ticked, the space without a zone as well), minus the
  floor plan cut fill of the walls, columns and curtain walls (GetDetailsOfElements
  floorPlanPolygons);
- the exits are the doors and zones picked with "Use selection as exits", the zones
  whose name contains a given text, and, when ticked, the stairs of the story; a
  route ends where it reaches one (a door's opening, a zone's or stair's outline);
- the shortest routes run along a visibility graph over the corners of the walkable
  floor (exact shortest paths, solved with Dijkstra), and each zone is sampled on a
  grid and at its corners, then in ever smaller steps from the farthest of these
  points, for the point whose route is longest;
- the one-way distance (dead end), when asked for, is how far a person walks from
  that point before the routes to the two nearest different exits part: until they
  head 45 degrees or more apart or a wall comes between them; with only one exit
  within reach it is the whole route.

"Draw routes" draws each route as a polyline with its length on a layer of its own,
after deleting the polylines and texts already on that layer of that story, so that
running it again replaces the routes of the last run.

The settings and the exits are saved in Documents/Tapir/EscapeTravelDistances.json.
"""

import heapq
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
    from utilities.archicad import ArchicadError, batched, get_details_of_elements, run_tapir, select_elements
    from utilities.export import FILE_TYPES, write_table
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

SCRIPT_NAME = "Escape Travel Distances"
EPSILON = 1e-6
# a route may touch the boundary of the walkable floor (run along a wall face, round a corner) within this distance
VISIBILITY_TOLERANCE = 1e-4
# how far a door's opening reaches past the faces of its wall, so it joins the zones on both sides
OPENING_OVERLAP = 0.03
# a way narrower than this (m), between two walls or columns, is closed
CLOSED_GAP = 0.01
# the angle between the points along a curved edge
ARC_STEP = math.radians(5.0)
# the spacing of the points on the outline of an exit where a route may end
EXIT_SAMPLE_STEP = 0.1
# two routes part where they head this far apart (the 45 degrees many fire codes ask of alternative directions),
# checked at least every this many metres
PARTING_ANGLE = math.radians(45.0)
PARTING_STEP = 0.25
# the grid on which each zone is searched for its farthest point, and the most points per zone
GRID_STEP = 0.5
MAX_POINTS_PER_ZONE = 600
# the search goes on from this many of the farthest points, in ever smaller steps down to this (m)
REFINED_POINTS = 4
REFINED_STEP = 0.005
# how far the corners of a zone are moved inside it to be searched too
CORNER_INSET = 0.05
# parts of the walkable floor smaller than this (m2) are left out
MIN_AREA = 0.05
ARC_SEGMENTS = 32
FEET = 0.3048

OVER_COLOR = [220, 40, 40, 255]
WITHIN_COLOR = [40, 170, 70, 255]
NO_ROUTE_COLOR = [230, 140, 0, 255]
EXIT_COLOR = [0, 110, 220, 255]
DIMMED_COLOR = [200, 200, 200, 160]

UNITS = {"m": "Metres (m)", "ft": "Feet and inches"}
DEFAULT_LIMITS = {"m": ("30", "15"), "ft": ("100", "50")}
DEFAULT_LAYER = "Escape routes"

OVER, WITHIN, NO_ROUTE, EXIT = "Over the limit", "Within the limit", "No route to an exit", "Exit"


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


SETTINGS_FILE = settings_folder() / "EscapeTravelDistances.json"


def parse_number(text) -> float | None:
    try:
        value = float(str(text).strip().replace(",", "."))
    except ValueError:
        return None
    return value if math.isfinite(value) else None


def to_unit(metres: float, unit: str) -> float:
    return metres / FEET if unit == "ft" else metres


def from_unit(value: float, unit: str) -> float:
    return value * FEET if unit == "ft" else value


def fmt_length(metres: float | None, unit: str) -> str:
    if metres is None:
        return ""
    if unit == "ft":
        inches = round(metres / FEET * 12)
        return f"{inches // 12}' {inches % 12}\""
    return f"{metres:.2f} m"


# ---- geometry ----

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


def without_slits(free):
    """ The open floor without the ways through it that are narrower than CLOSED_GAP: walls that meet end to end or
    at a corner leave gaps of a rounding error, through which a line would pass. Zones that meet stay joined; the
    edges end up a fraction of a millimetre inside, so that parts meeting in one point are apart. """
    joined, half = VISIBILITY_TOLERANCE, CLOSED_GAP / 2.0
    for distance in (joined, -joined - half, half - 2.0 * VISIBILITY_TOLERANCE):
        free = free.buffer(distance, join_style="mitre")
    return free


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
        elif kind in ("Tri",):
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


def stair_outline(detail: dict):
    """ The floor plan outline of a stair, between its left and right boundary lines, or None. """
    d = detail.get("details") or {}
    left, right = (read_ring((d.get(side) or {}).get("points"), (d.get(side) or {}).get("arcs"))
                   for side in ("leftBoundary", "rightBoundary"))
    return make_polygon(left + right[::-1]) if left and right else None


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
    """ Shortest walking routes inside the walkable floor to a set of exits: a visibility graph over the inward
    corners of the floor and points along the outline of each exit, solved with Dijkstra. """

    def __init__(self, free, exits: list[tuple[str, object]], progress=None):
        self.free = free
        self.progress = progress or (lambda text: None)
        self.check = free.buffer(VISIBILITY_TOLERANCE, join_style="mitre", mitre_limit=2.0)
        shapely.prepare(self.check)
        nodes = [(p, -1) for p in reflex_vertices(free)]
        self.exit_labels = []
        for index, (label, region) in enumerate(exits):
            self.exit_labels.append(label)
            reachable = region.intersection(free)
            if reachable.is_empty:
                continue
            nodes += [(p, index) for p in boundary_samples(reachable, EXIT_SAMPLE_STEP)]
        self.nodes = np.array([p for p, _ in nodes], dtype=float).reshape(-1, 2)
        self.node_exit = np.array([e for _, e in nodes], dtype=int)
        if len(self.nodes):
            inside = shapely.covers(self.check, shapely.points(self.nodes))
            self.nodes, self.node_exit = self.nodes[inside], self.node_exit[inside]
        count = len(self.nodes)
        self.visibility = np.full((count, count), -1, dtype=np.int8)
        self.reached_exits = sorted({int(e) for e in self.node_exit if e >= 0})
        self.nearest = self._dijkstra(None)
        self.per_exit: dict[int, tuple] = {}

    def _visible(self, origin, indices: np.ndarray) -> np.ndarray:
        """ Whether the straight line from origin to each of the nodes stays on the walkable floor. """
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

    def _dijkstra(self, exit_index: int | None):
        """ (distance, next node towards the exit, exit) of every node, to the nearest exit or to one exit. """
        count = len(self.nodes)
        dist = np.full(count, math.inf)
        pred = np.full(count, -1, dtype=int)
        reached = np.full(count, -1, dtype=int)
        done = np.zeros(count, dtype=bool)
        sources = self.node_exit >= 0 if exit_index is None else self.node_exit == exit_index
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
                self.progress(f"Finding the shortest routes... {settled} / {count} corners")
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

    def route(self, point, solution=None):
        """ (length, exit index, route points) of the shortest route from the point, or None when no exit is in
        reach. """
        dist, pred, reached = solution or self.nearest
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
                if len(path) < 2:
                    path.append(tuple(point))
                return float(estimate[start + first]), int(reached[chunk[first]]), path
        return None

    def route_to_exit(self, point, exit_index: int):
        if exit_index not in self.per_exit:
            self.per_exit[exit_index] = self._dijkstra(exit_index)
        return self.route(point, self.per_exit[exit_index])

    def one_way(self, point, best) -> float:
        """ How far the route from the point runs before the routes to the two nearest different exits part (see
        parting_distance): the whole route when no second exit is in reach. """
        length, exit_index, path = best
        second = None
        for other in self.reached_exits:
            if other == exit_index:
                continue
            found = self.route_to_exit(point, other)
            if found and (second is None or found[0] < second[0]):
                second = found
        if second is None:
            return length
        return min(length, parting_distance(path, second[2], self._sees))

    def _sees(self, a, b) -> bool:
        return math.dist(a, b) < EPSILON or bool(shapely.covers(self.check, shapely.linestrings([a, b])))


def parting_distance(first, second, sees) -> float:
    """ How far two routes from the same point run together, measured along the first. Shortest routes out of a dead
    end lean towards opposite corners of its mouth from the first step, so they hardly ever share their points: they
    count as together until they head PARTING_ANGLE or more apart, or a wall comes between two people walking them
    side by side. Routes that meet again (around a column, at a door) are together up to there. """
    start, other_start = max((i, j) for i, p in enumerate(first) for j, q in enumerate(second)
                             if math.dist(p, q) <= 1e-3)
    shared = sum(math.dist(p, q) for p, q in zip(first[:start], first[1:start + 1]))
    first, second = first[start:], second[other_start:]
    walked, i, j = 0.0, 0, 0
    a, b = first[0], second[0]
    while i + 1 < len(first) and j + 1 < len(second):
        left, other_left = math.dist(a, first[i + 1]), math.dist(b, second[j + 1])
        if left < EPSILON:
            i += 1
            continue
        if other_left < EPSILON:
            j += 1
            continue
        u = ((first[i + 1][0] - a[0]) / left, (first[i + 1][1] - a[1]) / left)
        v = ((second[j + 1][0] - b[0]) / other_left, (second[j + 1][1] - b[1]) / other_left)
        if u[0] * v[0] + u[1] * v[1] <= math.cos(PARTING_ANGLE) + EPSILON or not sees(a, b):
            break
        step = min(left, other_left, PARTING_STEP)
        a = (a[0] + u[0] * step, a[1] + u[1] * step)
        b = (b[0] + v[0] * step, b[1] + v[1] * step)
        walked += step
    return shared + walked


def grid_step(region) -> float:
    """ The spacing of the grid on which a zone is searched. """
    return max(GRID_STEP, math.sqrt(max(region.area, EPSILON) / MAX_POINTS_PER_ZONE))


def search_points(region, free) -> list[tuple[float, float]]:
    """ The points of a zone searched for the one farthest from an exit: a grid, and the zone's corners moved a little
    inside it. """
    points = []
    inner = region.buffer(-CORNER_INSET, join_style="mitre")
    for polygon in polygons_of(inner):
        for ring in [polygon.exterior] + list(polygon.interiors):
            points += list(ring.coords)[:-1]
    x0, y0, x1, y1 = region.bounds
    step = grid_step(region)
    xs, ys = np.meshgrid(np.arange(x0 + step / 2, x1, step), np.arange(y0 + step / 2, y1, step))
    xs, ys = xs.ravel(), ys.ravel()
    if len(xs):
        inside = shapely.contains_xy(region, xs, ys)
        points += list(zip(xs[inside].tolist(), ys[inside].tolist()))
    if points:
        keep = shapely.contains_xy(free, np.array([p[0] for p in points]), np.array([p[1] for p in points]))
        points = [p for p, k in zip(points, keep) if k]
    return points


def farthest_point(found: list[tuple], region, router: Router) -> tuple:
    """ The (point, route) with the longest route, from those of the searched points: the farthest ones are moved on
    in ever smaller steps while that makes the route longer, as a grid alone stops up to a step short. """
    step = grid_step(region)
    corners = [p for polygon in polygons_of(region.buffer(-REFINED_STEP, join_style="mitre"))
               for ring in [polygon.exterior] + list(polygon.interiors) for p in list(ring.coords)[:-1]]
    found = found + [(p, route) for p, route in ((p, router.route(p)) for p in corners) if route is not None]
    starts = []
    for point, route in sorted(found, key=lambda f: -f[1][0]):
        if all(math.dist(point, other[0]) > 2.0 * step for other in starts):
            starts.append((point, route))
            if len(starts) == REFINED_POINTS:
                break
    best = starts[0]
    shapely.prepare(region)
    for point, route in starts:
        if route[0] + step < best[1][0]:  # too far behind to catch up within a step
            continue
        size = step / 2.0
        while size > REFINED_STEP:
            turns = [math.pi / 4.0 * k for k in range(8)]
            around = [(point[0] + size * math.cos(a), point[1] + size * math.sin(a)) for a in turns]
            moved = [(p, router.route(p)) for p in around if shapely.contains_xy(region, *p)]
            longest = max((m for m in moved if m[1] is not None), key=lambda m: m[1][0], default=None)
            if longest is not None and longest[1][0] > route[0] + EPSILON:
                point, route = longest
            else:
                size /= 2.0
        if route[0] > best[1][0]:
            best = (point, route)
    return best


class EscapeTravelDistances:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Finds, for every zone of a story, the shortest walking route from its farthest point to the nearest exit, "
            "around walls and through doors. Pick the exits, press Check, then Draw routes. A design check, not a "
            "sign-off: the authority's rules decide.",
            min_width=1000, min_height=780)
        self.stories: dict[str, int] = {}
        self.story_names: dict[int, str] = {}
        self.layers: dict[str, int] = {}
        self.exits: list[dict] = []
        self.rows: list[dict] = []
        self.result: dict | None = None
        self._build_body()
        self.window.add_button("Clear highlight", self.clear_highlight)
        self.window.add_button("Select in Archicad", self.select_rows)
        self.window.add_button("Export...", self.export)
        self.window.add_button("Draw routes", self.draw)
        self.window.add_button("Check", self.check, primary=True)

    # ---- window ----

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(3, weight=1)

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
        ttk.Label(where, text="Select exit doors and protected zones (stair cores) in Archicad, then press Use "
                              "selection as exits. Separate several name texts with ;", style="Muted.TLabel").grid(
            row=2, column=0, columnspan=6, sticky="w")

        rules = ttk.LabelFrame(body, text="Limits and obstacles", padding=(10, 6))
        rules.grid(row=1, column=0, sticky="ew", pady=(8, 0))
        rules.columnconfigure(8, weight=1)
        ttk.Label(rules, text="Units:").grid(row=0, column=0, sticky="w")
        self.unit = tk.StringVar(value=UNITS["m"])
        unit_box = ttk.Combobox(rules, textvariable=self.unit, values=list(UNITS.values()), state="readonly", width=16)
        unit_box.grid(row=0, column=1, sticky="w", padx=(6, 0))
        unit_box.bind("<<ComboboxSelected>>", lambda _e: self._unit_changed())
        self.current_unit = "m"
        ttk.Label(rules, text="Travel distance limit:").grid(row=0, column=2, sticky="w", padx=(16, 0))
        self.limit = tk.StringVar(value=DEFAULT_LIMITS["m"][0])
        ttk.Entry(rules, textvariable=self.limit, width=8).grid(row=0, column=3, sticky="w", padx=(6, 0))
        self.check_dead_ends = tk.BooleanVar(value=False)
        ttk.Checkbutton(rules, text="One-way distance (dead end) limit:", variable=self.check_dead_ends).grid(
            row=0, column=4, sticky="w", padx=(16, 0))
        self.dead_end_limit = tk.StringVar(value=DEFAULT_LIMITS["m"][1])
        ttk.Entry(rules, textvariable=self.dead_end_limit, width=8).grid(row=0, column=5, sticky="w", padx=(6, 0))
        self.unit_label = ttk.Label(rules, text="m")
        self.unit_label.grid(row=0, column=6, sticky="w", padx=(4, 0))
        self.objects_block = tk.BooleanVar(value=False)
        ttk.Checkbutton(rules, text="Objects (furniture) are obstacles", variable=self.objects_block).grid(
            row=1, column=0, columnspan=3, sticky="w", pady=(6, 0))
        self.walk_outside_zones = tk.BooleanVar(value=False)
        ttk.Checkbutton(rules, text="Also walk where there is no zone", variable=self.walk_outside_zones).grid(
            row=1, column=3, columnspan=4, sticky="w", padx=(16, 0), pady=(6, 0))

        drawing = ttk.LabelFrame(body, text="Drawing the routes", padding=(10, 6))
        drawing.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        ttk.Label(drawing, text="Layer:").grid(row=0, column=0, sticky="w")
        self.layer = tk.StringVar(value=DEFAULT_LAYER)
        self.layer_box = ttk.Combobox(drawing, textvariable=self.layer, width=30)
        self.layer_box.grid(row=0, column=1, sticky="w", padx=(6, 0))
        ttk.Label(drawing, text="Pen within the limit:").grid(row=0, column=2, sticky="w", padx=(16, 0))
        self.pen_within = tk.StringVar()
        ttk.Entry(drawing, textvariable=self.pen_within, width=5).grid(row=0, column=3, sticky="w", padx=(6, 0))
        ttk.Label(drawing, text="over it:").grid(row=0, column=4, sticky="w", padx=(10, 0))
        self.pen_over = tk.StringVar()
        ttk.Entry(drawing, textvariable=self.pen_over, width=5).grid(row=0, column=5, sticky="w", padx=(6, 0))
        ttk.Label(drawing, text="Text height (mm):").grid(row=0, column=6, sticky="w", padx=(16, 0))
        self.text_height = tk.StringVar(value="2.0")
        ttk.Entry(drawing, textvariable=self.text_height, width=5).grid(row=0, column=7, sticky="w", padx=(6, 0))
        ttk.Label(drawing, text="A layer that does not exist is created. Everything this script finds on the layer "
                                "on that story (polylines and texts) is replaced. Empty pens use the tool defaults.",
                  style="Muted.TLabel").grid(row=1, column=0, columnspan=8, sticky="w")

        results = ttk.Frame(body, padding=(0, 8, 0, 0))
        results.grid(row=3, column=0, sticky="nsew")
        results.columnconfigure(0, weight=1)
        results.rowconfigure(1, weight=1)
        self.summary = ttk.Label(results, text="Pick the exits and press Check.")
        self.summary.grid(row=0, column=0, sticky="w", pady=(0, 4))
        self.tree = make_tree(results, [("number", "Zone", 70, "w"), ("name", "Name", 180, "w"),
                                        ("distance", "Distance", 90, "e"), ("exit", "Exit used", 160, "w"),
                                        ("limit", "Limit", 80, "e"), ("oneway", "One-way", 90, "e"),
                                        ("result", "Result", 260, "w")], height=10)
        self.tree.container.grid(row=1, column=0, sticky="nsew")
        self.tree.tag_configure("over", foreground="#c62828")
        self.tree.tag_configure("within", foreground="#2e7d32")
        self.tree.tag_configure("none", foreground="#a15c00")
        self.tree.tag_configure("exit", foreground="#0060a0")
        self.tree.bind("<Double-1>", lambda _e: self.window.guarded(self.select_rows)())

    def _unit(self) -> str:
        return next((key for key, label in UNITS.items() if label == self.unit.get()), "m")

    def _unit_changed(self) -> None:
        new = self._unit()
        if new == self.current_unit:
            return
        for var in (self.limit, self.dead_end_limit):
            value = parse_number(var.get())
            if value is not None:
                var.set(f"{to_unit(from_unit(value, self.current_unit), new):.4g}")
        self.current_unit = new
        self.unit_label.configure(text=new)
        if self.rows:
            self._show_rows()

    # ---- settings ----

    def _settings_data(self) -> dict:
        return {
            "exits": self.exits,
            "exitZoneText": self.exit_zone_text.get(),
            "stairsAreExits": self.stairs_are_exits.get(),
            "unit": self._unit(),
            "limit": self.limit.get(),
            "checkDeadEnds": self.check_dead_ends.get(),
            "deadEndLimit": self.dead_end_limit.get(),
            "objectsBlock": self.objects_block.get(),
            "walkOutsideZones": self.walk_outside_zones.get(),
            "layer": self.layer.get(),
            "penWithin": self.pen_within.get(),
            "penOver": self.pen_over.get(),
            "textHeight": self.text_height.get(),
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
        for key, var in (("exitZoneText", self.exit_zone_text), ("limit", self.limit),
                         ("deadEndLimit", self.dead_end_limit), ("layer", self.layer), ("penWithin", self.pen_within),
                         ("penOver", self.pen_over), ("textHeight", self.text_height)):
            if isinstance(data.get(key), (str, int, float)):
                var.set(str(data[key]))
        for key, var in (("stairsAreExits", self.stairs_are_exits), ("checkDeadEnds", self.check_dead_ends),
                         ("objectsBlock", self.objects_block), ("walkOutsideZones", self.walk_outside_zones)):
            if key in data:
                var.set(bool(data[key]))
        if data.get("unit") in UNITS:
            self.unit.set(UNITS[data["unit"]])
            self.current_unit = data["unit"]
            self.unit_label.configure(text=data["unit"])
        self._show_exit_summary()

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
        limit = parse_number(self.limit.get())
        if limit is None or limit <= 0:
            self.window.set_status("The travel distance limit must be a positive number.", "warning")
            return None
        dead_end = parse_number(self.dead_end_limit.get())
        if self.check_dead_ends.get() and (dead_end is None or dead_end <= 0):
            self.window.set_status("The one-way distance limit must be a positive number.", "warning")
            return None
        return {
            "floorIndex": self.stories[self.story.get()],
            "unit": unit,
            "limit": from_unit(limit, unit),
            "deadEndLimit": from_unit(dead_end, unit) if self.check_dead_ends.get() else None,
            "exitZoneTexts": [t.strip().lower() for t in self.exit_zone_text.get().split(";") if t.strip()],
            "stairsAreExits": self.stairs_are_exits.get(),
            "objectsBlock": self.objects_block.get(),
            "walkOutsideZones": self.walk_outside_zones.get(),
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
        self.window.set_status("Pick the exits and press Check.")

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
        details = get_details_of_elements(selected, ["type", "id", "floorIndex", "details"])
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
        self.window.set_status(f"{len(exits)} exit(s) taken from the selection. Press Check.", "ok")

    def _show_exit_summary(self) -> None:
        doors = sum(1 for e in self.exits if e["type"] == "Door")
        zones = len(self.exits) - doors
        self.exit_summary.configure(text=f"Picked: {doors} door(s), {zones} zone(s)." if self.exits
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
        result = []
        for element_id, detail in zip(ids, details):
            if "error" not in detail:
                result.append({**detail, "elementId": element_id["elementId"]})
        return result

    @staticmethod
    def _symbol_outlines(elements: list[dict]) -> list:
        outlines = []
        for chunk in batched([{"elementId": e["elementId"]} for e in elements]):
            items = run_tapir("GetDrawingPrimitivesOfElements", {"elements": chunk}).get(
                "drawingPrimitivesOfElements", [])
            for item in items:
                if isinstance(item, dict) and "error" not in item:
                    outline = outline_from_primitives(item.get("primitives"))
                    if outline is not None:
                        outlines.append(outline)
        return outlines

    def _read_plan(self, settings: dict) -> dict:
        floor = settings["floorIndex"]
        status = self.window.set_status
        notes = []

        status("Reading the zones...")
        zones = []
        for detail in self._on_story("Zone", floor, ["details"]):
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
            opening = wall.opening(float(d["centerOffset"]), float(d.get("width") or 0.0)) \
                if wall is not None and "centerOffset" in d else None
            if opening is None:
                skipped_doors += 1
                continue
            openings[detail["elementId"]["guid"]] = {
                "polygon": opening, "label": detail.get("id") or "Door",
                # the route ends at the face of the wall
                "exit": wall.opening(float(d["centerOffset"]), float(d.get("width") or 0.0), 0.0)}
        if skipped_doors:
            notes.append(f"{skipped_doors} door(s) not in a straight wall are not walked through")

        if settings["objectsBlock"]:
            status("Reading the objects...")
            try:
                solids += self._symbol_outlines(self._on_story("Object", floor, []))
            except ArchicadError as e:
                notes.append(f"objects not read ({e}); is the floor plan the current window?")

        door_space = unary_union([o["polygon"] for o in openings.values()]) if openings else Polygon()
        obstacles = unary_union(solids).difference(door_space) if solids else Polygon()
        if settings["walkOutsideZones"]:
            everything = unary_union([z["polygon"] for z in zones] + solids + [door_space])
            if everything.is_empty:
                walkable = Polygon()
            else:
                x0, y0, x1, y1 = everything.bounds
                walkable = box(x0 - 2.0, y0 - 2.0, x1 + 2.0, y1 + 2.0)
        else:
            walkable = unary_union([z["polygon"] for z in zones] + [door_space])
        free = walkable.difference(obstacles) if not obstacles.is_empty else walkable
        free = unary_union([p for p in polygons_of(without_slits(free)) if p.area > MIN_AREA])

        status("Finding the exits...")
        exits = []
        exit_guids = set()
        stored = {e["guid"]: e for e in self.exits}
        missing = 0
        for guid, exit_ in stored.items():
            if exit_["type"] == "Door":
                if guid in openings:
                    exits.append((openings[guid]["label"], openings[guid]["exit"]))
                    exit_guids.add(guid)
                else:
                    missing += 1
            else:
                zone = next((z for z in zones if z["elementId"]["guid"] == guid), None)
                if zone is not None:
                    exits.append((f"{zone['number']} {zone['name']}".strip() or "Zone", zone["polygon"]))
                    exit_guids.add(guid)
                else:
                    missing += 1
        if missing:
            notes.append(f"{missing} picked exit(s) are not on this story or not in a straight wall")
        for zone in zones:
            name = zone["name"].lower()
            if zone["elementId"]["guid"] not in exit_guids and any(t in name for t in settings["exitZoneTexts"]):
                exits.append((f"{zone['number']} {zone['name']}".strip(), zone["polygon"]))
                exit_guids.add(zone["elementId"]["guid"])
        if settings["stairsAreExits"]:
            unread = 0
            for detail in self._on_story("Stair", floor, ["id", "details", "floorPlanPolygons"]):
                body = stair_outline(detail) or element_polygons(detail)
                if body is None:  # a Tapir that does not give the boundary lines of a stair
                    try:
                        body = next(iter(self._symbol_outlines([detail])), None)
                    except ArchicadError as e:
                        print(f"The outline of a stair cannot be read: {e}")
                if body is None:
                    unread += 1
                else:
                    exits.append((detail.get("id") or "Stair", body.buffer(0.05).buffer(-0.05)))
                    exit_guids.add(detail["elementId"]["guid"])
            if unread:
                notes.append(f"{unread} stair(s) have no outline on the floor plan and do not count as exits")
        return {"zones": zones, "free": free, "exits": exits, "exitGuids": exit_guids, "notes": notes,
                "walls": len(walls)}

    # ---- checking ----

    def check(self) -> bool:
        settings = self._read_settings()
        if settings is None:
            return False
        self.save_settings()
        with self.window.busy("Reading the plan..."):
            plan = self._read_plan(settings)
            zones, free, exits = plan["zones"], plan["free"], plan["exits"]
            if not zones:
                self._clear_result()
                self.window.set_status("There is no zone on this story. Each room needs a zone.", "warning")
                return False
            if not exits:
                self._clear_result()
                self.window.set_status("There is no exit on this story: pick exit doors or zones, give a zone name, "
                                       "or tick Stairs of the story.", "warning")
                return False
            if free.is_empty:
                self._clear_result()
                self.window.set_status("No walkable floor was found on this story.", "warning")
                return False

            self.window.set_status("Finding the shortest routes...")
            router = Router(free, exits, progress=self.window.set_status)
            if not router.reached_exits:
                self._clear_result()
                self.window.set_status("No exit touches the walkable floor: an exit must be a door in a wall of a zone, "
                                       "or a zone or stair on this story.", "warning")
                return False
            rows = []
            for number, zone in enumerate(zones, start=1):
                self.window.set_status(f"Measuring the zones... {number} / {len(zones)}")
                rows.append(self._measure(zone, router, plan, settings))

        order = {OVER: 0, NO_ROUTE: 1, WITHIN: 2, EXIT: 3}
        self.rows = sorted(rows, key=lambda r: (order[r["status"]], -(r["distance"] or 0.0)))
        self.result = {"floorIndex": settings["floorIndex"], "unit": settings["unit"], "exitGuids": plan["exitGuids"]}
        self._show_rows()
        self._highlight()
        counts = {status: sum(1 for r in self.rows if r["status"] == status) for status in order}
        message = (f"{len(zones)} zone(s): {counts[OVER]} over the limit, {counts[WITHIN]} within it, "
                   f"{counts[NO_ROUTE]} without a route, {counts[EXIT]} exit zone(s).")
        dead_ends = sum(1 for r in self.rows if r.get("deadEnd"))
        if settings["deadEndLimit"] is not None:
            message += f" {dead_ends} with a one-way distance over its limit."
        if plan["notes"]:
            message += " Note: " + "; ".join(plan["notes"]) + "."
        self.window.set_status(message, "warning" if counts[OVER] or counts[NO_ROUTE] or dead_ends else "ok")
        return True

    @staticmethod
    def _measure(zone: dict, router: Router, plan: dict, settings: dict) -> dict:
        row = {"elementId": zone["elementId"], "number": zone["number"], "name": zone["name"], "distance": None,
               "exit": "", "oneWay": None, "deadEnd": False, "path": None, "status": NO_ROUTE, "result": "",
               "limit": settings["limit"]}
        if zone["elementId"]["guid"] in plan["exitGuids"]:
            row.update(status=EXIT, result="An exit itself.")
            return row
        region = unary_union(polygons_of(zone["polygon"].intersection(router.free)))
        points = search_points(region, router.free) if not region.is_empty else []
        if not points:
            row["result"] = "No walkable floor in the zone."
            return row
        routes = [(point, router.route(point)) for point in points]
        reached = [(point, found) for point, found in routes if found is not None]
        unreachable = len(routes) - len(reached)
        if not reached:
            row["result"] = "No route to an exit: is there a door into the zone?"
            return row
        point, found = farthest_point(reached, region, router)
        row.update(distance=found[0], exit=router.exit_labels[found[1]], path=found[2])
        over = found[0] > settings["limit"] + 1e-6
        row["status"] = OVER if over else WITHIN
        notes = []
        if settings["deadEndLimit"] is not None:
            row["oneWay"] = router.one_way(point, found)
            row["deadEnd"] = row["oneWay"] > settings["deadEndLimit"] + 1e-6
            if row["deadEnd"]:
                notes.append("One-way distance over its limit.")
        if unreachable:
            notes.append(f"Part of the zone has no route ({unreachable} of {len(points)} points).")
        row["result"] = " ".join(notes)
        return row

    def _clear_result(self) -> None:
        self.rows = []
        self.result = None
        self._show_rows()
        run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})

    # ---- showing ----

    def _show_rows(self) -> None:
        unit = self._unit()
        self.tree.delete(*self.tree.get_children())
        tags = {OVER: "over", WITHIN: "within", NO_ROUTE: "none", EXIT: "exit"}
        for index, row in enumerate(self.rows):
            result = row["status"] + (f". {row['result']}" if row["result"] else "")
            self.tree.insert("", "end", iid=str(index), tags=(tags[row["status"]],), values=(
                row["number"], row["name"], fmt_length(row["distance"], unit), row["exit"],
                fmt_length(row["limit"], unit), fmt_length(row["oneWay"], unit), result))
        self.summary.configure(text="Red: over the limit, green: within it, orange: no route; exits in blue. "
                                    "Double-click a row to select the zone in Archicad." if self.rows
                               else "Nothing to list.")

    def _highlight(self) -> None:
        colors = {OVER: OVER_COLOR, WITHIN: WITHIN_COLOR, NO_ROUTE: NO_ROUTE_COLOR, EXIT: EXIT_COLOR}
        elements, highlighted = [], []
        for row in self.rows:
            elements.append({"elementId": row["elementId"]})
            highlighted.append(colors[row["status"]])
        zone_guids = {r["elementId"]["guid"] for r in self.rows}
        for guid in sorted((self.result or {}).get("exitGuids", set()) - zone_guids):
            elements.append({"elementId": {"guid": guid}})
            highlighted.append(EXIT_COLOR)
        run_tapir("HighlightElements", {"elements": elements, "highlightedColors": highlighted,
                                        "nonHighlightedColor": DIMMED_COLOR})

    def select_rows(self) -> None:
        rows = [self.rows[int(i)] for i in self.tree.selection()]
        if not rows:
            self.window.set_status("Pick one or more rows of the list first.", "warning")
            return
        select_elements([{"elementId": r["elementId"]} for r in rows])
        self.window.set_status(f"Selected {len(rows)} zone(s) in Archicad.", "ok")

    def clear_highlight(self) -> None:
        run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
        self.window.set_status("The highlight is cleared.")

    # ---- export ----

    def export(self) -> None:
        if not self.rows:
            self.window.set_status("Press Check first; there is nothing to export yet.", "warning")
            return
        stamp = time.strftime("%Y-%m-%d %H%M")
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the travel distances",
                                            initialfile=f"Escape travel distances {stamp}.xlsx",
                                            defaultextension=".xlsx", filetypes=FILE_TYPES)
        if not path:
            return
        unit = self._unit()
        story = self.story_names.get(self.result["floorIndex"], str(self.result["floorIndex"]))

        def number(value):
            return "" if value is None else round(to_unit(value, unit), 2)

        headers = ["Story", "Zone number", "Zone name", f"Distance ({unit})", "Exit used", f"Limit ({unit})",
                   f"One-way distance ({unit})", "Result", "Notes", "Zone GUID"]
        rows = [[story, r["number"], r["name"], number(r["distance"]), r["exit"], number(r["limit"]),
                 number(r["oneWay"]), r["status"], r["result"], r["elementId"]["guid"]] for r in self.rows]
        try:
            write_table(path, headers, rows, "Travel distances")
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
        for kind in ("PolyLine", "Text"):
            for detail in self._on_story(kind, floor, ["layerIndex"]):
                if int(detail.get("layerIndex", -1)) == layer_index:
                    found.append({"elementId": detail["elementId"], "type": kind})
        return found

    @staticmethod
    def _pen(text: str) -> int | None:
        value = parse_number(text)
        return int(value) if value is not None and 1 <= value <= 255 and value == int(value) else None

    def draw(self) -> None:
        if not self.result:
            self.window.set_status("Press Check first.", "warning")
            return
        routes = [r for r in self.rows if r["path"]]
        if not routes:
            self.window.set_status("There is no route to draw.", "warning")
            return
        name = self.layer.get().strip()
        if not name:
            self.window.set_status("Give the layer to draw the routes on.", "warning")
            return
        for var, label in ((self.pen_within, "within the limit"), (self.pen_over, "over the limit")):
            if var.get().strip() and self._pen(var.get()) is None:
                self.window.set_status(f"The pen {label} must be a whole number from 1 to 255, or empty.", "warning")
                return
        height = parse_number(self.text_height.get())
        if height is None or height <= 0:
            self.window.set_status("The text height must be a positive number of millimetres.", "warning")
            return
        self.save_settings()
        floor = self.result["floorIndex"]
        unit = self._unit()
        story = self.story_names.get(floor, str(floor))
        old = self._on_layer(floor, self.layers[name]) if name in self.layers else []
        message = f"Draw {len(routes)} route(s) with their lengths on the layer {name} of {story}?"
        if name not in self.layers:
            message += f"\n\nThe layer {name} is created."
        if old:
            polylines = sum(1 for o in old if o["type"] == "PolyLine")
            message += (f"\n\nFirst the {polylines} polyline(s) and {len(old) - polylines} text(s) already on that layer "
                        "of that story are deleted.")
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message):
            return

        with self.window.busy(f"Drawing {len(routes)} route(s)..."):
            layer_index = self._layer_index(name)
            if layer_index is None:
                self.window.set_status(f"The layer {name} cannot be found or created.", "error")
                return
            failed_deletions = []
            if old:
                deleted = run_tapir("DeleteElements", {"elements": [{"elementId": o["elementId"]} for o in old]})
                failed_deletions = [r for r in deleted.get("executionResults", []) if not r.get("success", True)]
                if failed_deletions:
                    print(f"{len(failed_deletions)} old element(s) were not deleted: {failed_deletions[:3]}")
            polylines, texts = [], []
            for row in routes:
                pen = self._pen(self.pen_over.get() if row["status"] == OVER else self.pen_within.get())
                points = [row["path"][0]]
                for p in row["path"][1:]:
                    if math.dist(p, points[-1]) > 2e-3:  # Archicad takes closer points for the same one
                        points.append(p)
                if len(points) < 2:
                    continue
                polyline = {"coordinates": [{"x": x, "y": y} for x, y in points], "floorInd": floor,
                            "layerIndex": layer_index}
                if pen is not None:
                    polyline["linePenIndex"] = pen
                polylines.append(polyline)
                text = {"coordinate": {"x": points[0][0], "y": points[0][1], "z": 0.0}, "floorIndex": floor,
                        "layerIndex": layer_index, "height": height,
                        "text": f"{fmt_length(row['distance'], unit)} {row['number']}".strip()}
                if pen is not None:
                    text["pen"] = pen
                texts.append(text)
            if not polylines:
                self.window.set_status("There is no route long enough to draw.", "warning")
                return
            made = run_tapir("CreatePolylines", {"polylinesData": polylines}).get("elements", [])
            made_texts = run_tapir("CreateTexts", {"textsData": texts}).get("elements", [])
        failed = [e for e in made + made_texts if isinstance(e, dict) and "error" in e]
        for item in failed[:5]:
            print(f"Not drawn: {item['error'].get('message', item['error'])}")
        drawn = sum(1 for e in made if isinstance(e, dict) and "error" not in e)
        if failed:
            self.window.set_status(f"Drew {drawn} of {len(polylines)} route(s); {len(failed)} element(s) failed (see "
                                   "the palette's output). The floor plan must be the current window and the layer "
                                   "unlocked.", "warning")
        elif failed_deletions:
            self.window.set_status(f"Drew {drawn} route(s), but {len(failed_deletions)} old element(s) on the layer "
                                   f"{name} could not be deleted (see the palette's output).", "warning")
        else:
            self.window.set_status(f"Drew {drawn} route(s) on the layer {name} of {story}.", "ok")

    # ---- closing ----

    def close(self) -> None:
        self.save_settings()
        self.clear_highlight()

    def run(self) -> None:
        self.window.run(on_start=self.load, on_close=self.close)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    EscapeTravelDistances().run()
