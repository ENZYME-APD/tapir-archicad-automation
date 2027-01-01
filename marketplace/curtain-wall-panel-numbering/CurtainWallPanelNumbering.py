# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "element-data-properties"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "3.0.0"
# changes = "model"
# ///

"""
Curtain Wall Panel Numbering

Numbers every panel of the chosen curtain walls by its place on the facade:
it sorts the panels of each curtain wall into rows (by height) and columns
(along the curtain wall), builds an ID such as CW1-A03 from a pattern, writes
it to the panels' Element ID in one Undo step, can label each panel, and lists
the panels with their size, area and class in a table you can save to Excel or
CSV, with a count of the panels of each class and size.

For Archicad with the Tapir Add-On 3.0.0 or later.
"""

import json
import math
import sys
import time
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, ttk

try:
    from utilities.archicad import (ArchicadError, batched, get_details_of_elements, get_elements, item_errors,
                                    run_tapir)
    from utilities.export import FILE_TYPES, write_table, write_workbook
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

SCRIPT_NAME = "Curtain Wall Panel Numbering"
SCOPES = {
    "Selected curtain walls": "selection",
    "Current story": "story",
    "Whole project": "project",
}
ROW_STYLES = ["Letters (A, B, C)", "Numbers (1, 2, 3)"]
ROWS_FROM = ["Bottom", "Top"]
COLUMNS_FROM = ["Left", "Right"]
OUTSIDE = {
    "Automatic (away from the building)": "auto",
    "Left of the reference line": "left",
    "Right of the reference line": "right",
}
UNITS = {"metric": "Metric (mm, m²)", "imperial": "Imperial (ft-in, sq ft)"}
DEFAULT_TOLERANCE = {"metric": "100", "imperial": "4"}  # mm, in
DEFAULT_PATTERN = "{wall}-{row}{column}"
LABEL_TEXTS = {
    "The new ID as text": "text",
    "The Label tool's settings (e.g. an ID autotext)": "tool",
}

INCH = 0.0254
SQ_FOOT = 0.09290304
EPSILON = 1e-9


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


SETTINGS_FILE = settings_folder() / "CurtainWallPanelNumbering.json"


################################
# GEOMETRY
################################

def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def length(a) -> float:
    return math.sqrt(dot(a, a))


def normalized(a):
    size = length(a)
    return (a[0] / size, a[1] / size, a[2] / size) if size > EPSILON else None


def point3(coordinate: dict) -> tuple[float, float, float]:
    return (float(coordinate.get("x", 0.0)), float(coordinate.get("y", 0.0)), float(coordinate.get("z", 0.0)))


def polygon_normal(points):
    """ Newell's normal of a planar 3D polygon; its length is twice the polygon's area. """
    nx = ny = nz = 0.0
    for i, a in enumerate(points):
        b = points[(i + 1) % len(points)]
        nx += (a[1] - b[1]) * (a[2] + b[2])
        ny += (a[2] - b[2]) * (a[0] + b[0])
        nz += (a[0] - b[0]) * (a[1] + b[1])
    return (nx, ny, nz)


def panel_measures(points, along) -> tuple[float, float, float]:
    """ Width, height and area of a panel in its own plane: the width along the curtain wall (horizontal in the
    panel's plane), the height across it (the vertical, or the slope of a slanted curtain wall). """
    normal = polygon_normal(points)
    area = length(normal) / 2
    n = normalized(normal)
    if n is None:
        return 0.0, 0.0, 0.0
    u = normalized(cross((0.0, 0.0, 1.0), n))
    if u is None:  # a horizontal panel: its width runs along the curtain wall
        u = normalized((along[0], along[1], 0.0)) or (1.0, 0.0, 0.0)
    v = cross(n, u)
    us = [dot(p, u) for p in points]
    vs = [dot(p, v) for p in points]
    return max(us) - min(us), max(vs) - min(vs), area


def cluster(values: list[float], tolerance: float) -> list[int]:
    """ The group of each value: sorted values closer than the tolerance to the previous one share a group. """
    order = sorted(range(len(values)), key=lambda i: values[i])
    groups = [0] * len(values)
    group = -1
    previous = None
    for i in order:
        if previous is None or values[i] - previous > tolerance:
            group += 1
        groups[i] = group
        previous = values[i]
    return groups


