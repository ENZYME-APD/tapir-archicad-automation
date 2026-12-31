# /// script
# requires-python = ">=3.11"
# dependencies = ["shapely==2.1.2"]
# ///

# /// tapir
# category = "quality-assurance"
# archicad-versions = [26, 27, 28, 29, 30]
# min-tapir-version = "1.8.0"
# changes = "model"
# ///

"""
Wheelchair Turning Circle

Checks whether a free wheelchair turning circle (1500 mm by default) fits in accessible rooms: the
selected zones, or the zones whose name, number or category contains a text. For each zone it takes
the zone's outline, removes the objects placed in it (their outline on the floor plan, the convex
hull of what Archicad draws for them) and the swings of its doors (and optionally of windows), finds
the largest circle in the free floor area with shapely's maximum_inscribed_circle, and lists the
required and the available diameter. Rooms where the circle fits are highlighted green, the others
red. On request it draws the largest circle in each room, with a text, on a layer of its own (a
re-run replaces what it drew there before), and it saves the table to Excel or CSV.

It is a design check, not a sign-off: what counts as an obstacle and where a door swings are
estimated from the model.
"""

import datetime
import math
import re
import sys
import tkinter as tk
from dataclasses import dataclass, field
from tkinter import filedialog, ttk

try:
    from utilities.archicad import (ArchicadError, batched, get_details_of_elements, get_elements, get_story_names,
                                    item_errors, run_command, run_tapir)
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
    import shapely
    from shapely.geometry import MultiPoint, Point, Polygon
    from shapely.ops import unary_union
except ModuleNotFoundError:
    sys.exit("Error: the Python package shapely was not found. Run this script from the Tapir palette, which installs "
             "the packages its header names with uv, or install shapely 2.1 or newer yourself.")

SCRIPT_NAME = "Wheelchair Turning Circle"

# label: (unit name, metres per unit, default diameter, decimals)
UNITS = {"Metric (mm)": ("mm", 0.001, 1500, 0), "Imperial (in)": ("in", 0.0254, 60, 1)}

DOOR_MODES = {
    "Into the room (Archicad's To zone)": "to-zone",
    "Every door of the room": "every",
    "No door swings": "none",
}
OBSTACLE_MODES = {"all": "All objects", "layers": "Only objects on these layers:",
                  "classification": "Only objects whose classification contains:"}
DEFAULT_ZONE_TEXT = "WC, Bath, Accessible"
DEFAULT_LAYER = "Turning circles"

FITS, TOO_SMALL, NO_FREE_AREA, NOT_READ = "Fits", "Does not fit", "No free area", "Not checked"
STATUS_COLORS = {FITS: (26, 150, 65), TOO_SMALL: (215, 25, 28)}
DRAW_COLORS = {FITS: (0.62, 0.86, 0.62), TOO_SMALL: (0.96, 0.62, 0.60)}
DIMMED_COLOR = [200, 200, 200, 160]

TOLERANCE = 0.0005          # m: a circle this much smaller than required still fits (rounding)
CIRCLE_PRECISION = 0.0002   # m: the precision of the largest circle's radius
SIDE_PROBE = 0.10           # m: how far from the wall face the side of a door is tested
SIDE_REACH = 0.30           # m: a door whose wall face is further from the zone does not belong to it
OBJECT_REACH = 3.0          # m: objects whose origin is further from every zone are not read
ARC_SEGMENT_ANGLE = math.radians(2)
CIRCLE_SEGMENTS = 72
TEXT_HEIGHT_MM = 2.5
EPSILON = 1e-9


# --- geometry ------------------------------------------------------------------------------------

def _xy(point: dict) -> tuple[float, float]:
    return float(point["x"]), float(point["y"])


def arc_points(start, end, angle: float) -> list[tuple[float, float]]:
    """ The points strictly between start and end of an arc segment. Tapir's arcAngle is positive
    when the arc lies on the right-hand side of the straight segment from start to end. """
    dx, dy = end[0] - start[0], end[1] - start[1]
    distance = math.hypot(dx, dy)
    if distance < EPSILON or abs(angle) < EPSILON:
        return []
    mid_x, mid_y = (start[0] + end[0]) / 2.0, (start[1] + end[1]) / 2.0
    if abs(abs(angle) - math.pi) < 1e-9:
        center_x, center_y = mid_x, mid_y
    else:
        offset = (distance / 2.0) / math.tan(abs(angle) / 2.0)
        normal = (-dy / distance, dx / distance) if angle > 0 else (dy / distance, -dx / distance)
        center_x, center_y = mid_x + normal[0] * offset, mid_y + normal[1] * offset
    radius = math.hypot(start[0] - center_x, start[1] - center_y)
    start_angle = math.atan2(start[1] - center_y, start[0] - center_x)
    steps = max(2, int(math.ceil(abs(angle) / ARC_SEGMENT_ANGLE)))
    return [(center_x + radius * math.cos(start_angle + angle * step / steps),
             center_y + radius * math.sin(start_angle + angle * step / steps)) for step in range(1, steps)]


def contour(coordinates: list[dict] | None, arcs: list[dict] | None) -> list[tuple[float, float]]:
    """ A closed outline as a point loop (the first point not repeated), arcs replaced by short chords. """
    points = [_xy(c) for c in coordinates or []]
    if len(points) > 1 and math.dist(points[0], points[-1]) < EPSILON:
        points.pop()
    if len(points) < (2 if arcs else 3):  # a round room has only two corners
        return []
    angles: dict[tuple[int, int], float] = {}
    for arc in arcs or []:
        try:
            angles[(int(arc["begIndex"]) % len(points), int(arc["endIndex"]) % len(points))] = float(arc["arcAngle"])
        except (KeyError, TypeError, ValueError):
            continue
    result = []
    for index, start in enumerate(points):
        following = (index + 1) % len(points)
        angle = angles.get((index, following))
        if angle is None:
            angle = -angles.get((following, index), 0.0) if len(points) > 2 else 0.0
        result.append(start)
        result.extend(arc_points(start, points[following], angle))
    return result


