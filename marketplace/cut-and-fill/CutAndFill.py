# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "quantities-scheduling"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "1.7.2"
# changes = "model"
# ///

"""
Cut and Fill

Measures the excavation (cut) and fill volumes between the existing terrain and the proposed
surface: it reads the top of each surface from the 3D model of the picked meshes (or slabs and
morphs), samples both on a regular grid, optionally inside the zones, fills or closed polylines
picked as boundaries, and sums the differences. The cut, the fill and the net balance are listed
per boundary and in total, in m³, yd³ and ft³, and can be saved to Excel or CSV. On request it
draws the cut and the fill on the floor plan as coloured fills, one colour per band of depth,
with a legend. It never changes the meshes.
"""

import datetime
import math
import sys
import tkinter as tk
from array import array
from dataclasses import dataclass, field
from tkinter import filedialog, ttk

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

SCRIPT_NAME = "Cut and Fill"

# The element types whose top can be a surface, and those that can be a boundary.
SURFACE_TYPES = ("Mesh", "Slab", "Morph")
BOUNDARY_TYPES = ("Zone", "Hatch", "PolyLine")
BOUNDARY_NAMES = {"Zone": "Zone", "Hatch": "Fill", "PolyLine": "Polyline"}

FOOT = 0.3048
CUBIC_YARD = 0.764554857984
CUBIC_FOOT = 0.028316846592
# (label, metres per unit of length) and the volume units the table can show: (label, m³ per unit, decimals)
UNITS = {"Metric (m)": ("m", 1.0), "Imperial (ft)": ("ft", FOOT)}
VOLUME_UNITS = {"m³": (1.0, 1), "yd³": (CUBIC_YARD, 1), "ft³": (CUBIC_FOOT, 0)}
DEFAULT_GRID = {"m": 0.5, "ft": 2.0}
DEFAULT_BAND = {"m": 0.5, "ft": 2.0}

MAX_CELLS = 4_000_000       # beyond this the grid is too fine for the area: the user picks a larger grid size
MAX_BANDS = 6               # the deepest band holds everything deeper
NO_CHANGE = 0.005           # m; a smaller difference is drawn as no change (it is still summed)
ASK_ABOVE_FILLS = 3000      # more fills than this on the plan: ask first
LEGEND_TEXT_MM = 2.5        # the legend's text height on paper
# The bands from the shallowest to the deepest: light to dark red for cut, light to dark blue for fill.
CUT_COLORS = ((0.98, 0.80, 0.78), (0.72, 0.11, 0.11))
FILL_COLORS = ((0.78, 0.86, 0.98), (0.05, 0.28, 0.63))
ARC_SEGMENT_ANGLE = math.radians(5)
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
    if len(points) < 2 or len(points) == 2 and not arcs:  # two points and an arc are a circle or a part of one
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


def bounds(loops: list[list[tuple[float, float]]]) -> tuple[float, float, float, float]:
    xs = [p[0] for loop in loops for p in loop]
    ys = [p[1] for loop in loops for p in loop]
    return min(xs), min(ys), max(xs), max(ys)


@dataclass
class Face:
    """ A face of the top of a surface: its loops in plan (outline and holes), their bounds, and its
    plane as z = a x + b y + c. """
    loops: list[list[tuple[float, float]]]
    box: tuple[float, float, float, float]
    a: float
    b: float
    c: float


def top_faces(geometry: dict) -> list[Face]:
    """ The faces of a 3D model that are not vertical, each with its plane. The sides of a mesh are
    vertical and left out; its bottom is below its top, so the highest face above a point (see
    sample_top) is the top whichever way the faces are oriented. """
    faces = []
    for body in geometry.get("bodies") or []:
        vertices = [(float(v["x"]), float(v["y"]), float(v["z"])) for v in body.get("vertices") or []]
        for polygon in body.get("polygons") or []:
            try:
                outline = [vertices[i] for i in polygon["vertexIds"]]
                holes = [[vertices[i] for i in hole["vertexIds"]] for hole in polygon.get("holes") or []]
            except (IndexError, KeyError, TypeError):
                continue
            if len(outline) < 3:
                continue
            # Newell's normal of the outline
            nx = ny = nz = 0.0
            for p, q in zip(outline, outline[1:] + outline[:1]):
                nx += (p[1] - q[1]) * (p[2] + q[2])
                ny += (p[2] - q[2]) * (p[0] + q[0])
                nz += (p[0] - q[0]) * (p[1] + q[1])
            length = math.sqrt(nx * nx + ny * ny + nz * nz)
            if length < EPSILON or abs(nz) / length < 0.01:
                continue
            x0, y0, z0 = outline[0]
            loops = [[(p[0], p[1]) for p in outline]] + [[(p[0], p[1]) for p in hole] for hole in holes if len(hole) >= 3]
            faces.append(Face(loops, bounds(loops), -nx / nz, -ny / nz, z0 + (nx * x0 + ny * y0) / nz))
    return faces