def row_name(index: int, style: str, digits: int) -> str:
    """ index 0 is the first row: A, B, ... Z, AA, AB, ... or 1, 2, 3 with leading zeros. """
    if style == ROW_STYLES[1]:
        return f"{index + 1:0{digits}d}"
    name = ""
    n = index + 1
    while n > 0:
        n, rest = divmod(n - 1, 26)
        name = chr(ord("A") + rest) + name
    return name


def fill_pattern(pattern: str, values: dict[str, str]) -> str:
    """ Plain replacement, so braces the user types elsewhere in the pattern never raise. """
    for key, value in values.items():
        pattern = pattern.replace("{" + key + "}", value)
    return pattern


def parse_number(text) -> float | None:
    try:
        value = float(str(text).strip().replace(",", "."))
    except ValueError:
        return None
    return value if math.isfinite(value) else None


################################
# UNITS
################################

def feet_and_inches(metres: float) -> str:
    sixteenths = round(metres / INCH * 16)
    feet, rest = divmod(sixteenths, 12 * 16)
    inches, fraction = divmod(rest, 16)
    text = f"{feet}'-{inches}"
    if fraction:
        gcd = math.gcd(fraction, 16)
        text += f" {fraction // gcd}/{16 // gcd}"
    return text + '"'


def fmt_length(metres: float, unit: str) -> str:
    return feet_and_inches(metres) if unit == "imperial" else f"{metres * 1000:.0f}"


def fmt_area(square_metres: float, unit: str) -> str:
    return f"{square_metres / SQ_FOOT:.2f}" if unit == "imperial" else f"{square_metres:.2f}"


def length_heading(unit: str) -> str:
    return "ft-in" if unit == "imperial" else "mm"


def area_heading(unit: str) -> str:
    return "sq ft" if unit == "imperial" else "m²"


def size_key(metres: float, unit: str) -> int:
    """ Sizes that round to the same mm (or 1/16 in) count as the same size in the summary. """
    return round(metres / INCH * 16) if unit == "imperial" else round(metres * 1000)


################################
# SCRIPT
################################