def valid(geometry):
    """ The geometry made valid (a self-touching outline, a hole on the edge), as a polygon or multipolygon. """
    if geometry.is_valid:
        return geometry
    fixed = shapely.make_valid(geometry)
    polygons = [g for g in getattr(fixed, "geoms", [fixed]) if g.geom_type in ("Polygon", "MultiPolygon")]
    return unary_union(polygons) if polygons else Polygon()


def zone_polygon(details: dict):
    outline = contour(details.get("polygonOutline"), details.get("polygonArcs"))
    if not outline:
        return None
    holes = [contour(h.get("polygonOutline") or h.get("polygonCoordinates"), h.get("polygonArcs"))
             for h in details.get("holes") or []]
    polygon = valid(Polygon(outline, [h for h in holes if h]))
    return None if polygon.is_empty else polygon


def primitive_arc_points(primitive: dict) -> list[tuple[float, float]]:
    """ The points of an Arc drawing primitive (a circle or an ellipse, whole or a part of it). """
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
    steps = max(2, math.ceil(sweep / ARC_SEGMENT_ANGLE))
    cos_r, sin_r = math.cos(rotation), math.sin(rotation)
    result = []
    for i in range(steps + 1):
        angle = start + sweep * i / steps
        x, y = r * math.cos(angle), r * ratio * math.sin(angle)
        result.append((cx + x * cos_r - y * sin_r, cy + x * sin_r + y * cos_r))
    return result


def outline_from_primitives(primitives: list[dict]):
    """ The convex hull of the lines, arcs, fills and pictures Archicad draws an object from (texts and hotspots
    left out), in plan coordinates; None when it draws nothing with an area. """
    points = []
    in_text = False
    for primitive in primitives or []:
        kind = primitive.get("type")
        try:
            if kind == "Ctrl_TextBeg":
                in_text = True
            elif kind == "Ctrl_TextEnd":
                in_text = False
            elif in_text:
                continue
            elif kind == "Line":
                points += [_xy(primitive["c1"]), _xy(primitive["c2"])]
            elif kind == "Arc":
                points += primitive_arc_points(primitive)
            elif kind == "Tri":
                points += [_xy(p) for p in primitive.get("coordinates") or []]
            elif kind == "Poly":
                for polygon in primitive.get("polygons") or []:
                    points += [_xy(p) for p in polygon.get("coordinates") or []]
            elif kind == "Pict" and primitive.get("destBox"):
                box = primitive["destBox"]
                points += [(box["xMin"], box["yMin"]), (box["xMax"], box["yMax"]),
                           (box["xMin"], box["yMax"]), (box["xMax"], box["yMin"])]
        except (KeyError, TypeError, ValueError):
            continue
    if len(points) < 3:
        return None
    hull = MultiPoint(points).convex_hull
    return hull if hull.geom_type == "Polygon" and hull.area > EPSILON else None


def circle_points(center: tuple[float, float], radius: float) -> list[dict]:
    return [{"x": center[0] + radius * math.cos(2 * math.pi * k / CIRCLE_SEGMENTS),
             "y": center[1] + radius * math.sin(2 * math.pi * k / CIRCLE_SEGMENTS)} for k in range(CIRCLE_SEGMENTS)]


def largest_circle(area) -> tuple[tuple[float, float], float] | None:
    """ The centre and radius of the largest circle inside the area (a polygon or several). """
    best = None
    for part in getattr(area, "geoms", [area]):
        if part.geom_type != "Polygon" or part.is_empty or part.area <= EPSILON:
            continue
        line = shapely.maximum_inscribed_circle(part, CIRCLE_PRECISION)
        center = line.coords[0]
        radius = line.length
        if best is None or radius > best[1]:
            best = ((center[0], center[1]), radius)
    return best


class Wall:
    """ The wall a door or window sits in: its reference line (from begCoordinate to endCoordinate) as the t axis,
    its left normal as the s axis, and the s range of its body on the floor plan. """

    def __init__(self, detail: dict):
        d = detail.get("details") or {}
        self.beg = _xy(d["begCoordinate"])
        end = _xy(d["endCoordinate"])
        length = math.hypot(end[0] - self.beg[0], end[1] - self.beg[1])
        if length < EPSILON:
            raise ValueError("the wall has no length")
        self.u = ((end[0] - self.beg[0]) / length, (end[1] - self.beg[1]) / length)
        self.n = (-self.u[1], self.u[0])
        self.curved = abs(float(d.get("arcAngle") or 0.0)) > EPSILON
        across = [self.local(_xy(p))[1] for polygon in detail.get("floorPlanPolygons") or []
                  for p in polygon.get("coordinates") or []]
        if across:
            self.s_low, self.s_high = min(across), max(across)
        else:
            thickness = max(float(d.get("begThickness") or 0.0), float(d.get("endThickness") or 0.0)) or 0.2
            location = d.get("referenceLineLocation")
            if location in ("Center", "CoreCenter"):
                self.s_low, self.s_high = -thickness / 2, thickness / 2
            elif location in ("Inside", "CoreInside"):
                self.s_low, self.s_high = 0.0, thickness
            elif location in ("Outside", "CoreOutside"):
                self.s_low, self.s_high = -thickness, 0.0
            else:
                self.s_low, self.s_high = -thickness, thickness

    def local(self, p) -> tuple[float, float]:
        dx, dy = p[0] - self.beg[0], p[1] - self.beg[1]
        return dx * self.u[0] + dy * self.u[1], dx * self.n[0] + dy * self.n[1]

    def world(self, t: float, s: float) -> tuple[float, float]:
        return self.beg[0] + self.u[0] * t + self.n[0] * s, self.beg[1] + self.u[1] * t + self.n[1] * s


