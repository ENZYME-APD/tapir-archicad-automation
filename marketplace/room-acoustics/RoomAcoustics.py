# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = [
#     "numpy>=1.26,<3",
#     "scipy>=1.11,<2",
#     "pyroomacoustics>=0.7.3,<1",
# ]
# ///

# /// tapir
# category = "zones-areas"
# archicad-versions = [28, 29, 30]
# min-tapir-version = "1.8.0"
# changes = "model"
# ///

"""
Room Acoustics

Works out the reverberation time and the speech clarity of the rooms (zones) you select, or of every
zone on a story. A design-stage estimate, not an acoustician's report.

How it works:
- the surfaces of a room are the zone's boundaries as Archicad finds them (GetZoneBoundaries: the
  faces of the zone's 3D body that touch a wall, slab, roof, column, ...). The material facing the
  room is the surface attribute of the touching face of that element's 3D model (Get3DGeometryOfElements),
  so overridden surfaces and the skins of composites count as they show in 3D. The doors and windows
  in the walls around the room are surfaces of their own (width x height). What is left of the zone's
  surface with no element at all (an open side, a virtual boundary) is an "open boundary";
- each surface gets the absorption coefficients (125 to 4000 Hz) of the first row of the material
  table whose words are part of its material's name. The table's defaults are read from the material
  database of pyroomacoustics; you can edit it and save it next to the project. Materials no row
  matches are listed and absorb nothing in the calculation (the room is marked);
- per room and octave band: the reverberation time by Sabine and by Eyring, with air absorption, and,
  for convex rooms not too large, a simulation of the room with pyroomacoustics (image sources and
  ray tracing) giving the reverberation time of the simulated impulse response (T20) and the speech
  measures C50 and D50 between a source at the room's centre and a listener 2/3 of the way to its far side;
- each room is compared with the target of its name or zone category; rooms outside it are
  highlighted (too reverberant red, too dead blue, on target green), with the area of a chosen
  ceiling tile that brings a too reverberant room onto its target;
- the results go to an Excel workbook or a CSV file, and the reverberation time (the mean of 500 and
  1000 Hz) into a zone property you pick, in one Undo step.

The settings are saved in Documents/Tapir/RoomAcoustics.json, the material table also next to the
project when you save it there.
"""

import copy
import json
import math
import re
import sys
import time
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, ttk

try:
    from utilities.archicad import ArchicadError, batched, get_details_of_elements, get_story_names, item_errors, \
        run_tapir, select_elements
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
    import numpy as np
    import pyroomacoustics as pra
    from scipy import signal
except ImportError as error:  # no wheel of pyroomacoustics for this computer
    np = pra = signal = None
    SIMULATION_ERROR = str(error)
else:
    SIMULATION_ERROR = ""

SCRIPT_NAME = "Room Acoustics"
DISCLAIMER = "A design-stage estimate, not an acoustician's report."
BANDS = [125, 250, 500, 1000, 2000, 4000]
# the bands whose mean is a room's single reverberation time (as DIN 18041 and most school rules judge it)
MEAN_BANDS = (500, 1000)
SABINE = 0.161  # s/m: 24 ln(10) / c at 20 degrees C
# the attenuation of sound in air at 20 degrees C and 50 % relative humidity (ISO 9613-1), dB per km, and the
# energy attenuation coefficient m in 1/m that Sabine's and Eyring's formulas take as 4 m V
AIR_DB_PER_KM = [0.45, 1.32, 2.73, 4.66, 9.86, 29.4]
AIR_M = [a / (1000.0 * 10.0 * math.log10(math.e)) for a in AIR_DB_PER_KM]
EPSILON = 1e-9
PLANE_TOLERANCE = 0.02
BOUNDARY_TOLERANCE = 0.02
# an uncovered part of a zone's surface smaller than this share or this area is rounding, not an open side
OPEN_SHARE = 0.01
OPEN_MIN_AREA = 0.10
FS = 16000
MAX_ORDER = 3
DEFAULT_SCATTERING = 0.1
DIRECT_MARGIN_S = 0.0005
OPEN_KEY = "Open boundary (no element)"
UNMAPPED = "(not in the table)"
FACADE_KEY = "Facade glazing"  # a curtain wall part without a surface; not "curtain", which is a fabric in the table

STATUS_COLORS = {"high": (220, 50, 40), "low": (40, 110, 220), "ok": (40, 160, 70), "none": (160, 160, 160)}
STATUS_TEXT = {"high": "too reverberant", "low": "too dead", "ok": "on target", "none": "no target"}
DIMMED_COLOR = [200, 200, 200, 120]
METHODS = {"sabine": "Sabine", "eyring": "Eyring", "simulation": "Simulation"}

DEFAULT_TARGETS = "Classroom = 0.6 ± 0.1\nOffice = 0.6 - 0.8\nMeeting = 0.6 ± 0.1"
# people and furniture as an equivalent absorption area per m2 of floor, per band: rough values for a room
# with people seated about one per 2 m2 on light chairs. Replace them with the values of your standard.
DEFAULT_PEOPLE = [0.05, 0.10, 0.20, 0.30, 0.35, 0.35]

# The default material table: (name, the words that match a material's name, the pyroomacoustics materials to
# take the coefficients from, the first one the installed version has). The order matters: the first row whose
# word is part of a material's name counts, so "acoustic ceiling tile" comes before "tile" and "plasterboard"
# before "plaster".
DEFAULT_ROWS = [
    ("Acoustic ceiling tile",
     "acoustic; ceiling tile; ceiling - tile; mineral fibre; mineral fiber; fibreglass; fiberglass; absorber",
     ["ceiling_fissured_tile", "ceiling_perforated_gypsum_board", "ceiling_fibre_absorber"]),
    ("Carpet", "carpet", ["carpet_tufted_9.5mm", "carpet_cotton", "carpet_thin"]),
    ("Curtain", "curtain; drape; textile; fabric; velour",
     ["curtains_cotton_0.5", "curtains_densely_woven", "studio_curtains"]),
    ("Glass", "window; glass; glazing", ["glass_window", "glass_3mm"]),
    ("Wooden door", "door", ["wooden_door"]),
    ("Plasterboard", "plasterboard; gypsum board; gypsum; drywall", ["plasterboard"]),
    ("Wood", "wood; timber; parquet; floorboard; oak; pine; beech; plywood", ["wooden_lining", "wood_16mm", "wood_1.6cm"]),
    ("Linoleum", "lino; vinyl; pvc; rubber", ["linoleum_on_concrete"]),
    ("Ceramic tiles", "tile; ceramic; marble; stone; granite; terrazzo", ["ceramic_tiles", "marble_floor"]),
    ("Brickwork", "brick; masonry; block", ["brickwork", "brick_wall_rough"]),
    ("Concrete", "concrete", ["rough_concrete", "unpainted_concrete", "concrete_floor"]),
    ("Plaster", "plaster; paint; render; stucco", ["rough_lime_wash", "hard_surface"]),
    ("Hard surface", "metal; steel; aluminium; aluminum; corrugated", ["hard_surface"]),
]
OPEN_ROW = {"name": "Open boundary", "match": "open boundary", "coeffs": [1.0] * 6,
            "source": "sound leaving through an open side does not come back (absorption 1)"}


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


SETTINGS_FILE = settings_folder() / "RoomAcoustics.json"


# ---- acoustics, without Archicad ----

def mean_of_bands(values: list, bands=MEAN_BANDS) -> float | None:
    picked = [values[BANDS.index(b)] for b in bands]
    if any(v is None for v in picked):
        return None
    return sum(picked) / len(picked)


def sabine(volume: float, absorption: float, extra: float, air_m: float) -> float | None:
    """ T = 0.161 V / (A + A_objects + 4 m V). """
    total = absorption + extra + 4.0 * air_m * volume
    return SABINE * volume / total if total > EPSILON else None


def eyring(volume: float, surface: float, absorption: float, extra: float, air_m: float) -> float | None:
    """ T = 0.161 V / (-S ln(1 - A / S) + A_objects + 4 m V). """
    if surface <= EPSILON:
        return None
    mean_alpha = absorption / surface
    if mean_alpha >= 1.0 - EPSILON:
        return 0.0
    total = -surface * math.log(1.0 - mean_alpha) + extra + 4.0 * air_m * volume
    return SABINE * volume / total if total > EPSILON else None


def room_formulas(volume: float, surfaces: list[dict], floor_area: float, settings: dict) -> list[dict]:
    """ Per band: the absorption area of the surfaces (A), of people and furniture, the mean absorption
    coefficient and the reverberation times by Sabine and Eyring. surfaces: {"area", "coeffs" (None when
    unmapped)}. Unmapped surfaces count in the surface area S but absorb nothing. """
    surface = sum(s["area"] for s in surfaces)
    result = []
    for i, _band in enumerate(BANDS):
        absorption = sum(s["area"] * s["coeffs"][i] for s in surfaces if s["coeffs"] is not None)
        extra = floor_area * settings["people"][i] if settings["peopleOn"] else 0.0
        air_m = AIR_M[i] if settings["air"] else 0.0
        known = surface > EPSILON and volume > EPSILON
        result.append({
            "A": absorption, "extra": extra, "air": 4.0 * air_m * volume,
            "alpha": absorption / surface if surface > EPSILON else None,
            "sabine": sabine(volume, absorption, extra, air_m) if known else None,
            "eyring": eyring(volume, surface, absorption, extra, air_m) if known else None,
        })
    return result


def parse_number(text: str) -> float | None:
    try:
        return float(str(text).strip().replace(",", "."))
    except ValueError:
        return None


TARGET_PATTERN = re.compile(r"^\s*(?P<text>[^=]+?)\s*=\s*(?P<a>[0-9]+(?:[.,][0-9]+)?)\s*"
                            r"(?:(?P<op>±|\+/-|\+-|-|–|to)\s*(?P<b>[0-9]+(?:[.,][0-9]+)?))?\s*s?\s*$")


def parse_targets(text: str) -> tuple[list[dict], list[str]]:
    """ Lines "<text> = 0.6 ± 0.1" (a value and its tolerance) or "<text> = 0.6 - 0.8" (a range) or
    "<text> = 0.6" (no tolerance). Returns the rules and the lines that could not be read. """
    rules, bad = [], []
    for line in text.splitlines():
        if not line.strip() or line.strip().startswith("#"):
            continue
        match = TARGET_PATTERN.match(line)
        if not match:
            bad.append(line.strip())
            continue
        a = parse_number(match["a"])
        b = parse_number(match["b"]) if match["b"] else None
        op = match["op"]
        if op in ("±", "+/-", "+-"):
            low, high = a - b, a + b
        elif op is not None:
            low, high = min(a, b), max(a, b)
        else:
            low = high = a
        rules.append({"text": match["text"].strip(), "low": max(0.0, low), "high": high, "line": line.strip()})
    return rules, bad


def find_target(rules: list[dict], words: list[str]) -> dict | None:
    """ The first rule whose text is part of the zone's number, name or category. """
    haystack = [w.lower() for w in words if w]
    for rule in rules:
        needle = rule["text"].lower()
        if any(needle in w for w in haystack):
            return rule
    return None


def judge(value: float | None, rule: dict | None) -> str:
    if value is None or rule is None:
        return "none"
    if value > rule["high"] + EPSILON:
        return "high"
    if value < rule["low"] - EPSILON:
        return "low"
    return "ok"