class Grid:
    """ Square cells of the given size from (x0, y0); a cell is sampled at its centre and has the
    flat index row * columns + column. """

    def __init__(self, box: tuple[float, float, float, float], size: float):
        self.x0, self.y0, self.size = box[0], box[1], size
        self.columns = max(1, math.ceil((box[2] - box[0]) / size - 1e-9))
        self.rows = max(1, math.ceil((box[3] - box[1]) / size - 1e-9))
        self.count = self.columns * self.rows
        self.cell_area = size * size

    def spans(self, loops: list[list[tuple[float, float]]], box: tuple[float, float, float, float]):
        """ (row, y, first column, column after the last) of the cells whose centre is inside the
        loops (even-odd, so holes are left out), row by row. """
        size = self.size
        # one row more on each side: the edges decide, so rounding never leaves out a row of centres on an edge
        first_row = max(0, math.floor((box[1] - self.y0) / size - 0.5))
        last_row = min(self.rows - 1, math.ceil((box[3] - self.y0) / size - 0.5))
        # each edge from the same end, so two faces cross the edge they share at the very same x and a
        # centre on it belongs to exactly one of them
        edges = [sorted((loop[k], loop[(k + 1) % len(loop)])) for loop in loops for k in range(len(loop))]
        for row in range(first_row, last_row + 1):
            y = self.y0 + (row + 0.5) * size
            xs = sorted(a[0] + (y - a[1]) * (b[0] - a[0]) / (b[1] - a[1])
                        for a, b in edges if (a[1] > y) != (b[1] > y))
            for left, right in zip(xs[0::2], xs[1::2]):
                first = max(0, math.ceil((left - self.x0) / size - 0.5))
                end = min(self.columns, math.ceil((right - self.x0) / size - 0.5))
                if first < end:
                    yield row, y, first, end


def sample_top(grid: Grid, faces: list[Face], tick=None) -> array:
    """ The height of the highest face above the centre of each cell, NaN where there is none. """
    heights = array("d", [math.nan]) * grid.count
    x0, size, columns = grid.x0, grid.size, grid.columns
    for number, face in enumerate(faces):
        if tick and number % 500 == 0:
            tick(number, len(faces))
        a, b, c = face.a, face.b, face.c
        for row, y, first, end in grid.spans(face.loops, face.box):
            base = row * columns
            height_at_row = b * y + c
            for column in range(first, end):
                z = a * (x0 + (column + 0.5) * size) + height_at_row
                current = heights[base + column]
                if current != current or z > current:
                    heights[base + column] = z
    return heights


# --- what was picked -----------------------------------------------------------------------------

@dataclass
class Boundary:
    name: str
    loops: list[list[tuple[float, float]]]


@dataclass
class Result:
    name: str
    area: float = 0.0          # m², the cells of the boundary
    measured: float = 0.0      # m², the cells with both surfaces
    cut: float = 0.0           # m³
    fill: float = 0.0          # m³

    @property
    def missing(self) -> float:
        return max(0.0, self.area - self.measured)

    @property
    def net(self) -> float:
        return round(self.fill - self.cut, 6) + 0.0  # equal volumes are 0, not the rounding left of them


@dataclass
class Calculation:
    grid: Grid
    differences: array          # proposed - existing per cell, NaN where not counted
    results: list[Result]       # one per boundary (none without boundaries) ...
    total: Result               # ... and the total, each cell counted once
    unit: str
    metres: float               # metres per unit of length
    grid_size: float            # in the unit
    existing: str
    proposed: str
    boundaries: str
    drawn: list[dict] = field(default_factory=list)