@dataclass
class Opening:
    """ A door or window: where it is in its wall, and the zones on its two sides. """
    kind: str
    label: str
    floor: int
    wall: Wall | None
    center: float
    width: float
    to_zone: str | None = None        # Archicad's To zone (the API's fromRoom): the zone it opens into
    from_zone: str | None = None      # Archicad's From zone (the API's toRoom)
    has_relation: bool = False
    problem: str = ""

    def room_side(self, zone) -> float | None:
        """ +1 or -1: the side of the wall (along its s axis) the zone is on at this opening; None when the opening
        is not on the zone's edge. """
        wall = self.wall
        distances = {}
        for side in (1.0, -1.0):
            face = wall.s_high if side > 0 else wall.s_low
            distances[side] = zone.distance(Point(wall.world(self.center, face + side * SIDE_PROBE)))
        side = min(distances, key=distances.get)
        if distances[side] > SIDE_REACH or abs(distances[1.0] - distances[-1.0]) < EPSILON:
            return None
        return side

    def swing(self, side: float):
        """ The area the leaf sweeps on the given side of the wall: a quarter circle of the opening's width at each
        jamb, as the hinge side is not read from the model. """
        wall = self.wall
        face = wall.s_high if side > 0 else wall.s_low
        low, high = self.center - self.width / 2.0, self.center + self.width / 2.0
        steps = max(2, math.ceil((math.pi / 2) / ARC_SEGMENT_ANGLE))
        parts = []
        for hinge, direction in ((low, 1.0), (high, -1.0)):
            points = [wall.world(hinge, face)]
            for k in range(steps + 1):
                angle = (math.pi / 2) * k / steps
                points.append(wall.world(hinge + direction * self.width * math.cos(angle),
                                         face + side * self.width * math.sin(angle)))
            parts.append(Polygon(points))
        return valid(unary_union(parts))


# --- the checked rooms ----------------------------------------------------------------------------

@dataclass
class Room:
    element_id: dict
    number: str
    name: str
    category: str
    floor: int
    story: str
    polygon: object
    status: str = NOT_READ
    available: float = 0.0              # m, the diameter of the largest free circle
    center: tuple[float, float] | None = None
    obstacles: int = 0
    swings: list = field(default_factory=list)
    notes: list[str] = field(default_factory=list)

    @property
    def guid(self) -> str:
        return self.element_id["guid"]

    @property
    def label(self) -> str:
        return " ".join(part for part in (self.number, self.name) if part) or "Zone"


def natural_key(text: str):
    """ Sorts "2" before "10". """
    return [(0, int(part), "") if part.isdigit() else (1, 0, part.lower()) for part in re.split(r"(\d+)", text)]


# --- the window ----------------------------------------------------------------------------------