def tile_area(volume: float, bands: list[dict], goal: float, tile: list[float],
              ceiling_alpha: list[float | None]) -> float | None:
    """ The area of ceiling tile that brings Sabine's reverberation time to goal at 500 and 1000 Hz (the
    larger of the two), when the tile replaces a ceiling of the given absorption coefficient. None when the
    tile absorbs no more than the ceiling it replaces. """
    needed = []
    for band in MEAN_BANDS:
        i = BANDS.index(band)
        b = bands[i]
        missing = SABINE * volume / goal - (b["A"] + b["extra"] + b["air"])
        if missing <= 0:
            needed.append(0.0)
            continue
        gain = tile[i] - (ceiling_alpha[i] or 0.0)
        if gain <= 0.02:
            return None
        needed.append(missing / gain)
    return max(needed)


def match_row(key: str, rows: list[dict]) -> dict | None:
    name = key.lower()
    for row in rows:
        for word in str(row.get("match", "")).split(";"):
            word = word.strip().lower()
            if word and word in name:
                return row
    return None


# ---- geometry, without Archicad ----

def _xyz(point: dict) -> tuple[float, float, float]:
    return float(point["x"]), float(point["y"]), float(point.get("z", 0.0))


def newell(points) -> tuple[float, float, float]:
    """ Twice the vector area of a 3D polygon (its normal times twice its area). """
    nx = ny = nz = 0.0
    for i, p in enumerate(points):
        q = points[(i + 1) % len(points)]
        nx += (p[1] - q[1]) * (p[2] + q[2])
        ny += (p[2] - q[2]) * (p[0] + q[0])
        nz += (p[0] - q[0]) * (p[1] + q[1])
    return nx, ny, nz


def polygon_area_3d(points) -> float:
    nx, ny, nz = newell(points)
    return math.sqrt(nx * nx + ny * ny + nz * nz) / 2.0


def unit(v) -> tuple[float, float, float] | None:
    length = math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])
    return None if length < EPSILON else (v[0] / length, v[1] / length, v[2] / length)


def dot(a, b) -> float:
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def signed_area(points) -> float:
    return sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(points, points[1:] + points[:1])) / 2.0


def plan_centroid(points) -> tuple[float, float]:
    area = signed_area(points)
    if abs(area) < EPSILON:
        return sum(p[0] for p in points) / len(points), sum(p[1] for p in points) / len(points)
    cx = cy = 0.0
    for p, q in zip(points, points[1:] + points[:1]):
        cross = p[0] * q[1] - q[0] * p[1]
        cx += (p[0] + q[0]) * cross
        cy += (p[1] + q[1]) * cross
    return cx / (6.0 * area), cy / (6.0 * area)


def inside_2d(p, points) -> bool:
    result = False
    for a, b in zip(points, points[1:] + points[:1]):
        if (a[1] > p[1]) != (b[1] > p[1]):
            x = a[0] + (p[1] - a[1]) * (b[0] - a[0]) / (b[1] - a[1])
            if p[0] < x:
                result = not result
    return result


def is_convex(points) -> bool:
    sign = 0
    n = len(points)
    for i in range(n):
        a, b, c = points[i], points[(i + 1) % n], points[(i + 2) % n]
        cross = (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0])
        if abs(cross) < 1e-6:
            continue
        if sign == 0:
            sign = 1 if cross > 0 else -1
        elif (cross > 0) != (sign > 0):
            return False
    return True


def without_duplicates(points, tolerance: float = 1e-4) -> list:
    result = []
    for p in points:
        if not result or math.hypot(p[0] - result[-1][0], p[1] - result[-1][1]) > tolerance:
            result.append(p)
    if len(result) > 1 and math.hypot(result[0][0] - result[-1][0], result[0][1] - result[-1][1]) <= tolerance:
        result.pop()
    return result


def ring_points(coordinates, arcs) -> list[tuple[float, float]]:
    """ The corners of a plan outline, with points along its curved edges every 5 degrees (a round room has only two
    corners). An arc's angle is counterclockwise when positive. """
    corners = [_xyz(p)[:2] for p in coordinates or []]
    angles = {int(arc["begIndex"]): float(arc["arcAngle"]) for arc in arcs or []}
    result = []
    for i, a in enumerate(corners):
        result.append(a)
        b, angle = corners[(i + 1) % len(corners)], angles.get(i, 0.0)
        if abs(angle) < EPSILON or math.dist(a, b) < EPSILON:
            continue
        h = 0.5 / math.tan(angle / 2.0)
        cx, cy = (a[0] + b[0]) / 2.0 - (b[1] - a[1]) * h, (a[1] + b[1]) / 2.0 + (b[0] - a[0]) * h
        dx, dy = a[0] - cx, a[1] - cy
        steps = math.ceil(abs(angle) / math.radians(5.0))
        for t in (angle * k / steps for k in range(1, steps)):
            result.append((cx + dx * math.cos(t) - dy * math.sin(t), cy + dx * math.sin(t) + dy * math.cos(t)))
    return without_duplicates(result)


def body_measures(geometry: dict) -> tuple[float, float]:
    """ The volume and the surface area of an element's 3D bodies (Get3DGeometryOfElements), by the
    divergence theorem: V = 1/3 sum over the faces of (n . p) A. """
    volume = area = 0.0
    for body in geometry.get("bodies") or []:
        vertices = [_xyz(v) for v in body.get("vertices") or []]
        for polygon in body.get("polygons") or []:
            try:
                outer = [vertices[i] for i in polygon["vertexIds"]]
                holes = [[vertices[i] for i in h["vertexIds"]] for h in polygon.get("holes") or []]
            except (IndexError, KeyError, TypeError):
                continue
            n = newell(outer)
            normal = unit(n)
            if normal is None:
                continue
            net = polygon_area_3d(outer) - sum(polygon_area_3d(h) for h in holes)
            volume += dot(normal, outer[0]) * net / 3.0
            area += net
    return abs(volume), area


def element_faces(geometry: dict) -> list[dict]:
    """ The planar faces of an element's 3D model: {"normal", "offset", "points" (outer contour, 3D),
    "area", "surface" (the surface attribute's guid, or None)}. """
    faces = []
    for body in geometry.get("bodies") or []:
        vertices = [_xyz(v) for v in body.get("vertices") or []]
        for polygon in body.get("polygons") or []:
            try:
                outer = [vertices[i] for i in polygon["vertexIds"]]
            except (IndexError, KeyError, TypeError):
                continue
            normal = unit(newell(outer))
            if normal is None:
                continue
            faces.append({"normal": normal, "offset": dot(normal, outer[0]), "points": outer,
                          "area": polygon_area_3d(outer),
                          "surface": ((polygon.get("surfaceId") or {}).get("guid") or "").lower() or None})
    return faces


def _project(points, normal) -> list[tuple[float, float]]:
    """ The points in the plane of the axis the normal is least along (dropping its largest coordinate). """
    axis = max(range(3), key=lambda k: abs(normal[k]))
    keep = [k for k in range(3) if k != axis]
    return [(p[keep[0]], p[keep[1]]) for p in points]


def touching_face(points, faces: list[dict]) -> dict | None:
    """ The face of an element that a zone boundary polygon lies on: in the same plane (either side), and
    holding the most of the boundary's sample points (its centre and its corners pulled 20 % towards it). """
    normal = unit(newell(points))
    if normal is None or not faces:
        return None
    centre = tuple(sum(p[k] for p in points) / len(points) for k in range(3))
    samples = [centre] + [tuple(c + 0.8 * (p[k] - c) for k, c in enumerate(centre)) for p in points]
    best, best_score = None, (-1, -1.0)
    for face in faces:
        if abs(dot(face["normal"], normal)) < 0.985:
            continue
        if abs(dot(face["normal"], centre) - face["offset"]) > PLANE_TOLERANCE:
            continue
        outline = _project(face["points"], face["normal"])
        held = sum(1 for s in _project(samples, face["normal"]) if inside_2d(s, outline))
        score = (held, face["area"])
        if score > best_score:
            best, best_score = face, score
    return best


def boundary_kind(points, bottom: float, top: float) -> str:
    """ "floor", "ceiling" or "wall": a face leaning less than about 70 degrees from horizontal is a floor
    in the lower half of the room and a ceiling in the upper half. """
    normal = unit(newell(points))
    if normal is None:
        return "wall"
    if abs(normal[2]) < 0.35:
        return "wall"
    middle = sum(p[2] for p in points) / len(points)
    return "floor" if middle < (bottom + top) / 2.0 else "ceiling"


def boundary_segment(points, tolerance: float = BOUNDARY_TOLERANCE):
    """ The plan trace of a vertical boundary face (the two plan points farthest apart), and its height
    range; None for a face that is not vertical. """
    if len(points) < 3:
        return None
    zs = [p[2] for p in points]
    if max(zs) - min(zs) < tolerance:
        return None
    plan = [(p[0], p[1]) for p in points]
    best, a, b = -1.0, None, None
    for i, p in enumerate(plan):
        for q in plan[i + 1:]:
            d = math.hypot(q[0] - p[0], q[1] - p[1])
            if d > best:
                best, a, b = d, p, q
    if best < tolerance:
        return None
    return a, b, min(zs), max(zs)


def area_in_rectangle(points, x0: float, x1: float, y0: float, y1: float) -> float:
    """ The area of the part of a plane polygon inside a rectangle. """
    for axis, limit, sign in ((0, x0, 1.0), (0, x1, -1.0), (1, y0, 1.0), (1, y1, -1.0)):
        kept = []
        for p, q in zip(points, points[1:] + points[:1]):
            dp, dq = sign * (p[axis] - limit), sign * (q[axis] - limit)
            if dp >= 0:
                kept.append(p)
            if (dp >= 0) != (dq >= 0):
                t = dp / (dp - dq)
                kept.append((p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1])))
        points = kept
        if len(points) < 3:
            return 0.0
    return abs(signed_area(points))


def opening_overlap(segment, opening: dict, points: list) -> tuple[float, float]:
    """ The area of a door or window (its two plan side points along the wall, bottom and top) in front of
    a wall boundary face (segment: plan points a, b and its height range), when the opening lies on that
    face's line within its wall's thickness; and how much of it is inside the face's outline (points): the
    outline runs around a door that stands on the floor. """
    a, b, low, high = segment
    length = math.hypot(b[0] - a[0], b[1] - a[1])
    if length < EPSILON:
        return 0.0, 0.0
    ux, uy = (b[0] - a[0]) / length, (b[1] - a[1]) / length
    along = []
    for p in opening["points"]:
        dx, dy = p[0] - a[0], p[1] - a[1]
        if abs(dx * uy - dy * ux) > opening["thickness"] + BOUNDARY_TOLERANCE:
            return 0.0, 0.0
        along.append(dx * ux + dy * uy)
    x0, x1 = max(0.0, min(along)), min(length, max(along))
    y0, y1 = max(low, opening["bottom"]), min(high, opening["top"])
    if x1 <= x0 or y1 <= y0:
        return 0.0, 0.0
    face = [((p[0] - a[0]) * ux + (p[1] - a[1]) * uy, p[2]) for p in points]
    return (x1 - x0) * (y1 - y0), area_in_rectangle(face, x0, x1, y0, y1)


