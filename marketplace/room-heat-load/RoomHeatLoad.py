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
  structures (thermal conductivity, EN ISO 6946 surface resistances), for windows, doors and curtain
  walls from a property of each element, from your entries, or from suggested defaults; the heat
  loss to the ground follows the EN ISO 13370 equations.
- Ventilation: 0.34 Wh/(m3 K) times the air flow (the larger of infiltration and the minimum air
  change, or both with a heat recovery ventilation) times the temperature difference to outside.
  The building's infiltration, n50 x share x its volume, is shared out to its rooms by their area to
  outside air and the ground, so a room with no such boundary gets none.
- Heating-up: the room area times the heating-up allowance (0 when the heating is not set back).

Nothing of the model is read until you press "Read model". Every input says where it came from: the
model, your entry, physically derived, norm-based or a suggested default, and explains itself on hover.
"Model problems" lists what looks wrong in the model, and a double-click leads to the elements. Your
entries are saved per project in Documents/Tapir/RoomHeatLoad, so running it again after a plan change
asks only for what is new or changed; "Write to model" can also store each room's type and θint in its
zone, so that every computer reads them. Nothing in the model changes unless you press "Write to model"
or create a property.

A planning aid, not a certified heat load calculation.
"""

import hashlib
import json
import math
import re
import sys
import time
import tkinter as tk
import webbrowser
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
SCRIPT_VERSION = "1.2.0"  # the newest version in listing.json, written into the report
EPSILON = 1e-6

# ---- geometry tolerances (metres) ----
SAMPLE_STEP = 0.25      # the zone outline is probed every SAMPLE_STEP for the wall behind it
BACK = 0.35             # a probe starts this far inside the zone (zones drawn to the walls' reference lines)
NEAR = 0.12             # a wall counts when its face is at most this far outside the zone edge
REACH = 1.6             # how far beyond the zone edge a probe looks
PROBES = (0.12, 0.35, 0.8)  # the points beyond a wall's far face where the zone on the other side is looked for
MAX_WALL = 1.2          # a hit thicker than this runs along a wall, not across it
CHAIN_GAP = 0.1         # walls or slabs closer than this to each other form one construction (a lining, a screed)
MIN_AREA = 0.05         # m2: smaller floor and ceiling parts are left out
MIN_HOLE = 1.0          # m2: a smaller hole in a building's floor (a pillar, walls meeting) is no courtyard
SLAB_TOLERANCE = 0.6    # a slab is the floor or ceiling of a zone when it is this close to its bottom or top
STACK_GAP = 1.6         # a zone above or below counts when its bottom or top is at most this far from the room's
WALL_GAP = 0.6          # floor or ceiling area this close to a zone above or below lies under that zone's walls
SPAN_OVERLAP = 0.3      # m: zones side by side must share this much of their height to be neighbours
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
    "category": "your entry for the room category",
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

ROOM_TYPES = {"heated": "Heated", "unheated": "Unheated", "outside": "Outside (not a room)",
              "ignore": "Not a room: ignored (site, gross area)"}

STORY_WALLS = {"auto": "By the ground level", "outside": "Outside air", "ground": "Ground"}
STORY_FLOOR = {"auto": "By the ground level", "ground": "Ground", "outside": "Outside air"}

GROUND_SOURCES = {"terrain": "From the terrain meshes, else the value below", "value": "The value below"}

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
    {"key": "nUnheated", "label": "Air change of unheated rooms n_u (default of the rooms)", "unit": "1/h",
     "default": 0.5, "kind": "suggested",
     "ref": "EN ISO 13789 air changes of unheated spaces: joints sealed, no ventilation openings (1 with small "
            "openings, 3 when not airtight)"},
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
     "kind": "suggested", "ref": "project zero; used where no terrain mesh reaches the room"},
]
PARAMETER_BY_KEY = {p["key"]: p for p in PARAMETERS}

# What each input means and where its value can come from, shown when the pointer rests on it.
PARAMETER_TIPS = {
    "thetaE": "The lowest outside temperature the heating is designed for. DIN/TS 12831-1 gives it per postcode. The "
              "model cannot tell it, and no source is known that a script may query: the norm's table is copyrighted, "
              "and marketplace scripts do not go online. Look it up for the project location shown below (for "
              "example on the climate map of the Bundesverband Wärmepumpe, BWP) and enter it.",
    "thetaMe": "The mean outside temperature over the year at the site, for the heat loss to the ground. DIN/TS 12831-1 "
               "gives it with θe; no source a script may query is known, so enter it.",
    "deltaUTB": "Added to the U-value of every boundary to outside, the ground and unheated rooms for the thermal "
                "bridges. 0.10 W/(m²K) without a detailed proof (GEG §24), 0.05 with details after DIN 4108 "
                "Beiblatt 2.",
    "n50": "The air change of the building at 50 Pa pressure difference, from a blower door test or the planned "
           "value. 3.0 1/h is the GEG §26 limit without a ventilation system, 1.5 with one.",
    "infiltration": "The share of n50 that leaks in under normal conditions: about 1/20 (rule of thumb after Kronvall "
                    "and Persily).",
    "nMin": "The hygienic minimum air change of a room, for every room that has no value of its own (Rooms tab).",
    "nUnheated": "The air change of an unheated room with outside, for its heat balance, for every unheated room that "
                 "has no value of its own (Rooms tab). More with ventilation openings (EN ISO 13789).",
    "eta": "Only with a ventilation system: the share of the heat that its heat recovery gives back (0.8 for 80 %).",
    "fRH": "Extra power per m² to heat up after a setback, for every room that has no value of its own. 0 when the "
           "heating runs continuously.",
    "fg1": "The correction for the yearly swing of the outside temperature in the heat loss to the ground (EN 12831-1).",
    "gw": "1.0 when the groundwater is more than 1 m below the floor on the ground, 1.15 when it is closer. The model "
          "cannot tell it, and the groundwater depth is published differently in each German state, so no source is "
          "read: enter it from the soil survey.",
    "lambdaGround": "The thermal conductivity of the soil, for the heat loss to the ground (EN ISO 13370: 2.0 for clay "
                    "or silt, 1.5 for sand or gravel when you know it).",
    "groundLevel": "The ground level as a project elevation, where no terrain mesh lies under a room (and everywhere "
                   "with Ground level: The value below). The elevation models of the states (DGM) are not read, as "
                   "each state publishes them differently and marketplace scripts do not go online; model the "
                   "terrain as a mesh instead.",
}

# Suggested U-values (W/(m²K)) where the model gives none: the reference building of the German Buildings
# Energy Act, GEG 2020 Anlage 1, a published law; rough estimates between rooms.
GEG = "GEG 2020 Anlage 1, reference building"
ROUGH = "rough estimate: enter your value"
# To the ground the norm takes an equivalent U, the ground included; without R from the model the reference
# building's construction U stands in for it, which leaves the ground's own resistance out (on the safe side).
GEG_GROUND = "GEG 2020 Anlage 1 construction U, used as the equivalent U to the ground: enter yours"
SUGGESTED_U = {
    ("wall", "outside"): (0.28, GEG), ("wall", "ground"): (0.35, GEG_GROUND), ("wall", "inside"): (1.5, ROUGH),
    ("floor", "ground"): (0.35, GEG_GROUND), ("floor", "outside"): (0.28, GEG), ("floor", "inside"): (1.0, ROUGH),
    ("ceiling", "outside"): (0.20, GEG), ("ceiling", "inside"): (1.0, ROUGH),
    ("window", "outside"): (1.3, GEG), ("window", "inside"): (2.0, ROUGH),
    ("door", "outside"): (1.8, GEG), ("door", "inside"): (2.0, ROUGH),
    ("glazing", "outside"): (1.4, GEG), ("glazing", "inside"): (2.0, ROUGH),
}

# Windows, doors and curtain walls can take their U-value per element from a property you pick. Without a pick, a
# property of these names (the IFC4 name of Pset_WindowCommon, Pset_DoorCommon and Pset_CurtainWallCommon, and the
# German word) is looked up with ResolveNames, never guessed; the words of its group tell which part it is for.
U_PROPERTY_PARTS = ("window", "door", "glazing")
U_PROPERTY_NAMES = ("ThermalTransmittance", "U-Wert")
U_PROPERTY_GROUPS = {"window": re.compile(r"window|fenster", re.IGNORECASE),
                     "door": re.compile(r"door|tür|tuer", re.IGNORECASE),
                     "glazing": re.compile(r"curtain|vorhang|fassade", re.IGNORECASE)}
MAX_U = 10.0  # W/(m²K): a value read from a property must be above 0 and below this to be a U-value

# Suggested room temperatures by words in the zone name; every other heated room gets 20 °C.
ROOM_TEMPERATURE_REF = "commonly published design temperature (24 °C bathrooms, 20 °C other rooms); check it against your national annex"
WARM_ROOMS = re.compile(r"bath|bad\b|bäder|bade|shower|dusch", re.IGNORECASE)
UNHEATED_ROOMS = re.compile(r"garage|carport|unbeheizt|unheated|keller|cellar|dachraum|dachboden|spitzboden|attic|"
                            r"kühlraum|kühlzelle|tiefkühl|cold.?stor|aufzug|schacht|\blift|elevator|shaft",
                            re.IGNORECASE)
OUTSIDE_ROOMS = re.compile(r"balcon|balkon|terrac|terrass|loggia|patio", re.IGNORECASE)

# The room temperatures offered in the tables: 10 to 30 °C in 0.5 K steps.
THETA_CHOICES = [10.0 + 0.5 * step for step in range(41)]

# Graphisoft Germany's BIM modelling guidelines for Archicad (German PDF), published per Archicad version.
GUIDE_URL = ("https://pub.graphisoft.de/gsmucftp/bim-modellierungsrichtlinien/"
             "graphisoft-literatur-bim-modellierungsrichtlinien-fur-archicad-{version}.pdf")
GUIDE_VERSIONS = (26, 28, 29, 30)
GUIDANCE = ("What the result depends on in the model:\n"
            "• Every room, heated or not (stairwell, garage, cellar, attic), is a zone of its own; a space without a "
            "zone counts as outside air or as the room above or below.\n"
            "• The zone outlines reach the walls around them, and the zones reach up to the ceiling or roof above.\n"
            "• Exterior and interior walls, slabs and roofs are modelled where they are, with composites or "
            "building materials that have a thermal conductivity.\n"
            "• Windows and doors sit in the walls (not as objects).\n"
            "• The terrain is a mesh that follows the ground, also along basement walls and outside stairs.\n"
            "• Zones for a plot or a gross area get a zone category marked 'not a room'.")
GUIDANCE_PARTS = ("Of Graphisoft's guidelines, the chapters on zones (rooms), walls, slabs, roofs, composites and "
                  "building materials, windows and doors, and the terrain matter for this result.")

# Where each room's type and θint are kept in the model: custom properties of the zones, named after the IFC
# properties for them (property group = IFC property set), so that every computer reads the same entries and an IFC
# translator can map them. Heated: IsExternal false and a temperature; unheated: IsExternal false and no temperature
# (Undefined); outside: IsExternal true.
ROOM_INPUT_PROPERTIES = {"theta": ("Pset_SpaceThermalRequirements", "SpaceTemperatureWinterMin", "number",
                                   "Internal design temperature of the room in °C (Room Heat Load, EN 12831-1)"),
                         "external": ("Pset_SpaceCommon", "IsExternal", "boolean",
                                      "Whether the zone is outside, not a room (Room Heat Load)")}

# The custom property groups offered for a new property to write the results to.
RESULT_PROPERTY_GROUP = "Room Heat Load"
RESULT_PROPERTY_NAMES = {"phiHL": "Design heat load (W)", "specific": "Specific heat load (W/m²)",
                         "theta": "Internal design temperature (°C)"}

# Plausible design heat loads of a room in W/m²: outside this range the room is listed as a problem.
PLAUSIBLE_SPECIFIC = (10.0, 250.0)

# How many building materials with a similar name are offered to pick a missing λ from.
LAMBDA_CANDIDATES = 6

# Words of building material names that say nothing about the material; not used to find a similar one.
GENERIC_WORDS = {"allgemein", "general", "generic", "neu", "new", "bestand", "existing", "standard", "default",
                 "material", "baustoff", "schicht", "layer", "und", "and", "mit", "with", "für", "for", "the", "der",
                 "die", "das"}

# The element type names used when Archicad cannot give its own (before Archicad 27).
TYPE_NAMES = {"Zone": "Zone", "Wall": "Wall", "Slab": "Slab", "Roof": "Roof", "Mesh": "Mesh", "Window": "Window",
              "Door": "Door", "CurtainWall": "Curtain Wall"}
TYPE_NAMES_DE = {"Zone": "Raum", "Wall": "Wand", "Slab": "Decke", "Roof": "Dach", "Mesh": "Netz",
                 "Window": "Fenster", "Door": "Tür", "CurtainWall": "Fassade"}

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


def property_u(entry) -> float | None:
    """ The U-value in one element's answer of GetPropertyValuesOfElements: a number above 0 and below MAX_U, also
    the first number of a text such as "1,1 W/m²K". None when the element has no such value. """
    if not isinstance(entry, dict) or "error" in entry:
        return None
    found = (entry.get("propertyValues") or [{}])[0]
    value = found.get("propertyValue") if isinstance(found, dict) else None
    raw = value.get("value") if isinstance(value, dict) else None
    if isinstance(raw, bool) or raw is None:
        return None
    if isinstance(raw, (int, float)):
        number = float(raw) if math.isfinite(raw) else None
    else:
        match = re.search(r"\d+(?:[.,]\d+)?", str(raw))
        number = parse_number(match.group()) if match else None
    return number if number is not None and 0.0 < number < MAX_U else None


def fmt(value: float | None, digits: int = 0) -> str:
    if value is None:
        return ""
    text = f"{value:.{digits}f}"
    return text.replace(".", ",") if LANGUAGE == "de" else text


def default_text(parameter: dict) -> str:
    """ What the field of a project input shows before you type in it. """
    return fmt(parameter["default"], 2) if parameter["default"] is not None else ""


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


def envelope_area(boundaries: list[dict]) -> float:
    """ A_env of a room: the area of its boundaries to outside air and to the ground. """
    return sum(b["area"] for b in boundaries if b["use"] in ("outside", "ground"))


def share_infiltration(rooms: dict[str, tuple[float, float, int]], n_infiltration: float) -> dict[str, float]:
    """ The infiltration air flow q_inf (m3/h) of every room: per building, n_infiltration times the volume of
    its rooms, shared out by each room's envelope area A_env,i / ΣA_env (EN 12831-1 ties the leakage of a room
    to its envelope). rooms holds (volume, A_env, building) per room; a room with no envelope gets none. """
    volumes: dict[int, float] = {}
    areas: dict[int, float] = {}
    for volume, area, building in rooms.values():
        volumes[building] = volumes.get(building, 0.0) + volume
        areas[building] = areas.get(building, 0.0) + area
    return {g: n_infiltration * volumes[building] * area / areas[building] if areas[building] > EPSILON else 0.0
            for g, (_volume, area, building) in rooms.items()}


def characteristic_dimension(footprint) -> float | None:
    """ B' = A / (0.5 P) of a floor slab on the ground: its area over half its exposed perimeter, the outer
    outline and the outline of every courtyard (a hole of at least MIN_HOLE). """
    if footprint is None or footprint.is_empty:
        return None
    perimeter = 0.0
    area = 0.0
    for p in polygons_of(footprint):
        holes = [ring for ring in p.interiors if Polygon(ring).area >= MIN_HOLE]
        perimeter += p.exterior.length + sum(ring.length for ring in holes)
        area += Polygon(p.exterior).area - sum(Polygon(ring).area for ring in holes)
    return area / (0.5 * perimeter) if perimeter > EPSILON and area > EPSILON else None


def ventilation_loss(volume: float, n_min: float, q_inf: float, theta_i: float, theta_e: float,
                     mechanical: bool, eta: float) -> float:
    """ The ventilation heat loss in W: natural ventilation takes the larger of the room's infiltration q_inf
    (m3/h) and the minimum air change; a ventilation system supplies the minimum air change, warmed to
    θe + η (θi - θe), on top of the infiltration. """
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
    """ Reads the zones and the elements around them, and finds for every zone what bounds it. The boundaries of a
    zone are found when they are first asked for (bounds), so only the rooms that are calculated cost time. """

    def __init__(self, progress, visible_only: bool = True):
        self.progress = progress
        self.visible_only = visible_only
        self.notes: list[str] = []
        self.stories: dict[int, dict] = {}
        self.zones: dict[str, dict] = {}
        self.walls: list[dict] = []
        self.slabs: list[dict] = []
        self.roofs: list[dict] = []
        self.openings: list[dict] = []
        self.meshes: list[dict] = []
        self.categories: dict[str, dict] = {}
        self.element_base: dict[str, str] = {}
        self.bases: dict[str, dict] = {}
        self.materials: dict[str, dict] = {}
        # for a building material without λ: the project's building materials with a similar name and their λ, best
        # first, offered to pick from and never used by themselves
        self.lambda_candidates: dict[str, list[tuple[str, float]]] = {}
        self.lambda_entries: dict[str, float] = {}
        self.wall_thickness: dict[str, float] = {}
        self.hidden_zones = 0
        self.skipped_openings = 0
        self.ignored: set[str] = set()
        self.analysed: set[str] = set()
        self.volumes: dict[str, float | None] = {}
        self.wall_tree = None
        self.slab_tree = None
        self.rooms: list[dict] = []
        self.room_tree = None
        self._openings_placed = False

    def _of_type(self, element_type: str, fields: list[str], visible: bool | None = None) -> list[dict]:
        """ The details of the elements of a type; with visible (the reader's default) only those that the layer
        combination and the renovation filter of the current view show. """
        visible = self.visible_only if visible is None else visible
        parameters = {"elementType": element_type}
        if visible:
            parameters["filters"] = ["IsVisibleByLayer", "IsVisibleByRenovation"]
        try:
            ids = run_tapir("GetElementsByType", parameters).get("elements", [])
            if visible and element_type == "Zone":
                every = run_tapir("GetElementsByType", {"elementType": "Zone"}).get("elements", [])
                self.hidden_zones = max(0, len(every) - len(ids))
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
        self._read_categories()
        self._find_containers()
        self.progress(_("Reading the walls..."), 2, steps)
        for detail in self._of_type("Wall", ["floorIndex", "details", "floorPlanPolygons"]):
            self._add_wall(detail)
        self.progress(_("Reading the curtain walls..."), 3, steps)
        curtain_walls = self._of_type("CurtainWall", ["floorIndex", "details", "floorPlanPolygons"])
        boxes = self._boxes([c["elementId"] for c in curtain_walls])
        for detail in curtain_walls:
            self._add_curtain_wall(detail, boxes.get(detail["elementId"]["guid"]))
        self.progress(_("Reading the windows and doors..."), 4, steps)
        for kind in ("Window", "Door"):
            for detail in self._of_type(kind, ["floorIndex", "details"]):
                self._add_opening(kind.lower(), detail)
        self.progress(_("Reading the slabs and roofs..."), 5, steps)
        for detail in self._of_type("Slab", ["floorIndex", "details"]):
            self._add_slab(detail)
        for detail in self._of_type("Roof", ["floorIndex", "details"]):
            self._add_roof(detail)
        # a shell covering a room is its roof as well
        shells = self._of_type("Shell", ["floorIndex", "details", "floorPlanPolygons"])
        ids = [s["elementId"] for s in shells]
        projections, boxes = self._projections(ids), self._boxes(ids)
        for detail in shells:
            guid = detail["elementId"]["guid"]
            self._add_shell(detail, projections.get(guid), boxes.get(guid))
        self.progress(_("Reading the terrain..."), 6, steps)
        # the terrain is often on a hidden layer: every mesh is read
        for detail in self._of_type("Mesh", ["floorIndex", "details"], visible=False):
            self._add_mesh(detail)
        self.progress(_("Reading the composites and building materials..."), 7, steps)
        self._read_constructions()
        self.progress(_("Finding the boundaries of the rooms..."), 8, steps)
        self._prepare()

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
            "category": str((d.get("categoryAttributeId") or {}).get("guid") or "").lower(),
            "bottom": bottom, "height": height, "top": bottom + height, "area": polygon.area,
            "volume": polygon.area * height, "prismVolume": polygon.area * height, "volumeSource": "prism",
            "container": False, "pieces": [], "openings": [], "below": [], "above": [], "floorStack": [],
            "ceilingStack": [], "roof": None, "restBelow": 0.0, "restAbove": 0.0, "restBelowCovered": 0.0,
            "restAboveCovered": 0.0, "floorThickness": 0.0, "areaExt": polygon.area, "heightExt": height,
            "notes": [], "arcs": bool(d.get("polygonArcs")),
        }

    def _read_categories(self) -> None:
        try:
            attributes = run_tapir("GetAttributesByType", {"attributeType": "ZoneCategory"}).get("attributes", [])
        except ArchicadError as e:
            print(f"Cannot read the zone categories: {e}")
            return
        for a in attributes:
            guid = str((a.get("attributeId") or {}).get("guid") or "").lower()
            if guid:
                self.categories[guid] = {"name": str(a.get("name") or ""), "code": ""}
        if not self.categories:
            return
        try:
            answer = run_tapir("GetZoneCategories", {"attributeIds": [{"attributeId": {"guid": g}}
                                                                      for g in self.categories]})
            for guid, item in zip(list(self.categories), answer.get("zoneCategories", [])):
                if isinstance(item, dict) and "error" not in item:
                    self.categories[guid]["code"] = str(item.get("categoryCode") or "")
        except ArchicadError as e:
            print(f"Cannot read the codes of the zone categories: {e}")

    @staticmethod
    def _share_height(a: dict, b: dict) -> bool:
        overlap = min(a["top"], b["top"]) - max(a["bottom"], b["bottom"])
        return overlap >= min(SPAN_OVERLAP, 0.5 * min(a["height"], b["height"]))

    def _find_containers(self) -> None:
        """ Zones that hold other zones (a plot, the gross area of a building) are not rooms: they are suggested as
        ignored, so they are neither calculated nor taken as any room's neighbour. """
        zones = list(self.zones.values())
        if not zones:
            return
        tree = STRtree([z["polygon"] for z in zones])
        for zone in zones:
            inside = []
            for index in tree.query(zone["polygon"]):
                other = zones[int(index)]
                if other is zone or other["area"] >= 0.9 * zone["area"] or not self._share_height(zone, other):
                    continue
                if zone["polygon"].intersection(other["polygon"]).area >= 0.9 * other["area"]:
                    inside.append(other["polygon"])
            if len(inside) >= 2 and unary_union(inside).intersection(zone["polygon"]).area >= 0.25 * zone["area"]:
                zone["container"] = True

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

    def _add_curtain_wall(self, detail: dict, box: dict | None) -> None:
        """ A curtain wall over its whole height: from the bottom to the top of its 3D bounding box, or from its
        absolute bottom and height when that box has no height, so a curtain wall drawn once over several storeys
        bounds the rooms of each of them. Only when neither can be read does it bound the rooms of its home storey
        alone. """
        d = detail.get("details") or {}
        body = element_body(detail)
        if body is None:
            line = read_ring(d.get("referenceLine"))
            width = float(d.get("nominalWidth") or 0.0) or 0.1
            if len(line) >= 2:
                body = LineString(line).buffer(width / 2.0, cap_style="flat", join_style="mitre")
        if body is None or body.is_empty:
            return
        bottom = top = None
        if box and float(box["zMax"]) - float(box["zMin"]) > EPSILON:
            bottom, top = float(box["zMin"]), float(box["zMax"])
        else:
            height = d.get("actualHeight") if isinstance(d.get("actualHeight"), (int, float)) else d.get("height")
            if isinstance(d.get("zCoordinate"), (int, float)) and isinstance(height, (int, float)) and height > EPSILON:
                bottom = float(d["zCoordinate"])
                top = bottom + float(height)
        self.walls.append({"guid": detail["elementId"]["guid"], "kind": "cw", "body": body,
                           "floor": int(detail.get("floorIndex", 0)), "bottom": bottom, "top": top})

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
        self.slabs.append({"guid": guid, "kind": "slab", "polygon": polygon, "top": top, "bottom": top - thickness,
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
        self.roofs.append({"guid": guid, "kind": "roof", "polygon": polygon, "slope": slope, "thickness": thickness,
                           "pitch": math.degrees(float(angle))})
        self._base_of(guid, d, thickness)

    def _boxes(self, ids: list[dict]) -> dict[str, dict]:
        """ The 3D bounding box of each element (xMin ... zMax, from the project origin), by GUID. """
        boxes = {}
        for chunk in batched(ids, 200):
            try:
                answer = run_tapir("Get3DBoundingBoxes", {"elements": [{"elementId": i} for i in chunk]}).get(
                    "boundingBoxes3D", [])
            except ArchicadError as e:
                print(f"Cannot read the 3D bounding boxes: {e}")
                continue
            for element_id, item in zip(chunk, answer):
                box = item.get("boundingBox3D") if isinstance(item, dict) else None
                if isinstance(box, dict) and all(isinstance(box.get(k), (int, float))
                                                 for k in ("xMin", "yMin", "zMin", "xMax", "yMax", "zMax")):
                    boxes[element_id["guid"]] = box
        return boxes

    def _projections(self, ids: list[dict]) -> dict:
        """ The plan view of the 3D model of each element, by GUID: its faces projected onto the plan and joined. A
        shell over a hall lies above the floor plan cut plane, so it has no cut fill to take its outline from, and
        the plan view of its bounding box also covers the rooms beside it where the shell is not parallel to the
        project axes. """
        projections = {}
        for chunk in batched(ids, 20):
            try:
                answer = run_tapir("Get3DGeometryOfElements", {"elements": [{"elementId": i} for i in chunk]}).get(
                    "geometries3D", [])
            except ArchicadError as e:
                print(f"Cannot read the 3D model of the shells: {e}")
                continue
            for element_id, geometry in zip(chunk, answer):
                if not isinstance(geometry, dict) or "error" in geometry:
                    continue
                faces = []
                for body in geometry.get("bodies") or []:
                    vertices = [_xy(v) if isinstance(v, dict) and "x" in v and "y" in v else None
                                for v in body.get("vertices") or []]
                    for face in body.get("polygons") or []:
                        try:
                            ring = [vertices[i] for i in face.get("vertexIds") or []]
                        except (IndexError, TypeError):
                            continue
                        if None in ring or len(ring) < 3:
                            continue
                        polygon = Polygon(ring)
                        if not polygon.is_valid:
                            polygon = shapely.make_valid(polygon)
                        if polygon.area > 1e-6:
                            faces.append(polygon)
                if not faces:
                    continue
                # the faces meet at their edges: joined with a little room, so no slivers stay open between them
                plan = unary_union([f.buffer(0.002, join_style="mitre") for f in faces])
                plan = plan.buffer(-0.002, join_style="mitre")
                if not plan.is_empty and plan.area > MIN_AREA:
                    projections[element_id["guid"]] = plan
        return projections

    def _add_shell(self, detail: dict, projection=None, box: dict | None = None) -> None:
        """ A shell as a roof: the plan view of its 3D model; when that cannot be read, the plan view of its 3D
        bounding box, else its cut fill. Its thickness and construction; its pitch is not read. "exact" says whether
        the outline is where the shell lies (its 3D model) or only around it (its box or cut fill). """
        d = detail.get("details") or {}
        polygon = projection
        if polygon is None and box is not None:
            x0, y0, x1, y1 = (float(box[k]) for k in ("xMin", "yMin", "xMax", "yMax"))
            if x1 - x0 > EPSILON and y1 - y0 > EPSILON:
                polygon = Polygon([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])
        if polygon is None:
            body = element_body(detail)
            polygon = largest_polygon(body) if body is not None else None
        if polygon is None:
            return
        guid = detail["elementId"]["guid"]
        thickness = float(d.get("thickness") or 0.0)
        self.roofs.append({"guid": guid, "kind": "shell", "polygon": polygon, "slope": 1.0, "thickness": thickness,
                           "pitch": 0.0, "exact": projection is not None})
        self._base_of(guid, d, thickness)

    def _add_mesh(self, detail: dict) -> None:
        """ A mesh as terrain: its outline (holes filled, as a building often stands in one) and its points at
        their project elevation: story level + mesh level + the point's z. """
        d = detail.get("details") or {}
        base = self._story_level(int(detail.get("floorIndex", 0))) + float(d.get("level") or 0.0)
        rings = [d.get("polygonCoordinates") or []] + [h.get("polygonCoordinates") or [] for h in d.get("holes") or []
                                                       if isinstance(h, dict)]
        rings += [s.get("coordinates") or [] for s in d.get("sublines") or [] if isinstance(s, dict)]
        points = [(float(p["x"]), float(p["y"]), base + float(p.get("z") or 0.0)) for ring in rings for p in ring
                  if isinstance(p, dict) and "x" in p and "y" in p]
        outline = make_polygon(read_ring(d.get("polygonCoordinates")))
        if outline is None or not points:
            return
        self.meshes.append({"guid": detail["elementId"]["guid"], "polygon": outline, "points": points})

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
        # every building material of the project: those of the constructions, and the others to offer to pick a
        # thermal conductivity from where one has none
        materials = {b.split(":")[1] for b in self.element_base.values() if b.startswith("mat:")}
        for item in composite_data.values():
            for skin in item.get("skins") or []:
                guid = ((skin.get("buildingMaterialId") or {}).get("attributeId") or {}).get("guid")
                if guid:
                    materials.add(guid)
        try:
            for a in run_tapir("GetAttributesByType", {"attributeType": "BuildingMaterial"}).get("attributes", []):
                guid = (a.get("attributeId") or {}).get("guid")
                if guid:
                    materials.add(guid)
        except ArchicadError as e:
            print(f"Cannot list the building materials: {e}")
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
                    conductivity = item.get("thermalConductivity")
                    self.materials[guid] = {
                        "name": str(item.get("name") or "?"),
                        "lambda": float(conductivity) if isinstance(conductivity, (int, float)) and conductivity > 0
                        else None}
        self._find_lambda_candidates()

        def material_layer(guid: str | None, thickness: float) -> dict:
            name = (self.materials.get(guid) or {}).get("name", "?") if guid else "?"
            return {"material": guid, "name": name, "thickness": thickness}

        for base in set(self.element_base.values()):
            info = {"name": "", "kind": "other", "r": None, "thickness": None, "layers": "", "layerList": [],
                    "note": "", "lambdaSource": "model"}
            if base.startswith("comp:"):
                item = composite_data.get(base.split(":")[1]) or {}
                info["name"] = str(item.get("name") or _("Composite"))
                info["kind"] = "layers"
                info["layerList"] = [material_layer(((s.get("buildingMaterialId") or {}).get("attributeId") or {})
                                                    .get("guid"), float(s.get("thickness") or 0.0))
                                     for s in item.get("skins") or []]
                info["thickness"] = sum(layer["thickness"] for layer in info["layerList"]) or None
            elif base.startswith("mat:"):
                _kind, guid, millimetres = base.split(":")
                layer = material_layer(guid, int(millimetres) / 1000.0)
                info.update(name=f"{layer['name']} {millimetres} mm", kind="layers", layerList=[layer],
                            thickness=layer["thickness"])
            elif base.startswith("profile:"):
                info["name"] = _("Complex profile")
                info["note"] = _("the layers of a complex profile are not read")
            else:
                info["name"] = _("Unknown construction")
            self.bases[base] = info
        self.recompute()

    def _find_lambda_candidates(self) -> None:
        """ For a building material without a thermal conductivity: the project's building materials whose names
        share words with its name, most shared words first, for you to pick from. None is used by itself: a similar
        name is no evidence of the same material ("Porenbeton" is not "Stahlbeton"), so the layer stays without λ
        until you pick or enter one. No table of the norms is built in: DIN 4108-4 and EN ISO 10456 are
        copyrighted. """
        def words(name: str) -> set[str]:
            return {w for w in re.findall(r"[^\W\d_]{3,}", name.lower()) if w not in GENERIC_WORDS}

        known = [(words(m["name"]), m["name"], m["lambda"]) for m in self.materials.values() if m["lambda"]]
        for guid, material in self.materials.items():
            if material["lambda"]:
                continue
            own = words(material["name"])
            scored = sorted(((len(own & other_words), name, value) for other_words, name, value in known
                             if own & other_words), key=lambda c: (-c[0], len(c[1]), c[1]))
            if scored:
                self.lambda_candidates[guid] = [(name, value) for _score, name, value in scored[:LAMBDA_CANDIDATES]]

    def layer_lambda(self, material: str | None) -> tuple[float | None, str, str]:
        """ The thermal conductivity of a building material: your entry, else the model's. Without either it is
        missing, and the reference names the building materials of the project you can pick its λ from. """
        if not material:
            return None, "missing", ""
        entry = self.lambda_entries.get(material)
        if entry is not None and entry > 0:
            return entry, "entry", ""
        model = (self.materials.get(material) or {}).get("lambda")
        if model:
            return model, "model", ""
        candidates = self.lambda_candidates.get(material)
        if candidates:
            return None, "missing", _("double-click λ to pick it from a similar building material ({candidates}) or "
                                      "to enter it", candidates=", ".join(f"{name} {fmt(value, 3)}"
                                                                          for name, value in candidates))
        return None, "missing", _("no similar building material in the project; enter λ from the manufacturer's "
                                  "data sheet (the tables of DIN 4108-4 and EN ISO 10456 are copyrighted and not "
                                  "built in)")

    def _compute(self, info: dict) -> None:
        """ R of a construction from its layers, with the λ of each layer as it is now. A layer without a thickness
        (a membrane) adds nothing. """
        if info["kind"] == "layers":
            total, missing, sources, texts = 0.0, [], set(), []
            for layer in info["layerList"]:
                value, source, ref = self.layer_lambda(layer["material"])
                layer.update(lam=value, lambdaSource=source, lambdaRef=ref)
                texts.append(f"{layer['name']} {fmt(layer['thickness'] * 1000)} mm")
                if layer["thickness"] <= EPSILON:
                    layer["r"] = 0.0
                elif value is None:
                    layer["r"] = None
                    missing.append(layer["name"])
                else:
                    layer["r"] = layer["thickness"] / value
                    total += layer["r"]
                    sources.add(source)
            info["layers"] = ", ".join(texts)
            info["r"] = total if info["layerList"] and not missing else None
            info["note"] = _("no thermal conductivity: {materials}", materials=", ".join(sorted(set(missing)))) \
                if missing else ""
            info["lambdaSource"] = "entry" if "entry" in sources else "model"
        elif info["kind"] == "stack":
            infos = [self.bases.get(k) or {"name": _("Unknown construction"), "r": None, "thickness": None,
                                           "layers": "", "note": "", "lambdaSource": "model"} for k in info["keys"]]
            thickest = max(range(len(infos)), key=lambda i: infos[i]["thickness"] or 0.0)
            left_out = [part["name"] for i, part in enumerate(infos) if part["r"] is None and i != thickest]
            info["r"] = None if infos[thickest]["r"] is None else sum(part["r"] or 0.0 for part in infos)
            notes = [part["note"] for part in infos if part["note"]]
            if left_out and info["r"] is not None:
                notes.append(_("left out of R, as it has no value: {names}", names=", ".join(left_out)))
            info["note"] = "; ".join(notes)
            info["layers"] = " | ".join(part["layers"] or part["name"] for part in infos)
            sources = {part.get("lambdaSource", "model") for part in infos if part["r"] is not None}
            info["lambdaSource"] = "entry" if "entry" in sources else "model"

    def recompute(self) -> None:
        """ R of every construction again, after a λ changed: the single ones first, then those they make up. """
        for info in self.bases.values():
            if info["kind"] != "stack":
                self._compute(info)
        for info in self.bases.values():
            if info["kind"] == "stack":
                self._compute(info)

    def layers_of(self, base: str) -> list[dict]:
        """ The layers of a construction, those of each element of a stack in turn. """
        info = self.bases.get(base) or {}
        if info.get("kind") == "stack":
            return [layer for key in info["keys"] for layer in self.layers_of(key)]
        return list(info.get("layerList") or [])

    def stack_base(self, elements: list[str]) -> str:
        """ The construction of elements that lie against each other (a wall and its lining, a slab with a screed
        or a plaster slab under it): one key, whose thermal resistance is the sum of theirs. A layer without a
        thermal conductivity is left out of the sum, unless it is the thickest. """
        keys = []
        for guid in elements:
            key = self.element_base.get(guid, "unknown")
            if key not in keys:
                keys.append(key)
        if len(keys) <= 1:
            return keys[0] if keys else "unknown"
        base = "+".join(keys)
        if base not in self.bases:
            infos = [self.bases.get(k) or {"name": _("Unknown construction"), "thickness": None} for k in keys]
            info = {"name": " + ".join(part["name"] for part in infos), "kind": "stack", "keys": keys, "r": None,
                    "thickness": sum(part["thickness"] or 0.0 for part in infos) or None, "layers": "",
                    "layerList": [], "note": "", "lambdaSource": "model"}
            self._compute(info)
            self.bases[base] = info
        return base

    # -- terrain --

    def ground_level(self, zone: dict) -> float | None:
        """ The terrain's project elevation at a zone, from the largest mesh under it (at least four times its
        area, so a mesh used as a floor or a plinth does not count): the mesh points nearest to the zone, weighted
        by the inverse square of their distance. None when no such mesh is there. """
        if "groundLevel" in zone:
            return zone["groundLevel"]
        point = zone["polygon"].representative_point()
        under = [m for m in self.meshes if m["polygon"].area >= 4.0 * zone["area"] and m["polygon"].covers(point)]
        level = None
        # the ground stands near the room: from 3 m below its floor to 8 m above it; a mesh that gives another
        # level (a mesh at the wrong height) is not the terrain of this room
        floor = zone.get("bottom")
        for mesh in sorted(under, key=lambda m: -m["polygon"].area):
            nearest = sorted(mesh["points"], key=lambda p: (p[0] - point.x) ** 2 + (p[1] - point.y) ** 2)[:12]
            weights = [1.0 / max((p[0] - point.x) ** 2 + (p[1] - point.y) ** 2, 0.01) for p in nearest]
            candidate = sum(w * p[2] for w, p in zip(weights, nearest)) / sum(weights)
            if floor is None or floor - 3.0 <= candidate <= floor + 8.0:
                level = candidate
                break
        zone["groundLevel"] = level
        return level

    # -- volumes --

    def read_volumes(self, guids) -> None:
        """ Archicad's volume of the zones, which roofs and solid operations cut; the prism of the outline and
        the height stays where Archicad gives none, or not less than the prism. """
        wanted = [g for g in guids if g in self.zones and g not in self.volumes]
        for chunk in batched(wanted, 200):
            try:
                answer = run_tapir("GetQuantitiesOfElements", {
                    "elements": [{"elementId": self.zones[g]["elementId"]} for g in chunk],
                    "calculateInOneCall": True}).get("quantitiesOfElements", [])
            except ArchicadError as e:
                print(f"Cannot read the zone volumes: {e}")
                answer = []
            for guid, item in zip(chunk, answer + [{}] * (len(chunk) - len(answer))):
                volume = (item.get("quantities") or {}).get("volume") if isinstance(item, dict) else None
                self.volumes[guid] = float(volume) if isinstance(volume, (int, float)) else None
                zone = self.zones[guid]
                if self.volumes[guid] is not None and EPSILON < self.volumes[guid] < zone["prismVolume"] * 0.98:
                    zone["volume"] = self.volumes[guid]
                    zone["volumeSource"] = "model"

    # -- boundaries --

    def _prepare(self) -> None:
        bodies = [w["body"] for w in self.walls]
        self.wall_tree = STRtree(bodies) if bodies else None
        self.slab_tree = STRtree([s["polygon"] for s in self.slabs]) if self.slabs else None
        self.wall_thickness = {w["guid"]: w["thickness"] for w in self.walls if w["kind"] == "wall" and w["thickness"]}
        self.set_ignored(self.ignored, force=True)
        axes = {w["guid"]: w.get("axis") for w in self.walls if w["kind"] == "wall"}
        skipped = sum(1 for o in self.openings if axes.get(o["wall"]) is None or not axes[o["wall"]].straight)
        if skipped:
            self.notes.append(_("{count} window(s) or door(s) in curved, polygonal or missing walls are not counted",
                                count=skipped))

    def set_ignored(self, ignored: set[str], force: bool = False) -> None:
        """ The zones that are not rooms; the boundaries are found again, as the neighbours change. """
        if not force and set(ignored) == self.ignored:
            return
        self.ignored = set(ignored)
        self.rooms = [z for z in self.zones.values() if z["guid"] not in self.ignored]
        self.room_tree = STRtree([z["polygon"] for z in self.rooms]) if self.rooms else None
        self.analysed = set()
        self._openings_placed = False

    def bounds(self, guid: str) -> dict:
        """ The zone with its boundaries found. """
        if not self._openings_placed:
            self._openings_placed = True
            self._place_openings()
        zone = self.zones[guid]
        if guid not in self.analysed:
            self.analysed.add(guid)
            zone["notes"] = []
            self._sides(zone)
            self._floors_and_ceilings(zone)
        return zone

    def _zones_at(self, point, span: dict | None = None, exclude=None) -> list[dict]:
        """ The rooms (not the ignored zones) that cover a point, the smallest first: where zones overlap, the
        smallest is the room. With span, only those that share enough of its height. """
        if self.room_tree is None:
            return []
        pt = Point(point)
        found = []
        for index in self.room_tree.query(pt):
            zone = self.rooms[int(index)]
            if zone is exclude or (span is not None and not self._share_height(zone, span)):
                continue
            if zone["polygon"].covers(pt):
                found.append(zone)
        return sorted(found, key=lambda z: z["area"])

    def _zone_at(self, point, span: dict | None = None, exclude=None) -> dict | None:
        found = self._zones_at(point, span, exclude)
        return found[0] if found else None

    def _spans(self, wall: dict, zone: dict) -> bool:
        if wall["bottom"] is None or wall["top"] is None:  # a curtain wall whose height could not be read
            return wall["floor"] == zone["floor"]
        overlap = min(wall["top"], zone["top"]) - max(wall["bottom"], zone["bottom"])
        return overlap >= min(SPAN_OVERLAP, 0.5 * zone["height"])

    def _hit(self, p, n, zone: dict) -> dict | None:
        """ The walls or curtain walls behind a point of the zone outline, looking outwards: the first one and every
        one lying against it (a lining, a plaster wall, an insulation drawn as a wall of its own), and the room on
        the far side of the last. None when nothing is there; ambiguous when the probe runs along a wall. """
        start = (p[0] - n[0] * BACK, p[1] - n[1] * BACK)
        reach = REACH + MAX_WALL
        ray = LineString([start, (p[0] + n[0] * reach, p[1] + n[1] * reach)])
        pieces = []
        for index in self.wall_tree.query(ray):
            wall = self.walls[int(index)]
            if not self._spans(wall, zone):
                continue
            for piece in lines_of(wall["body"].intersection(ray)):
                ts = [(x - start[0]) * n[0] + (y - start[1]) * n[1] for x, y in piece.coords]
                t0, t1 = min(ts), max(ts)
                # a body the probe starts in runs along it (a wall meeting this one at a corner)
                if t1 - t0 < 0.01 or t1 <= BACK + 0.01 or t0 < 0.005:
                    continue
                pieces.append((t0, t1, wall))
        first = [x for x in pieces if x[0] <= BACK + NEAR]
        if not first:
            return None
        first.sort(key=lambda x: (round(abs(x[0] - BACK), 3), 0 if x[2]["kind"] == "wall" else 1))
        t0, t1, wall = first[0]
        if t1 - t0 > MAX_WALL:
            return {"ambiguous": True}
        stack, far = [wall], t1
        for s0, s1, other in sorted(pieces, key=lambda x: x[0]):
            if any(other is w for w in stack) or s1 <= far or s0 > far + CHAIN_GAP:
                continue
            if s1 - s0 > MAX_WALL or s1 - t0 > 1.5 * MAX_WALL:
                break
            stack.append(other)
            far = s1
        neighbour = None
        for probe in PROBES:
            q = (start[0] + n[0] * (far + probe), start[1] + n[1] * (far + probe))
            neighbour = self._zone_at(q, zone)
            if neighbour is not None:
                break
        if neighbour is zone:
            return {"ambiguous": True}
        cw = stack[0]["kind"] == "cw"
        elements = tuple(w["guid"] for w in stack if (w["kind"] == "cw") == cw)
        return {"element": stack[0]["guid"], "elements": elements, "kind": stack[0]["kind"],
                "neighbour": neighbour["guid"] if neighbour else None, "far": far - BACK,
                "mid": (t0 + far) / 2.0 - BACK}

    def _sides(self, zone: dict) -> None:
        polygon = zone["polygon"]
        rings = [polygon.exterior] + list(polygon.interiors)
        totals: dict[tuple, dict] = {}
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
                    common = Counter((h["elements"], h["neighbour"]) for h in found).most_common(1)[0][0]
                    fallback = next(h for h in found if (h["elements"], h["neighbour"]) == common)
                    samples = [h if h and not h.get("ambiguous") else fallback for h in hits]
                else:
                    middle = (a[0] + u[0] * length / 2 + n[0] * PROBES[0], a[1] + u[1] * length / 2 + n[1] * PROBES[0])
                    other = self._zone_at(middle, zone, exclude=zone)
                    if other is not None:
                        samples = [{"open": other["guid"]}] * count
                    else:
                        samples = [{"element": None, "elements": (), "kind": "unknown", "neighbour": None,
                                    "far": 0.0, "mid": 0.0}] * count
                edges.append((piece, samples))
            factors = [1.0] * len(edges)
            if ring_index == 0 and edges:
                factors = self._outer_outline(zone, points, edges)
            for (piece, samples), factor in zip(edges, factors):
                for s in samples:
                    if "open" in s:
                        continue
                    key = (s["elements"], s["kind"], s["neighbour"])
                    entry = totals.get(key)
                    if entry is None:
                        base = "cw" if s["kind"] == "cw" else \
                            self.stack_base(list(s["elements"])) if s["elements"] else "unknown"
                        entry = totals[key] = {"element": s["element"], "elements": s["elements"], "kind": s["kind"],
                                               "neighbour": s["neighbour"], "base": base, "length": 0.0,
                                               "lengthExt": 0.0}
                    entry["length"] += piece
                    entry["lengthExt"] += piece * factor
        zone["pieces"] = list(totals.values())
        if any(p["kind"] == "unknown" for p in zone["pieces"]):
            zone["notes"].append(_("parts of the outline have no wall or zone behind them; counted as outside"))
        if zone["arcs"]:
            zone["notes"].append(_("curved zone edges are taken as straight"))

    def _outer_outline(self, zone: dict, points: list, edges: list) -> list[float]:
        """ The outline moved to the outer faces of the exterior walls and to the axes of the walls between rooms:
        its area, and per edge the factor of its length. Where short edges (a pilaster, a niche, a reveal) make the
        moved edges cross, the outline is closed over them instead, and every edge gets the factor of the whole
        perimeter. """
        polygon = zone["polygon"]
        zone.pop("outerPolygon", None)
        distances = []
        for piece, samples in edges:
            weighted = [(s["far"] if s["neighbour"] is None else s["mid"]) for s in samples if "element" in s]
            distances.append(max(0.0, sum(weighted) / len(samples)) if samples and weighted else 0.0)
        holes = sum(Polygon(h).area for h in polygon.interiors)
        shell = Polygon(polygon.exterior)
        corners = offset_ring(points, distances)
        outer = Polygon(corners) if len(corners) >= 3 else None
        if outer is not None and outer.is_valid and polygon.area * 0.8 < outer.area < polygon.area * 3.0 \
                and outer.covers(shell.buffer(-0.01)):
            zone["areaExt"] = outer.area - holes
            zone["outerPolygon"] = outer
            factors = []
            for i in range(len(points)):
                old = math.dist(points[i], points[(i + 1) % len(points)])
                new = math.dist(corners[i], corners[(i + 1) % len(corners)])
                factors.append(min(2.0, max(0.5, new / old)) if old > EPSILON else 1.0)
            return factors
        # every edge as a band of its own depth outwards, closed over the notches between them
        bands = [shell]
        for i, distance in enumerate(distances):
            a, b = points[i], points[(i + 1) % len(points)]
            length = math.dist(a, b)
            if distance <= EPSILON or length < EPSILON:
                continue
            n = ((b[1] - a[1]) / length, -(b[0] - a[0]) / length)
            bands.append(Polygon([a, b, (b[0] + n[0] * distance, b[1] + n[1] * distance),
                                  (a[0] + n[0] * distance, a[1] + n[1] * distance)]))
        gap = max(distances + [0.0]) + 0.05
        outer = largest_polygon(unary_union(bands).buffer(gap, join_style="mitre").buffer(-gap, join_style="mitre"))
        if outer is None or not polygon.area * 0.8 < outer.area < polygon.area * 3.0:
            zone["areaExt"] = polygon.area
            zone["notes"].append(_("the external outline could not be built; internal lengths are used"))
            return [1.0] * len(edges)
        outer = Polygon(outer.exterior)
        zone["areaExt"] = outer.area - holes
        zone["outerPolygon"] = outer
        factor = min(2.0, max(0.5, outer.exterior.length / shell.exterior.length)) \
            if shell.exterior.length > EPSILON else 1.0
        return [factor] * len(edges)

    def _stack(self, zone: dict, upwards: bool) -> list[dict]:
        """ The slabs of the floor (downwards from the zone's bottom) or of the ceiling (upwards from its top): the
        nearest one, and every one lying against it, such as a screed, an insulation or a plaster slab drawn as a
        slab of its own. """
        if self.slab_tree is None:
            return []
        polygon = zone["polygon"]
        level = zone["top"] if upwards else zone["bottom"]
        candidates, overlap = [], {}
        for index in self.slab_tree.query(polygon):
            slab = self.slabs[int(index)]
            area = slab["polygon"].intersection(polygon).area
            if area >= 0.1 * zone["area"]:
                candidates.append(slab)
                overlap[id(slab)] = area

        def gap(slab):
            if slab["bottom"] - 0.05 <= level <= slab["top"] + 0.05:
                return 0.0
            return min(abs(level - slab["bottom"]), abs(level - slab["top"]))

        near = [s for s in candidates if gap(s) <= SLAB_TOLERANCE]
        if not near:
            return []
        first = min(near, key=lambda s: (gap(s), -overlap[id(s)]))
        stack = [first]
        edge = first["top"] if upwards else first["bottom"]
        for slab in sorted(candidates, key=lambda s: s["bottom"] if upwards else -s["top"]):
            if any(slab is s for s in stack):
                continue
            face = slab["bottom"] if upwards else slab["top"]
            if abs(face - edge) <= CHAIN_GAP and slab["thickness"] + sum(s["thickness"] for s in stack) <= MAX_WALL:
                stack.append(slab)
                edge = slab["top"] if upwards else slab["bottom"]
        return stack

    def _covered(self, zone: dict, geometry, level: float, upwards: bool) -> float:
        """ The area of a floor or ceiling part over (or under) which another slab lies within a storey's height,
        where rooms nearby stand on (or reach up to) that floor: a space with no zone of its own, such as a corridor
        among the rooms of the storey above, not outside air. An attic or a crawl space with no rooms at all stays
        outside. """
        if self.slab_tree is None or self.room_tree is None or geometry.is_empty:
            return 0.0
        occupied = False
        for index in self.room_tree.query(zone["polygon"].buffer(10.0)):
            other = self.rooms[int(index)]
            face = other["bottom"] if upwards else other["top"]
            if other is not zone and abs(face - level) <= SPAN_OVERLAP:
                occupied = True
                break
        if not occupied:
            return 0.0
        found = []
        for index in self.slab_tree.query(geometry):
            slab = self.slabs[int(index)]
            if (upwards and level + 0.05 < slab["bottom"] < level + 4.5) or \
                    (not upwards and level - 4.5 < slab["top"] < level - 0.05):
                found.append(slab["polygon"])
        return unary_union(found).intersection(geometry).area if found else 0.0

    def _floors_and_ceilings(self, zone: dict) -> None:
        """ The rooms above and below by their heights, not by the story index: the nearest first, each taking the
        part it covers; then the floor or ceiling area under the walls between them goes to the room it borders. """
        polygon = zone["polygon"]
        nearby = []
        if self.room_tree is not None:
            for index in self.room_tree.query(polygon.buffer(WALL_GAP)):
                other = self.rooms[int(index)]
                if other is not zone:
                    nearby.append(other)
        for key, upwards in (("above", True), ("below", False)):
            def gap_of(other):
                return other["bottom"] - zone["top"] if upwards else zone["bottom"] - other["top"]

            def beyond(other):
                return other["bottom"] > zone["bottom"] + 0.5 if upwards else other["top"] < zone["top"] - 0.5

            found = sorted((o for o in nearby if -SPAN_OVERLAP <= gap_of(o) <= STACK_GAP and beyond(o)),
                           key=lambda o: (abs(gap_of(o)), o["area"]))
            rest = polygon
            parts: dict[str, float] = {}
            for other in found:
                if rest.is_empty or not rest.intersects(other["polygon"]):
                    continue
                piece = rest.intersection(other["polygon"]).area
                if piece > EPSILON:
                    parts[other["guid"]] = parts.get(other["guid"], 0.0) + piece
                    rest = rest.difference(other["polygon"])
            for other in found:
                if rest.is_empty or rest.area <= MIN_AREA:
                    break
                band = other["polygon"].buffer(WALL_GAP, join_style="mitre")
                piece = rest.intersection(band).area
                if piece > EPSILON:
                    parts[other["guid"]] = parts.get(other["guid"], 0.0) + piece
                    rest = rest.difference(band)
            zone[key] = [(g, a) for g, a in parts.items() if a > MIN_AREA]
            stack = self._stack(zone, upwards)
            zone["ceilingStack" if upwards else "floorStack"] = stack
            rest_area = 0.0 if rest.is_empty else rest.area
            if upwards:
                edge = max((s["top"] for s in stack), default=zone["top"])
                zone["restAbove"] = rest_area
                zone["restAboveCovered"] = self._covered(zone, rest, edge, True) \
                    if stack and rest_area > MIN_AREA else 0.0
            else:
                edge = min((s["bottom"] for s in stack), default=zone["bottom"])
                zone["restBelow"] = rest_area
                zone["restBelowCovered"] = self._covered(zone, rest, edge, False) \
                    if stack and rest_area > MIN_AREA else 0.0
        zone["roof"] = None
        if not zone["ceilingStack"]:
            best = None
            for roof in self.roofs:
                if roof["polygon"].intersects(polygon):
                    overlap = roof["polygon"].intersection(polygon).area
                    shell = roof["kind"] == "shell"
                    # a shell known only by its bounding box is the roof only of a room lying wholly inside that box
                    if shell and not roof.get("exact") and overlap < 0.95 * zone["area"]:
                        continue
                    # a shell over most of the room wins a near tie: a tiled roof further up lies over it
                    score = overlap * (1.15 if shell and overlap >= 0.5 * zone["area"] else 1.0)
                    if overlap > 0.1 * zone["area"] and (best is None or score > best[0]):
                        best = (score, roof)
            zone["roof"] = best[1] if best else None
        # the external height runs from the room's floor to the top of its ceiling (level to level)
        ceiling = sum(s["thickness"] for s in zone["ceilingStack"]) if zone["ceilingStack"] else \
            (zone["roof"]["thickness"] if zone["roof"] else None)
        story = self.stories.get(zone["floor"], {})
        if ceiling is not None:
            zone["heightExt"] = zone["height"] + ceiling
        elif story.get("next") is not None and zone["height"] <= story["next"] - story["level"] <= zone["height"] + 1.5:
            zone["heightExt"] = story["next"] - story["level"]
        else:
            zone["heightExt"] = zone["height"]
        zone["floorThickness"] = sum(s["thickness"] for s in zone["floorStack"])

    def _place_openings(self) -> None:
        """ Each window and door to the rooms on its two sides: the smallest room that shares the wall's height,
        looked for a little beyond each face of its wall (further when a lining stands in front of it). """
        for zone in self.zones.values():
            zone["openings"] = []
        walls = {w["guid"]: w for w in self.walls if w["kind"] == "wall"}
        skipped = 0
        for opening in self.openings:
            wall = walls.get(opening["wall"])
            axis = wall.get("axis") if wall else None
            if axis is None or not axis.straight:
                skipped += 1
                continue
            low, high = axis.s_range
            span = {"bottom": wall["bottom"], "top": wall["top"], "height": max(wall["top"] - wall["bottom"], 0.1)}
            sides = []
            for s, sign in ((high, 1.0), (low, -1.0)):
                found = None
                for probe in PROBES:
                    found = self._zone_at(axis.world(opening["center"], s + sign * probe), span)
                    if found is not None:
                        break
                sides.append(found)
            if (sides[0] is None and sides[1] is None) or sides[0] is sides[1]:
                continue
            for this, other in ((sides[0], sides[1]), (sides[1], sides[0])):
                if this is not None:
                    this["openings"].append({**opening, "neighbour": other["guid"] if other else None})
        self.skipped_openings = skipped


# ---- tables and tooltips ----

class Tooltip:
    """ A small window with a text, shown while the pointer rests on a widget. text is a string, or a function of the
    pointer event that gives the text for that place ("" for none), so one tooltip serves every heading of a table. """

    def __init__(self, widget, text):
        self.widget = widget
        self.text = text
        self.window = None
        self.job = None
        self.current = ""
        widget.bind("<Motion>", self._moved, add="+")
        widget.bind("<Leave>", lambda _e: self.hide(), add="+")
        widget.bind("<ButtonPress>", lambda _e: self.hide(), add="+")

    def _moved(self, event) -> None:
        text = self.text(event) if callable(self.text) else self.text
        if text and text == self.current:
            return
        self.hide()
        if text:
            self.current = text
            x, y = event.x_root + 14, event.y_root + 18
            self.job = self.widget.after(450, lambda: self._show(text, x, y))

    def _show(self, text: str, x: int, y: int) -> None:
        self.job = None
        window = tk.Toplevel(self.widget)
        window.wm_overrideredirect(True)
        try:
            window.attributes("-topmost", True)
        except tk.TclError:
            pass
        tk.Label(window, text=text, justify="left", wraplength=440, background="#ffffe6", foreground="#222222",
                 relief="solid", borderwidth=1, padx=6, pady=4).pack()
        window.wm_geometry(f"+{x}+{y}")
        self.window = window

    def hide(self) -> None:
        if self.job is not None:
            self.widget.after_cancel(self.job)
            self.job = None
        if self.window is not None:
            self.window.destroy()
            self.window = None
        self.current = ""


def sort_key(text) -> tuple:
    """ Numbers by their value, texts alphabetically, empty cells last. """
    text = str(text).strip()
    if not text:
        return (2, 0.0, "")
    number = parse_number(text.split(" ")[0])
    return (0, number, "") if number is not None else (1, 0.0, text.lower())


def sort_table(tree, column: str | None = None) -> None:
    """ Sorts the rows of a table by a column: a click on its heading sorts it ascending, a second one descending.
    Without a column, the table is sorted again as the user last chose (after it was filled anew). Sum rows stay at
    the end, and the rows under a row (the layers of a construction) stay in their order. """
    if column is not None:
        last = getattr(tree, "sort_state", None)
        tree.sort_state = (column, bool(last and last[0] == column and not last[1]))
    state = getattr(tree, "sort_state", None)
    if not state:
        return
    column, reverse = state
    items = list(tree.get_children(""))
    fixed = [i for i in items if "total" in tree.item(i, "tags")]
    rows = [i for i in items if "total" not in tree.item(i, "tags")]
    rows.sort(key=lambda i: sort_key(tree.set(i, column)), reverse=reverse)
    for position, item in enumerate(rows + fixed):
        tree.move(item, "", position)
    for name, text in tree.heading_texts.items():
        tree.heading(name, text=text + ((" ▼" if reverse else " ▲") if name == column else ""))


def follow_width(label, margin: int = 24) -> None:
    """ The text of a label wraps at the width of the frame it is in, so it follows the window's width. """
    label.configure(wraplength=300)
    label.master.bind("<Configure>", lambda e: label.configure(wraplength=max(200, e.width - margin)), add="+")


def setup_table(tree, tips: dict[str, str]) -> None:
    """ Every column keeps the width the user drags it to, but the last one, which takes up the rest of the window's
    width (a horizontal scrollbar when the columns are wider than the window); a click on a heading sorts by that
    column, and each heading explains itself on hover. """
    tree.heading_texts = {}
    columns = tree["columns"]
    for column in columns:
        tree.column(column, stretch=column == columns[-1])
        tree.heading_texts[column] = tree.heading(column, "text")
        tree.heading(column, command=lambda c=column: sort_table(tree, c))
    tree.column("#0", stretch=False)
    scrollbar = ttk.Scrollbar(tree.container, orient="horizontal", command=tree.xview)
    tree.configure(xscrollcommand=scrollbar.set)
    scrollbar.grid(row=1, column=0, sticky="ew")
    tree.sort_state = None

    def tip(event) -> str:
        if tree.identify_region(event.x, event.y) != "heading":
            return ""
        column = tree.identify_column(event.x)
        index = int(column[1:]) - 1 if column.startswith("#") else -1
        columns = tree["columns"]
        if not 0 <= index < len(columns):
            return ""
        text = _(tips.get(columns[index], ""))
        return (text + "\n" if text else "") + _("Click to sort by this column.")

    tree.tooltip = Tooltip(tree, tip)


def element_ids(guids) -> list[dict]:
    return [{"elementId": {"guid": g}} for g in dict.fromkeys(g for g in guids if g)]


# ---- the window ----

class RoomHeatLoad:
    def __init__(self):
        self.model: ModelReader | None = None
        self.project_name = "Untitled"
        self.project_location = ""
        self.data: dict = {"parameters": {}, "parameterSources": {}, "stories": {}, "rooms": {},
                           "constructions": {}, "scope": {}, "categories": {}, "materials": {}, "uRead": {}}
        self.setting_parameters = False
        self.type_cache: dict[str, tuple[str, str]] = {}
        self.layer_rows: dict[str, str | None] = {}
        self.problems: list[dict] = []
        self.result_problems: list[dict] = []
        self.type_names = dict(TYPE_NAMES_DE if LANGUAGE == "de" else TYPE_NAMES)
        self.archicad_major = 0
        self.location_text = ""
        self.statuses: dict[str, str] = {}
        self.construction_rows: dict[str, dict] = {}
        self.shown_construction_rows: dict[str, dict] = {}
        self.custom_properties: dict[tuple[str, str], dict] = {}
        self.availability: tuple[tuple, dict[str, int]] | None = None
        self.model_inputs: dict[str, dict] = {}
        self.scope_switches: list[ttk.Checkbutton] = []
        self.results: list[dict] = []
        self.lines: list[dict] = []
        self.unheated_temperatures: dict[str, float] = {}
        self.properties: dict[str, dict] = {}
        self.readable_properties: dict[str, dict] = {}
        self.property_labels: dict[str, str] = {}
        self.u_lookup: dict[str, dict] = {}
        self.u_values: dict[str, dict[str, float | None]] = {}
        self.archicad_version = ""
        self.conformity: tuple[list[str], list[str]] = ([], [])
        self.parameters_used: dict = {}
        self.totals: dict[str, dict] = {}
        self.building_total: dict = {}
        self.window = ScriptWindow(
            _("Room Heat Load (EN 12831-1)"),
            _("The design heat load of every heated room, taken from the zones and the elements around them. It "
              "asks only for what the model cannot tell. ") + _(DISCLAIMER),
            min_width=1180, min_height=760)
        # A size of its own: many texts wrap at the window's width, so a window that took its size from its texts
        # would change both in turn without end. The user can still resize it.
        root = self.window.root
        root.geometry(f"{max(1180, min(1620, root.winfo_screenwidth() - 40))}x"
                      f"{max(760, min(1020, root.winfo_screenheight() - 60))}")
        self._build_body()
        self.window.add_button(_("Write to model..."), self.write_back)
        self.window.add_button(_("Export..."), self.export)
        self.window.add_button(_("Read model"), self.read_model)
        self.window.add_button(_("Calculate"), self.calculate, primary=True)

    # -- layout --

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(0, weight=1)
        self.scope_only = tk.BooleanVar(value=True)
        self.notebook = ttk.Notebook(body)
        self.notebook.grid(row=0, column=0, sticky="nsew")
        self._build_project_tab()
        self._build_rooms_tab()
        self._build_constructions_tab()
        self._build_results_tab()
        self._build_problems_tab()

    def _build_project_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Project"))
        tab.columnconfigure(0, weight=1)
        # in a narrow window the left side gives way: its long references are also in the tooltips
        tab.columnconfigure(1, weight=1, minsize=540)
        tab.rowconfigure(1, weight=1)

        method = ttk.LabelFrame(tab, text=_("Method"), padding=(10, 6))
        method.grid(row=0, column=0, sticky="new", padx=(0, 8))
        self.data_set = tk.StringVar(value=_(DATA_SETS["DE"]["label"]))
        self.measurement = tk.StringVar(value=_(MEASUREMENTS["external"]))
        self.ventilation = tk.StringVar(value=_(VENTILATION["natural"]))
        self.language = tk.StringVar(value=_(LANGUAGES["auto"]))
        self.ground_source = tk.StringVar(value=_(GROUND_SOURCES["terrain"]))
        rows = [(_("National data set"), self.data_set, [_(d["label"]) for d in DATA_SETS.values()],
                 "The national annex whose values and rules the calculation and the report follow. Germany: DIN/TS "
                 "12831-1:2020-04, which asks for external dimensions."),
                (_("Measurement basis"), self.measurement, [_(m) for m in MEASUREMENTS.values()],
                 "Internal dimensions take the zone outlines and the clear room heights; external dimensions take the "
                 "outer faces of the exterior walls, the axes of the walls between rooms and the storey heights."),
                (_("Ventilation"), self.ventilation, [_(v) for v in VENTILATION.values()],
                 "Window ventilation: the larger of the infiltration and the minimum air change. A ventilation "
                 "system: the minimum air change, warmed by its heat recovery, on top of the infiltration."),
                (_("Ground level"), self.ground_source, [_(v) for v in GROUND_SOURCES.values()],
                 "Where the ground is around each room: below it, walls and floors touch the ground. From the terrain "
                 "meshes of the model (also on hidden layers), else the input Ground level below."),
                (_("Language (from the next start)"), self.language, [_(v) for v in LANGUAGES.values()],
                 "The language of this window. Automatic follows the language of the running Archicad and uses its "
                 "terms. Names that come from the project (room categories, building materials, composites, "
                 "properties, storeys) are shown as they are in the project, in the language it was made in.")]
        for row, (label, var, values, tip) in enumerate(rows):
            text = ttk.Label(method, text=label)
            text.grid(row=row, column=0, sticky="w", pady=2)
            box = ttk.Combobox(method, textvariable=var, values=values, state="readonly", width=52)
            box.grid(row=row, column=1, sticky="w", padx=(8, 0), pady=2)
            box.bind("<<ComboboxSelected>>", lambda _e: self._inputs_changed())
            Tooltip(text, _(tip))
            Tooltip(box, _(tip))
        self.visible_only = tk.BooleanVar(value=True)
        visible = ttk.Checkbutton(method, text=_("Read only the elements the current view shows (layer combination "
                                                 "and renovation filter); applies to Read model"),
                                  variable=self.visible_only)
        visible.grid(row=len(rows), column=0, columnspan=2, sticky="w", pady=2)
        Tooltip(visible, _("Open the view (layer combination, renovation filter) that shows the building you want "
                           "to calculate before Read model, so that hidden variants and demolished parts do not count. "
                           "The terrain meshes are always read."))
        self.basis_note = ttk.Label(method, text="", style="Muted.TLabel", justify="left")
        self.basis_note.grid(row=len(rows) + 1, column=0, columnspan=2, sticky="w", pady=(4, 0))
        follow_width(self.basis_note)

        scope = ttk.LabelFrame(tab, text=_("Rooms to calculate"), padding=(10, 6))
        scope.grid(row=0, column=1, sticky="new")
        self.scope = tk.StringVar(value="all")
        ttk.Radiobutton(scope, text=_("Every heated room of the model"), value="all", variable=self.scope,
                        command=self._inputs_changed).grid(row=0, column=0, columnspan=2, sticky="w")
        ttk.Radiobutton(scope, text=_("Only the picked zones (one building or part)"), value="selection",
                        variable=self.scope, command=self._inputs_changed).grid(row=1, column=0, sticky="w")
        ttk.Button(scope, text=_("Use selected zones"), command=self.window.guarded(self.take_scope)).grid(
            row=2, column=0, sticky="w", padx=(20, 0), pady=(2, 0))
        self.scope_note = ttk.Label(scope, text="", style="Muted.TLabel", justify="left")
        self.scope_note.grid(row=3, column=0, columnspan=2, sticky="w", pady=(4, 0))
        follow_width(self.scope_note)

        values = ttk.LabelFrame(tab, text=_("Inputs the model cannot tell"), padding=(10, 6))
        values.grid(row=1, column=0, sticky="nsew", padx=(0, 8), pady=(8, 0))
        self.parameter_vars: dict[str, tk.StringVar] = {}
        self.parameter_sources: dict[str, ttk.Label] = {}
        for row, parameter in enumerate(PARAMETERS):
            label = ttk.Label(values, text=_(parameter["label"]))
            label.grid(row=row, column=0, sticky="w", pady=1)
            var = tk.StringVar(value=default_text(parameter))
            var.trace_add("write", lambda *_a, key=parameter["key"]: self._parameter_edited(key))
            self.parameter_vars[parameter["key"]] = var
            entry = ttk.Entry(values, textvariable=var, width=8)
            entry.grid(row=row, column=1, sticky="w", padx=(8, 0), pady=1)
            entry.bind("<FocusOut>", lambda _e, key=parameter["key"]: self._restore_default(key))
            ttk.Label(values, text=parameter["unit"]).grid(row=row, column=2, sticky="w", padx=(4, 0))
            source = ttk.Label(values, text="", style="Muted.TLabel")
            source.grid(row=row, column=3, sticky="w", padx=(8, 0))
            self.parameter_sources[parameter["key"]] = source
            for widget in (label, entry, source):
                Tooltip(widget, lambda _e, key=parameter["key"]: self._parameter_tip(key))
        self.location_label = ttk.Label(values, text="", style="Muted.TLabel", justify="left")
        self.location_label.grid(row=len(PARAMETERS), column=0, columnspan=4, sticky="w", pady=(6, 0))
        follow_width(self.location_label)
        guide = ttk.Frame(values)
        guide.grid(row=len(PARAMETERS) + 1, column=0, columnspan=4, sticky="w", pady=(6, 0))
        guide_button = ttk.Button(guide, text=_("How to model for this calculation..."), command=self.show_guidance)
        guide_button.pack(side="left")
        Tooltip(guide_button, _(GUIDANCE))

        right = ttk.Frame(tab)
        right.grid(row=1, column=1, sticky="nsew", pady=(8, 0))
        right.columnconfigure(0, weight=1)
        right.rowconfigure(0, weight=1)
        right.rowconfigure(1, weight=1)
        categories = ttk.LabelFrame(right, text=_("Zone categories: what their zones are"), padding=(10, 6))
        categories.grid(row=0, column=0, sticky="nsew")
        categories.columnconfigure(0, weight=1)
        categories.rowconfigure(0, weight=1)
        self.category_tree = make_tree(categories, [("category", _("Zone category"), 190, "w"),
                                                    ("zones", _("Zones"), 60, "e"),
                                                    ("type", _("Type"), 200, "w"),
                                                    ("theta", "θint °C", 90, "e")], height=5)
        self.category_tree.container.grid(row=0, column=0, sticky="nsew")
        self.category_tree.bind("<Double-1>", self._edit_category)
        setup_table(self.category_tree, {
            "category": "The zone category, as it is named in the project (its code and name).",
            "zones": "How many zones of the model have this category (or were given it on the Rooms tab).",
            "type": "Heated, unheated, outside or not a room, for every zone of the category. A room's own type on "
                    "the Rooms tab wins. Without an entry each zone gets a suggestion from its name.",
            "theta": "The internal design temperature of the heated rooms of the category, from 10 to 30 °C. A room's "
                     "own temperature on the Rooms tab wins. Without an entry: 24 °C for bathrooms, else 20 °C."})
        note = ttk.Label(categories, text=_("Double-click Type or θint to set it for every zone of the category (a "
                                            "room's own entry still wins); double-click elsewhere to select the zones "
                                            "in Archicad. Zones that hold other zones, such as a plot or the gross "
                                            "area of a building, are suggested as not a room."),
                         style="Muted.TLabel", justify="left")
        note.grid(row=1, column=0, sticky="w", pady=(4, 0))
        follow_width(note)
        stories = ttk.LabelFrame(right, text=_("Storeys: what is outside the rooms"), padding=(10, 6))
        stories.grid(row=1, column=0, sticky="nsew", pady=(8, 0))
        stories.columnconfigure(0, weight=1)
        stories.rowconfigure(0, weight=1)
        self.story_tree = make_tree(stories, [("story", _("Storey"), 160, "w"),
                                              ("walls", _("Exterior walls touch"), 150, "w"),
                                              ("floor", _("Floor with no room below"), 170, "w")], height=5)
        self.story_tree.container.grid(row=0, column=0, sticky="nsew")
        self.story_tree.bind("<Double-1>", self._edit_story)
        setup_table(self.story_tree, {
            "story": "The storey, with its index and name in the project.",
            "walls": "What touches the exterior walls of the storey's rooms where no room is behind them. By the "
                     "ground level: the ground below it, outside air above it.",
            "floor": "What is under a floor with no room below it. By the ground level: the ground when the floor "
                     "is at most 0.5 m above the ground level, else outside air."})
        note = ttk.Label(stories, text=_("Double-click a value to change it, or a storey to select its zones in "
                                         "Archicad. By the ground level: below the terrain (or the ground level input) "
                                         "the ground, above it outside air. A room with nothing behind its wall faces "
                                         "outside; unheated spaces need a zone of their own."),
                         style="Muted.TLabel", justify="left")
        note.grid(row=1, column=0, sticky="w", pady=(4, 0))
        follow_width(note)

    def _build_rooms_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Rooms"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        top = ttk.Frame(tab)
        top.grid(row=0, column=0, sticky="ew", pady=(0, 6))
        top.columnconfigure(2, weight=1)
        self.rooms_only_check = tk.BooleanVar(value=False)
        ttk.Checkbutton(top, text=_("Only rooms to check (new, changed or with a suggested type)"),
                        variable=self.rooms_only_check, command=self._show_rooms).grid(row=0, column=0, sticky="w")
        self._scope_switch(top).grid(row=0, column=1, sticky="w", padx=(12, 0))
        note = ttk.Label(top, text=_("Double-click Zone category, Type, θint, n_min or f_RH to change it; double-click "
                                     "elsewhere to select the zone in Archicad."),
                         style="Muted.TLabel", justify="left")
        note.grid(row=1, column=0, columnspan=3, sticky="w", pady=(4, 0))
        follow_width(note)
        self.room_tree = make_tree(tab, [("check", _("Check"), 70, "w"), ("story", _("Storey"), 110, "w"),
                                         ("number", _("No."), 60, "w"), ("name", _("Name"), 170, "w"),
                                         ("category", _("Zone category"), 150, "w"),
                                         ("type", _("Type"), 120, "w"), ("theta", "θint °C", 70, "e"),
                                         ("thetaSource", _("Source"), 170, "w"), ("nMin", "n_min 1/h", 70, "e"),
                                         ("fRH", "f_RH W/m²", 70, "e"), ("area", "A m²", 70, "e"),
                                         ("volume", "V m³", 70, "e"), ("notes", _("Notes"), 300, "w")], height=16)
        self.room_tree.container.grid(row=1, column=0, sticky="nsew")
        self.room_tree.tag_configure("check", foreground="#a15c00")
        self.room_tree.bind("<Double-1>", self._edit_room)
        setup_table(self.room_tree, {
            "check": "new: not in the last calculation; changed: its area, volume or name changed since; type?: its "
                     "type is only suggested from its name.",
            "story": "The storey of the zone.",
            "number": "The zone number, as in the model.",
            "name": "The zone name, as in the model.",
            "category": "The zone category. Double-click to give the room another one for this calculation when the "
                        "model's is wrong (the model is not changed); the room then gets the type and temperature of "
                        "that category as its suggestion.",
            "type": "Heated, unheated, outside or not a room. * marks a suggestion from the zone's name. Without an "
                    "entry: the type stored in the zone (Write to model), else the room category's. Unheated rooms get "
                    "their temperature from their heat balance.",
            "theta": "The internal design temperature of a heated room: a list from 10 to 30 °C in 0.5 K steps. "
                     "Without an entry: the temperature stored in the zone (Write to model), else the room "
                     "category's, else 24 °C for bathrooms and 20 °C for other rooms. Unheated rooms get theirs from "
                     "Calculate.",
            "thetaSource": "Where θint comes from: your entry, the model (stored in the zone), the room category, a "
                           "suggestion or the heat balance.",
            "nMin": "The minimum air change of the room, for an unheated room its air change with outside. Without an "
                    "entry: the project input n_min, for an unheated room n_u.",
            "fRH": "The heating-up allowance of the room. Without an entry: the project input f_RH.",
            "area": "The area of the zone outline.",
            "volume": "The volume of the zone: Archicad's (cut by roofs and solid operations) after Calculate, else "
                      "its outline times its height.",
            "notes": "What the boundaries of the room showed, e.g. parts of the outline with no wall behind them. "
                     "Every such note is also on the Model problems tab."})

    def _build_constructions_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Constructions"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(2, weight=1)
        top = ttk.Frame(tab)
        top.grid(row=0, column=0, sticky="ew", pady=(0, 6))
        top.columnconfigure(0, weight=1)
        self._scope_switch(top).grid(row=0, column=0, sticky="w")
        note = ttk.Label(top, text=_("U-values by construction and what is behind it. Open a construction (▸) to see "
                                     "its layers; double-click λ of a layer to enter the thermal conductivity of its "
                                     "building material, and the U-value follows. Double-click Your U to enter the "
                                     "U-value of the whole construction instead (for example from a product data "
                                     "sheet); empty it to go back. Double-click elsewhere to select the elements in "
                                     "Archicad."), style="Muted.TLabel", justify="left")
        note.grid(row=1, column=0, sticky="w", pady=(4, 0))
        follow_width(note)
        source = ttk.LabelFrame(tab, text=_("U-values of windows, doors and curtain walls read per element from a "
                                            "property"), padding=(10, 6))
        source.grid(row=1, column=0, sticky="ew", pady=(0, 6))
        self.u_read_vars: dict[str, tk.StringVar] = {}
        self.u_read_boxes: list[ttk.Combobox] = []
        for column, part in enumerate(U_PROPERTY_PARTS):
            ttk.Label(source, text=_(PARTS[part])).grid(row=0, column=column * 2, sticky="w",
                                                        padx=(0 if column == 0 else 16, 0))
            var = tk.StringVar(value="")
            box = ttk.Combobox(source, textvariable=var, state="readonly", width=24)
            box.grid(row=0, column=column * 2 + 1, sticky="ew", padx=(6, 0))
            source.columnconfigure(column * 2 + 1, weight=1)
            box.bind("<<ComboboxSelected>>",
                     lambda _e, part=part: self.window.guarded(lambda: self._u_property_picked(part))())
            self.u_read_vars[part] = var
            self.u_read_boxes.append(box)
        self.u_read_note = ttk.Label(source, text="", style="Muted.TLabel", justify="left")
        self.u_read_note.grid(row=1, column=0, columnspan=6, sticky="w", pady=(4, 0))
        follow_width(self.u_read_note, 40)
        self.construction_tree = make_tree(tab, [("check", _("Check"), 60, "w"), ("part", _("Part"), 100, "w"),
                                                 ("use", _("Behind it"), 110, "w"), ("name", _("Construction"), 260, "w"),
                                                 ("d", "d mm", 60, "e"), ("lambda", "λ W/(mK)", 80, "e"),
                                                 ("r", "R m²K/W", 70, "e"), ("derived", _("Derived U"), 90, "e"),
                                                 ("entry", _("Your U"), 70, "e"), ("used", _("Used U"), 70, "e"),
                                                 ("source", _("Source"), 160, "w"), ("area", "A m²", 70, "e"),
                                                 ("note", _("Notes"), 300, "w")], height=14, show_tree=True)
        self.construction_tree.column("#0", width=28, minwidth=28)
        self.construction_tree.container.grid(row=2, column=0, sticky="nsew")
        self.construction_tree.tag_configure("check", foreground="#a15c00")
        self.construction_tree.tag_configure("layer", foreground="#555555")
        self.construction_tree.bind("<Double-1>", self._edit_construction)
        setup_table(self.construction_tree, {
            "check": "new: not in the last calculation; U?: its U-value is only suggested or missing.",
            "part": "Wall, window, door, curtain wall, floor or ceiling / roof.",
            "use": "What is behind it: outside air, the ground, or another room.",
            "name": "The composite, building material with its thickness, or library part of the elements, as named "
                    "in the project; elements lying against each other (a lining, a screed) are joined with +. A "
                    "layer row names its building material.",
            "d": "The thickness of the layer.",
            "lambda": "The thermal conductivity λ of the layer's building material: from the building material in "
                      "the project, or your entry (double-click: type it, or pick the λ of a building material of "
                      "the project with a similar name). Your entry applies to every layer of that building "
                      "material. Without either the layer has no λ.",
            "r": "The thermal resistance R = d / λ of a layer, and the sum of the layers of a construction.",
            "derived": "U = 1 / (Rsi + R + Rse), with the surface resistances of EN ISO 6946. Against the ground it "
                       "is worked out per room after EN ISO 13370.",
            "entry": "Your U-value of the whole construction; it wins over the layers. Double-click to enter it.",
            "used": "The U-value the calculation uses.",
            "source": "Where the used U-value (or a layer's λ) comes from.",
            "area": "The area of the construction in the rooms this tab shows.",
            "note": "Missing thermal conductivities and the building materials to pick one from, layers left out, "
                    "where a suggestion comes from."})

    def _build_results_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Results"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        self.result_note = ttk.Label(tab, text=_("Press Calculate."), justify="left")
        self.result_note.grid(row=0, column=0, sticky="w", pady=(0, 6))
        follow_width(self.result_note, 44)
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
        tips = {"number": "The zone number.", "name": "The zone name.", "story": "The storey.",
                "theta": "The internal design temperature θint in °C.", "area": "The area of the room in m².",
                "phiT": "The transmission heat loss: the sum of the columns before it.",
                "phiV": "The ventilation heat loss.", "phiRH": "The heating-up allowance: area times f_RH.",
                "phiHL": "The design heat load of the room: Φ_T + Φ_V + Φ_RH.",
                "specific": "The design heat load per m² of the room. Values below 10 or above 250 W/m² are listed on "
                            "the Model problems tab."}
        tips.update({c: "The transmission heat loss in W through the room's boundaries of this kind." for c in CATEGORIES})
        setup_table(self.result_tree, tips)

        write = ttk.LabelFrame(tab, text=_("Write to model (only when you press Write to model)"), padding=(10, 6))
        write.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        write.columnconfigure(1, weight=1)
        self.write_targets: dict[str, tk.StringVar] = {}
        for row, (key, label) in enumerate((("phiHL", _("Design heat load (W) to")),
                                            ("specific", _("Specific heat load (W/m²) to")),
                                            ("theta", _("Internal temperature (°C) to")))):
            ttk.Label(write, text=label).grid(row=row, column=0, sticky="w", pady=1)
            var = tk.StringVar(value="")
            shown = ttk.Entry(write, textvariable=var, state="readonly")
            shown.grid(row=row, column=1, sticky="ew", padx=(6, 0), pady=1)
            button = ttk.Button(write, text=_("Pick..."), command=self.window.guarded(
                lambda k=key: self._pick_property(k)))
            button.grid(row=row, column=2, sticky="w", padx=(6, 0), pady=1)
            tip = _("A custom number or text property of the zones that Write to model fills with this value of each "
                    "calculated room. Pick... lists only the properties every calculated zone can take, by group "
                    "and with a search, and can create a new one. Empty: not written.")
            Tooltip(shown, tip)
            Tooltip(button, tip)
            self.write_targets[key] = var
        self.store_inputs = tk.BooleanVar(value=True)
        store = ttk.Checkbutton(write, variable=self.store_inputs, text=_(
            "Also store each room's type and θint in the model (properties Pset_SpaceThermalRequirements / "
            "SpaceTemperatureWinterMin and Pset_SpaceCommon / IsExternal)"))
        store.grid(row=3, column=0, columnspan=3, sticky="w", pady=(4, 0))
        Tooltip(store, _("Write to model also stores the type (heated or unheated) and the internal design "
                         "temperature the calculation used for each of its rooms in custom properties of the zones, "
                         "named after the IFC properties for them, and creates them when the project has none. Read "
                         "model takes them as the rooms' values on every computer, so they are not only in this "
                         "computer's file; an IFC translator can map them to the IFC property sets. Suggested values "
                         "are stored too, and count as values from the model afterwards."))
        note = ttk.Label(write, text=_("Leave a field empty to skip it. Only the custom properties every calculated "
                                       "zone can take (their classification) are offered."),
                         style="Muted.TLabel", justify="left")
        note.grid(row=4, column=0, columnspan=3, sticky="w", pady=(4, 0))
        follow_width(note)

    def _build_problems_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Model problems"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        top = ttk.Frame(tab)
        top.grid(row=0, column=0, sticky="ew", pady=(0, 6))
        top.columnconfigure(0, weight=1)
        self._scope_switch(top).grid(row=0, column=0, sticky="w")
        self.problem_note = ttk.Label(top, text=_("Press Read model."), justify="left")
        self.problem_note.grid(row=1, column=0, sticky="w", pady=(4, 0))
        follow_width(self.problem_note)
        self.problem_tree = make_tree(tab, [("what", _("Element"), 110, "w"), ("story", _("Storey"), 110, "w"),
                                            ("item", _("Room or construction"), 260, "w"),
                                            ("reason", _("Problem"), 700, "w")], height=18)
        self.problem_tree.container.grid(row=1, column=0, sticky="nsew")
        self.problem_tree.bind("<Double-1>", lambda _e: self.window.guarded(self._select_problem)())
        setup_table(self.problem_tree, {
            "what": "The kind of element the problem is at, as Archicad names it.",
            "story": "The storey of the room.",
            "item": "The room (number and name) or the construction.",
            "reason": "What looks wrong or could not be calculated, and what to check in the model."})

    def _scope_switch(self, parent) -> ttk.Checkbutton:
        """ The switch, on the Rooms, Constructions and Model problems tabs, between the picked rooms with their
        neighbours and the whole model; one setting for all three. """
        switch = ttk.Checkbutton(parent, variable=self.scope_only, command=self.window.guarded(self._scope_view_changed),
                                 text=_("Only the picked rooms and their neighbours (off: the whole model)"))
        Tooltip(switch, _("With Only the picked zones on the Project tab, the Rooms, Constructions and Model problems "
                          "tabs show the picked rooms, the rooms next to, above and below them and the unheated rooms "
                          "the calculation needs. Turn it off to see the whole model. It does not change what is "
                          "calculated."))
        self.scope_switches.append(switch)
        return switch

    def _scope_view_changed(self) -> None:
        self.data["scope"]["showPickedOnly"] = bool(self.scope_only.get())
        self.save_data()
        if self.model is not None:
            self._collect_constructions()
            self._show_rooms()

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
                self.archicad_major = int(info.get("version") or 0)
            except (ArchicadError, ValueError, TypeError):
                self.archicad_version = "Archicad"
            try:
                project = run_tapir("GetProjectInfo")
                self.project_name = "Untitled" if project.get("isUntitled") else \
                    str(project.get("projectName") or "Untitled")
                self.project_location = "" if project.get("isUntitled") else \
                    str(project.get("projectLocation") or project.get("projectPath") or "")
            except ArchicadError:
                self.project_name = "Untitled"
                self.project_location = ""
            self._load_type_names()
            self._load_location()
            self._load_properties()
            self._lookup_u_properties()
        self._load_data()
        self._apply_u_properties()
        self._inputs_changed()
        # nothing of the model is read before the user asks for it: reading takes minutes on a large project
        self.window.set_status(_("Check the inputs and the view, then press Read model. Reading takes a while on a "
                                 "large project."))

    def _load_type_names(self) -> None:
        """ The element type names as the running Archicad shows them (Archicad 27 and later), for the model
        problems. """
        if self.archicad_major and self.archicad_major < 27:
            return
        types = list(TYPE_NAMES)
        try:
            names = run_tapir("GetElementTypeNames", {"elementTypes": types}).get("names", [])
        except ArchicadError:
            return
        for element_type, item in zip(types, names):
            if isinstance(item, dict) and item.get("name"):
                self.type_names[element_type] = str(item["name"])

    def _load_location(self) -> None:
        """ The project location of Archicad's Location settings, shown to look up θe; nothing is queried online. """
        try:
            location = run_tapir("GetGeoLocation").get("projectLocation") or {}
        except ArchicadError:
            location = {}
        latitude, longitude = location.get("latitude"), location.get("longitude")
        if isinstance(latitude, (int, float)) and isinstance(longitude, (int, float)) and (latitude or longitude):
            self.location_text = _("Project location (Archicad's Location settings): {lat}° {ns}, {lon}° {ew}, "
                                   "{alt} m above sea level.", lat=fmt(abs(latitude), 4), ns="N" if latitude >= 0
                                   else "S", lon=fmt(abs(longitude), 4), ew=_("E") if longitude >= 0 else "W",
                                   alt=fmt(location.get("altitude") or 0.0))
        else:
            self.location_text = _("The project has no location (Archicad's Location settings).")
        self.location_label.configure(text=self.location_text + " " + _(
            "θe, θm,e and the groundwater factor are not filled in from it: no source is known that a script may "
            "query (the tables of DIN/TS 12831-1 are copyrighted, the states publish groundwater data differently, "
            "and marketplace scripts do not go online). The ground level comes from the terrain meshes."))

    def _parameter_tip(self, key: str) -> str:
        parameter = PARAMETER_BY_KEY[key]
        value, source, ref = self._parameter(key)
        text = _(PARAMETER_TIPS.get(key, ""))
        default = parameter["default"]
        if default is not None:
            text += "\n\n" + _("Default {value} {unit}: {ref}", value=fmt(default, 2), unit=parameter["unit"],
                                ref=_(parameter["ref"]))
        if key in ("thetaE", "thetaMe") and self.location_text:
            text += "\n\n" + self.location_text
        return text

    def show_guidance(self) -> None:
        """ What the result depends on in the model, and Graphisoft's modelling guidelines for this Archicad. """
        version = self.archicad_major or GUIDE_VERSIONS[-1]
        known = [v for v in GUIDE_VERSIONS if v <= version] or [GUIDE_VERSIONS[0]]
        url = GUIDE_URL.format(version=known[-1])
        message = _(GUIDANCE) + "\n\n" + _(GUIDANCE_PARTS) + "\n\n" + _(
            "Open Graphisoft Germany's 'BIM Modellierungsrichtlinien für Archicad {version}' (a German PDF; no "
            "English edition is known) in your browser?", version=known[-1])
        if self.window.ask_ok_cancel(_("How to model for this calculation"), message):
            webbrowser.open(url)

    def _load_properties(self) -> None:
        try:
            properties = run_tapir("GetAllProperties").get("properties", [])
        except ArchicadError as e:
            print(f"No properties: {e}")
            properties = []
        self.properties, self.readable_properties, self.property_labels = {}, {}, {}
        self.custom_properties = {}
        self.availability = None
        for p in properties:
            if "propertyId" not in p:
                continue
            if p.get("propertyValueType") in ("Real", "Integer", "String") and \
                    p.get("propertyCollectionType", "Single") == "Single":
                # every number or text property can hold a U-value to read, also one that cannot be written to
                label = f"{p.get('propertyGroupName', '')} / {p.get('propertyName', '')}"
                self.readable_properties[label] = {"id": p["propertyId"], "type": p.get("propertyValueType"),
                                                   "group": str(p.get("propertyGroupName") or "")}
                self.property_labels[str((p["propertyId"] or {}).get("guid") or "").lower()] = label
            if p.get("propertyType") != "Custom":
                continue
            group, name = str(p.get("propertyGroupName", "")), str(p.get("propertyName", ""))
            info = {"id": p["propertyId"], "type": p.get("propertyValueType"), "group": group, "name": name,
                    "measure": p.get("propertyMeasureType"), "collection": p.get("propertyCollectionType", "Single"),
                    "availability": [a for a in p.get("availability") or [] if isinstance(a, dict)]}
            self.custom_properties[(group, name)] = info
            # what can take a number of watts or degrees: a single number (not a length, area, volume or angle), an
            # integer or a text, which the user may edit and no expression computes
            if not p.get("propertyIsEditable") or p.get("isExpressionBased") or info["collection"] != "Single":
                continue
            if info["type"] not in ("Real", "Integer", "String") or \
                    (info["type"] == "Real" and info["measure"] not in (None, "Default", "Undefined")):
                continue
            self.properties[f"{group} / {name}"] = info
        readable = [""] + sorted(self.readable_properties, key=str.lower)
        for box in self.u_read_boxes:
            box.configure(values=readable)

    def _target_zones(self) -> list[str]:
        """ The zones Write to model writes to: the calculated rooms, else the heated rooms that would be. """
        if self.model is None:
            return []
        if self.results:
            return [r["guid"] for r in self.results if r["guid"] in self.model.zones]
        picked = set(self.data["scope"].get("guids") or []) if self.scope.get() == "selection" else None
        return [g for g in self.model.zones if self._room_type(g)[0] == "heated" and (picked is None or g in picked)]

    def _zone_ids(self, guids) -> list[dict]:
        return [{"elementId": self.model.zones[g]["elementId"]} for g in guids if self.model and g in self.model.zones]

    def _available_for(self, properties: dict[str, dict], zones: list[str]) -> dict[str, int]:
        """ For each property (a name and its id), for how many of the zones it is available (by their
        classification), read from Archicad with GetPropertyValuesOfElements and includeAvailability. """
        labels = list(properties)
        counts = {label: 0 for label in labels}
        elements = self._zone_ids(zones)
        if not labels or not elements:
            return counts
        ids = [{"propertyId": properties[label]} for label in labels]
        size = max(1, 4000 // len(labels))
        for chunk in batched(elements, size):
            answer = run_tapir("GetPropertyValuesOfElements", {"elements": chunk, "properties": ids,
                                                               "includeAvailability": True})
            for item in answer.get("propertyValuesForElements", []):
                values = item.get("propertyValues", []) if isinstance(item, dict) else []
                for label, value in zip(labels, values):
                    if isinstance(value, dict) and value.get("isAvailable") is True:
                        counts[label] += 1
        return counts

    def _availability_of(self, zones: list[str]) -> dict[str, int]:
        key = tuple(sorted(zones))
        if self.availability is None or self.availability[0] != key:
            with self.window.busy(_("Finding the properties the zones can take...")):
                self.availability = (key, self._available_for(
                    {label: info["id"] for label, info in self.properties.items()}, zones))
        return self.availability[1]

    def _pick_property(self, key: str) -> None:
        """ A window to pick the property a result is written to: the custom properties every zone to write can take
        (their classification makes them available), by group and with a search; or a new one. """
        zones = self._target_zones()
        counts = self._availability_of(zones) if zones else None
        offered = [label for label in self.properties if counts is None or counts.get(label, 0) == len(zones)]
        dialog = tk.Toplevel(self.window.root)
        dialog.title(_("Pick a property"))
        dialog.transient(self.window.root)
        try:
            dialog.attributes("-topmost", bool(self.window.keep_on_top.get()))
        except tk.TclError:
            pass
        dialog.minsize(520, 420)
        frame = ttk.Frame(dialog, padding=10)
        frame.pack(fill="both", expand=True)
        frame.columnconfigure(1, weight=1)
        frame.rowconfigure(2, weight=1)
        if counts is None:
            text = _("Read the model first to see only the properties the zones can take. Every custom number or text "
                     "property is listed now.")
        else:
            text = _("The custom number or text properties all {count} zone(s) to write can take. {hidden} more are "
                     "not available for every one of them (their classification).", count=len(zones),
                     hidden=len(self.properties) - len(offered))
        note = ttk.Label(frame, text=text, style="Muted.TLabel", justify="left")
        note.grid(row=0, column=0, columnspan=2, sticky="w")
        follow_width(note)
        ttk.Label(frame, text=_("Search")).grid(row=1, column=0, sticky="w", pady=6)
        search = tk.StringVar()
        search_entry = ttk.Entry(frame, textvariable=search)
        search_entry.grid(row=1, column=1, sticky="ew", padx=(6, 0), pady=6)
        tree = make_tree(frame, [("kind", _("Type"), 90, "w")], height=14, show_tree=True)
        tree.heading("#0", text=_("Property group / property"), anchor="w")
        tree.column("#0", width=360, stretch=True)
        tree.container.grid(row=2, column=0, columnspan=2, sticky="nsew")
        kinds = {"Real": _("number"), "Integer": _("integer"), "String": _("text")}

        def fill(*_args) -> None:
            words = search.get().lower().split()
            tree.delete(*tree.get_children())
            groups: dict[str, list[str]] = {}
            for label in sorted(offered, key=str.lower):
                if all(w in label.lower() for w in words):
                    groups.setdefault(self.properties[label]["group"], []).append(label)
            for group in sorted(groups, key=str.lower):
                node = tree.insert("", "end", iid="group:" + group, text=group, open=bool(words) or len(groups) == 1)
                for label in groups[group]:
                    tree.insert(node, "end", iid=label, text=self.properties[label]["name"],
                                values=(kinds.get(self.properties[label]["type"], ""),))
            current = self.write_targets[key].get()
            if current and tree.exists(current):
                tree.see(current)
                tree.selection_set(current)

        def choose(label: str | None) -> None:
            if label is not None:
                self.write_targets[key].set(label)
                self.save_data()
            dialog.destroy()

        def use(_event=None) -> None:
            picked = [i for i in tree.selection() if i in self.properties]
            if picked:
                choose(picked[0])

        def create() -> None:
            dialog.destroy()
            self.window.guarded(lambda: self._new_result_property(key))()

        search.trace_add("write", fill)
        tree.bind("<Double-1>", use)
        buttons = ttk.Frame(frame)
        buttons.grid(row=3, column=0, columnspan=2, sticky="e", pady=(8, 0))
        ttk.Button(buttons, text=_("New property..."), command=create).pack(side="left")
        ttk.Button(buttons, text=_("No property"), command=lambda: choose("")).pack(side="left", padx=(6, 0))
        ttk.Button(buttons, text=_("Cancel"), command=lambda: choose(None)).pack(side="left", padx=(6, 0))
        ttk.Button(buttons, text=_("Use"), command=use, default="active").pack(side="left", padx=(6, 0))
        dialog.bind("<Escape>", lambda _e: choose(None))
        fill()
        search_entry.focus_set()

    def _classification_items(self, zones: list[str]) -> tuple[list[dict], int]:
        """ The classification items of the zones in every classification system, and how many zones have none. """
        systems = run_command("GetAllClassificationSystems").get("classificationSystems", [])
        system_ids = [{"classificationSystemId": s["classificationSystemId"]} for s in systems
                      if isinstance(s, dict) and s.get("classificationSystemId")]
        items: dict[str, dict] = {}
        unclassified = 0
        if not system_ids:
            return [], len(zones)
        for chunk in batched(self._zone_ids(zones)):
            answer = run_tapir("GetClassificationsOfElements", {"elements": chunk,
                                                                "classificationSystemIds": system_ids})
            for entry in answer.get("elementClassifications", []):
                found = False
                for classification in (entry.get("classificationIds", []) if isinstance(entry, dict) else []):
                    item = classification.get("classificationItemId") if isinstance(classification, dict) else None
                    if isinstance(item, dict) and item.get("guid"):
                        items[item["guid"]] = item
                        found = True
                if not found:
                    unclassified += 1
        return [{"classificationItemId": item} for item in items.values()], unclassified

    def _create_property(self, group: str, name: str, kind: str, description: str, zones: list[str]) -> dict:
        """ Creates a custom property of the zones, in a property group it creates when the project has none of that
        name, available for the classification items of the zones; gives its id, else raises an ArchicadError. """
        availability, _unclassified = self._classification_items(zones)
        definition = {"propertyDefinition": {"name": name, "description": description, "type": kind,
                                             "isEditable": True, "availability": availability,
                                             "group": {"name": group}}}
        for attempt in range(2):
            answer = run_tapir("CreatePropertyDefinitions", {"propertyDefinitions": [definition]})
            item = (answer.get("propertyIds") or [{}])[0]
            if isinstance(item, dict) and item.get("propertyId"):
                return item["propertyId"]
            if attempt == 0 and "group" in str(item.get("error", "")).lower():
                # no group of that name yet: create it, then the property in it
                run_tapir("CreatePropertyGroups", {"propertyGroups": [{"propertyGroup": {"name": group}}]})
                continue
            raise ArchicadError(_("The property {name} was not created: {error}", name=f"{group} / {name}",
                                  error=(item.get("error") or {}).get("message", item) if isinstance(item, dict)
                                  else item))
        raise ArchicadError(_("The property {name} was not created.", name=f"{group} / {name}"))

    def _new_result_property(self, key: str) -> None:
        """ Creates a number property of the zones for a result, after asking for its group and name. """
        zones = self._target_zones()
        dialog = tk.Toplevel(self.window.root)
        dialog.title(_("New property"))
        dialog.transient(self.window.root)
        try:
            dialog.attributes("-topmost", bool(self.window.keep_on_top.get()))
        except tk.TclError:
            pass
        frame = ttk.Frame(dialog, padding=10)
        frame.pack(fill="both", expand=True)
        frame.columnconfigure(1, weight=1)
        groups = sorted({info["group"] for info in self.custom_properties.values()}, key=str.lower)
        group = tk.StringVar(value=_(RESULT_PROPERTY_GROUP))
        name = tk.StringVar(value=_(RESULT_PROPERTY_NAMES[key]))
        ttk.Label(frame, text=_("Property group")).grid(row=0, column=0, sticky="w", pady=2)
        ttk.Combobox(frame, textvariable=group, values=groups, width=40).grid(row=0, column=1, sticky="ew", padx=(6, 0))
        ttk.Label(frame, text=_("Property name")).grid(row=1, column=0, sticky="w", pady=2)
        ttk.Entry(frame, textvariable=name, width=40).grid(row=1, column=1, sticky="ew", padx=(6, 0))
        note = ttk.Label(frame, style="Muted.TLabel", justify="left", text=_(
            "A number property of the zones, available for the classifications of the {count} zone(s) to write. A "
            "new group is created when the project has none of that name.", count=len(zones)))
        note.grid(row=2, column=0, columnspan=2, sticky="w", pady=(6, 0))
        follow_width(note)

        def create() -> None:
            group_name, property_name = group.get().strip(), name.get().strip()
            if not group_name or not property_name:
                self.window.set_status(_("Enter the group and the name of the new property."), "warning")
                return
            if (group_name, property_name) in self.custom_properties:
                self.window.set_status(_("The project already has the property {name}: pick it instead.",
                                         name=f"{group_name} / {property_name}"), "warning")
                return
            dialog.destroy()
            with self.window.busy(_("Creating the property...")):
                self._create_property(group_name, property_name, "number", _(RESULT_PROPERTY_NAMES[key]), zones)
                self._load_properties()
            label = f"{group_name} / {property_name}"
            if label not in self.properties:
                self.window.set_status(_("The property {name} was created but cannot be read back.", name=label),
                                       "warning")
                return
            self.write_targets[key].set(label)
            self.save_data()
            # read back for which zones Archicad made it available
            available = self._available_for({label: self.properties[label]["id"]}, zones).get(label, 0) if zones else 0
            if zones and available < len(zones):
                self.window.set_status(_("Created {name}; it is available for {available} of {count} zone(s) only: "
                                         "zones without a classification cannot take a custom property. Classify "
                                         "them, or make the property available for them in the Property Manager.",
                                         name=label, available=available, count=len(zones)), "warning")
            else:
                self.window.set_status(_("Created the property {name}.", name=label), "ok")

        buttons = ttk.Frame(frame)
        buttons.grid(row=3, column=0, columnspan=2, sticky="e", pady=(8, 0))
        ttk.Button(buttons, text=_("Cancel"), command=dialog.destroy).pack(side="left")
        ttk.Button(buttons, text=_("Create"), command=self.window.guarded(create), default="active").pack(
            side="left", padx=(6, 0))
        dialog.bind("<Escape>", lambda _e: dialog.destroy())

    # -- U-values read per element --

    def _lookup_u_properties(self) -> None:
        """ The property each part's U-value is read from when you have not picked one, looked up by its name with
        ResolveNames, never guessed: exactly one property of that name (of the part's group, such as
        Pset_WindowCommon, when there are several) is preselected; several of them, or only close matches, are offered
        for you to pick; with none, nothing is read. """
        self.u_lookup = {}
        try:
            results = run_tapir("ResolveNames", {"names": [{"name": name, "kind": "Property"}
                                                           for name in U_PROPERTY_NAMES]}).get("results", [])
        except ArchicadError as e:
            print(f"Cannot look up the U-value properties: {e}")
            return
        found, close = [], []
        for result in results:
            if not isinstance(result, dict):
                continue
            for key, labels in (("found", found), ("closeMatches", close)):
                for match in result.get(key) or []:
                    guid = str(((match or {}).get("propertyId") or {}).get("guid") or "").lower()
                    label = self.property_labels.get(guid)
                    if label and label not in found and label not in labels:
                        labels.append(label)
        close = [label for label in close if label not in found]
        for part in U_PROPERTY_PARTS:
            group_of = {label: self.readable_properties[label]["group"] for label in found}
            own = [label for label in found if U_PROPERTY_GROUPS[part].search(group_of[label])]
            # a property whose group names another part (Pset_DoorCommon) is not this part's
            neutral = [label for label in found if not any(U_PROPERTY_GROUPS[other].search(group_of[label])
                                                           for other in U_PROPERTY_PARTS)]
            candidates = own or neutral
            pick = candidates[0] if len(candidates) == 1 else ""
            self.u_lookup[part] = {"pick": pick, "offer": [] if pick else (candidates or found or close),
                                   "close": not found}

    def _apply_u_properties(self) -> None:
        """ Your pick for each part, else the property the lookup found. """
        for part, var in self.u_read_vars.items():
            saved = self.data["uRead"].get(part)
            if isinstance(saved, str):
                var.set(saved if saved in self.readable_properties else "")
            else:
                var.set((self.u_lookup.get(part) or {}).get("pick", ""))
        self._show_u_note()

    def _u_property_picked(self, part: str) -> None:
        self.data["uRead"][part] = self.u_read_vars[part].get()
        self.save_data()
        if self.model is not None:
            with self.window.busy(_("Reading the U-values of the windows, doors and curtain walls...")):
                self._read_u_values()
            self._collect_constructions()
        self._show_u_note()

    def _u_elements(self, part: str) -> list[str]:
        if self.model is None:
            return []
        if part == "glazing":
            guids = [w["guid"] for w in self.model.walls if w["kind"] == "cw"]
        else:
            guids = [o["guid"] for o in self.model.openings if o["kind"] == part]
        return list(dict.fromkeys(guids))

    def _read_u_values(self) -> None:
        """ The U-value of every window, door and curtain wall from the property picked for its part. """
        self.u_values = {}
        for part, var in self.u_read_vars.items():
            target = self.readable_properties.get(var.get())
            if target is None:
                continue
            values: dict[str, float | None] = {}
            guids = self._u_elements(part)
            for chunk in batched(guids, 200):
                try:
                    answer = run_tapir("GetPropertyValuesOfElements", {
                        "elements": [{"elementId": {"guid": g}} for g in chunk],
                        "properties": [{"propertyId": target["id"]}], "useSIUnits": True}).get(
                        "propertyValuesForElements", [])
                except ArchicadError as e:
                    print(f"Cannot read {var.get()}: {e}")
                    answer = []
                answer = answer + [{}] * (len(chunk) - len(answer))
                for guid, entry in zip(chunk, answer):
                    values[guid] = property_u(entry)
            self.u_values[part] = values

    def _model_u(self, part: str, guid: str | None) -> float | None:
        return (self.u_values.get(part) or {}).get(guid) if guid else None

    def _show_u_note(self) -> None:
        names = " / ".join(U_PROPERTY_NAMES)
        lines = []
        for part in U_PROPERTY_PARTS:
            label = self.u_read_vars[part].get()
            name = _(PARTS[part])
            if label:
                values = self.u_values.get(part)
                if values is not None and values:
                    lines.append(_("{part}: {count} of {total} have a U-value in {property}; the others fall back to "
                                   "your entry for their library part (or for all curtain walls), else the suggestion "
                                   "(U?).", part=name, count=sum(1 for v in values.values() if v is not None),
                                   total=len(values), property=label))
                elif not isinstance(self.data["uRead"].get(part), str):
                    lines.append(_("{part}: {property} found by its name.", part=name, property=label))
                continue
            lookup = self.u_lookup.get(part)
            saved = self.data["uRead"].get(part)
            if isinstance(saved, str) or lookup is None:
                continue
            if lookup["offer"] and lookup["close"]:
                lines.append(_("{part}: no property is named {names}; close: {labels}. Pick one if it holds the "
                               "U-value.", part=name, names=names, labels=", ".join(lookup["offer"][:5])))
            elif lookup["offer"]:
                lines.append(_("{part}: no single property named {names} is clearly for it ({labels}); pick the one "
                               "to read.", part=name, names=names, labels=", ".join(lookup["offer"][:5])))
            else:
                lines.append(_("{part}: this project has no property named {names}; no U-values are read. Pick a "
                               "property if one holds them.", part=name, names=names))
        self.u_read_note.configure(text=" ".join(lines) or _(
            "Pick a number or text property to read each element's U-value from; leave it empty to use one value per "
            "library part (curtain walls: one value)."))

    # -- saved entries --

    def _data_file(self) -> Path | None:
        """ The file of this project's entries: its name and a hash of where it is saved, so projects of the same
        name in other folders get files of their own. None for a project not saved yet: every untitled project
        would share one file, so its entries are kept only while the window is open. """
        if not self.project_location:
            return None
        name = re.sub(r"[^\w\- ]+", "_", self.project_name).strip() or "Project"
        key = hashlib.sha256(self.project_location.encode("utf-8")).hexdigest()[:12]
        return settings_folder() / "RoomHeatLoad" / f"{name} {key}.json"

    def _old_data_file(self) -> Path | None:
        """ Where versions before 1.1.2 kept the entries, by the project name alone: read only while the
        project's own file does not exist yet, so the entries made so far carry over. """
        if not self.project_location:
            return None
        name = re.sub(r"[^\w\- ]+", "_", self.project_name).strip() or "Untitled"
        return settings_folder() / "RoomHeatLoad" / f"{name}.json"

    def _load_data(self) -> None:
        data = {}
        for path in (self._data_file(), self._old_data_file()):
            if path is None or not path.exists():
                continue
            try:
                with open(path, encoding="utf-8") as file:
                    data = json.load(file)
            except (OSError, ValueError):
                data = {}
            break
        if isinstance(data, dict):
            for key in self.data:
                if isinstance(data.get(key), dict):
                    self.data[key] = data[key]
        saved = self.data["parameters"]
        sources = self.data["parameterSources"]
        if not (isinstance(data, dict) and isinstance(data.get("parameterSources"), dict)):
            # Saved by 1.1.1 or older, which kept no sources: a value other than the default was typed.
            for key, value in saved.items():
                number = parse_number(value) if isinstance(value, str) else None
                default = PARAMETER_BY_KEY[key]["default"] if key in PARAMETER_BY_KEY else None
                if isinstance(value, str) and not (number is not None and default is not None
                                                   and abs(number - default) < 1e-9):
                    sources[key] = "entry"
        self.setting_parameters = True
        try:
            for key, var in self.parameter_vars.items():
                value = saved.get(key)
                if sources.get(key) == "entry" and isinstance(value, str):
                    var.set(value)
                else:  # not typed by you: the current default, also after an update changed it
                    sources.pop(key, None)
                    var.set(default_text(PARAMETER_BY_KEY[key]))
        finally:
            self.setting_parameters = False
        method = data.get("method") if isinstance(data, dict) and isinstance(data.get("method"), dict) else {}
        if method.get("dataSet") in DATA_SETS:
            self.data_set.set(_(DATA_SETS[method["dataSet"]]["label"]))
        if method.get("measurement") in MEASUREMENTS:
            self.measurement.set(_(MEASUREMENTS[method["measurement"]]))
        if method.get("ventilation") in VENTILATION:
            self.ventilation.set(_(VENTILATION[method["ventilation"]]))
        if method.get("ground") in GROUND_SOURCES:
            self.ground_source.set(_(GROUND_SOURCES[method["ground"]]))
        if isinstance(method.get("visibleOnly"), bool):
            self.visible_only.set(method["visibleOnly"])
        for name, var in self.write_targets.items():
            target = (data.get("write") or {}).get(name) if isinstance(data, dict) else None
            if isinstance(target, str) and target in self.properties:
                var.set(target)
        if self.data["scope"].get("mode") in ("all", "selection"):
            self.scope.set(self.data["scope"]["mode"])
        if isinstance(self.data["scope"].get("showPickedOnly"), bool):
            self.scope_only.set(self.data["scope"]["showPickedOnly"])
        language = read_global_settings().get("language")
        if language in LANGUAGES:
            self.language.set(_(LANGUAGES[language]))
        for key in self.parameter_vars:
            self._show_parameter_source(key)

    def save_data(self) -> None:
        self.data["parameters"] = {key: var.get() for key, var in self.parameter_vars.items()}
        self.data["method"] = {"dataSet": self._data_set(), "measurement": self._measurement(),
                               "ventilation": self._ventilation(), "ground": self._ground_source(),
                               "visibleOnly": bool(self.visible_only.get())}
        self.data["scope"]["mode"] = self.scope.get()
        self.data["write"] = {name: var.get() for name, var in self.write_targets.items()}
        path = self._data_file()
        if path is not None:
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

    def _ground_source(self) -> str:
        return next((key for key, label in GROUND_SOURCES.items() if _(label) == self.ground_source.get()), "terrain")

    def _ground_level(self, zone: dict) -> tuple[float, str]:
        """ The ground level at a room: the terrain mesh's, or the project input. """
        if self._ground_source() == "terrain" and self.model is not None:
            level = self.model.ground_level(zone)
            if level is not None:
                return level, "model"
        value, source, _ref = self._parameter("groundLevel")
        return value or 0.0, source

    def _parameter(self, key: str) -> tuple[float | None, str, str]:
        """ The value of a project input, where it comes from and its reference. The source is the one recorded
        when the field was edited, never guessed from the value: a typed value equal to the default is your
        entry, and an untouched field keeps the kind of its default. """
        parameter = PARAMETER_BY_KEY[key]
        value = parse_number(self.parameter_vars[key].get())
        if value is None:
            return None, "missing", _(parameter["ref"])
        if parameter["default"] is None or self.data["parameterSources"].get(key) == "entry":
            return value, "entry", ""
        return value, parameter["kind"], _(parameter["ref"])

    def _parameter_edited(self, key: str) -> None:
        """ A project input changed: what you type is your entry from then on, whatever its value. """
        if not self.setting_parameters:
            self.data["parameterSources"][key] = "entry"
        self._show_parameter_source(key)

    def _restore_default(self, key: str) -> None:
        """ A field with a default that you leave empty goes back to the default and its source. """
        parameter = PARAMETER_BY_KEY[key]
        if parameter["default"] is None or self.parameter_vars[key].get().strip():
            return
        self.data["parameterSources"].pop(key, None)
        self.setting_parameters = True
        try:
            self.parameter_vars[key].set(default_text(parameter))
        finally:
            self.setting_parameters = False

    def _show_parameter_source(self, key: str) -> None:
        value, source, ref = self._parameter(key)
        text = _(SOURCES[source]) + (f": {ref}" if ref else "")
        default = PARAMETER_BY_KEY[key]["default"]
        if source == "missing" and default is None:
            text = _("required: ") + ref
        elif source == "entry" and default is not None:
            text += " " + _("(empty the field to go back to {value})", value=fmt(default, 2))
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
        for switch in self.scope_switches:
            switch.state(["!disabled"] if self.scope.get() == "selection" else ["disabled"])
        self.availability = None
        if self.model is not None:
            self._collect_constructions()
            self._show_rooms()

    # -- reading the model --

    def _progress(self, text: str, done: int = 0, total: int = 0) -> None:
        self.window.set_status(text)
        self.window.root.update()
        if show_progress(text, done, total):
            raise Stopped()

    def read_model(self) -> None:
        reader = ModelReader(self._progress, bool(self.visible_only.get()))
        reader.lambda_entries = self._lambda_entries()
        try:
            with self.window.busy(_("Reading the model...")):
                reader.read()
        except Stopped:
            self.window.set_status(_("Stopped."), "warning")
            return
        finally:
            end_progress()
        self.model = reader
        self.result_problems = []
        self.availability = None
        with self.window.busy(_("Reading the room types and temperatures stored in the zones...")):
            self._load_properties()
            try:
                replaced = self._read_room_inputs()
            except ArchicadError as e:
                print(f"The room types and temperatures stored in the zones were not read: {e}")
                self.model_inputs, replaced = {}, 0
            self._lookup_u_properties()
        self._apply_u_properties()
        with self.window.busy(_("Reading the U-values of the windows, doors and curtain walls...")):
            self._read_u_values()
        self._show_u_note()
        self._types_changed(collect=False)
        self._prepare_rooms()
        self._show_stories()
        self._show_categories()
        self._inputs_changed()
        self._show_rooms()
        heated = sum(1 for g in self.model.zones if self._room_type(g)[0] == "heated")
        ignored = len(self.model.ignored)
        to_check = sum(1 for g in self.model.zones if self.statuses.get(g))
        message = _("{zones} zone(s) read, {heated} heated. ", zones=len(self.model.zones), heated=heated)
        if self.model.hidden_zones:
            message += _("{count} zone(s) the current view hides are left out. ", count=self.model.hidden_zones)
        if ignored:
            message += _("{count} zone(s) are not rooms (plot, gross area) and are ignored. ", count=ignored)
        if to_check:
            message += _("{count} room(s) are new or changed: see the Rooms tab. ", count=to_check)
        if self.model_inputs:
            message += _("{count} room(s) have their type and θint stored in the model. ", count=len(self.model_inputs))
        if replaced:
            message += _("{count} of this computer's room entries were replaced by the values stored in the model. ",
                         count=replaced)
        if self.problems:
            message += _("{count} model problem(s): see the Model problems tab. ", count=len(self.problems))
        if self.model.notes:
            message += _("Note: ") + "; ".join(self.model.notes) + ". "
        if self._data_file() is None:
            message += _("The project is not saved yet: your entries are kept only while this window is open.")
        if not self.model.zones:
            self.window.set_status(_("The model has no zones. Every room needs a zone."), "warning")
            return
        self.window.set_status(message, "warning" if to_check or replaced or self.model.notes else "ok")

    def _lambda_entries(self) -> dict[str, float]:
        """ Your thermal conductivities per building material. """
        entries = {}
        for guid, entry in self.data["materials"].items():
            value = parse_number((entry or {}).get("lambda")) if isinstance(entry, dict) else None
            if value is not None and value > 0:
                entries[guid] = value
        return entries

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
                    abs(volume - zone["prismVolume"]) > max(0.1, 0.005 * zone["prismVolume"]) or \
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
        sort_table(tree)

    def _select_zones(self, guids) -> None:
        """ Selects zones in Archicad and says so. """
        ids = [self.model.zones[g]["elementId"] for g in guids if self.model and g in self.model.zones]
        if not ids:
            return
        select_elements([{"elementId": e} for e in ids])
        self.window.set_status(_("Selected {count} zone(s) in Archicad.", count=len(ids)), "ok")

    def _story(self, index: int) -> dict:
        """ What touches the exterior walls and the floors with no room below on a storey: your choice, else the
        ground below the ground level and outside air above it, room by room. """
        saved = self.data["stories"].get(str(index)) or {}
        walls = saved.get("walls") if saved.get("walls") in STORY_WALLS else "auto"
        floor = saved.get("floor") if saved.get("floor") in STORY_FLOOR else "auto"
        return {"walls": walls, "floor": floor}

    def _edit_story(self, event) -> None:
        clicked = self._clicked(self.story_tree, event)
        if not clicked:
            return
        item, column = clicked
        if column not in ("walls", "floor"):
            self.window.guarded(lambda: self._select_zones(
                [g for g, z in self.model.zones.items() if str(z["floor"]) == item]))()
            return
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
        """ What a zone is: your entry for the room, else your entry for its zone category, else a suggestion
        (a zone holding other zones is not a room; else by the words of its name and its category's name). """
        if guid in self.type_cache:
            return self.type_cache[guid]
        result = self._find_room_type(guid)
        self.type_cache[guid] = result
        return result

    def _find_room_type(self, guid: str) -> tuple[str, str]:
        saved = (self.data["rooms"].get(guid) or {}).get("type")
        if saved in ROOM_TYPES:
            return saved, "entry"
        stored = (self.model_inputs.get(guid) or {}).get("type")
        if stored in ROOM_TYPES:
            return stored, "model"
        zone = self.model.zones.get(guid) if self.model else None
        if zone is None:
            return "heated", "suggested"
        category_guid = self._zone_category(guid)
        by_category = (self.data["categories"].get(category_guid) or {}).get("type")
        if by_category in ROOM_TYPES:
            return by_category, "category"
        if zone["container"]:
            return "ignore", "suggested"
        category = (self.model.categories.get(category_guid) or {}).get("name", "")
        for text in (zone["name"], category):
            if OUTSIDE_ROOMS.search(text):
                return "outside", "suggested"
            if UNHEATED_ROOMS.search(text):
                return "unheated", "suggested"
        return "heated", "suggested"

    def _zone_category(self, guid: str) -> str:
        """ The zone category of a zone: the one you gave the room on the Rooms tab, else the model's. """
        zone = self.model.zones.get(guid) if self.model else None
        own = (self.data["rooms"].get(guid) or {}).get("category")
        if isinstance(own, str) and self.model and own in self.model.categories:
            return own
        return zone["category"] if zone else ""

    def _types_changed(self, collect: bool = True) -> None:
        """ After a type changed: the ignored zones are no rooms, so the boundaries are found again. """
        self.type_cache = {}
        if self.model is None:
            return
        self.model.set_ignored({g for g in self.model.zones if self._room_type(g)[0] == "ignore"})
        if collect:
            self._collect_constructions()

    def _category_name(self, zone: dict) -> str:
        category = self.model.categories.get(zone["category"]) if self.model else None
        if not category:
            return ""
        return f"{category['code']} {category['name']}".strip() if category.get("code") else category["name"]

    def _show_categories(self) -> None:
        tree = self.category_tree
        tree.delete(*tree.get_children())
        counts = Counter(self._zone_category(g) for g in self.model.zones)
        for guid in sorted(set(counts) | set(self.model.categories),
                           key=lambda g: self._category_name({"category": g}).lower()):
            saved = self.data["categories"].get(guid) or {}
            kind = saved.get("type")
            text = _(ROOM_TYPES[kind]) if kind in ROOM_TYPES else _("per zone (suggested)")
            theta = parse_number(saved.get("theta"))
            tree.insert("", "end", iid=guid or "-", values=(self._category_name({"category": guid}) or "–",
                                                            counts.get(guid, 0), text,
                                                            fmt(theta, 1) if theta is not None else ""))
        sort_table(tree)

    def _edit_category(self, event) -> None:
        clicked = self._clicked(self.category_tree, event)
        if not clicked:
            return
        guid, column = clicked
        if column not in ("type", "theta") or guid == "-":
            target = "" if guid == "-" else guid
            self.window.guarded(lambda: self._select_zones(
                [g for g in self.model.zones if self._zone_category(g) == target]))()
            return
        if column == "theta":
            suggestion = _("no entry (24 °C bathrooms, else 20 °C)")
            current = parse_number((self.data["categories"].get(guid) or {}).get("theta"))

            def commit_theta(text: str) -> None:
                entry = self.data["categories"].setdefault(guid, {})
                if text == suggestion:
                    entry.pop("theta", None)
                elif parse_number(text) is not None:
                    entry["theta"] = text
                self.save_data()
                self._show_categories()
                self._show_rooms()

            self._edit_cell(self.category_tree, guid, column, fmt(current, 1) if current is not None else suggestion,
                            [suggestion] + [fmt(v, 1) for v in THETA_CHOICES], commit_theta)
            return
        options = {"": _("per zone (suggested)"), **{k: _(v) for k, v in ROOM_TYPES.items()}}
        saved = (self.data["categories"].get(guid) or {}).get("type") or ""

        def commit(text: str) -> None:
            key = next((k for k, label in options.items() if label == text), None)
            if key is None:
                return
            entry = self.data["categories"].setdefault(guid, {})
            if key:
                entry["type"] = key
            else:
                entry.pop("type", None)
            self.save_data()
            self._types_changed()
            self._show_categories()
            self._show_rooms()

        self._edit_cell(self.category_tree, guid, "type", options.get(saved, ""), list(options.values()), commit)

    def _theta_suggestion(self, guid: str) -> tuple[float, str, str]:
        """ The temperature of a heated room without an entry of its own: its room category's, else by its name. """
        category = self._zone_category(guid)
        value = parse_number((self.data["categories"].get(category) or {}).get("theta"))
        if value is not None:
            return value, "category", _("room category {name}", name=self._category_name({"category": category}))
        name = self.model.zones[guid]["name"]
        return (24.0 if WARM_ROOMS.search(name) else 20.0), "suggested", _(ROOM_TEMPERATURE_REF)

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
            if kind in ("outside", "ignore"):
                return None, "model", ""
            stored = (self.model_inputs.get(guid) or {}).get("theta")
            if stored is not None:
                return stored, "model", _("stored in the zone's property {name}",
                                          name=" / ".join(ROOM_INPUT_PROPERTIES["theta"][:2]))
            return self._theta_suggestion(guid)
        if key == "nMin" and self._room_type(guid)[0] == "unheated":
            value, source, ref = self._parameter("nUnheated")
            return value, source, _("project default for unheated rooms")
        value, source, ref = self._parameter("nMin" if key == "nMin" else "fRH")
        return value, source, _("project default")

    def _room_rows(self) -> list[str]:
        zones = self.model.zones
        order = sorted(zones, key=lambda g: (-zones[g]["floor"], zones[g]["number"], zones[g]["name"]))
        shown = self._shown_zones()
        if shown is not None:
            order = [g for g in order if g in shown]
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
            room = kind not in ("outside", "ignore")
            category = self._category_name({"category": self._zone_category(guid)})
            if self._zone_category(guid) != zone["category"]:
                category += " " + _("(model: {name})", name=self._category_name(zone) or "–")
            tree.insert("", "end", iid=guid, tags=("check",) if check else (), values=(
                check, self.model.stories.get(zone["floor"], {}).get("name", zone["floor"]), zone["number"],
                zone["name"], category, type_text, fmt(theta, 1) if room else "",
                _(SOURCES[theta_source]) if room else "", fmt(n_min, 2) if room else "",
                fmt(f_rh, 1) if kind == "heated" else "", fmt(zone["area"], 2), fmt(zone["volume"], 2),
                "; ".join(zone["notes"])))
        sort_table(tree)

    def _edit_room(self, event) -> None:
        clicked = self._clicked(self.room_tree, event)
        if not clicked:
            return
        guid, column = clicked
        kind = self._room_type(guid)[0]
        editable = {"category", "type"} | ({"nMin"} if kind in ("heated", "unheated") else set()) | \
            ({"theta", "fRH"} if kind == "heated" else set())
        if column not in editable:
            self.window.guarded(lambda: self._select_zones([guid]))()
            return
        room = self.data["rooms"].setdefault(guid, {})
        if column == "category":
            zone = self.model.zones[guid]
            model_text = _("as in the model: {name}", name=self._category_name(zone) or "–")
            names = {g: self._category_name({"category": g}) for g in self.model.categories}
            options = [model_text] + sorted(names.values(), key=str.lower)

            def commit_category(text: str) -> None:
                if text == model_text:
                    chosen = zone["category"]
                else:
                    chosen = next((g for g, name in names.items() if name == text), None)
                    if chosen is None:
                        return
                if chosen == self._zone_category(guid):
                    return
                if chosen == zone["category"]:
                    room.pop("category", None)
                else:
                    room["category"] = chosen
                # the new category's type and temperature become the room's suggestion, also over what the model
                # keeps for it (until Write to model stores the room's values again)
                room.pop("type", None)
                room.pop("theta", None)
                self.model_inputs.pop(guid, None)
                self.save_data()
                self._types_changed()
                self._show_categories()
                self._show_rooms()

            current = names.get(room["category"], "") if "category" in room else model_text
            self._edit_cell(self.room_tree, guid, column, current, options, commit_category)
            return
        if column == "theta":
            stored = (self.model_inputs.get(guid) or {}).get("theta")
            if stored is not None:
                suggestion = _("from the model: {value} °C", value=fmt(stored, 1))
            else:
                suggestion = _("suggestion: {value} °C", value=fmt(self._theta_suggestion(guid)[0], 1))
            entry = parse_number(room.get("theta"))

            def commit_theta(text: str) -> None:
                if text == suggestion:
                    room.pop("theta", None)
                elif parse_number(text) is not None:
                    room["theta"] = text
                self.save_data()
                self._show_rooms()

            self._edit_cell(self.room_tree, guid, column, fmt(entry, 1) if entry is not None else suggestion,
                            [suggestion] + [fmt(v, 1) for v in THETA_CHOICES], commit_theta)
            return
        if column == "type":
            current = _(ROOM_TYPES[kind])

            def commit_type(text: str) -> None:
                key = next((k for k, label in ROOM_TYPES.items() if _(label) == text), None)
                if key:
                    room["type"] = key
                    self.save_data()
                    self._types_changed()
                    self._show_rooms()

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

    def _is_room(self, guid: str | None) -> bool:
        """ Whether a neighbour is a room with a temperature (heated or unheated), not outside or ignored. """
        return bool(guid) and guid in self.model.zones and self._room_type(guid)[0] in ("heated", "unheated")

    def _boundaries(self, guid: str) -> list[dict]:
        """ The boundaries of a zone with what is behind each, for the current story settings and measurement. """
        model = self.model
        zone = model.bounds(guid)
        story = self._story(zone["floor"])
        external = self._measurement() == "external"
        ground, _source = self._ground_level(zone)
        depth = max(0.0, ground - zone["bottom"])
        result = []

        def behind(neighbour_guid: str | None, outside_use: str) -> tuple[str, str | None]:
            return ("inside", neighbour_guid) if self._is_room(neighbour_guid) else (outside_use, None)

        floor_use = story["floor"] if story["floor"] != "auto" else \
            ("ground" if zone["bottom"] <= ground + 0.5 else "outside")
        below = [(g, a) for g, a in zone["below"] if self._is_room(g)]
        above = [(g, a) for g, a in zone["above"] if self._is_room(g)]
        rest_below = max(0.0, zone["area"] - sum(a for _g, a in below))
        rest_above = max(0.0, zone["area"] - sum(a for _g, a in above))
        # a slab under (over) a part with no room there: a space without a zone, not the ground or outside air
        same_below = min(zone["restBelowCovered"], rest_below) if floor_use == "outside" else 0.0
        same_above = min(zone["restAboveCovered"], rest_above)
        exposed_below = rest_below - same_below
        height = zone["height"]
        wall_bottom = zone["bottom"]
        if external:
            height = zone["heightExt"]
            # external dimensions start at the underside of a floor on the ground or over outside air
            if exposed_below > 0.5 * zone["area"] and zone["floorThickness"] > 0:
                height += zone["floorThickness"]
                wall_bottom -= zone["floorThickness"]
        # the walls are measured from their own bottom: the band of the floor slab below the terrain is in the ground
        wall_depth = max(0.0, ground - wall_bottom)
        if story["walls"] == "auto":
            # the part of the wall between its bottom and the ground level touches the ground
            ground_height = min(wall_depth, height)
        else:
            ground_height = height if story["walls"] == "ground" else 0.0
        for piece in zone["pieces"]:
            part = "glazing" if piece["kind"] == "cw" else "wall"
            length = piece["lengthExt"] if external else piece["length"]
            common = {"part": part, "base": piece["base"], "element": piece["element"],
                      "elements": piece["elements"], "depth": wall_depth}
            if part == "glazing":
                common["uModel"] = self._model_u(part, piece["element"])
            if self._is_room(piece["neighbour"]):
                result.append({**common, "use": "inside", "neighbour": piece["neighbour"], "area": length * height})
                continue
            if ground_height > EPSILON and part == "wall":
                result.append({**common, "use": "ground", "neighbour": None, "area": length * ground_height})
            result.append({**common, "use": "outside", "neighbour": None,
                           "area": length * (height - (ground_height if part == "wall" else 0.0))})
        for opening in zone["openings"]:
            use, neighbour = behind(opening["neighbour"], "outside")
            walls = [b for b in result if b["part"] == "wall" and opening["wall"] in b["elements"]]
            match = next((b for b in walls if b["neighbour"] == neighbour and b["use"] == use), None) or \
                next((b for b in walls if b["use"] != "ground"), None) or next(iter(walls), None)
            if match is not None:
                match["area"] = max(0.0, match["area"] - opening["area"])
            result.append({"part": opening["kind"], "use": use, "neighbour": neighbour, "area": opening["area"],
                           "base": "lib:" + opening["libPart"], "element": opening["guid"], "elements": (),
                           "depth": 0.0, "uModel": self._model_u(opening["kind"], opening["guid"])})
        scale = zone["areaExt"] / zone["area"] if external and zone["area"] > EPSILON else 1.0
        floor_stack = zone["floorStack"]
        floor_base = model.stack_base([s["guid"] for s in floor_stack]) if floor_stack else "unknown"
        floor = {"part": "floor", "base": floor_base, "element": floor_stack[0]["guid"] if floor_stack else None,
                 "elements": (), "floorBase": floor_base}
        for other, area in below:
            result.append({**floor, "use": "inside", "neighbour": other, "area": area, "depth": 0.0})
        if same_below > MIN_AREA:
            result.append({**floor, "use": "inside", "neighbour": None, "same": True, "area": same_below, "depth": 0.0,
                           "note": _("{area} m² of the floor have no zone below but a slab: taken as a space at the "
                                     "room's temperature; give it a zone if it is not", area=fmt(same_below, 1))})
        if exposed_below > MIN_AREA:
            result.append({**floor, "use": floor_use, "neighbour": None, "area": exposed_below * scale,
                           "depth": depth})
        ceiling_stack = zone["ceilingStack"]
        roof = zone["roof"] if not ceiling_stack else None
        if ceiling_stack:
            ceiling_base, ceiling_element = model.stack_base([s["guid"] for s in ceiling_stack]), ceiling_stack[0]
        else:
            ceiling_base = model.element_base.get(roof["guid"], "unknown") if roof else "unknown"
            ceiling_element = roof
        ceiling = {"part": "ceiling", "base": ceiling_base, "elements": (), "depth": 0.0,
                   "element": ceiling_element["guid"] if ceiling_element else None}
        for other, area in above:
            result.append({**ceiling, "use": "inside", "neighbour": other, "area": area})
        if same_above > MIN_AREA:
            result.append({**ceiling, "use": "inside", "neighbour": None, "same": True, "area": same_above,
                           "note": _("{area} m² of the ceiling have no zone above but a slab: taken as a space at the "
                                     "room's temperature; give it a zone if it is not", area=fmt(same_above, 1))})
        exposed_above = rest_above - same_above
        if exposed_above > MIN_AREA:
            slope = roof["slope"] if roof else 1.0
            result.append({**ceiling, "use": "outside", "neighbour": None, "area": exposed_above * scale * slope})
        for b in result:
            b["key"] = f"{b['part']}|{b['use']}|{b['base']}"
            # an element with its own U-value from a property is a construction of its own: (library part, U)
            if b.get("uModel") is not None:
                b["key"] += f"|U={b['uModel']:g}"
        return [b for b in result if b["area"] > EPSILON]

    def _needed_zones(self) -> list[str]:
        """ The rooms to find the boundaries of: the rooms calculated, and the unheated rooms whose temperature
        their heat balance gives, with the unheated rooms next to those. """
        zones = self.model.zones
        rooms = [g for g in zones if self._is_room(g)]
        if self.scope.get() != "selection":
            return rooms
        picked = [g for g in self.data["scope"].get("guids") or [] if self._is_room(g)]
        needed, queue = set(picked), list(picked)
        while queue:
            for b in self._boundaries(queue.pop()):
                other = b.get("neighbour")
                if other and other not in needed and self._room_type(other)[0] == "unheated":
                    needed.add(other)
                    queue.append(other)
        return [g for g in rooms if g in needed]

    def _shown_zones(self) -> set[str] | None:
        """ The zones the Rooms, Constructions and Model problems tabs show: with picked zones and the switch on, the
        picked zones, the rooms the calculation needs and every room next to, above or below them; None for the
        whole model. """
        if self.model is None or self.scope.get() != "selection" or not self.scope_only.get():
            return None
        picked = [g for g in self.data["scope"].get("guids") or [] if g in self.model.zones]
        if not picked:
            return None
        shown = set(picked) | set(self._needed_zones())
        for guid in list(shown):
            if self._is_room(guid):
                shown.update(b["neighbour"] for b in self._boundaries(guid) if b.get("neighbour"))
        return shown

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
        """ The constructions of the rooms calculated (for the calculation and the export), and of the rooms the tabs
        show: the same, or every room of the model when the tabs show the whole model. """
        self.construction_rows = self._constructions_of(self._needed_zones())
        if self.scope.get() == "selection" and self._shown_zones() is None:
            self.shown_construction_rows = self._constructions_of([g for g in self.model.zones if self._is_room(g)])
        else:
            self.shown_construction_rows = self.construction_rows
        self._show_constructions()
        self._find_problems()

    def _constructions_of(self, needed: list[str]) -> dict[str, dict]:
        rows: dict[str, dict] = {}
        last = time.monotonic()
        for number, guid in enumerate(needed, start=1):
            if time.monotonic() - last > 0.5:
                self.window.set_status(_("Finding the boundaries of the rooms... {done} / {total}", done=number,
                                         total=len(needed)))
                self.window.root.update_idletasks()
                last = time.monotonic()
            for b in self._boundaries(guid):
                row = rows.setdefault(b["key"], {"key": b["key"], "part": b["part"], "use": b["use"],
                                                 "base": b["base"], "uModel": b.get("uModel"),
                                                 "area": 0.0, "elements": set(), "zones": set()})
                row["area"] += b["area"]
                row["elements"].update(g for g in (b.get("element"), *b.get("elements", ())) if g)
                row["zones"].add(guid)
        return rows

    def _construction_u(self, b: dict) -> tuple[float | None, str, str]:
        """ The U-value of a construction (not of the ground, which is worked out per room): your entry, else the
        element's property, else the one derived from its building materials, else the suggestion. A window, door or
        curtain wall without a value in its property has the key of its library part (or of every curtain wall), so it
        falls back to your entry for that. """
        part, use, base = b["part"], b["use"], b["base"]
        entry = parse_number((self.data["constructions"].get(b["key"]) or {}).get("u"))
        if entry is not None:
            return entry, "entry", ""
        if b.get("uModel") is not None:
            return b["uModel"], "model", _("property {name}", name=self.u_read_vars[part].get())
        info = self.model.bases.get(base) if self.model else None
        if info and info["r"] is not None and part in ("wall", "floor", "ceiling") and use != "ground":
            u = u_value(info["r"], part, use)
            if info.get("lambdaSource") == "entry":
                return u, "entry", _("R from the building materials, with your λ for some layers")
            return u, "model", _("R from the building materials, Rsi/Rse of EN ISO 6946")
        suggestion = SUGGESTED_U.get((part, use))
        if suggestion:
            return suggestion[0], "suggested", _(suggestion[1])
        return None, "missing", ""

    def _show_constructions(self) -> None:
        tree = self.construction_tree
        opened = {item for item in tree.get_children() if tree.item(item, "open")}
        tree.delete(*tree.get_children())
        self.layer_rows = {}
        saved = self.data["constructions"]
        order = sorted(self.shown_construction_rows.values(), key=lambda r: (list(PARTS).index(r["part"]),
                                                                       list(USES).index(r["use"]),
                                                                       self._base_name(r["base"]),
                                                                       r.get("uModel") or 0.0))
        for row in order:
            info = self.model.bases.get(row["base"]) or {}
            r = info.get("r")
            entry = (saved.get(row["key"]) or {}).get("u") or ""
            if row["use"] == "ground" and not entry:
                derived = _("per room (EN ISO 13370)") if r is not None else ""
                used, source, ref = (None, "derived", "") if r is not None else self._construction_u(row)
            else:
                derived = fmt(u_value(r, row["part"], row["use"]), 3) if r is not None and \
                    row["part"] in ("wall", "floor", "ceiling") and row["use"] != "ground" else ""
                used, source, ref = self._construction_u(row)
            notes = [info.get("note", "")]
            if row.get("uModel") is not None:
                derived = fmt(row["uModel"], 3)
                notes.append(_("property {name}", name=self.u_read_vars[row["part"]].get()))
            elif row["part"] in self.u_values:
                notes.append(_("no value in {name}", name=self.u_read_vars[row["part"]].get()))
            check = _("new") if row["key"] not in saved else ""
            if source in ("suggested", "missing"):
                check = check or _("U?")
            notes.append(ref if source == "suggested" else "")
            note = "; ".join(n for n in notes if n)
            thickness = info.get("thickness")
            tree.insert("", "end", iid=row["key"], tags=("check",) if check else (),
                        open=row["key"] in opened, values=(
                            check, _(PARTS[row["part"]]), _(USES[row["use"]]), self._base_name(row["base"]),
                            fmt(thickness * 1000) if thickness else "", "", fmt(r, 3) if r is not None else "",
                            derived, entry, fmt(used, 3) if used is not None else
                            (derived if row["use"] == "ground" else ""), _(SOURCES[source]), fmt(row["area"], 1),
                            note))
            for index, layer in enumerate(self.model.layers_of(row["base"])):
                iid = f"{row['key']}#{index}"
                self.layer_rows[iid] = layer["material"]
                layer_source = layer.get("lambdaSource", "missing")
                tree.insert(row["key"], "end", iid=iid, tags=("layer",) if layer.get("lam") else ("layer", "check"),
                            values=("", "", "", layer["name"], fmt(layer["thickness"] * 1000),
                                    fmt(layer.get("lam"), 3) if layer.get("lam") else "",
                                    fmt(layer["r"], 3) if layer.get("r") is not None else "", "", "", "",
                                    "λ: " + _(SOURCES[layer_source]), "", layer.get("lambdaRef", "")))
        sort_table(tree)

    def _edit_construction(self, event):
        clicked = self._clicked(self.construction_tree, event)
        if not clicked:
            return None
        key, column = clicked
        if key in self.layer_rows:
            if column == "lambda" and self.layer_rows[key]:
                self._edit_lambda(key, self.layer_rows[key])
            else:
                parent = self.construction_tree.parent(key)
                self.window.guarded(lambda: self._select_construction(parent))()
            return "break"
        if column != "entry":
            self.window.guarded(lambda: self._select_construction(key))()
            return "break"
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
            self._find_problems()

        self._edit_cell(self.construction_tree, key, column, current, None, commit)
        return "break"

    def _edit_lambda(self, item: str, material: str) -> None:
        """ Your thermal conductivity of a building material: it applies to every layer of it. Where the project has
        building materials with a similar name, a menu offers their λ to pick from (best first), besides typing a
        value; none is taken without you picking it. """
        current = (self.data["materials"].get(material) or {}).get("lambda") or ""

        def commit(text: str) -> None:
            text = text.strip()
            value = parse_number(text)
            if text and (value is None or value <= 0):
                self.window.set_status(_("A thermal conductivity must be a positive number, or nothing."), "warning")
                return
            entry = self.data["materials"].setdefault(material, {})
            if text:
                entry["lambda"] = text
                entry["name"] = (self.model.materials.get(material) or {}).get("name", "")
            else:
                entry.pop("lambda", None)
            self.save_data()
            self.model.lambda_entries = self._lambda_entries()
            self.model.recompute()
            self._show_constructions()
            self._find_problems()

        candidates = self.model.lambda_candidates.get(material) or []
        if not candidates:
            self._edit_cell(self.construction_tree, item, "lambda", current, None, commit)
            return
        picks = {_("λ of {name}: {value}", name=name, value=fmt(value, 3)): str(value) for name, value in candidates}
        enter, no_entry = _("Enter a value..."), _("No entry")

        def pick(choice: str) -> None:
            if choice == enter:
                self._edit_cell(self.construction_tree, item, "lambda", current, None, commit)
            elif choice == no_entry:
                commit("")
            elif choice in picks:
                commit(picks[choice])

        self._edit_cell(self.construction_tree, item, "lambda", "", list(picks) + [enter, no_entry], pick)

    def _select_construction(self, key: str) -> None:
        """ Selects the elements of a construction in Archicad (the walls, slabs, roofs, windows or doors). """
        row = self.shown_construction_rows.get(key)
        if not row or not row["elements"]:
            self.window.set_status(_("No element of the model belongs to this construction."), "warning")
            return
        select_elements(element_ids(row["elements"]))
        self.window.set_status(_("Selected {count} element(s) in Archicad.", count=len(row["elements"])), "ok")

    # -- model problems --

    def _room_problem(self, guid: str, reason: str) -> dict:
        zone = self.model.zones[guid]
        return {"what": self.type_names["Zone"], "story": self.model.stories.get(zone["floor"], {}).get("name", ""),
                "item": f"{zone['number']} {zone['name']}".strip(), "reason": reason, "elements": [guid]}

    def _find_problems(self) -> None:
        """ Everything that looks wrong in the model or cannot be calculated, each with the elements to fix: the
        notes of the rooms, rooms with no wall found, terrain above a room, constructions without a thermal
        conductivity or U-value, and (after Calculate) implausible heat loads. """
        if self.model is None:
            return
        problems = []
        zones = self.model.zones
        shown = self._shown_zones()
        rooms = [g for g in self.model.analysed if g in zones and self._is_room(g) and (shown is None or g in shown)]
        for g in sorted(rooms, key=lambda g: (-zones[g]["floor"], zones[g]["number"], zones[g]["name"])):
            zone = zones[g]
            for note in zone["notes"]:
                problems.append(self._room_problem(g, note))
            if zone["pieces"] and all(p["kind"] == "unknown" for p in zone["pieces"]):
                problems.append(self._room_problem(g, _("no wall found along the zone outline: do the walls reach "
                                                         "the zone, and does the view show them?")))
            ground, source = self._ground_level(zone)
            if source == "model" and zone["roof"] is not None and ground > zone["top"] + 0.1:
                problems.append(self._room_problem(g, _(
                    "the terrain ({ground} m) lies above the roof of the room ({top} m): check the terrain mesh, or "
                    "whether the room's storey is right", ground=fmt(ground, 2), top=fmt(zone["top"], 2))))
            if zone["height"] < 1.5 and self._room_type(g)[0] == "heated":
                problems.append(self._room_problem(g, _("the zone is only {height} m high: check its height",
                                                         height=fmt(zone["height"], 2))))
        for key, row in sorted(self.shown_construction_rows.items(), key=lambda item: self._base_name(item[1]["base"])):
            info = self.model.bases.get(row["base"]) or {}
            used, source, _ref = self._construction_u(row)
            reasons = []
            if info.get("note"):
                reasons.append(info["note"])
            if source == "missing":
                reasons.append(_("no U-value: it is left out of the calculation"))
            elif source == "suggested" and info.get("r") is None and row["part"] in ("wall", "floor", "ceiling"):
                reasons.append(_("the suggested U-value {u} is used", u=fmt(used, 2)))
            if row["base"] == "unknown" and row["part"] in ("wall", "floor", "ceiling"):
                reasons.append(_("no element found: the zone has no wall, slab or roof here"))
            if not reasons:
                continue
            elements = sorted(row["elements"]) or sorted(row["zones"])
            element_type = {"wall": "Wall", "window": "Window", "door": "Door", "glazing": "CurtainWall",
                            "floor": "Slab"}.get(row["part"])
            what = (self.type_names[element_type] if element_type else _(PARTS[row["part"]])) if row["elements"] \
                else self.type_names["Zone"]
            problems.append({"what": what, "story": "", "item": f"{self._base_name(row['base'])} "
                                                                 f"({_(USES[row['use']])})",
                             "reason": "; ".join(reasons), "elements": elements})
        self.problems = problems
        self._show_problems()

    def _show_problems(self) -> None:
        tree = self.problem_tree
        tree.delete(*tree.get_children())
        rows = self.problems + self.result_problems
        for index, problem in enumerate(rows):
            tree.insert("", "end", iid=str(index), values=(problem["what"], problem["story"], problem["item"],
                                                           problem["reason"]))
        sort_table(tree)
        notes = list(self.model.notes) if self.model else []
        if self.model and self.model.hidden_zones:
            notes.append(_("{count} zone(s) the current view hides are left out", count=self.model.hidden_zones))
        text = _("{count} problem(s). Double-click one to select its elements in Archicad, fix them in the model and "
                 "press Read model again.", count=len(rows)) if rows else _("No problems found.")
        if self._shown_zones() is not None:
            text += " " + _("Only the picked rooms and their neighbours are shown.")
        if notes:
            text += " " + _("Note: ") + "; ".join(notes) + "."
        self.problem_note.configure(text=text)

    def _select_problem(self) -> None:
        rows = self.problems + self.result_problems
        guids = [g for item in self.problem_tree.selection() if item.isdigit() and int(item) < len(rows)
                 for g in rows[int(item)]["elements"]]
        if guids:
            select_elements(element_ids(guids))
            self.window.set_status(_("Selected {count} element(s) in Archicad.", count=len(set(guids))), "ok")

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
                return self._construction_u(b)
            lam = p["lambdaGround"]
            zone = self.model.zones[guid]
            building = b_dash.get(guid) or {}
            w = building.get("w") or self._external_wall_thickness(self._boundaries(guid)) or DEFAULT_WALL_THICKNESS
            floor_base = self.model.stack_base([s["guid"] for s in zone["floorStack"]]) if zone["floorStack"] else ""
            floor_info = self.model.bases.get(floor_base)
            r_floor = floor_info["r"] if floor_info and floor_info["r"] is not None else 1.0 / 0.35 - 0.21
            d_t = w + lam * (RSI["floor"] + r_floor + RSE)
            bd = building.get("b")
            if not bd:
                # no building outline found: the room's own outline, else a square of its area (A / (0.5 · 4√A))
                outline = zone.get("outerPolygon") if self._measurement() == "external" else None
                bd = characteristic_dimension(outline if outline is not None else zone["polygon"]) or \
                    0.5 * math.sqrt(max(zone["area"], 1.0))
            if b["part"] == "floor":
                return ground_floor_u(bd, d_t, b["depth"], lam), "derived", \
                    _("EN ISO 13370, B' = {b} m, w = {w} m, z = {z} m", b=fmt(bd, 2), w=fmt(w, 2),
                      z=fmt(b["depth"], 2))
            d_w = lam * (RSI["wall"] + r + RSE)
            return ground_wall_u(b["depth"], d_w, d_t, lam), "derived", \
                _("EN ISO 13370 basement wall, z = {z} m", z=fmt(b["depth"], 2))
        return self._construction_u(b)

    def _external_wall_thickness(self, lines: list[dict]) -> float | None:
        """ The mean thickness of the walls of a room that face outside air or the ground (w of EN ISO 13370),
        each with the linings lying against it and weighted by its area; None when it has none. """
        thickness = self.model.wall_thickness
        total = weight = 0.0
        for b in lines:
            if b["part"] != "wall" or b["use"] not in ("outside", "ground"):
                continue
            width = sum(thickness.get(e, 0.0) for e in b["elements"])
            if width > EPSILON and b["area"] > EPSILON:
                total += width * b["area"]
                weight += b["area"]
        return total / weight if weight > EPSILON else None

    def _characteristic_dimensions(self, boundaries: dict[str, list[dict]]) -> dict[str, dict]:
        """ B' and w of every room with a floor on the ground, of the building it belongs to: the rooms of the same
        kind (heated, or unheated) at the same level whose outlines (closed over the walls between them) touch its
        own, not every zone of the storey. An unheated garage or cellar beside the heated rooms is not part of the
        heated building's floor: the wall to it is part of its exposed perimeter. """
        result = {}
        external = self._measurement() == "external"
        zones = self.model.zones
        on_ground = [g for g, lines in boundaries.items() if any(b["part"] == "floor" and b["use"] == "ground"
                                                                  for b in lines)]
        groups: dict[tuple, list[str]] = {}
        for g in on_ground:
            kind = self._room_type(g)[0]
            groups.setdefault((kind, zones[g]["floor"], round(zones[g]["bottom"] * 2) / 2), []).append(g)
        for (kind, floor, _level), guids in groups.items():
            level = min(zones[g]["bottom"] for g in guids)
            members = [z for z in zones.values() if z["floor"] == floor and self._is_room(z["guid"])
                       and self._room_type(z["guid"])[0] == kind and abs(z["bottom"] - level) <= 0.6]
            outlines = [(z.get("outerPolygon") if external and z.get("outerPolygon") is not None else z["polygon"])
                        for z in members]
            if not outlines:
                continue
            # closing the gaps of the walls between the rooms gives the outline of the building's floor
            footprint = unary_union([o.buffer(0.35, join_style="mitre") for o in outlines]).buffer(
                -0.35, join_style="mitre")
            parts = polygons_of(footprint)
            part_of = {}
            for g in guids:
                point = zones[g]["polygon"].representative_point()
                part_of[g] = next((i for i, p in enumerate(parts) if p.covers(point)), None)
                if part_of[g] is None and parts:
                    part_of[g] = min(range(len(parts)), key=lambda i: parts[i].distance(point))
            # w: the external walls of the building's rooms on the ground, not the partitions
            walls = {}
            for g in guids:
                lines = [b for b in boundaries[g] if b["part"] == "wall" and b["use"] in ("outside", "ground")]
                walls.setdefault(part_of[g], []).extend(lines)
            for g in guids:
                index = part_of[g]
                value = characteristic_dimension(parts[index]) if index is not None else None
                result[g] = {"b": value, "w": self._external_wall_thickness(walls.get(index, []))}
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
        elif b.get("same"):
            # a space without a zone: at the room's own temperature, so nothing flows through it
            line["neighbourHeated"] = self._room_type(guid)[0] == "heated"
            line.update(h=b["area"] * u, thetaBehind=temperature(guid))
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
        needed = self._needed_zones()
        self.window.set_status(_("Reading the zone volumes..."))
        self.window.root.update_idletasks()
        self.model.read_volumes(needed)
        boundaries = {g: self._boundaries(g) for g in needed}
        b_dash = self._characteristic_dimensions(boundaries)
        n_inf = p["n50"] * p["infiltration"]

        heated_temperatures = {}
        for g in zones:
            if types[g] == "heated":
                heated_temperatures[g] = self._room_value(g, "theta")[0]
        fixed = {g: parse_number((self.data["rooms"].get(g) or {}).get("theta")) for g in needed
                 if types[g] == "unheated"}
        in_scope = [heated_temperatures[g] for g in needed if g in heated_temperatures]
        mean_heated = sum(in_scope) / len(in_scope) if in_scope else 20.0
        estimates = {g: (fixed[g] if fixed[g] is not None else (mean_heated + p["thetaE"]) / 2.0)
                     for g in fixed}

        def temperature(g: str | None) -> float:
            if g is None:
                return p["thetaE"]
            if types.get(g) == "heated":
                return heated_temperatures[g]
            if types.get(g) == "unheated":
                return estimates.get(g, (mean_heated + p["thetaE"]) / 2.0)
            return p["thetaE"]

        # the temperatures of the unheated rooms: the balance of their heat flows, repeated until it settles
        for _round in range(50):
            change = 0.0
            for g in estimates:
                if fixed[g] is not None:
                    continue
                # an unheated room's own air change with outside, not the heated rooms' minimum or infiltration
                n_u = self._room_value(g, "nMin")[0] or 0.0
                total_h = RHO_CP * n_u * zones[g]["volume"]
                total = total_h * p["thetaE"]
                for b in boundaries[g]:
                    if b.get("same"):
                        continue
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

        scope = set(boundaries)
        if self.scope.get() == "selection":
            scope = set(self.data["scope"].get("guids") or []) & scope
        heated_rooms = [g for g in scope if types[g] == "heated"]
        buildings = self._buildings(heated_rooms)
        envelopes = {g: envelope_area(boundaries[g]) for g in heated_rooms}
        infiltration = share_infiltration({g: (zones[g]["volume"], envelopes[g], buildings[g])
                                           for g in heated_rooms}, n_inf)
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
                   "volumeSource": zone["volumeSource"], "notes": list(zone["notes"]),
                   **{c: 0.0 for c in CATEGORIES}}
            row["groundLevel"], row["groundSource"] = self._ground_level(zone)
            if zone["volumeSource"] == "model":
                row["notes"].append(_("V is Archicad's zone volume, cut by roofs and solid operations"))
            for b in boundaries[g]:
                if b.get("note"):
                    row["notes"].append(b["note"])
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
            row["aEnv"], row["qInf"] = envelopes[g], infiltration[g]
            row["phiV"] = ventilation_loss(zone["volume"], n_min, infiltration[g], theta, p["thetaE"], p["mechanical"],
                                           p["eta"])
            row["phiRH"] = zone["area"] * f_rh
            row["phiHL"] = row["phiT"] + row["phiV"] + row["phiRH"]
            row["specific"] = row["phiHL"] / zone["area"] if zone["area"] > EPSILON else None
            row["nMin"], row["fRH"] = n_min, f_rh
            self.results.append(row)

        # what was calculated is acknowledged: the rooms and constructions are no longer new or changed; with only
        # the picked zones calculated, the other rooms keep their marks
        acknowledged = set(needed) if self.scope.get() == "selection" else set(zones)
        for g, zone in zones.items():
            if g not in acknowledged:
                continue
            self.data["rooms"].setdefault(g, {})["snapshot"] = {"area": round(zone["area"], 3),
                                                                "volume": round(zone["prismVolume"], 3),
                                                                "name": zone["name"]}
        for key in self.construction_rows:
            self.data["constructions"].setdefault(key, {})
        self.statuses = {g: s for g, s in self.statuses.items() if g not in acknowledged}
        self.save_data()
        low, high = PLAUSIBLE_SPECIFIC
        self.result_problems = [
            self._room_problem(row["guid"], _("implausible design heat load of {value} W/m² (usual: {low} to {high}): "
                                              "check its boundaries (Boundaries sheet of the export) and inputs",
                                              value=fmt(row["specific"]), low=fmt(low), high=fmt(high)))
            for row in self.results if row["specific"] is not None and not low <= row["specific"] <= high]
        self._find_problems()
        self.conformity = self._conformity(p)
        self.parameters_used = p
        self._show_results()
        warning = bool(missing_u) or not self.results
        text = _("{count} heated room(s), {total} W in all.", count=len(self.results),
                 total=fmt(sum(r["phiHL"] for r in self.results)))
        calculated = [zones[r["guid"]] for r in self.results]
        by_curtain_walls = sum(1 for z in calculated if any(piece["kind"] == "cw" for piece in z["pieces"]))
        under_shells = sum(1 for z in calculated if z["roof"] and z["roof"]["kind"] == "shell")
        if by_curtain_walls or under_shells:
            text += " " + _("Curtain walls bound {walls} of them, a shell is the roof of {shells}.",
                            walls=by_curtain_walls, shells=under_shells)
        if missing_u:
            text += " " + _("{count} construction(s) have no U-value and are left out: see the Constructions tab.",
                            count=len(missing_u))
        problems = len(self.problems) + len(self.result_problems)
        if problems:
            text += " " + _("{count} model problem(s): see the Model problems tab. ", count=problems)
        self.window.set_status(text, "warning" if warning or problems else "ok")

    def _buildings(self, guids: list[str]) -> dict[str, int]:
        """ The building each room belongs to: the pieces the rooms' outlines form in plan, over every storey,
        closed over the walls between them. """
        zones = self.model.zones
        if not guids:
            return {}
        parts = polygons_of(unary_union([zones[g]["polygon"].buffer(0.35, join_style="mitre") for g in guids]))
        result = {}
        for g in guids:
            point = zones[g]["polygon"].representative_point()
            index = next((i for i, part in enumerate(parts) if part.covers(point)), None)
            if index is None:
                index = min(range(len(parts)), key=lambda i: parts[i].distance(point), default=0)
            result[g] = index
        return result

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

    def _conformity(self, p: dict) -> tuple[list[str], list[str]]:
        """ Why the inputs keep the result from following the norm, and the simplifications of the method that
        apply. The result follows the norm only when both are empty, and the infiltration is always simplified. """
        reasons = []
        simplifications = [_("infiltration as n50 × a share, shared out by each room's area to outside air and the "
                             "ground, not the procedure of the norm or its national annex")]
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
            simplifications.append(_("heat loss to the ground from the EN ISO 13370 equations instead of the "
                                     "national annex's tables"))
        if line_sources.get("suggested"):
            suggested.append(_("U-values of {count} boundary part(s)", count=line_sources["suggested"]))
        if any(r["thetaSource"] == "suggested" for r in self.results):
            suggested.append(_("room temperatures"))
        if self.unheated_temperatures:
            simplifications.append(_("temperatures of unheated rooms from their heat balance instead of the "
                                     "national annex's temperature factors"))
        if p["dataSet"] != "EN":
            simplifications.append(_("the national data set sets only the measurement basis; none of its "
                                     "tabulated values is applied"))
        if any(line.get("same") for line in self.lines):
            suggested.append(_("spaces without a zone taken at the room's temperature"))
        involved = {r["guid"] for r in self.results} | {line["neighbour"] for line in self.lines if line.get("neighbour")}
        if any(self._room_type(g)[1] == "suggested" for g in involved):
            suggested.append(_("room types suggested from zone names (heated, unheated)"))
        if derived:
            reasons.append(_("physically derived values are used instead of the norm's: {items}",
                             items=", ".join(derived)))
        if suggested:
            reasons.append(_("suggested defaults are used: {items}", items=", ".join(suggested)))
        return reasons, simplifications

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
        sort_table(tree)
        reasons, simplifications = self.conformity
        follows = not reasons and not simplifications
        text = _("Measurement basis: {basis}. ", basis=_(MEASUREMENTS[self._measurement()]))
        if reasons:
            text += _("The result does not fully follow the norm: ") + "; ".join(reasons) + ". "
        else:
            text += _("All inputs are your entries, values from the model or norm-based values. ")
        if simplifications:
            text += _("Method of EN 12831-1 with simplifications: {items}.", items="; ".join(simplifications))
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
            ["Φ_T W", "n_min 1/h", "A_env m²", "q_inf m³/h", "Φ_V W", "f_RH W/m²", "Φ_RH W", "Φ_HL W", "W/m²",
             _("Ground level m"), _("Source of the ground level"), _("Notes"), "GUID"]
        rows = [[r["story"], r["number"], r["name"], round(r["theta"], 1), _(SOURCES[r["thetaSource"]]),
                 round(r["area"], 2), round(r["volume"], 2), *[round(r[c]) for c in CATEGORIES], round(r["phiT"]),
                 r["nMin"], round(r["aEnv"], 2), round(r["qInf"], 2), round(r["phiV"]), r["fRH"], round(r["phiRH"]),
                 round(r["phiHL"]),
                 round(r["specific"], 1) if r["specific"] is not None else "", round(r["groundLevel"], 2),
                 _(SOURCES[r["groundSource"]]), "; ".join(r["notes"]), r["guid"]]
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
        inputs.append([_("Ground level"), _(GROUND_SOURCES[self._ground_source()]), "", _(SOURCES["entry"]), ""])
        inputs.append([_("Read only the elements the current view shows"),
                       _("yes") if self.model.visible_only else _("no"), "", _(SOURCES["entry"]), ""])
        for guid, entry in sorted(self.data["categories"].items()):
            if isinstance(entry, dict) and entry.get("type") in ROOM_TYPES and guid in self.model.categories:
                inputs.append([_("Zone category {name}", name=self._category_name({"category": guid})),
                               _(ROOM_TYPES[entry["type"]]), "", _(SOURCES["entry"]), ""])
            theta = parse_number(entry.get("theta")) if isinstance(entry, dict) else None
            if theta is not None and guid in self.model.categories:
                inputs.append([_("θint of the zone category {name}", name=self._category_name({"category": guid})),
                               theta, "°C", _(SOURCES["entry"]), ""])
        for g in sorted(zones, key=lambda g: zones[g]["number"]):
            if self._zone_category(g) != zones[g]["category"]:
                inputs.append([_("Zone category of the room {room}", room=f"{zones[g]['number']} {zones[g]['name']}"
                                 .strip()), self._category_name({"category": self._zone_category(g)}), "",
                               _(SOURCES["entry"]), _("(model: {name})", name=self._category_name(zones[g]) or "–")])
        for guid, value in sorted(self.model.lambda_entries.items()):
            inputs.append([_("λ of the building material {name}", name=(self.model.materials.get(guid) or {}).get(
                "name", guid)), value, "W/(mK)", _(SOURCES["entry"]), ""])
        for part in U_PROPERTY_PARTS:
            label = self.u_read_vars[part].get()
            picked = isinstance(self.data["uRead"].get(part), str)
            inputs.append([_("U-value of each {part} from the property", part=_(PARTS[part])), label or "–", "",
                           _(SOURCES["entry"]) if picked else _(SOURCES["model"]),
                           "" if picked or not label else _("found by its name with ResolveNames")])
        for g, value in sorted(self.unheated_temperatures.items(), key=lambda item: zones[item[0]]["number"]):
            inputs.append([_("Temperature of the unheated room {room}",
                             room=f"{zones[g]['number']} {zones[g]['name']}".strip()), round(value, 1), "°C",
                           _(SOURCES["derived"]), _("heat balance of the unheated room")])
        input_headers = [_("Input"), _("Value"), _("Unit"), _("Source"), _("Reference")]
        construction_rows = []
        for key, row in self.construction_rows.items():
            info = self.model.bases.get(row["base"]) or {}
            used, source, ref = self._construction_u(row)
            if row["use"] == "ground" and source != "entry" and info.get("r") is not None:
                used, source, ref = None, "derived", _("per room (EN ISO 13370), see Boundaries")
            construction_rows.append([_(PARTS[row["part"]]), _(USES[row["use"]]), self._base_name(row["base"]),
                                      info.get("layers", ""), round(info["r"], 3) if info.get("r") is not None else "",
                                      round(used, 3) if used is not None else "", self._source_text(source, ref),
                                      round(row["area"], 1)])
        construction_headers = [_("Part"), _("Behind it"), _("Construction"), _("Layers"), "R m²K/W", "U W/(m²K)",
                                _("Source"), "A m²"]
        reasons, simplifications = self.conformity
        follows = not reasons and not simplifications
        report = [[_("Project"), self.project_name], [_("Date"), time.strftime("%Y-%m-%d %H:%M")],
                  [_("Archicad"), self.archicad_version],
                  [_("Script"), f"{SCRIPT_NAME} {SCRIPT_VERSION} (Tapir marketplace)"],
                  [_("Method"), _("EN 12831-1: design heat load = transmission + ventilation + heating-up, per room")],
                  [_("National data set"), _(DATA_SETS[p["dataSet"]]["label"])],
                  [_("Measurement basis"), _(MEASUREMENTS[p["measurement"]])],
                  [_("Follows the norm"), _("yes, as far as this script implements it") if follows else
                   _("no") if reasons else _("method of EN 12831-1 with simplifications")]]
        report += [["", reason] for reason in reasons]
        report += [[_("Simplification"), item] for item in simplifications]
        report += [[_("Note"), _(DISCLAIMER)],
                   [_("Note"), _("Rooms outside the calculated ones count as neighbours with their own temperatures.")],
                   [_("Note"), _("Infiltration: n50 × share × the volume of a building's calculated rooms, shared out "
                                 "by each room's area to outside air and the ground (A_env); a room without any gets "
                                 "none.")],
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
        store = bool(self.store_inputs.get())
        if not targets and not store:
            self.notebook.select(3)
            self.window.set_status(_("Pick at least one property to write to (Results tab)."), "warning")
            return
        names = ", ".join(var.get() for var in self.write_targets.values() if var.get() in self.properties)
        question = _("Write the results of {count} room(s) into the properties {names} of their zones?",
                     count=len(self.results), names=names) if targets else ""
        if store:
            question += ("\n\n" if question else "") + _(
                "Store the type and θint of the calculated rooms in their zones (properties {theta} and {external}, "
                "created when the project has none)?", theta=" / ".join(ROOM_INPUT_PROPERTIES["theta"][:2]),
                external=" / ".join(ROOM_INPUT_PROPERTIES["external"][:2]))
        if not self.window.ask_ok_cancel(_("Room Heat Load (EN 12831-1)"), question + "\n\n" + _(
                "This can be undone in Archicad with Undo.")):
            return
        stored, stored_all = "", True
        if store:
            with self.window.busy(_("Storing the room types and temperatures...")):
                stored, stored_all = self._store_room_inputs()
            self._types_changed()
            self._show_rooms()
            if not targets:
                self.window.set_status(stored, "ok" if stored_all else "warning")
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
        # every value in one call, which Archicad makes one Undo step however many rooms there are
        with self.window.busy(_("Writing the results...")):
            results = run_tapir("SetPropertyValuesOfElements", {"elementPropertyValues": values}).get(
                "executionResults", [])
        failed = [r for r in results if isinstance(r, dict) and ("error" in r or r.get("success") is False)]
        failed_count = len(failed) + max(0, len(values) - len(results))
        for item in failed[:5]:
            print(f"Not written: {item.get('error', item)}")
        if failed_count:
            self.window.set_status(_("{failed} of {count} value(s) were not written: is the property available for "
                                     "zones? See the palette's output.", failed=failed_count, count=len(values)) +
                                   (" " + stored if stored else ""), "warning")
        else:
            self.window.set_status(_("Wrote {count} value(s) into the zones.", count=len(values)) +
                                   (" " + stored if stored else ""), "ok" if stored_all else "warning")

    # -- the rooms' type and temperature in the model --

    def _room_input_ids(self) -> dict[str, dict]:
        """ The ids of the properties that keep the rooms' type and temperature, where the project has them. """
        ids = {}
        for key, (group, name, kind, _description) in ROOM_INPUT_PROPERTIES.items():
            info = self.custom_properties.get((group, name))
            if info and info["type"] == ("Boolean" if kind == "boolean" else "Real") and info["collection"] == "Single":
                ids[key] = info["id"]
        return ids

    def _read_room_inputs(self, adopt: bool = True) -> int:
        """ Reads the type and temperature each zone keeps in the model (stored by Write to model, maybe on another
        computer). With adopt (Read model) they replace this computer's entries for those rooms; gives how many
        entries they changed. """
        self.model_inputs = {}
        ids = self._room_input_ids()
        if "external" not in ids:
            return 0
        keys = list(ids)
        zones = list(self.model.zones)
        for chunk in batched(zones):
            answer = run_tapir("GetPropertyValuesOfElements", {"elements": self._zone_ids(chunk), "useSIUnits": True,
                                                               "properties": [{"propertyId": ids[k]} for k in keys]})
            for guid, item in zip(chunk, answer.get("propertyValuesForElements", [])):
                values = {}
                for key, value in zip(keys, item.get("propertyValues", []) if isinstance(item, dict) else []):
                    if isinstance(value, dict) and isinstance(value.get("propertyValue"), dict):
                        values[key] = str(value["propertyValue"].get("value", ""))
                external = values.get("external", "").strip().lower()
                if external not in ("true", "false"):
                    continue    # not available for the zone, or never stored
                theta = parse_number(values.get("theta"))
                if external == "true":
                    self.model_inputs[guid] = {"type": "outside"}
                elif theta is not None:
                    self.model_inputs[guid] = {"type": "heated", "theta": theta}
                else:
                    self.model_inputs[guid] = {"type": "unheated"}
        if not adopt:
            return 0
        changed = 0
        for guid, stored in self.model_inputs.items():
            room = self.data["rooms"].get(guid)
            if not isinstance(room, dict):
                continue
            if "type" in room:
                changed += room.pop("type") != stored["type"]
            if "theta" in stored and "theta" in room:
                entry = parse_number(room.pop("theta"))
                changed += entry is None or abs(entry - stored["theta"]) > 1e-6
        if changed:
            self.save_data()
        return changed

    def _store_room_inputs(self) -> tuple[str, bool]:
        """ Stores the type and the internal temperature of the calculated rooms (and the unheated rooms next to them)
        in properties of their zones, creating the properties (or making them available for the zones' classification)
        where needed, then reads them back. Gives what happened, for the status line, and whether every room kept
        them. """
        zones = [g for g in dict.fromkeys(self._needed_zones() + [r["guid"] for r in self.results])
                 if g in self.model.zones and self._room_type(g)[0] in ("heated", "unheated")]
        if not zones:
            return _("No room to store the type and θint of."), False
        ids = self._room_input_ids()
        items, unclassified = self._classification_items(zones)
        for key, (group, name, kind, description) in ROOM_INPUT_PROPERTIES.items():
            if key not in ids:
                self._create_property(group, name, kind, _(description), zones)
            else:
                # make it available for the zones' classifications it is not yet available for
                info = self.custom_properties[(group, name)]
                have = {str((a.get("classificationItemId") or {}).get("guid", "")).lower() for a in info["availability"]}
                missing = [i for i in items if str(i["classificationItemId"].get("guid", "")).lower() not in have]
                if missing:
                    results = run_tapir("UpdatePropertyDefinitions", {"propertyDefinitions": [
                        {"propertyId": info["id"], "availability": {"add": missing}}]}).get("executionResults", [])
                    for result in results:
                        if isinstance(result, dict) and (result.get("success") is False or "error" in result):
                            print(f"{group} / {name} not made available: {result.get('error', result)}")
        self._load_properties()
        ids = self._room_input_ids()
        if len(ids) < len(ROOM_INPUT_PROPERTIES):
            return _("The room types and temperatures were not stored: the properties could not be created."), False
        wanted, values = {}, []
        for guid in zones:
            kind = self._room_type(guid)[0]
            theta = self._room_value(guid, "theta")[0] if kind == "heated" else None
            element = self.model.zones[guid]["elementId"]
            values.append({"elementId": element, "propertyId": ids["external"], "propertyValue": {"value": "False"}})
            if theta is not None:
                values.append({"elementId": element, "propertyId": ids["theta"],
                               "propertyValue": {"value": f"{theta:.1f}"}})
            else:
                values.append({"elementId": element, "propertyId": ids["theta"], "valueStatus": "UserUndefined"})
            wanted[guid] = {"type": kind, "theta": theta}
        # one call, so one Undo step, as for the results
        run_tapir("SetPropertyValuesOfElements", {"elementPropertyValues": values})
        # what Archicad kept, read back: a zone it refused keeps its old values and is reported
        self._read_room_inputs(adopt=False)
        kept = sum(1 for g, w in wanted.items() if (self.model_inputs.get(g) or {}).get("type") == w["type"] and
                   (w["theta"] is None or abs(self.model_inputs[g].get("theta", -999.0) - w["theta"]) < 0.05))
        text = _("Stored the type and θint of {kept} of {count} room(s) in the model.", kept=kept, count=len(zones))
        if kept < len(zones):
            text += " " + _("The others did not keep them: zones without a classification cannot take a custom "
                            "property ({unclassified} of them have none).", unclassified=unclassified)
        return text, kept == len(zones)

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
    "Internal dimensions (zone outline, clear room height)": "Innenmaße (Raumpolygon, lichte Raumhöhe)",
    "External dimensions (outer faces, wall axes inside, storey heights)":
        "Außenmaße (Außenflächen, innen Wandachsen, Geschosshöhen)",
    "Window ventilation and infiltration": "Fensterlüftung und Infiltration",
    "Ventilation system with heat recovery": "Lüftungsanlage mit Wärmerückgewinnung",
    "Automatic (Archicad's language)": "Automatisch (Sprache von Archicad)",
    "Heated": "Beheizt",
    "Unheated": "Unbeheizt",
    "Outside (not a room)": "Außen (kein Raum)",
    "Not a room: ignored (site, gross area)": "Kein Raum: ignoriert (Grundstück, Bruttofläche)",
    "By the ground level": "Nach der Geländehöhe",
    "From the terrain meshes, else the value below": "Aus dem Gelände (Netze), sonst der Wert unten",
    "The value below": "Der Wert unten",
    "Ground level": "Geländehöhe",
    "Outside air": "Außenluft",
    "Ground": "Erdreich",
    "Wall": "Wand",
    "Window": "Fenster",
    "Door": "Tür",
    "Curtain wall": "Fassade",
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
    "Air change of unheated rooms n_u (default of the rooms)": "Luftwechsel unbeheizter Räume n_u (Vorgabe der Räume)",
    "EN ISO 13789 air changes of unheated spaces: joints sealed, no ventilation openings (1 with small openings, 3 "
    "when not airtight)":
        "DIN EN ISO 13789, Luftwechsel unbeheizter Räume: Fugen dicht, keine Lüftungsöffnungen (1 mit kleinen "
        "Öffnungen, 3 wenn nicht luftdicht)",
    "project default for unheated rooms": "Projektvorgabe für unbeheizte Räume",
    "Infiltration: n50 × share × the volume of a building's calculated rooms, shared out by each room's area to "
    "outside air and the ground (A_env); a room without any gets none.":
        "Infiltration: n50 × Anteil × Volumen der berechneten Räume eines Gebäudes, aufgeteilt nach der Fläche jedes "
        "Raums an Außenluft und Erdreich (A_env); ein Raum ohne solche Fläche erhält keine.",
    "no heat recovery": "keine Wärmerückgewinnung",
    "no setback: the heating runs continuously": "keine Absenkung: durchgehender Heizbetrieb",
    "EN 12831-1, commonly published value": "DIN EN 12831-1, üblich veröffentlichter Wert",
    "groundwater deeper than 1 m below the floor (1.15 when it is closer)":
        "Grundwasser tiefer als 1 m unter dem Boden (1,15 wenn höher)",
    "EN ISO 13370 default for clay or silt": "DIN EN ISO 13370, Vorgabe für Ton oder Schluff",
    "project zero; used where no terrain mesh reaches the room":
        "Projektnullpunkt; gilt, wo kein Netz (Gelände) unter dem Raum liegt",
    "GEG 2020 Anlage 1, reference building": "GEG 2020 Anlage 1, Referenzgebäude",
    "GEG 2020 Anlage 1 construction U, used as the equivalent U to the ground: enter yours":
        "U des Bauteils nach GEG 2020 Anlage 1, als äquivalentes U gegen Erdreich verwendet: eigenen Wert eingeben",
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
        "Die Norm-Heizlast jedes beheizten Raums, aus den Räumen des Modells und den Bauteilen um sie herum. Gefragt "
        "wird nur, was das Modell nicht weiß. ",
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
    "Only the picked zones (one building or part)": "Nur die gewählten Räume (ein Gebäude oder Teil)",
    "Use selected zones": "Ausgewählte Räume übernehmen",
    "Inputs the model cannot tell": "Eingaben, die das Modell nicht kennt",
    "Storeys: what is outside the rooms": "Geschosse: was außerhalb der Räume liegt",
    "Storey": "Geschoss",
    "Exterior walls touch": "Außenwände grenzen an",
    "Floor with no room below": "Boden ohne Raum darunter",
    "Double-click a value to change it, or a storey to select its zones in Archicad. By the ground level: below the "
    "terrain (or the ground level input) the ground, above it outside air. A room with nothing behind its wall faces "
    "outside; unheated spaces need a zone of their own.":
        "Doppelklick ändert einen Wert, auf ein Geschoss wählt seine Räume in Archicad aus. Nach der Geländehöhe: "
        "unter dem Gelände (oder der eingegebenen Geländehöhe) Erdreich, darüber Außenluft. Hinter einer Wand ohne "
        "Raum dahinter liegt außen; unbeheizte Bereiche brauchen einen eigenen Raum.",
    "Read only the elements the current view shows (layer combination and renovation filter); applies to Read model":
        "Nur die Bauteile lesen, die die aktuelle Ansicht zeigt (Ebenenkombination und Renovierungsfilter); gilt für "
        "Modell lesen",
    "Read only the elements the current view shows": "Nur die Bauteile lesen, die die aktuelle Ansicht zeigt",
    "Zone categories: what their zones are": "Raumkategorien: was ihre Räume sind",
    "Zone category": "Raumkategorie",
    "Zone category {name}": "Raumkategorie {name}",
    "Zones": "Räume",
    "per zone (suggested)": "je Raum (Vorschlag)",
    "Double-click Type or θint to set it for every zone of the category (a room's own entry still wins); "
    "double-click elsewhere to select the zones in Archicad. Zones that hold other zones, such as a plot or the gross "
    "area of a building, are suggested as not a room.":
        "Doppelklick auf Art oder θint setzt den Wert für jeden Raum der Kategorie (die Eingabe eines einzelnen Raums "
        "hat Vorrang); Doppelklick an anderer Stelle wählt die Räume in Archicad aus. Räume, die andere Räume "
        "enthalten, etwa ein Grundstück oder die Bruttofläche eines Gebäudes, werden als kein Raum vorgeschlagen.",
    "{count} zone(s) the current view hides are left out. ":
        "{count} Raum/Räume, die die aktuelle Ansicht ausblendet, bleiben unberücksichtigt. ",
    "{count} zone(s) the current view hides are left out":
        "{count} Raum/Räume, die die aktuelle Ansicht ausblendet, bleiben unberücksichtigt",
    "{count} zone(s) are not rooms (plot, gross area) and are ignored. ":
        "{count} Raum/Räume sind keine echten Räume (Grundstück, Bruttofläche) und werden ignoriert. ",
    "Reading the terrain...": "Gelände wird gelesen...",
    "Reading the zone volumes...": "Raumvolumen werden gelesen...",
    "left out of R, as it has no value: {names}": "ohne Wert, daher nicht in R: {names}",
    "{area} m² of the floor have no zone below but a slab: taken as a space at the room's temperature; give it a "
    "zone if it is not":
        "{area} m² des Bodens haben keinen Raum darunter, aber eine Decke: als Bereich mit der Raumtemperatur "
        "gerechnet; sonst dort einen Raum anlegen",
    "{area} m² of the ceiling have no zone above but a slab: taken as a space at the room's temperature; give it a "
    "zone if it is not":
        "{area} m² der Decke haben keinen Raum darüber, aber eine Decke: als Bereich mit der Raumtemperatur "
        "gerechnet; sonst dort einen Raum anlegen",
    "V is Archicad's zone volume, cut by roofs and solid operations":
        "V ist das Raumvolumen von Archicad, beschnitten durch Dächer und Solid-Operationen",
    "spaces without a zone taken at the room's temperature": "Bereiche ohne Raum mit der Raumtemperatur gerechnet",
    "room types suggested from zone names (heated, unheated)":
        "Raumarten aus den Raumnamen vorgeschlagen (beheizt, unbeheizt)",
    "Ground level m": "Geländehöhe m",
    "Source of the ground level": "Herkunft der Geländehöhe",
    "yes": "ja",
    "Rooms": "Räume",
    "Only rooms to check (new, changed or with a suggested type)":
        "Nur zu prüfende Räume (neu, geändert oder mit vorgeschlagener Art)",
    "Double-click Zone category, Type, θint, n_min or f_RH to change it; double-click elsewhere to select the zone "
    "in Archicad.":
        "Doppelklick auf Raumkategorie, Art, θint, n_min oder f_RH ändert den Wert; Doppelklick an anderer Stelle "
        "wählt den Raum in Archicad aus.",
    "Check": "Prüfen",
    "No.": "Nr.",
    "Name": "Name",
    "Type": "Art",
    "Source": "Herkunft",
    "Notes": "Hinweise",
    "Constructions": "Bauteile",
    "U-values by construction and what is behind it. Open a construction (▸) to see its layers; double-click λ of a "
    "layer to enter the thermal conductivity of its building material, and the U-value follows. Double-click Your U "
    "to enter the U-value of the whole construction instead (for example from a product data sheet); empty it to go "
    "back. Double-click elsewhere to select the elements in Archicad.":
        "U-Werte je Aufbau und angrenzendem Bereich. Einen Aufbau öffnen (▸) zeigt seine Schichten; Doppelklick auf λ "
        "einer Schicht gibt die Wärmeleitfähigkeit ihres Baustoffs ein, und der U-Wert folgt. Doppelklick auf Ihr U "
        "gibt stattdessen den U-Wert des ganzen Aufbaus ein (etwa aus einem Produktdatenblatt); leer lassen, um "
        "zurückzugehen. Doppelklick an anderer Stelle wählt die Bauteile in Archicad aus.",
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
    "Leave a field empty to skip it. Only the custom properties every calculated zone can take (their "
    "classification) are offered.":
        "Leer lassen, um ein Feld zu überspringen. Angeboten werden nur die eigenen Eigenschaften, die jeder berechnete "
        "Raum annehmen kann (nach seiner Klassifizierung).",
    "Pick...": "Wählen...",
    "A custom number or text property of the zones that Write to model fills with this value of each calculated "
    "room. Pick... lists only the properties every calculated zone can take, by group and with a search, and can "
    "create a new one. Empty: not written.":
        "Eine eigene Zahl- oder Texteigenschaft der Räume, die In Modell schreiben mit diesem Wert jedes berechneten "
        "Raums füllt. Wählen... zeigt nur die Eigenschaften, die jeder berechnete Raum annehmen kann, nach Gruppen und "
        "mit einer Suche, und kann eine neue anlegen. Leer: wird nicht geschrieben.",
    "Also store each room's type and θint in the model (properties Pset_SpaceThermalRequirements / "
    "SpaceTemperatureWinterMin and Pset_SpaceCommon / IsExternal)":
        "Auch Art und θint jedes Raums im Modell speichern (Eigenschaften Pset_SpaceThermalRequirements / "
        "SpaceTemperatureWinterMin und Pset_SpaceCommon / IsExternal)",
    "Write to model also stores the type (heated or unheated) and the internal design temperature the calculation "
    "used for each of its rooms in custom properties of the zones, named after the IFC properties for them, and "
    "creates them when the project has none. Read model takes them as the rooms' values on every computer, so they "
    "are not only in this computer's file; an IFC translator can map them to the IFC property sets. Suggested values "
    "are stored too, and count as values from the model afterwards.":
        "In Modell schreiben speichert auch die Art (beheizt oder unbeheizt) und die Norm-Innentemperatur, mit denen "
        "die Berechnung jeden ihrer Räume gerechnet hat, in eigenen Eigenschaften der Räume, benannt nach den "
        "IFC-Eigenschaften dafür, und legt sie an, wenn das Projekt keine hat. Modell lesen übernimmt sie auf jedem "
        "Rechner als Werte der Räume, sie stehen also nicht nur in der Datei dieses Rechners; ein IFC-Übersetzer kann "
        "sie den IFC-Eigenschaftensätzen zuordnen. Vorschlagswerte werden mitgespeichert und gelten danach als Werte "
        "aus dem Modell.",
    "Only the picked rooms and their neighbours (off: the whole model)":
        "Nur die gewählten Räume und ihre Nachbarn (aus: das ganze Modell)",
    "With Only the picked zones on the Project tab, the Rooms, Constructions and Model problems tabs show the picked "
    "rooms, the rooms next to, above and below them and the unheated rooms the calculation needs. Turn it off to see "
    "the whole model. It does not change what is calculated.":
        "Mit „Nur die gewählten Räume“ auf der Registerkarte Projekt zeigen die Registerkarten Räume, Bauteile und "
        "Modellprobleme die gewählten Räume, die Räume neben, über und unter ihnen und die unbeheizten Räume, die die "
        "Berechnung braucht. Ausschalten, um das ganze Modell zu sehen. Was berechnet wird, ändert sich nicht.",
    "Only the picked rooms and their neighbours are shown.": "Gezeigt werden nur die gewählten Räume und ihre Nachbarn.",
    "Finding the properties the zones can take...": "Die Eigenschaften suchen, die die Räume annehmen können...",
    "Pick a property": "Eigenschaft wählen",
    "Read the model first to see only the properties the zones can take. Every custom number or text property is "
    "listed now.":
        "Zuerst das Modell lesen, um nur die Eigenschaften zu sehen, die die Räume annehmen können. Jetzt ist jede "
        "eigene Zahl- oder Texteigenschaft aufgeführt.",
    "The custom number or text properties all {count} zone(s) to write can take. {hidden} more are not available for "
    "every one of them (their classification).":
        "Die eigenen Zahl- oder Texteigenschaften, die alle {count} zu schreibenden Räume annehmen können. {hidden} "
        "weitere sind nicht für jeden von ihnen verfügbar (nach ihrer Klassifizierung).",
    "Search": "Suchen",
    "Property group / property": "Eigenschaftsgruppe / Eigenschaft",
    "number": "Zahl",
    "integer": "Ganzzahl",
    "text": "Text",
    "New property...": "Neue Eigenschaft...",
    "No property": "Keine Eigenschaft",
    "Cancel": "Abbrechen",
    "Use": "Übernehmen",
    "New property": "Neue Eigenschaft",
    "Property group": "Eigenschaftsgruppe",
    "Property name": "Name der Eigenschaft",
    "A number property of the zones, available for the classifications of the {count} zone(s) to write. A new group "
    "is created when the project has none of that name.":
        "Eine Zahleigenschaft der Räume, verfügbar für die Klassifizierungen der {count} zu schreibenden Räume. Eine "
        "neue Gruppe wird angelegt, wenn das Projekt keine dieses Namens hat.",
    "Create": "Anlegen",
    "Enter the group and the name of the new property.": "Gruppe und Namen der neuen Eigenschaft eingeben.",
    "The project already has the property {name}: pick it instead.":
        "Das Projekt hat die Eigenschaft {name} schon: wählen Sie sie stattdessen.",
    "Creating the property...": "Die Eigenschaft wird angelegt...",
    "The property {name} was created but cannot be read back.":
        "Die Eigenschaft {name} wurde angelegt, lässt sich aber nicht zurücklesen.",
    "Created {name}; it is available for {available} of {count} zone(s) only: zones without a classification cannot "
    "take a custom property. Classify them, or make the property available for them in the Property Manager.":
        "{name} angelegt; sie ist nur für {available} von {count} Räumen verfügbar: Räume ohne Klassifizierung können "
        "keine eigene Eigenschaft annehmen. Klassifizieren Sie sie, oder machen Sie die Eigenschaft im "
        "Eigenschaften-Manager für sie verfügbar.",
    "Created the property {name}.": "Die Eigenschaft {name} wurde angelegt.",
    "The property {name} was not created: {error}": "Die Eigenschaft {name} wurde nicht angelegt: {error}",
    "The property {name} was not created.": "Die Eigenschaft {name} wurde nicht angelegt.",
    "Room Heat Load": "Heizlast",
    "Design heat load (W)": "Norm-Heizlast (W)",
    "Specific heat load (W/m²)": "Spezifische Heizlast (W/m²)",
    "Internal design temperature (°C)": "Norm-Innentemperatur (°C)",
    "Internal design temperature of the room in °C (Room Heat Load, EN 12831-1)":
        "Norm-Innentemperatur des Raums in °C (Raumweise Heizlast, DIN EN 12831-1)",
    "Whether the zone is outside, not a room (Room Heat Load)":
        "Ob der Raum außen liegt, also kein Raum ist (Raumweise Heizlast)",
    "from the model: {value} °C": "aus dem Modell: {value} °C",
    "stored in the zone's property {name}": "in der Eigenschaft {name} des Raums gespeichert",
    "Reading the room types and temperatures stored in the zones...":
        "Die in den Räumen gespeicherten Arten und Temperaturen werden gelesen...",
    "{count} room(s) have their type and θint stored in the model. ":
        "{count} Raum/Räume haben Art und θint im Modell gespeichert. ",
    "{count} of this computer's room entries were replaced by the values stored in the model. ":
        "{count} Raumeingaben dieses Rechners wurden durch die im Modell gespeicherten Werte ersetzt. ",
    "Write the results of {count} room(s) into the properties {names} of their zones?":
        "Die Ergebnisse von {count} Raum/Räumen in die Eigenschaften {names} ihrer Räume schreiben?",
    "Store the type and θint of the calculated rooms in their zones (properties {theta} and {external}, created when "
    "the project has none)?":
        "Art und θint der berechneten Räume in ihren Räumen speichern (Eigenschaften {theta} und {external}, angelegt, "
        "wenn das Projekt keine hat)?",
    "This can be undone in Archicad with Undo.": "Das lässt sich in Archicad mit Rückgängig zurücknehmen.",
    "Storing the room types and temperatures...": "Arten und Temperaturen der Räume werden gespeichert...",
    "No room to store the type and θint of.": "Kein Raum, dessen Art und θint gespeichert werden könnten.",
    "The room types and temperatures were not stored: the properties could not be created.":
        "Arten und Temperaturen der Räume wurden nicht gespeichert: die Eigenschaften ließen sich nicht anlegen.",
    "Stored the type and θint of {kept} of {count} room(s) in the model.":
        "Art und θint von {kept} von {count} Räumen im Modell gespeichert.",
    "The others did not keep them: zones without a classification cannot take a custom property ({unclassified} of "
    "them have none).":
        "Die anderen haben sie nicht behalten: Räume ohne Klassifizierung können keine eigene Eigenschaft annehmen "
        "({unclassified} von ihnen haben keine).",
    # messages
    "Reading the project...": "Projekt wird gelesen...",
    "Reading the model...": "Modell wird gelesen...",
    "Reading the stories...": "Geschosse werden gelesen...",
    "Reading the zones...": "Räume werden gelesen...",
    "Reading the walls...": "Wände werden gelesen...",
    "Reading the curtain walls...": "Fassaden werden gelesen...",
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
    "Curtain walls bound {walls} of them, a shell is the roof of {shells}.":
        "Fassaden begrenzen {walls} davon, eine Schale ist das Dach von {shells}.",
    "parts of the outline have no wall or zone behind them; counted as outside":
        "Teile des Raumpolygons haben keine Wand und keinen Raum dahinter; als außen gerechnet",
    "curved zone edges are taken as straight": "gekrümmte Raumkanten werden gerade gerechnet",
    "{count} window(s) or door(s) in curved, polygonal or missing walls are not counted":
        "{count} Fenster oder Türen in gekrümmten, polygonalen oder fehlenden Wänden werden nicht gerechnet",
    "Measurement basis of the report: {basis}.": "Maßbezug des Berichts: {basis}.",
    "The data set requires {basis}; the result does not follow it.":
        "Der Datensatz verlangt {basis}; das Ergebnis folgt ihm nicht.",
    "{count} zone(s) picked. Rooms outside the picked ones still count as neighbours.":
        "{count} Raum/Räume gewählt. Räume außerhalb zählen weiter als Nachbarn.",
    "Stopped.": "Abgebrochen.",
    "{zones} zone(s) read, {heated} heated. ": "{zones} Raum/Räume gelesen, {heated} beheizt. ",
    "{count} room(s) are new or changed: see the Rooms tab. ":
        "{count} Raum/Räume sind neu oder geändert: siehe Registerkarte Räume. ",
    "Note: ": "Hinweis: ",
    "The model has no zones. Every room needs a zone.":
        "Das Modell hat keine Räume. Jeder Raum der Berechnung muss mit dem Raum-Werkzeug gezeichnet sein.",
    "new": "neu",
    "changed": "geändert",
    "type?": "Art?",
    "U?": "U?",
    "heat balance of the unheated room": "Wärmebilanz des unbeheizten Raums",
    "worked out by Calculate": "wird mit Berechnen ermittelt",
    "project default": "Projektvorgabe",
    "Enter a number, or nothing to use the suggestion.": "Eine Zahl eingeben, oder nichts für den Vorschlag.",
    "Select the zones of the building or part in Archicad first.":
        "Wählen Sie zuerst die Räume des Gebäudes oder Teils in Archicad aus.",
    "{count} zone(s) picked.": "{count} Raum/Räume gewählt.",
    "per room (EN ISO 13370)": "je Raum (DIN EN ISO 13370)",
    "R from the building materials, Rsi/Rse of EN ISO 6946":
        "R aus den Baustoffen, Rsi/Rse nach DIN EN ISO 6946",
    "A U-value must be a positive number, or nothing.": "Ein U-Wert muss eine positive Zahl sein, oder leer.",
    "Enter {label} on the Project tab.": "{label} auf der Registerkarte Projekt eingeben.",
    "The design external temperature must be below the room temperatures.":
        "Die Norm-Außentemperatur muss unter den Raumtemperaturen liegen.",
    "your equivalent U-value to the ground": "Ihr äquivalenter U-Wert gegen Erdreich",
    "EN ISO 13370, B' = {b} m, w = {w} m, z = {z} m": "DIN EN ISO 13370, B' = {b} m, w = {w} m, z = {z} m",
    "EN ISO 13370 basement wall, z = {z} m": "DIN EN ISO 13370 Kellerwand, z = {z} m",
    "Read the model first; it needs zones.": "Zuerst das Modell lesen; es braucht Zonen.",
    "Calculating...": "Wird berechnet...",
    "no U-value for {name}": "kein U-Wert für {name}",
    "{count} heated room(s), {total} W in all.": "{count} beheizte(r) Raum/Räume, zusammen {total} W.",
    "{count} construction(s) have no U-value and are left out: see the Constructions tab.":
        "{count} Aufbau/Aufbauten ohne U-Wert bleiben unberücksichtigt: siehe Registerkarte Bauteile.",
    "the measurement basis is not the one the data set requires ({basis})":
        "der Maßbezug ist nicht der vom Datensatz verlangte ({basis})",
    "U-values of {count} boundary part(s)": "U-Werte von {count} Bauteilfläche(n)",
    "room temperatures": "Raumtemperaturen",
    "physically derived values are used instead of the norm's: {items}":
        "statt der Normwerte werden physikalisch hergeleitete Werte verwendet: {items}",
    "suggested defaults are used: {items}": "es werden Vorschlagswerte verwendet: {items}",
    "Building": "Gebäude",
    "Sum of the rooms": "Summe der Räume",
    "Measurement basis: {basis}. ": "Maßbezug: {basis}. ",
    "All inputs are your entries, values from the model or norm-based values. ":
        "Alle Eingaben sind Ihre Eingaben, Modellwerte oder normbasierte Werte. ",
    "Method of EN 12831-1 with simplifications: {items}.":
        "Verfahren der DIN EN 12831-1 mit Vereinfachungen: {items}.",
    "infiltration as n50 × a share, shared out by each room's area to outside air and the ground, not the procedure of "
    "the norm or its national annex":
        "Infiltration als n50 × Anteil, aufgeteilt nach der Fläche jedes Raums an Außenluft und Erdreich, nicht nach "
        "dem Verfahren der Norm oder ihres nationalen Anhangs",
    "heat loss to the ground from the EN ISO 13370 equations instead of the national annex's tables":
        "Wärmeverlust an das Erdreich nach den Gleichungen der DIN EN ISO 13370 statt nach den Tabellen des "
        "nationalen Anhangs",
    "temperatures of unheated rooms from their heat balance instead of the national annex's temperature factors":
        "Temperaturen unbeheizter Räume aus ihrer Wärmebilanz statt mit den Temperatur-Korrekturfaktoren des "
        "nationalen Anhangs",
    "the national data set sets only the measurement basis; none of its tabulated values is applied":
        "der nationale Datensatz legt nur den Maßbezug fest; keiner seiner Tabellenwerte wird angewendet",
    "method of EN 12831-1 with simplifications": "Verfahren der DIN EN 12831-1 mit Vereinfachungen",
    "Simplification": "Vereinfachung",
    "(empty the field to go back to {value})": "(Feld leeren, um zu {value} zurückzukehren)",
    "The result does not fully follow the norm: ": "Das Ergebnis folgt der Norm nicht vollständig: ",
    "Double-click a room to select its zone in Archicad.": "Doppelklick auf einen Raum wählt ihn in Archicad aus.",
    "Selected {count} zone(s) in Archicad.": "{count} Raum/Räume in Archicad ausgewählt.",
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
    "Writing the results...": "Ergebnisse werden geschrieben...",
    "{failed} of {count} value(s) were not written: is the property available for zones? See the palette's output.":
        "{failed} von {count} Wert(en) wurden nicht geschrieben: ist die Eigenschaft für Räume verfügbar? Siehe die "
        "Ausgabe der Palette.",
    "Wrote {count} value(s) into the zones.": "{count} Wert(e) in die Räume geschrieben.",
    "The project is not saved yet: your entries are kept only while this window is open.":
        "Das Projekt ist noch nicht gesichert: Ihre Eingaben bleiben nur erhalten, solange dieses Fenster offen ist.",
    "required: ": "erforderlich: ",
    "{label} cannot be negative.": "{label} kann nicht negativ sein.",
    "The heat recovery efficiency is a share below 1 (0.8 for 80 %).":
        "Der Wärmebereitstellungsgrad ist ein Anteil unter 1 (0,8 für 80 %).",
    "Pick the zones to calculate with Use selected zones, or calculate every room.":
        "Die zu berechnenden Räume mit Ausgewählte Räume übernehmen wählen, oder alle Räume berechnen.",
    # 1.2.0: sources, guidance, tooltips
    "your entry for the room category": "Ihre Eingabe für die Raumkategorie",
    "What the result depends on in the model:\n"
    "• Every room, heated or not (stairwell, garage, cellar, attic), is a zone of its own; a space without a zone "
    "counts as outside air or as the room above or below.\n"
    "• The zone outlines reach the walls around them, and the zones reach up to the ceiling or roof above.\n"
    "• Exterior and interior walls, slabs and roofs are modelled where they are, with composites or building "
    "materials that have a thermal conductivity.\n"
    "• Windows and doors sit in the walls (not as objects).\n"
    "• The terrain is a mesh that follows the ground, also along basement walls and outside stairs.\n"
    "• Zones for a plot or a gross area get a zone category marked 'not a room'.":
        "Wovon das Ergebnis im Modell abhängt:\n"
        "• Jeder Raum, beheizt oder nicht (Treppenhaus, Garage, Keller, Dachboden), ist ein eigener Raum (Raum-"
        "Werkzeug); ein Bereich ohne Raum zählt als Außenluft oder als der Raum darüber oder darunter.\n"
        "• Die Raumpolygone reichen bis an die Wände um sie herum, und die Räume reichen bis an die Decke oder das "
        "Dach darüber.\n"
        "• Außen- und Innenwände, Decken und Dächer sind dort modelliert, wo sie sind, mit mehrschichtigen Bauteilen "
        "oder Baustoffen, die eine Wärmeleitfähigkeit haben.\n"
        "• Fenster und Türen sitzen in den Wänden (nicht als Objekte).\n"
        "• Das Gelände ist ein Netz, das dem Boden folgt, auch an Kellerwänden und Außentreppen.\n"
        "• Räume für ein Grundstück oder eine Bruttofläche bekommen eine Raumkategorie, die als 'kein Raum' "
        "markiert ist.",
    "Of Graphisoft's guidelines, the chapters on zones (rooms), walls, slabs, roofs, composites and building "
    "materials, windows and doors, and the terrain matter for this result.":
        "Von Graphisofts Richtlinien sind für dieses Ergebnis die Kapitel zu Räumen, Wänden, Decken, Dächern, "
        "mehrschichtigen Bauteilen und Baustoffen, Fenstern und Türen sowie zum Gelände wichtig.",
    "Click to sort by this column.": "Klicken sortiert nach dieser Spalte.",
    "The national annex whose values and rules the calculation and the report follow. Germany: DIN/TS "
    "12831-1:2020-04, which asks for external dimensions.":
        "Der nationale Anhang, dessen Werten und Regeln Berechnung und Bericht folgen. Deutschland: DIN/TS "
        "12831-1:2020-04, die Außenmaße verlangt.",
    "Internal dimensions take the zone outlines and the clear room heights; external dimensions take the outer faces "
    "of the exterior walls, the axes of the walls between rooms and the storey heights.":
        "Innenmaße nehmen die Raumpolygone und die lichten Raumhöhen; Außenmaße die Außenflächen der Außenwände, die "
        "Achsen der Wände zwischen Räumen und die Geschosshöhen.",
    "Window ventilation: the larger of the infiltration and the minimum air change. A ventilation system: the "
    "minimum air change, warmed by its heat recovery, on top of the infiltration.":
        "Fensterlüftung: der größere Wert aus Infiltration und Mindestluftwechsel. Lüftungsanlage: der "
        "Mindestluftwechsel, durch die Wärmerückgewinnung erwärmt, zusätzlich zur Infiltration.",
    "Where the ground is around each room: below it, walls and floors touch the ground. From the terrain meshes of "
    "the model (also on hidden layers), else the input Ground level below.":
        "Wo das Gelände um jeden Raum liegt: darunter grenzen Wände und Böden an Erdreich. Aus den Netzen (Gelände) "
        "des Modells, auch auf ausgeblendeten Ebenen, sonst die Eingabe Geländehöhe unten.",
    "The language of this window. Automatic follows the language of the running Archicad and uses its terms. Names "
    "that come from the project (room categories, building materials, composites, properties, storeys) are shown as "
    "they are in the project, in the language it was made in.":
        "Die Sprache dieses Fensters. Automatisch folgt der Sprache des laufenden Archicad und verwendet seine "
        "Begriffe. Namen aus dem Projekt (Raumkategorien, Baustoffe, mehrschichtige Bauteile, Eigenschaften, "
        "Geschosse) erscheinen so, wie sie im Projekt stehen, in der Sprache, in der es angelegt wurde.",
    "Open the view (layer combination, renovation filter) that shows the building you want to calculate before Read "
    "model, so that hidden variants and demolished parts do not count. The terrain meshes are always read.":
        "Vor Modell lesen die Ansicht (Ebenenkombination, Renovierungsfilter) öffnen, die das zu berechnende Gebäude "
        "zeigt, damit ausgeblendete Varianten und Abbruch nicht zählen. Das Gelände (Netze) wird immer gelesen.",
    "The lowest outside temperature the heating is designed for. DIN/TS 12831-1 gives it per postcode. The model "
    "cannot tell it, and no source is known that a script may query: the norm's table is copyrighted, and "
    "marketplace scripts do not go online. Look it up for the project location shown below (for example on the "
    "climate map of the Bundesverband Wärmepumpe, BWP) and enter it.":
        "Die tiefste Außentemperatur, für die die Heizung ausgelegt wird. DIN/TS 12831-1 nennt sie je Postleitzahl. "
        "Das Modell kennt sie nicht, und keine Quelle ist bekannt, die ein Skript abfragen darf: die Tabelle der Norm "
        "ist urheberrechtlich geschützt, und Skripte des Marktplatzes gehen nicht ins Internet. Schlagen Sie sie für "
        "den unten gezeigten Projektstandort nach (etwa auf der Klimakarte des Bundesverbands Wärmepumpe, BWP) und "
        "geben Sie sie ein.",
    "The mean outside temperature over the year at the site, for the heat loss to the ground. DIN/TS 12831-1 gives "
    "it with θe; no source a script may query is known, so enter it.":
        "Die mittlere Außentemperatur des Jahres am Standort, für den Wärmeverlust an das Erdreich. DIN/TS 12831-1 "
        "nennt sie mit θe; keine Quelle, die ein Skript abfragen darf, ist bekannt, daher eingeben.",
    "Added to the U-value of every boundary to outside, the ground and unheated rooms for the thermal bridges. 0.10 "
    "W/(m²K) without a detailed proof (GEG §24), 0.05 with details after DIN 4108 Beiblatt 2.":
        "Wird für die Wärmebrücken zum U-Wert jeder Fläche gegen außen, Erdreich und unbeheizte Räume addiert. 0,10 "
        "W/(m²K) ohne Nachweis (GEG §24), 0,05 mit Details nach DIN 4108 Beiblatt 2.",
    "The air change of the building at 50 Pa pressure difference, from a blower door test or the planned value. 3.0 "
    "1/h is the GEG §26 limit without a ventilation system, 1.5 with one.":
        "Der Luftwechsel des Gebäudes bei 50 Pa Druckdifferenz, aus einem Blower-Door-Test oder der Planung. 3,0 1/h "
        "ist der Grenzwert nach GEG §26 ohne Lüftungsanlage, 1,5 mit Anlage.",
    "The share of n50 that leaks in under normal conditions: about 1/20 (rule of thumb after Kronvall and Persily).":
        "Der Anteil von n50, der unter normalen Bedingungen eindringt: etwa 1/20 (Faustregel nach Kronvall und "
        "Persily).",
    "The hygienic minimum air change of a room, for every room that has no value of its own (Rooms tab).":
        "Der hygienische Mindestluftwechsel eines Raums, für jeden Raum ohne eigenen Wert (Registerkarte Räume).",
    "The air change of an unheated room with outside, for its heat balance, for every unheated room that has no value "
    "of its own (Rooms tab). More with ventilation openings (EN ISO 13789).":
        "Der Luftwechsel eines unbeheizten Raums mit außen, für seine Wärmebilanz, für jeden unbeheizten Raum ohne "
        "eigenen Wert (Registerkarte Räume). Mehr bei Lüftungsöffnungen (DIN EN ISO 13789).",
    "Only with a ventilation system: the share of the heat that its heat recovery gives back (0.8 for 80 %).":
        "Nur mit Lüftungsanlage: der Anteil der Wärme, den ihre Wärmerückgewinnung zurückgibt (0,8 für 80 %).",
    "Extra power per m² to heat up after a setback, for every room that has no value of its own. 0 when the heating "
    "runs continuously.":
        "Zusätzliche Leistung je m² zum Aufheizen nach einer Absenkung, für jeden Raum ohne eigenen Wert. 0 bei "
        "durchgehendem Heizbetrieb.",
    "The correction for the yearly swing of the outside temperature in the heat loss to the ground (EN 12831-1).":
        "Die Korrektur für die jährliche Schwankung der Außentemperatur beim Wärmeverlust an das Erdreich "
        "(DIN EN 12831-1).",
    "1.0 when the groundwater is more than 1 m below the floor on the ground, 1.15 when it is closer. The model "
    "cannot tell it, and the groundwater depth is published differently in each German state, so no source is read: "
    "enter it from the soil survey.":
        "1,0, wenn das Grundwasser mehr als 1 m unter dem erdberührten Boden steht, 1,15, wenn es höher steht. Das "
        "Modell kennt es nicht, und jedes Bundesland veröffentlicht den Grundwasserstand anders, daher wird keine "
        "Quelle gelesen: aus dem Baugrundgutachten eingeben.",
    "The thermal conductivity of the soil, for the heat loss to the ground (EN ISO 13370: 2.0 for clay or silt, 1.5 "
    "for sand or gravel when you know it).":
        "Die Wärmeleitfähigkeit des Bodens, für den Wärmeverlust an das Erdreich (DIN EN ISO 13370: 2,0 für Ton oder "
        "Schluff, 1,5 für Sand oder Kies, wenn bekannt).",
    "The ground level as a project elevation, where no terrain mesh lies under a room (and everywhere with Ground "
    "level: The value below). The elevation models of the states (DGM) are not read, as each state publishes them "
    "differently and marketplace scripts do not go online; model the terrain as a mesh instead.":
        "Die Geländehöhe als Projekthöhe, wo kein Netz (Gelände) unter einem Raum liegt (und überall bei Geländehöhe: "
        "Der Wert unten). Die digitalen Geländemodelle (DGM) der Länder werden nicht gelesen, da jedes Land sie "
        "anders veröffentlicht und Skripte des Marktplatzes nicht ins Internet gehen; modellieren Sie das Gelände "
        "stattdessen als Netz.",
    "Project location (Archicad's Location settings): {lat}° {ns}, {lon}° {ew}, {alt} m above sea level.":
        "Projektstandort (Projektstandort-Einstellungen von Archicad): {lat}° {ns}, {lon}° {ew}, {alt} m über NN.",
    "E": "O",
    "The project has no location (Archicad's Location settings).":
        "Das Projekt hat keinen Standort (Projektstandort-Einstellungen von Archicad).",
    "θe, θm,e and the groundwater factor are not filled in from it: no source is known that a script may query (the "
    "tables of DIN/TS 12831-1 are copyrighted, the states publish groundwater data differently, and marketplace "
    "scripts do not go online). The ground level comes from the terrain meshes.":
        "θe, θm,e und der Grundwasserfaktor werden daraus nicht ermittelt: keine Quelle ist bekannt, die ein Skript "
        "abfragen darf (die Tabellen der DIN/TS 12831-1 sind urheberrechtlich geschützt, die Länder veröffentlichen "
        "Grundwasserdaten unterschiedlich, und Skripte des Marktplatzes gehen nicht ins Internet). Die Geländehöhe "
        "kommt aus dem Gelände (Netze).",
    "Default {value} {unit}: {ref}": "Vorgabe {value} {unit}: {ref}",
    "How to model for this calculation...": "So modellieren Sie für diese Berechnung...",
    "How to model for this calculation": "So modellieren Sie für diese Berechnung",
    "Open Graphisoft Germany's 'BIM Modellierungsrichtlinien für Archicad {version}' (a German PDF; no English "
    "edition is known) in your browser?":
        "Die 'BIM Modellierungsrichtlinien für Archicad {version}' von Graphisoft Deutschland (PDF) im Browser "
        "öffnen?",
    "Check the inputs and the view, then press Read model. Reading takes a while on a large project.":
        "Prüfen Sie die Eingaben und die Ansicht, dann Modell lesen drücken. Das Lesen dauert bei großen Projekten "
        "eine Weile.",
    # tables
    "The zone category, as it is named in the project (its code and name).":
        "Die Raumkategorie, wie sie im Projekt heißt (Code und Name).",
    "How many zones of the model have this category (or were given it on the Rooms tab).":
        "Wie viele Räume des Modells diese Kategorie haben (oder sie auf der Registerkarte Räume bekommen haben).",
    "Heated, unheated, outside or not a room, for every zone of the category. A room's own type on the Rooms tab "
    "wins. Without an entry each zone gets a suggestion from its name.":
        "Beheizt, unbeheizt, außen oder kein Raum, für jeden Raum der Kategorie. Die eigene Art eines Raums auf der "
        "Registerkarte Räume hat Vorrang. Ohne Eingabe bekommt jeder Raum einen Vorschlag nach seinem Namen.",
    "The internal design temperature of the heated rooms of the category, from 10 to 30 °C. A room's own "
    "temperature on the Rooms tab wins. Without an entry: 24 °C for bathrooms, else 20 °C.":
        "Die Norm-Innentemperatur der beheizten Räume der Kategorie, von 10 bis 30 °C. Die eigene Temperatur eines "
        "Raums auf der Registerkarte Räume hat Vorrang. Ohne Eingabe: 24 °C für Bäder, sonst 20 °C.",
    "The storey, with its index and name in the project.": "Das Geschoss, mit seiner Nummer und seinem Namen im Projekt.",
    "What touches the exterior walls of the storey's rooms where no room is behind them. By the ground level: the "
    "ground below it, outside air above it.":
        "Woran die Außenwände der Räume des Geschosses grenzen, wo kein Raum dahinter liegt. Nach der Geländehöhe: "
        "darunter Erdreich, darüber Außenluft.",
    "What is under a floor with no room below it. By the ground level: the ground when the floor is at most 0.5 m "
    "above the ground level, else outside air.":
        "Was unter einem Boden ohne Raum darunter liegt. Nach der Geländehöhe: Erdreich, wenn der Boden höchstens "
        "0,5 m über der Geländehöhe liegt, sonst Außenluft.",
    "no entry (24 °C bathrooms, else 20 °C)": "keine Eingabe (24 °C Bäder, sonst 20 °C)",
    "room category {name}": "Raumkategorie {name}",
    "(model: {name})": "(Modell: {name})",
    "as in the model: {name}": "wie im Modell: {name}",
    "suggestion: {value} °C": "Vorschlag: {value} °C",
    "new: not in the last calculation; changed: its area, volume or name changed since; type?: its type is only "
    "suggested from its name.":
        "neu: nicht in der letzten Berechnung; geändert: Fläche, Volumen oder Name haben sich seitdem geändert; Art?: "
        "die Art ist nur nach dem Namen vorgeschlagen.",
    "The storey of the zone.": "Das Geschoss des Raums.",
    "The zone number, as in the model.": "Die Raumnummer, wie im Modell.",
    "The zone name, as in the model.": "Der Raumname, wie im Modell.",
    "The zone category. Double-click to give the room another one for this calculation when the model's is wrong "
    "(the model is not changed); the room then gets the type and temperature of that category as its suggestion.":
        "Die Raumkategorie. Doppelklick gibt dem Raum für diese Berechnung eine andere, wenn die im Modell falsch ist "
        "(das Modell bleibt unverändert); der Raum bekommt dann Art und Temperatur dieser Kategorie als Vorschlag.",
    "Heated, unheated, outside or not a room. * marks a suggestion from the zone's name. Without an entry: the type "
    "stored in the zone (Write to model), else the room category's. Unheated rooms get their temperature from their "
    "heat balance.":
        "Beheizt, unbeheizt, außen oder kein Raum. * kennzeichnet einen Vorschlag nach dem Raumnamen. Ohne Eingabe: die "
        "im Raum gespeicherte Art (In Modell schreiben), sonst die der Raumkategorie. Unbeheizte Räume bekommen ihre "
        "Temperatur aus ihrer Wärmebilanz.",
    "The internal design temperature of a heated room: a list from 10 to 30 °C in 0.5 K steps. Without an entry: the "
    "temperature stored in the zone (Write to model), else the room category's, else 24 °C for bathrooms and 20 °C "
    "for other rooms. Unheated rooms get theirs from Calculate.":
        "Die Norm-Innentemperatur eines beheizten Raums: eine Liste von 10 bis 30 °C in Schritten von 0,5 K. Ohne "
        "Eingabe: die im Raum gespeicherte Temperatur (In Modell schreiben), sonst die der Raumkategorie, sonst 24 °C "
        "für Bäder und 20 °C für andere Räume. Unbeheizte Räume bekommen ihre mit Berechnen.",
    "Where θint comes from: your entry, the model (stored in the zone), the room category, a suggestion or the heat "
    "balance.":
        "Woher θint kommt: Ihre Eingabe, das Modell (im Raum gespeichert), die Raumkategorie, ein Vorschlag oder die "
        "Wärmebilanz.",
    "The minimum air change of the room, for an unheated room its air change with outside. Without an entry: the "
    "project input n_min, for an unheated room n_u.":
        "Der Mindestluftwechsel des Raums, bei einem unbeheizten Raum sein Luftwechsel mit außen. Ohne Eingabe: die "
        "Projekteingabe n_min, bei einem unbeheizten Raum n_u.",
    "The heating-up allowance of the room. Without an entry: the project input f_RH.":
        "Der Aufheizzuschlag des Raums. Ohne Eingabe: die Projekteingabe f_RH.",
    "The area of the zone outline.": "Die Fläche des Raumpolygons.",
    "The volume of the zone: Archicad's (cut by roofs and solid operations) after Calculate, else its outline times "
    "its height.":
        "Das Volumen des Raums: das von Archicad (beschnitten durch Dächer und Solid-Operationen) nach Berechnen, "
        "sonst Fläche mal Höhe.",
    "What the boundaries of the room showed, e.g. parts of the outline with no wall behind them. Every such note is "
    "also on the Model problems tab.":
        "Was die Bauteile um den Raum zeigten, etwa Teile des Raumpolygons ohne Wand dahinter. Jeder solche Hinweis "
        "steht auch auf der Registerkarte Modellprobleme.",
    "new: not in the last calculation; U?: its U-value is only suggested or missing.":
        "neu: nicht in der letzten Berechnung; U?: der U-Wert ist nur vorgeschlagen oder fehlt.",
    "Wall, window, door, curtain wall, floor or ceiling / roof.": "Wand, Fenster, Tür, Fassade, Boden oder Decke / Dach.",
    "What is behind it: outside air, the ground, or another room.":
        "Woran es grenzt: Außenluft, Erdreich oder ein anderer Raum.",
    "The composite, building material with its thickness, or library part of the elements, as named in the project; "
    "elements lying against each other (a lining, a screed) are joined with +. A layer row names its building "
    "material.":
        "Das mehrschichtige Bauteil, der Baustoff mit seiner Dicke oder das Bibliothekselement der Bauteile, wie im "
        "Projekt benannt; aneinanderliegende Bauteile (eine Vorsatzschale, ein Estrich) sind mit + verbunden. Eine "
        "Schichtzeile nennt ihren Baustoff.",
    "The thickness of the layer.": "Die Dicke der Schicht.",
    "The thermal conductivity λ of the layer's building material: from the building material in the project, or "
    "your entry (double-click: type it, or pick the λ of a building material of the project with a similar name). "
    "Your entry applies to every layer of that building material. Without either the layer has no λ.":
        "Die Wärmeleitfähigkeit λ des Baustoffs der Schicht: aus dem Baustoff im Projekt, oder Ihre Eingabe "
        "(Doppelklick: eingeben, oder das λ eines Baustoffs des Projekts mit ähnlichem Namen übernehmen). Ihre Eingabe "
        "gilt für jede Schicht dieses Baustoffs. Ohne beides hat die Schicht kein λ.",
    "The thermal resistance R = d / λ of a layer, and the sum of the layers of a construction.":
        "Der Wärmedurchlasswiderstand R = d / λ einer Schicht, und die Summe der Schichten eines Aufbaus.",
    "U = 1 / (Rsi + R + Rse), with the surface resistances of EN ISO 6946. Against the ground it is worked out per "
    "room after EN ISO 13370.":
        "U = 1 / (Rsi + R + Rse), mit den Wärmeübergangswiderständen der DIN EN ISO 6946. Gegen Erdreich wird er je "
        "Raum nach DIN EN ISO 13370 ermittelt.",
    "Your U-value of the whole construction; it wins over the layers. Double-click to enter it.":
        "Ihr U-Wert des ganzen Aufbaus; er hat Vorrang vor den Schichten. Doppelklick zum Eingeben.",
    "The U-value the calculation uses.": "Der U-Wert, den die Berechnung verwendet.",
    "Where the used U-value (or a layer's λ) comes from.": "Woher der verwendete U-Wert (oder das λ einer Schicht) kommt.",
    "The area of the construction in the rooms this tab shows.":
        "Die Fläche des Aufbaus in den Räumen, die diese Registerkarte zeigt.",
    "Missing thermal conductivities and the building materials to pick one from, layers left out, where a "
    "suggestion comes from.":
        "Fehlende Wärmeleitfähigkeiten und die Baustoffe, von denen eine übernommen werden kann, ausgelassene "
        "Schichten, woher ein Vorschlag kommt.",
    "The zone number.": "Die Raumnummer.",
    "The zone name.": "Der Raumname.",
    "The storey.": "Das Geschoss.",
    "The internal design temperature θint in °C.": "Die Norm-Innentemperatur θint in °C.",
    "The area of the room in m².": "Die Fläche des Raums in m².",
    "The transmission heat loss: the sum of the columns before it.":
        "Der Transmissionswärmeverlust: die Summe der Spalten davor.",
    "The ventilation heat loss.": "Der Lüftungswärmeverlust.",
    "The heating-up allowance: area times f_RH.": "Die Aufheizleistung: Fläche mal f_RH.",
    "The design heat load of the room: Φ_T + Φ_V + Φ_RH.": "Die Norm-Heizlast des Raums: Φ_T + Φ_V + Φ_RH.",
    "The design heat load per m² of the room. Values below 10 or above 250 W/m² are listed on the Model problems tab.":
        "Die Norm-Heizlast je m² des Raums. Werte unter 10 oder über 250 W/m² stehen auf der Registerkarte "
        "Modellprobleme.",
    "The transmission heat loss in W through the room's boundaries of this kind.":
        "Der Transmissionswärmeverlust in W durch die Bauteile dieser Art um den Raum.",
    # model problems
    "Model problems": "Modellprobleme",
    "Press Read model.": "Modell lesen drücken.",
    "Element": "Element",
    "Room or construction": "Raum oder Aufbau",
    "Problem": "Problem",
    "The kind of element the problem is at, as Archicad names it.":
        "Die Art des Elements, an dem das Problem liegt, wie Archicad sie nennt.",
    "The storey of the room.": "Das Geschoss des Raums.",
    "The room (number and name) or the construction.": "Der Raum (Nummer und Name) oder der Aufbau.",
    "What looks wrong or could not be calculated, and what to check in the model.":
        "Was falsch aussieht oder nicht berechnet werden konnte, und was im Modell zu prüfen ist.",
    "{count} model problem(s): see the Model problems tab. ":
        "{count} Modellproblem(e): siehe Registerkarte Modellprobleme. ",
    "no wall found along the zone outline: do the walls reach the zone, and does the view show them?":
        "keine Wand entlang des Raumpolygons gefunden: reichen die Wände an den Raum, und zeigt die Ansicht sie?",
    "the terrain ({ground} m) lies above the roof of the room ({top} m): check the terrain mesh, or whether the "
    "room's storey is right":
        "das Gelände ({ground} m) liegt über der Oberkante des Raums ({top} m): das Netz (Gelände) prüfen, oder ob das "
        "Geschoss des Raums stimmt",
    "the zone is only {height} m high: check its height": "der Raum ist nur {height} m hoch: seine Höhe prüfen",
    "no U-value: it is left out of the calculation": "kein U-Wert: bleibt in der Berechnung unberücksichtigt",
    "the suggested U-value {u} is used": "der vorgeschlagene U-Wert {u} wird verwendet",
    "no element found: the zone has no wall, slab or roof here":
        "kein Bauteil gefunden: der Raum hat hier keine Wand, Decke und kein Dach",
    "{count} problem(s). Double-click one to select its elements in Archicad, fix them in the model and press Read "
    "model again.":
        "{count} Problem(e). Doppelklick auf eines wählt seine Elemente in Archicad aus; im Modell beheben und erneut "
        "Modell lesen drücken.",
    "No problems found.": "Keine Probleme gefunden.",
    "implausible design heat load of {value} W/m² (usual: {low} to {high}): check its boundaries (Boundaries sheet "
    "of the export) and inputs":
        "unplausible Norm-Heizlast von {value} W/m² (üblich: {low} bis {high}): Bauteilflächen (Blatt Bauteilflächen "
        "des Exports) und Eingaben prüfen",
    # layers
    "double-click λ to pick it from a similar building material ({candidates}) or to enter it":
        "Doppelklick auf λ, um es von einem ähnlichen Baustoff zu übernehmen ({candidates}) oder einzugeben",
    "λ of {name}: {value}": "λ von {name}: {value}",
    "Enter a value...": "Wert eingeben...",
    "No entry": "Keine Eingabe",
    "no similar building material in the project; enter λ from the manufacturer's data sheet (the tables of DIN "
    "4108-4 and EN ISO 10456 are copyrighted and not built in)":
        "kein ähnlicher Baustoff im Projekt; λ aus dem Datenblatt des Herstellers eingeben (die Tabellen der DIN "
        "4108-4 und DIN EN ISO 10456 sind urheberrechtlich geschützt und nicht enthalten)",
    "R from the building materials, with your λ for some layers": "R aus den Baustoffen, mit Ihrem λ für einige Schichten",
    "A thermal conductivity must be a positive number, or nothing.":
        "Eine Wärmeleitfähigkeit muss eine positive Zahl sein, oder leer.",
    "No element of the model belongs to this construction.": "Kein Bauteil des Modells gehört zu diesem Aufbau.",
    "Selected {count} element(s) in Archicad.": "{count} Element(e) in Archicad ausgewählt.",
    "θint of the zone category {name}": "θint der Raumkategorie {name}",
    "Zone category of the room {room}": "Raumkategorie des Raums {room}",
    "λ of the building material {name}": "λ des Baustoffs {name}",
    # U-values read per element
    "U-values of windows, doors and curtain walls read per element from a property":
        "U-Werte von Fenstern, Türen und Fassaden je Bauteil aus einer Eigenschaft",
    "Reading the U-values of the windows, doors and curtain walls...":
        "U-Werte der Fenster, Türen und Fassaden werden gelesen...",
    "{part}: {count} of {total} have a U-value in {property}; the others fall back to your entry for their library "
    "part (or for all curtain walls), else the suggestion (U?).":
        "{part}: {count} von {total} haben einen U-Wert in {property}; die übrigen nehmen Ihre Eingabe für ihr "
        "Bibliothekselement (oder für alle Fassaden), sonst den Vorschlag (U?).",
    "{part}: {property} found by its name.": "{part}: {property} über den Namen gefunden.",
    "{part}: no property is named {names}; close: {labels}. Pick one if it holds the U-value.":
        "{part}: keine Eigenschaft heißt {names}; ähnlich: {labels}. Eine wählen, wenn sie den U-Wert enthält.",
    "{part}: no single property named {names} is clearly for it ({labels}); pick the one to read.":
        "{part}: keine einzelne Eigenschaft namens {names} gehört eindeutig dazu ({labels}); die zu lesende wählen.",
    "{part}: this project has no property named {names}; no U-values are read. Pick a property if one holds them.":
        "{part}: dieses Projekt hat keine Eigenschaft namens {names}; es werden keine U-Werte gelesen. Eine "
        "Eigenschaft wählen, wenn eine sie enthält.",
    "Pick a number or text property to read each element's U-value from; leave it empty to use one value per library "
    "part (curtain walls: one value).":
        "Eine Zahl- oder Texteigenschaft wählen, aus der der U-Wert jedes Bauteils gelesen wird; leer lassen für einen "
        "Wert je Bibliothekselement (Fassaden: ein Wert).",
    "property {name}": "Eigenschaft {name}",
    "no value in {name}": "kein Wert in {name}",
    "U-value of each {part} from the property": "U-Wert je {part} aus der Eigenschaft",
    "found by its name with ResolveNames": "über den Namen mit ResolveNames gefunden",
}


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    LANGUAGE = pick_language()
    RoomHeatLoad().run()