class TurningCircleCheck:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Checks whether a free wheelchair turning circle fits in each room: the zone minus the objects placed in "
            "it and minus the swings of its doors. Pick the zones, set the circle and press Check. Rooms where it "
            "fits are highlighted green, the others red, with the diameter that fits. A design check, not a "
            "sign-off: check the result against the code that applies to the project.",
            min_width=820, min_height=720)
        self.rooms: list[Room] = []
        self.checked_with: dict = {}
        self.layers: dict[str, int] = {}
        self._build()

    def _build(self) -> None:
        body = self.window.body
        body.rowconfigure(4, weight=1)

        zones = ttk.LabelFrame(body, text="Rooms", padding=8)
        zones.grid(row=0, column=0, sticky="ew")
        zones.columnconfigure(2, weight=1)
        self.zone_source = tk.StringVar(value="text")
        ttk.Radiobutton(zones, text="Selected zones", value="selection", variable=self.zone_source).grid(
            row=0, column=0, columnspan=4, sticky="w")
        ttk.Radiobutton(zones, text="Zones whose name, number or category contains:", value="text",
                        variable=self.zone_source).grid(row=1, column=0, sticky="w", pady=(4, 0))
        self.zone_text = tk.StringVar(value=DEFAULT_ZONE_TEXT)
        ttk.Entry(zones, textvariable=self.zone_text, width=28).grid(row=1, column=1, sticky="w", padx=6, pady=(4, 0))
        ttk.Label(zones, text="(one or more, separated by commas)", style="Muted.TLabel").grid(
            row=1, column=2, sticky="w", pady=(4, 0))
        self.zone_scope = tk.StringVar(value="Whole project")
        ttk.Combobox(zones, textvariable=self.zone_scope, values=["Current story", "Whole project"], state="readonly",
                     width=14).grid(row=1, column=3, sticky="e", pady=(4, 0))

        settings = ttk.LabelFrame(body, text="Turning circle", padding=8)
        settings.grid(row=1, column=0, sticky="ew", pady=(8, 0))
        self.unit = tk.StringVar(value="Metric (mm)")
        self.diameter = tk.StringVar(value="1500")
        ttk.Label(settings, text="Units:").grid(row=0, column=0, sticky="w")
        unit_box = ttk.Combobox(settings, textvariable=self.unit, values=list(UNITS), state="readonly", width=14)
        unit_box.grid(row=0, column=1, sticky="w", padx=(4, 16))
        unit_box.bind("<<ComboboxSelected>>", lambda _e: self.unit_changed())
        ttk.Label(settings, text="Diameter:").grid(row=0, column=2, sticky="w")
        ttk.Entry(settings, textvariable=self.diameter, width=8).grid(row=0, column=3, sticky="w", padx=4)
        self.unit_label = ttk.Label(settings, text="mm")
        self.unit_label.grid(row=0, column=4, sticky="w", padx=(0, 16))
        ttk.Label(settings, text="Door swings:").grid(row=1, column=0, sticky="w", pady=(6, 0))
        self.door_mode = tk.StringVar(value=next(iter(DOOR_MODES)))
        ttk.Combobox(settings, textvariable=self.door_mode, values=list(DOOR_MODES), state="readonly", width=34).grid(
            row=1, column=1, columnspan=3, sticky="w", padx=(4, 16), pady=(6, 0))
        self.windows = tk.BooleanVar(value=False)
        ttk.Checkbutton(settings, text="Also windows that open into the room", variable=self.windows).grid(
            row=1, column=4, columnspan=3, sticky="w", pady=(6, 0))

        obstacles = ttk.LabelFrame(body, text="Obstacles (objects placed in the room)", padding=8)
        obstacles.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        obstacles.columnconfigure(1, weight=1)
        self.obstacle_mode = tk.StringVar(value="all")
        ttk.Radiobutton(obstacles, text=OBSTACLE_MODES["all"], value="all", variable=self.obstacle_mode).grid(
            row=0, column=0, sticky="w")
        ttk.Radiobutton(obstacles, text=OBSTACLE_MODES["classification"], value="classification",
                        variable=self.obstacle_mode).grid(row=1, column=0, sticky="w", pady=(4, 0))
        self.classification_text = tk.StringVar(value="")
        ttk.Entry(obstacles, textvariable=self.classification_text, width=28).grid(
            row=1, column=1, sticky="w", padx=6, pady=(4, 0))
        ttk.Radiobutton(obstacles, text=OBSTACLE_MODES["layers"], value="layers", variable=self.obstacle_mode).grid(
            row=2, column=0, sticky="nw", pady=(4, 0))
        layer_frame = ttk.Frame(obstacles)
        layer_frame.grid(row=2, column=1, sticky="ew", padx=6, pady=(4, 0))
        layer_frame.columnconfigure(0, weight=1)
        self.layer_list = tk.Listbox(layer_frame, selectmode="extended", height=4, exportselection=False)
        self.layer_list.grid(row=0, column=0, sticky="ew")
        scrollbar = ttk.Scrollbar(layer_frame, orient="vertical", command=self.layer_list.yview)
        scrollbar.grid(row=0, column=1, sticky="ns")
        self.layer_list.configure(yscrollcommand=scrollbar.set)

        drawing = ttk.LabelFrame(body, text="Drawing", padding=8)
        drawing.grid(row=3, column=0, sticky="ew", pady=(8, 0))
        ttk.Label(drawing, text="Layer:").grid(row=0, column=0, sticky="w")
        self.draw_layer = tk.StringVar(value=DEFAULT_LAYER)
        self.draw_layer_box = ttk.Combobox(drawing, textvariable=self.draw_layer, values=[DEFAULT_LAYER], width=30)
        self.draw_layer_box.grid(row=0, column=1, sticky="w", padx=(4, 16))
        self.draw_swings = tk.BooleanVar(value=True)
        ttk.Checkbutton(drawing, text="Also draw the door swings that were counted", variable=self.draw_swings).grid(
            row=0, column=2, sticky="w")

        self.tree = make_tree(body, [("story", "Story", 100, "w"), ("room", "Room", 190, "w"),
                                     ("required", "Required", 80, "e"), ("available", "Fits", 80, "e"),
                                     ("result", "Result", 90, "w"), ("notes", "Notes", 260, "w")], height=9)
        self.tree.container.grid(row=4, column=0, sticky="nsew", pady=(8, 0))
        for status, color in STATUS_COLORS.items():
            self.tree.tag_configure(status, foreground="#{:02x}{:02x}{:02x}".format(*color))
        self.tree.tag_configure(NO_FREE_AREA, foreground="#{:02x}{:02x}{:02x}".format(*STATUS_COLORS[TOO_SMALL]))
        self.tree.tag_configure(NOT_READ, foreground="#777777")

        self.window.add_button("Clear highlight", self.clear_highlight)
        self.window.add_button("Export...", self.export)
        self.window.add_button("Draw in rooms", self.draw)
        self.window.add_button("Check", self.check, primary=True)

    # --- settings ---

    def unit_changed(self) -> None:
        name, _metres, default, _decimals = UNITS[self.unit.get()]
        self.unit_label.configure(text=name)
        self.diameter.set(f"{default:g}")
        self.show_rooms()

    def length_text(self, metres: float, unit_label: str | None = None) -> str:
        name, per_unit, _default, decimals = UNITS[unit_label or self.unit.get()]
        return f"{metres / per_unit:.{decimals}f} {name}"

    def read_diameter(self) -> float:
        name, per_unit, _default, _decimals = UNITS[self.unit.get()]
        try:
            value = float(self.diameter.get().replace(",", "."))
        except ValueError:
            raise ArchicadError(f"The diameter is not a number: '{self.diameter.get()}'.") from None
        if not value > 0:
            raise ArchicadError(f"The diameter must be more than 0 {name}.")
        return value * per_unit

    def load_layers(self) -> None:
        try:
            layers = run_tapir("GetAttributesByType", {"attributeType": "Layer"}).get("attributes", [])
        except ArchicadError as e:
            print(f"Cannot read the layers: {e}")
            layers = []
        self.layers = {}
        for layer in sorted(layers, key=lambda a: str(a.get("name", "")).lower()):
            label = str(layer.get("name", ""))
            if label in self.layers:
                label = f"{label} ({layer['index']})"
            self.layers[label] = int(layer["index"])
        chosen = {self.layer_list.get(i) for i in self.layer_list.curselection()}
        self.layer_list.delete(0, "end")
        for index, label in enumerate(self.layers):
            self.layer_list.insert("end", label)
            if label in chosen:
                self.layer_list.selection_set(index)
        self.draw_layer_box.configure(values=list(dict.fromkeys([DEFAULT_LAYER] + list(self.layers))))

    def start(self) -> None:
        with self.window.busy("Reading the layers..."):
            self.load_layers()
        self.window.set_status("Pick the rooms and press Check.")

    # --- reading the model ---

    def read_zones(self) -> list[Room]:
        if self.zone_source.get() == "selection":
            zones = get_elements("selection", ["Zone"])
            if not zones:
                raise ArchicadError("No zone is selected in Archicad.")
            words = []
        else:
            words = [w.strip().lower() for w in self.zone_text.get().split(",") if w.strip()]
            if not words:
                raise ArchicadError("Type a text the zones' names, numbers or categories contain, e.g. WC.")
            zones = get_elements("story" if self.zone_scope.get() == "Current story" else "project", ["Zone"])
        if not zones:
            raise ArchicadError("There is no zone to check.")
        details = get_details_of_elements(zones, ["floorIndex", "details"])
        categories = {}
        try:
            for attribute in run_tapir("GetAttributesByType", {"attributeType": "ZoneCategory"}).get("attributes", []):
                if "attributeId" in attribute:
                    categories[attribute["attributeId"]["guid"].lower()] = str(attribute.get("name") or "")
        except ArchicadError as e:
            print(f"Cannot read the zone categories: {e}")
        stories = get_story_names()
        rooms = []
        for zone, detail in zip(zones, details):
            if "error" in detail:
                continue
            info = detail.get("details") or {}
            category = categories.get(((info.get("categoryAttributeId") or {}).get("guid") or "").lower(), "")
            number, name = str(info.get("numberStr") or "").strip(), str(info.get("name") or "").strip()
            if words and not any(w in f"{number}\n{name}\n{category}".lower() for w in words):
                continue
            floor = int(detail.get("floorIndex", 0))
            room = Room(zone["elementId"], number, name, category, floor, stories.get(floor, str(floor)),
                        zone_polygon(info))
            if room.polygon is None:
                room.notes.append("the zone has no outline")
            rooms.append(room)
        if not rooms:
            raise ArchicadError(f"No zone's name, number or category contains {', '.join(words)}." if words
                                else "None of the selected zones can be read.")
        return rooms

    def classification_labels(self) -> tuple[list[dict], dict[str, str]]:
        """ The classification systems, and the 'ID Name' of every classification item by its GUID. """
        systems = [s["classificationSystemId"] for s in run_command("GetAllClassificationSystems").get(
            "classificationSystems", []) if "classificationSystemId" in s]
        labels: dict[str, str] = {}

        def collect(items: list[dict]) -> None:
            for wrapper in items:
                item = wrapper.get("classificationItem", {})
                if "classificationItemId" in item:
                    labels[item["classificationItemId"]["guid"].lower()] = \
                        f"{item.get('id', '')} {item.get('name', '')}".strip()
                collect(item.get("children", []))

        for system in systems:
            collect(run_command("GetAllClassificationsInSystem", {"classificationSystemId": system}).get(
                "classificationItems", []))
        return systems, labels

    def filter_by_classification(self, objects: list[dict], words: list[str]) -> list[dict]:
        systems, labels = self.classification_labels()
        if not systems:
            raise ArchicadError("The project has no classification system.")
        kept = []
        for chunk in batched(objects, 500):
            answer = run_tapir("GetClassificationsOfElements", {
                "elements": [{"elementId": o["elementId"]} for o in chunk],
                "classificationSystemIds": [{"classificationSystemId": s} for s in systems],
            }).get("elementClassifications", [])
            for obj, entry in zip(chunk, answer):
                texts = []
                for classification in ([] if "error" in entry else entry.get("classificationIds") or []):
                    classification = classification.get("classificationId", classification)
                    guid = ((classification.get("classificationItemId") or {}).get("guid") or "").lower()
                    if guid.strip("0-"):
                        texts.append(labels.get(guid, ""))
                if any(w in text.lower() for w in words for text in texts):
                    kept.append(obj)
        return kept

    def read_objects(self, rooms: list[Room]) -> dict[int, list]:
        """ The outlines of the obstacles by story: the objects near the rooms that the settings count. """
        floors = {r.floor for r in rooms}
        mode = self.obstacle_mode.get()
        layer_indices = {self.layers[self.layer_list.get(i)] for i in self.layer_list.curselection()}
        words = [w.strip().lower() for w in self.classification_text.get().split(",") if w.strip()]
        if mode == "layers" and not layer_indices:
            raise ArchicadError("Pick the layers of the objects that count as obstacles, or choose All objects.")
        if mode == "classification" and not words:
            raise ArchicadError("Type a text the obstacles' classification contains, or choose All objects.")

        reach = {floor: unary_union([r.polygon for r in rooms if r.floor == floor and r.polygon is not None])
                 for floor in floors}
        ids = run_tapir("GetElementsByType", {"elementType": "Object"}).get("elements", [])
        objects = []
        for element, detail in zip(ids, get_details_of_elements(ids, ["floorIndex", "layerIndex", "details"])):
            if "error" in detail:
                continue
            floor = int(detail.get("floorIndex", 0))
            if floor not in floors or reach[floor].is_empty:
                continue
            if mode == "layers" and int(detail.get("layerIndex", -1)) not in layer_indices:
                continue
            origin = (detail.get("details") or {}).get("origin")
            if origin and reach[floor].distance(Point(_xy(origin))) > OBJECT_REACH:
                continue
            objects.append({"elementId": element["elementId"], "floor": floor})
        if mode == "classification" and objects:
            objects = self.filter_by_classification(objects, words)

        outlines: dict[int, list] = {floor: [] for floor in floors}
        for chunk in batched(objects, 100):
            answer = run_tapir("GetDrawingPrimitivesOfElements", {
                "elements": [{"elementId": o["elementId"]} for o in chunk]}).get("drawingPrimitivesOfElements", [])
            for obj, item in zip(chunk, answer):
                if not isinstance(item, dict) or "error" in item:
                    continue
                outline = outline_from_primitives(item.get("primitives"))
                if outline is not None:
                    outlines[obj["floor"]].append(outline)
        return outlines

    def read_solids(self, rooms: list[Room]) -> dict[int, object]:
        """ What the walls, columns and curtain walls near the rooms cover on the floor plan, by story: a zone drawn by
        hand, or one that ignores them, runs through them. """
        floors = {r.floor for r in rooms}
        reach = {floor: shapely.box(*unary_union([r.polygon for r in rooms if r.floor == floor
                                                  and r.polygon is not None]).bounds) for floor in floors
                 if any(r.floor == floor and r.polygon is not None for r in rooms)}
        parts: dict[int, list] = {floor: [] for floor in floors}
        for kind in ("Wall", "Column", "CurtainWall"):
            ids = run_tapir("GetElementsByType", {"elementType": kind}).get("elements", [])
            chosen = [(e, int(d.get("floorIndex", 0))) for e, d in
                      zip(ids, get_details_of_elements(ids, ["floorIndex"]) if ids else [])
                      if "error" not in d and int(d.get("floorIndex", 0)) in reach]
            details = get_details_of_elements([e for e, _floor in chosen], ["details", "floorPlanPolygons"]) \
                if chosen else []
            for (_element, floor), detail in zip(chosen, details):
                for item in detail.get("floorPlanPolygons") or []:
                    outline = [_xy(p) for p in item.get("coordinates") or []]
                    if len(outline) < 4:
                        continue
                    polygon = valid(Polygon(outline))
                    info = detail.get("details") or {}
                    if info.get("circleBased") and not info.get("isSlanted") and not polygon.is_empty:
                        # Archicad gives a round column by its four outermost points only
                        x0, y0, x1, y1 = polygon.bounds
                        if abs((x1 - x0) - (y1 - y0)) < 1e-3:
                            polygon = Point((x0 + x1) / 2.0, (y0 + y1) / 2.0).buffer((x1 - x0) / 2.0, quad_segs=45)
                    if not polygon.is_empty and polygon.intersects(reach[floor]):
                        parts[floor].append(polygon)
        return {floor: unary_union(polygons) for floor, polygons in parts.items() if polygons}

    def read_openings(self, rooms: list[Room], mode: str) -> dict[int, list[Opening]]:
        floors = {r.floor for r in rooms}
        kinds = ["Door"] + (["Window"] if self.windows.get() else [])
        ids = []
        for kind in kinds:
            ids += run_tapir("GetElementsByType", {"elementType": kind}).get("elements", [])
        details = get_details_of_elements(ids, ["type", "id", "floorIndex", "details"])
        chosen = [(e, d) for e, d in zip(ids, details) if "error" not in d and int(d.get("floorIndex", 0)) in floors]
        if not chosen:
            return {}

        owners = list({((d.get("details") or {}).get("ownerElementId") or {}).get("guid") for _e, d in chosen} - {None})
        walls: dict[str, Wall | str] = {}
        owner_ids = [{"elementId": {"guid": guid}} for guid in owners]
        for guid, detail in zip(owners, get_details_of_elements(owner_ids, ["type", "details", "floorPlanPolygons"])):
            if "error" in detail or detail.get("type") != "Wall":
                walls[guid] = "it is not in a wall"
                continue
            try:
                walls[guid] = Wall(detail)
            except (KeyError, TypeError, ValueError):
                walls[guid] = "its wall cannot be read"

        relations = [{}] * len(chosen)
        if mode == "to-zone":
            relations = []
            try:
                for chunk in batched([{"elementId": e["elementId"]} for e, _d in chosen]):
                    relations += run_tapir("GetRelationsOfElements", {"elements": chunk}).get("relations", [])
            except ArchicadError as e:
                raise ArchicadError(f"The zones of the doors cannot be read ({e}). Archicad 25 does not give them: "
                                    "choose Door swings: Every door of the room.") from None
            relations += [{}] * (len(chosen) - len(relations))

        result: dict[int, list[Opening]] = {}
        for (element, detail), relation in zip(chosen, relations):
            d = detail.get("details") or {}
            kind = detail.get("type", "Door")
            wall = walls.get((d.get("ownerElementId") or {}).get("guid"), "it is not in a wall")
            opening = Opening(kind, detail.get("id") or kind.lower(), int(detail.get("floorIndex", 0)),
                              wall if isinstance(wall, Wall) else None,
                              float(d.get("centerOffset") or 0.0), float(d.get("width") or 0.0))
            if not isinstance(wall, Wall):
                opening.problem = wall
            elif wall.curved:
                opening.problem = "its wall is curved"
            elif opening.width <= EPSILON:
                opening.problem = "it has no width"
            sides = (relation or {}).get("openingRelations")
            if isinstance(sides, dict):
                opening.has_relation = bool(sides)
                # Archicad's To zone is the API's fromRoom, its From zone the API's toRoom (compared in #3071)
                opening.to_zone = ((sides.get("fromRoom") or {}).get("guid") or "").lower() or None
                opening.from_zone = ((sides.get("toRoom") or {}).get("guid") or "").lower() or None
            result.setdefault(opening.floor, []).append(opening)
        return result

    # --- the check ---

    def check(self) -> None:
        required = self.read_diameter()
        mode = DOOR_MODES[self.door_mode.get()]
        if run_tapir("GetCurrentWindowType").get("currentWindowType") != "FloorPlan":
            raise ArchicadError("Open the floor plan first: the outlines of the objects are read from it.")
        with self.window.busy("Reading the zones..."):
            rooms = self.read_zones()
            self.window.set_status(f"Reading the objects near {len(rooms)} room(s)...")
            self.window.root.update()
            outlines = self.read_objects(rooms)
            solids = self.read_solids(rooms)
            openings = {}
            if mode != "none":
                self.window.set_status("Reading the doors and their walls...")
                self.window.root.update()
                openings = self.read_openings(rooms, mode)

            self.window.set_status("Finding the largest free circles...")
            self.window.root.update()
            for room in rooms:
                self.measure(room, outlines.get(room.floor, []), openings.get(room.floor, []), mode, required,
                             solids.get(room.floor))

        rooms.sort(key=lambda r: (r.floor, natural_key(r.number), natural_key(r.name)))
        self.rooms = rooms
        self.checked_with = {"required": required, "unit": self.unit.get(), "doors": self.door_mode.get(),
                             "windows": self.windows.get(),
                             "obstacles": self.obstacle_description()}
        self.show_rooms()
        self.highlight()
        failed = sum(1 for r in rooms if r.status in (TOO_SMALL, NO_FREE_AREA))
        fits = sum(1 for r in rooms if r.status == FITS)
        message = f"Checked {len(rooms)} room(s): the circle fits in {fits}, not in {failed}."
        if any(r.status == NOT_READ for r in rooms):
            message += " Some rooms could not be checked (see Notes)."
        self.window.set_status(message, "warning" if failed else "ok")

    def obstacle_description(self) -> str:
        mode = self.obstacle_mode.get()
        if mode == "layers":
            return "Objects on " + ", ".join(self.layer_list.get(i) for i in self.layer_list.curselection())
        if mode == "classification":
            return f"Objects whose classification contains {self.classification_text.get().strip()}"
        return "All objects"

    def measure(self, room: Room, outlines: list, openings: list[Opening], mode: str, required: float,
                solids=None) -> None:
        if room.polygon is None:
            room.status = NOT_READ
            return
        zone = room.polygon
        blocking = [o for o in outlines if o.intersects(zone) and o.intersection(zone).area > EPSILON]
        room.obstacles = len(blocking)
        swings, left_out = [], []
        for opening in openings:
            by_relation = mode == "to-zone" and opening.has_relation
            if by_relation and opening.to_zone != room.guid.lower():
                continue    # it opens into another zone, or out of this one
            side = opening.room_side(zone) if opening.wall is not None else None
            if side is None and not by_relation:
                continue    # not on this zone's edge
            if opening.problem:
                left_out.append(f"{opening.label} ({opening.problem})")
                continue
            if side is None:
                left_out.append(f"{opening.label} (not on the zone's edge)")
                continue
            if mode == "to-zone" and not opening.has_relation:
                # no From/To zone (e.g. the zones were not updated): counted, so the check stays on the safe side
                room.notes.append(f"{opening.label} has no From/To zone, its swing is counted")
            swings.append(opening.swing(side))
        room.swings = swings
        free = zone
        obstacles = [o for o in blocking + swings + ([solids] if solids is not None else []) if not o.is_empty]
        if obstacles:
            free = valid(zone.difference(unary_union(obstacles)))
        circle = largest_circle(free) if not free.is_empty else None
        door_word = "swing" if len(swings) == 1 else "swings"
        room.notes.insert(0, f"{room.obstacles} object(s), {len(swings)} door {door_word}")
        if left_out:
            room.notes.append("swing not counted: " + ", ".join(left_out))
        if circle is None or circle[1] <= EPSILON:
            room.status, room.available, room.center = NO_FREE_AREA, 0.0, None
            return
        room.center, room.available = circle[0], 2.0 * circle[1]
        room.status = FITS if room.available >= required - TOLERANCE else TOO_SMALL

    # --- results ---

    def show_rooms(self) -> None:
        self.tree.delete(*self.tree.get_children())
        if not self.rooms:
            return
        required = self.checked_with.get("required", 0.0)
        for index, room in enumerate(self.rooms):
            checked = room.status in (FITS, TOO_SMALL, NO_FREE_AREA)
            self.tree.insert("", "end", iid=str(index), tags=(room.status,), values=(
                room.story, room.label, self.length_text(required),
                self.length_text(room.available) if checked else "", room.status, "; ".join(room.notes)))

    def highlight(self) -> None:
        shown = [r for r in self.rooms if r.status in (FITS, TOO_SMALL, NO_FREE_AREA)]
        if not shown:
            run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
            return
        run_tapir("HighlightElements", {
            "elements": [{"elementId": r.element_id} for r in shown],
            "highlightedColors": [list(STATUS_COLORS[FITS if r.status == FITS else TOO_SMALL]) + [255] for r in shown],
            "nonHighlightedColor": DIMMED_COLOR,
        })

    def clear_highlight(self) -> None:
        run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
        self.window.set_status("The highlight is cleared.")

    def export(self) -> None:
        if not self.rooms:
            raise ArchicadError("Check first.")
        path = filedialog.asksaveasfilename(
            parent=self.window.root, title="Save the turning circle check", filetypes=FILE_TYPES,
            defaultextension=".xlsx", initialfile=f"Turning circles {datetime.datetime.now():%Y-%m-%d %H%M}.xlsx")
        if not path:
            return
        unit_label = self.checked_with["unit"]
        name, per_unit, _default, decimals = UNITS[unit_label]
        headers = ["Story", "Number", "Name", "Category", f"Required diameter ({name})",
                   f"Available diameter ({name})", "Result", "Notes"]
        rows = []
        for room in self.rooms:
            checked = room.status in (FITS, TOO_SMALL, NO_FREE_AREA)
            rows.append([room.story, room.number, room.name, room.category,
                         round(self.checked_with["required"] / per_unit, decimals),
                         round(room.available / per_unit, decimals) if checked else "",
                         room.status, "; ".join(room.notes)])
        if path.lower().endswith(".xlsx"):
            settings = [["Turning circle", self.length_text(self.checked_with["required"], unit_label)],
                        ["Door swings", self.checked_with["doors"]],
                        ["Windows that open into the room", "Yes" if self.checked_with["windows"] else "No"],
                        ["Obstacles", self.checked_with["obstacles"]],
                        ["Date", f"{datetime.datetime.now():%Y-%m-%d %H:%M}"],
                        ["Note", "A design check, not a sign-off: check the result against the code that applies."]]
            write_workbook(path, [("Rooms", headers, rows), ("Settings", ["Setting", "Value"], settings)])
        else:
            write_table(path, headers, rows)
        self.window.set_status(f"Saved to {path}.", "ok")

    # --- drawing ---

    def drawing_layer(self) -> int:
        """ The index of the drawing layer, created when there is none of that name. """
        name = self.draw_layer.get().strip()
        if not name:
            raise ArchicadError("Type the name of the layer to draw on.")
        self.load_layers()
        if name not in self.layers:
            answer = run_tapir("CreateLayers", {"layerDataArray": [{"name": name}]}).get("attributeIds", [])
            errors = item_errors(answer)
            if errors:
                raise ArchicadError(f"The layer {name} cannot be created: {errors[0]}")
            self.load_layers()
            if name not in self.layers:
                raise ArchicadError(f"The layer {name} was not created.")
        return self.layers[name]

    def earlier_drawing(self, layer: int, rooms: list[Room]) -> list[dict]:
        """ The fills, texts and polylines on the drawing layer inside the rooms to be drawn: what an earlier run drew
        there. Elements of other types, and those outside these rooms, are left alone. """
        floors = {r.floor for r in rooms}
        areas = {floor: unary_union([r.polygon.buffer(0.05) for r in rooms if r.floor == floor]) for floor in floors}
        found = []
        for kind in ("Hatch", "Text", "PolyLine"):
            try:
                ids = run_tapir("GetElementsByType", {"elementType": kind}).get("elements", [])
            except ArchicadError as e:
                print(f"Cannot list the {kind} elements: {e}")
                continue
            for element, detail in zip(ids, get_details_of_elements(ids, ["floorIndex", "layerIndex", "details"])):
                if "error" in detail or int(detail.get("layerIndex", -1)) != layer:
                    continue
                floor = int(detail.get("floorIndex", 0))
                if floor not in areas:
                    continue
                d = detail.get("details") or {}
                point = d.get("position") or d.get("coordinate") or (d.get("coordinates") or [None])[0]
                if point and areas[floor].contains(Point(_xy(point))):
                    found.append({"elementId": element["elementId"]})
        return found

    def draw(self) -> None:
        rooms = [r for r in self.rooms if r.center is not None and r.polygon is not None]
        if not rooms:
            raise ArchicadError("Check first: there is no room with a circle to draw.")
        if run_tapir("GetCurrentWindowType").get("currentWindowType") != "FloorPlan":
            raise ArchicadError("Open the floor plan first.")
        with self.window.busy("Reading the drawing layer..."):
            layer = self.drawing_layer()
            earlier = self.earlier_drawing(layer, rooms)
        layer_name = self.draw_layer.get().strip()
        message = (f"Draw the largest free circle and a text in {len(rooms)} room(s) on the layer {layer_name}"
                   + (", with the door swings that were counted" if self.draw_swings.get() else "") + "?")
        if earlier:
            message += (f"\n\nThe {len(earlier)} fill(s), text(s) and polyline(s) already on that layer inside these "
                        "rooms (an earlier run's drawing) are deleted first.")
        if not self.window.ask_ok_cancel(SCRIPT_NAME, message):
            return

        required = self.checked_with["required"]
        hatches, texts, polylines = [], [], []
        for room in rooms:
            color = DRAW_COLORS[FITS if room.status == FITS else TOO_SMALL]
            rgb = {"red": color[0], "green": color[1], "blue": color[2]}
            hatches.append({"coordinates": circle_points(room.center, room.available / 2.0), "floorInd": room.floor,
                            "layerIndex": layer, "foregroundColor": rgb, "backgroundColor": rgb})
            if room.status == FITS:
                line = f"{self.length_text(required)} fits\n(free {self.length_text(room.available)})"
            else:
                line = f"{self.length_text(required)} does not fit\nfits {self.length_text(room.available)}"
            texts.append({"coordinate": {"x": room.center[0], "y": room.center[1], "z": 0.0}, "text": line,
                          "height": TEXT_HEIGHT_MM, "justification": "Center", "floorIndex": room.floor,
                          "layerIndex": layer})
            if self.draw_swings.get():
                for swing in room.swings:
                    for part in getattr(swing, "geoms", [swing]):
                        if part.geom_type != "Polygon" or part.is_empty:
                            continue
                        points = [{"x": x, "y": y} for x, y in part.exterior.coords]
                        polylines.append({"coordinates": points, "floorInd": room.floor, "layerIndex": layer})

        created, errors = 0, []
        with self.window.busy("Drawing..."):
            for chunk in batched(earlier):
                errors += item_errors(run_tapir("DeleteElements", {"elements": chunk}).get("executionResults", []))
            for command, key, items in (("CreateHatches", "hatchesData", hatches), ("CreatePolylines", "polylinesData",
                                                                                   polylines),
                                        ("CreateTexts", "textsData", texts)):
                for chunk in batched(items, 500):
                    answer = run_tapir(command, {key: chunk}).get("elements", [])
                    created += sum(1 for item in answer if isinstance(item, dict) and "elementId" in item)
                    errors += item_errors(answer)
        for error in errors[:20]:
            print(f"Error: {error}")
        if errors:
            self.window.set_status(f"Drew {created} element(s); {len(errors)} failed, the first: {errors[0]}", "warning")
        else:
            self.window.set_status(f"Drew {created} element(s) on the layer {layer_name}. Running Draw in rooms again "
                                   "replaces them.", "ok")

    def close(self) -> None:
        if self.rooms:
            run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})

    def run(self) -> None:
        self.window.run(on_start=self.start, on_close=self.close)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    TurningCircleCheck().run()
