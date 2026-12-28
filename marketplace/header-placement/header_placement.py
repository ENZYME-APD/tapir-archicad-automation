# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "modeling-geometry"
# archicad-versions = [29, 30]
# min-tapir-version = "2.0.1"
# changes = "model"
# ///

"""
Place Header Over Selected Doors and Windows

For every selected Door or Window, creates a beam (the "header") that:
  * sits a set gap above the top of the element,
  * extends past the element by a set distance at each end (left and right are
    set separately, seen from the outside of the wall),
  * lies a set distance inside the outside face of the host wall,
  * uses the current Beam tool settings for everything else (cross section, layer, pens, ...).

All distances are shown and entered in the project's working units
(Options > Project Preferences > Working Units).

For Archicad 29 / 30 with the Tapir Add-On 2.0.1 or later.
"""

import math
import re
import sys
import tkinter as tk
from tkinter import ttk
from typing import NamedTuple

try:
    from utilities.archicad import (
        ArchicadError,
        batched,
        get_details_of_elements,
        get_story_names,
        item_errors,
        run_tapir,
        select_elements,
    )
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit(
        "Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
        "utilities and aclib folders of builtin-scripts "
        "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script."
    )

SCRIPT_NAME = "Place Header Over Doors and Windows"
SUPPORTED_TYPES = ("Door", "Window")
WINDOW_SIZE = (820, 640)
TOLERANCE = 1e-4  # metres

INCH = 0.0254
FOOT = 0.3048

# A door's 3D bounding box often reflects the leaf rather than the rough/reveal opening, whereas a header has
# to clear the top of the door opening/frame. For doors, the top is taken from the built-in Window/Door
# property "W/D Opening Height on the Reveal Side", measured up from the bottom of the door. Windows are not
# affected: their bounding box already includes the frame. Change these two values if your Archicad is in
# another language or you want a different property.
DOOR_HOLE_HEIGHT_PROPERTY_GROUP = "Window/Door"
DOOR_HOLE_HEIGHT_PROPERTY_NAME = "W/D Opening Height on the Reveal Side"

# Defaults, written in inches and kept in metres
DEFAULT_GAP_ABOVE = 0.25 * INCH
DEFAULT_END_EXTENSION = 3.5 * INCH
DEFAULT_FACE_GAP = 0.5 * INCH


################################
# SMALL HELPERS
################################

def text_of(value) -> str:
    if value is None:
        return ""
    return value if isinstance(value, str) else str(value)


def number_of(value) -> float | None:
    """A real number, or None (bool is not accepted: it is an int in Python)."""
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        return None
    return float(value)


def guid_of(value) -> str | None:
    """The GUID string out of {"guid": ...}, {"elementId": {"guid": ...}} or a bare string."""
    if isinstance(value, dict):
        if isinstance(value.get("guid"), str):
            return value["guid"]
        return guid_of(value.get("elementId"))
    if isinstance(value, str) and value:
        return value
    return None


def xy_of(value) -> tuple[float, float] | None:
    if isinstance(value, dict):
        x, y = number_of(value.get("x")), number_of(value.get("y"))
        if x is not None and y is not None:
            return x, y
    return None


def xyz_of(value) -> tuple[float, float, float] | None:
    """A 3D coordinate; Tapir leaves z out when it is 0."""
    xy = xy_of(value)
    if xy is None:
        return None
    return xy[0], xy[1], number_of(value.get("z")) or 0.0


################################
# WORKING UNITS
################################

METRIC_UNITS = {"Meter": (1.0, "m"), "Decimeter": (0.1, "dm"), "Centimeter": (0.01, "cm"), "Millimeter": (0.001, "mm")}
UNIT_NAMES = {
    "Meter": "meters", "Decimeter": "decimeters", "Centimeter": "centimeters", "Millimeter": "millimeters",
    "FootFracInch": "feet and fractional inches", "FootDecInch": "feet and decimal inches",
    "DecFoot": "decimal feet", "FracInch": "fractional inches", "DecInch": "decimal inches",
}