def element_label(detail: dict) -> str:
    kind = BOUNDARY_NAMES.get(detail.get("type"), detail.get("type") or "Element")
    element_id = detail.get("id") or ""
    return f"{kind} {element_id}".strip()


def read_boundary(detail: dict) -> Boundary | None:
    details = detail.get("details") or {}
    kind = detail.get("type")
    if kind == "Zone":
        outline = contour(details.get("polygonOutline"), details.get("polygonArcs"))
        number, name = (details.get("numberStr") or "").strip(), (details.get("name") or "").strip()
        label = " ".join(part for part in (number, name) if part) or element_label(detail)
    else:
        outline = contour(details.get("coordinates"), details.get("arcs"))
        label = element_label(detail)
    if not outline:
        return None
    holes = [contour(h.get("polygonOutline") or h.get("polygonCoordinates"), h.get("polygonArcs"))
             for h in details.get("holes") or []]
    return Boundary(label, [outline] + [h for h in holes if h])


def describe(labels: list[str]) -> str:
    if not labels:
        return "(none)"
    shown = ", ".join(labels[:4])
    return shown + (f" and {len(labels) - 4} more" if len(labels) > 4 else "")


# --- the window ----------------------------------------------------------------------------------

class CutAndFill:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Measures the cut and fill between the existing terrain and the proposed surface. Select the "
            "existing terrain (one or more meshes) and click its Use selection, then the proposed surface "
            "(meshes, slabs or morphs), and optionally zones, fills or closed polylines as boundaries. "
            "Calculate reads the top of both surfaces from the 3D model; the meshes are never changed.",
            min_width=720, min_height=560)
        self.existing: list[dict] = []    # element ids
        self.proposed: list[dict] = []
        self.boundaries: list[dict] = []
        self.labels = {"existing": [], "proposed": [], "boundaries": []}
        self.calculation: Calculation | None = None
        self.drawn: list[dict] = []       # the fills and texts this window drew last
        self._build()

    def _build(self) -> None:
        body = self.window.body
        body.rowconfigure(2, weight=1)

        picks = ttk.LabelFrame(body, text="Surfaces", padding=8)
        picks.grid(row=0, column=0, sticky="ew")
        picks.columnconfigure(1, weight=1)
        self.pick_labels = {}
        rows = [("existing", "Existing terrain:"), ("proposed", "Proposed surface:"), ("boundaries", "Boundaries (optional):")]
        for row, (key, text) in enumerate(rows):
            ttk.Label(picks, text=text).grid(row=row, column=0, sticky="w", pady=2)
            label = ttk.Label(picks, text="(none)", style="Muted.TLabel")
            label.grid(row=row, column=1, sticky="ew", padx=8)
            self.pick_labels[key] = label
            ttk.Button(picks, text="Use selection", command=self.window.guarded(lambda k=key: self.use_selection(k))
                       ).grid(row=row, column=2, sticky="e", pady=2)
            if key == "boundaries":
                ttk.Button(picks, text="Clear", command=self.window.guarded(self.clear_boundaries)
                           ).grid(row=row, column=3, sticky="e", padx=(6, 0))

        settings = ttk.LabelFrame(body, text="Settings", padding=8)
        settings.grid(row=1, column=0, sticky="ew", pady=(8, 0))
        self.unit = tk.StringVar(value="Metric (m)")
        self.grid_size = tk.StringVar(value="0.5")
        self.band_size = tk.StringVar(value="0.5")
        self.volume_unit = tk.StringVar(value="m³")
        ttk.Label(settings, text="Units:").grid(row=0, column=0, sticky="w")
        unit_box = ttk.Combobox(settings, textvariable=self.unit, values=list(UNITS), state="readonly", width=14)
        unit_box.grid(row=0, column=1, sticky="w", padx=(4, 16))
        unit_box.bind("<<ComboboxSelected>>", lambda _e: self.unit_changed())
        ttk.Label(settings, text="Grid size:").grid(row=0, column=2, sticky="w")
        ttk.Entry(settings, textvariable=self.grid_size, width=8).grid(row=0, column=3, sticky="w", padx=4)
        self.grid_unit_label = ttk.Label(settings, text="m")
        self.grid_unit_label.grid(row=0, column=4, sticky="w", padx=(0, 16))
        ttk.Label(settings, text="Depth band:").grid(row=0, column=5, sticky="w")
        ttk.Entry(settings, textvariable=self.band_size, width=8).grid(row=0, column=6, sticky="w", padx=4)
        self.band_unit_label = ttk.Label(settings, text="m")
        self.band_unit_label.grid(row=0, column=7, sticky="w", padx=(0, 16))
        ttk.Label(settings, text="Show volumes in:").grid(row=0, column=8, sticky="w")
        volume_box = ttk.Combobox(settings, textvariable=self.volume_unit, values=list(VOLUME_UNITS),
                                  state="readonly", width=5)
        volume_box.grid(row=0, column=9, sticky="w", padx=4)
        volume_box.bind("<<ComboboxSelected>>", lambda _e: self.show_results())

        results = ttk.LabelFrame(body, text="Volumes", padding=8)
        results.grid(row=2, column=0, sticky="nsew", pady=(8, 0))
        results.columnconfigure(0, weight=1)
        results.rowconfigure(0, weight=1)
        self.tree = make_tree(results, [("name", "Area", 220, "w"), ("area", "Plan area", 100, "e"),
                                        ("cut", "Cut", 100, "e"), ("fill", "Fill", 100, "e"),
                                        ("net", "Net (fill - cut)", 120, "e"), ("missing", "Not covered", 100, "e")],
                              height=8)
        self.tree.container.grid(row=0, column=0, sticky="nsew")
        self.summary = ttk.Label(results, text="", justify="left")
        self.summary.grid(row=1, column=0, sticky="ew", pady=(6, 0))
        results.bind("<Configure>", lambda e: self.summary.configure(wraplength=max(200, e.width - 20)))

        self.window.add_button("Calculate", self.calculate, primary=True)
        self.window.add_button("Draw on plan", self.draw)
        self.window.add_button("Remove drawing", self.remove_drawing)
        self.window.add_button("Export...", self.export)

    # --- settings ---

    def length_unit(self) -> tuple[str, float]:
        return UNITS[self.unit.get()]

    def unit_changed(self) -> None:
        name, _ = self.length_unit()
        self.grid_unit_label.configure(text=name)
        self.band_unit_label.configure(text=name)
        self.grid_size.set(f"{DEFAULT_GRID[name]:g}")
        self.band_size.set(f"{DEFAULT_BAND[name]:g}")
        self.show_results()

    def read_length(self, variable: tk.StringVar, what: str) -> float:
        """ The length in metres. """
        name, metres = self.length_unit()
        try:
            value = float(variable.get().replace(",", "."))
        except ValueError:
            raise ArchicadError(f"The {what} is not a number: '{variable.get()}'.") from None
        if not value > 0:
            raise ArchicadError(f"The {what} must be more than 0 {name}.")
        return value * metres

    # --- picking ---

    def use_selection(self, key: str) -> None:
        selection = run_tapir("GetSelectedElements").get("elements", [])
        if not selection:
            raise ArchicadError("Nothing is selected in Archicad.")
        wanted = BOUNDARY_TYPES if key == "boundaries" else SURFACE_TYPES
        details = get_details_of_elements(selection, ["type", "id"])
        picked, labels, others = [], [], 0
        for element, detail in zip(selection, details):
            if "error" in detail or detail.get("type") not in wanted:
                others += 1
                continue
            picked.append({"elementId": element["elementId"]})
            labels.append(element_label(detail))
        if not picked:
            names = "zones, fills or polylines" if key == "boundaries" else "meshes, slabs or morphs"
            raise ArchicadError(f"The selection holds no {names}.")
        setattr(self, key, picked)
        self.labels[key] = labels
        self.pick_labels[key].configure(text=describe(labels))
        message = f"{len(picked)} element(s) picked."
        if others:
            message += f" {others} selected element(s) of other types are left out."
        self.window.set_status(message, "warning" if others else "ok")

    def clear_boundaries(self) -> None:
        self.boundaries = []
        self.labels["boundaries"] = []
        self.pick_labels["boundaries"].configure(text="(none)")
        self.window.set_status("No boundaries: the whole area where both surfaces are is measured.")

    # --- calculation ---

    def read_faces(self, elements: list[dict], what: str) -> list[Face]:
        faces = []
        for chunk in batched(elements, 50):
            geometries = run_tapir("Get3DGeometryOfElements", {"elements": chunk}).get("geometries3D", [])
            for geometry in geometries:
                if "error" in geometry:
                    raise ArchicadError(f"The 3D model of the {what} could not be read: {item_errors([geometry])[0]}")
                element_faces = top_faces(geometry)
                if not element_faces:
                    raise ArchicadError(f"An element of the {what} has no 3D model. Show its layer and check that "
                                        "the 3D window's filters do not leave it out.")
                faces += element_faces
        return faces

    def read_boundaries(self) -> tuple[list[Boundary], int]:
        """ The boundaries, and how many of the picked elements have no closed outline and are left out. """
        result = []
        for detail in get_details_of_elements(self.boundaries, ["type", "id", "details"]):
            if "error" in detail:
                raise ArchicadError(f"A boundary could not be read: {item_errors([detail])[0]}. Pick the boundaries again.")
            boundary = read_boundary(detail)
            if boundary is None:
                print(f"Skipping {element_label(detail)}: it has no closed outline.")
                continue
            result.append(boundary)
        if not result:
            raise ArchicadError("None of the boundaries has a closed outline.")
        return result, len(self.boundaries) - len(result)

    def calculate(self) -> None:
        if not self.existing or not self.proposed:
            raise ArchicadError("Pick the existing terrain and the proposed surface first (Use selection).")
        if {e["elementId"]["guid"] for e in self.existing} & {e["elementId"]["guid"] for e in self.proposed}:
            raise ArchicadError("The same element is picked as the existing terrain and as the proposed surface.")
        grid_size = self.read_length(self.grid_size, "grid size")
        self.read_length(self.band_size, "depth band")
        unit, metres = self.length_unit()

        with self.window.busy("Reading the 3D model of the surfaces..."):
            existing = self.read_faces(self.existing, "existing terrain")
            proposed = self.read_faces(self.proposed, "proposed surface")
            boundaries, open_boundaries = self.read_boundaries() if self.boundaries else ([], 0)

            if boundaries:
                box = bounds([loop for b in boundaries for loop in b.loops])
            else:
                first, second = bounds([l for f in existing for l in f.loops]), bounds([l for f in proposed for l in f.loops])
                box = (max(first[0], second[0]), max(first[1], second[1]), min(first[2], second[2]), min(first[3], second[3]))
                if box[0] >= box[2] or box[1] >= box[3]:
                    raise ArchicadError("The existing terrain and the proposed surface do not overlap in plan.")
            grid = Grid(box, grid_size)
            if grid.count > MAX_CELLS:
                raise ArchicadError(f"The grid would have {grid.count:,} points. Choose a larger grid size "
                                    f"(at most {MAX_CELLS:,} points).")

            def tick(label):
                def show(done, total):
                    self.window.set_status(f"Sampling the {label}: {done} of {total} faces...")
                    self.window.root.update()
                return show
            low = sample_top(grid, existing, tick("existing terrain"))
            high = sample_top(grid, proposed, tick("proposed surface"))

            self.window.set_status("Summing the volumes...")
            if boundaries:
                masks = []
                for boundary in boundaries:
                    mask = bytearray(grid.count)
                    for row, _y, first, end in grid.spans(boundary.loops, bounds(boundary.loops)):
                        mask[row * grid.columns + first:row * grid.columns + end] = b"\x01" * (end - first)
                    masks.append(mask)
                # a cell inside several boundaries is counted once in the total
                bits = 0
                for mask in masks:
                    bits |= int.from_bytes(mask, "little")
                union = bytearray(bits.to_bytes(grid.count, "little"))
            else:
                masks, union = [], bytearray(b"\x01") * grid.count

            differences = array("d", [math.nan]) * grid.count
            for index in range(grid.count):
                if union[index]:
                    differences[index] = high[index] - low[index]   # NaN where a surface is missing

            def measure(name: str, mask: bytearray, all_cells_count: bool) -> Result:
                result = Result(name)
                for index in range(grid.count):
                    if not mask[index]:
                        continue
                    difference = differences[index]
                    if difference != difference:
                        if all_cells_count:
                            result.area += grid.cell_area
                        continue
                    result.area += grid.cell_area
                    result.measured += grid.cell_area
                    if difference < 0:
                        result.cut -= difference * grid.cell_area
                    else:
                        result.fill += difference * grid.cell_area
                return result

            results = [measure(b.name, m, True) for b, m in zip(boundaries, masks)]
            total = measure("Total" if boundaries else "Where both surfaces are", union, bool(boundaries))

        self.calculation = Calculation(grid, differences, results, total, unit, metres, grid_size / metres,
                                       describe(self.labels["existing"]), describe(self.labels["proposed"]),
                                       describe(self.labels["boundaries"]))
        self.show_results()
        if total.measured <= 0:
            self.window.set_status("The two surfaces have no point in common inside the boundaries.", "warning")
        elif total.missing > 0:
            self.window.set_status("Calculated. Part of the area is not covered by both surfaces (Not covered): "
                                   "it is left out of the volumes.", "warning")
        elif open_boundaries:
            self.window.set_status(f"Calculated. {open_boundaries} of the boundaries have no closed outline and are "
                                   "left out.", "warning")
        else:
            self.window.set_status(f"Calculated on {grid.count:,} grid points.", "ok")

    # --- results ---

    def area_text(self, square_metres: float) -> str:
        unit, metres = self.length_unit()
        return f"{square_metres / (metres * metres):,.1f} {unit}²"

    def volume_text(self, cubic_metres: float, unit: str | None = None, signed: bool = False) -> str:
        unit = unit or self.volume_unit.get()
        per_unit, decimals = VOLUME_UNITS[unit]
        value = cubic_metres / per_unit
        return f"{value:+,.{decimals}f} {unit}" if signed else f"{value:,.{decimals}f} {unit}"

    def show_results(self) -> None:
        self.tree.delete(*self.tree.get_children())
        calculation = self.calculation
        if calculation is None:
            return
        for result in calculation.results + [calculation.total]:
            self.tree.insert("", "end", values=(
                result.name, self.area_text(result.area), self.volume_text(result.cut), self.volume_text(result.fill),
                self.volume_text(result.net, signed=True), self.area_text(result.missing) if result.missing else ""))
        total = calculation.total
        lines = [f"Total cut {self.volume_text(total.cut, 'm³')} = {self.volume_text(total.cut, 'yd³')} = "
                 f"{self.volume_text(total.cut, 'ft³')}",
                 f"Total fill {self.volume_text(total.fill, 'm³')} = {self.volume_text(total.fill, 'yd³')} = "
                 f"{self.volume_text(total.fill, 'ft³')}",
                 f"Net balance {self.volume_text(total.net, 'm³', True)} = {self.volume_text(total.net, 'yd³', True)} "
                 f"({'more fill than cut: soil to bring in' if total.net > 0 else 'more cut than fill: soil to take away' if total.net < 0 else 'balanced'})",
                 f"Grid {calculation.grid_size:g} {calculation.unit}, {calculation.grid.count:,} points. "
                 "Not covered: area inside a boundary where one of the surfaces is missing, left out of the volumes."]
        self.summary.configure(text="\n".join(lines))

    def export(self) -> None:
        calculation = self.calculation
        if calculation is None:
            raise ArchicadError("Calculate first.")
        path = filedialog.asksaveasfilename(
            parent=self.window.root, title="Save the volumes", filetypes=FILE_TYPES, defaultextension=".xlsx",
            initialfile=f"Cut and fill {datetime.datetime.now():%Y-%m-%d %H%M}.xlsx")
        if not path:
            return
        unit, metres = calculation.unit, calculation.metres
        headers = ["Area", f"Plan area ({unit}²)", f"Not covered ({unit}²)",
                   "Cut (m³)", "Fill (m³)", "Net, fill - cut (m³)",
                   "Cut (yd³)", "Fill (yd³)", "Net, fill - cut (yd³)",
                   "Cut (ft³)", "Fill (ft³)", "Net, fill - cut (ft³)"]
        rows = []
        for result in calculation.results + [calculation.total]:
            row = [result.name, round(result.area / metres ** 2, 2), round(result.missing / metres ** 2, 2)]
            for per_unit in (1.0, CUBIC_YARD, CUBIC_FOOT):
                row += [round(result.cut / per_unit, 2), round(result.fill / per_unit, 2), round(result.net / per_unit, 2)]
            rows.append(row)
        if path.lower().endswith(".xlsx"):
            settings = [["Existing terrain", calculation.existing], ["Proposed surface", calculation.proposed],
                        ["Boundaries", calculation.boundaries],
                        ["Grid size", f"{calculation.grid_size:g} {unit}"], ["Grid points", calculation.grid.count],
                        ["Date", f"{datetime.datetime.now():%Y-%m-%d %H:%M}"]]
            write_workbook(path, [("Volumes", headers, rows), ("Settings", ["Setting", "Value"], settings)])
        else:
            write_table(path, headers, rows)
        self.window.set_status(f"Saved to {path}.", "ok")

    # --- drawing ---

    def bands(self) -> list[tuple[str, int, tuple[float, float, float]]]:
        """ (kind, band number from 1, colour) of every band, cut first. """
        result = []
        for kind, (light, dark) in (("cut", CUT_COLORS), ("fill", FILL_COLORS)):
            for number in range(1, MAX_BANDS + 1):
                t = (number - 1) / (MAX_BANDS - 1)
                result.append((kind, number, tuple(l + (d - l) * t for l, d in zip(light, dark))))
        return result

    def draw(self) -> None:
        calculation = self.calculation
        if calculation is None:
            raise ArchicadError("Calculate first.")
        if run_tapir("GetCurrentWindowType").get("currentWindowType") != "FloorPlan":
            raise ArchicadError("Open the floor plan first: the drawing goes on the current story of the floor plan.")
        band = self.read_length(self.band_size, "depth band")
        grid = calculation.grid

        def key(index: int):
            difference = calculation.differences[index]
            if difference != difference or abs(difference) < NO_CHANGE:
                return None
            return ("cut" if difference < 0 else "fill", min(MAX_BANDS, max(1, math.ceil(abs(difference) / band - 1e-9))))

        # runs of cells of the same band along each row, then the same runs on the rows above joined into rectangles
        rectangles, open_runs = [], {}
        for row in range(grid.rows + 1):
            runs = {}
            if row < grid.rows:
                column = 0
                while column < grid.columns:
                    current = key(row * grid.columns + column)
                    end = column + 1
                    while end < grid.columns and key(row * grid.columns + end) == current:
                        end += 1
                    if current is not None:
                        runs[(column, end, current)] = open_runs.pop((column, end, current), row)
                    column = end
            for (column, end, current), first_row in open_runs.items():
                rectangles.append((column, end, first_row, row, current))
            open_runs = runs

        if not rectangles:
            raise ArchicadError(f"There is no cut or fill deeper than {NO_CHANGE * 1000:g} mm to draw.")
        if len(rectangles) > ASK_ABOVE_FILLS and not self.window.ask_ok_cancel(
                SCRIPT_NAME, f"The drawing needs {len(rectangles):,} fills. A larger grid size needs fewer. Draw anyway?"):
            return
        replacing = " The drawing made before by this window is deleted first." if self.drawn else ""
        if not self.window.ask_ok_cancel(SCRIPT_NAME, f"Draw {len(rectangles):,} coloured fills and a legend on the "
                                                       f"current story of the floor plan, on the current layer?{replacing}"
                                                       "\n\nThe meshes are not changed."):
            return

        colors = {(kind, number): color for kind, number, color in self.bands()}
        unit, metres = calculation.unit, calculation.metres
        size = grid.size

        def rgb(color):
            return {"red": color[0], "green": color[1], "blue": color[2]}

        def fill(x1, y1, x2, y2, color):
            return {"coordinates": [{"x": x1, "y": y1}, {"x": x2, "y": y1}, {"x": x2, "y": y2}, {"x": x1, "y": y2}],
                    "contourPenIndex": 0, "foregroundColor": rgb(color), "backgroundColor": rgb(color)}

        story = run_tapir("GetStories").get("actStory", 0)
        hatches = [fill(grid.x0 + column * size, grid.y0 + first_row * size, grid.x0 + end * size,
                        grid.y0 + last_row * size, colors[current])
                   for column, end, first_row, last_row, current in rectangles]
        for hatch in hatches:
            hatch["floorInd"] = story

        # the legend, right of the grid, sized for the drawing scale of the floor plan
        try:
            scale = float(run_tapir("GetCurrentWindowDrawingScale").get("scale") or 100.0)
        except ArchicadError:
            scale = 100.0
        text_height = LEGEND_TEXT_MM * scale / 1000.0
        step = text_height * 2.2
        x = grid.x0 + grid.columns * size + text_height * 4
        y = grid.y0 + grid.rows * size
        texts = []

        def text(content: str, at_y: float, indent: float = 0.0):
            texts.append({"coordinate": {"x": x + indent, "y": at_y, "z": 0.0}, "text": content,
                          "height": LEGEND_TEXT_MM, "floorIndex": story})

        text("Cut and fill (proposed - existing)", y)
        y -= step
        used = sorted({current for *_rest, current in rectangles}, key=lambda k: (k[0] != "cut", k[1]))
        for kind, number in used:
            low, high = (number - 1) * band / metres, number * band / metres
            depth = f"over {low:.2f} {unit}" if number == MAX_BANDS else f"{low:.2f} - {high:.2f} {unit}"
            swatch = text_height * 1.6
            legend = fill(x, y - swatch * 0.2, x + swatch, y + swatch * 0.8, colors[(kind, number)])
            legend["floorInd"] = story
            hatches.append(legend)
            text(f"{kind.capitalize()} {depth}", y, swatch + text_height)
            y -= step
        total = calculation.total
        y -= step * 0.5
        text(f"Cut {self.volume_text(total.cut, 'm³')} ({self.volume_text(total.cut, 'yd³')})", y)
        text(f"Fill {self.volume_text(total.fill, 'm³')} ({self.volume_text(total.fill, 'yd³')})", y - step)
        text(f"Net {self.volume_text(total.net, 'm³', True)} ({self.volume_text(total.net, 'yd³', True)}), "
             f"grid {calculation.grid_size:g} {unit}", y - 2 * step)

        with self.window.busy("Drawing..."):
            if self.drawn:
                self._delete(self.drawn)
                self.drawn = []
            created, errors = [], []
            for chunk in batched(hatches, 1000):
                answer = run_tapir("CreateHatches", {"hatchesData": chunk}).get("elements", [])
                created += [item for item in answer if "elementId" in item]
                errors += item_errors(answer)
            answer = run_tapir("CreateTexts", {"textsData": texts}).get("elements", [])
            created += [item for item in answer if "elementId" in item]
            errors += item_errors(answer)
            self.drawn = [{"elementId": item["elementId"]} for item in created]
        for error in errors[:20]:
            print(f"Error: {error}")
        if errors:
            self.window.set_status(f"Drew {len(created):,} elements; {len(errors)} failed, the first: {errors[0]}", "warning")
        else:
            self.window.set_status(f"Drew {len(hatches):,} fills and {len(texts)} texts. Remove drawing deletes them.", "ok")

    def _delete(self, elements: list[dict]) -> list[str]:
        errors = []
        for chunk in batched(elements):
            errors += item_errors(run_tapir("DeleteElements", {"elements": chunk}).get("executionResults", []))
        return errors

    def remove_drawing(self) -> None:
        if not self.drawn:
            raise ArchicadError("This window has drawn nothing yet.")
        with self.window.busy("Removing the drawing..."):
            errors = self._delete(self.drawn)
            self.drawn = []
        if errors:
            self.window.set_status(f"Removed the drawing; {len(errors)} element(s) were not deleted: {errors[0]}", "warning")
        else:
            self.window.set_status("Removed the drawing.", "ok")

    def run(self) -> None:
        self.window.run()


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    CutAndFill().run()