def area_beside(zone_segment, element_segment) -> float:
    """ How much of a vertical face of a zone (its boundary_segment) lies against a vertical face of an element. """
    a, b, low, high = zone_segment
    c, d, element_low, element_high = element_segment
    length = math.hypot(b[0] - a[0], b[1] - a[1])
    ux, uy = (b[0] - a[0]) / length, (b[1] - a[1]) / length
    along = [(p[0] - a[0]) * ux + (p[1] - a[1]) * uy for p in (c, d)]
    off = [abs((p[0] - a[0]) * uy - (p[1] - a[1]) * ux) for p in (c, d)]
    if max(off) > PLANE_TOLERANCE * 2 or abs(along[1] - along[0]) < 0.98 * math.hypot(d[0] - c[0], d[1] - c[1]):
        return 0.0
    width = min(length, max(along)) - max(0.0, min(along))
    height = min(high, element_high) - max(low, element_low)
    return width * height if width > 0 and height > 0 else 0.0


def door_window_points(owner_beg, owner_end, center_offset: float, width: float) -> list[tuple[float, float]]:
    """ The plan points of the two sides of a door or window: its centre is centerOffset along the owner
    wall's reference line from its beg point, and it is width wide along the wall. """
    length = math.hypot(owner_end[0] - owner_beg[0], owner_end[1] - owner_beg[1])
    if length < EPSILON:
        return []
    ux, uy = (owner_end[0] - owner_beg[0]) / length, (owner_end[1] - owner_beg[1]) / length
    cx, cy = owner_beg[0] + ux * center_offset, owner_beg[1] + uy * center_offset
    return [(cx - ux * width / 2, cy - uy * width / 2), (cx + ux * width / 2, cy + uy * width / 2)]


def listener_point(outline, centre, fraction: float) -> tuple[float, float]:
    """ The point fraction of the way from the centre to the outline's corner farthest from it. """
    far = max(outline, key=lambda p: math.hypot(p[0] - centre[0], p[1] - centre[1]))
    return centre[0] + fraction * (far[0] - centre[0]), centre[1] + fraction * (far[1] - centre[1])


# ---- the simulation (pyroomacoustics) ----

def material_coefficients(name: str) -> tuple[list[float], str] | None:
    """ The absorption coefficients of a material of pyroomacoustics' database at BANDS (interpolated
    on a log frequency axis where the database has other bands), and its description. """
    if pra is None:
        return None
    try:
        material = pra.Material(name)
        absorption = material.energy_absorption
        freqs = [float(f) for f in absorption["center_freqs"]]
        coeffs = [float(c) for c in absorption["coeffs"]]
    except Exception:  # noqa: BLE001 - a name the installed database does not have
        return None
    if not freqs or len(freqs) != len(coeffs):
        return None
    table = getattr(getattr(pra, "parameters", None), "materials_absorption_table", None)
    entry = table.get(name) if isinstance(table, dict) else None
    description = str(entry.get("description", "")) if isinstance(entry, dict) else ""
    result = []
    for band in BANDS:
        if band <= freqs[0]:
            result.append(coeffs[0])
        elif band >= freqs[-1]:
            result.append(coeffs[-1])
        else:
            for f0, f1, c0, c1 in zip(freqs, freqs[1:], coeffs, coeffs[1:]):
                if f0 <= band <= f1:
                    t = math.log(band / f0) / math.log(f1 / f0)
                    result.append(c0 + t * (c1 - c0))
                    break
    return [round(min(1.0, max(0.0, c)), 3) for c in result], description


def default_rows() -> tuple[list[dict], list[str]]:
    """ The default material table from pyroomacoustics' database, and the rows it could not fill. """
    rows, missing = [], []
    version = getattr(pra, "__version__", "") if pra is not None else ""
    for name, match, candidates in DEFAULT_ROWS:
        for candidate in candidates:
            found = material_coefficients(candidate)
            if found is not None:
                coeffs, description = found
                source = f"pyroomacoustics {version}: {candidate}" + (f" ({description})" if description else "")
                rows.append({"name": name, "match": match, "coeffs": coeffs, "source": source})
                break
        else:
            missing.append(name)
    rows.append(copy.deepcopy(OPEN_ROW))
    return rows, missing


def band_measures(h, fs: int) -> list[dict]:
    """ Per band of an impulse response: the reverberation time from the Schroeder decay between -5 and
    -25 dB (T20, or -5 to -20 dB, T15, when the decay is shorter), and C50 (dB) and D50, counted from the
    direct sound. """
    h = np.asarray(h, dtype=float)
    start = max(0, int(np.argmax(np.abs(h))) - int(DIRECT_MARGIN_S * fs))
    n50 = int(0.05 * fs)
    result = []
    for band in BANDS:
        high = min(band * math.sqrt(2.0), 0.45 * fs)
        sos = signal.butter(4, [band / math.sqrt(2.0), high], btype="bandpass", fs=fs, output="sos")
        hb = signal.sosfiltfilt(sos, h)[start:]
        energy = hb * hb
        total = float(energy.sum())
        item = {"rt": None, "c50": None, "d50": None}
        if total <= 0:
            result.append(item)
            continue
        early = float(energy[:n50].sum())
        late = total - early
        item["d50"] = early / total
        item["c50"] = 10.0 * math.log10(early / late) if late > 0 and early > 0 else None
        decay = np.cumsum(energy[::-1])[::-1]
        decay_db = 10.0 * np.log10(np.maximum(decay / decay[0], 1e-30))
        for low_db, high_db in ((-5.0, -25.0), (-5.0, -20.0)):
            below_low = np.nonzero(decay_db <= low_db)[0]
            below_high = np.nonzero(decay_db <= high_db)[0]
            if len(below_low) and len(below_high) and below_high[0] - below_low[0] > 10:
                i0, i1 = int(below_low[0]), int(below_high[0])
                t = np.arange(i0, i1) / fs
                slope = float(np.polyfit(t, decay_db[i0:i1], 1)[0])
                if slope < 0:
                    item["rt"] = -60.0 / slope
                break
        result.append(item)
    return result


def simulate_room(outline, height: float, wall_coeffs: list[list[float]], floor_coeffs: list[float],
                  ceiling_coeffs: list[float], source: tuple, listener: tuple, air: bool) -> list[dict]:
    """ Simulates a convex room (its plan outline counterclockwise, relative coordinates, and height) with
    image sources up to order 3 and ray tracing, and returns band_measures of the impulse response. """
    def material(coeffs):
        return pra.Material(energy_absorption={"coeffs": [min(0.99, max(0.01, c)) for c in coeffs],
                                               "center_freqs": BANDS}, scattering=DEFAULT_SCATTERING)

    corners = np.array(outline, dtype=float).T
    room = pra.Room.from_corners(corners, fs=FS, max_order=MAX_ORDER, materials=[material(c) for c in wall_coeffs],
                                 ray_tracing=True, air_absorption=air)
    room.extrude(height, materials={"floor": material(floor_coeffs), "ceiling": material(ceiling_coeffs)})
    room.set_ray_tracing()
    room.add_source(list(source))
    room.add_microphone(list(listener))
    room.compute_rir()
    return band_measures(room.rir[0][0], FS)


# ---- formatting ----

def fmt(value, digits: int = 2) -> str:
    return "" if value is None else f"{value:.{digits}f}"


def zone_label(zone: dict) -> str:
    return f"{zone['number']} {zone['name']}".strip() or "(no name)"


# ---- the window ----