class PanelNumbering:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Sorts the panels of each curtain wall into rows (by height) and columns (along the curtain wall, "
            "segment by segment) and gives each an ID from the pattern: {wall} is the curtain wall's Element ID, "
            "{row} and {column} the panel's row and column, {segment} the number of its segment. Hidden and "
            "degenerate panels are left out. Nothing is changed until you press Write IDs and confirm.",
            min_width=860, min_height=720)
        self.walls: list[dict] = []
        self.panels: list[dict] = []  # the numbered panels, in table order
        self.left_out = {"hidden": 0, "degenerate": 0, "unreadable": 0}
        self._previous_unit = "metric"  # the unit the tolerance is written in
        self._build_body()
        self.window.add_button("Read panels", self.read_panels)
        self.export_button = self.window.add_button("Export...", self.export)
        self.write_button = self.window.add_button("Write IDs", self.write_ids, primary=True)
        self.export_button.state(["disabled"])
        self.write_button.state(["disabled"])
        self._load_settings()  # after the buttons, as a loaded setting updates the preview

    # ---- window ----

    def _build_body(self) -> None:
        body = self.window.body
        body.columnconfigure(0, weight=1)
        body.rowconfigure(2, weight=3)
        body.rowconfigure(4, weight=1)

        options = ttk.LabelFrame(body, text="Numbering", padding=(10, 6))
        options.grid(row=0, column=0, sticky="ew")
        self.scope = tk.StringVar(value=list(SCOPES)[0])
        self.pattern = tk.StringVar(value=DEFAULT_PATTERN)
        self.row_style = tk.StringVar(value=ROW_STYLES[0])
        self.rows_from = tk.StringVar(value=ROWS_FROM[0])
        self.columns_from = tk.StringVar(value=COLUMNS_FROM[0])
        self.outside = tk.StringVar(value=list(OUTSIDE)[0])
        self.row_digits = tk.StringVar(value="1")
        self.column_digits = tk.StringVar(value="2")
        self.unit = tk.StringVar(value=UNITS["metric"])
        self.tolerance = tk.StringVar(value=DEFAULT_TOLERANCE["metric"])
        self.place_labels = tk.BooleanVar(value=False)
        self.label_text = tk.StringVar(value=list(LABEL_TEXTS)[0])

        def combo(var, values, width):
            return ttk.Combobox(options, textvariable=var, values=list(values), state="readonly", width=width)

        self.tolerance_label = ttk.Label(options, text="")
        fields = [
            ("Curtain walls:", combo(self.scope, SCOPES, 22)),
            ("ID pattern:", ttk.Entry(options, textvariable=self.pattern, width=24)),
            ("Rows:", combo(self.row_style, ROW_STYLES, 22)),
            ("Rows counted from the:", combo(self.rows_from, ROWS_FROM, 10)),
            ("Digits of row numbers:", ttk.Spinbox(options, textvariable=self.row_digits, from_=1, to=4, width=6)),
            ("Columns counted from the:", combo(self.columns_from, COLUMNS_FROM, 10)),
            ("Digits of columns:", ttk.Spinbox(options, textvariable=self.column_digits, from_=1, to=4, width=6)),
            ("Outside face:", combo(self.outside, OUTSIDE, 30)),
            ("Units:", combo(self.unit, UNITS.values(), 22)),
            (self.tolerance_label, ttk.Entry(options, textvariable=self.tolerance, width=8)),
        ]
        for i, (label, widget) in enumerate(fields):
            if isinstance(label, str):
                label = ttk.Label(options, text=label)
            label.grid(row=i // 2, column=(i % 2) * 2, sticky="w", pady=2, padx=(0 if i % 2 == 0 else 16, 0))
            widget.grid(row=i // 2, column=(i % 2) * 2 + 1, sticky="w", padx=(6, 0), pady=2)

        labels = ttk.Frame(options)
        labels.grid(row=5, column=0, columnspan=4, sticky="w", pady=(4, 2))
        ttk.Checkbutton(labels, text="Also place a label on each panel, in the current window, with:",
                        variable=self.place_labels).pack(side="left")
        ttk.Combobox(labels, textvariable=self.label_text, values=list(LABEL_TEXTS), state="readonly",
                     width=40).pack(side="left", padx=(6, 0))

        ttk.Label(body, text="Columns are counted as you see the facade from outside. Panels whose centres are "
                             "closer than the tolerance share a row or a column. Doors and windows placed as "
                             "panels are numbered too; their class shows which they are.",
                  style="Muted.TLabel", wraplength=820).grid(row=1, column=0, sticky="w", pady=(6, 4))

        self.tree = make_tree(body, [
            ("wall", "Curtain wall", 110, "w"),
            ("row", "Row", 50, "w"),
            ("column", "Column", 60, "w"),
            ("current", "Current ID", 110, "w"),
            ("new", "New ID", 110, "w"),
            ("class", "Class", 120, "w"),
            ("width", "Width", 80, "e"),
            ("height", "Height", 80, "e"),
            ("area", "Area", 70, "e"),
            ("status", "Status", 120, "w"),
        ], height=12)
        self.tree.container.grid(row=2, column=0, sticky="nsew")

        ttk.Label(body, text="Panels of each class and size:").grid(row=3, column=0, sticky="w", pady=(8, 2))
        self.summary = make_tree(body, [
            ("class", "Class", 200, "w"),
            ("width", "Width", 90, "e"),
            ("height", "Height", 90, "e"),
            ("count", "Panels", 70, "e"),
            ("area", "Total area", 90, "e"),
        ], height=5)
        self.summary.container.grid(row=4, column=0, sticky="nsew")

        for var in (self.pattern, self.row_style, self.rows_from, self.columns_from, self.row_digits,
                    self.column_digits, self.tolerance, self.place_labels):
            var.trace_add("write", lambda *_: self._update_preview())
        self.unit.trace_add("write", lambda *_: self._unit_changed())
        # a new scope or outside face needs a new read, not only a new preview
        for var in (self.scope, self.outside):
            var.trace_add("write", lambda *_: self._clear())
        self._show_tolerance_label()

    def _unit_key(self) -> str:
        return next((key for key, label in UNITS.items() if label == self.unit.get()), "metric")

    def _show_tolerance_label(self) -> None:
        self.tolerance_label.configure(text=f"Tolerance ({'in' if self._unit_key() == 'imperial' else 'mm'}):")

    def _unit_changed(self) -> None:
        # keep the same tolerance in the other unit
        tolerance = self._tolerance(self._previous_unit)
        self._previous_unit = self._unit_key()
        self._show_tolerance_label()
        if tolerance is not None:
            value = tolerance / INCH if self._previous_unit == "imperial" else tolerance * 1000
            self.tolerance.set(f"{value:.4g}")
        self._update_preview()

    @staticmethod
    def _digits_of(var: tk.StringVar) -> int:
        try:
            return max(1, min(4, int(var.get())))
        except ValueError:
            return 1

    def _tolerance(self, unit: str | None = None) -> float | None:
        """ The tolerance in metres; None when it is not a number of 0 or more. """
        value = parse_number(self.tolerance.get())
        if value is None or value < 0:
            return None
        return value * INCH if (unit or self._unit_key()) == "imperial" else value / 1000

    # ---- settings ----

    def _settings(self) -> dict:
        return {"scope": self.scope.get(), "pattern": self.pattern.get(), "rowStyle": self.row_style.get(),
                "rowsFrom": self.rows_from.get(), "columnsFrom": self.columns_from.get(),
                "outside": self.outside.get(), "rowDigits": self.row_digits.get(),
                "columnDigits": self.column_digits.get(), "unit": self._unit_key(),
                "tolerance": self.tolerance.get(), "placeLabels": self.place_labels.get(),
                "labelText": self.label_text.get()}

    def _load_settings(self) -> None:
        try:
            data = json.loads(SETTINGS_FILE.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            return
        if not isinstance(data, dict):
            return
        choices = [("scope", self.scope, SCOPES), ("rowStyle", self.row_style, ROW_STYLES),
                   ("rowsFrom", self.rows_from, ROWS_FROM), ("columnsFrom", self.columns_from, COLUMNS_FROM),
                   ("outside", self.outside, OUTSIDE), ("labelText", self.label_text, LABEL_TEXTS)]
        for key, var, allowed in choices:
            if data.get(key) in allowed:
                var.set(data[key])
        if data.get("unit") in UNITS:
            self._previous_unit = data["unit"]
            self.unit.set(UNITS[data["unit"]])
        for key, var in (("pattern", self.pattern), ("rowDigits", self.row_digits),
                         ("columnDigits", self.column_digits), ("tolerance", self.tolerance)):
            if isinstance(data.get(key), str) and data[key].strip():
                var.set(data[key])
        if isinstance(data.get("placeLabels"), bool):
            self.place_labels.set(data["placeLabels"])
        self._show_tolerance_label()

    def save_settings(self) -> None:
        try:
            SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
            SETTINGS_FILE.write_text(json.dumps(self._settings(), indent=2), encoding="utf-8")
        except OSError as e:
            print(f"Cannot save the settings to {SETTINGS_FILE}: {e}")

    # ---- reading ----

    def _building_centre(self) -> tuple[float, float] | None:
        """ The middle of the plan extent of every wall and curtain wall of the project: the side of a curtain wall
        facing away from it is taken as its outside. """
        elements = []
        for element_type in ("Wall", "CurtainWall"):
            try:
                elements += run_tapir("GetElementsByType", {"elementType": element_type}).get("elements", [])
            except ArchicadError as e:
                print(f"Skipping {element_type}: {e}")
        boxes = []
        for chunk in batched(elements):
            boxes += run_tapir("Get3DBoundingBoxes", {"elements": chunk}).get("boundingBoxes3D", [])
        boxes = [b["boundingBox3D"] for b in boxes if isinstance(b, dict) and "boundingBox3D" in b]
        if not boxes:
            return None
        return ((min(b["xMin"] for b in boxes) + max(b["xMax"] for b in boxes)) / 2,
                (min(b["yMin"] for b in boxes) + max(b["yMax"] for b in boxes)) / 2)

    @staticmethod
    def _outside_is_left(reference: list[tuple[float, float]], centre: tuple[float, float] | None) -> bool | None:
        """ Whether the outside of the curtain wall is on the left of its reference line, walking from its start to
        its end: the side facing away from the centre, summed over the segments by their length. """
        if centre is None:
            return None
        score = 0.0
        for a, b in zip(reference, reference[1:]):
            dx, dy = b[0] - a[0], b[1] - a[1]
            middle = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
            # the left normal (-dy, dx), weighted by the segment's length
            score += (middle[0] - centre[0]) * -dy + (middle[1] - centre[1]) * dx
        if abs(score) < 1e-6:
            return None
        return score > 0

    def read_panels(self) -> None:
        self.walls = []
        self.panels = []
        self.left_out = {"hidden": 0, "degenerate": 0, "unreadable": 0}
        scope = SCOPES[self.scope.get()]
        outside_mode = OUTSIDE[self.outside.get()]

        with self.window.busy("Reading the curtain walls..."):
            # the filter of the current story goes by what the floor plan shows, not by the home story, so read all
            walls = get_elements("project" if scope == "story" else scope, ["CurtainWall"])
            wall_details = get_details_of_elements(walls, ["id", "floorIndex", "details"])
            if scope == "story":
                current = run_tapir("GetStories").get("actStory")
                kept = [i for i, d in enumerate(wall_details) if d.get("floorIndex") == current]
                walls, wall_details = [walls[i] for i in kept], [wall_details[i] for i in kept]
            if not walls:
                self._update_preview()
                where = {"selection": "selected", "story": "on the current story", "project": "in the project"}[scope]
                self.window.set_status(f"There are no curtain walls {where}. "
                                       + ("Select curtain walls in Archicad first." if scope == "selection" else ""),
                                       "warning")
                return
            subelements = []
            for chunk in batched(walls):
                subelements += run_tapir("GetSubelementsOfHierarchicalElements", {"elements": chunk}).get("subelements", [])
            centre = self._building_centre() if outside_mode == "auto" else None

        wall_of_panel: list[int] = []
        panel_ids = []
        subelements += [{}] * (len(walls) - len(subelements))
        for index, (element, detail, subs) in enumerate(zip(walls, wall_details, subelements)):
            details = detail.get("details", {}) if isinstance(detail, dict) else {}
            reference = [(float(c.get("x", 0.0)), float(c.get("y", 0.0))) for c in details.get("referenceLine") or []]
            if outside_mode == "auto":
                left = self._outside_is_left(reference, centre)
                guessed = left is None
                left = bool(left)  # no building to tell from: right of the reference line, as set by hand
            else:
                left, guessed = outside_mode == "left", False
            name = (detail.get("id") or "").strip() if isinstance(detail, dict) else ""
            self.walls.append({"elementId": element["elementId"], "name": name or f"CW{index + 1}",
                               "reference": reference, "outsideLeft": left, "outsideGuessed": guessed})
            for panel in (subs or {}).get("cWallPanels") or []:
                panel_ids.append(panel)
                wall_of_panel.append(index)

        if not panel_ids:
            self._update_preview()
            self.window.set_status(f"The {len(walls)} curtain walls have no panels to number.", "warning")
            return

        with self.window.busy(f"Reading {len(panel_ids)} panels of {len(walls)} curtain walls..."):
            panel_details = get_details_of_elements(panel_ids, ["id", "details"])
        panel_details += [{}] * (len(panel_ids) - len(panel_details))

        for element, wall_index, detail in zip(panel_ids, wall_of_panel, panel_details):
            panel = self._read_panel(element, self.walls[wall_index], detail)
            if panel is not None:
                self.panels.append(panel)
        self._update_preview()

    def _read_panel(self, element: dict, wall: dict, detail: dict) -> dict | None:
        details = detail.get("details") if isinstance(detail, dict) else None
        if not details or "error" in detail:
            self.left_out["unreadable"] += 1
            return None
        if details.get("isHidden"):
            self.left_out["hidden"] += 1
            return None
        if details.get("isDegenerate"):
            self.left_out["degenerate"] += 1
            return None
        points = [point3(c) for c in details.get("polygonCoordinates") or []]
        if len(points) < 3:
            self.left_out["degenerate"] += 1
            return None
        level = float(details.get("homeStoryLevel", 0.0))
        average = tuple(sum(p[i] for p in points) / len(points) for i in range(3))
        centre = point3(details["centroid"]) if isinstance(details.get("centroid"), dict) else average
        # The polygon's z is measured from the home story; take the centroid's z in the same way unless it is
        # clearly from project zero (closer to the polygon lifted by the story's level).
        if abs(centre[2] - (average[2] + level)) < abs(centre[2] - average[2]):
            centre = (centre[0], centre[1], centre[2] - level)

        segment = int(details.get("segmentIndex", 0) or 0)
        reference = wall["reference"]
        if 0 <= segment < len(reference) - 1:
            start, end = reference[segment], reference[segment + 1]
        elif len(reference) >= 2:
            start, end = reference[0], reference[-1]
        else:  # no reference line: along the panel's own lowest edge
            low = sorted(points, key=lambda p: p[2])[:2]
            start, end = (low[0][0], low[0][1]), (low[1][0], low[1][1])
        along = normalized((end[0] - start[0], end[1] - start[1], 0.0)) or (1.0, 0.0, 0.0)
        width, height, area = panel_measures(points, along)
        return {
            "elementId": element["elementId"],
            "wall": wall,
            "segment": segment,
            "along": (centre[0] - start[0]) * along[0] + (centre[1] - start[1]) * along[1],
            "z": centre[2] + level,
            "className": details.get("className") or "",
            "currentId": detail.get("id") or "",
            "width": width,
            "height": height,
            "area": area,
        }

    # ---- numbering ----

    def _assign_ids(self) -> tuple[bool, str | None]:
        """ Fills in each panel's row, column and newId and sorts them. False with the reason when the options
        are not valid; else True with a warning about the pattern, if any. """
        tolerance = self._tolerance()
        if tolerance is None:
            return False, "The tolerance must be a number, 0 or more."
        pattern = self.pattern.get()
        if "{row}" not in pattern or "{column}" not in pattern:
            problem = "The pattern has no {row} or no {column}: panels will share IDs."
        else:
            problem = None
        row_digits = self._digits_of(self.row_digits)
        column_digits = self._digits_of(self.column_digits)
        from_top = self.rows_from.get() == "Top"
        from_right = self.columns_from.get() == "Right"

        by_wall: dict[int, list[dict]] = {}
        for panel in self.panels:
            by_wall.setdefault(id(panel["wall"]), []).append(panel)
        for panels in by_wall.values():
            wall = panels[0]["wall"]
            rows = cluster([p["z"] for p in panels], tolerance)
            row_count = max(rows) + 1
            # columns of each segment, then the segments one after the other along the curtain wall
            columns: list[tuple[int, int]] = []
            for segment in sorted({p["segment"] for p in panels}):
                members = [p for p in panels if p["segment"] == segment]
                groups = cluster([p["along"] for p in members], tolerance)
                for p, group in zip(members, groups):
                    p["columnKey"] = (segment, group)
                columns += [(segment, g) for g in range(max(groups) + 1)]
            # Seen from outside, walking from the start of the reference line to its end goes from left to right
            # when the outside is on the right of the line.
            left_to_right = not wall["outsideLeft"]
            if left_to_right == from_right:
                columns.reverse()
            column_of = {key: i for i, key in enumerate(columns)}
            for p, row in zip(panels, rows):
                p["rowIndex"] = row_count - 1 - row if from_top else row
                p["columnIndex"] = column_of[p["columnKey"]]
                p["row"] = row_name(p["rowIndex"], self.row_style.get(), row_digits)
                p["column"] = f"{p['columnIndex'] + 1:0{column_digits}d}"
                p["newId"] = fill_pattern(pattern, {"wall": wall["name"], "row": p["row"], "column": p["column"],
                                                    "segment": str(p["segment"] + 1)})
        wall_order = {id(w): i for i, w in enumerate(self.walls)}
        self.panels.sort(key=lambda p: (wall_order[id(p["wall"])], p["rowIndex"], p["columnIndex"], p["currentId"]))
        return True, problem

    def _duplicates(self) -> set[str]:
        seen, duplicates = set(), set()
        for panel in self.panels:
            (duplicates if panel["newId"] in seen else seen).add(panel["newId"])
        return duplicates

    def _clear(self) -> None:
        self.walls = []
        self.panels = []
        self.left_out = {"hidden": 0, "degenerate": 0, "unreadable": 0}
        self._update_preview()
        self.window.set_status("Press Read panels to read the curtain walls.")

    def _left_out_text(self) -> str:
        parts = [f"{n} {what}" for what, n in self.left_out.items() if n]
        return f" Left out: {', '.join(parts)}." if parts else ""

    def _update_preview(self) -> None:
        self.tree.delete(*self.tree.get_children())
        self.summary.delete(*self.summary.get_children())
        self.write_button.state(["disabled"])
        self.export_button.state(["disabled"])
        if not self.panels:
            return
        valid, problem = self._assign_ids()
        if not valid:
            self.window.set_status(problem, "warning")
            return
        unit = self._unit_key()
        for heading, column in (("Width", "width"), ("Height", "height")):
            self.tree.heading(column, text=f"{heading} ({length_heading(unit)})")
            self.summary.heading(column, text=f"{heading} ({length_heading(unit)})")
        self.tree.heading("area", text=f"Area ({area_heading(unit)})")
        self.summary.heading("area", text=f"Total area ({area_heading(unit)})")

        duplicates = self._duplicates()
        to_change = 0
        for index, panel in enumerate(self.panels):
            if panel["newId"] == panel["currentId"]:
                status = "written" if panel.get("writtenTo") == panel["newId"] else "unchanged"
            else:
                to_change += 1
                if panel.get("failedTo") == panel["newId"]:
                    status = "not changed: " + panel["failure"]
                else:
                    status = "duplicate new ID" if panel["newId"] in duplicates else ""
            self.tree.insert("", "end", iid=str(index), values=(
                panel["wall"]["name"], panel["row"], panel["column"], panel["currentId"] or "(empty)",
                panel["newId"], panel["className"], fmt_length(panel["width"], unit),
                fmt_length(panel["height"], unit), fmt_area(panel["area"], unit), status))

        for row in self._summary_rows(unit):
            self.summary.insert("", "end", values=row)

        self.export_button.state(["!disabled"])
        if to_change or self.place_labels.get():
            self.write_button.state(["!disabled"])
        message = (f"{len(self.panels)} panels on {len({id(p['wall']) for p in self.panels})} curtain walls; "
                   f"{to_change} get a new ID.{self._left_out_text()}")
        guessed = [w["name"] for w in self.walls if w["outsideGuessed"]]
        if guessed:
            message += (f" The outside of {', '.join(guessed[:3])}{' ...' if len(guessed) > 3 else ''} could not be "
                        "told: it was taken as the right of the reference line; set Outside face to check it.")
        if problem:
            self.window.set_status(message + " " + problem, "warning")
        elif duplicates:
            self.window.set_status(message + f" {len(duplicates)} new IDs repeat: curtain walls may share an "
                                             "Element ID, or the tolerance is too small.", "warning")
        else:
            self.window.set_status(message, "warning" if guessed else "info")

    def _summary_rows(self, unit: str) -> list[list]:
        groups: dict[tuple, dict] = {}
        for panel in self.panels:
            width, height = panel["width"], panel["height"]
            key = (panel["className"], size_key(width, unit), size_key(height, unit))
            group = groups.setdefault(key, {"width": width, "height": height, "count": 0, "area": 0.0})
            group["count"] += 1
            group["area"] += panel["area"]
        rows = []
        for (class_name, _w, _h), group in sorted(groups.items(), key=lambda item: (item[0][0].lower(), item[0][1], item[0][2])):
            rows.append([class_name or "(no class)", fmt_length(group["width"], unit), fmt_length(group["height"], unit),
                         group["count"], fmt_area(group["area"], unit)])
        return rows

    # ---- writing ----

    def write_ids(self) -> None:
        if not self.panels:
            return
        valid, problem = self._assign_ids()
        if not valid:
            self.window.set_status(problem, "warning")
            return
        changes =[p for p in self.panels if p["newId"] != p["currentId"]]
        labels = self.place_labels.get()
        if not changes and not labels:
            return
        question = f"Write a new Element ID to {len(changes)} curtain wall panels?" if changes else ""
        duplicates = self._duplicates()
        if duplicates:
            question += f"\n\n{len(duplicates)} new IDs are used more than once."
        if labels:
            question += (f"\n\nThen place a label on each of the {len(self.panels)} panels in the current window. "
                         "Labels placed by an earlier run stay: delete them first if you renumber.")
        question += "\n\nThis can be undone in Archicad with Undo (the labels are a second Undo step)."
        if not self.window.ask_ok_cancel(SCRIPT_NAME, question.strip()):
            return
        self.save_settings()

        failed = 0
        if changes:
            results = []
            with self.window.busy(f"Writing {len(changes)} IDs..."):
                # one call for every panel, so the whole renumbering is one Undo step
                results = run_tapir("SetElementInfoStrings", {"elements": [
                    {"elementId": p["elementId"], "infoString": p["newId"]} for p in changes
                ]}).get("executionResults", [])
            failed = len(changes) - len(results)  # a missing result counts as not changed
            for panel, result in zip(changes, results):
                if "error" in result or result.get("success") is False:
                    failed += 1
                    panel["failedTo"] = panel["newId"]
                    panel["failure"] = (item_errors([result]) or ["not written"])[0]
                else:
                    panel["currentId"] = panel["newId"]
                    panel["writtenTo"] = panel["newId"]
                    panel.pop("failedTo", None)

        label_message, labels_ok = "", True
        if labels:
            label_message, labels_ok = self._place_labels()
        self._update_preview()
        if failed:
            self.window.set_status(f"Wrote {len(changes) - failed} of {len(changes)} IDs. {failed} could not be "
                                   f"changed: their status in the list says why.{label_message}", "warning")
        else:
            done = f"Wrote the new ID of {len(changes)} panels." if changes else "The IDs were already up to date."
            self.window.set_status(done + label_message, "ok" if labels_ok else "warning")

    def _place_labels(self) -> tuple[str, bool]:
        as_text = LABEL_TEXTS[self.label_text.get()] == "text"
        items = []
        for panel in self.panels:
            item = {"parentElementId": panel["elementId"]}
            if as_text:
                item.update({"labelClass": "Text", "text": panel["newId"]})
            items.append(item)
        answers = []
        with self.window.busy(f"Placing {len(items)} labels..."):
            # one call, so the labels are one Undo step
            answers = run_tapir("CreateLabels", {"labelsData": items}).get("elements", [])
        errors = item_errors(answers)
        placed = len(answers) - len(errors)
        if placed == len(items):
            return f" Placed {placed} labels.", True
        reason = f" ({errors[0]})" if errors else ""
        return f" Placed {placed} of {len(items)} labels; the others were not placed{reason}.", False

    # ---- export ----

    def export(self) -> None:
        if not self.panels:
            self.window.set_status("Press Read panels first; there is nothing to export yet.", "warning")
            return
        valid, problem = self._assign_ids()
        if not valid:
            self.window.set_status(problem, "warning")
            return
        stamp = time.strftime("%Y-%m-%d %H%M")
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the curtain wall panels",
                                            initialfile=f"Curtain wall panels {stamp}.xlsx",
                                            defaultextension=".xlsx", filetypes=FILE_TYPES)
        if not path:
            return
        unit = self._unit_key()
        lu, au = length_heading(unit), area_heading(unit)

        def number(value: float, area: bool = False):
            if unit == "imperial":
                return round(value / SQ_FOOT, 2) if area else feet_and_inches(value)
            return round(value, 3) if area else round(value * 1000)

        headers = ["New ID", "Current ID", "Curtain wall", "Segment", "Row", "Column", "Class",
                   f"Width ({lu})", f"Height ({lu})", f"Area ({au})", "Panel GUID"]
        rows = [[p["newId"], p["currentId"], p["wall"]["name"], p["segment"] + 1, p["row"], p["column"],
                 p["className"], number(p["width"]), number(p["height"]), number(p["area"], True),
                 p["elementId"]["guid"]] for p in self.panels]
        summary_headers = ["Class", f"Width ({lu})", f"Height ({lu})", "Panels", f"Total area ({au})"]
        try:
            if path.lower().endswith(".xlsx"):
                write_workbook(path, [("Panels", headers, rows),
                                      ("Summary", summary_headers, self._summary_rows(unit))])
            else:
                write_table(path, headers, rows)
        except OSError as e:
            self.window.set_status(f"Cannot write {path}: {e}", "error")
            return
        self.window.set_status(f"Exported {len(rows)} panels to {path}.", "ok")

    def run(self) -> None:
        self.window.run(on_start=self.read_panels, on_close=self.save_settings)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    PanelNumbering().run()