class Units:
    """
    The project's working length unit (Project Preferences > Working Units): turns metres into the
    text Archicad shows, and text typed in that unit (or with a unit written out) back into metres.
    """

    def __init__(self, kind: str = "Meter", decimals: int = 3, round_inch: int = 16):
        self.kind = kind if kind in UNIT_NAMES else "Meter"
        self.decimals = decimals if isinstance(decimals, int) and 0 <= decimals <= 8 else 3
        self.round_inch = round_inch if round_inch in (1, 2, 4, 8, 16, 32, 64) else 16

    @classmethod
    def from_preferences(cls, preferences: dict | None) -> "Units":
        length = ((preferences or {}).get("workingUnits") or {}).get("length") or {}
        return cls(length.get("unit", "Meter"), length.get("decimals", 3), length.get("roundInch", 16))

    @property
    def description(self) -> str:
        text = UNIT_NAMES[self.kind]
        if self.kind in ("FootFracInch", "FracInch"):
            text += f" (rounded to 1/{self.round_inch}\")"
        return text

    @property
    def example(self) -> str:
        return self.format(0.5 * INCH * 7)  # 3 1/2 inches

    # ---- metres -> text ----

    def format(self, metres: float) -> str:
        amount = abs(metres)
        sign = "-" if metres < 0 and amount > 1e-9 else ""
        decimals = self.decimals

        if self.kind in METRIC_UNITS:
            factor, unit = METRIC_UNITS[self.kind]
            return f"{sign}{amount / factor:.{decimals}f} {unit}"
        if self.kind == "DecFoot":
            return f"{sign}{amount / FOOT:.{decimals}f}'"
        inches = amount / INCH
        if self.kind == "DecInch":
            return f'{sign}{inches:.{decimals}f}"'
        if self.kind == "FootDecInch":
            feet = int(inches // 12)
            rest = round(inches - feet * 12, decimals)
            if rest >= 12:
                feet, rest = feet + 1, rest - 12
            return f"{sign}{feet}'-{rest:.{decimals}f}\""

        # FracInch / FootFracInch: whole inches and a reduced fraction of 1/round_inch
        steps = round(inches * self.round_inch)
        feet, steps = divmod(steps, 12 * self.round_inch) if self.kind == "FootFracInch" else (0, steps)
        whole, fraction = divmod(steps, self.round_inch)
        parts = [str(whole)] if whole else []
        if fraction:
            divisor = math.gcd(fraction, self.round_inch)
            parts.append(f"{fraction // divisor}/{self.round_inch // divisor}")
        body = " ".join(parts) or "0"
        if self.kind == "FootFracInch":
            return f"{sign}{feet}'-{body}\""
        return f'{sign}{body}"'

    # ---- text -> metres ----

    def parse(self, text: str) -> float | None:
        """
        Accepts 6.35 mm, 1/4", 3 1/2", 3-1/2", 0'-3 1/2", 1' 3", 0.29', 3.5 in ... A number without a
        unit is read in the working unit (inches for the inch-based units, feet for decimal feet).
        """
        s = text_of(text).strip().lower()
        for old, new in (("”", '"'), ("“", '"'), ("″", '"'), ("’", "'"), ("‘", "'"), ("′", "'")):
            s = s.replace(old, new)
        negative = s.startswith("-")
        if negative:
            s = s[1:].strip()
        if not s:
            return None

        value = self._parse_positive(s)
        if value is None:
            return None
        return -value if negative else value

    def _parse_positive(self, s: str) -> float | None:
        if re.fullmatch(r"\d*\.?\d+", s):  # bare number: the working unit
            number = float(s)
            if self.kind in METRIC_UNITS:
                return number * METRIC_UNITS[self.kind][0]
            return number * (FOOT if self.kind == "DecFoot" else INCH)

        match = re.fullmatch(r"(\d*\.?\d+)\s*(mm|cm|dm|m)", s)
        if match:
            return float(match[1]) * {"mm": 0.001, "cm": 0.01, "dm": 0.1, "m": 1.0}[match[2]]

        feet, has_feet = 0.0, False
        match = re.match(r"(\d*\.?\d+)\s*(?:'|ft|feet|foot)\s*-?\s*(.*)$", s)
        if match:
            feet, has_feet, s = float(match[1]), True, match[2].strip()
        match = re.fullmatch(r"(.*?)\s*(?:\"|inches|inch|in)", s)
        if match:
            s = match[1].strip()
        if not s:
            return feet * FOOT if has_feet else None

        match = re.fullmatch(r"(\d*\.?\d+)(?:[\s-]+(\d+)\s*/\s*(\d+))?", s)
        if match:
            inches = float(match[1])
            if match[2]:
                if int(match[3]) == 0:
                    return None
                inches += int(match[2]) / int(match[3])
        else:
            match = re.fullmatch(r"(\d+)\s*/\s*(\d+)", s)
            if not match or int(match[2]) == 0:
                return None
            inches = int(match[1]) / int(match[2])
        return feet * FOOT + inches * INCH


################################
# GEOMETRY  (pure functions, no Archicad calls)
################################

class Wall(NamedTuple):
    """A straight host wall: its reference line, and where its outside face is."""
    bx: float            # begin point of the reference line
    by: float
    ux: float            # unit vector begin -> end
    uy: float
    length: float
    flipped: bool
    face_dist: float     # distance from the reference line to the outside face (offsetFromOutside)
    thickness: float | None  # known for Basic walls only
    offset: float        # the wall's reference line offset, 0 for most walls

    @property
    def outward(self) -> tuple[float, float]:
        """Unit vector, in plan, from the wall towards its outside.
        An unflipped wall grows to the right of begin -> end from its Outside face, so its outside is on the left."""
        return (self.uy, -self.ux) if self.flipped else (-self.uy, self.ux)


def wall_of(host: dict | None) -> tuple[Wall | None, str]:
    """The Wall of a host wall element, or (None, why not)."""
    if not host:
        return None, "host wall could not be read"
    if host.get("type") != "Wall":
        return None, f"host is a {host.get('type') or 'unknown element'}, not a wall"
    details = host.get("details") if isinstance(host.get("details"), dict) else {}
    geometry = details.get("geometryType")
    if geometry == "Polygonal":
        return None, "polygonal host walls are not supported"
    if geometry == "Trapezoid":
        return None, "trapezoid host walls are not supported"
    if abs(number_of(details.get("arcAngle")) or 0.0) > 1e-6:
        return None, "curved host walls are not supported"
    beg, end = xy_of(details.get("begCoordinate")), xy_of(details.get("endCoordinate"))
    if beg is None or end is None:
        return None, "host wall has no reference line"
    length = math.hypot(end[0] - beg[0], end[1] - beg[1])
    if length < 1e-6:
        return None, "host wall has zero length"
    face_dist = number_of(details.get("offsetFromOutside"))
    if face_dist is None:
        return None, "the outside face of the host wall is unknown"
    thickness = number_of(details.get("begThickness")) if details.get("structureType") == "Basic" else None
    return Wall(
        beg[0], beg[1], (end[0] - beg[0]) / length, (end[1] - beg[1]) / length, length,
        bool(details.get("flipped")), face_dist, thickness, number_of(details.get("offset")) or 0.0,
    ), ""


def door_window_extent(details: dict, wall: Wall) -> tuple[float, float] | str:
    """(s0, s1): where a door/window starts and ends along its host wall's reference line, or a reason.
    centerOffset is the distance of the element's center from the wall's begin point."""
    width = number_of(details.get("width"))
    center = number_of(details.get("centerOffset"))
    if width is None or width < 0.01:
        return "element width is zero or unknown"
    if center is None:
        return "element position along the wall is unknown"
    return center - width / 2.0, center + width / 2.0


def pick_hole_height_property(properties: list) -> dict | None:
    """The Window/Door property that holds the height of the wall hole, out of the SearchProperties matches."""
    group = DOOR_HOLE_HEIGHT_PROPERTY_GROUP.lower()
    target = DOOR_HOLE_HEIGHT_PROPERTY_NAME.lower().strip()
    best = None
    for prop in properties:
        if not isinstance(prop, dict) or not isinstance(prop.get("propertyId"), dict):
            continue
        if group not in text_of(prop.get("propertyGroupName")).lower():
            continue
        name = text_of(prop.get("propertyName")).strip()
        lowered = name.lower()
        if lowered == target:
            return prop
        if lowered.startswith(target):
            if best is None or len(name) < len(text_of(best.get("propertyName"))):
                best = prop
    return best


def typed_length_of(row) -> float | None:
    """The metres in one element's row of GetTypedPropertyValuesOfElements, or None when it has no value."""
    values = row.get("propertyValues") if isinstance(row, dict) else None
    if not isinstance(values, list) or not values or not isinstance(values[0], dict):
        return None
    value = values[0].get("propertyValue")
    if isinstance(value, dict) and value.get("status") == "normal":
        return number_of(value.get("value"))
    return None


def header_plan(wall: Wall, s0: float, s1: float, top_z: float,
                gap_above: float, extend_left: float, extend_right: float, face_gap: float) -> dict:
    """
    Where the header goes, before the beam's own width is known.

    Left and right are seen standing outside the wall, looking at it. Looking at an unflipped wall from its
    outside (the left of begin -> end), the end point is on the left; for a flipped wall it is on the right.
    """
    extend_begin, extend_end = (extend_left, extend_right) if wall.flipped else (extend_right, extend_left)
    a, b = s0 - extend_begin, s1 + extend_end
    return {
        "begXY": (wall.bx + wall.ux * a, wall.by + wall.uy * a),
        "endXY": (wall.bx + wall.ux * b, wall.by + wall.uy * b),
        "midXY": (wall.bx + wall.ux * (a + b) / 2.0, wall.by + wall.uy * (a + b) / 2.0),
        "length": b - a,
        "bottomZ": top_z + gap_above,
        # distance from the reference line, towards the outside, at which the beam's outside face sits
        "faceDist": wall.face_dist - face_gap,
    }


def beam_correction(plan: dict, wall: Wall, box: dict) -> dict:
    """
    How to move a freshly created beam so it sits where the plan says.

    Where the beam ends up relative to its reference line depends on the Beam tool's anchor, offset and cross
    section, so the beam is measured instead: its 3D bounding box gives its bottom and the center of its plan
    rectangle, and, with the known length and the wall direction, its width. Returns dx, dy, dz and the width
    (None when it could not be measured, in which case only dz is returned).
    """
    x_min, x_max, y_min, y_max, z_min = (number_of(box.get(k)) for k in ("xMin", "xMax", "yMin", "yMax", "zMin"))
    if None in (x_min, x_max, y_min, y_max, z_min):
        return {"error": "its position could not be checked"}
    dz = plan["bottomZ"] - z_min

    ux, uy = abs(wall.ux), abs(wall.uy)
    width = (x_max - x_min) * uy + (y_max - y_min) * ux - 2.0 * plan["length"] * ux * uy
    if not 1e-3 < width < 5.0:
        return {"dx": 0.0, "dy": 0.0, "dz": dz, "width": None}

    nx, ny = wall.outward
    distance = plan["faceDist"] - width / 2.0
    target = (plan["midXY"][0] + nx * distance, plan["midXY"][1] + ny * distance)
    return {
        "dx": target[0] - (x_min + x_max) / 2.0,
        "dy": target[1] - (y_min + y_max) / 2.0,
        "dz": dz,
        "width": width,
    }


################################
# INPUT FIELD
################################

class _PlainVar:
    """Stands in for tk.StringVar when there is no window (self-tests)."""
    def __init__(self, value: str = ""):
        self._value = value

    def get(self) -> str:
        return self._value

    def set(self, value: str) -> None:
        self._value = value


class DistanceField:
    """
    A distance typed in the project's working units. The exact value is kept in metres, and is only replaced
    when the text is edited, so a default such as 1/4" survives a project that shows only whole millimetres.
    """

    def __init__(self, parent, row: int, label: str, metres: float, units: Units, on_change):
        self.units = units
        self.metres = metres
        self.shown = units.format(metres)
        self.on_change = on_change
        if parent is None:
            self.var = _PlainVar(self.shown)
            return
        self.var = tk.StringVar(value=self.shown)
        ttk.Label(parent, text=label).grid(row=row, column=0, sticky="w", padx=(8, 12), pady=3)
        entry = ttk.Entry(parent, textvariable=self.var, width=18)
        entry.grid(row=row, column=1, sticky="w", pady=3)
        entry.bind("<FocusOut>", lambda _e: self.normalize())
        entry.bind("<Return>", lambda _e: self.normalize())
        self.var.trace_add("write", lambda *_a: self.on_change())

    def value(self) -> float | None:
        """The distance in metres, or None when the text is not a distance. Never negative."""
        text = self.var.get()
        metres = self.metres if text == self.shown else self.units.parse(text)
        return metres if metres is not None and metres >= 0 else None

    def normalize(self) -> None:
        """Tidies what was typed into the way Archicad shows it, keeping the exact value."""
        metres = self.value()
        if metres is None:
            return
        self.metres, self.shown = metres, self.units.format(metres)
        if self.var.get() != self.shown:
            self.var.set(self.shown)

    def set_units(self, units: Units) -> None:
        metres = self.value()
        self.units = units
        if metres is not None:
            self.metres = metres
        self.shown = units.format(self.metres)
        self.var.set(self.shown)


################################
# SCRIPT
################################

class PlaceHeaderOverDoorOrWindow:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Select Doors or Windows in Archicad and press Read selection. Apply creates a "
            "header beam over each one, using the current Beam tool settings for its cross section, layer and "
            "pens. Nothing is created until you press Apply and confirm.",
            min_width=760,
            min_height=560,
            keep_on_top=True,
        )
        self.items: list[dict] = []
        self.stories: dict[int, str] = {}
        self.units = Units()
        self.units_note = ""

        body = self.window.body
        body.columnconfigure(0, weight=1)
        body.rowconfigure(0, weight=1)
        self.tree = make_tree(
            body,
            [
                ("type", "Type", 70, "w"),
                ("elementId", "Element ID", 100, "w"),
                ("story", "Story", 100, "w"),
                ("length", "Header length", 130, "e"),
                ("bottomZ", "Header bottom Z", 130, "e"),
                ("status", "Status", 260, "w"),
            ],
            height=9,
        )
        self.tree.container.grid(row=0, column=0, sticky="nsew")

        settings = ttk.LabelFrame(body, text="Header position")
        settings.grid(row=1, column=0, sticky="ew", pady=(10, 0))
        self.fields = {
            "gap": DistanceField(settings, 0, "Gap above the element", DEFAULT_GAP_ABOVE, self.units, self._update_preview),
            "left": DistanceField(settings, 1, "Extend past element, left end", DEFAULT_END_EXTENSION, self.units, self._update_preview),
            "right": DistanceField(settings, 2, "Extend past element, right end", DEFAULT_END_EXTENSION, self.units, self._update_preview),
            "face": DistanceField(settings, 3, "Gap from the wall's outside face", DEFAULT_FACE_GAP, self.units, self._update_preview),
        }
        self.units_label = ttk.Label(settings, text="", foreground="gray40")
        self.units_label.grid(row=0, column=2, rowspan=4, sticky="w", padx=(20, 8))
        ttk.Label(
            settings,
            text="Left and right are seen standing outside the wall, looking at it.",
            foreground="gray40",
        ).grid(row=4, column=0, columnspan=3, sticky="w", padx=8, pady=(2, 6))

        root = self.window.root
        width = min(WINDOW_SIZE[0], int(root.winfo_screenwidth() * 0.9))
        height = min(WINDOW_SIZE[1], int(root.winfo_screenheight() * 0.9))
        root.geometry(f"{width}x{height}")

        self.window.add_button("Read selection", self.read_selection)
        self.apply_button = self.window.add_button("Apply", self.apply, primary=True)
        self.apply_button.state(["disabled"])
        self._refresh_units_label()

    # ---- units ----

    def _load_units(self) -> None:
        """Reads the working units from the project and re-shows the distances in them."""
        self.units_note = ""
        try:
            preferences = run_tapir("GetProjectPreferences", {"preferenceTypes": ["WorkingUnits"]})
            units = Units.from_preferences(preferences)
        except ArchicadError:
            units = Units()
            self.units_note = "Working units could not be read: showing meters."
        self.units = units
        for field in self.fields.values():
            field.set_units(units)
        self._refresh_units_label()

    def _refresh_units_label(self) -> None:
        text = f"Project working units:\n{self.units.description}\ne.g. {self.units.example}"
        if self.units_note:
            text += f"\n{self.units_note}"
        self.units_label.configure(text=text)

    def _settings(self) -> dict | None:
        values = {name: field.value() for name, field in self.fields.items()}
        return None if any(v is None for v in values.values()) else values

    # ---- preview ----

    def _plan_of(self, item: dict, settings: dict) -> dict:
        return header_plan(
            item["wall"], item["s0"], item["s1"], item["topZ"],
            settings["gap"], settings["left"], settings["right"], settings["face"],
        )

    def _notes_of(self, item: dict, settings: dict) -> str:
        """Things worth knowing about a header that is still placed."""
        wall: Wall = item["wall"]
        notes = []
        if abs(wall.offset) > 1e-6:
            notes.append("wall has a reference line offset: check the position")
        return "; ".join(notes)

    def _update_preview(self) -> None:
        if not hasattr(self, "tree"):
            return
        self.tree.delete(*self.tree.get_children())
        self.apply_button.state(["disabled"])
        settings = self._settings()

        ready = skipped = 0
        for index, item in enumerate(self.items):
            length_txt = z_txt = ""
            if item.get("reason"):
                skipped += 1
                status = item["reason"]
            elif settings is None:
                status = "enter valid distances below"
            else:
                plan = self._plan_of(item, settings)
                length_txt, z_txt = self.units.format(plan["length"]), self.units.format(plan["bottomZ"])
                if item["done"]:
                    status = item.get("warning") or "header placed"
                else:
                    ready += 1
                    status = ("not created: " + item["failure"]) if item.get("failure") else "ready"
                    note = self._notes_of(item, settings)
                    if note and not item.get("failure"):
                        status += f" ({note})"
            self.tree.insert(
                "", "end", iid=str(index),
                values=(
                    item["type"] or "(unknown)",
                    item["id"] or "(empty)",
                    self.stories.get(item["floorIndex"], str(item["floorIndex"])),
                    length_txt, z_txt, status,
                ),
            )

        if not self.items:
            return
        if settings is None:
            self.window.set_status("One of the distances is not valid. Use the working units, e.g. "
                                   + self.units.example + ".", "warning")
            return
        if ready:
            self.apply_button.state(["!disabled"])
        message = f"{ready} of {len(self.items)} selected elements ready for a header."
        if skipped:
            self.window.set_status(f"{message} {skipped} skipped: see Status column.", "warning")
        else:
            self.window.set_status(message)

    # ---- reading ----

    def read_selection(self) -> None:
        self.items = []
        with self.window.busy("Reading the selection..."):
            self._load_units()
            self.stories = get_story_names()
            answer = run_tapir("GetSelectedElements")
            elements = [{"elementId": e["elementId"]} for e in answer.get("elements", [])]
            if not elements:
                self._update_preview()
                self.window.set_status(
                    "Nothing is selected in Archicad. Select Doors or Windows first.", "warning"
                )
                return

            details = get_details_of_elements(elements, ["type", "id", "floorIndex", "details"])
            details += [{"error": "no details"}] * (len(elements) - len(details))

            # The 3D box of each Door/Window gives the top of the element
            boxes = self._read_boxes(elements, details)
            hole_heights = self._read_door_hole_heights(elements, details)

            # Host walls, one batch
            host_guids: dict[str, None] = {}
            for element, detail in zip(elements, details):
                guid = self._host_guid(detail)
                if guid:
                    host_guids[guid] = None
            hosts: dict[str, dict] = {}
            if host_guids:
                host_elements = [{"elementId": {"guid": g}} for g in host_guids]
                for guid, host in zip(host_guids, get_details_of_elements(host_elements, ["type", "details"])):
                    if "error" not in host:
                        hosts[guid] = host

            for element, detail in zip(elements, details):
                self.items.append(self._build_item(element, detail, boxes, hole_heights, hosts))

        self._update_preview()

    def _read_boxes(self, elements: list[dict], details: list[dict]) -> dict[str, dict]:
        """3D bounding boxes of the selected Doors and Windows, keyed by element GUID."""
        wanted = [e for e, d in zip(elements, details) if d.get("type") in SUPPORTED_TYPES]
        result: dict[str, dict] = {}
        for chunk in batched(wanted):
            rows = run_tapir("Get3DBoundingBoxes", {"elements": chunk}).get("boundingBoxes3D", [])
            for element, row in zip(chunk, rows):
                if isinstance(row, dict) and isinstance(row.get("boundingBox3D"), dict):
                    result[element["elementId"]["guid"]] = row["boundingBox3D"]
        return result

    def _read_door_hole_heights(self, elements: list[dict], details: list[dict]) -> dict[str, float]:
        """The reveal-side opening height (metres) of each selected Door, keyed by element GUID."""
        doors = [e for e, d in zip(elements, details) if d.get("type") == "Door"]
        result: dict[str, float] = {}
        if not doors:
            return result
        try:
            found = run_tapir("SearchProperties", {
                "query": DOOR_HOLE_HEIGHT_PROPERTY_NAME,
                "propertyGroup": DOOR_HOLE_HEIGHT_PROPERTY_GROUP,
                "valueType": "Real",
            }).get("properties", [])
        except ArchicadError:
            return result
        prop = pick_hole_height_property(found)
        if prop is None:
            return result
        for chunk in batched(doors):
            try:
                rows = run_tapir("GetTypedPropertyValuesOfElements", {
                    "elements": chunk,
                    "properties": [{"propertyId": prop["propertyId"]}],
                }).get("propertyValuesForElements", [])
            except ArchicadError:
                continue
            for element, row in zip(chunk, rows):
                height = typed_length_of(row)
                if height is not None and height > 0.01:
                    result[element["elementId"]["guid"]] = height
        return result

    @staticmethod
    def _host_guid(detail: dict) -> str | None:
        specific = detail.get("details") if isinstance(detail.get("details"), dict) else {}
        return guid_of(specific.get("ownerElementId"))

    def _build_item(self, element: dict, detail: dict, boxes: dict, hole_heights: dict, hosts: dict) -> dict:
        guid = element["elementId"]["guid"]
        el_type = text_of(detail.get("type"))
        item = {
            "elementId": element["elementId"],
            "type": el_type,
            "id": text_of(detail.get("id")).strip(),
            "floorIndex": detail.get("floorIndex") if isinstance(detail.get("floorIndex"), int) else 0,
            "done": False,
        }
        if "error" in detail:
            item["reason"] = "cannot be read"
            return item
        if el_type not in SUPPORTED_TYPES:
            item["reason"] = f"skipped ({el_type or 'unsupported type'})"
            return item

        specific = detail.get("details") if isinstance(detail.get("details"), dict) else {}

        wall, why = wall_of(hosts.get(self._host_guid(detail) or ""))
        if wall is None:
            item["reason"] = why
            return item
        result = door_window_extent(specific, wall)
        if isinstance(result, str):
            item["reason"] = result
            return item
        s0, s1 = result
        box = boxes.get(guid)
        if box is None or number_of(box.get("zMax")) is None:
            item["reason"] = "no 3D bounding box"
            return item
        top_z = float(box["zMax"])
        if el_type == "Door":
            # Measure up from the bottom of the door using "W/D Opening Height on the Reveal Side"
            # (see DOOR_HOLE_HEIGHT_PROPERTY_NAME).
            hole = hole_heights.get(guid)
            z_min = number_of(box.get("zMin"))
            if hole is None or z_min is None:
                item["reason"] = (
                    f"door opening height not available (property \"{DOOR_HOLE_HEIGHT_PROPERTY_NAME}\"; "
                    "in Archicad in another language, set its name at the top of the script)"
                )
                return item
            top_z = z_min + hole

        item.update({"wall": wall, "s0": s0, "s1": s1, "topZ": top_z})
        return item

    # ---- writing ----

    def apply(self) -> None:
        settings = self._settings()
        targets = [i for i in self.items if not i.get("reason") and not i["done"]]
        if settings is None or not targets:
            return
        for field in self.fields.values():
            field.normalize()
        question = (
            f"Create {len(targets)} header beam(s) using the current Beam tool settings?"
            "\n\nUse Undo in Archicad to remove them (it can take more than one step)."
        )
        if not self.window.ask_ok_cancel(SCRIPT_NAME, question):
            return

        created_ids: list[dict] = []
        failed = 0
        with self.window.busy(f"Creating {len(targets)} beam(s)..."):
            for chunk in batched(targets, 200):
                plans = [self._plan_of(item, settings) for item in chunk]
                # Only a first position is sent: everything else comes from the Beam tool defaults, and
                # the beam is then measured and moved to its exact place (see beam_correction).
                beams_data = [
                    {
                        "begCoordinate": {"x": plan["begXY"][0], "y": plan["begXY"][1]},
                        "endCoordinate": {"x": plan["endXY"][0], "y": plan["endXY"][1]},
                        "zCoordinate": plan["bottomZ"],
                        "floorIndex": item["floorIndex"],
                    }
                    for item, plan in zip(chunk, plans)
                ]
                try:
                    rows = run_tapir("CreateBeams", {"beamsData": beams_data}).get("elements", [])
                except ArchicadError as e:
                    rows = [{"error": {"message": str(e)}}] * len(chunk)
                rows = list(rows) + [{}] * (len(chunk) - len(rows))

                created: list[tuple[dict, dict, dict]] = []
                for item, plan, row in zip(chunk, plans, rows):
                    if isinstance(row, dict) and "elementId" in row:
                        item["done"] = True
                        item.pop("failure", None)
                        created.append((item, plan, row["elementId"]))
                        created_ids.append({"elementId": row["elementId"]})
                    else:
                        failed += 1
                        item["failure"] = (item_errors([row]) or ["not created"])[0]

                if created:
                    self._align(created, settings)

            if created_ids:
                try:
                    select_elements(created_ids)
                except ArchicadError:
                    pass

        self._update_preview()
        total = len(targets)
        if failed:
            self.window.set_status(f"Created {total - failed} of {total} headers. {failed} failed: see Status column.", "warning")
        else:
            self.window.set_status(f"Created {total} header(s). They are selected in Archicad.", "ok")

    def _align(self, created: list[tuple[dict, dict, dict]], settings: dict) -> None:
        """Moves each new beam to its exact height and distance from the wall face."""
        try:
            rows = run_tapir(
                "Get3DBoundingBoxes", {"elements": [{"elementId": beam_id} for _, _, beam_id in created]}
            ).get("boundingBoxes3D", [])
        except ArchicadError:
            rows = []
        rows = list(rows) + [{}] * (len(created) - len(rows))

        moves: list[tuple[dict, dict]] = []
        for (item, plan, beam_id), row in zip(created, rows):
            box = row.get("boundingBox3D") if isinstance(row, dict) else None
            fix = beam_correction(plan, item["wall"], box) if isinstance(box, dict) else {"error": "its position could not be checked"}
            if "error" in fix:
                item["warning"] = "header placed, but " + fix["error"]
                continue
            warnings = []
            if fix["width"] is None:
                warnings.append("beam width could not be measured: height is right, distance from the wall face is not")
            else:
                thickness = item["wall"].thickness
                if thickness is not None and settings["face"] + fix["width"] > thickness + TOLERANCE:
                    warnings.append("beam is wider than the wall")
            note = self._notes_of(item, settings)
            if note:
                warnings.append(note)
            if warnings:
                item["warning"] = "header placed; " + "; ".join(warnings)
            if max(abs(fix["dx"]), abs(fix["dy"]), abs(fix["dz"])) > TOLERANCE:
                moves.append((item, {"elementId": beam_id, "moveVector": {"x": fix["dx"], "y": fix["dy"], "z": fix["dz"]}}))

        if not moves:
            return
        try:
            result = run_tapir("MoveElements", {"elementsWithMoveVectors": [m for _, m in moves]})
        except ArchicadError as e:
            for item, _ in moves:
                item["warning"] = f"header placed, but moving it into position failed: {e}"
            return
        for (item, _), outcome in zip(moves, result.get("executionResults", [])):
            if isinstance(outcome, dict) and outcome.get("success") is False:
                item["warning"] = "header placed, but moving it into position failed"

    def load_and_read(self) -> None:
        try:
            self.read_selection()
        except ArchicadError as e:
            self.window.set_status(f"Error: {e}", "error")

    def run(self) -> None:
        self.window.run(on_start=self.load_and_read)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    PlaceHeaderOverDoorOrWindow().run()