class RoomAcousticsApp:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Reverberation time (Sabine, Eyring and a simulation) and speech clarity (C50, D50) of the selected "
            "zones, or of every zone on a story, from the surfaces around them. " + DISCLAIMER,
            min_width=980, min_height=680)
        self.saved = self._read_settings()
        self.rows: list[dict] = []
        self.rows_source = ""
        self.missing_defaults: list[str] = []
        self.rooms: list[dict] = []
        self.unmapped: dict[str, dict] = {}
        self.stories: dict[int, str] = {}
        self.properties: dict[str, dict] = {}
        self.project_name = "Untitled"
        self.project_folder: Path | None = None
        self._build()

    # -- settings --

    @staticmethod
    def _read_settings() -> dict:
        try:
            with open(SETTINGS_FILE, encoding="utf-8") as file:
                data = json.load(file)
        except (OSError, ValueError):
            return {}
        return data if isinstance(data, dict) else {}

    def _write_settings(self) -> None:
        data = {
            "scope": self.scope.get(), "targets": self.targets_text.get("1.0", "end").rstrip("\n"),
            "judgeBy": self.judge_by.get(), "air": self.air.get(), "peopleOn": self.people_on.get(),
            "people": [v.get() for v in self.people_vars], "simulate": self.simulate.get(),
            "sourceHeight": self.source_height.get(), "listenerHeight": self.listener_height.get(),
            "listenerFraction": self.listener_fraction.get(), "maxVolume": self.max_volume.get(),
            "tile": self.tile.get(), "property": self.property_name.get(), "materials": self.rows,
        }
        try:
            SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
            with open(SETTINGS_FILE, "w", encoding="utf-8") as file:
                json.dump(data, file, indent=1, ensure_ascii=False)
        except OSError as e:
            print(f"Cannot save {SETTINGS_FILE}: {e}")

    # -- layout --

    def _build(self) -> None:
        body = self.window.body
        body.rowconfigure(0, weight=1)
        self.notebook = ttk.Notebook(body)
        self.notebook.grid(row=0, column=0, sticky="nsew")
        rooms_tab = ttk.Frame(self.notebook, padding=8)
        materials_tab = ttk.Frame(self.notebook, padding=8)
        settings_tab = ttk.Frame(self.notebook, padding=8)
        self.notebook.add(rooms_tab, text="Rooms")
        self.notebook.add(materials_tab, text="Materials")
        self.notebook.add(settings_tab, text="Settings")
        self._build_rooms(rooms_tab)
        self._build_materials(materials_tab)
        self._build_settings(settings_tab)

        self.window.add_button("Clear highlight", self.clear_highlight)
        self.window.add_button("Write property...", self.write_property)
        self.window.add_button("Export...", self.export)
        self.window.add_button("Calculate", self.calculate, primary=True)

    def _build_rooms(self, tab: ttk.Frame) -> None:
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(2, weight=3)
        tab.rowconfigure(4, weight=2)
        scope = ttk.Frame(tab)
        scope.grid(row=0, column=0, sticky="ew")
        self.scope = tk.StringVar(value=self.saved.get("scope", "selection"))
        ttk.Radiobutton(scope, text="The selected zones", value="selection", variable=self.scope).pack(side="left")
        ttk.Radiobutton(scope, text="Every zone on the story", value="story", variable=self.scope).pack(
            side="left", padx=(16, 4))
        self.story = tk.StringVar()
        self.story_box = ttk.Combobox(scope, textvariable=self.story, state="readonly", width=28)
        self.story_box.pack(side="left")
        self.story_box.bind("<<ComboboxSelected>>", lambda _e: self.scope.set("story"))
        self.summary = ttk.Label(tab, text="Select zones in Archicad, or pick a story, and press Calculate.",
                                 justify="left")
        self.summary.grid(row=1, column=0, sticky="ew", pady=(8, 4))
        self.tab_width_bind = tab.bind("<Configure>", lambda e: self.summary.configure(
            wraplength=max(300, e.width - 20)))

        self.room_tree = make_tree(tab, [
            ("room", "Room", 190, "w"), ("story", "Story", 90, "w"), ("volume", "V m³", 60, "e"),
            ("floor", "Floor m²", 64, "e"), ("sabine", "T Sabine s", 72, "e"), ("eyring", "T Eyring s", 72, "e"),
            ("sim", "T sim. s", 64, "e"), ("c50", "C50 dB", 56, "e"), ("d50", "D50 %", 52, "e"),
            ("target", "Target s", 78, "e"), ("status", "Status", 100, "w"), ("tile", "Tile m²", 60, "e"),
            ("notes", "Notes", 260, "w")], height=9)
        self.room_tree.container.grid(row=2, column=0, sticky="nsew")
        self.room_tree.bind("<<TreeviewSelect>>", lambda _e: self._show_room())
        self.room_tree.bind("<Double-1>", lambda _e: self._select_in_archicad())
        for status, color in STATUS_COLORS.items():
            self.room_tree.tag_configure(status, foreground="#%02x%02x%02x" % color)
        ttk.Label(tab, text="Values are the mean of 500 and 1000 Hz. Double-click a room to select its zone in "
                            "Archicad; pick one to see its bands and surfaces below.",
                  style="Muted.TLabel").grid(row=3, column=0, sticky="w", pady=(2, 6))

        details = ttk.Frame(tab)
        details.grid(row=4, column=0, sticky="nsew")
        details.columnconfigure(0, weight=2)
        details.columnconfigure(1, weight=3)
        details.rowconfigure(0, weight=1)
        self.band_tree = make_tree(details, [
            ("band", "Band Hz", 60, "e"), ("A", "A m²", 60, "e"), ("alpha", "ᾱ", 48, "e"),
            ("sabine", "Sabine s", 62, "e"), ("eyring", "Eyring s", 62, "e"), ("sim", "Sim. s", 56, "e"),
            ("c50", "C50 dB", 56, "e"), ("d50", "D50 %", 52, "e")], height=7)
        self.band_tree.container.grid(row=0, column=0, sticky="nsew", padx=(0, 6))
        self.surface_tree = make_tree(details, [
            ("kind", "Surface", 70, "w"), ("element", "Element", 120, "w"), ("material", "Material", 170, "w"),
            ("row", "Table row", 120, "w"), ("area", "Area m²", 62, "e"), ("alpha", "α 500", 50, "e")], height=7)
        self.surface_tree.container.grid(row=0, column=1, sticky="nsew")

    def _build_materials(self, tab: ttk.Frame) -> None:
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=3)
        tab.rowconfigure(4, weight=2)
        self.materials_note = ttk.Label(tab, text="", justify="left")
        self.materials_note.grid(row=0, column=0, sticky="ew", pady=(0, 4))
        tab.bind("<Configure>", lambda e: self.materials_note.configure(wraplength=max(300, e.width - 20)))
        self.material_tree = make_tree(tab, [("name", "Name", 140, "w"), ("match", "Matches names containing", 230, "w")]
                                       + [(f"band{b}", f"{b}", 46, "e") for b in BANDS]
                                       + [("source", "Source", 260, "w")], height=10)
        self.material_tree.container.grid(row=1, column=0, sticky="nsew")
        self.material_tree.bind("<Double-1>", lambda _e: self._edit_row())
        buttons = ttk.Frame(tab)
        buttons.grid(row=2, column=0, sticky="w", pady=(6, 8))
        for text, command in (("Add...", self._add_row), ("Edit...", self._edit_row), ("Delete", self._delete_row),
                              ("Up", lambda: self._move_row(-1)), ("Down", lambda: self._move_row(1)),
                              ("Reset to defaults", self._reset_rows), ("Open...", self._open_rows),
                              ("Save next to the project", self._save_rows_with_project)):
            ttk.Button(buttons, text=text, command=self.window.guarded(command)).pack(side="left", padx=(0, 6))
        ttk.Label(tab, text="Materials no row matches (they absorb nothing in the calculation). Double-click one to "
                            "add a row for it.").grid(row=3, column=0, sticky="w")
        self.unmapped_tree = make_tree(tab, [("material", "Material", 300, "w"), ("area", "Area m²", 80, "e"),
                                             ("rooms", "Rooms", 360, "w")], height=6)
        self.unmapped_tree.container.grid(row=4, column=0, sticky="nsew", pady=(4, 0))
        self.unmapped_tree.bind("<Double-1>", lambda _e: self._add_row_for_unmapped())

    def _build_settings(self, tab: ttk.Frame) -> None:
        tab.columnconfigure(1, weight=1)
        s = self.saved
        ttk.Label(tab, text="Targets (one line per kind of room; the first line whose text is part of the zone's "
                            "number, name or zone category counts):").grid(row=0, column=0, columnspan=4, sticky="w")
        self.targets_text = tk.Text(tab, height=5, width=60, wrap="none")
        self.targets_text.grid(row=1, column=0, columnspan=4, sticky="ew", pady=(2, 2))
        self.targets_text.insert("1.0", s.get("targets", DEFAULT_TARGETS))
        ttk.Label(tab, text="e.g. Classroom = 0.6 ± 0.1   or   Office = 0.6 - 0.8   (seconds)",
                  style="Muted.TLabel").grid(row=2, column=0, columnspan=4, sticky="w", pady=(0, 8))

        row = 3
        ttk.Label(tab, text="Judge the rooms by").grid(row=row, column=0, sticky="w")
        self.judge_by = tk.StringVar(value=s.get("judgeBy", "Sabine"))
        ttk.Combobox(tab, textvariable=self.judge_by, values=list(METHODS.values()), state="readonly",
                     width=14).grid(row=row, column=1, sticky="w")
        row += 1
        self.air = tk.BooleanVar(value=bool(s.get("air", True)))
        ttk.Checkbutton(tab, text="Air absorption (20 °C, 50 % relative humidity)", variable=self.air).grid(
            row=row, column=0, columnspan=4, sticky="w", pady=(4, 0))
        row += 1
        self.people_on = tk.BooleanVar(value=bool(s.get("peopleOn", False)))
        ttk.Checkbutton(tab, text="People and furniture, m² of absorption per m² of floor (125 to 4000 Hz):",
                        variable=self.people_on).grid(row=row, column=0, columnspan=4, sticky="w", pady=(4, 0))
        row += 1
        people = ttk.Frame(tab)
        people.grid(row=row, column=0, columnspan=4, sticky="w", padx=(22, 0))
        saved_people = s.get("people") if isinstance(s.get("people"), list) and len(s["people"]) == 6 else \
            [str(v) for v in DEFAULT_PEOPLE]
        self.people_vars = []
        for i, band in enumerate(BANDS):
            ttk.Label(people, text=f"{band}").grid(row=0, column=i, padx=2)
            var = tk.StringVar(value=str(saved_people[i]))
            ttk.Entry(people, textvariable=var, width=6, justify="right").grid(row=1, column=i, padx=2)
            self.people_vars.append(var)
        row += 1
        ttk.Separator(tab).grid(row=row, column=0, columnspan=4, sticky="ew", pady=8)
        row += 1
        self.simulate = tk.BooleanVar(value=bool(s.get("simulate", True)))
        ttk.Checkbutton(tab, text="Simulate the convex rooms with pyroomacoustics (image sources and ray tracing)",
                        variable=self.simulate).grid(row=row, column=0, columnspan=4, sticky="w")
        if SIMULATION_ERROR:
            ttk.Label(tab, text=f"pyroomacoustics cannot be loaded here: {SIMULATION_ERROR}", foreground="#b00020").grid(
                row=row + 1, column=0, columnspan=4, sticky="w", padx=(22, 0))
        row += 2
        self.source_height = tk.StringVar(value=s.get("sourceHeight", "1.5"))
        self.listener_height = tk.StringVar(value=s.get("listenerHeight", "1.2"))
        self.listener_fraction = tk.StringVar(value=s.get("listenerFraction", "0.67"))
        self.max_volume = tk.StringVar(value=s.get("maxVolume", "2000"))
        for label, var, note in (
                ("Source height above the floor", self.source_height, "m, at the room's centre"),
                ("Listener height above the floor", self.listener_height, "m"),
                ("Listener, share of the way to the far side", self.listener_fraction,
                 "from the centre towards the corner farthest from it"),
                ("Largest room to simulate", self.max_volume, "m³")):
            ttk.Label(tab, text=label).grid(row=row, column=0, sticky="w", padx=(22, 8), pady=1)
            ttk.Entry(tab, textvariable=var, width=8, justify="right").grid(row=row, column=1, sticky="w")
            ttk.Label(tab, text=note, style="Muted.TLabel").grid(row=row, column=2, sticky="w", padx=6)
            row += 1
        ttk.Separator(tab).grid(row=row, column=0, columnspan=4, sticky="ew", pady=8)
        row += 1
        ttk.Label(tab, text="Ceiling tile for too reverberant rooms").grid(row=row, column=0, sticky="w")
        self.tile = tk.StringVar(value=s.get("tile", "Acoustic ceiling tile"))
        self.tile_box = ttk.Combobox(tab, textvariable=self.tile, state="readonly", width=30)
        self.tile_box.grid(row=row, column=1, sticky="w")
        row += 1
        ttk.Label(tab, text="Zone property for the reverberation time").grid(row=row, column=0, sticky="w", pady=(4, 0))
        self.property_name = tk.StringVar(value=s.get("property", ""))
        self.property_box = ttk.Combobox(tab, textvariable=self.property_name, state="readonly", width=50)
        self.property_box.grid(row=row, column=1, columnspan=2, sticky="w", pady=(4, 0))
        row += 1
        ttk.Label(tab, text="Write property... writes the judged reverberation time (mean of 500 and 1000 Hz, in s) "
                            "into it. Create a number or text property available for zones first.",
                  style="Muted.TLabel").grid(row=row, column=0, columnspan=4, sticky="w")

    # -- start --

    def load(self) -> None:
        with self.window.busy("Reading the project..."):
            try:
                project = run_tapir("GetProjectInfo")
            except ArchicadError:
                project = {}
            if not project.get("isUntitled", True):
                self.project_name = str(project.get("projectName") or "Untitled")
                location = str(project.get("projectLocation") or "")
                if location and not project.get("isTeamwork") and Path(location).parent.is_dir():
                    self.project_folder = Path(location).parent
            self.stories = get_story_names()
            names = [f"{index}: {name}" for index, name in sorted(self.stories.items())]
            self.story_box.configure(values=names)
            if names and not self.story.get():
                self.story.set(f"0: {self.stories[0]}" if 0 in self.stories else names[0])
            self._load_properties()
            self._load_rows()
        self._fill_materials()
        if SIMULATION_ERROR:
            self.window.set_status("pyroomacoustics cannot be loaded, so the rooms get the formulas only.", "warning")
        else:
            self.window.set_status("Select zones in Archicad, or pick a story, and press Calculate.")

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
        self.property_box.configure(values=[""] + sorted(self.properties, key=str.lower))
        if self.property_name.get() not in self.properties:
            self.property_name.set("")

    # -- the material table --

    def _project_rows_file(self) -> Path | None:
        if self.project_folder is None:
            return None
        name = re.sub(r"[^\w\- ]+", "_", self.project_name).strip() or "Untitled"
        return self.project_folder / f"{name} - Room Acoustics materials.json"

    @staticmethod
    def _valid_rows(data) -> list[dict] | None:
        rows = data.get("materials") if isinstance(data, dict) else data
        if not isinstance(rows, list):
            return None
        result = []
        for row in rows:
            if not isinstance(row, dict) or not isinstance(row.get("coeffs"), list) or len(row["coeffs"]) != 6:
                continue
            coeffs = [parse_number(c) for c in row["coeffs"]]
            if any(c is None or c < 0 or c > 1 for c in coeffs):
                continue
            result.append({"name": str(row.get("name", "")), "match": str(row.get("match", "")), "coeffs": coeffs,
                           "source": str(row.get("source", ""))})
        return result

    def _load_rows(self) -> None:
        project_file = self._project_rows_file()
        if project_file is not None and project_file.is_file():
            try:
                with open(project_file, encoding="utf-8") as file:
                    rows = self._valid_rows(json.load(file))
            except (OSError, ValueError) as e:
                print(f"Cannot read {project_file}: {e}")
                rows = None
            if rows is not None:
                self.rows, self.rows_source = rows, f"the project's table, {project_file.name}"
                return
        rows = self._valid_rows(self.saved.get("materials"))
        if rows:
            self.rows, self.rows_source = rows, "the table of your last run"
            return
        self.rows, self.missing_defaults = default_rows()
        self.rows_source = "the defaults"

    def _fill_materials(self) -> None:
        tree = self.material_tree
        tree.delete(*tree.get_children())
        for index, row in enumerate(self.rows):
            tree.insert("", "end", iid=str(index),
                        values=[row["name"], row["match"]] + [f"{c:.2f}" for c in row["coeffs"]] + [row["source"]])
        note = f"The table in use is {self.rows_source}. Each surface takes the first row with a word that is part " \
               "of its material's name (words separated by ;). Double-click a row to edit it."
        if self.missing_defaults:
            note += " The installed pyroomacoustics has no data for: " + ", ".join(self.missing_defaults) + "."
        if pra is None and self.rows_source == "the defaults":
            note += " Without pyroomacoustics the table has no defaults: add your materials."
        self.materials_note.configure(text=note)
        names = [row["name"] for row in self.rows if row["name"]]
        self.tile_box.configure(values=names)
        if self.tile.get() not in names:
            acoustic = [n for n in names if "acoustic" in n.lower()]
            self.tile.set(acoustic[0] if acoustic else (names[0] if names else ""))

    def _row_dialog(self, row: dict | None) -> dict | None:
        """ A small window to edit one row; returns the new row or None. """
        dialog = tk.Toplevel(self.window.root)
        dialog.title("Material row")
        dialog.transient(self.window.root)
        dialog.attributes("-topmost", True)
        frame = ttk.Frame(dialog, padding=12)
        frame.grid(sticky="nsew")
        row = row or {"name": "", "match": "", "coeffs": [0.0] * 6, "source": "your entry"}
        name = tk.StringVar(value=row["name"])
        match = tk.StringVar(value=row["match"])
        source = tk.StringVar(value=row["source"])
        coeffs = [tk.StringVar(value=f"{c:g}") for c in row["coeffs"]]
        ttk.Label(frame, text="Name").grid(row=0, column=0, sticky="w")
        ttk.Entry(frame, textvariable=name, width=40).grid(row=0, column=1, columnspan=6, sticky="ew", pady=2)
        ttk.Label(frame, text="Matches names containing").grid(row=1, column=0, sticky="w")
        ttk.Entry(frame, textvariable=match, width=40).grid(row=1, column=1, columnspan=6, sticky="ew", pady=2)
        ttk.Label(frame, text="Absorption coefficients").grid(row=3, column=0, sticky="w")
        for i, band in enumerate(BANDS):
            ttk.Label(frame, text=f"{band} Hz").grid(row=2, column=i + 1)
            ttk.Entry(frame, textvariable=coeffs[i], width=6, justify="right").grid(row=3, column=i + 1, padx=2)
        ttk.Label(frame, text="Source").grid(row=4, column=0, sticky="w")
        ttk.Entry(frame, textvariable=source, width=40).grid(row=4, column=1, columnspan=6, sticky="ew", pady=2)
        message = ttk.Label(frame, text="", foreground="#b00020")
        message.grid(row=5, column=0, columnspan=7, sticky="w")
        result = {}

        def ok():
            values = [parse_number(v.get()) for v in coeffs]
            if any(v is None or v < 0 or v > 1 for v in values):
                message.configure(text="Each coefficient is a number from 0 to 1.")
                return
            if not match.get().strip():
                message.configure(text="Give at least one word to match material names.")
                return
            result.update({"name": name.get().strip() or match.get().split(";")[0].strip(),
                           "match": match.get().strip(), "coeffs": values, "source": source.get().strip()})
            dialog.destroy()

        buttons = ttk.Frame(frame)
        buttons.grid(row=6, column=0, columnspan=7, sticky="e", pady=(8, 0))
        ttk.Button(buttons, text="Cancel", command=dialog.destroy).pack(side="right")
        ttk.Button(buttons, text="OK", command=ok, default="active").pack(side="right", padx=6)
        dialog.bind("<Return>", lambda _e: ok())
        dialog.bind("<Escape>", lambda _e: dialog.destroy())
        try:
            dialog.wait_visibility()
            dialog.grab_set()
        except tk.TclError:  # the window manager refused the grab: the dialog still works
            pass
        self.window.root.wait_window(dialog)
        return result or None

    def _selected_row(self) -> int | None:
        selection = self.material_tree.selection()
        return int(selection[0]) if selection else None

    def _rows_changed(self, select: int | None = None) -> None:
        self.rows_source = "the table as you edited it"
        self.missing_defaults = []
        self._fill_materials()
        if select is not None and 0 <= select < len(self.rows):
            self.material_tree.selection_set(str(select))
            self.material_tree.see(str(select))
        self._write_settings()

    def _add_row(self, prefill: dict | None = None) -> None:
        row = self._row_dialog(prefill)
        if row is None:
            return
        index = self._selected_row()
        index = len(self.rows) if index is None else index
        self.rows.insert(index, row)
        self._rows_changed(index)

    def _add_row_for_unmapped(self) -> None:
        selection = self.unmapped_tree.selection()
        if not selection:
            return
        key = self.unmapped_tree.item(selection[0], "values")[0]
        self.notebook.select(1)
        self.material_tree.selection_set(())
        row = self._row_dialog({"name": key, "match": key, "coeffs": [0.0] * 6, "source": "your entry"})
        if row is None:
            return
        # A row for one material goes first, before the broader rows that did not match it anyway.
        self.rows.insert(0, row)
        self._rows_changed(0)

    def _edit_row(self) -> None:
        index = self._selected_row()
        if index is None:
            self.window.set_status("Pick a row of the table first.", "warning")
            return
        row = self._row_dialog(self.rows[index])
        if row is not None:
            self.rows[index] = row
            self._rows_changed(index)

    def _delete_row(self) -> None:
        index = self._selected_row()
        if index is not None:
            del self.rows[index]
            self._rows_changed(min(index, len(self.rows) - 1))

    def _move_row(self, step: int) -> None:
        index = self._selected_row()
        if index is None or not 0 <= index + step < len(self.rows):
            return
        self.rows[index], self.rows[index + step] = self.rows[index + step], self.rows[index]
        self._rows_changed(index + step)

    def _reset_rows(self) -> None:
        if not self.window.ask_ok_cancel(SCRIPT_NAME, "Replace the table with the defaults? Your rows are lost "
                                                      "unless you saved them next to the project."):
            return
        self.rows, self.missing_defaults = default_rows()
        self.rows_source = "the defaults"
        self._fill_materials()
        self._write_settings()

    def _open_rows(self) -> None:
        path = filedialog.askopenfilename(parent=self.window.root, title="Open a material table",
                                          filetypes=[("Material table", "*.json")],
                                          initialdir=str(self.project_folder or settings_folder()))
        if not path:
            return
        try:
            with open(path, encoding="utf-8") as file:
                rows = self._valid_rows(json.load(file))
        except (OSError, ValueError) as e:
            self.window.set_status(f"Cannot read {path}: {e}", "error")
            return
        if not rows:
            self.window.set_status("That file holds no material rows.", "warning")
            return
        self.rows = rows
        self._rows_changed()
        self.rows_source = Path(path).name
        self._fill_materials()

    def _save_rows_with_project(self) -> None:
        path = self._project_rows_file()
        if path is None:
            path_text = filedialog.asksaveasfilename(
                parent=self.window.root, title="Save the material table", defaultextension=".json",
                filetypes=[("Material table", "*.json")], initialdir=str(settings_folder()),
                initialfile="Room Acoustics materials.json")
            if not path_text:
                return
            path = Path(path_text)
        try:
            with open(path, "w", encoding="utf-8") as file:
                json.dump({"materials": self.rows}, file, indent=1, ensure_ascii=False)
        except OSError as e:
            self.window.set_status(f"Cannot write {path}: {e}", "error")
            return
        self.rows_source = f"the project's table, {path.name}" if path == self._project_rows_file() else path.name
        self._fill_materials()
        self._write_settings()
        self.window.set_status(f"Saved the material table to {path}.", "ok")

    # -- reading the settings of the window --

    def _settings(self) -> dict | None:
        people = [parse_number(v.get()) for v in self.people_vars]
        if self.people_on.get() and any(p is None or p < 0 for p in people):
            self.notebook.select(2)
            self.window.set_status("The people and furniture values must be numbers of 0 or more.", "warning")
            return None
        numbers = {}
        for key, var, low in (("sourceHeight", self.source_height, 0.05), ("listenerHeight", self.listener_height, 0.05),
                              ("listenerFraction", self.listener_fraction, 0.0), ("maxVolume", self.max_volume, 1.0)):
            value = parse_number(var.get())
            if value is None or value < low or (key == "listenerFraction" and value >= 1.0):
                self.notebook.select(2)
                self.window.set_status(f"Check the simulation setting {var.get()!r}.", "warning")
                return None
            numbers[key] = value
        rules, bad = parse_targets(self.targets_text.get("1.0", "end"))
        if bad:
            self.notebook.select(2)
            self.window.set_status("Cannot read the target line: " + bad[0], "warning")
            return None
        method = {v: k for k, v in METHODS.items()}.get(self.judge_by.get(), "sabine")
        return {"people": [p or 0.0 for p in people], "peopleOn": self.people_on.get(), "air": self.air.get(),
                "simulate": self.simulate.get() and pra is not None, "rules": rules, "judgeBy": method, **numbers}

    # -- reading the model --

    def _zone_ids(self) -> list[dict]:
        if self.scope.get() == "selection":
            selected = run_tapir("GetSelectedElements").get("elements", [])
            types = get_details_of_elements(selected, ["type"]) if selected else []
            return [e for e, t in zip(selected, types) if t.get("type") == "Zone"]
        text = self.story.get()
        if not text:
            return []
        floor = int(text.split(":")[0])
        ids = run_tapir("GetElementsByType", {"elementType": "Zone"}).get("elements", [])
        floors = get_details_of_elements(ids, ["floorIndex"]) if ids else []
        return [i for i, d in zip(ids, floors) if "error" not in d and int(d.get("floorIndex", -999)) == floor]

    @staticmethod
    def _attribute_names(attribute_type: str) -> dict[str, str]:
        names = {}
        try:
            for attribute in run_tapir("GetAttributesByType", {"attributeType": attribute_type}).get("attributes", []):
                if "attributeId" in attribute:
                    names[attribute["attributeId"]["guid"].lower()] = str(attribute.get("name") or "")
        except ArchicadError as e:
            print(f"Cannot read the {attribute_type} attributes: {e}")
        return names

    @staticmethod
    def _geometries(elements: list[dict]) -> list[dict]:
        result = []
        for chunk in batched(elements, 50):
            result += run_tapir("Get3DGeometryOfElements", {"elements": chunk}).get("geometries3D", [])
        return result

    @staticmethod
    def _openings() -> list[dict]:
        """ The doors and windows in straight walls: their owner wall, the plan points of their sides, their
        bottom and top (absolute heights), the thickness of their wall, and the name the table matches. """
        items = []
        for kind in ("Door", "Window"):
            try:
                ids = run_tapir("GetElementsByType", {"elementType": kind}).get("elements", [])
            except ArchicadError as e:
                print(f"The {kind.lower()}s cannot be read: {e}")
                continue
            details = get_details_of_elements(ids, ["id", "details"]) if ids else []
            items += [(kind, i, d) for i, d in zip(ids, details) if "error" not in d]
        owner_guids = sorted({str(((d.get("details") or {}).get("ownerElementId") or {}).get("guid", "")).lower()
                              for _, _, d in items} - {""})
        owner_details = get_details_of_elements([{"elementId": {"guid": g}} for g in owner_guids], ["details"]) \
            if owner_guids else []
        owners = {g: o.get("details") or {} for g, o in zip(owner_guids, owner_details) if "error" not in o}
        openings = []
        for kind, element_id, detail in items:
            d = detail.get("details") or {}
            owner_guid = str((d.get("ownerElementId") or {}).get("guid", "")).lower()
            owner = owners.get(owner_guid)
            try:
                width, height = float(d["width"]), float(d["height"])
                points = door_window_points(_xyz(owner["begCoordinate"])[:2], _xyz(owner["endCoordinate"])[:2],
                                            float(d["centerOffset"]), width)
                bottom = float(owner["zCoordinate"]) + float(d.get("sillHeight", 0.0))
                thickness = max(float(owner.get("begThickness") or 0.0), float(owner.get("endThickness") or 0.0))
            except (KeyError, TypeError, ValueError):
                continue
            if not points or owner.get("geometryType", "Straight") != "Straight" or \
                    abs(float(owner.get("arcAngle") or 0.0)) > 1e-6:
                continue
            library_part = (d.get("libPart") or {}).get("name", "")
            openings.append({"guid": element_id["elementId"]["guid"].lower(), "kind": kind, "owner": owner_guid,
                             "points": points, "bottom": bottom, "top": bottom + height, "thickness": thickness,
                             "key": f"{kind}: {library_part}" if library_part else kind,
                             "label": str(detail.get("id", "") or "") or kind})
        return openings

    def _read_rooms(self, zone_ids: list[dict]) -> list[dict]:
        status = self.window.set_status
        status("Reading the zones...")
        stories = self.stories or get_story_names()
        categories = self._attribute_names("ZoneCategory")
        details = get_details_of_elements(zone_ids, ["type", "floorIndex", "details"])
        rooms = []
        for zone_id, detail in zip(zone_ids, details):
            d = detail.get("details") or {}
            if "error" in detail or "polygonOutline" not in d:
                continue
            outline = ring_points(d["polygonOutline"], d.get("polygonArcs"))
            holes = [ring_points(h.get("polygonOutline"), h.get("polygonArcs")) for h in d.get("holes") or []]
            holes = [h for h in holes if len(h) >= 3]
            if len(outline) < 3:
                continue
            area = abs(signed_area(outline)) - sum(abs(signed_area(h)) for h in holes)
            rooms.append({
                "elementId": zone_id["elementId"], "guid": zone_id["elementId"]["guid"].lower(),
                "number": str(d.get("numberStr", "") or ""), "name": str(d.get("name", "") or ""),
                "category": categories.get(((d.get("categoryAttributeId") or {}).get("guid") or "").lower(), ""),
                "story": stories.get(int(detail.get("floorIndex", 0)), str(detail.get("floorIndex", ""))),
                "floorIndex": int(detail.get("floorIndex", 0)),
                "outline": outline, "holes": holes, "curved": bool(d.get("polygonArcs")),
                "floorArea": area, "height": float(d.get("height") or 0.0),
                "surfaces": [], "notes": [], "sides": [],
            })

        status("Reading the zones' 3D bodies...")
        for room, geometry in zip(rooms, self._geometries([{"elementId": r["elementId"]} for r in rooms])):
            volume, surface = body_measures(geometry) if "error" not in geometry else (0.0, 0.0)
            room["sides"] = [f for f in element_faces(geometry) if abs(f["normal"][2]) < 0.02] \
                if "error" not in geometry else []
            if volume > EPSILON:
                room["volume"], room["surfaceTotal"], room["volumeFrom"] = volume, surface, "3D body"
            else:
                perimeter = sum(math.hypot(q[0] - p[0], q[1] - p[1])
                                for ring in [room["outline"]] + room["holes"] for p, q in zip(ring, ring[1:] + ring[:1]))
                room["volume"] = room["floorArea"] * room["height"]
                room["surfaceTotal"] = 2.0 * room["floorArea"] + perimeter * room["height"]
                room["volumeFrom"] = "area x height"

        status("Reading the zone boundaries (Archicad recalculates them)...")
        boundaries = {}
        for chunk in batched(rooms, 200):
            try:
                response = run_tapir("GetZoneBoundaries", {"zones": [{"elementId": r["elementId"]} for r in chunk]})
            except ArchicadError as e:
                raise ArchicadError(f"The zone boundaries cannot be read, which needs Archicad 28 or later and "
                                    f"Tapir 1.8.0 or later: {e}") from e
            for room, item in zip(chunk, response.get("zoneBoundariesOfZones", [])):
                boundaries[room["guid"]] = item.get("zoneBoundaries") \
                    if isinstance(item, dict) and "error" not in item else None

        connected = sorted({str((b.get("connectedElementId") or {}).get("guid", "")).lower()
                            for items in boundaries.values() if items for b in items} - {""})
        status(f"Reading the 3D model of {len(connected)} element(s) around the rooms...")
        connected_ids = [{"elementId": {"guid": g}} for g in connected]
        types = {g: d.get("type", "") for g, d in zip(connected, get_details_of_elements(connected_ids, ["type"]))} \
            if connected else {}
        columns = [g for g in self._columns_near(rooms) if g not in types]
        types.update({g: "Column" for g in columns})
        connected += columns
        connected_ids += [{"elementId": {"guid": g}} for g in columns]
        # a curtain wall is given by its segments, which have no 3D model of their own
        segments = [g for g in connected if types.get(g) == "CurtainWallSegment"]
        whole = dict(zip(segments, self._curtain_walls_of(segments)))
        connected_ids = [{"elementId": {"guid": whole.get(g) or g}} for g in connected]
        faces = {}
        for guid, geometry in zip(connected, self._geometries(connected_ids) if connected else []):
            faces[guid] = element_faces(geometry) if "error" not in geometry else []
        surfaces = self._attribute_names("Surface")

        status("Reading the doors and windows...")
        openings_by_owner: dict[str, list[dict]] = {}
        openings_by_guid = {}
        for opening in self._openings():
            openings_by_owner.setdefault(opening["owner"], []).append(opening)
            openings_by_guid[opening["guid"]] = opening

        for room in rooms:
            items = boundaries.get(room["guid"])
            if items is None:
                room["notes"].append("Archicad gave no boundaries for the zone")
                continue
            self._room_surfaces(room, items, types, faces, surfaces, openings_by_owner, openings_by_guid, columns)
        rooms.sort(key=lambda r: (r["floorIndex"], zone_label(r).lower()))
        return rooms

    @staticmethod
    def _curtain_walls_of(segments: list[str]) -> list[str]:
        """ The curtain wall of each curtain wall segment ("" when it cannot be read). """
        if not segments:
            return []
        try:
            owners = run_tapir("GetHierarchicalElementOwners", {
                "elements": [{"elementId": {"guid": g}} for g in segments]}).get("owners", [])
        except ArchicadError as e:
            print(f"The curtain walls cannot be read: {e}")
            return [""] * len(segments)
        return [str((o.get("ownerElementId") or {}).get("guid", "")) for o in owners]

    @staticmethod
    def _curtain_wall_parts(points, faces: list[dict], surfaces: dict) -> dict[str, float]:
        """ The surfaces of a curtain wall (its panels and frames) with their share of its faces along the wall. """
        normal = unit(newell(points))
        parts: dict[str, float] = {}
        for face in faces:
            if normal is not None and abs(dot(face["normal"], normal)) > 0.985:
                name = surfaces.get(face["surface"] or "", "") or FACADE_KEY
                parts[name] = parts.get(name, 0.0) + face["area"]
        total = sum(parts.values())
        return {name: area / total for name, area in parts.items()} if total > EPSILON else {FACADE_KEY: 1.0}

    @staticmethod
    def _columns_near(rooms: list[dict]) -> list[str]:
        """ The columns in or beside the rooms: Archicad's zone boundaries leave them out. """
        try:
            ids = run_tapir("GetElementsByType", {"elementType": "Column"}).get("elements", [])
        except ArchicadError as e:
            print(f"The columns cannot be read: {e}")
            return []
        boxes = [(min(p[0] for p in r["outline"]) - 2.0, min(p[1] for p in r["outline"]) - 2.0,
                  max(p[0] for p in r["outline"]) + 2.0, max(p[1] for p in r["outline"]) + 2.0) for r in rooms]
        result = []
        for element_id, detail in zip(ids, get_details_of_elements(ids, ["details"]) if ids else []):
            origin = (detail.get("details") or {}).get("origin")
            if origin and any(x0 <= origin["x"] <= x1 and y0 <= origin["y"] <= y1 for x0, y0, x1, y1 in boxes):
                result.append(element_id["elementId"]["guid"].lower())
        return result

    @staticmethod
    def _column_sides(room: dict, polygons: list, faces: dict, columns: list[str]) -> list[tuple]:
        """ (guid, face, zone face's segment, area) of the columns beside those vertical faces of the zone that
        Archicad gave no boundary for. """
        planes = []
        for points in polygons:
            normal = unit(newell(points)) if len(points) >= 3 else None
            if normal is not None:
                planes.append((normal, dot(normal, points[0]), _project(points, normal)))
        found = []
        for side in room["sides"]:
            segment = boundary_segment(side["points"])
            if segment is None:
                continue
            middle = tuple(sum(p[k] for p in side["points"]) / len(side["points"]) for k in range(3))
            if any(abs(dot(n, side["normal"])) > 0.985 and abs(dot(n, middle) - offset) < PLANE_TOLERANCE
                   and inside_2d(_project([middle], n)[0], outline) for n, offset, outline in planes):
                continue
            left = side["area"]
            for guid in columns:
                for face in faces.get(guid, []):
                    if abs(face["normal"][2]) > 0.02 or abs(dot(face["normal"], side["normal"])) < 0.985:
                        continue
                    other = boundary_segment(face["points"])
                    area = min(left, area_beside(segment, other)) if other else 0.0
                    if area > 1e-4:
                        found.append((guid, face, segment, area))
                        left -= area
        return found

    @staticmethod
    def _room_surfaces(room: dict, items: list[dict], types: dict, faces: dict, surfaces: dict,
                       openings_by_owner: dict, openings_by_guid: dict, columns: list[str]) -> None:
        polygons = [[_xyz(p) for p in b.get("polygonOutline") or []] for b in items]
        zs = [p[2] for poly in polygons for p in poly]
        bottom, top = (min(zs), max(zs)) if zs else (0.0, room["height"])
        found = 0.0
        openings_found: dict[str, dict] = {}
        curtain_walls = []
        for item, points in zip(items, polygons):
            area = float(item.get("area") or 0.0)
            guid = str((item.get("connectedElementId") or {}).get("guid", "")).lower()
            element_type = types.get(guid, "")
            if area <= EPSILON or len(points) < 3 or element_type == "Zone":
                continue  # a zone that touches this one with nothing between them is an open side
            found += area
            if element_type == "CurtainWallSegment":
                curtain_walls.append((guid, points, area))
                continue
            kind = boundary_kind(points, bottom, top)
            if element_type in ("Door", "Window"):
                opening = openings_by_guid.get(guid)
                key = opening["key"] if opening else element_type
                segment = boundary_segment(points)
                openings_found[guid] = {"kind": element_type.lower(), "element": element_type, "key": key,
                                        "area": max(area, openings_found.get(guid, {}).get("area", 0.0)),
                                        "line": segment[:2] if segment else None, "reach": BOUNDARY_TOLERANCE * 2}
                continue
            face = touching_face(points, faces.get(guid, []))
            surface_name = surfaces.get(face["surface"], "") if face and face["surface"] else ""
            key = surface_name or element_type or "(unknown element)"
            segment = boundary_segment(points) if kind == "wall" else None
            if segment and element_type == "Wall":
                overlaps = []
                inside = 0.0
                for opening in openings_by_owner.get(guid, []):
                    overlap, in_outline = opening_overlap(segment, opening, points)
                    if overlap > 0.01:
                        overlaps.append((opening, overlap))
                        inside += in_outline
                in_front = sum(o for _, o in overlaps)
                if in_front > 0:
                    # Archicad's boundary area may already leave the openings out: its outline runs around a door
                    # on the floor, and it has holes at the openings inside it. Then they are part of the
                    # uncovered surface, else they are taken off the wall here.
                    found += in_front - inside
                    if polygon_area_3d(points) - area >= 0.5 * inside:
                        found += inside
                    else:
                        area = max(0.0, area - inside)
                    for opening, overlap in overlaps:
                        previous = openings_found.get(opening["guid"], {}).get("area", 0.0)
                        openings_found[opening["guid"]] = {
                            "kind": opening["kind"].lower(), "element": opening["label"], "key": opening["key"],
                            "area": max(previous, overlap), "line": (opening["points"][0], opening["points"][1]),
                            "reach": opening["thickness"] + BOUNDARY_TOLERANCE}
            room["surfaces"].append({"kind": kind, "element": element_type or "?", "key": key, "area": area,
                                     "line": segment[:2] if segment else None, "reach": BOUNDARY_TOLERANCE * 2})
        room["surfaces"] += list(openings_found.values())
        for guid, points, area in curtain_walls:
            # Archicad leaves the glazed panels out of the boundary of a curtain wall: they are taken from the uncovered
            # surface, as far as the curtain wall reaches
            segment = boundary_segment(points)
            if segment:
                reach = math.dist(segment[0], segment[1]) * (segment[3] - segment[2])
                panels = min(max(0.0, reach - area), max(0.0, room["surfaceTotal"] - found))
                found += panels
                area += panels
            for name, share in RoomAcousticsApp._curtain_wall_parts(points, faces.get(guid, []), surfaces).items():
                room["surfaces"].append({"kind": boundary_kind(points, bottom, top), "element": "CurtainWall",
                                         "key": name, "area": area * share, "line": segment[:2] if segment else None,
                                         "reach": BOUNDARY_TOLERANCE * 2})
        if room["surfaceTotal"] - found > OPEN_MIN_AREA:
            for guid, face, segment, area in RoomAcousticsApp._column_sides(room, polygons, faces, columns):
                found += area
                room["surfaces"].append({"kind": "wall", "element": types[guid],
                                         "key": surfaces.get(face["surface"] or "", "") or types[guid], "area": area,
                                         "line": segment[:2], "reach": BOUNDARY_TOLERANCE * 2})
        uncovered = room["surfaceTotal"] - found
        if uncovered > max(OPEN_MIN_AREA, OPEN_SHARE * room["surfaceTotal"]):
            room["surfaces"].append({"kind": "open", "element": "-", "key": OPEN_KEY, "area": uncovered,
                                     "line": None, "reach": 0.0})

    # -- calculating --

    def calculate(self) -> None:
        settings = self._settings()
        if settings is None:
            return
        self._write_settings()
        with self.window.busy("Reading the zones..."):
            zone_ids = self._zone_ids()
            if not zone_ids:
                run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
                self.window.set_status("No zone to calculate: select zones in Archicad, or pick a story with zones.",
                                       "warning")
                return
            rooms = self._read_rooms(zone_ids)
        if not rooms:
            self.window.set_status("None of the zones could be read.", "warning")
            return
        try:
            with self.window.busy("Calculating..."):
                self._compute(rooms, settings)
        finally:
            end_progress()
        self.rooms = rooms
        self._fill_rooms()
        self._fill_unmapped()
        self._highlight()

    def _compute(self, rooms: list[dict], settings: dict) -> None:
        tile_row = next((r for r in self.rows if r["name"] == self.tile.get()), None)
        self.unmapped = {}
        for room in rooms:
            for surface in room["surfaces"]:
                row = match_row(surface["key"], self.rows)
                surface["row"] = row["name"] if row else UNMAPPED
                surface["coeffs"] = list(row["coeffs"]) if row else None
                if row is None:
                    entry = self.unmapped.setdefault(surface["key"], {"area": 0.0, "rooms": []})
                    entry["area"] += surface["area"]
                    if zone_label(room) not in entry["rooms"]:
                        entry["rooms"].append(zone_label(room))
            unmapped_area = sum(s["area"] for s in room["surfaces"] if s["coeffs"] is None)
            if unmapped_area > 0.01:
                room["notes"].append(f"{unmapped_area:.1f} m² of materials not in the table absorb nothing")
            room["bands"] = room_formulas(room["volume"], room["surfaces"], room["floorArea"], settings)
            room["sim"] = None
            room["simNote"] = ""

        stopped = False
        if settings["simulate"]:
            todo = [r for r in rooms if self._can_simulate(r, settings)]
            for done, room in enumerate(todo):
                self.window.set_status(f"Simulating {zone_label(room)} ({done + 1} of {len(todo)})...")
                self.window.root.update()
                if show_progress(f"Room Acoustics: simulating {done + 1} of {len(todo)}", done, len(todo)):
                    stopped = True
                    for rest in todo[done:]:
                        rest["simNote"] = "the simulation was stopped"
                    break
                self._simulate(room, settings)
        for room in rooms:
            if room["simNote"]:
                room["notes"].append(f"formulas only: {room['simNote']}")
            self._judge(room, settings, tile_row)
        simulated = sum(1 for r in rooms if r["sim"])
        if stopped:
            self.window.set_status(f"Stopped: {simulated} of {len(rooms)} room(s) simulated, the others have the "
                                   "formulas only.", "warning")
        else:
            self.window.set_status(f"Calculated {len(rooms)} room(s), {simulated} of them simulated. {DISCLAIMER}",
                                   "ok")

    @staticmethod
    def _can_simulate(room: dict, settings: dict) -> bool:
        reason = ""
        if room["curved"]:
            reason = "curved edges"
        elif room["holes"]:
            reason = "the zone has holes, so it is not convex"
        elif not is_convex(room["outline"]):
            reason = "the room is not convex"
        elif room["volume"] > settings["maxVolume"]:
            reason = f"larger than {settings['maxVolume']:.0f} m³"
        elif room["height"] <= max(settings["sourceHeight"], settings["listenerHeight"]) + 0.1:
            reason = "the room is lower than the source or listener"
        elif not room["surfaces"]:
            reason = "no surfaces found"
        room["simNote"] = reason
        return not reason

    @staticmethod
    def _wall_coefficients(room: dict, outline: list) -> tuple[list[list[float]], list[float], list[float]]:
        """ The absorption coefficients of each edge of the outline (world coordinates, counterclockwise):
        the area-weighted mean of the wall, door and window surfaces along it. An edge with none of them takes
        the open boundary's coefficients when the room has an open side, else the mean of all its walls. Also
        the coefficients of the floor and of the ceiling, the same way. Unmapped surfaces absorb nothing. """
        def mean(picked):
            area = sum(s["area"] for s in picked)
            if area <= EPSILON:
                return None
            return [sum(s["area"] * (s["coeffs"][i] if s["coeffs"] else 0.0) for s in picked) / area
                    for i in range(len(BANDS))]

        def on_edge(surface, a, b) -> bool:
            if not surface.get("line"):
                return False
            length = math.hypot(b[0] - a[0], b[1] - a[1])
            if length < EPSILON:
                return False
            ux, uy = (b[0] - a[0]) / length, (b[1] - a[1]) / length
            p, q = surface["line"]
            m = ((p[0] + q[0]) / 2.0 - a[0], (p[1] + q[1]) / 2.0 - a[1])
            along = m[0] * ux + m[1] * uy
            return abs(m[0] * uy - m[1] * ux) <= surface["reach"] and -EPSILON <= along <= length + EPSILON

        sides = [s for s in room["surfaces"] if s["kind"] in ("wall", "door", "window")]
        walls = mean(sides) or [0.05] * 6
        open_side = mean([s for s in room["surfaces"] if s["kind"] == "open"])
        edges = []
        for a, b in zip(outline, outline[1:] + outline[:1]):
            edges.append(mean([s for s in sides if on_edge(s, a, b)]) or open_side or walls)
        floor = mean([s for s in room["surfaces"] if s["kind"] == "floor"]) or open_side or walls
        ceiling = mean([s for s in room["surfaces"] if s["kind"] == "ceiling"]) or open_side or walls
        return edges, floor, ceiling

    def _simulate(self, room: dict, settings: dict) -> None:
        outline = list(room["outline"])
        if signed_area(outline) < 0:
            outline.reverse()
        x0, y0 = min(p[0] for p in outline), min(p[1] for p in outline)
        local = [(p[0] - x0, p[1] - y0) for p in outline]
        centre = plan_centroid(local)
        listener = listener_point(local, centre, settings["listenerFraction"])
        walls, floor, ceiling = self._wall_coefficients(room, outline)
        height = room["volume"] / room["floorArea"] if room["floorArea"] > EPSILON else room["height"]
        start = time.time()
        try:
            room["sim"] = simulate_room(local, height, walls, floor, ceiling,
                                        (centre[0], centre[1], settings["sourceHeight"]),
                                        (listener[0], listener[1], settings["listenerHeight"]), settings["air"])
        except Exception as e:  # noqa: BLE001 - one room that fails must not stop the others
            room["sim"] = None
            room["simNote"] = f"the simulation failed: {type(e).__name__}: {e}"
            print(f"{zone_label(room)}: {room['simNote']}")
            return
        print(f"{zone_label(room)}: simulated in {time.time() - start:.1f} s")

    def _judge(self, room: dict, settings: dict, tile_row: dict | None) -> None:
        bands = room["bands"]
        room["T"] = {
            "sabine": mean_of_bands([b["sabine"] for b in bands]),
            "eyring": mean_of_bands([b["eyring"] for b in bands]),
            "simulation": mean_of_bands([s["rt"] for s in room["sim"]]) if room["sim"] else None,
        }
        room["C50"] = mean_of_bands([s["c50"] for s in room["sim"]]) if room["sim"] else None
        room["D50"] = mean_of_bands([s["d50"] for s in room["sim"]]) if room["sim"] else None
        method = settings["judgeBy"]
        value = room["T"][method]
        room["judgedBy"] = method
        if value is None and method == "simulation":
            value, room["judgedBy"] = room["T"]["eyring"], "eyring"
        room["judged"] = value
        rule = find_target(settings["rules"], [room["number"], room["name"], room["category"]])
        room["rule"] = rule
        room["status"] = judge(value, rule)
        room["tile"] = None
        if room["status"] == "high" and tile_row is not None and (rule["low"] + rule["high"]) > 0:
            goal = (rule["low"] + rule["high"]) / 2.0
            ceiling = [s for s in room["surfaces"] if s["kind"] == "ceiling"]
            area = sum(s["area"] for s in ceiling)
            ceiling_alpha = [sum(s["area"] * (s["coeffs"][i] if s["coeffs"] else 0.0) for s in ceiling) / area
                             if area > EPSILON else 0.0 for i in range(len(BANDS))]
            room["tile"] = tile_area(room["volume"], bands, goal, tile_row["coeffs"], ceiling_alpha)
            room["ceilingArea"] = area

    # -- showing --

    def _fill_rooms(self) -> None:
        tree = self.room_tree
        tree.delete(*tree.get_children())
        counts = {k: 0 for k in STATUS_TEXT}
        for index, room in enumerate(self.rooms):
            counts[room["status"]] += 1
            rule = room["rule"]
            target = "" if rule is None else (f"{rule['low']:.2f}" if rule["low"] == rule["high"]
                                              else f"{rule['low']:.2f}-{rule['high']:.2f}")
            tile = ""
            if room["status"] == "high":
                if room["tile"] is None:
                    tile = "n/a"
                else:
                    tile = f"{room['tile']:.0f}"
                    if room["tile"] > room.get("ceilingArea", 0.0) + 0.5:
                        tile += " (> ceiling)"
            status = STATUS_TEXT[room["status"]]
            if room["judgedBy"] != {v: k for k, v in METHODS.items()}.get(self.judge_by.get(), "sabine"):
                status += " (Eyring)"
            tree.insert("", "end", iid=str(index), tags=(room["status"],), values=[
                zone_label(room), room["story"], f"{room['volume']:.0f}", f"{room['floorArea']:.1f}",
                fmt(room["T"]["sabine"]), fmt(room["T"]["eyring"]), fmt(room["T"]["simulation"]),
                fmt(room["C50"], 1), "" if room["D50"] is None else f"{100 * room['D50']:.0f}",
                target, status, tile, "; ".join(room["notes"])])
        parts = [f"{counts[k]} {STATUS_TEXT[k]}" for k in ("high", "low", "ok", "none") if counts[k]]
        self.summary.configure(text=f"{len(self.rooms)} room(s): " + ", ".join(parts) + ". Judged by "
                                    f"{self.judge_by.get()}, the mean of 500 and 1000 Hz. {DISCLAIMER}")
        if self.rooms:
            tree.selection_set("0")

    def _show_room(self) -> None:
        selection = self.room_tree.selection()
        self.band_tree.delete(*self.band_tree.get_children())
        self.surface_tree.delete(*self.surface_tree.get_children())
        if not selection:
            return
        room = self.rooms[int(selection[0])]
        for i, band in enumerate(BANDS):
            b = room["bands"][i]
            sim = room["sim"][i] if room["sim"] else {"rt": None, "c50": None, "d50": None}
            self.band_tree.insert("", "end", values=[
                band, f"{b['A'] + b['extra']:.1f}", fmt(b["alpha"]), fmt(b["sabine"]), fmt(b["eyring"]),
                fmt(sim["rt"]), fmt(sim["c50"], 1), "" if sim["d50"] is None else f"{100 * sim['d50']:.0f}"])
        for s in sorted(room["surfaces"], key=lambda s: (s["kind"], -s["area"])):
            alpha = s["coeffs"][BANDS.index(500)] if s["coeffs"] else None
            self.surface_tree.insert("", "end", values=[s["kind"], s["element"], s["key"], s["row"],
                                                        f"{s['area']:.2f}", fmt(alpha)])

    def _fill_unmapped(self) -> None:
        tree = self.unmapped_tree
        tree.delete(*tree.get_children())
        for key, entry in sorted(self.unmapped.items(), key=lambda kv: -kv[1]["area"]):
            tree.insert("", "end", values=[key, f"{entry['area']:.1f}", ", ".join(entry["rooms"][:8])
                                           + (" ..." if len(entry["rooms"]) > 8 else "")])

    def _highlight(self) -> None:
        if not self.rooms:
            return
        run_tapir("HighlightElements", {
            "elements": [{"elementId": r["elementId"]} for r in self.rooms],
            "highlightedColors": [list(STATUS_COLORS[r["status"]]) + [255] for r in self.rooms],
            "nonHighlightedColor": DIMMED_COLOR,
        })

    def clear_highlight(self) -> None:
        run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
        self.window.set_status("Highlight cleared.")

    def _select_in_archicad(self) -> None:
        selection = self.room_tree.selection()
        if selection:
            select_elements([{"elementId": self.rooms[int(i)]["elementId"]} for i in selection])

    # -- export and write --

    def export(self) -> None:
        if not self.rooms:
            self.window.set_status("Press Calculate first; there is nothing to export yet.", "warning")
            return
        path = filedialog.asksaveasfilename(
            parent=self.window.root, title="Export the results", defaultextension=".xlsx", filetypes=FILE_TYPES,
            initialfile=f"Room acoustics {time.strftime('%Y-%m-%d %H-%M')}.xlsx",
            initialdir=str(self.project_folder or settings_folder()))
        if not path:
            return
        band_headers = ["Room", "Story", "Category", "Band (Hz)", "Volume (m³)", "Surface (m²)", "A surfaces (m²)",
                        "A people and furniture (m²)", "4mV air (m²)", "Mean absorption coefficient",
                        "T Sabine (s)", "T Eyring (s)", "T simulation (s)", "C50 (dB)", "D50"]
        band_rows = []
        for room in self.rooms:
            surface = sum(s["area"] for s in room["surfaces"])
            for i, band in enumerate(BANDS):
                b = room["bands"][i]
                sim = room["sim"][i] if room["sim"] else {}
                band_rows.append([zone_label(room), room["story"], room["category"], band, round(room["volume"], 2),
                                  round(surface, 2), round(b["A"], 2), round(b["extra"], 2), round(b["air"], 2),
                                  _round(b["alpha"], 3), _round(b["sabine"], 3), _round(b["eyring"], 3),
                                  _round(sim.get("rt"), 3), _round(sim.get("c50"), 2), _round(sim.get("d50"), 3)])
        if not path.lower().endswith(".xlsx"):
            try:
                write_table(path, band_headers, band_rows)
            except OSError as e:
                self.window.set_status(f"Cannot write {path}: {e}", "error")
                return
            self.window.set_status(f"Exported {len(band_rows)} row(s) (rooms and bands) to {path}.", "ok")
            return
        room_headers = ["Room", "Story", "Category", "Volume (m³)", "Volume from", "Floor (m²)", "Surface (m²)",
                        "T Sabine (s)", "T Eyring (s)", "T simulation (s)", "C50 (dB)", "D50", "Judged by",
                        "Target low (s)", "Target high (s)", "Status", f"{self.tile.get()} to add (m²)",
                        "Ceiling (m²)", "Notes"]
        room_rows = []
        for room in self.rooms:
            rule = room["rule"] or {}
            room_rows.append([zone_label(room), room["story"], room["category"], round(room["volume"], 2),
                              room["volumeFrom"], round(room["floorArea"], 2),
                              round(sum(s["area"] for s in room["surfaces"]), 2),
                              _round(room["T"]["sabine"], 3), _round(room["T"]["eyring"], 3),
                              _round(room["T"]["simulation"], 3), _round(room["C50"], 2), _round(room["D50"], 3),
                              METHODS[room["judgedBy"]], rule.get("low", ""), rule.get("high", ""),
                              STATUS_TEXT[room["status"]], _round(room["tile"], 1),
                              _round(room.get("ceilingArea"), 1), "; ".join(room["notes"])])
        surface_headers = ["Room", "Surface", "Element", "Material", "Table row", "Area (m²)"] + \
                          [f"α {b} Hz" for b in BANDS]
        surface_rows = [[zone_label(room), s["kind"], s["element"], s["key"], s["row"], round(s["area"], 3)]
                        + (list(s["coeffs"]) if s["coeffs"] else [""] * 6)
                        for room in self.rooms for s in room["surfaces"]]
        table_rows = [[r["name"], r["match"]] + list(r["coeffs"]) + [r["source"]] for r in self.rows]
        unmapped_rows = [[k, round(v["area"], 2), ", ".join(v["rooms"])] for k, v in self.unmapped.items()]
        about = [["Script", SCRIPT_NAME], ["Project", self.project_name], ["Date", time.strftime("%Y-%m-%d %H:%M")],
                 ["Note", DISCLAIMER],
                 ["Sabine", "T = 0.161 V / (A + A people and furniture + 4 m V)"],
                 ["Eyring", "T = 0.161 V / (-S ln(1 - A / S) + A people and furniture + 4 m V)"],
                 ["Air", "m from ISO 9613-1 at 20 °C, 50 % relative humidity" if self.air.get() else "off"],
                 ["Simulation", "pyroomacoustics " + getattr(pra, "__version__", "") +
                  ", image sources to order 3 and ray tracing; T20 of the impulse response" if pra else "not loaded"],
                 ["Single value", "mean of 500 and 1000 Hz"]]
        try:
            write_workbook(path, [("Rooms", room_headers, room_rows), ("Bands", band_headers, band_rows),
                                  ("Surfaces", surface_headers, surface_rows),
                                  ("Materials", ["Name", "Matches", *[f"α {b} Hz" for b in BANDS], "Source"], table_rows),
                                  ("Not in the table", ["Material", "Area (m²)", "Rooms"], unmapped_rows),
                                  ("About", ["Item", "Value"], about)])
        except OSError as e:
            self.window.set_status(f"Cannot write {path}: {e}", "error")
            return
        self.window.set_status(f"Exported {len(self.rooms)} room(s) to {path}.", "ok")

    def write_property(self) -> None:
        if not self.rooms:
            self.window.set_status("Press Calculate first; there is nothing to write yet.", "warning")
            return
        target = self.properties.get(self.property_name.get())
        if target is None:
            self.notebook.select(2)
            self.window.set_status("Pick the zone property to write to on the Settings tab.", "warning")
            return
        rooms = [r for r in self.rooms if r["judged"] is not None]
        if not rooms:
            self.window.set_status("No room has a reverberation time to write.", "warning")
            return
        if not self.window.ask_ok_cancel(SCRIPT_NAME, (
                f"Write the reverberation time ({self.judge_by.get()}, mean of 500 and 1000 Hz) of {len(rooms)} "
                f"room(s) into the property {self.property_name.get()} of their zones?\n\n"
                "It is one step you can undo in Archicad.")):
            return
        values = []
        for room in rooms:
            text = str(round(room["judged"])) if target["type"] == "Integer" else f"{room['judged']:.2f}"
            values.append({"elementId": room["elementId"], "propertyId": target["id"],
                           "propertyValue": {"value": text}})
        with self.window.busy("Writing the property..."):
            results = run_tapir("SetPropertyValuesOfElements", {"elementPropertyValues": values}).get(
                "executionResults", [])
        failed = [r for r in results if isinstance(r, dict) and ("error" in r or r.get("success") is False)]
        failed_count = len(failed) + max(0, len(values) - len(results))
        for message in item_errors(failed)[:5]:
            print(f"Not written: {message}")
        if failed_count:
            self.window.set_status(f"{failed_count} of {len(values)} value(s) were not written: is the property "
                                   "available for zones? See the palette's output.", "warning")
        else:
            self.window.set_status(f"Wrote the reverberation time into {len(values)} zone(s).", "ok")

    # -- closing --

    def close(self) -> None:
        self._write_settings()
        if self.rooms:
            run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})

    def run(self) -> None:
        self.window.run(on_start=self.load, on_close=self.close)


def _round(value, digits: int):
    return "" if value is None else round(value, digits)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    RoomAcousticsApp().run()
