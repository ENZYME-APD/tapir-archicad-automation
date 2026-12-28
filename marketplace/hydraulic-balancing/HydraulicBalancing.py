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
Hydraulic Balancing

The settings of an existing hot-water heating system, from the heat load of its rooms and the radiators
in the model, after the method B of hydraulic balancing (the room-by-room method of the German trade rule
for existing heating systems), in its simplified variant:

1. The heat load of a room (for example what Room Heat Load wrote into a zone property) is split over the
   room's radiators in proportion to their standard outputs at 75/65/20 °C; a radiator with a design output (an
   engineer's value) carries that instead.
2. For every radiator the lowest flow temperature that covers its share at the design temperature drop.
   The highest of them is the flow temperature of the system, at most the highest the heat generator gives;
   its radiator is the critical one. A radiator that needs more than the heat generator gives is undersized:
   the system then runs at the heat generator's highest, and the heat its room still misses is reported.
3. At that flow temperature every other radiator gets its own (larger) temperature drop, and from it its
   flow: load / (c · Δθ).
4. The pipe lengths are assumed from the positions (a rectilinear path from the pump, along each riser),
   with a pressure loss per metre and an allowance for the fittings. The path with the highest loss sets
   the pump head; every valve throttles the rest, which gives its pressure drop, its kv and, with the
   valve's data, its presetting. A riser balancing valve or differential pressure controller throttles the
   difference between the risers.

Every value says where it came from: the model, your entry, physically derived, a suggested default. Your
entries are saved per project in Documents/Tapir/HydraulicBalancing, and in the model when you pick
properties for them. Nothing in the model changes unless you press "Write to model".

"python HydraulicBalancing.py --self-test" checks the numbers with a made-up model, without Archicad.

A planning aid, not a certified calculation.
"""

import hashlib
import json
import math
import re
import sys
import time
import tkinter as tk
import webbrowser
from pathlib import Path
from tkinter import filedialog, ttk
from tkinter import font as tkfont

try:
    from utilities.archicad import ArchicadError, get_details_of_elements, run_command, run_tapir, select_elements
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


SCRIPT_NAME = "Hydraulic Balancing"
SCRIPT_VERSION = "1.0.0"
EPSILON = 1e-6

LANGUAGE = "en"
GERMAN_LANGUAGE_CODES = ("GER", "AUT", "CHE")


def _(text: str, **values) -> str:
    """ The text in the language of the running Archicad (German or English), with its {placeholders} filled. """
    if LANGUAGE == "de":
        text = GERMAN.get(text, text)
    return text.format(**values) if values else text


# ---- physics ----

REFERENCE = (75.0, 65.0, 20.0)  # °C: flow, return and room temperature of the standard output (EN 442)
DT_LN_REFERENCE = (REFERENCE[0] - REFERENCE[1]) / math.log((REFERENCE[0] - REFERENCE[2]) / (REFERENCE[1] - REFERENCE[2]))
WATER = 1.163               # Wh/(l K): heat capacity of water per litre, 4.19 kJ/(kg K) at about 1 kg/l
GRAVITY = 9.81              # kPa per metre of water column (1000 kg/m3 x 9.81 m/s2)
HEIGHT_EXPONENT = 0.8       # the output of a panel radiator grows with its height about as h^0.8
NICHE = 0.6                 # m: a radiator this close to a room's outline belongs to it (niches, in front of it)
RISER_TOLERANCE = 0.8       # m: radiators on different storeys this close in plan are suggested as one riser
NOISE_LIMIT = 20.0          # kPa: above this across a thermostatic valve it may whistle
# an undersized radiator that leaves at most this share of its load uncovered, or needs at most this much more than
# the heat generator gives, is a note (marginal), not an error
MARGINAL_SHARE = 0.02
MARGINAL_KELVIN = 0.5
UNDER = ("undersized", "marginal")
SELF_TEST = "--self-test" in sys.argv

# the panel radiator types and a typical output per metre, 600 mm high, at 75/65/20 °C
PANEL_OUTPUT = {"10": 620.0, "11": 1000.0, "20": 1080.0, "21": 1320.0, "22": 1650.0, "33": 2350.0}
PANEL_PATTERN = re.compile(r"(?:^|[^0-9])(10|11|20|21|22|33)(?:[^0-9]|$)")
TYPE_WORD_PATTERN = re.compile(r"(?:\b|_)(?:type?|t|p?hk)[\s._-]*$", re.IGNORECASE)  # "Typ 22", "PHK 22", "T22"
# "o\u0308" is ö as macOS may write it in a file name; not every "Heizk...": a Heizkessel is a boiler
RADIATOR_WORD = r"(?:heizk(?:ö|oe|o\u0308?)rper|\bradiator(?:en|s)?|\bp?hk\b|\brhk\b)"
RADIATOR_PATTERN = re.compile(r"heizk(?:ö|oe|o\u0308?)rper|heizk\b|radiat|heizfl|konvekt|convector|\bhk\b|\bphk\b|\brhk\b|"
                              r"(?<!water)(?<!water[\s_-])heater", re.IGNORECASE)
# a part of a radiator, not the radiator: its valve, thermostat, connection, niche or cover. "Ventilheizkörper",
# "Heizkörper Ventilkompakt" and "radiator with valve" are radiators.
RADIATOR_PART_PATTERN = re.compile(
    RADIATOR_WORD + r"[\s_-]*(?:(?!with\b|mit\b|and\b|und\b|incl|inkl)\w+[\s_-]+)?"
                    r"(?:thermostat|regulier|absperr|r(?:ü|ue)cklauf|eck|durchgangs)*[\s_-]*"
                    r"(?:(?:ventil|valve)(?!at|[\s_-]*[ck]ompa[ck]t)|verschraubung|thermosta|lockshield)"
    r"|" + RADIATOR_WORD + r"-?(?:anschlu(?:ss|ß)|nische|verkleidung|konsole|halter)"
    r"|" + RADIATOR_WORD + r"[\s_-]+(?:connection|connector|niche|cover|bracket)\b"
    r"|^thermostat\w*[\s_-]*(?:ventil|valve|kopf|head)"
    r"|(?:ventil|valve|thermostat|kopf|head|verschraubung)\s+(?:f(?:ü|ue)r|for)\s.*" + RADIATOR_WORD, re.IGNORECASE)
PUMP_PATTERN = re.compile(r"pump|pumpe", re.IGNORECASE)
PIPE_PATTERN = re.compile(r"rohr|pipe|bogen|elbow|t-st|\btee\b|reduz|transition|muffe|fitting", re.IGNORECASE)
# the names of the MEP systems of a heating's flow and return (Archicad's German and English templates and usual names)
FLOW_SYSTEM_PATTERN = re.compile(r"vorlauf|\bvl\b|\bhvl\b|heizungsvorlauf|flow|supply", re.IGNORECASE)
RETURN_SYSTEM_PATTERN = re.compile(r"r(?:ü|ue)cklauf|\brl\b|\bhrl\b|return", re.IGNORECASE)
GENERATOR_PATTERN = re.compile(r"kessel|boiler|w(?:ä|ae)rmeerzeuger|therme\b|pufferspeicher|speicher|storage tank|"
                               r"buffer tank|w(?:ä|ae)rmepumpe|heat pump", re.IGNORECASE)
HEATING_SYSTEM_PATTERN =re.compile(r"heiz|heating|hzg|warmwasserheizung", re.IGNORECASE)
BUILT_IN = ("StaticBuiltIn", "DynamicBuiltIn")


def suggested_role(part: str) -> str:
    """ What a library part is, by its name: "radiator", "pump" or "none". """
    if RADIATOR_PATTERN.search(part) and not RADIATOR_PART_PATTERN.search(part):
        return "radiator"
    return "pump" if PUMP_PATTERN.search(part) else "none"


def panel_type(name: str, library_part: bool = False) -> str | None:
    """ The panel radiator type (10, 11, 20, 21, 22, 33) a name holds. The number at the end of a library part's
    name is no type unless the name says so ("Typ 22"): the parts of older Archicad libraries end with the version of
    their library, so "Radiator 22" may be the radiator of Archicad 22. """
    match = PANEL_PATTERN.search(name)
    if match and library_part and not name[match.end(1):].strip() and \
            not TYPE_WORD_PATTERN.search(name[:match.start(1)]):
        return None
    return match.group(1) if match else None


def stacked(radiators: list[dict]) -> list[list[dict]]:
    """ The radiators of a pump on different storeys standing over each other, stack by stack from left to right. """
    parent = {r["guid"]: r["guid"] for r in radiators}

    def root(g):
        while parent[g] != g:
            parent[g] = parent[parent[g]]
            g = parent[g]
        return g

    for i, a in enumerate(radiators):
        for b in radiators[i + 1:]:
            if a["pump"] == b["pump"] and a["floor"] != b["floor"] and \
                    math.hypot(a["x"] - b["x"], a["y"] - b["y"]) <= RISER_TOLERANCE:
                parent[root(a["guid"])] = root(b["guid"])
    groups: dict[str, list[dict]] = {}
    for r in radiators:
        groups.setdefault(root(r["guid"]), []).append(r)
    stacks = [g for g in groups.values() if len({r["floor"] for r in g}) > 1]
    stacks.sort(key=lambda g: (g[0]["pump"], round(min(r["x"] for r in g), 1), round(min(r["y"] for r in g), 1)))
    return stacks


def number_risers(stacks: list[list[dict]], saved: dict[str, dict], present, is_free) -> list[str]:
    """ The number of each suggested riser, as a text. A riser keeps the number, and with it the settings, it has in
    saved ({number: {"members": radiator GUIDs, "x", "y", "balancing"}}): it is known by its radiators, else by its
    place. Only a new riser takes a new number, so one added on the left renumbers no other. saved is brought up to
    date. present: the GUIDs the model read holds; is_free(number): whether no riser of yours has that name. """
    pairs = []
    places = [(sum(r["x"] for r in stack) / len(stack), sum(r["y"] for r in stack) / len(stack)) for stack in stacks]
    for index, stack in enumerate(stacks):
        members = {r["guid"] for r in stack}
        for number, riser in saved.items():
            shared = len(members & set(riser["members"]))
            distance = math.dist(places[index], (riser["x"], riser["y"]))
            if shared or distance <= RISER_TOLERANCE:
                pairs.append((-shared, distance, index, number))
    found: dict[int, str] = {}
    for _shared, _distance, index, number in sorted(pairs):
        if index not in found and number not in found.values():
            found[index] = number
    # a riser that is none any more and has no setting frees its number; one the model read does not hold stays
    # (another circuit, when only a selection is read)
    for number in [n for n in saved if n not in found.values()]:
        if saved[number].get("balancing", "none") == "none" and any(g in present for g in saved[number]["members"]):
            del saved[number]
    numbers = []
    for index, stack in enumerate(stacks):
        number = found.get(index)
        riser = saved[number] if number else {}
        if number is None or not is_free(number):
            saved.pop(number, None)
            free = 1
            while str(free) in saved or str(free) in found.values() or not is_free(str(free)):
                free += 1
            number = str(free)
        members = [r["guid"] for r in stack]
        members += [g for g in riser.get("members", []) if g not in members and g not in present]
        saved[number] = {**riser, "members": members, "x": places[index][0], "y": places[index][1]}
        numbers.append(number)
    return numbers


def needed_lmtd(load: float, standard: float, exponent: float) -> float:
    """ The logarithmic mean temperature difference at which a radiator of the standard output gives the load. """
    return DT_LN_REFERENCE * (load / standard) ** (1.0 / exponent)


def flow_temperature(lmtd: float, spread: float, room: float) -> float:
    """ The flow temperature at which a radiator gives its output at the logarithmic mean temperature difference
    lmtd with the temperature drop spread: lmtd = spread / ln((θF - θi) / (θF - spread - θi)). """
    ratio = spread / lmtd
    if ratio > 50.0:  # a radiator far larger than its load: the return is at the room temperature
        return room + spread
    e = math.exp(ratio)
    return room + spread * e / (e - 1.0)


def spread_at(lmtd: float, excess: float) -> float | None:
    """ The temperature drop at which a radiator with the flow temperature excess (θF - θi) over the room reaches
    the logarithmic mean temperature difference lmtd; None when even the smallest drop cannot reach it. """
    if lmtd >= excess - EPSILON:
        return None
    low, high = 0.0, excess
    for _step in range(100):
        middle = 0.5 * (low + high)
        if middle <= EPSILON:
            low = middle
            continue
        value = middle / math.log(excess / (excess - middle)) if middle < excess else 0.0
        if value > lmtd:
            low = middle
        else:
            high = middle
    return 0.5 * (low + high)


def kv_of(flow_m3h: float, dp_kpa: float) -> float | None:
    """ kv in m3/h at 1 bar from the flow and the pressure drop. """
    if dp_kpa <= EPSILON:
        return None
    return flow_m3h / math.sqrt(dp_kpa / 100.0)


def parse_settings(text: str) -> list[tuple[float, float]]:
    """ "1=0.05; 2=0.09; N=0.6" (setting = kv) as a list sorted by kv. """
    pairs = []
    for part in re.split(r"[;\n]+", text or ""):
        if "=" not in part:
            continue
        setting, kv = part.split("=", 1)
        s, k = parse_number(setting), parse_number(kv)
        if s is not None and k is not None and k > 0:
            pairs.append((s, k))
        elif setting.strip() and k is not None and k > 0:
            pairs.append((setting.strip(), k))
    return sorted(pairs, key=lambda p: p[1])


def presetting_of(kv: float, settings: list[tuple]) -> tuple[str, str]:
    """ The presetting for kv by the valve's kv per setting: interpolated between two numbered settings, or the
    nearest named one. The second value is "" or "below"/"above" when kv lies outside the valve's range. """
    if not settings:
        return "", ""
    if kv < settings[0][1]:
        return str(settings[0][0]), "below"
    if kv > settings[-1][1]:
        return str(settings[-1][0]), "above"
    for (s0, k0), (s1, k1) in zip(settings, settings[1:]):
        if k0 <= kv <= k1:
            if isinstance(s0, (int, float)) and isinstance(s1, (int, float)) and k1 > k0:
                return f"{s0 + (s1 - s0) * (kv - k0) / (k1 - k0):.1f}", ""
            return str(s0 if kv - k0 <= k1 - kv else s1), ""
    return str(settings[-1][0]), ""


def standard_output(kind: str, value: float, length: float, height: float, reference_height: float,
                    section_width: float) -> float | None:
    """ The standard output at 75/65/20 °C of a radiator from the value of its type: per metre at a reference
    height (scaled with the height), or per section. """
    if value is None or value <= 0 or length <= EPSILON:
        return None
    if kind == "section":
        if section_width is None or section_width <= EPSILON:
            return None
        return value * max(1, round(length / section_width))
    factor = (height / reference_height) ** HEIGHT_EXPONENT if height > EPSILON and reference_height > EPSILON else 1.0
    return value * length * factor


def balance(radiators: list[dict], rooms: dict[str, dict], pumps: dict[str, dict], risers: dict[str, dict],
            series: dict[str, dict], p: dict) -> dict:
    """ Hydraulic balancing, simplified variant, without Archicad.

    radiators: {"key", "room", "standard" W, "exponent", "pump", "riser" ("" for none), "x", "y", "z", "series",
                "design" W or None (its design output, which replaces its share of the room load),
                "theta" °C or None (its own design room temperature, which replaces the room's)}
    rooms: room key -> {"load" W, "theta" °C}
    pumps: name -> {"x", "y", "z"}
    risers: (pump, riser) as "pump/riser" -> {"balancing": "none" | "valve" | "controller"}
    series: name -> {"kind": "presettable" | "flowLimiting", "settings": [(setting, kv)], "minDp" kPa}
    p: spread K, maxFlow °C (None: no limit), pipeR Pa/m, fittings share, valveMin kPa, radiatorLoss kPa, riserValveMin kPa, controllerSet kPa,
       controllerMin kPa, generatorLoss kPa
    """
    rows = {}
    by_room: dict[str, list[dict]] = {}
    for r in radiators:
        by_room.setdefault(r["room"], []).append(r)
    for room_key, members in by_room.items():
        room = rooms[room_key]
        # a radiator with a design output (an engineer's value) carries exactly that; the rest of the room's load
        # is split over the others by their standard outputs
        designed = [r for r in members if r.get("design") is not None]
        others = [r for r in members if r.get("design") is None]
        rest = max(0.0, room["load"] - sum(r["design"] for r in designed))
        total = sum(r["standard"] for r in others)
        for r in members:
            if r.get("design") is not None:
                share = r["design"]
            else:
                share = rest * r["standard"] / total if total > EPSILON else 0.0
            theta = r["theta"] if r.get("theta") is not None else room["theta"]
            rows[r["key"]] = {"key": r["key"], "room": room_key, "theta": theta, "standard": r["standard"],
                              "share": share, "exponent": r["exponent"], "design": r.get("design") is not None,
                              "ownTheta": r.get("theta") is not None, "flags": []}
    # 2. the flow temperature each radiator needs at the design drop, and the system's: the highest of them, at most
    # what the heat generator gives (maxFlow). A radiator that needs more is undersized: no room may stay colder than
    # it has to, so the system runs at the heat generator's highest. enough: what the other radiators would need.
    spread = p["spread"]
    limit = p.get("maxFlow")
    critical = enough = None
    for row in rows.values():
        if row["share"] <= EPSILON:
            row["lmtd"] = 0.0
            row["needed"] = row["theta"]
            continue
        row["lmtd"] = needed_lmtd(row["share"], row["standard"], row["exponent"])
        row["needed"] = flow_temperature(row["lmtd"], spread, row["theta"])
        if critical is None or row["needed"] > rows[critical]["needed"]:
            critical = row["key"]
        if limit is not None and row["needed"] > limit + EPSILON:
            row["flags"].append("undersized")
        elif enough is None or row["needed"] > enough:
            enough = row["needed"]
    limited = critical is not None and "undersized" in rows[critical]["flags"]
    system = limit if limited else enough
    # 3. the drop and flow of every radiator at the system's flow temperature
    for row in rows.values():
        row["uncovered"] = 0.0
        if system is None or row["share"] <= EPSILON:
            row.update(spread=None, flowTemp=system, returnTemp=None, flow=0.0)
            continue
        if "undersized" in row["flags"]:
            # fully open at the design drop, it gives what it can at the heat generator's highest flow temperature
            excess = system - row["theta"]
            given = 0.0
            if excess > spread + EPSILON:
                lmtd = spread / math.log(excess / (excess - spread))
                given = min(row["share"], row["standard"] * (lmtd / DT_LN_REFERENCE) ** row["exponent"])
            row["uncovered"] = row["share"] - given
            if row["uncovered"] <= MARGINAL_SHARE * row["share"] or row["needed"] - limit <= MARGINAL_KELVIN:
                row["flags"][row["flags"].index("undersized")] = "marginal"
            if given <= EPSILON:
                row.update(spread=None, flowTemp=system, returnTemp=None, flow=0.0)
            else:
                row.update(spread=spread, flowTemp=system, returnTemp=system - spread, flow=given / (WATER * spread))
            continue
        drop = spread if row["key"] == critical else spread_at(row["lmtd"], system - row["theta"])
        if drop is None:
            row["flags"].append("cannot")
            row["uncovered"] = row["share"]
            row.update(spread=None, flowTemp=system, returnTemp=None, flow=0.0)
            continue
        row.update(spread=drop, flowTemp=system, returnTemp=system - drop, flow=row["share"] / (WATER * drop))
    drops = sorted(r["spread"] for r in rows.values() if r.get("spread") and not set(UNDER) & set(r["flags"]))
    median = drops[len(drops) // 2] if drops else None
    for row in rows.values():
        if row.get("spread") is None or median is None or set(UNDER) & set(row["flags"]):
            continue
        if row["spread"] < 0.6 * median:
            row["flags"].append("small")
        if row["spread"] > 0.85 * (system - row["theta"]):
            row["flags"].append("large")
    # 4. pressure losses along assumed paths
    per_metre = p["pipeR"] / 1000.0 * (1.0 + p["fittings"])  # kPa per metre of one way, flow and return doubled below

    def path_loss(length: float) -> float:
        return 2.0 * length * per_metre

    groups: dict[str, list[dict]] = {}
    for r in radiators:
        key = f"{r['pump']}/{r['riser']}" if r["riser"] else f"{r['pump']}/#{r['key']}"
        groups.setdefault(key, []).append(r)
    riser_rows = {}
    for key, members in groups.items():
        pump = pumps[members[0]["pump"]]
        x = sum(m["x"] for m in members) / len(members)
        y = sum(m["y"] for m in members) / len(members)
        main = abs(x - pump["x"]) + abs(y - pump["y"])
        named = bool(members[0]["riser"])
        balancing = (risers.get(key) or {}).get("balancing", "none") if named else "none"
        need = 0.0
        for m in members:
            row = rows[m["key"]]
            branch = abs(m["z"] - pump["z"]) + abs(m["x"] - x) + abs(m["y"] - y)
            s = series.get(m.get("series") or "")
            minimum = s["minDp"] if s and s["kind"] == "flowLimiting" and s.get("minDp") is not None else p["valveMin"]
            row.update(length=main + branch, branchLoss=path_loss(branch), mainLoss=path_loss(main), valveMinimum=minimum,
                       pump=m["pump"], riser=m["riser"], group=key, series=m.get("series") or "")
            need = max(need, row["branchLoss"] + p["radiatorLoss"] + minimum)
        if balancing == "valve":
            setpoint = None
            required = path_loss(main) + need + p["riserValveMin"]
        elif balancing == "controller":
            setpoint = max(p["controllerSet"], need)
            required = path_loss(main) + setpoint + p["controllerMin"]
        else:
            setpoint = None
            required = path_loss(main) + need
        riser_rows[key] = {"key": key, "pump": members[0]["pump"], "riser": members[0]["riser"], "named": named,
                           "balancing": balancing, "need": need, "setpoint": setpoint, "required": required,
                           "mainLength": main, "mainLoss": path_loss(main),
                           "flow": sum(rows[m["key"]]["flow"] for m in members), "count": len(members),
                           "raised": balancing == "controller" and need > p["controllerSet"] + EPSILON}
    pump_rows = {}
    for name in pumps:
        members = [g for g in riser_rows.values() if g["pump"] == name]
        if not members:
            continue
        head = max(g["required"] for g in members) + p["generatorLoss"]
        pump_rows[name] = {"name": name, "head": head, "headM": head / GRAVITY,
                           "flow": sum(g["flow"] for g in members) / 1000.0,
                           "count": sum(g["count"] for g in members)}
    for g in riser_rows.values():
        available = pump_rows[g["pump"]]["head"] - p["generatorLoss"] - g["mainLoss"]
        if g["balancing"] == "valve":
            g["throttle"] = available - g["need"]
            inner = g["need"]
        elif g["balancing"] == "controller":
            g["throttle"] = available - g["setpoint"]
            inner = g["setpoint"]
        else:
            g["throttle"] = None
            inner = available
        g["available"] = available
        g["kv"] = kv_of(g["flow"] / 1000.0, g["throttle"]) if g["throttle"] is not None else None
        for row in rows.values():
            if row.get("group") != g["key"]:
                continue
            row["valveDp"] = inner - row["branchLoss"] - p["radiatorLoss"]
            row["pathLoss"] = row["mainLoss"] + row["branchLoss"] + p["radiatorLoss"]
            row["kv"] = kv_of(row["flow"] / 1000.0, row["valveDp"]) if row["flow"] > EPSILON else None
            s = series.get(row["series"])
            row["presetting"], row["range"] = "", ""
            if s and s["kind"] == "flowLimiting":
                row["presetting"] = f"{row['flow']:.0f} l/h"
            elif s and row["kv"] is not None:
                row["presetting"], row["range"] = presetting_of(row["kv"], s["settings"])
                if row["valveDp"] > NOISE_LIMIT:
                    row["flags"].append("noise")
            elif row["kv"] is not None and row["valveDp"] > NOISE_LIMIT:
                row["flags"].append("noise")
    return {"rows": rows, "risers": riser_rows, "pumps": pump_rows, "flowTemperature": system, "critical": critical,
            "limited": limited, "enough": enough, "medianSpread": median}


# ---- numbers and files ----

def parse_number(text) -> float | None:
    if text is None:
        return None
    if isinstance(text, (int, float)) and not isinstance(text, bool):
        return float(text) if math.isfinite(text) else None
    try:
        value = float(str(text).strip().replace(",", "."))
    except ValueError:
        return None
    return value if math.isfinite(value) else None


def cell(value: float | None, digits: int = 0):
    """ A number for a cell of the export, rounded to digits; an empty cell when there is none. """
    if value is None or isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value):
        return ""
    return round(value) if digits == 0 else round(value, digits)


def fmt(value: float | None, digits: int = 0) -> str:
    if value is None:
        return ""
    text = f"{value:.{digits}f}"
    return text.replace(".", ",") if LANGUAGE == "de" else text


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


GLOBAL_SETTINGS = settings_folder() / "HydraulicBalancing.json"


# ---- plan geometry ----

def read_ring(coordinates) -> list[tuple[float, float]]:
    points = [(float(p["x"]), float(p["y"])) for p in coordinates or [] if isinstance(p, dict) and "x" in p and "y" in p]
    if len(points) > 1 and math.dist(points[0], points[-1]) < EPSILON:
        points.pop()
    return points


def ring_area(ring) -> float:
    return 0.5 * abs(sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(ring, ring[1:] + ring[:1])))


def in_ring(point, ring) -> bool:
    x, y = point
    inside = False
    for (x0, y0), (x1, y1) in zip(ring, ring[1:] + ring[:1]):
        if (y0 > y) != (y1 > y) and x < x0 + (y - y0) * (x1 - x0) / (y1 - y0):
            inside = not inside
    return inside


def ring_distance(point, ring) -> float:
    best = math.inf
    px, py = point
    for (x0, y0), (x1, y1) in zip(ring, ring[1:] + ring[:1]):
        dx, dy = x1 - x0, y1 - y0
        length = dx * dx + dy * dy
        t = 0.0 if length < EPSILON else max(0.0, min(1.0, ((px - x0) * dx + (py - y0) * dy) / length))
        best = min(best, math.hypot(px - x0 - t * dx, py - y0 - t * dy))
    return best


def near_box(point, zone: dict, margin: float = 0.0) -> bool:
    x0, y0, x1, y1 = zone["box"]
    return x0 - margin <= point[0] <= x1 + margin and y0 - margin <= point[1] <= y1 + margin


def in_zone(point, zone: dict) -> bool:
    if not near_box(point, zone):
        return False
    return in_ring(point, zone["outline"]) and not any(in_ring(point, h) for h in zone["holes"])


def inner_point(zone: dict) -> tuple[float, float]:
    """ A point inside the zone: its stamp when it lies inside, else the middle of its outline points. """
    stamp = zone.get("stamp")
    if stamp and in_zone(stamp, zone):
        return stamp
    ring = zone["outline"]
    middle = (sum(x for x, _y in ring) / len(ring), sum(y for _x, y in ring) / len(ring))
    return middle


class Stopped(Exception):
    pass


# ---- what the window offers ----

SOURCES = {
    "model": "from the model",
    "entry": "your entry",
    "derived": "physically derived",
    "suggested": "suggested default",
    "assumed": "assumed",
    "missing": "missing",
}

PARAMETERS = [
    {"key": "spread", "label": "Temperature drop at the critical radiator", "unit": "K", "default": 15.0,
     "kind": "suggested", "ref": "trade rule: 10-20 K for standard systems, 8-10 K with a heat pump"},
    {"key": "roomTemperature", "label": "Room temperature where the model has none", "unit": "°C", "default": 20.0,
     "kind": "suggested", "ref": "commonly used design room temperature; bathrooms 24 °C"},
    {"key": "maxFlow", "label": "Highest flow temperature the heat generator gives", "unit": "°C", "default": 75.0,
     "kind": "suggested", "ref": "rough estimate: enter the heat generator's limit (about 55 °C for a heat pump)"},
    {"key": "exponent", "label": "Radiator exponent n where the type has none", "unit": "", "default": 1.3,
     "kind": "suggested", "ref": "about 1.3 for panel and sectional radiators (EN 442 test data)"},
    {"key": "pipeR", "label": "Pipe friction per metre (simplified variant)", "unit": "Pa/m", "default": 100.0,
     "kind": "suggested", "ref": "rough estimate: existing pipes are often sized for 50-150 Pa/m"},
    {"key": "fittings", "label": "Fittings as a share of the pipe friction", "unit": "", "default": 0.3,
     "kind": "suggested", "ref": "rough estimate: enter your value"},
    {"key": "valveMin", "label": "Pressure drop across a thermostatic valve on the critical path", "unit": "kPa",
     "default": 5.0, "kind": "suggested", "ref": "trade rule: 5-10 kPa across a thermostatic valve"},
    {"key": "radiatorLoss", "label": "Pressure loss of a radiator and its connection", "unit": "kPa", "default": 0.5,
     "kind": "suggested", "ref": "rough estimate: enter your value"},
    {"key": "riserValveMin", "label": "Pressure drop across a riser balancing valve on the critical path",
     "unit": "kPa", "default": 3.0, "kind": "suggested", "ref": "rough estimate: enough to measure the flow"},
    {"key": "controllerSet", "label": "Set point of a riser differential pressure controller", "unit": "kPa",
     "default": 15.0, "kind": "suggested", "ref": "trade rule: about 15 kPa at a riser differential pressure controller"},
    {"key": "controllerMin", "label": "Pressure drop of the controller itself", "unit": "kPa", "default": 0.0,
     "kind": "suggested", "ref": "enter it from the controller's data sheet; 0 leaves it out"},
    {"key": "generatorLoss", "label": "Pressure loss of the heat generator and boiler room", "unit": "kPa",
     "default": 0.0, "kind": "suggested", "ref": "enter it; 0 leaves the heat generator and boiler room out"},
    {"key": "minGeneratorFlow", "label": "Minimum flow of the heat generator", "unit": "m³/h", "default": None,
     "kind": "suggested", "ref": "from the heat generator's data sheet; empty: not checked"},
]
PARAMETER_BY_KEY = {p["key"]: p for p in PARAMETERS}

DOCUMENTATION = [
    {"key": "externalTemperature", "label": "Design external temperature", "unit": "°C"},
    {"key": "generatorOutput", "label": "Output set on the heat generator", "unit": "kW"},
    {"key": "heatingCurve", "label": "Controller setting (heating curve)", "unit": ""},
    {"key": "preCharge", "label": "Expansion vessel: pre-charge pressure", "unit": "bar"},
    {"key": "fillPressure", "label": "Expansion vessel: fill pressure", "unit": "bar"},
    {"key": "finalPressure", "label": "Expansion vessel: final pressure", "unit": "bar"},
    {"key": "builtInPump", "label": "Residual head of a pump built into the heat generator", "unit": "kPa"},
    {"key": "heatLoadDate", "label": "State and date of the heat load (e.g. after the renovation)", "unit": ""},
    {"key": "radiatorDate", "label": "State and date of the radiators (e.g. existing)", "unit": ""},
]

LANGUAGES = {"auto": "Automatic (Archicad's language)", "en": "English", "de": "Deutsch"}
ROLES = {"radiator": "Radiator", "pump": "Pump", "none": "–"}
CATEGORY_USES = {"room": "Room", "ignore": "Not a room: ignored"}
HEATING = {"radiators": "Radiators", "other": "Underfloor or other heating (listed, not calculated)",
           "none": "Unheated"}
KINDS = {"radiator": "Radiator", "underfloor": "Underfloor heating loop (listed, not calculated)",
         "singlePipe": "Single-pipe system (listed, not calculated)", "ignore": "Ignored (defective, removed)"}
MEP_TYPES = {"RoutingElement": "Pipe route", "RigidSegment": "Pipe segment", "Elbow": "Elbow", "Transition": "Transition",
             "Branch": "Branch", "Terminal": "MEP terminal", "Accessory": "Valve or accessory",
             "Equipment": "Pump or heat generator (MEP equipment)", "Fitting": "Fitting",
             "FlexibleSegment": "Flexible segment"}
BALANCING = {"none": "None", "valve": "Riser balancing valve", "controller": "Differential pressure controller"}
VALVE_KINDS = {"presettable": "Presettable thermostatic valve", "flowLimiting": "Automatic flow limitation"}
BASES = {"metre": "per metre at a height", "section": "per section"}
PROPERTY_ROLES = [
    ("load", "Heat load of a room (W)", "zones"),
    ("theta", "Room temperature (°C)", "zones"),
    ("type", "Radiator type", "radiators"),
    ("standard", "Radiator standard output at 75/65/20 °C (W)", "radiators"),
    ("design", "Radiator design output (W): replaces its share of the room load", "radiators"),
    ("designTheta", "Radiator design room temperature (°C): replaces the room's", "radiators"),
    ("series", "Valve series", "radiators"),
    ("riser", "Riser", "radiators"),
]
WRITE_TARGETS = [
    ("share", "Heat load of the radiator (W)", "radiators"),
    ("flow", "Flow (l/h)", "radiators"),
    ("spread", "Temperature drop (K)", "radiators"),
    ("flowTemp", "Flow temperature (°C)", "radiators"),
    ("returnTemp", "Return temperature (°C)", "radiators"),
    ("valveDp", "Valve pressure drop (kPa)", "radiators"),
    ("kv", "Valve kv (m³/h)", "radiators"),
    ("presetting", "Valve presetting", "radiators"),
    ("pumpFlow", "Pump flow (m³/h)", "pumps"),
    ("pumpHead", "Pump head (m)", "pumps"),
]
FLAGS = {
    "small": "much smaller temperature drop than the rest: undersized, a candidate for replacement",
    "large": "return close to the room temperature: very oversized",
    "cannot": "cannot give its share at the system's flow temperature",
    "undersized": "undersized: cannot give its share even at the heat generator's highest flow temperature; "
                  "calculated fully open",
    "marginal": "just undersized (at most 2 % of its load missing, or 0.5 K above the heat generator's highest flow "
                "temperature): calculated fully open",
    "noise": "valve pressure drop above 20 kPa: noise risk; a riser differential pressure controller helps",
}
DISCLAIMER = ("A planning aid, not a certified calculation. Check every input; settings that look plausible but "
              "are wrong leave rooms cold or the pump too strong.")
SIMPLIFIED = ("Simplified variant: the pipe lengths are assumed from the positions (a rectilinear path from the pump "
              "along each riser), with one friction per metre and a share for the fittings; the pipes in the model, "
              "their diameters and their connections are not used yet.")


class ModelReader:
    """ Reads the storeys, zones and objects (or only the selected ones), and what the model holds of an MEP
    network. """

    def __init__(self, progress, visible_only: bool, selection: list[dict] | None):
        self.progress = progress
        self.visible_only = visible_only
        self.selection = selection
        self.stories: dict[int, dict] = {}
        self.zones: dict[str, dict] = {}
        self.categories: dict[str, str] = {}
        self.objects: dict[str, dict] = {}
        self.mep: dict[str, int] = {}
        self.mep_note = ""
        self.mep_elements: dict[str, dict] = {}   # guid -> {"elementId", "type", "domain"} of the piping network
        self.ports: dict[str, list[dict]] = {}    # guid -> its ports (GetMEPPorts)
        self.systems: dict[str, str] = {}         # MEP system attribute guid -> name
        self.network_note = ""
        self.pipe_objects = 0
        self.parts: set[str] = set()              # the library part names of the objects
        self.hidden = 0

    def _ids(self, element_type: str) -> list[dict]:
        parameters = {"elementType": element_type}
        if self.visible_only:
            parameters["filters"] = ["IsVisibleByLayer", "IsVisibleByRenovation"]
        try:
            ids = run_tapir("GetElementsByType", parameters).get("elements", [])
            if self.visible_only:
                every = run_tapir("GetElementsByType", {"elementType": element_type}).get("elements", [])
                self.hidden += max(0, len(every) - len(ids))
            return ids
        except ArchicadError as e:
            print(f"Cannot read the {element_type} elements: {e}")
            return []

    def _details(self, ids: list[dict], fields: list[str], label: str) -> list[dict]:
        details = []
        for start in range(0, len(ids), 500):
            self.progress(label, start, len(ids))
            chunk = ids[start:start + 500]
            answer = get_details_of_elements(chunk, fields)
            details += [{**d, "elementId": i["elementId"]} for i, d in zip(chunk, answer)
                        if isinstance(d, dict) and "error" not in d]
        return details

    def read(self) -> None:
        self.progress(_("Reading the stories..."))
        for story in run_tapir("GetStories").get("stories", []):
            self.stories[int(story["index"])] = {"name": story.get("name") or str(story["index"]),
                                                 "level": float(story.get("level", 0.0))}
        try:
            for a in run_tapir("GetAttributesByType", {"attributeType": "ZoneCategory"}).get("attributes", []):
                guid = str((a.get("attributeId") or {}).get("guid") or "").lower()
                if guid:
                    self.categories[guid] = str(a.get("name") or "")
        except ArchicadError as e:
            print(f"Cannot read the zone categories: {e}")
        for detail in self._details(self._ids("Zone"), ["floorIndex", "details"], _("Reading the zones...")):
            self._add_zone(detail)
        self._find_containers()
        if self.selection is not None:
            ids = [e for e in self.selection if isinstance(e, dict) and "elementId" in e]
            details = [d for d in self._details(ids, ["type", "floorIndex", "details"], _("Reading the selection..."))
                       if d.get("type") == "Object"]
        else:
            details = self._details(self._ids("Object"), ["floorIndex", "details"], _("Reading the objects..."))
        for detail in details:
            self._add_object(detail)
        self.pipe_objects = sum(1 for o in self.objects.values() if PIPE_PATTERN.search(o["libpart"]))
        self.progress(_("Reading the MEP elements..."))
        chosen = None if self.selection is None else \
            {str(e["elementId"]["guid"]) for e in self.selection if isinstance(e, dict) and "elementId" in e}
        try:
            # every MEP element: the piping ones, and the equipment (pumps, heat generators), which has no domain
            for element in run_tapir("GetMEPElements").get("elements", []):
                kind = str(element.get("type") or "")
                domain = str(element.get("domain") or "")
                guid = str((element.get("elementId") or {}).get("guid") or "")
                if not guid or not (domain == "Piping" or kind == "Equipment"):
                    continue
                if chosen is not None and guid not in chosen:
                    continue
                self.mep_elements[guid] = {"guid": guid, "elementId": {"guid": guid}, "type": kind, "domain": domain,
                                           "name": str(element.get("localizedTypeName") or ""), "id": ""}
                if domain == "Piping":
                    self.mep[kind] = self.mep.get(kind, 0) + 1
        except ArchicadError as e:
            self.mep_note = str(e)
        if self.mep_elements:
            self._read_network()

    def _read_network(self) -> None:
        """ The ports of the MEP elements (connections, open connections, MEP systems) and the MEP system names, for
        the model check. """
        try:
            for a in run_tapir("GetAttributesByType", {"attributeType": "MEPSystem"}).get("attributes", []):
                guid = str((a.get("attributeId") or {}).get("guid") or "").lower()
                if guid:
                    self.systems[guid] = str(a.get("name") or "")
        except ArchicadError as e:
            print(f"Cannot read the MEP systems: {e}")
        guids = list(self.mep_elements)
        try:
            for start in range(0, len(guids), 300):
                self.progress(_("Reading the MEP connections..."), start, len(guids))
                chunk = guids[start:start + 300]
                answer = run_tapir("GetMEPPorts", {"elements": [{"elementId": {"guid": g}} for g in chunk]})
                for guid, item in zip(chunk, answer.get("elementPorts", [])):
                    if isinstance(item, dict) and "error" not in item:
                        # only the piping ports: equipment may have ventilation or electrical ones as well
                        ports = [p for p in item.get("ports") or []
                                 if isinstance(p, dict) and p.get("domain", "Piping") == "Piping"]
                        if ports:
                            self.ports[guid] = ports
        except ArchicadError as e:
            self.network_note = str(e)
        # the element ID of the accessories and equipment: a pump drawn inline in a route is an MEP accessory,
        # told from the valves by its ID (or Archicad 28's type name), e.g. "Pumpe P1"
        named = [g for g, e in self.mep_elements.items() if e["type"] in ("Accessory", "Equipment")]
        try:
            for start in range(0, len(named), 500):
                chunk = named[start:start + 500]
                answer = run_tapir("GetDetailsOfElements", {"elements": [{"elementId": {"guid": g}} for g in chunk],
                                                            "fields": ["floorIndex", "id"]})
                for guid, d in zip(chunk, answer.get("detailsOfElements", [])):
                    if isinstance(d, dict) and "error" not in d:
                        self.mep_elements[guid]["id"] = str(d.get("id") or "")
                        self.mep_elements[guid]["floor"] = int(d.get("floorIndex", 0))
        except ArchicadError as e:
            print(f"Cannot read the IDs of the MEP accessories: {e}")
        self._read_mep_libparts(named)
        pumps = self.inline_pumps()
        for start in range(0, len(pumps), 500):
            chunk = pumps[start:start + 500]
            try:
                boxes = run_tapir("Get2DBoundingBoxes", {"elements": [{"elementId": {"guid": g}} for g in chunk]}
                                  ).get("boundingBoxes2D", [])
            except ArchicadError as e:
                print(f"No plan boxes of the pumps: {e}")
                break
            for guid, item in zip(chunk, boxes):
                box = item.get("boundingBox2D", item) if isinstance(item, dict) else None
                if isinstance(box, dict) and "xMin" in box and "error" not in item:
                    floor = self.mep_elements[guid].get("floor", 0)
                    self.mep_elements[guid]["position"] = (0.5 * (float(box["xMin"]) + float(box["xMax"])),
                                                           0.5 * (float(box["yMin"]) + float(box["yMax"])),
                                                           self.stories.get(floor, {}).get("level", 0.0))

    def _read_mep_libparts(self, guids: list[str]) -> None:
        """ The library part names of the MEP accessories and equipment: an inline pump keeps Archicad's automatic
        ID (e.g. "Rohrzubehör-012", like every valve), so it is told from the valves by the pump library part it was
        placed from. """
        if not guids:
            return
        part_of: dict[str, str] = {}
        try:
            for start in range(0, len(guids), 300):
                chunk = guids[start:start + 300]
                answer = run_tapir("GetMEPElementDetails", {"elements": [{"elementId": {"guid": g}} for g in chunk]})
                for guid, d in zip(chunk, answer.get("elementDetails", [])):
                    part = str(((d or {}).get("libraryPartId") or {}).get("guid") or "").lower() \
                        if isinstance(d, dict) and "error" not in d else ""
                    if part:
                        part_of[guid] = part
        except ArchicadError as e:
            print(f"Cannot read the library parts of the MEP accessories: {e}")
        if not part_of:
            return
        try:
            names = {}
            for p in run_tapir("GetAvailableLibraryParts").get("libraryParts", []):
                if isinstance(p, dict) and p.get("guid"):
                    # the shown name, and the file name where it differs (it may hold "Pumpe" when the name does not)
                    shown = str(p.get("documentName") or "")
                    stem = str(p.get("fileName") or "").rsplit(".", 1)[0]
                    names[str(p["guid"]).strip("{}").lower()] = shown if not stem or stem == shown else \
                        f"{shown}, {stem}" if shown else stem
        except ArchicadError as e:
            print(f"Cannot read the library parts: {e}")
            return
        for guid, part in part_of.items():
            self.mep_elements[guid]["libpart"] = names.get(part.strip("{}"), "")

    def inline_pumps(self) -> list[str]:
        """ The MEP accessories and equipment whose ID, type name or library part name says they are a pump. """
        return [g for g, e in self.mep_elements.items() if e["type"] in ("Accessory", "Equipment")
                and PUMP_PATTERN.search(f"{e.get('id', '')} {e.get('name', '')} {e.get('libpart', '')}")]

    def _add_zone(self, detail: dict) -> None:
        d = detail.get("details") or {}
        outline = read_ring(d.get("polygonOutline"))
        if len(outline) < 3:
            return
        holes = [read_ring(h.get("polygonOutline")) for h in d.get("holes") or [] if isinstance(h, dict)]
        holes = [h for h in holes if len(h) > 2]
        floor = int(detail.get("floorIndex", 0))
        bottom = d.get("zCoordinate")
        bottom = float(bottom) if bottom is not None else self.stories.get(floor, {}).get("level", 0.0)
        height = float(d.get("height") or 0.0) or 2.5
        stamp = d.get("stampPosition")
        guid = detail["elementId"]["guid"]
        self.zones[guid] = {
            "guid": guid, "elementId": detail["elementId"], "number": str(d.get("numberStr", "")),
            "name": str(d.get("name", "")), "floor": floor, "outline": outline, "holes": holes,
            "stamp": (float(stamp["x"]), float(stamp["y"])) if isinstance(stamp, dict) and "x" in stamp else None,
            "category": str((d.get("categoryAttributeId") or {}).get("guid") or "").lower(),
            "bottom": bottom, "top": bottom + height,
            "area": max(0.0, ring_area(outline) - sum(ring_area(h) for h in holes)), "container": False,
            "box": (min(x for x, _y in outline), min(y for _x, y in outline),
                    max(x for x, _y in outline), max(y for _x, y in outline))}

    def _find_containers(self) -> None:
        """ Zones that hold other zones (a plot, the gross area of a building) are not rooms. """
        zones = list(self.zones.values())
        points = {z["guid"]: inner_point(z) for z in zones}
        for zone in zones:
            inside = 0
            for other in zones:
                if other is zone or other["area"] >= 0.9 * zone["area"]:
                    continue
                if min(zone["top"], other["top"]) - max(zone["bottom"], other["bottom"]) < 0.3:
                    continue
                if in_zone(points[other["guid"]], zone):
                    inside += 1
                    if inside >= 2:
                        zone["container"] = True
                        break

    def _add_object(self, detail: dict) -> None:
        d = detail.get("details") or {}
        origin = d.get("origin") or {}
        size = d.get("dimensions") or {}
        if "x" not in origin:
            return
        guid = detail["elementId"]["guid"]
        self.parts.add(str((d.get("libPart") or {}).get("name") or "?"))
        length, depth = float(size.get("x") or 0.0), float(size.get("y") or 0.0)
        angle = float(d.get("angle") or 0.0)
        x, y = float(origin["x"]), float(origin["y"])
        # the middle of the box A x B when the origin is its corner; corrected by the plan box below
        cx = x + math.cos(angle) * length / 2 - math.sin(angle) * depth / 2
        cy = y + math.sin(angle) * length / 2 + math.cos(angle) * depth / 2
        self.objects[guid] = {
            "guid": guid, "elementId": detail["elementId"], "floor": int(detail.get("floorIndex", 0)),
            "libpart": str((d.get("libPart") or {}).get("name") or "?"), "x": cx, "y": cy,
            "z": float(origin.get("z") or 0.0), "length": length, "depth": depth,
            "height": float(size.get("z") or 0.0), "boxed": False}

    def place(self, guids: list[str]) -> None:
        """ Takes the middle of the plan bounding box of the given objects as their position. """
        guids = [g for g in guids if g in self.objects and not self.objects[g]["boxed"]]
        for start in range(0, len(guids), 500):
            chunk = guids[start:start + 500]
            try:
                boxes = run_tapir("Get2DBoundingBoxes", {"elements": [{"elementId": self.objects[g]["elementId"]}
                                                                     for g in chunk]}).get("boundingBoxes2D", [])
            except ArchicadError as e:
                print(f"No plan boxes: {e}")
                return
            for guid, item in zip(chunk, boxes):
                box = item.get("boundingBox2D", item) if isinstance(item, dict) else None
                if isinstance(box, dict) and "xMin" in box and "error" not in item:
                    o = self.objects[guid]
                    o["x"] = 0.5 * (float(box["xMin"]) + float(box["xMax"]))
                    o["y"] = 0.5 * (float(box["yMin"]) + float(box["yMax"]))
                    o["boxed"] = True


class Tip:
    """ A tooltip for a widget, or for the column headings of a tree (texts by column). """

    def __init__(self, widget, text: str | None = None, columns: dict[str, str] | None = None):
        self.widget, self.text, self.columns = widget, text, columns or {}
        self.window = None
        self.shown = None
        if columns is None:
            widget.bind("<Enter>", lambda e: self.show(self.text, e))
        else:
            widget.bind("<Motion>", self.motion, add="+")
        widget.bind("<Leave>", lambda _e: self.hide(), add="+")

    def motion(self, event) -> None:
        if self.widget.identify_region(event.x, event.y) != "heading":
            self.hide()
            return
        column = self.widget.identify_column(event.x)
        index = int(column[1:]) - 1 if column.startswith("#") and column[1:].isdigit() else -1
        names = self.widget["columns"]
        text = self.columns.get(names[index]) if 0 <= index < len(names) else None
        if text != self.shown:
            self.hide()
            self.show(text, event)

    def show(self, text, event) -> None:
        if not text:
            return
        self.shown = text
        self.window = tk.Toplevel(self.widget)
        self.window.wm_overrideredirect(True)
        self.window.attributes("-topmost", True)
        self.window.geometry(f"+{event.x_root + 14}+{event.y_root + 16}")
        tk.Label(self.window, text=text, background="#ffffe0", relief="solid", borderwidth=1, wraplength=420,
                 justify="left", padx=6, pady=3).pack()

    def hide(self) -> None:
        self.shown = None
        if self.window is not None:
            self.window.destroy()
            self.window = None


class HydraulicBalancing:
    def __init__(self):
        self.model: ModelReader | None = None
        self.project_name = "Untitled"
        self.project_location = ""                 # empty for a project not saved yet
        self.archicad_version = ""
        self.data: dict = {"parameters": {}, "docs": {}, "sources": {}, "libparts": {}, "categories": {},
                           "rooms": {}, "radiators": {}, "types": {}, "series": {}, "pumps": {}, "risers": {},
                           "suggestedRisers": {}, "scope": {}, "widths": {}, "write": {}}
        self.riser_numbers: dict[str, str] = {}    # "pump/riser" of a suggested riser -> its number
        self.risers_by_name = False                # entries of an older version: suggested risers by their name
        self.properties: dict[str, dict] = {}
        self.property_labels: dict[str, str] = {}  # property GUID -> its label in the lists
        self.values: dict[str, dict[str, str]] = {}
        self.checks: list[dict] = []               # the model check's hints
        self.check_guids: dict[str, list[str]] = {}
        self.verdict: dict = {"full": False, "reasons": []}
        self.rads: dict[str, dict] = {}
        self.rooms: dict[str, dict] = {}
        self.problems: list[dict] = []
        self.covered: dict[str, float] = {}  # room -> share of its load its radiators with an output carry
        self.missing: dict[str, float] = {}  # room -> W of its load that nothing covers: it stays cold
        self.result: dict | None = None
        self.stale = False                   # an input changed after the last calculation
        self.used: dict = {}
        self.trees: dict[str, ttk.Treeview] = {}
        self.window = ScriptWindow(
            _("Hydraulic Balancing"),
            _("Flows, valve settings and pump head of an existing hot-water heating system, from the heat load of "
              "its rooms and the radiators in the model (method B, simplified variant). Nothing is read until you "
              "press Read model. ") + _(DISCLAIMER),
            min_width=1200, min_height=780)
        self._build_body()
        self.window.add_button(_("Write to model..."), self.write_back)
        self.window.add_button(_("Export..."), self.export)
        self.window.add_button(_("Read model"), self.read_model)
        self.window.add_button(_("Calculate"), self.calculate, primary=True)

    # -- layout --

    def _tree(self, name: str, parent, columns: list[tuple], height: int, tips: dict[str, str] | None = None):
        tree = make_tree(parent, [c[:4] for c in columns], height=height)
        self.trees[name] = tree
        for column in columns:
            tree.heading(column[0], command=lambda c=column[0], t=tree: self._sort(t, c))
        tree.tag_configure("check", foreground="#a15c00")
        tree.tag_configure("error", foreground="#c62828")
        tree.tag_configure("total", font=self.bold_font)
        Tip(tree, columns={c[0]: c[4] for c in columns if len(c) > 4 and c[4]} | (tips or {}))
        return tree

    @staticmethod
    def _sort(tree, column: str) -> None:
        descending = getattr(tree, "_sorted", None) == (column, False)
        items = [(tree.set(i, column), i) for i in tree.get_children("")]

        def key(item):
            number = parse_number(item[0])
            return (0, number, "") if number is not None else (1, 0.0, item[0].lower())

        items.sort(key=key, reverse=descending)
        for index, (_value, item) in enumerate(items):
            tree.move(item, "", index)
        tree._sorted = (column, descending)

    def _build_body(self) -> None:
        bold = tkfont.nametofont("TkDefaultFont").copy()
        bold.configure(weight="bold")
        self.bold_font = bold
        body = self.window.body
        body.rowconfigure(0, weight=1)
        self.notebook = ttk.Notebook(body)
        self.notebook.grid(row=0, column=0, sticky="nsew")
        self._build_project_tab()
        self._build_rooms_tab()
        self._build_radiators_tab()
        self._build_network_tab()
        self._build_results_tab()
        self._build_problems_tab()
        self._build_check_tab()

    def _label(self, parent, text: str, **grid) -> ttk.Label:
        label = ttk.Label(parent, text=text, style="Muted.TLabel", justify="left", wraplength=520)
        label.grid(**grid)
        parent.bind("<Configure>", lambda e, w=label: w.configure(wraplength=max(200, e.width - 30)), add="+")
        return label

    def _build_project_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Project"))
        tab.columnconfigure(0, weight=1)
        tab.columnconfigure(1, weight=1)
        tab.rowconfigure(1, weight=1)

        left = ttk.Frame(tab)
        left.grid(row=0, column=0, rowspan=2, sticky="nsew", padx=(0, 8))
        left.columnconfigure(0, weight=1)
        scope = ttk.LabelFrame(left, text=_("What to read"), padding=(10, 6))
        scope.grid(row=0, column=0, sticky="ew")
        self.scope = tk.StringVar(value="all")
        ttk.Radiobutton(scope, text=_("The whole model"), value="all", variable=self.scope).grid(
            row=0, column=0, columnspan=2, sticky="w")
        ttk.Radiobutton(scope, text=_("Only what was selected (one building, one pump's circuit: its zones and "
                                      "radiators)"), value="selection", variable=self.scope).grid(
            row=1, column=0, sticky="w")
        ttk.Button(scope, text=_("Use the selection"), command=self.window.guarded(self.take_scope)).grid(
            row=1, column=1, sticky="w", padx=(8, 0))
        self.visible_only = tk.BooleanVar(value=True)
        ttk.Checkbutton(scope, text=_("Only the elements the current view shows (layer combination and renovation "
                                      "filter)"), variable=self.visible_only).grid(row=2, column=0, columnspan=2,
                                                                                    sticky="w")
        self.scope_note = self._label(scope, "", row=3, column=0, columnspan=2, sticky="w", pady=(4, 0))
        language = ttk.Frame(scope)
        language.grid(row=4, column=0, columnspan=2, sticky="w", pady=(4, 0))
        ttk.Label(language, text=_("Language (from the next start)")).pack(side="left")
        self.language = tk.StringVar(value=_(LANGUAGES["auto"]))
        ttk.Combobox(language, textvariable=self.language, values=[_(v) for v in LANGUAGES.values()],
                     state="readonly", width=34).pack(side="left", padx=(8, 0))

        sources = ttk.LabelFrame(left, text=_("Where the model keeps the values (properties)"), padding=(10, 6))
        sources.grid(row=1, column=0, sticky="ew", pady=(8, 0))
        self.source_vars: dict[str, tk.StringVar] = {}
        self.source_boxes: list[ttk.Combobox] = []
        for row, (key, label, of) in enumerate(PROPERTY_ROLES):
            ttk.Label(sources, text=_(label)).grid(row=row, column=0, sticky="w", pady=1)
            var = tk.StringVar(value="")
            box = ttk.Combobox(sources, textvariable=var, state="readonly", width=52)
            box.grid(row=row, column=1, sticky="w", padx=(8, 0), pady=1)
            box.bind("<<ComboboxSelected>>", lambda _e: self.window.guarded(self._sources_changed)())
            Tip(box, _("A property of the {of}. Read with Read model; your entries are written into it with Write "
                       "to model. Empty: not read.", of=_(of)))
            self.source_vars[key] = var
            self.source_boxes.append(box)
        self._label(sources, _("The heat load comes from Room Heat Load: pick the zone property it writes the design "
                               "heat load into. Your entries in the tables win over the model's values."),
                    row=len(PROPERTY_ROLES), column=0, columnspan=2, sticky="w", pady=(4, 0))

        documentation = ttk.LabelFrame(left, text=_("For the documentation (your entries)"), padding=(10, 6))
        documentation.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        self.doc_vars: dict[str, tk.StringVar] = {}
        for row, item in enumerate(DOCUMENTATION):
            ttk.Label(documentation, text=_(item["label"])).grid(row=row, column=0, sticky="w", pady=1)
            var = tk.StringVar(value="")
            self.doc_vars[item["key"]] = var
            ttk.Entry(documentation, textvariable=var, width=22).grid(row=row, column=1, sticky="w", padx=(8, 0))
            ttk.Label(documentation, text=item["unit"]).grid(row=row, column=2, sticky="w", padx=(4, 0))

        values = ttk.LabelFrame(tab, text=_("Inputs the model cannot tell"), padding=(10, 6))
        values.grid(row=0, column=1, sticky="new")
        self.parameter_vars: dict[str, tk.StringVar] = {}
        self.parameter_sources: dict[str, ttk.Label] = {}
        for row, parameter in enumerate(PARAMETERS):
            label = ttk.Label(values, text=_(parameter["label"]))
            label.grid(row=row, column=0, sticky="w", pady=1)
            Tip(label, _(parameter["ref"]))
            var = tk.StringVar(value=fmt(parameter["default"], 2) if parameter["default"] is not None else "")
            var.trace_add("write", lambda *_a, key=parameter["key"]: self._parameter_changed(key))
            self.parameter_vars[parameter["key"]] = var
            entry = ttk.Entry(values, textvariable=var, width=8)
            entry.grid(row=row, column=1, sticky="w", padx=(8, 0), pady=1)
            Tip(entry, _(parameter["ref"]))
            ttk.Label(values, text=parameter["unit"]).grid(row=row, column=2, sticky="w", padx=(4, 0))
            source = ttk.Label(values, text="", style="Muted.TLabel")
            source.grid(row=row, column=3, sticky="w", padx=(8, 0))
            self.parameter_sources[parameter["key"]] = source
        for key in self.parameter_vars:
            self._show_parameter_source(key)

        right = ttk.Frame(tab)
        right.grid(row=1, column=1, sticky="nsew", pady=(8, 0))
        right.columnconfigure(0, weight=1)
        right.rowconfigure(0, weight=1)
        right.rowconfigure(1, weight=1)
        parts = ttk.LabelFrame(right, text=_("Library parts: which are radiators and pumps"), padding=(10, 6))
        parts.grid(row=0, column=0, sticky="nsew")
        parts.columnconfigure(0, weight=1)
        parts.rowconfigure(0, weight=1)
        self.part_tree = self._tree("parts", parts, [
            ("part", _("Library part"), 260, "w"), ("count", _("Placed"), 60, "e"),
            ("role", _("Is a"), 110, "w", _("Suggested from the name; double-click to change it."))], height=6)
        self.part_tree.container.grid(row=0, column=0, sticky="nsew")
        self.part_tree.bind("<Double-1>", self._edit_part)
        categories = ttk.LabelFrame(right, text=_("Zone categories: which are rooms"), padding=(10, 6))
        categories.grid(row=1, column=0, sticky="nsew", pady=(8, 0))
        categories.columnconfigure(0, weight=1)
        categories.rowconfigure(0, weight=1)
        self.category_tree = self._tree("categories", categories, [
            ("category", _("Zone category"), 220, "w"), ("zones", _("Zones"), 60, "e"),
            ("use", _("Use"), 160, "w", _("Only rooms take radiators. Zones that hold other zones (a plot, the gross "
                                          "area of a building) are never rooms."))], height=4)
        self.category_tree.container.grid(row=0, column=0, sticky="nsew")
        self.category_tree.bind("<Double-1>", self._edit_category)

    def _build_rooms_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Rooms"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        top = ttk.Frame(tab)
        top.grid(row=0, column=0, sticky="ew", pady=(0, 6))
        self.rooms_relevant = tk.BooleanVar(value=True)
        ttk.Checkbutton(top, text=_("Only rooms with a heat load or a radiator"), variable=self.rooms_relevant,
                        command=self._show_rooms).pack(side="left")
        ttk.Label(top, text=_("Double-click Heat load, θi or Heating to change it (for every selected row); empty it "
                              "to go back to the model's value."), style="Muted.TLabel").pack(side="left", padx=(12, 0))
        self.room_tree = self._tree("rooms", tab, [
            ("check", _("Check"), 70, "w", _("New or changed since the last run")),
            ("story", _("Storey"), 100, "w"), ("number", _("No."), 60, "w"), ("name", _("Name"), 160, "w"),
            ("load", _("Heat load W"), 85, "e", _("The design heat load of the room: your entry, else the zone "
                                                  "property picked on the Project tab")),
            ("loadSource", _("Source"), 120, "w"), ("theta", "θi °C", 55, "e"), ("thetaSource", _("Source"), 120, "w"),
            ("heating", _("Heating"), 140, "w"), ("radiators", _("Radiators"), 70, "e"),
            ("standard", _("Σ standard output W"), 120, "e", _("The sum of the radiators' outputs at 75/65/20 °C")),
            ("notes", _("Notes"), 260, "w")], height=18)
        self.room_tree.container.grid(row=1, column=0, sticky="nsew")
        self.room_tree.bind("<Double-1>", self._edit_room)
        self.room_tree.bind("<Return>", lambda _e: self._select_key(self.room_tree))

    def _build_radiators_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Radiators"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=3)
        tab.rowconfigure(3, weight=1)
        self._label(tab, _("Double-click Type, Standard output, Design output, Design θi, Kind, Room, Pump, Riser or "
                           "Valve series to change it for every selected row (assign a valve series to many radiators at once); empty it to go "
                           "back to the model's value. Select the row and press Return to select the radiator in "
                           "Archicad."), row=0, column=0, sticky="w", pady=(0, 6))
        self.radiator_tree = self._tree("radiators", tab, [
            ("check", _("Check"), 60, "w", _("New or changed since the last run")),
            ("story", _("Storey"), 90, "w"), ("room", _("Room"), 140, "w"),
            ("roomSource", _("Source"), 90, "w"), ("part", _("Library part"), 150, "w"),
            ("type", _("Type"), 120, "w"), ("typeSource", _("Source"), 90, "w"),
            ("length", "L m", 50, "e", _("Length A of the object")), ("height", "H m", 50, "e",
                                                                     _("Height ZZYZX of the object")),
            ("standard", _("Standard output W"), 100, "e", _("Output at 75/65/20 °C: your entry, the property, or from "
                                                             "the type and the size")),
            ("standardSource", _("Source"), 120, "w"),
            ("design", _("Design output W"), 90, "e", _("Optional: the radiator's design output, e.g. from an "
                                                        "engineer's calculation. Where set, it replaces the radiator's "
                                                        "share of the room load, and the room load only serves as a "
                                                        "check")),
            ("designSource", _("Source"), 90, "w"),
            ("designTheta", _("Design θi °C"), 80, "e", _("Optional: the room temperature the radiator is designed "
                                                         "for, e.g. 15 °C from an engineer's calculation. Where set, "
                                                         "it replaces the room's θi for this radiator")),
            ("designThetaSource", _("Source"), 90, "w"), ("exponent", "n", 40, "e"),
            ("kind", _("Kind"), 100, "w"), ("pump", _("Pump"), 70, "w"), ("riser", _("Riser"), 70, "w"),
            ("series", _("Valve series"), 120, "w", _("Enter the series on the Network tab"))], height=14)
        self.radiator_tree.container.grid(row=1, column=0, sticky="nsew")
        self.radiator_tree.bind("<Double-1>", self._edit_radiator)
        self.radiator_tree.bind("<Return>", lambda _e: self._select_key(self.radiator_tree))
        self._label(tab, _("Radiator types: the standard output at 75/65/20 °C from the type and the size. Confirm "
                           "each type once with the manufacturer's value; double-click to change it."),
                    row=2, column=0, sticky="w", pady=(8, 4))
        self.type_tree = self._tree("types", tab, [
            ("type", _("Type"), 200, "w"), ("count", _("Radiators"), 70, "e"),
            ("basis", _("Value"), 150, "w", _("Per metre of length at a height, or per section")),
            ("value", "W", 70, "e", _("Output at 75/65/20 °C per metre or per section")),
            ("height", _("at height m"), 80, "e", _("The height the value per metre is for; other heights scale with "
                                                   "h^0.8")),
            ("section", _("Section width m"), 100, "e", _("The pitch of one section (60 mm for cast-iron radiators)")),
            ("exponent", "n", 50, "e", _("Radiator exponent; empty: the project's")),
            ("source", _("Source"), 280, "w")], height=5)
        self.type_tree.container.grid(row=3, column=0, sticky="nsew")
        self.type_tree.bind("<Double-1>", self._edit_type)

    def _build_network_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Network and pumps"))
        tab.columnconfigure(0, weight=1)
        tab.columnconfigure(1, weight=1)
        tab.rowconfigure(1, weight=1)
        tab.rowconfigure(3, weight=1)
        self.network_note = self._label(tab, _(SIMPLIFIED), row=0, column=0, columnspan=2, sticky="w", pady=(0, 6))

        pumps = ttk.LabelFrame(tab, text=_("Pumps (one per circuit)"), padding=(10, 6))
        pumps.grid(row=1, column=0, sticky="nsew", padx=(0, 8))
        pumps.columnconfigure(0, weight=1)
        pumps.rowconfigure(0, weight=1)
        self.pump_tree = self._tree("pumps", pumps, [
            ("name", _("Pump"), 90, "w"), ("radiators", _("Radiators"), 70, "e"),
            ("location", _("Location"), 200, "w", _("Where the pipes start: the pump or heat generator. Pick it with "
                                                   "Location from the selection.")),
            ("source", _("Source"), 120, "w")], height=5)
        self.pump_tree.container.grid(row=0, column=0, sticky="nsew")
        buttons = ttk.Frame(pumps)
        buttons.grid(row=1, column=0, sticky="w", pady=(6, 0))
        for text, command in ((_("Add pump"), self.add_pump),
                              (_("Location from the selection"), self.pump_location),
                              (_("Assign the selected radiators"), self.assign_pump),
                              (_("Remove"), self.remove_pump)):
            ttk.Button(buttons, text=text, command=self.window.guarded(command)).pack(side="left", padx=(0, 6))
        self._label(pumps, _("Assign: select the pump's row here and its radiators (or their zones) in Archicad."),
                    row=2, column=0, sticky="w", pady=(4, 0))

        risers = ttk.LabelFrame(tab, text=_("Risers"), padding=(10, 6))
        risers.grid(row=1, column=1, sticky="nsew")
        risers.columnconfigure(0, weight=1)
        risers.rowconfigure(0, weight=1)
        self.riser_tree = self._tree("risers", risers, [
            ("pump", _("Pump"), 70, "w"), ("riser", _("Riser"), 80, "w"), ("radiators", _("Radiators"), 70, "e"),
            ("stories", _("Storeys"), 160, "w"),
            ("balancing", _("Balancing"), 200, "w", _("What throttles the riser at its foot; double-click to change "
                                                     "it"))], height=5)
        self.riser_tree.container.grid(row=0, column=0, sticky="nsew")
        self.riser_tree.bind("<Double-1>", self._edit_riser)
        self._label(risers, _("Risers are suggested from radiators stacked over each other; name them yourself in the "
                              "Riser column of the Radiators tab or with a property."),
                    row=1, column=0, sticky="w", pady=(4, 0))

        series = ttk.LabelFrame(tab, text=_("Valve series (manufacturer data you enter)"), padding=(10, 6))
        series.grid(row=3, column=0, columnspan=2, sticky="nsew", pady=(8, 0))
        series.columnconfigure(0, weight=1)
        series.rowconfigure(0, weight=1)
        self.series_tree = self._tree("series", series, [
            ("name", _("Valve series"), 200, "w"), ("kind", _("Kind"), 220, "w"),
            ("settings", _("kv per setting (m³/h)"), 420, "w"),
            ("minDp", _("Min. Δp kPa"), 80, "e", _("Automatic flow limitation: the least pressure drop it needs")),
            ("used", _("Radiators"), 70, "e")], height=4)
        self.series_tree.container.grid(row=0, column=0, sticky="nsew")
        self.series_tree.bind("<Double-1>", lambda _e: self.window.guarded(self.edit_series)())
        buttons = ttk.Frame(series)
        buttons.grid(row=1, column=0, sticky="w", pady=(6, 0))
        ttk.Button(buttons, text=_("Add series..."), command=self.window.guarded(lambda: self.edit_series(True))).pack(
            side="left", padx=(0, 6))
        ttk.Button(buttons, text=_("Remove"), command=self.window.guarded(self.remove_series)).pack(side="left")
        self._label(series, _("Without a series a radiator still gets its flow, pressure drop and kv; its presetting "
                              "needs the valve's data."), row=2, column=0, sticky="w", pady=(4, 0))

    def _build_results_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Results"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=3)
        tab.rowconfigure(2, weight=1)
        self.result_note = ttk.Label(tab, text=_("Press Calculate."), justify="left", wraplength=1100)
        self.result_note.grid(row=0, column=0, sticky="w", pady=(0, 6))
        tab.bind("<Configure>", lambda e: self.result_note.configure(wraplength=max(300, e.width - 30)), add="+")
        self.result_tree = self._tree("results", tab, [
            ("story", _("Storey"), 80, "w"), ("room", _("Room"), 130, "w"), ("type", _("Type"), 100, "w"),
            ("pump", _("Pump"), 50, "w"), ("riser", _("Riser"), 50, "w"),
            ("share", _("Load W"), 65, "e", _("The room's heat load split by the standard outputs")),
            ("missing", _("Missing W"), 65, "e", _("What the radiator cannot give of its load at the system's flow "
                                                   "temperature: the room stays colder by it")),
            ("standard", _("Q75 W"), 65, "e", _("Standard output at 75/65/20 °C")),
            ("needed", _("needs θF °C"), 75, "e", _("The flow temperature this radiator needs at the design drop")),
            ("spread", "Δθ K", 50, "e", _("Its temperature drop at the system's flow temperature")),
            ("returnTemp", "θR °C", 55, "e"), ("flow", "l/h", 55, "e"),
            ("length", _("Path m"), 60, "e", _("Assumed one-way pipe length from the pump")),
            ("pathLoss", _("Path kPa"), 65, "e", _("Pipes, fittings and radiator, flow and return")),
            ("valveDp", _("Valve kPa"), 65, "e", _("Pressure drop the valve throttles")),
            ("kv", "kv", 55, "e", _("m³/h at 1 bar")),
            ("series", _("Valve series"), 110, "w"), ("presetting", _("Presetting"), 80, "w"),
            ("notes", _("Notes"), 260, "w")], height=14)
        self.result_tree.container.grid(row=1, column=0, sticky="nsew")
        self.result_tree.bind("<Double-1>", lambda _e: self.window.guarded(
            lambda: self._select_rows(self.result_tree))())
        self.system_tree = self._tree("system", tab, [
            ("what", _("Pump / riser"), 160, "w"), ("radiators", _("Radiators"), 70, "e"),
            ("flow", _("Flow"), 90, "e"), ("head", _("Head / Δp kPa"), 100, "e"), ("headM", _("Head m"), 70, "e"),
            ("balancing", _("Balancing"), 200, "w"), ("setting", _("Setting"), 260, "w")], height=5)
        self.system_tree.container.grid(row=2, column=0, sticky="nsew", pady=(8, 0))

        write = ttk.LabelFrame(tab, text=_("Write to model (only when you press Write to model)"), padding=(10, 6))
        write.grid(row=3, column=0, sticky="ew", pady=(8, 0))
        self.write_targets: dict[str, tk.StringVar] = {}
        self.write_boxes: list[ttk.Combobox] = []
        for index, (key, label, _of) in enumerate(WRITE_TARGETS):
            row, column = divmod(index, 3)
            ttk.Label(write, text=_(label)).grid(row=row, column=column * 2, sticky="w", padx=(0 if column == 0 else 14, 0))
            var = tk.StringVar(value="")
            box = ttk.Combobox(write, textvariable=var, state="readonly", width=30)
            box.grid(row=row, column=column * 2 + 1, sticky="w", padx=(6, 0), pady=1)
            self.write_targets[key] = var
            self.write_boxes.append(box)
        self._label(write, _("Pick editable properties of the radiators (and of the pump elements); create them in the "
                             "Property Manager first, with IFC4 names where IFC4 has them. Your entries go into the "
                             "properties picked on the Project tab. Empty: not written."),
                    row=4, column=0, columnspan=6, sticky="w", pady=(4, 0))

    def _build_problems_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Problems"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(1, weight=1)
        self._label(tab, _("Everything that was left out, is implausible or could not be calculated. Double-click a "
                           "row to select its element in Archicad."), row=0, column=0, sticky="w", pady=(0, 6))
        self.problem_tree = self._tree("problems", tab, [
            ("severity", _("Severity"), 90, "w"), ("what", _("Element"), 260, "w"),
            ("story", _("Storey"), 100, "w"), ("text", _("Problem"), 640, "w")], height=20)
        self.problem_tree.container.grid(row=1, column=0, sticky="nsew")
        self.problem_tree.bind("<Double-1>", lambda _e: self.window.guarded(self._select_problem)())
        link = ttk.Label(tab, text=_("Graphisoft's help on modelling MEP systems"), foreground="#1565c0",
                         cursor="hand2")
        link.grid(row=2, column=0, sticky="w", pady=(6, 0))
        link.bind("<Button-1>", lambda _e: webbrowser.open(_("https://help.graphisoft.com/")))

    def _build_check_tab(self) -> None:
        tab = ttk.Frame(self.notebook, padding=10)
        self.notebook.add(tab, text=_("Model check"))
        tab.columnconfigure(0, weight=1)
        tab.rowconfigure(2, weight=1)
        self.verdict_note = ttk.Label(tab, text=_("Press Read model."), font=self.bold_font, justify="left",
                                      wraplength=1100)
        self.verdict_note.grid(row=0, column=0, sticky="w")
        tab.bind("<Configure>", lambda e: self.verdict_note.configure(wraplength=max(300, e.width - 30)), add="+")
        self._label(tab, _("What the full variant needs from the model: radiators as MEP terminals, a connected piping "
                           "network without open connections that reaches a pump or heat generator, every part in a "
                           "heating flow or return MEP system, and pumps and valves with their data. Double-click a "
                           "row to select its elements in Archicad."), row=1, column=0, sticky="w", pady=(4, 6))
        self.check_tree = self._tree("check", tab, [
            ("severity", _("Severity"), 90, "w"), ("what", _("Element"), 260, "w"),
            ("story", _("Storey"), 100, "w"), ("text", _("Hint"), 640, "w")], height=20)
        self.check_tree.container.grid(row=2, column=0, sticky="nsew")
        self.check_tree.bind("<Double-1>", lambda _e: self.window.guarded(self._select_check)())

    # -- cell editing --

    def _edit_cell(self, tree, item: str, column: str, value: str, choices: list[str] | None, commit) -> None:
        bbox = tree.bbox(item, column)
        if not bbox:
            return
        x, y, width, height = bbox
        if choices is not None:
            # a menu at the cell: a combobox would lose its focus to its own list and close
            menu = tk.Menu(tree, tearoff=False)
            for choice in choices:
                menu.add_command(label=("✓ " if choice == value else "   ") + (choice or "–"),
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
        if tree.identify_region(event.x, event.y) != "cell":
            return None
        item = tree.identify_row(event.y)
        column = tree.identify_column(event.x)
        if not item or not column.startswith("#"):
            return None
        index = int(column[1:]) - 1
        columns = tree["columns"]
        return (item, columns[index]) if 0 <= index < len(columns) else None

    @staticmethod
    def _targets(tree, item: str) -> list[str]:
        """ The rows an edit applies to: every selected row when the edited one is among them. """
        selection = list(tree.selection())
        return selection if item in selection else [item]

    def _edit_part(self, event) -> None:
        hit = self._clicked(self.part_tree, event)
        if not hit or hit[1] != "role":
            return
        item = hit[0]
        names = {_(label): key for key, label in ROLES.items()}

        def commit(choice):
            for target in self._targets(self.part_tree, item):
                self.data["libparts"][target] = names[choice]
            self._roles_changed()

        self._edit_cell(self.part_tree, item, "role", self.part_tree.set(item, "role"), list(names), commit)

    def _edit_category(self, event) -> None:
        hit = self._clicked(self.category_tree, event)
        if not hit or hit[1] != "use":
            return
        item = hit[0]
        names = {_(label): key for key, label in CATEGORY_USES.items()}

        def commit(choice):
            for target in self._targets(self.category_tree, item):
                self.data["categories"]["" if target == "-" else target] = names[choice]
            self._refresh()

        self._edit_cell(self.category_tree, item, "use", self.category_tree.set(item, "use"), list(names), commit)

    def _edit_room(self, event) -> None:
        hit = self._clicked(self.room_tree, event)
        if not hit:
            return
        if hit[1] not in ("load", "theta", "heating"):
            self.window.guarded(lambda: self._select_rows(self.room_tree))()
            return
        item, column = hit
        choices = None
        names = {}
        if column == "heating":
            names = {_(label): key for key, label in HEATING.items()}
            choices = list(names)

        def commit(text):
            if column != "heating" and text.strip() and parse_number(text) is None:
                self.window.set_status(_("Enter a number, or nothing to use the model's value."), "warning")
                return
            for target in self._targets(self.room_tree, item):
                entry = self.data["rooms"].setdefault(target, {})
                value = names[text] if column == "heating" else text.strip()
                if value:
                    entry[column] = value
                else:
                    entry.pop(column, None)
            self._refresh()

        self._edit_cell(self.room_tree, item, column, self.room_tree.set(item, column), choices, commit)

    def _edit_radiator(self, event) -> None:
        hit = self._clicked(self.radiator_tree, event)
        editable = ("type", "standard", "design", "designTheta", "kind", "room", "pump", "riser", "series")
        if not hit:
            return
        if hit[1] not in editable:
            self.window.guarded(lambda: self._select_rows(self.radiator_tree))()
            return
        item, column = hit
        rad = self.rads.get(item)
        if rad is None:
            return
        names: dict[str, str] = {}
        if column == "kind":
            names = {_(label): key for key, label in KINDS.items()}
        elif column == "pump":
            names = {name: name for name in self.data["pumps"]}
        elif column == "series":
            names = {"": ""} | {name: name for name in self.data["series"]}
        elif column == "room":
            rooms = sorted((z for z in self._room_zones() if z["floor"] == rad["floor"]),
                           key=lambda z: (z["number"], z["name"]))
            names = {"": ""} | {f"{z['number']} {z['name']}".strip() or z["guid"]: z["guid"] for z in rooms}
        choices = list(names) if names or column in ("pump",) else None

        def commit(text):
            if column in ("standard", "design") and text.strip() and (parse_number(text) or 0) <= 0:
                self.window.set_status(_("Enter a positive number, or nothing to use the model's value."), "warning")
                return
            if column == "designTheta" and text.strip() and parse_number(text) is None:
                self.window.set_status(_("Enter a number, or nothing to use the model's value."), "warning")
                return
            value = names.get(text, text).strip() if names else text.strip()
            for target in self._targets(self.radiator_tree, item):
                entry = self.data["radiators"].setdefault(target, {})
                if value:
                    entry[column] = value
                else:
                    entry.pop(column, None)
            self._refresh()

        self._edit_cell(self.radiator_tree, item, column, self.radiator_tree.set(item, column), choices, commit)

    def _edit_type(self, event) -> None:
        hit = self._clicked(self.type_tree, event)
        if not hit or hit[1] not in ("basis", "value", "height", "section", "exponent"):
            return
        item, column = hit
        names = {_(label): key for key, label in BASES.items()} if column == "basis" else {}

        def commit(text):
            if column != "basis" and text.strip() and (parse_number(text) or 0) <= 0:
                self.window.set_status(_("Enter a positive number, or nothing for the suggestion."), "warning")
                return
            for target in self._targets(self.type_tree, item):
                entry = self.data["types"].setdefault(target, {})
                value = names[text] if names else text.strip()
                if value:
                    entry[column] = value
                else:
                    entry.pop(column, None)
            self._refresh()

        self._edit_cell(self.type_tree, item, column, self.type_tree.set(item, column),
                        list(names) if names else None, commit)

    def _edit_riser(self, event) -> None:
        hit = self._clicked(self.riser_tree, event)
        if not hit or hit[1] != "balancing":
            return
        item = hit[0]
        names = {_(label): key for key, label in BALANCING.items()}

        def commit(choice):
            for target in self._targets(self.riser_tree, item):
                self._riser_settings(target)["balancing"] = names[choice]
            self._refresh()

        self._edit_cell(self.riser_tree, item, "balancing", self.riser_tree.set(item, "balancing"), list(names), commit)

    def _riser_settings(self, key: str) -> dict:
        """ The saved settings of the riser "pump/riser": of a suggested one by its number, which stays with its
        radiators, of one you named by its name. """
        number = self.riser_numbers.get(key)
        if number is not None:
            return self.data["suggestedRisers"][number]
        return self.data["risers"].setdefault(key, {})

    def _balancing(self, key: str) -> str:
        number = self.riser_numbers.get(key)
        entry = self.data["risers"].get(key) if number is None else self.data["suggestedRisers"].get(number)
        balancing = entry.get("balancing") if isinstance(entry, dict) else None
        return balancing if balancing in BALANCING else "none"

    # -- pumps and valve series --

    def _selected_ids(self) -> list[dict]:
        return run_tapir("GetSelectedElements").get("elements", [])

    def _pump_row(self) -> str | None:
        selection = self.pump_tree.selection()
        if selection:
            return selection[0]
        if len(self.data["pumps"]) == 1:
            return next(iter(self.data["pumps"]))
        self.window.set_status(_("Select a pump's row first."), "warning")
        return None

    def add_pump(self) -> None:
        index = len(self.data["pumps"]) + 1
        while f"P{index}" in self.data["pumps"]:
            index += 1
        self.data["pumps"][f"P{index}"] = {}
        self._refresh()

    def remove_pump(self) -> None:
        name = self._pump_row()
        if name is None:
            return
        if len(self.data["pumps"]) < 2:
            self.window.set_status(_("A circuit needs at least one pump."), "warning")
            return
        del self.data["pumps"][name]
        for entry in self.data["radiators"].values():
            if entry.get("pump") == name:
                entry.pop("pump", None)
        self._refresh()

    def pump_location(self) -> None:
        name = self._pump_row()
        if name is None:
            return
        selected = self._selected_ids()
        if not selected:
            self.window.set_status(_("Select the pump or heat generator in Archicad first."), "warning")
            return
        element = {"elementId": selected[0]["elementId"]}
        location = self._element_locations([element])[0]
        if not location or "x" not in location:
            self.window.set_status(_("The position of the selected element could not be read."), "warning")
            return
        self.data["pumps"][name] = {**location, "element": element["elementId"]["guid"]}
        self._refresh()
        self.window.set_status(_("The location of {pump} is taken from the selected element.", pump=name), "ok")

    def _element_locations(self, elements: list[dict]) -> list[dict | None]:
        """ Where each element is now: {"x", "y", "z", "type"}, the middle of its plan box; {} when its position
        cannot be read, None when the model holds no such element. """
        details = get_details_of_elements(elements, ["type", "floorIndex", "details"])
        try:
            boxes = run_tapir("Get2DBoundingBoxes", {"elements": elements}).get("boundingBoxes2D", [])
        except ArchicadError as e:
            print(f"No plan box: {e}")
            boxes = []
        locations: list[dict | None] = []
        for index in range(len(elements)):
            detail = details[index] if index < len(details) and isinstance(details[index], dict) else {}
            if "error" in detail:
                locations.append(None)
                continue
            d = detail.get("details") or {}
            origin = d.get("origin") if isinstance(d.get("origin"), dict) else {}
            item = boxes[index] if index < len(boxes) and isinstance(boxes[index], dict) else {}
            box = item.get("boundingBox2D", item)
            if "xMin" in box:
                x, y = 0.5 * (float(box["xMin"]) + float(box["xMax"])), 0.5 * (float(box["yMin"]) + float(box["yMax"]))
            elif "x" in origin and "y" in origin:
                x, y = float(origin["x"]), float(origin["y"])
            else:
                locations.append({})
                continue
            floor = int(detail.get("floorIndex", 0))
            z = float(origin["z"]) if "z" in origin else \
                (self.model.stories.get(floor, {}).get("level", 0.0) if self.model else 0.0)
            locations.append({"x": x, "y": y, "z": z, "type": str(detail.get("type") or "")})
        return locations

    def _follow_pumps(self) -> list[str]:
        """ Takes the position of every pump linked to an element from the model again, as the element may have moved.
        One whose element is gone loses its location and takes the next pump found, else an assumed one. A position
        that is linked to no element is yours and stays. Returns the pumps that moved or lost their element. """
        linked = [(name, p) for name, p in self.data["pumps"].items() if p.get("element")]
        if not linked:
            return []
        changed = []
        locations = self._element_locations([{"elementId": {"guid": p["element"]}} for _name, p in linked])
        for (name, pump), location in zip(linked, locations):
            if location is None:
                self.data["pumps"][name] = {}
                changed.append(name)
            elif "x" in location:
                if "x" in pump and math.dist([pump[c] for c in "xyz"], [location[c] for c in "xyz"]) > 0.001:
                    changed.append(name)
                pump.update(location)
        return changed

    def assign_pump(self) -> None:
        name = self._pump_row()
        if name is None:
            return
        selected = {e["elementId"]["guid"] for e in self._selected_ids()}
        guids = [g for g, r in self.rads.items() if g in selected or r.get("room") in selected]
        if not guids:
            self.window.set_status(_("Select the radiators or their zones in Archicad first."), "warning")
            return
        for guid in guids:
            self.data["radiators"].setdefault(guid, {})["pump"] = name
        self._refresh()
        self.window.set_status(_("{count} radiator(s) assigned to {pump}.", count=len(guids), pump=name), "ok")

    def edit_series(self, new: bool = False) -> None:
        selection = self.series_tree.selection()
        name = "" if new or not selection else selection[0]
        entry = dict(self.data["series"].get(name) or {})
        dialog = tk.Toplevel(self.window.root)
        dialog.title(_("Valve series"))
        dialog.transient(self.window.root)
        dialog.attributes("-topmost", True)
        frame = ttk.Frame(dialog, padding=12)
        frame.pack(fill="both", expand=True)
        name_var = tk.StringVar(value=name)
        kinds = {_(label): key for key, label in VALVE_KINDS.items()}
        kind_var = tk.StringVar(value=_(VALVE_KINDS[entry.get("kind", "presettable")]))
        min_var = tk.StringVar(value=str(entry.get("minDp", "")))
        ttk.Label(frame, text=_("Name (manufacturer and series)")).grid(row=0, column=0, sticky="w")
        ttk.Entry(frame, textvariable=name_var, width=40).grid(row=0, column=1, sticky="w", padx=(8, 0))
        ttk.Label(frame, text=_("Kind")).grid(row=1, column=0, sticky="w", pady=(6, 0))
        ttk.Combobox(frame, textvariable=kind_var, values=list(kinds), state="readonly", width=38).grid(
            row=1, column=1, sticky="w", padx=(8, 0), pady=(6, 0))
        ttk.Label(frame, text=_("kv per setting, setting=kv; ...")).grid(row=2, column=0, sticky="nw", pady=(6, 0))
        text = tk.Text(frame, width=40, height=5)
        text.insert("1.0", entry.get("settings", ""))
        text.grid(row=2, column=1, sticky="w", padx=(8, 0), pady=(6, 0))
        ttk.Label(frame, text=_("Minimum pressure drop (automatic flow limitation), kPa")).grid(
            row=3, column=0, sticky="w", pady=(6, 0))
        ttk.Entry(frame, textvariable=min_var, width=10).grid(row=3, column=1, sticky="w", padx=(8, 0), pady=(6, 0))
        ttk.Label(frame, text=_("Example: 1=0.05; 2=0.09; 3=0.14; 4=0.22; 5=0.32; 6=0.45 (from the valve's data "
                                "sheet, kv in m³/h at the valve's P-band)"), style="Muted.TLabel", wraplength=520).grid(
            row=4, column=0, columnspan=2, sticky="w", pady=(8, 0))

        def ok():
            new_name = name_var.get().strip()
            if not new_name:
                return
            kind = kinds.get(kind_var.get(), "presettable")
            settings = text.get("1.0", "end").strip()
            if kind == "presettable" and not parse_settings(settings):
                self.window.set_status(_("Enter the kv per setting as setting=kv; ..."), "warning")
                return
            if name and name != new_name:
                self.data["series"].pop(name, None)
                for r in self.data["radiators"].values():
                    if r.get("series") == name:
                        r["series"] = new_name
            self.data["series"][new_name] = {"kind": kind, "settings": settings, "minDp": min_var.get().strip()}
            dialog.destroy()
            self._refresh()

        buttons = ttk.Frame(frame)
        buttons.grid(row=5, column=0, columnspan=2, sticky="e", pady=(10, 0))
        ttk.Button(buttons, text=_("Cancel"), command=dialog.destroy).pack(side="right", padx=(6, 0))
        ttk.Button(buttons, text="OK", command=self.window.guarded(ok)).pack(side="right")

    def remove_series(self) -> None:
        for name in self.series_tree.selection():
            self.data["series"].pop(name, None)
        self._refresh()

    def _series(self) -> dict[str, dict]:
        result = {}
        for name, entry in self.data["series"].items():
            if not isinstance(entry, dict):
                continue
            result[name] = {"kind": entry.get("kind", "presettable"), "settings": parse_settings(entry.get("settings")),
                            "minDp": parse_number(entry.get("minDp"))}
        return result

    # -- start and saved entries --

    def load(self) -> None:
        """ Reads only the project's name and the saved entries: the model is read with Read model. """
        try:
            info = run_command("GetProductInfo")
            self.archicad_version = f"Archicad {info.get('version', '')} {info.get('languageCode', '')} " \
                                    f"({info.get('buildNumber', '')})"
        except ArchicadError:
            self.archicad_version = "Archicad"
        try:
            project = run_tapir("GetProjectInfo")
            self.project_name = "Untitled" if project.get("isUntitled") else str(project.get("projectName") or "Untitled")
            self.project_location = "" if project.get("isUntitled") else \
                str(project.get("projectLocation") or project.get("projectPath") or "")
        except ArchicadError:
            self.project_name = "Untitled"
            self.project_location = ""
        self._load_data()
        self.window.set_status(_("Press Read model to read the rooms and radiators."))

    def _data_file(self) -> Path | None:
        """ The file of this project's entries: its name and a hash of where it is saved, so projects of the same
        name in other folders get files of their own. None for a project not saved yet: every untitled project
        would share one file, so its entries are kept only while the window is open. """
        if not self.project_location:
            return None
        name = re.sub(r"[^\w\- ]+", "_", self.project_name).strip() or "Project"
        key = hashlib.sha256(self.project_location.encode("utf-8")).hexdigest()[:12]
        return settings_folder() / "HydraulicBalancing" / f"{name} {key}.json"

    def _old_data_file(self) -> Path | None:
        """ Where the test versions of #4337 kept the entries, by the project name alone: read only while the
        project's own file does not exist yet, so the entries made so far carry over. """
        if not self.project_location:
            return None
        name = re.sub(r"[^\w\- ]+", "_", self.project_name).strip() or "Untitled"
        return settings_folder() / "HydraulicBalancing" / f"{name}.json"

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
        if not isinstance(data, dict):
            data = {}
        for key in self.data:
            if isinstance(data.get(key), dict):
                self.data[key] = data[key]
        self.risers_by_name = bool(data) and "suggestedRisers" not in data
        self.data["suggestedRisers"] = {
            number: riser for number, riser in self.data["suggestedRisers"].items()
            if isinstance(riser, dict) and isinstance(riser.get("members"), list)
            and isinstance(riser.get("x"), (int, float)) and isinstance(riser.get("y"), (int, float))}
        for key, var in self.parameter_vars.items():
            if isinstance(self.data["parameters"].get(key), str):
                var.set(self.data["parameters"][key])
        for key, var in self.doc_vars.items():
            if isinstance(self.data["docs"].get(key), str):
                var.set(self.data["docs"][key])
        if self.data["scope"].get("mode") in ("all", "selection"):
            self.scope.set(self.data["scope"]["mode"])
        if isinstance(data.get("visibleOnly"), bool):
            self.visible_only.set(data["visibleOnly"])
        language = read_global_settings().get("language")
        if language in LANGUAGES:
            self.language.set(_(LANGUAGES[language]))
        for name, tree in self.trees.items():
            widths = self.data["widths"].get(name)
            if isinstance(widths, dict):
                for column, width in widths.items():
                    if column in tree["columns"] and isinstance(width, int) and width > 10:
                        tree.column(column, width=width)
        self._show_scope()

    def save_data(self) -> None:
        self.data["parameters"] = {key: var.get() for key, var in self.parameter_vars.items()}
        self.data["docs"] = {key: var.get() for key, var in self.doc_vars.items()}
        self.data["scope"]["mode"] = self.scope.get()
        self.data["visibleOnly"] = bool(self.visible_only.get())
        if self.properties:
            # by the property's GUID, so a same-named property of another group is never taken instead
            self.data["sources"] = {key: self._property_guid(var.get()) for key, var in self.source_vars.items()}
            self.data["write"] = {key: self._property_guid(var.get()) for key, var in self.write_targets.items()}
        self.data["widths"] = {name: {c: int(tree.column(c, "width")) for c in tree["columns"]}
                               for name, tree in self.trees.items()}
        for guid, rad in self.rads.items():
            self.data["radiators"].setdefault(guid, {})["snapshot"] = self._radiator_snapshot(rad)
        for guid, room in self.rooms.items():
            self.data["rooms"].setdefault(guid, {})["snapshot"] = self._room_snapshot(room)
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

    @staticmethod
    def _radiator_snapshot(rad: dict) -> dict:
        return {"part": rad["part"], "length": round(rad["length"], 3), "height": round(rad["height"], 3),
                "room": rad["room"] or ""}

    @staticmethod
    def _room_snapshot(room: dict) -> dict:
        return {"name": room["name"], "area": round(room["area"], 2),
                "load": round(room["load"]) if room["load"] is not None else None}

    def _status_of(self, saved: dict | None, snapshot: dict) -> str:
        if not isinstance(saved, dict) or not isinstance(saved.get("snapshot"), dict):
            return "new"
        return "changed" if saved["snapshot"] != snapshot else ""

    # -- the inputs --

    def _parameter(self, key: str) -> tuple[float | None, str, str]:
        """ The value of a project input, where it comes from and its reference. """
        parameter = PARAMETER_BY_KEY[key]
        value = parse_number(self.parameter_vars[key].get())
        default = parameter["default"]
        if value is None:
            return None, "missing", _(parameter["ref"])
        if default is not None and abs(value - default) < 1e-9:
            return value, parameter["kind"], _(parameter["ref"])
        return value, "entry", ""

    def _show_parameter_source(self, key: str) -> None:
        _value, source, ref = self._parameter(key)
        text = _(SOURCES[source])
        if source == "missing" and PARAMETER_BY_KEY[key]["default"] is None:
            text = _("not checked")
        self.parameter_sources[key].configure(text=text)

    def _parameter_changed(self, key: str) -> None:
        self._show_parameter_source(key)
        if self.result is not None:
            self._inputs_changed()
            self.window.set_status(_("The inputs changed: press Calculate again."), "warning")

    def _inputs_changed(self) -> None:
        """ An input changed: the results shown no longer belong to the inputs, so they are neither exported nor
        written until the next Calculate. """
        if self.result is not None:
            self.stale = True
            self.result_note.configure(text=_("The inputs changed: press Calculate again. The results below are those "
                                              "of the inputs before; they are not exported or written to the model."),
                                       foreground="#c62828")

    def _source_text(self, source: str, ref: str = "") -> str:
        return _(SOURCES[source]) + (f" ({ref})" if ref else "")

    def take_scope(self) -> None:
        selected = self._selected_ids()
        if not selected:
            self.window.set_status(_("Select the zones and radiators of the building or circuit in Archicad first."),
                                   "warning")
            return
        self.data["scope"]["guids"] = [e["elementId"]["guid"] for e in selected]
        self.scope.set("selection")
        self._show_scope()
        self.window.set_status(_("{count} element(s) taken. Press Read model.", count=len(selected)), "ok")

    def _show_scope(self) -> None:
        count = len(self.data["scope"].get("guids") or [])
        self.scope_note.configure(text=_("{count} element(s) taken from the selection. Only the selected radiators "
                                         "and zones (and the rooms of those radiators) are read and shown; switch to "
                                         "the whole model and press Read model to go back.", count=count))

    # -- reading the model --

    def _progress(self, text: str, done: int = 0, total: int = 0) -> None:
        self.window.set_status(text + (f" {done} / {total}" if total else ""))
        self.window.root.update()
        if show_progress(text, done, total):
            raise Stopped()

    def _load_properties(self) -> None:
        try:
            properties = run_tapir("GetAllProperties").get("properties", [])
        except ArchicadError as e:
            print(f"No properties: {e}")
            properties = []
        self.properties = {}
        self.property_labels = {}
        for p in properties:
            # single values and single-choice enumerations (read as their display text, e.g. a radiator type)
            collection = p.get("propertyCollectionType", "Single")
            guid = str((p.get("propertyId") or {}).get("guid") or "").lower()
            if not guid or collection not in ("Single", "SingleChoiceEnumeration"):
                continue
            # a built-in group and a project's own group may have the same name (Heizung in a German Archicad):
            # the label says which, and the choice is kept by the property's GUID
            built_in = p.get("propertyType") in BUILT_IN
            label = f"{p.get('propertyGroupName', '')} / {p.get('propertyName', '')} " + \
                    (_("(built-in)") if built_in else _("(project-specific)"))
            if label in self.properties:
                label += f" {{{guid[:8]}}}"
            self.properties[label] = {"id": p["propertyId"], "guid": guid, "type": p.get("propertyValueType"),
                                      "builtIn": built_in,
                                      "editable": bool(p.get("propertyIsEditable")) and collection == "Single"}
            self.property_labels[guid] = label
        readable = [""] + sorted(self.properties, key=str.lower)
        editable = [""] + sorted((label for label, p in self.properties.items()
                                  if p["editable"] and p["type"] in ("Real", "Integer", "String")), key=str.lower)
        for box in self.source_boxes:
            box.configure(values=readable)
        for box in self.write_boxes:
            box.configure(values=editable)
        for key, var in self.source_vars.items():
            var.set(self._saved_property(self.data["sources"].get(key), var.get(), readable))
        for key, var in self.write_targets.items():
            var.set(self._saved_property(self.data["write"].get(key), var.get(), editable))

    def _saved_property(self, saved, current: str, offered: list[str]) -> str:
        """ The label of a saved property choice: by its GUID; a choice saved by an older version as
        "group / name" is matched by its name, the project's own property first. """
        if isinstance(saved, str) and saved:
            label = self.property_labels.get(saved.lower())
            if label in offered:
                return label
            matches = [label for label in offered if label and label.rsplit(" (", 1)[0] == saved]
            matches.sort(key=lambda label: self.properties[label]["builtIn"])
            if matches:
                return matches[0]
        return current if current in offered else ""

    def _property_guid(self, label: str) -> str:
        return self.properties[label]["guid"] if label in self.properties else ""

    def read_model(self) -> None:
        selection = None
        if self.scope.get() == "selection":
            guids = self.data["scope"].get("guids") or []
            if not guids:
                self.window.set_status(_("Pick the elements with Use the selection first, or read the whole model."),
                                       "warning")
                return
            selection = [{"elementId": {"guid": g}} for g in guids]
        reader = ModelReader(self._progress, bool(self.visible_only.get()), selection)
        before = self.model, self.values
        try:
            with self.window.busy(_("Reading the model...")):
                self._load_properties()
                reader.read()
                self.model = reader
                reader.place(self._radiator_guids() + self._pump_guids())
                self._progress(_("Reading the properties..."))
                self._read_values()
                moved = self._follow_pumps()
        except Stopped:
            self.model, self.values = before
            self.window.set_status(_("Stopped."), "warning")
            return
        except ArchicadError:
            self.model, self.values = before
            raise
        finally:
            end_progress()
        self._refresh()
        rooms = sum(1 for r in self.rooms.values() if r["load"])
        message = _("{zones} zone(s) and {objects} object(s) read: {radiators} radiator(s), {rooms} room(s) with a "
                    "heat load. ", zones=len(reader.zones), objects=len(reader.objects), radiators=len(self.rads),
                    rooms=rooms)
        if reader.hidden:
            message += _("{count} element(s) the current view hides are left out. ", count=reader.hidden)
        if moved:
            message += _("{pumps}: moved or deleted in the model; check the location on the Network and pumps tab. ",
                         pumps=", ".join(moved))
        if self._data_file() is None:
            message += _("The project is not saved yet: your entries are kept only while this window is open. ")
        if not self.rads:
            message += _("Mark the radiators' library parts on the Project tab. ")
        if not self.source_vars["load"].get():
            message += _("Pick the zone property with the heat load on the Project tab, or enter the loads on the "
                         "Rooms tab. ")
        self.window.set_status(message, "ok" if self.rads and rooms else "warning")

    def _read_values(self) -> None:
        """ The values of the properties picked on the Project tab, of the zones and the radiators. """
        self.values = {}
        if self.model is None:
            return
        # the valves of the MEP network (accessories) are read like the radiators, for their valve series
        valves = [g for g, e in self.model.mep_elements.items() if e["type"] == "Accessory"]
        groups = {"zones": list(self.model.zones), "radiators": self._radiator_guids() + valves}
        for of, guids in groups.items():
            roles = [(key, self.properties[self.source_vars[key].get()]["id"]) for key, _label, o in PROPERTY_ROLES
                     if o == of and self.source_vars[key].get() in self.properties]
            if not roles or not guids:
                continue
            for start in range(0, len(guids), 500):
                chunk = guids[start:start + 500]
                parameters = {"elements": [{"elementId": {"guid": g}} for g in chunk],
                              "properties": [{"propertyId": pid} for _key, pid in roles]}
                try:
                    answer = run_tapir("GetPropertyValuesOfElements", {**parameters, "useSIUnits": True})
                except ArchicadError:
                    answer = run_tapir("GetPropertyValuesOfElements", parameters)
                for guid, entry in zip(chunk, answer.get("propertyValuesForElements", [])):
                    if not isinstance(entry, dict) or "error" in entry:
                        continue
                    for (key, _pid), item in zip(roles, entry.get("propertyValues") or []):
                        value = (item.get("propertyValue") or {}).get("value") if isinstance(item, dict) else None
                        if value is not None and str(value).strip() != "":
                            self.values.setdefault(guid, {})[key] = value

    def _sources_changed(self) -> None:
        if self.model is None:
            return
        with self.window.busy(_("Reading the properties...")):
            self._read_values()
        self._refresh()

    def _role(self, libpart: str) -> str:
        role = self.data["libparts"].get(libpart)
        if role in ROLES:
            return role
        return suggested_role(libpart)

    def _radiator_guids(self) -> list[str]:
        if self.model is None:
            return []
        return [g for g, o in self.model.objects.items() if self._role(o["libpart"]) == "radiator"]

    def _pump_guids(self) -> list[str]:
        if self.model is None:
            return []
        return [g for g, o in self.model.objects.items() if self._role(o["libpart"]) == "pump"]

    def _roles_changed(self) -> None:
        with self.window.busy(_("Reading the properties...")):
            self.model.place(self._radiator_guids() + self._pump_guids())
            self._read_values()
        self._refresh()

    def _room_zones(self) -> list[dict]:
        if self.model is None:
            return []
        return [z for z in self.model.zones.values()
                if not z["container"] and self.data["categories"].get(z["category"], "room") == "room"]

    def _story_name(self, floor: int) -> str:
        return self.model.stories.get(floor, {}).get("name", str(floor)) if self.model else str(floor)

    def _zone_label(self, guid: str | None) -> str:
        zone = self.model.zones.get(guid) if self.model and guid else None
        return f"{zone['number']} {zone['name']}".strip() if zone else ""

    # -- what the model and the entries give --

    def _has_load(self, guid: str) -> bool:
        """ Whether the zone carries a heat load (your entry or the picked property) and is heated by radiators. """
        entry = self.data["rooms"].get(guid) or {}
        if entry.get("heating") in ("other", "none"):
            return False
        load = parse_number(entry.get("load"))
        if load is None:
            load = parse_number(self.values.get(guid, {}).get("load"))
        return bool(load)

    def _find_room(self, o: dict, zones: list[dict]) -> tuple[str | None, str]:
        """ The room a radiator stands in: of the zones holding its middle, the smallest that carries a heat load,
        else the nearest outline of a zone with a heat load within NICHE (niches, radiators in front of the
        outline), else the smallest zone holding it or the nearest within NICHE. Overlapping zone sets of other
        categories (areas, fire compartments) carry no heat load, so the room that does wins. """
        point = (o["x"], o["y"])
        near = [z for z in zones if z["floor"] == o["floor"] or z["bottom"] - 0.3 <= o["z"] <= z["top"]]
        inside = [z for z in near if in_zone(point, z)]
        loaded_inside = [z for z in inside if self._has_load(z["guid"])]
        if loaded_inside:
            return min(loaded_inside, key=lambda z: z["area"])["guid"], "model"
        nearest = {}
        holding = {z["guid"] for z in inside}
        for z in near:
            if z["guid"] in holding or not near_box(point, z, NICHE):
                continue
            d = min([ring_distance(point, z["outline"])] + [ring_distance(point, h) for h in z["holes"]])
            if d < NICHE:
                nearest[z["guid"]] = (d, z)
        loaded_near = [(d, z) for d, z in nearest.values() if self._has_load(z["guid"])]
        if loaded_near:
            return min(loaded_near, key=lambda item: item[0])[1]["guid"], "near"
        if inside:
            return min(inside, key=lambda z: z["area"])["guid"], "model"
        if nearest:
            return min(nearest.values(), key=lambda item: item[0])[1]["guid"], "near"
        return None, "missing"

    def _nearest_radiators(self, guid: str, count: int = 3) -> list[tuple[float, str]]:
        """ The radiators on the storey of a zone nearest to its outline (0 inside it), with their distance, so you
        can tell whether the zone or the radiator is wrong. """
        zone = self.model.zones[guid]
        found = []
        for g, r in self.rads.items():
            if r["kind"] != "radiator" or not (r["floor"] == zone["floor"] or zone["bottom"] - 0.3 <= r["z"] <= zone["top"]):
                continue
            point = (r["x"], r["y"])
            d = 0.0 if in_zone(point, zone) else ring_distance(point, zone["outline"])
            found.append((d, g))
        found.sort(key=lambda item: item[0])
        return found[:count]

    def _type_info(self, name: str) -> dict:
        """ The standard output data of a radiator type: your entries, else the suggestion for a panel type. """
        entry = self.data["types"].get(name) or {}
        panel = panel_type(name, self.model is not None and name in self.model.parts)
        suggestion = PANEL_OUTPUT.get(panel) if panel else None
        info = {"basis": entry.get("basis", "metre"), "value": parse_number(entry.get("value")),
                "height": parse_number(entry.get("height")), "section": parse_number(entry.get("section")),
                "exponent": parse_number(entry.get("exponent")), "source": "entry", "ref": ""}
        if info["value"] is None:
            if suggestion is not None and info["basis"] == "metre":
                info["value"], info["source"] = suggestion, "suggested"
                info["height"] = info["height"] or 0.6
                info["ref"] = _("typical value of a panel radiator type {type}, 600 mm high: enter the manufacturer's",
                                type=panel)
            else:
                info["source"] = "missing"
        if info["basis"] == "metre" and info["height"] is None:
            info["height"] = 0.6
        if info["basis"] == "section" and info["section"] is None:
            info["section"] = 0.06
        return info

    def _found_pumps(self) -> list[dict]:
        """ The pumps found in the model: library part objects by their name, and pumps drawn inline in an MEP
        route (MEP accessories or equipment) by their ID. """
        found = []
        for guid in self._pump_guids():
            o = self.model.objects[guid]
            found.append({"x": o["x"], "y": o["y"], "z": o["z"], "element": guid, "type": "Object", "found": True})
        for guid in self.model.inline_pumps():
            e = self.model.mep_elements[guid]
            if "position" in e:
                x, y, z = e["position"]
                found.append({"x": x, "y": y, "z": z, "element": guid, "type": e["type"], "found": True})
        return found

    def _ensure_pumps(self) -> None:
        found = self._found_pumps()
        if not self.data["pumps"]:
            for index, pump in enumerate(found, start=1):
                self.data["pumps"][f"P{index}"] = pump
            if not self.data["pumps"]:
                self.data["pumps"]["P1"] = {}
            return
        # a pump without a location takes the next pump found in the model that no pump is linked to yet
        linked = {str(p.get("element") or "").lower() for p in self.data["pumps"].values()}
        free = [p for p in found if p["element"].lower() not in linked]
        for name, pump in self.data["pumps"].items():
            if "x" not in pump and free:
                self.data["pumps"][name] = free.pop(0)

    def _refresh(self) -> None:
        if self.model is None:
            return
        self._inputs_changed()
        self._ensure_pumps()
        zones = self._room_zones()
        exponent_default = self._parameter("exponent")[0] or 1.3
        pumps = self.data["pumps"]
        located = {n: p for n, p in pumps.items() if "x" in p}
        self.rads = {}
        for guid in self._radiator_guids():
            o = self.model.objects[guid]
            entry = self.data["radiators"].get(guid) or {}
            values = self.values.get(guid, {})
            if entry.get("room") in self.model.zones:
                room, room_source = entry["room"], "entry"
            else:
                room, room_source = self._find_room(o, zones)
            if entry.get("type"):
                type_name, type_source = entry["type"], "entry"
            elif values.get("type") is not None:
                type_name, type_source = str(values["type"]).strip(), "model"
            else:
                type_name, type_source = o["libpart"], "model"
            info = self._type_info(type_name)
            standard, standard_source, standard_ref = None, "missing", ""
            if parse_number(entry.get("standard")):
                standard, standard_source = parse_number(entry["standard"]), "entry"
            elif (parse_number(values.get("standard")) or 0) > 0:
                standard, standard_source = parse_number(values["standard"]), "model"
            elif info["value"] is not None:
                standard = standard_output(info["basis"], info["value"], o["length"], o["height"],
                                           info["height"] or 0.6, info["section"])
                standard_source = info["source"] if standard is not None else "missing"
                standard_ref = _("type {type} and the size", type=type_name)
            design, design_source = None, ""
            if (parse_number(entry.get("design")) or 0) > 0:
                design, design_source = parse_number(entry["design"]), "entry"
            elif (parse_number(values.get("design")) or 0) > 0:
                design, design_source = parse_number(values["design"]), "model"
            # the radiator's own design room temperature (an engineer's value), which replaces the room's
            design_theta, design_theta_source = None, ""
            if parse_number(entry.get("designTheta")) is not None:
                design_theta, design_theta_source = parse_number(entry["designTheta"]), "entry"
            elif parse_number(values.get("designTheta")) is not None:
                design_theta, design_theta_source = parse_number(values["designTheta"]), "model"
            if entry.get("pump") in pumps:
                pump = entry["pump"]
            elif located:
                pump = min(located, key=lambda n: abs(located[n]["x"] - o["x"]) + abs(located[n]["y"] - o["y"])
                           + abs(located[n]["z"] - o["z"]))
            else:
                pump = next(iter(pumps))
            riser, riser_source = "", ""
            if entry.get("riser"):
                riser, riser_source = entry["riser"], "entry"
            elif values.get("riser") is not None:
                riser, riser_source = str(values["riser"]).strip(), "model"
            series = ""
            if entry.get("series") in self.data["series"]:
                series = entry["series"]
            elif values.get("series") is not None and str(values["series"]).strip() in self.data["series"]:
                series = str(values["series"]).strip()
            self.rads[guid] = {
                "guid": guid, "elementId": {"guid": guid}, "floor": o["floor"], "part": o["libpart"],
                "x": o["x"], "y": o["y"], "z": o["z"], "length": o["length"], "height": o["height"],
                "room": room, "roomSource": room_source, "type": type_name, "typeSource": type_source,
                "standard": standard, "standardSource": standard_source, "standardRef": standard_ref,
                "design": design, "designSource": design_source, "theta": design_theta,
                "thetaSource": design_theta_source,
                "exponent": info["exponent"] or exponent_default,
                "kind": entry.get("kind") if entry.get("kind") in KINDS else "radiator", "pump": pump,
                "riser": riser, "riserSource": riser_source, "series": series,
                "seriesValue": str(values.get("series") or "").strip(),
                "typeValue": values.get("type"), "standardValue": values.get("standard"), "riserValue": values.get("riser")}
            self.rads[guid]["status"] = self._status_of(self.data["radiators"].get(guid),
                                                        self._radiator_snapshot(self.rads[guid]))
        self._suggest_risers()
        if self.model.selection is None:
            room_guids = {z["guid"] for z in zones}
        else:
            chosen = set(self.data["scope"].get("guids") or [])
            room_guids = {z["guid"] for z in zones if z["guid"] in chosen} | \
                         {r["room"] for r in self.rads.values() if r["room"]}
        theta_default = self._parameter("roomTemperature")[0] or 20.0
        self.rooms = {}
        for guid in room_guids:
            zone = self.model.zones[guid]
            entry = self.data["rooms"].get(guid) or {}
            values = self.values.get(guid, {})
            if parse_number(entry.get("load")) is not None:
                load, load_source = parse_number(entry["load"]), "entry"
            elif parse_number(values.get("load")) is not None:
                load, load_source = parse_number(values["load"]), "model"
            else:
                load, load_source = None, "missing"
            if parse_number(entry.get("theta")) is not None:
                theta, theta_source = parse_number(entry["theta"]), "entry"
            elif parse_number(values.get("theta")) is not None:
                theta, theta_source = parse_number(values["theta"]), "model"
            else:
                theta, theta_source = theta_default, "suggested"
            radiators = [g for g, r in self.rads.items() if r["room"] == guid]
            room = {"guid": guid, "elementId": zone["elementId"], "floor": zone["floor"], "number": zone["number"],
                    "name": zone["name"], "area": zone["area"], "load": load, "loadSource": load_source,
                    "theta": theta, "thetaSource": theta_source,
                    "heating": entry.get("heating") if entry.get("heating") in HEATING else "radiators",
                    "radiators": radiators,
                    "standard": sum(self.rads[g]["standard"] or 0.0 for g in radiators
                                    if self.rads[g]["kind"] == "radiator")}
            room["status"] = self._status_of(self.data["rooms"].get(guid), self._room_snapshot(room))
            self.rooms[guid] = room
        self._show_parts()
        self._show_categories()
        self._show_rooms()
        self._show_radiators()
        self._show_types()
        self._show_network()
        self._model_check()

    def _suggest_risers(self) -> None:
        """ Radiators of a pump on different storeys standing over each other are suggested as one riser. """
        taken = {r["riser"] for r in self.rads.values() if r["riser"]}
        stacks = stacked([r for r in self.rads.values() if not r["riser"] and r["kind"] == "radiator"])
        saved = self.data["suggestedRisers"]
        numbers = number_risers(stacks, saved, self.model.objects, lambda n: _("R{number}", number=n) not in taken)
        self.riser_numbers = {}
        for stack, number in zip(stacks, numbers):
            name = _("R{number}", number=number)
            key = f"{stack[0]['pump']}/{name}"
            self.riser_numbers[key] = number
            for r in stack:
                r["riser"], r["riserSource"] = name, "suggested"
            if self.risers_by_name and key in self.data["risers"]:
                saved[number].update(self.data["risers"].pop(key))
        if stacks:
            self.risers_by_name = False

    # -- showing --

    def _show_parts(self) -> None:
        tree = self.part_tree
        tree.delete(*tree.get_children())
        counts: dict[str, int] = {}
        for o in self.model.objects.values():
            counts[o["libpart"]] = counts.get(o["libpart"], 0) + 1
        # radiators and pumps first, then the rest by how often they are placed
        for name in sorted(counts, key=lambda n: (self._role(n) == "none", -counts[n], n.lower())):
            tree.insert("", "end", iid=name, values=(name, counts[name], _(ROLES[self._role(name)])))

    def _show_categories(self) -> None:
        tree = self.category_tree
        tree.delete(*tree.get_children())
        counts: dict[str, int] = {}
        for z in self.model.zones.values():
            if not z["container"]:
                counts[z["category"]] = counts.get(z["category"], 0) + 1
        for guid, count in sorted(counts.items(), key=lambda item: self.model.categories.get(item[0], "").lower()):
            use = self.data["categories"].get(guid, "room")
            tree.insert("", "end", iid=guid or "-", values=(self.model.categories.get(guid, "–"), count,
                                                            _(CATEGORY_USES.get(use, "Room"))))

    def _show_rooms(self) -> None:
        tree = self.room_tree
        tree.delete(*tree.get_children())
        if self.model is None:
            return
        only = bool(self.rooms_relevant.get())
        for guid, room in sorted(self.rooms.items(), key=lambda item: (item[1]["floor"], item[1]["number"])):
            if only and not room["load"] and not room["radiators"]:
                continue
            notes = []
            if room["load"] and room["heating"] == "radiators" and not room["radiators"]:
                notes.append(_("heated, but no radiator"))
            if room["radiators"] and not room["load"] and room["heating"] == "radiators":
                notes.append(_("radiators, but no heat load"))
            if self.result is not None and not self.stale and self.missing.get(guid, 0.0) >= 0.5:
                notes.append(_("stays cold: {missing} W missing", missing=fmt(self.missing[guid])))
            tree.insert("", "end", iid=guid, tags=("check",) if room["status"] or notes else (), values=(
                _(room["status"]) if room["status"] else "", self._story_name(room["floor"]), room["number"],
                room["name"], fmt(room["load"]), _(SOURCES[room["loadSource"]]), fmt(room["theta"], 1),
                _(SOURCES[room["thetaSource"]]), _(HEATING[room["heating"]]), len(room["radiators"]),
                fmt(room["standard"]) if room["radiators"] else "", "; ".join(notes)))

    def _show_radiators(self) -> None:
        tree = self.radiator_tree
        tree.delete(*tree.get_children())
        for guid, r in sorted(self.rads.items(), key=lambda item: (item[1]["floor"], self._zone_label(item[1]["room"]))):
            problem = r["room"] is None or r["standard"] is None or r["length"] <= EPSILON
            tree.insert("", "end", iid=guid, tags=("error",) if problem else ("check",) if r["status"] else (), values=(
                _(r["status"]) if r["status"] else "", self._story_name(r["floor"]),
                self._zone_label(r["room"]) or _("no room"),
                _("nearest room") if r["roomSource"] == "near" else _(SOURCES[r["roomSource"]]),
                r["part"], r["type"], _(SOURCES[r["typeSource"]]), fmt(r["length"], 2), fmt(r["height"], 2),
                fmt(r["standard"]), self._source_text(r["standardSource"], r["standardRef"]),
                fmt(r["design"]), _(SOURCES[r["designSource"]]) if r["designSource"] else "",
                fmt(r["theta"], 1), _(SOURCES[r["thetaSource"]]) if r["thetaSource"] else "", fmt(r["exponent"], 2),
                _(KINDS[r["kind"]]), r["pump"], r["riser"], r["series"]))

    def _show_types(self) -> None:
        tree = self.type_tree
        tree.delete(*tree.get_children())
        counts: dict[str, int] = {}
        for r in self.rads.values():
            if r["standardSource"] not in ("entry", "model"):
                counts[r["type"]] = counts.get(r["type"], 0) + 1
        for name in sorted(counts, key=str.lower):
            info = self._type_info(name)
            tree.insert("", "end", iid=name, tags=("error",) if info["source"] == "missing" else
                        ("check",) if info["source"] == "suggested" else (), values=(
                name, counts[name], _(BASES[info["basis"]]), fmt(info["value"]),
                fmt(info["height"], 2) if info["basis"] == "metre" else "",
                fmt(info["section"], 3) if info["basis"] == "section" else "",
                fmt(info["exponent"], 2) if info["exponent"] else "",
                self._source_text(info["source"], info["ref"]) if info["source"] != "missing" else
                _("missing: enter the output of this type")))

    def _show_network(self) -> None:
        tree = self.pump_tree
        tree.delete(*tree.get_children())
        for name, pump in self.data["pumps"].items():
            count = sum(1 for r in self.rads.values() if r["pump"] == name)
            if "x" in pump:
                location = f"x {fmt(pump['x'], 2)}  y {fmt(pump['y'], 2)}  z {fmt(pump['z'], 2)}"
                source = _(SOURCES["model"]) if pump.get("found") else \
                    _("the selected element") if pump.get("element") else _(SOURCES["entry"])
            else:
                location, source = _("assumed below its radiators"), _(SOURCES["assumed"])
            tree.insert("", "end", iid=name, values=(name, count, location, source))
        tree = self.riser_tree
        tree.delete(*tree.get_children())
        risers: dict[str, list[dict]] = {}
        for r in self.rads.values():
            if r["riser"] and r["kind"] == "radiator":
                risers.setdefault(f"{r['pump']}/{r['riser']}", []).append(r)
        for key, members in sorted(risers.items()):
            stories = sorted({m["floor"] for m in members})
            tree.insert("", "end", iid=key, values=(members[0]["pump"], members[0]["riser"], len(members),
                                                    ", ".join(self._story_name(s) for s in stories),
                                                    _(BALANCING[self._balancing(key)])))
        tree = self.series_tree
        tree.delete(*tree.get_children())
        for name, entry in self.data["series"].items():
            used = sum(1 for r in self.rads.values() if r["series"] == name)
            tree.insert("", "end", iid=name, values=(
                name, _(VALVE_KINDS.get(entry.get("kind"), VALVE_KINDS["presettable"])),
                str(entry.get("settings", "")).replace("\n", "; "), entry.get("minDp", ""), used))
        mep = ", ".join(f"{count} {kind}" for kind, count in sorted(self.model.mep.items()))
        text = _(SIMPLIFIED) + " " + _("In the model: {pipes} pipe or fitting object(s) by their library part names",
                                       pipes=self.model.pipe_objects)
        text += _("; MEP piping elements: {mep}.", mep=mep) if mep else _("; no MEP piping elements (or Archicad 27 "
                                                                         "and earlier, which do not list them).")
        self.network_note.configure(text=text)

    # -- calculating --

    def _problem(self, severity: str, guid: str | None, text: str) -> None:
        what, floor = "", None
        if guid in self.rads:
            r = self.rads[guid]
            what, floor = f"{r['type']} ({self._zone_label(r['room']) or _('no room')})", r["floor"]
        elif guid in self.rooms:
            room = self.rooms[guid]
            what, floor = f"{_('Room')} {room['number']} {room['name']}".strip(), room["floor"]
        self.problems.append({"severity": severity, "guid": guid, "what": what,
                              "story": self._story_name(floor) if floor is not None else "", "text": text})

    def _calculable(self) -> list[str]:
        """ The radiators that can be calculated; everything else goes into the problem list. """
        self.problems = []
        self.covered = {}
        self.missing = {}
        out = []
        for guid, room in self.rooms.items():
            kinds = [self.rads[g]["kind"] for g in room["radiators"]]
            if room["heating"] == "other":
                self._problem("note", guid, _("underfloor or other heating: listed, not calculated (balance its loops "
                                              "at the manifold)"))
                continue
            if room["heating"] == "none":
                continue
            if room["load"] and "radiator" not in kinds and not any(k in ("underfloor", "singlePipe") for k in kinds):
                nearest = self._nearest_radiators(guid)
                text = _("heated room ({load} W) without a radiator", load=fmt(room["load"]))
                if nearest:
                    text += "; " + _("nearest radiators: {list}", list=", ".join(
                        _("{type} in {room}, {distance} m", type=self.rads[g]["type"],
                          room=self._zone_label(self.rads[g]["room"]) or _("no room"), distance=fmt(d, 2))
                        for d, g in nearest))
                else:
                    text += "; " + _("no radiator on its storey")
                self.missing[guid] = room["load"]
                self._problem("error", guid, text)
            if "radiator" in kinds and room["load"] is None:
                self._problem("warning", guid, _("no heat load: its radiators are left out (pick the zone property or "
                                                 "enter it on the Rooms tab)"))
            heaters = [g for g in room["radiators"] if self.rads[g]["kind"] == "radiator"]
            designed = [g for g in heaters if self.rads[g]["design"] is not None]
            if designed and room["load"]:
                total = sum(self.rads[g]["design"] for g in designed)
                if len(designed) == len(heaters) and abs(total - room["load"]) > 0.1 * room["load"]:
                    self._problem("warning", guid, _(
                        "the design outputs of its radiators ({total} W) differ from the room's heat load ({load} W) "
                        "by {percent} %; the design outputs are used", total=fmt(total), load=fmt(room["load"]),
                        percent=fmt(100.0 * (total - room["load"]) / room["load"])))
                elif len(designed) < len(heaters) and total > room["load"] + EPSILON:
                    self._problem("warning", guid, _(
                        "the design outputs of some of its radiators ({total} W) exceed the room's heat load ({load} W): "
                        "its other radiators get no load", total=fmt(total), load=fmt(room["load"])))
            missing = [g for g in heaters if self.rads[g]["standard"] is None]
            if missing and room["load"]:
                # the radiators with an output carry their part of the load, by length (by count where a length is
                # missing); the part of those without one stays uncovered
                lengths = [self.rads[g]["length"] for g in heaters]
                if all(length > EPSILON for length in lengths):
                    fraction = 1.0 - sum(self.rads[g]["length"] for g in missing) / sum(lengths)
                else:
                    fraction = 1.0 - len(missing) / len(heaters)
                self.covered[guid] = fraction
                self.missing[guid] = room["load"] * (1.0 - fraction)
                self._problem("error", guid, _(
                    "{count} of its {total} radiators have no standard output: {uncovered} W of the room's load (their "
                    "share by length) stay uncovered; the others are calculated with the rest", count=len(missing),
                    total=len(heaters), uncovered=fmt(room["load"] * (1.0 - fraction))))
        for guid, r in self.rads.items():
            room = self.rooms.get(r["room"]) if r["room"] else None
            if r["kind"] == "ignore":
                self._problem("note", guid, _("ignored by your entry"))
                continue
            if r["kind"] in ("underfloor", "singlePipe"):
                self._problem("note", guid, _("{kind}: balanced per loop or riser, not per radiator; listed, not "
                                              "calculated", kind=_(KINDS[r["kind"]]).split(" (")[0]))
                continue
            if room is None:
                self._problem("error", guid, _("no room found (none within {distance} m): pick it in the Room column",
                                               distance=fmt(NICHE, 1)))
                continue
            if r["length"] <= EPSILON:
                self._problem("warning", guid, _("its size could not be read from the object"))
            if r["standard"] is None:
                self._problem("error", guid, _("no standard output: enter the output of the type {type} or of the "
                                               "radiator", type=r["type"]))
                continue
            if r["roomSource"] == "near":
                self._problem("note", guid, _("outside the room's outline; taken as the nearest room's"))
            if room["heating"] != "radiators" or (not room["load"] and r["design"] is None):
                continue
            out.append(guid)
        terminals = self.model.mep.get("Terminal", 0)
        if terminals:
            self._problem("warning", None, _("{count} MEP terminal(s) of the piping domain are not read as radiators "
                                             "yet", count=terminals))
        return out

    def calculate(self) -> None:
        if self.model is None:
            self.window.set_status(_("Press Read model first."), "warning")
            return
        p = {}
        for parameter in PARAMETERS:
            value, _source, _ref = self._parameter(parameter["key"])
            if value is None and parameter["default"] is not None:
                self.notebook.select(0)
                self.window.set_status(_("Enter {label} on the Project tab.", label=_(parameter["label"])), "error")
                return
            if value is not None and value < 0:
                self.window.set_status(_("{label} cannot be negative.", label=_(parameter["label"])), "error")
                return
            p[parameter["key"]] = value
        if p["spread"] <= 0 or p["exponent"] <= 0:
            self.window.set_status(_("The temperature drop and the exponent must be above 0."), "error")
            return
        self._refresh()  # the rooms and radiators take the project's room temperature and exponent
        guids = self._calculable()
        if not guids:
            self._show_problems()
            self.window.set_status(_("No radiator can be calculated yet: see the Problems tab."), "warning")
            return
        pumps = {}
        for name, pump in self.data["pumps"].items():
            members = [self.rads[g] for g in guids if self.rads[g]["pump"] == name]
            if "x" in pump:
                pumps[name] = {"x": pump["x"], "y": pump["y"], "z": pump["z"], "assumed": False}
            elif members:
                pumps[name] = {"x": sum(r["x"] for r in members) / len(members),
                               "y": sum(r["y"] for r in members) / len(members),
                               "z": min(r["z"] for r in members) - 1.0, "assumed": True}
                self._problem("warning", None, _("{pump} has no location: it is assumed 1 m below the middle of its "
                                                 "radiators; pick it with Location from the selection", pump=name))
        radiators = [{"key": g, "room": self.rads[g]["room"], "standard": self.rads[g]["standard"],
                      "exponent": self.rads[g]["exponent"], "pump": self.rads[g]["pump"], "riser": self.rads[g]["riser"],
                      "x": self.rads[g]["x"], "y": self.rads[g]["y"], "z": self.rads[g]["z"],
                      "series": self.rads[g]["series"], "design": self.rads[g]["design"],
                      "theta": self.rads[g]["theta"]} for g in guids]
        rooms = {g: {"load": (room["load"] or 0.0) * self.covered.get(g, 1.0), "theta": room["theta"]}
                 for g, room in self.rooms.items()}
        series = self._series()
        risers = {key: {"balancing": self._balancing(key)}
                  for key in {f"{r['pump']}/{r['riser']}" for r in radiators if r["riser"]}}
        with self.window.busy(_("Calculating...")):
            result = balance(radiators, rooms, pumps, risers, series, p)
        self.result, self.used, self.stale = result, {"parameters": p, "pumps": pumps}, False
        for key, row in result["rows"].items():
            if row["uncovered"] > EPSILON:
                self.missing[row["room"]] = self.missing.get(row["room"], 0.0) + row["uncovered"]
            for flag in row["flags"]:
                if flag == "undersized":
                    self._problem("error", key, _(
                        "undersized: needs a flow temperature of {needed} °C, above the {limit} °C the heat generator "
                        "gives; {uncovered} W of its {share} W are missing even at {limit} °C",
                        needed=fmt(row["needed"], 1), limit=fmt(p["maxFlow"], 0), uncovered=fmt(row["uncovered"]),
                        share=fmt(row["share"])))
                elif flag == "marginal":
                    self._problem("note", key, _(
                        "just undersized: needs a flow temperature of {needed} °C, the heat generator gives {limit} °C; "
                        "{uncovered} W of its {share} W are missing", needed=fmt(row["needed"], 1),
                        limit=fmt(p["maxFlow"], 0), uncovered=fmt(row["uncovered"]), share=fmt(row["share"])))
                else:
                    self._problem("error" if flag == "cannot" else "warning", key, _(FLAGS[flag]))
            if row.get("range") == "below":
                self._problem("warning", key, _("kv {kv} below the smallest setting of {series}: the valve cannot "
                                                "throttle that much", kv=fmt(row["kv"], 3), series=row["series"]))
            elif row.get("range") == "above":
                self._problem("warning", key, _("kv {kv} above the largest setting of {series}: fully open is not "
                                                "enough", kv=fmt(row["kv"], 3), series=row["series"]))
        no_series = sum(1 for row in result["rows"].values() if not row["series"])
        if no_series:
            self._problem("note", None, _("{count} radiator(s) have no valve series: their presetting needs the "
                                          "valve's data (Network tab); flow, pressure drop and kv are given",
                                          count=no_series))
        for name, entry in series.items():
            if entry["kind"] == "flowLimiting" and entry["minDp"] is None:
                self._problem("warning", None, _("{series}: enter the minimum pressure drop of the automatic flow "
                                                 "limitation; the thermostatic valve's value is used", series=name))
        if result["limited"]:
            self._problem("note", result["critical"], _(
                "the critical radiator: it needs the highest flow temperature, {needed} °C, so the system runs at the "
                "heat generator's highest, {theta} °C", needed=fmt(result["rows"][result["critical"]]["needed"], 1),
                theta=fmt(result["flowTemperature"], 1)))
        elif result["critical"]:
            self._problem("note", result["critical"], _(
                "the critical radiator: sets the flow temperature of {theta} °C", theta=fmt(result["flowTemperature"], 1)))
        for g in result["risers"].values():
            if g["raised"]:
                self._problem("warning", None, _("{pump} / {riser}: the set point is raised to {dp} kPa, as its "
                                                 "farthest radiator needs it", pump=g["pump"], riser=g["riser"],
                                                 dp=fmt(g["setpoint"], 1)))
        total_flow = sum(pump["flow"] for pump in result["pumps"].values())
        if p.get("minGeneratorFlow") and total_flow < p["minGeneratorFlow"]:
            self._problem("warning", None, _("the total flow {flow} m³/h is below the heat generator's minimum flow "
                                             "{minimum} m³/h", flow=fmt(total_flow, 2), minimum=fmt(p["minGeneratorFlow"], 2)))
        self._problem("note", None, _(SIMPLIFIED))
        self._show_rooms()
        self._show_results()
        self._show_problems()
        self.notebook.select(4)

    def _flag_text(self, row: dict) -> str:
        notes = [_(FLAGS[f]) for f in row["flags"]]
        if row.get("design"):
            notes.insert(0, _("load from its design output"))
        if row.get("ownTheta"):
            notes.append(_("its own design room temperature, {theta} °C", theta=fmt(row["theta"], 1)))
        if row.get("range") == "below":
            notes.append(_("below the valve's smallest setting"))
        elif row.get("range") == "above":
            notes.append(_("above the valve's largest setting"))
        if row["key"] == self.result["critical"]:
            notes.insert(0, _("critical radiator"))
        return "; ".join(notes)

    def _show_results(self) -> None:
        tree = self.result_tree
        tree.delete(*tree.get_children())
        result = self.result
        for key, row in sorted(result["rows"].items(), key=lambda item: (self.rads[item[0]]["floor"],
                                                                         self._zone_label(item[1]["room"]))):
            r = self.rads[key]
            tags = ("total",) if key == result["critical"] else ("check",) if row["flags"] or row.get("range") else ()
            tree.insert("", "end", iid=key, tags=tags, values=(
                self._story_name(r["floor"]), self._zone_label(r["room"]), r["type"], row["pump"], row["riser"],
                fmt(row["share"]), fmt(row["uncovered"]) if row["uncovered"] > EPSILON else "",
                fmt(row["standard"]), fmt(row["needed"], 1), fmt(row["spread"], 1),
                fmt(row["returnTemp"], 1), fmt(row["flow"]), fmt(row["length"], 1), fmt(row["pathLoss"], 1),
                fmt(row["valveDp"], 1), fmt(row["kv"], 3), row["series"], row["presetting"] or
                (_("needs valve data") if not row["series"] else ""), self._flag_text(row)))
        tree = self.system_tree
        tree.delete(*tree.get_children())
        for name, pump in result["pumps"].items():
            tree.insert("", "end", iid=f"pump/{name}", tags=("total",), values=(
                name + (" " + _("(location assumed)") if self.used["pumps"][name]["assumed"] else ""), pump["count"],
                f"{fmt(pump['flow'], 2)} m³/h", fmt(pump["head"], 1), fmt(pump["headM"], 2), "", ""))
            for g in sorted((g for g in result["risers"].values() if g["pump"] == name and g["named"]),
                            key=lambda g: g["riser"]):
                if g["balancing"] == "valve":
                    setting = _("throttles {dp} kPa, kv {kv}", dp=fmt(g["throttle"], 1), kv=fmt(g["kv"], 2))
                elif g["balancing"] == "controller":
                    setting = _("set point {dp} kPa (throttles {rest} kPa)", dp=fmt(g["setpoint"], 1),
                                rest=fmt(g["throttle"], 1))
                else:
                    setting = ""
                tree.insert("", "end", iid=f"riser/{g['key']}", values=(
                    f"   {g['pump']} / {g['riser']}", g["count"], f"{fmt(g['flow'])} l/h", fmt(g["available"], 1), "",
                    _(BALANCING[g["balancing"]]), setting))
        system = result["flowTemperature"]
        critical = self.rads.get(result["critical"]) if result["critical"] else None
        cold = [row for row in result["rows"].values() if row["uncovered"] > EPSILON]
        if result["limited"]:
            text = _("Flow temperature of the system: {theta} °C, the heat generator's highest: {count} radiator(s) need "
                     "more, most of all {type} in {room} ({needed} °C). ", theta=fmt(system, 1),
                     count=sum(1 for row in result["rows"].values() if set(UNDER) & set(row["flags"])),
                     type=critical["type"], room=self._zone_label(critical["room"]),
                     needed=fmt(result["rows"][result["critical"]]["needed"], 1))
            if result["enough"] is not None:
                text += _("Without them {theta} °C would be enough. ", theta=fmt(result["enough"], 1))
        elif critical:
            text = _("Flow temperature of the system: {theta} °C at a {spread} K drop across the critical radiator "
                     "({type} in {room}). ", theta=fmt(system, 1), spread=fmt(self.used["parameters"]["spread"], 0),
                     type=critical["type"], room=self._zone_label(critical["room"]))
        else:
            text = ""  # no radiator has a load
        if cold:
            text += _("{count} radiator(s) cannot give their load, {missing} W are missing: see the Problems tab. ",
                      count=len(cold), missing=fmt(sum(row["uncovered"] for row in cold)))
        text += " ".join(_("{pump}: {flow} m³/h, head {head} kPa ({metres} m).", pump=name, flow=fmt(pump["flow"], 2),
                           head=fmt(pump["head"], 1), metres=fmt(pump["headM"], 2))
                         for name, pump in result["pumps"].items())
        errors = sum(1 for problem in self.problems if problem["severity"] == "error")
        text += " " + _("{count} radiator(s) calculated, {errors} problem(s) to solve: see the Problems tab. ",
                        count=len(result["rows"]), errors=errors)
        text += _(SIMPLIFIED) + " " + _(DISCLAIMER)
        self.result_note.configure(text=text, foreground="#a15c00" if errors else "#2e7d32")
        self.window.set_status(_("Calculated: {theta} °C flow temperature.", theta=fmt(system, 1)),
                               "warning" if errors else "ok")

    def _show_problems(self) -> None:
        tree = self.problem_tree
        tree.delete(*tree.get_children())
        order = {"error": 0, "warning": 1, "note": 2}
        labels = {"error": _("Problem"), "warning": _("Check"), "note": _("Note")}
        for index, problem in enumerate(sorted(self.problems, key=lambda p: order[p["severity"]])):
            tree.insert("", "end", iid=f"p{index}:{problem['guid'] or ''}",
                        tags=("error",) if problem["severity"] == "error" else
                        ("check",) if problem["severity"] == "warning" else (),
                        values=(labels[problem["severity"]], problem["what"], problem["story"], problem["text"]))

    def _select_rows(self, tree) -> None:
        guids = [i for i in tree.selection() if i in self.rads or i in self.rooms]
        if guids:
            select_elements([{"elementId": {"guid": g}} for g in guids])
            self.window.set_status(_("Selected {count} element(s) in Archicad.", count=len(guids)), "ok")

    def _select_key(self, tree) -> str:
        """ Return in a table selects its elements in Archicad, and not Calculate as well. """
        self.window.guarded(lambda: self._select_rows(tree))()
        return "break"

    def _select_problem(self) -> None:
        guids = [i.split(":", 1)[1] for i in self.problem_tree.selection() if ":" in i and i.split(":", 1)[1]]
        if guids:
            select_elements([{"elementId": {"guid": g}} for g in guids])
            self.window.set_status(_("Selected {count} element(s) in Archicad.", count=len(guids)), "ok")

    # -- model check --

    def _radiator_what(self, guid: str) -> str:
        r = self.rads[guid]
        return f"{r['type']} ({self._zone_label(r['room']) or _('no room')})"

    def _mep_what(self, guid: str) -> str:
        element = self.model.mep_elements.get(guid, {})
        kind = element.get("type", "")
        what = _(MEP_TYPES.get(kind, kind or "MEP element"))
        what = f"{what} {element['id']}" if element.get("id") else what
        return f"{what} ({element['libpart']})" if element.get("libpart") else what

    def _network_parts(self) -> tuple[list[tuple[str, list[str]]], dict[str, int]]:
        """ The connected parts of the MEP piping, from the ports of every element (segments, elbows, transitions,
        branches, accessories, terminals, equipment), at both ends: a port joins its element to the element it names
        as connected, or to the element of the port it names; a connected port that names neither joins the elements
        with a connected port at the same place. Each part is named after the MEP system most of its ports are in.
        Returns the parts as (system name, element guids) and the part index of each element (lower case guid). """
        m = self.model
        parent = {g.lower(): g.lower() for g in m.ports}

        def find(a: str) -> str:
            while parent[a] != a:
                parent[a] = parent[parent[a]]
                a = parent[a]
            return a

        def join(a: str, b: str) -> None:
            if a in parent and b in parent:
                parent[find(a)] = find(b)

        owner = {}
        for g, ports in m.ports.items():
            for port in ports:
                port_id = str(port.get("portId") or "").strip("{}").lower()
                if port_id:
                    owner[port_id] = g.lower()
        places: dict[tuple, list[str]] = {}
        for g, ports in m.ports.items():
            for port in ports:
                if port.get("isPhysicallyConnected", port.get("isConnected")) is False:
                    continue
                other = str((port.get("connectedElementId") or {}).get("guid") or "").strip("{}").lower()
                if other not in parent:
                    other = owner.get(str(port.get("connectedPortId") or "").strip("{}").lower(), "")
                if other:
                    join(g.lower(), other)
                    continue
                pos = port.get("position") or {}
                if "x" in pos and "y" in pos:
                    place = (round(float(pos["x"]), 3), round(float(pos["y"]), 3), round(float(pos.get("z") or 0.0), 3))
                    places.setdefault(place, []).append(g.lower())
        for members in places.values():
            for g in members[1:]:
                join(members[0], g)
        groups: dict[str, list[str]] = {}
        for g in m.ports:
            groups.setdefault(find(g.lower()), []).append(g)
        parts, part_of = [], {}
        for members in groups.values():
            counts: dict[str, int] = {}
            for g in members:
                for port in m.ports[g]:
                    name = m.systems.get(str((port.get("mepSystemId") or {}).get("guid") or "").lower(), "")
                    if name:
                        counts[name] = counts.get(name, 0) + 1
            name = max(counts, key=counts.get) if counts else ""
            parts.append((name, members))
            for g in members:
                part_of[g.lower()] = len(parts) - 1
        return parts, part_of

    def _model_check(self) -> None:
        """ Whether the model holds what the full variant needs, with a hint per element. Reads nothing: it uses
        what Read model read. """
        m = self.model
        self.checks = []
        reasons = []

        def add(severity: str, guids: list[str], what: str, text: str, story: str = "",
                items: list[tuple[str, str]] | None = None) -> None:
            self.checks.append({"severity": severity, "guids": guids, "what": what, "story": story, "text": text,
                                "items": items or []})

        piping = {g: e for g, e in m.mep_elements.items() if e["domain"] == "Piping"}
        inline = set(m.inline_pumps())
        # what starts a circuit: MEP equipment, a pump drawn inline (an MEP accessory) and any element a pump of
        # the Network tab is linked to
        starts = {g.lower() for g, e in m.mep_elements.items() if e["type"] == "Equipment"} | \
                 {g.lower() for g in inline} | \
                 {str(p.get("element") or "").lower() for p in self.data["pumps"].values() if p.get("element")}
        if m.mep_note:
            add("note", [], _("MEP network"), _("the MEP elements could not be read (Archicad 27 and earlier do not "
                                                "list them): {error}", error=m.mep_note))
            reasons.append(_("the MEP network could not be read"))
        elif not piping:
            reasons.append(_("the model has no MEP piping network"))
        # radiators placed as library part objects: no pipe of the model reaches them
        radiators = [g for g, r in self.rads.items() if r["kind"] == "radiator"]
        for g in radiators:
            add("warning", [g], self._radiator_what(g), _("a library part object, not an MEP terminal: no pipe of "
                                                          "the model can reach it. Fix: replace it by an MEP "
                                                          "terminal (radiator) with piping connections and connect "
                                                          "the flow and return routes to them"),
                self._story_name(self.rads[g]["floor"]))
        if radiators:
            reasons.append(_("{count} radiator(s) are library part objects, not MEP terminals", count=len(radiators)))
        terminals = [g for g, e in piping.items() if e["type"] == "Terminal"]
        if terminals:
            add("note", terminals, _(MEP_TYPES["Terminal"]), _("{count} MEP terminal(s): not read as radiators by this "
                                                               "version yet", count=len(terminals)))
        elif piping:
            reasons.append(_("no MEP terminal (radiator) in the piping network"))
        # the network parts: the elements joined by their connected ports, at both ends of every element
        parts, part_of = self._network_parts()
        flow_parts = sum(1 for name, _members in parts if FLOW_SYSTEM_PATTERN.search(name))
        return_parts = sum(1 for name, _members in parts if RETURN_SYSTEM_PATTERN.search(name))
        if parts:
            add("note", [], _("MEP network"), _(
                "{count} connected network part(s): {flow} in a flow system, {back} in a return system. A network "
                "drawn in one piece has one part for the flow and one for the return of each circuit",
                count=len(parts), flow=flow_parts, back=return_parts))
        # open connections, one line per network part (or per element outside every part)
        open_ports = 0
        groups: dict = {}
        for g, ports in m.ports.items():
            for port in ports:
                connected = port.get("isPhysicallyConnected", port.get("isConnected"))
                if connected is False:
                    open_ports += 1
                    pos = port.get("position") or {}
                    key = part_of.get(g.lower(), g)
                    group = groups.setdefault(key, {"guids": [], "where": []})
                    if g not in group["guids"]:
                        group["guids"].append(g)
                    group["where"].append(_("{what} at x {x}, y {y}, z {z}", what=self._mep_what(g),
                                            x=fmt(pos.get("x"), 2), y=fmt(pos.get("y"), 2), z=fmt(pos.get("z"), 2)))
        for key, group in groups.items():
            if isinstance(key, int):
                what = _("Network part ({system})", system=parts[key][0] or "–")
            else:
                what = self._mep_what(key)
            shown = "; ".join(group["where"][:3]) + ("; …" if len(group["where"]) > 3 else "")
            add("error", group["guids"], what, _(
                "{count} open connection(s): {where}. Fix: connect each route end to the MEP connection of the next "
                "element (a radiator as an MEP terminal, a valve, the pump or the heat generator), or delete the "
                "loose piece", count=len(group["where"]), where=shown))
        if open_ports:
            reasons.append(_("{count} open connection(s)", count=open_ports))
        if piping and not m.ports:
            add("warning", [], _("MEP network"), _("the connections could not be read: {error}",
                                                   error=m.network_note or "–"))
            reasons.append(_("the connections could not be read"))
        # network parts that reach no pump or heat generator
        apart = 0
        for name, members in parts:
            if any(g.lower() in starts for g in members):
                continue
            apart += 1
            add("error", members, _("Network part ({system})", system=name or "–"),
                _("{count} connected element(s) reach no pump or heat generator. Fix: connect the part to the pump "
                  "or heat generator; a pump drawn inline as an MEP accessory is found by its library part name or "
                  "ID (\"pump\" or \"Pumpe\"), or select it and press Location from the selection on the Network "
                  "tab", count=len(members)))
        if apart:
            reasons.append(_("{count} network part(s) reach no pump or heat generator", count=apart))
        # heat generators and storage tanks placed as library part objects, like the radiators
        for g, o in m.objects.items():
            if self._role(o["libpart"]) == "none" and GENERATOR_PATTERN.search(o["libpart"]):
                add("note", [g], o["libpart"], _("a heat generator or storage tank as a library part object, not MEP "
                                                 "equipment: no pipe of the model can reach it. Fix: replace it by "
                                                 "MEP equipment with piping connections"), self._story_name(o["floor"]))
        # pumps and valves without data
        linked = {str(p.get("element") or "").lower() for p in self.data["pumps"].values()}
        lacking = 0
        candidates = [g for g, e in m.mep_elements.items() if e["type"] == "Equipment"] + \
                     [g for g in inline if m.mep_elements[g]["type"] != "Equipment"] + self._pump_guids()
        for g in candidates:
            if g.lower() not in linked:
                lacking += 1
                what = self._mep_what(g) if g in m.mep_elements else m.objects[g]["libpart"]
                story = self._story_name(m.objects[g]["floor"]) if g in m.objects else ""
                add("warning", [g], what, _("pump or heat generator without data: it starts no circuit. Fix: select "
                                            "it, then Location from the selection on the Network tab"), story)
        for name, pump in self.data["pumps"].items():
            if "x" not in pump:
                lacking += 1
                add("warning", [], _("Pump {pump}", pump=name), _(
                    "no location in the model. Fix: select the pump (an object, MEP equipment or an MEP accessory drawn "
                    "inline) and press Location from the selection on the Network tab"))
        # valves without data, one line per kind of finding with the valves listed underneath
        no_series, unknown = [], {}
        for g, e in piping.items():
            if e["type"] != "Accessory" or g in inline:
                continue
            series = str(self.values.get(g, {}).get("series") or "").strip()
            if not series:
                no_series.append(g)
            elif series not in self.data["series"]:
                unknown.setdefault(series, []).append(g)
        if no_series:
            lacking += len(no_series)
            add("warning", no_series, _("{count} valve(s)", count=len(no_series)), _(
                "{count} valve(s) without a valve series, so without kv data. Fix in Archicad: give each valve's "
                "MEP accessory a property with its valve series (the manufacturer's series, e.g. a custom property "
                "\"Valve series\" for the MEP accessories), then pick that property as Valve series on the Project "
                "tab and enter the series' kv per setting on the Network tab", count=len(no_series)),
                items=[(self._mep_what(g), g) for g in no_series])
        for series, guids in unknown.items():
            lacking += len(guids)
            add("warning", guids, _("{count} valve(s) of series {series}", count=len(guids), series=series), _(
                "valve series {series} has no kv data. Fix: add the series with its kv per setting on the Network tab",
                series=series), items=[(self._mep_what(g), g) for g in guids])
        if lacking:
            reasons.append(_("{count} pump(s), heat generator(s) or valve(s) without data", count=lacking))
        # the MEP systems: every part in a heating flow or return system, and both of them in the model
        flow = back = False
        outside = 0
        for g, ports in m.ports.items():
            names = {m.systems.get(str((p.get("mepSystemId") or {}).get("guid") or "").lower(), "") for p in ports}
            names.discard("")
            is_flow = any(FLOW_SYSTEM_PATTERN.search(n) for n in names)
            is_return = any(RETURN_SYSTEM_PATTERN.search(n) for n in names)
            flow, back = flow or is_flow, back or is_return
            if not (is_flow or is_return or any(HEATING_SYSTEM_PATTERN.search(n) for n in names)):
                outside += 1
                add("warning", [g], self._mep_what(g), _("not in a heating flow or return MEP system ({systems}). "
                                                         "Fix: set its MEP system to the heating flow or return "
                                                         "system in its settings",
                                                         systems=", ".join(sorted(names)) or "–"))
        if outside:
            reasons.append(_("{count} element(s) without a heating flow or return MEP system", count=outside))
        if m.ports and not flow:
            reasons.append(_("no element in a heating flow MEP system"))
        if m.ports and not back:
            reasons.append(_("no element in a heating return MEP system"))
        self.verdict = {"full": bool(piping) and not reasons, "reasons": reasons}
        self.checks = self._merge_checks(self.checks)
        self._show_checks()

    @staticmethod
    def _merge_checks(checks: list[dict]) -> list[dict]:
        """ One line per element: the hints of a single element (a valve with an open connection and no data) are
        joined into one, with the most severe severity. """
        order = {"error": 0, "warning": 1, "note": 2}
        merged, by_element = [], {}
        for check in checks:
            if len(check["guids"]) != 1:
                merged.append(check)
                continue
            guid = check["guids"][0]
            if guid not in by_element:
                by_element[guid] = dict(check)
                merged.append(by_element[guid])
                continue
            first = by_element[guid]
            first["text"] += " | " + check["text"]
            first["story"] = first["story"] or check["story"]
            if order[check["severity"]] < order[first["severity"]]:
                first["severity"] = check["severity"]
        return merged

    def _verdict_text(self) -> str:
        if self.verdict["full"]:
            return _("Full variant possible: the model holds a complete heating network. This version still "
                     "calculates the simplified variant.")
        return _("Simplified variant only: {reasons}.", reasons="; ".join(self.verdict["reasons"]) or "–")

    def _show_checks(self) -> None:
        tree = self.check_tree
        tree.delete(*tree.get_children())
        self.check_guids = {}
        order = {"error": 0, "warning": 1, "note": 2}
        labels = {"error": _("Problem"), "warning": _("Check"), "note": _("Note")}
        for index, check in enumerate(sorted(self.checks, key=lambda c: order[c["severity"]])):
            iid = f"c{index}"
            self.check_guids[iid] = check["guids"]
            tree.insert("", "end", iid=iid, open=True, tags=("error",) if check["severity"] == "error" else
                        ("check",) if check["severity"] == "warning" else (),
                        values=(labels[check["severity"]], check["what"], check["story"], check["text"]))
            # the elements of a grouped hint, one row each underneath it
            for number, (what, guid) in enumerate(check.get("items") or []):
                child = f"{iid}.{number}"
                self.check_guids[child] = [guid]
                tree.insert(iid, "end", iid=child, values=("", f"    {what}", "", ""))
        self.verdict_note.configure(text=self._verdict_text(),
                                    foreground="#2e7d32" if self.verdict["full"] else "#a15c00")

    def _select_check(self) -> None:
        guids = []
        for iid in self.check_tree.selection():
            guids += [g for g in self.check_guids.get(iid, []) if g not in guids]
        if guids:
            select_elements([{"elementId": {"guid": g}} for g in guids])
            self.window.set_status(_("Selected {count} element(s) in Archicad.", count=len(guids)), "ok")

    # -- export --

    def export(self) -> None:
        if not self.result:
            self.window.set_status(_("Press Calculate first; there is nothing to export yet."), "warning")
            return
        if self.stale:
            self.window.set_status(_("Not exported: the inputs changed after the last calculation. Press Calculate, "
                                     "then Export."), "warning")
            return
        stamp = time.strftime("%Y-%m-%d %H%M")
        path = filedialog.asksaveasfilename(parent=self.window.root, title=_("Export the hydraulic balancing"),
                                            initialfile=_("Hydraulic balancing {stamp}.xlsx", stamp=stamp),
                                            defaultextension=".xlsx", filetypes=FILE_TYPES)
        if not path:
            return
        result, p = self.result, self.used["parameters"]
        headers = [_("Storey"), _("Room"), _("Type"), _("Library part"), _("Pump"), _("Riser"), _("Room heat load W"),
                   _("Load of the radiator W"), _("Missing W"), "Q75/65/20 W", _("Source of Q75"), "n", "θi °C",
                   _("Needed flow temperature °C"), "θF °C", "Δθ K", "θR °C", _("Flow l/h"), _("Path m"),
                   _("Path pressure loss kPa"), _("Valve pressure drop kPa"), "kv m³/h", _("Valve series"),
                   _("Presetting"), _("Notes"), "GUID"]
        rows = []
        for key, row in sorted(result["rows"].items(), key=lambda item: (self.rads[item[0]]["floor"],
                                                                         self._zone_label(item[1]["room"]))):
            r = self.rads[key]
            room = self.rooms[row["room"]]
            # a room may have no load (its radiators carry design outputs), and any calculated value may be missing:
            # an empty cell, never an error
            rows.append([self._story_name(r["floor"]), self._zone_label(r["room"]), r["type"], r["part"], row["pump"],
                         row["riser"], cell(room["load"]), cell(row["share"]), cell(row["uncovered"]),
                         cell(row["standard"]),
                         self._source_text(r["standardSource"], r["standardRef"]), cell(row["exponent"], 2),
                         cell(row["theta"], 1), cell(row.get("needed"), 1), cell(row.get("flowTemp"), 1),
                         cell(row.get("spread") or None, 2), cell(row.get("returnTemp"), 1), cell(row.get("flow"), 1),
                         cell(row.get("length"), 1), cell(row.get("pathLoss"), 2), cell(row.get("valveDp"), 2),
                         cell(row.get("kv"), 3), row.get("series", ""),
                         row.get("presetting") or (_("needs valve data") if not row.get("series") else ""),
                         self._flag_text(row), key])
        if not path.lower().endswith(".xlsx"):
            try:
                write_table(path, headers, rows, _("Valves"))
            except OSError as e:
                self.window.set_status(_("Cannot write {path}: {error}", path=path, error=e), "error")
                return
            self.window.set_status(_("Exported {count} valve(s) to {path}. The Excel workbook also holds the pumps, "
                                     "risers, inputs and report.", count=len(rows), path=path), "ok")
            return
        riser_rows = [[g["pump"], g["riser"], g["count"], round(g["flow"], 1), round(g["available"], 2),
                       _(BALANCING[g["balancing"]]), round(g["throttle"], 2) if g["throttle"] is not None else "",
                       round(g["kv"], 3) if g["kv"] is not None else "",
                       round(g["setpoint"], 2) if g["setpoint"] is not None else ""]
                      for g in sorted(result["risers"].values(), key=lambda g: (g["pump"], g["riser"])) if g["named"]]
        riser_headers = [_("Pump"), _("Riser"), _("Radiators"), _("Flow l/h"), _("Δp at the riser foot kPa"),
                         _("Balancing"), _("Throttled kPa"), "kv m³/h", _("Set point kPa")]
        pump_rows = [[name, pump["count"], round(pump["flow"], 3), round(pump["head"], 2), round(pump["headM"], 2),
                      _(SOURCES["assumed"]) if self.used["pumps"][name]["assumed"] else _(SOURCES["model"])]
                     for name, pump in result["pumps"].items()]
        pump_headers = [_("Pump"), _("Radiators"), _("Flow m³/h"), _("Head kPa"), _("Head m"), _("Location")]
        room_rows = [[self._story_name(room["floor"]), room["number"], room["name"], round(room["area"], 2),
                      round(room["load"]) if room["load"] is not None else "", _(SOURCES[room["loadSource"]]),
                      round(room["theta"], 1), _(SOURCES[room["thetaSource"]]), _(HEATING[room["heating"]]),
                      len(room["radiators"]), round(room["standard"]), cell(self.missing.get(guid, 0.0)), guid]
                     for guid, room in sorted(self.rooms.items(), key=lambda item: (item[1]["floor"], item[1]["number"]))
                     if room["load"] or room["radiators"]]
        room_headers = [_("Storey"), _("No."), _("Name"), "A m²", _("Heat load W"), _("Source"), "θi °C", _("Source"),
                        _("Heating"), _("Radiators"), _("Σ standard output W"), _("Missing W"), "GUID"]
        inputs = []
        for parameter in PARAMETERS:
            value, source, ref = self._parameter(parameter["key"])
            inputs.append([_(parameter["label"]), value if value is not None else "", parameter["unit"],
                           _(SOURCES[source]) if value is not None else _("not checked"), ref])
        for item in DOCUMENTATION:
            value = self.doc_vars[item["key"]].get().strip()
            inputs.append([_(item["label"]), value, item["unit"], _(SOURCES["entry"]) if value else _(SOURCES["missing"]),
                           ""])
        for key, label, _of in PROPERTY_ROLES:
            inputs.append([_("Property: {label}", label=_(label)), self.source_vars[key].get() or "–", "", "",
                           self._property_guid(self.source_vars[key].get())])
        for name in sorted({r["type"] for r in self.rads.values()}):
            info = self._type_info(name)
            if info["value"] is not None:
                inputs.append([_("Radiator type {type}", type=name), info["value"],
                               "W/m" if info["basis"] == "metre" else _("W/section"),
                               _(SOURCES[info["source"]]), info["ref"] or (
                                   _("at {height} m height", height=fmt(info["height"], 2)) if info["basis"] == "metre"
                                   else _("section width {width} m", width=fmt(info["section"], 3)))])
        for name, entry in self.data["series"].items():
            inputs.append([_("Valve series {series}", series=name), entry.get("settings", ""), "kv",
                           _(SOURCES["entry"]), _(VALVE_KINDS.get(entry.get("kind"), ""))])
        input_headers = [_("Input"), _("Value"), _("Unit"), _("Source"), _("Reference")]
        severities = {"error": _("Problem"), "warning": _("Check"), "note": _("Note")}
        problems = [[severities[p_["severity"]], p_["what"], p_["story"], p_["text"], p_["guid"] or ""] for p_ in self.problems]
        checks = []
        for c in self.checks:
            checks.append([severities[c["severity"]], c["what"], c["story"], c["text"], " ".join(c["guids"][:20])])
            checks += [["", f"    {what}", "", "", guid] for what, guid in c.get("items") or []]
        heated = sum(room["load"] or 0.0 for room in self.rooms.values() if room["heating"] != "none")
        calculated = sum(row["share"] for row in result["rows"].values())
        critical = self.rads.get(result["critical"]) if result["critical"] else None
        report = [[_("Project"), self.project_name], [_("Date"), time.strftime("%Y-%m-%d %H:%M")],
                  [_("Archicad"), self.archicad_version],
                  [_("Script"), f"Hydraulic Balancing {SCRIPT_VERSION} (Tapir marketplace)"],
                  [_("Method"), _("Hydraulic balancing, method B (room by room), after the heat load of the rooms")],
                  [_("Variant"), _("simplified")],
                  [_("Why"), _(SIMPLIFIED)],
                  [_("Model check"), self._verdict_text()],
                  [_("What the model holds of the network"), self.network_note.cget("text")],
                  [_("Read"), _("the selection only") if self.model.selection is not None else _("the whole model")],
                  [_("Flow temperature of the system °C"), cell(result["flowTemperature"], 1)],
                  [_("Critical radiator"), f"{critical['type']}, {self._zone_label(critical['room'])}, "
                                           f"{self._story_name(critical['floor'])}" if critical else ""],
                  [_("Heat load of the rooms read W"), round(heated)],
                  [_("Heat load on the calculated radiators W"), round(calculated)],
                  [_("Heat load missing in rooms that stay cold W"), round(sum(self.missing.values()))]]
        for name, pump in result["pumps"].items():
            report.append([_("Pump {pump}", pump=name), _("{flow} m³/h, head {head} kPa ({metres} m)",
                                                          flow=fmt(pump["flow"], 2), head=fmt(pump["head"], 1),
                                                          metres=fmt(pump["headM"], 2))])
        for item in DOCUMENTATION:
            report.append([_(item["label"]), (self.doc_vars[item["key"]].get().strip() + " " + item["unit"]).strip()
                           or _(SOURCES["missing"])])
        report += [[_("Problems"), _("{errors} to solve, {checks} to check (see Problems)",
                                     errors=sum(1 for x in self.problems if x["severity"] == "error"),
                                     checks=sum(1 for x in self.problems if x["severity"] == "warning"))],
                   [_("Sources"), _("each value says whether it comes from the model, your entry, a manufacturer "
                                    "table you entered (your entry), is physically derived or a suggested default")],
                   [_("Note"), _(DISCLAIMER)]]
        try:
            write_workbook(path, [(_("Valves"), headers, rows), (_("Risers"), riser_headers, riser_rows),
                                  (_("Pumps"), pump_headers, pump_rows), (_("Rooms"), room_headers, room_rows),
                                  (_("Inputs"), input_headers, inputs),
                                  (_("Problems"), [_("Severity"), _("Element"), _("Storey"), _("Problem"), "GUID"],
                                   problems),
                                  (_("Model check"), [_("Severity"), _("Element"), _("Storey"), _("Hint"), "GUID"],
                                   checks),
                                  (_("Report"), [_("Item"), _("Value")], report)])
        except OSError as e:
            self.window.set_status(_("Cannot write {path}: {error}", path=path, error=e), "error")
            return
        self.window.set_status(_("Exported {count} valve(s) to {path}.", count=len(rows), path=path), "ok")

    # -- write back --

    @staticmethod
    def _value_text(target: dict, value, digits: int) -> str | None:
        """ The value as the property takes it: a number rounded to digits, or the text. """
        number = parse_number(value)
        if target["type"] == "Integer":
            return str(round(number)) if number is not None else None
        if target["type"] == "Real":
            return str(round(number, digits)) if number is not None else None
        if isinstance(value, float):
            return f"{value:.{digits}f}"
        return str(value).strip() or None

    def write_back(self) -> None:
        if self.model is None:
            self.window.set_status(_("Press Read model first."), "warning")
            return
        values: list[dict] = []
        counts: dict[str, int] = {}

        def add(guid: str, label: str, value, digits: int = 1) -> None:
            target = self.properties.get(label)
            if not target or not target["editable"] or value is None or value == "":
                return
            text = self._value_text(target, value, digits)
            if text is None:
                return
            values.append({"elementId": {"guid": guid}, "propertyId": target["id"], "propertyValue": {"value": text}})
            counts[label] = counts.get(label, 0) + 1

        # your entries, into the properties they are read from
        for guid in self.rads:
            entry = self.data["radiators"].get(guid) or {}
            for key in ("type", "standard", "design", "designTheta", "series", "riser"):
                if entry.get(key):
                    add(guid, self.source_vars[key].get(), entry[key])
        for guid in self.rooms:
            entry = self.data["rooms"].get(guid) or {}
            for key in ("load", "theta"):
                if entry.get(key):
                    add(guid, self.source_vars[key].get(), entry[key])
        if self.result:
            targets = {key: var.get() for key, var in self.write_targets.items() if var.get()}
            if targets and self.stale:
                self.window.set_status(_("Not written: the inputs changed after the last calculation. Press Calculate, "
                                         "then Write to model."), "warning")
                return
            digits = {"share": 0, "flow": 0, "spread": 1, "flowTemp": 1, "returnTemp": 1, "valveDp": 1, "kv": 3,
                      "presetting": 1}
            for guid, row in self.result["rows"].items():
                for key, places in digits.items():
                    if key in targets:
                        add(guid, targets[key], row.get(key), places)
            for name, pump in self.result["pumps"].items():
                element = self.data["pumps"].get(name, {}).get("element")
                if element:
                    if "pumpFlow" in targets:
                        add(element, targets["pumpFlow"], pump["flow"], 2)
                    if "pumpHead" in targets:
                        add(element, targets["pumpHead"], pump["headM"], 2)
        if not values:
            self.window.set_status(_("Nothing to write: pick properties on the Results tab (and Calculate), or on "
                                     "the Project tab for your entries."), "warning")
            return
        changing = None
        try:
            with self.window.busy(_("Checking what would change...")):
                answer = run_tapir("SetPropertyValuesOfElements", {"elementPropertyValues": values, "dryRun": True})
            items = answer.get("executionResults", [])
            changing = {}
            labels = {json.dumps(self.properties[label]["id"], sort_keys=True): label for label in counts}
            for value, item in zip(values, items):
                change = item.get("wouldChange") if isinstance(item, dict) else None
                if isinstance(change, dict) and change.get("oldValue") != change.get("newValue"):
                    label = labels.get(json.dumps(value["propertyId"], sort_keys=True), "")
                    changing[label] = changing.get(label, 0) + 1
        except ArchicadError as e:
            print(f"No dry run: {e}")
        lines = [f"{label}: " + (_("{changing} of {count} value(s) change", changing=changing.get(label, 0),
                                   count=count) if changing is not None else _("{count} value(s)", count=count))
                 for label, count in counts.items()]
        if changing is not None and not any(changing.values()):
            self.window.set_status(_("The model already holds these values: nothing to write."), "ok")
            return
        if not self.window.ask_ok_cancel(_("Hydraulic Balancing"), _(
                "Write into the model?\n\n{lines}\n\nIt is one step that Undo takes back.", lines="\n".join(lines))):
            return
        with self.window.busy(_("Writing...")):
            results = run_tapir("SetPropertyValuesOfElements", {"elementPropertyValues": values}).get(
                "executionResults", [])
        failed = [r for r in results if isinstance(r, dict) and ("error" in r or r.get("success") is False)]
        failed_count = len(failed) + max(0, len(values) - len(results))
        for item in failed[:5]:
            print(f"Not written: {item.get('error', item)}")
        if failed_count:
            self.window.set_status(_("{failed} of {count} value(s) were not written: is the property available for "
                                     "these elements? See the palette's output.", failed=failed_count,
                                     count=len(values)), "warning")
        else:
            self.window.set_status(_("Wrote {count} value(s).", count=len(values)), "ok")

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
# Archicad's own German terms (Raum, Heizkörper, Strang, Bauteil, HKLSE).

GERMAN = {
    # sources
    "from the model": "aus dem Modell",
    "your entry": "Ihre Eingabe",
    "physically derived": "physikalisch hergeleitet",
    "suggested default": "Vorschlagswert",
    "assumed": "angenommen",
    "missing": "fehlt",
    "not checked": "nicht geprüft",
    # inputs
    "Temperature drop at the critical radiator": "Temperaturspreizung am ungünstigsten Heizkörper",
    "trade rule: 10-20 K for standard systems, 8-10 K with a heat pump":
        "Fachregel: 10-20 K bei üblichen Anlagen, 8-10 K mit Wärmepumpe",
    "Room temperature where the model has none": "Raumtemperatur, wo das Modell keine hat",
    "commonly used design room temperature; bathrooms 24 °C": "übliche Norm-Innentemperatur; Bäder 24 °C",
    "Highest flow temperature the heat generator gives": "Höchste Vorlauftemperatur des Wärmeerzeugers",
    "rough estimate: enter the heat generator's limit (about 55 °C for a heat pump)":
        "grobe Schätzung: Grenze des Wärmeerzeugers eingeben (etwa 55 °C bei einer Wärmepumpe)",
    "Radiator exponent n where the type has none": "Heizkörperexponent n, wo der Typ keinen hat",
    "about 1.3 for panel and sectional radiators (EN 442 test data)":
        "etwa 1,3 bei Platten- und Gliederheizkörpern (Prüfdaten nach DIN EN 442)",
    "Pipe friction per metre (simplified variant)": "Rohrreibung je Meter (vereinfachtes Verfahren)",
    "rough estimate: existing pipes are often sized for 50-150 Pa/m":
        "grobe Schätzung: bestehende Rohre sind oft für 50-150 Pa/m bemessen",
    "Fittings as a share of the pipe friction": "Einzelwiderstände als Anteil der Rohrreibung",
    "rough estimate: enter your value": "grobe Schätzung: eigenen Wert eingeben",
    "Pressure drop across a thermostatic valve on the critical path":
        "Druckverlust am Thermostatventil im ungünstigsten Strang",
    "trade rule: 5-10 kPa across a thermostatic valve": "Fachregel: 5-10 kPa am Thermostatventil",
    "Pressure loss of a radiator and its connection": "Druckverlust eines Heizkörpers mit Anschluss",
    "Pressure drop across a riser balancing valve on the critical path":
        "Druckverlust am Strangregulierventil im ungünstigsten Strang",
    "rough estimate: enough to measure the flow": "grobe Schätzung: genug, um den Volumenstrom zu messen",
    "Set point of a riser differential pressure controller": "Sollwert eines Strang-Differenzdruckreglers",
    "trade rule: about 15 kPa at a riser differential pressure controller":
        "Fachregel: etwa 15 kPa am Strang-Differenzdruckregler",
    "Pressure drop of the controller itself": "Druckverlust des Reglers selbst",
    "enter it from the controller's data sheet; 0 leaves it out":
        "aus dem Datenblatt des Reglers eingeben; 0 lässt ihn weg",
    "Pressure loss of the heat generator and boiler room": "Druckverlust von Wärmeerzeuger und Heizraum",
    "enter it; 0 leaves the heat generator and boiler room out":
        "eingeben; 0 lässt Wärmeerzeuger und Heizraum weg",
    "Minimum flow of the heat generator": "Mindestvolumenstrom des Wärmeerzeugers",
    "from the heat generator's data sheet; empty: not checked": "aus dem Datenblatt des Wärmeerzeugers; leer: nicht geprüft",
    "Design external temperature": "Norm-Außentemperatur",
    "Output set on the heat generator": "Am Wärmeerzeuger eingestellte Leistung",
    "Controller setting (heating curve)": "Reglereinstellung (Heizkurve)",
    "Expansion vessel: pre-charge pressure": "Ausdehnungsgefäß: Vordruck",
    "Expansion vessel: fill pressure": "Ausdehnungsgefäß: Fülldruck",
    "Expansion vessel: final pressure": "Ausdehnungsgefäß: Enddruck",
    "Residual head of a pump built into the heat generator": "Restförderhöhe einer im Wärmeerzeuger eingebauten Pumpe",
    "State and date of the heat load (e.g. after the renovation)": "Stand und Datum der Heizlast (z. B. nach der Sanierung)",
    "State and date of the radiators (e.g. existing)": "Stand und Datum der Heizkörper (z. B. Bestand)",
    # choices
    "Automatic (Archicad's language)": "Automatisch (Sprache von Archicad)",
    "Radiator": "Heizkörper",
    "Pump": "Pumpe",
    "Room": "Raum",
    "Not a room: ignored": "Kein Raum: ignoriert",
    "Radiators": "Heizkörper",
    "Underfloor or other heating (listed, not calculated)": "Fußbodenheizung oder andere (aufgeführt, nicht berechnet)",
    "Unheated": "Unbeheizt",
    "Underfloor heating loop (listed, not calculated)": "Fußbodenheizkreis (aufgeführt, nicht berechnet)",
    "Single-pipe system (listed, not calculated)": "Einrohrheizung (aufgeführt, nicht berechnet)",
    "Ignored (defective, removed)": "Ignoriert (defekt, entfernt)",
    "None": "Keine",
    "Riser balancing valve": "Strangregulierventil",
    "Differential pressure controller": "Differenzdruckregler",
    "Presettable thermostatic valve": "Voreinstellbares Thermostatventil",
    "Automatic flow limitation": "Automatische Volumenstrombegrenzung",
    "per metre at a height": "je Meter bei einer Höhe",
    "per section": "je Glied",
    "Heat load of a room (W)": "Heizlast eines Raums (W)",
    "Room temperature (°C)": "Raumtemperatur (°C)",
    "Radiator type": "Heizkörpertyp",
    "Radiator standard output at 75/65/20 °C (W)": "Normwärmeleistung des Heizkörpers bei 75/65/20 °C (W)",
    "Valve series": "Ventilbaureihe",
    "Riser": "Strang",
    "zones": "Zonen",
    "radiators": "Heizkörper",
    "Heat load of the radiator (W)": "Heizlast des Heizkörpers (W)",
    "Flow (l/h)": "Volumenstrom (l/h)",
    "Temperature drop (K)": "Temperaturspreizung (K)",
    "Flow temperature (°C)": "Vorlauftemperatur (°C)",
    "Return temperature (°C)": "Rücklauftemperatur (°C)",
    "Valve pressure drop (kPa)": "Druckverlust am Ventil (kPa)",
    "Valve kv (m³/h)": "kv des Ventils (m³/h)",
    "Valve presetting": "Voreinstellung des Ventils",
    "Pump flow (m³/h)": "Förderstrom der Pumpe (m³/h)",
    "Pump head (m)": "Förderhöhe der Pumpe (m)",
    "much smaller temperature drop than the rest: undersized, a candidate for replacement":
        "viel kleinere Spreizung als die übrigen: unterdimensioniert, Kandidat für einen Austausch",
    "return close to the room temperature: very oversized": "Rücklauf nahe der Raumtemperatur: stark überdimensioniert",
    "cannot give its share at the system's flow temperature":
        "kann seinen Anteil bei der Vorlauftemperatur der Anlage nicht abgeben",
    "just undersized (at most 2 % of its load missing, or 0.5 K above the heat generator's highest flow temperature): "
    "calculated fully open":
        "knapp unterdimensioniert (höchstens 2 % seiner Last fehlen, oder 0,5 K über der höchsten Vorlauftemperatur "
        "des Wärmeerzeugers): voll geöffnet gerechnet",
    "undersized: cannot give its share even at the heat generator's highest flow temperature; calculated fully open":
        "unterdimensioniert: kann seinen Anteil auch bei der höchsten Vorlauftemperatur des Wärmeerzeugers nicht "
        "abgeben; voll geöffnet gerechnet",
    "valve pressure drop above 20 kPa: noise risk; a riser differential pressure controller helps":
        "Druckverlust am Ventil über 20 kPa: Geräuschgefahr; ein Strang-Differenzdruckregler hilft",
    "A planning aid, not a certified calculation. Check every input; settings that look plausible but are wrong leave "
    "rooms cold or the pump too strong.":
        "Eine Planungshilfe, keine geprüfte Berechnung. Prüfen Sie jede Eingabe; plausibel wirkende, aber falsche "
        "Einstellungen lassen Räume kalt oder die Pumpe zu stark.",
    "Simplified variant: the pipe lengths are assumed from the positions (a rectilinear path from the pump along each "
    "riser), with one friction per metre and a share for the fittings; the pipes in the model, their diameters and "
    "their connections are not used yet.":
        "Vereinfachtes Verfahren: Die Rohrlängen werden aus den Lagen angenommen (rechtwinklig von der Pumpe entlang "
        "jedes Strangs), mit einer Rohrreibung je Meter und einem Anteil für die Einzelwiderstände; die Rohre im "
        "Modell, ihre Durchmesser und Verbindungen werden noch nicht verwendet.",
    # reading
    "Reading the stories...": "Geschosse werden gelesen...",
    "Reading the zones...": "Zonen werden gelesen...",
    "Reading the selection...": "Auswahl wird gelesen...",
    "Reading the objects...": "Objekte werden gelesen...",
    "Reading the MEP elements...": "HKLSE-Elemente werden gelesen...",
    "Reading the model...": "Modell wird gelesen...",
    "Reading the properties...": "Eigenschaften werden gelesen...",
    "Stopped.": "Abgebrochen.",
    # window
    "Hydraulic Balancing": "Hydraulischer Abgleich",
    "Flows, valve settings and pump head of an existing hot-water heating system, from the heat load of its rooms and "
    "the radiators in the model (method B, simplified variant). Nothing is read until you press Read model. ":
        "Volumenströme, Ventileinstellungen und Förderhöhe einer bestehenden Warmwasserheizung, aus der Heizlast der "
        "Räume und den Heizkörpern im Modell (Verfahren B, vereinfacht). Gelesen wird erst mit Modell lesen. ",
    "Write to model...": "In Modell schreiben...",
    "Export...": "Exportieren...",
    "Read model": "Modell lesen",
    "Calculate": "Berechnen",
    "Project": "Projekt",
    "What to read": "Was gelesen wird",
    "The whole model": "Das ganze Modell",
    "Only what was selected (one building, one pump's circuit: its zones and radiators)":
        "Nur die Auswahl (ein Gebäude, der Kreis einer Pumpe: seine Zonen und Heizkörper)",
    "Use the selection": "Auswahl übernehmen",
    "Only the elements the current view shows (layer combination and renovation filter)":
        "Nur die Elemente, die die aktuelle Ansicht zeigt (Ebenenkombination und Renovierungsfilter)",
    "Language (from the next start)": "Sprache (ab dem nächsten Start)",
    "Where the model keeps the values (properties)": "Wo das Modell die Werte hält (Eigenschaften)",
    "A property of the {of}. Read with Read model; your entries are written into it with Write to model. Empty: not "
    "read.":
        "Eine Eigenschaft der {of}. Gelesen mit Modell lesen; Ihre Eingaben werden mit In Modell schreiben hineingeschrieben. "
        "Leer: nicht gelesen.",
    "The heat load comes from Room Heat Load: pick the zone property it writes the design heat load into. Your entries "
    "in the tables win over the model's values.":
        "Die Heizlast kommt aus Raumweise Heizlast: die Zoneneigenschaft wählen, in die es die Norm-Heizlast schreibt. "
        "Ihre Eingaben in den Tabellen haben Vorrang vor den Werten des Modells.",
    "For the documentation (your entries)": "Für die Dokumentation (Ihre Eingaben)",
    "Inputs the model cannot tell": "Eingaben, die das Modell nicht kennt",
    "Library parts: which are radiators and pumps": "Bibliothekselemente: welche Heizkörper und Pumpen sind",
    "Library part": "Bibliothekselement",
    "Placed": "Platziert",
    "Is a": "Ist ein(e)",
    "Suggested from the name; double-click to change it.": "Aus dem Namen vorgeschlagen; Doppelklick ändert es.",
    "Zone categories: which are rooms": "Zonenkategorien: welche Räume sind",
    "Zone category": "Zonenkategorie",
    "Zones": "Zonen",
    "Use": "Verwendung",
    "Only rooms take radiators. Zones that hold other zones (a plot, the gross area of a building) are never rooms.":
        "Nur Räume nehmen Heizkörper auf. Zonen, die andere Zonen enthalten (ein Flurstück, die Bruttofläche eines "
        "Gebäudes), sind nie Räume.",
    "Rooms": "Räume",
    "Only rooms with a heat load or a radiator": "Nur Räume mit Heizlast oder Heizkörper",
    "Double-click Heat load, θi or Heating to change it (for every selected row); empty it to go back to the model's "
    "value.":
        "Doppelklick auf Heizlast, θi oder Beheizung ändert den Wert (für jede ausgewählte Zeile); leer lassen für den "
        "Wert des Modells.",
    "Check": "Prüfen",
    "New or changed since the last run": "Neu oder geändert seit dem letzten Lauf",
    "Storey": "Geschoss",
    "No.": "Nr.",
    "Name": "Name",
    "Heat load W": "Heizlast W",
    "The design heat load of the room: your entry, else the zone property picked on the Project tab":
        "Die Norm-Heizlast des Raums: Ihre Eingabe, sonst die auf der Registerkarte Projekt gewählte Zoneneigenschaft",
    "Source": "Herkunft",
    "Heating": "Beheizung",
    "Σ standard output W": "Σ Normwärmeleistung W",
    "The sum of the radiators' outputs at 75/65/20 °C": "Die Summe der Leistungen der Heizkörper bei 75/65/20 °C",
    "Notes": "Hinweise",
    "Double-click Type, Standard output, Design output, Design θi, Kind, Room, Pump, Riser or Valve series to change it "
    "for every selected row (assign a valve series to many radiators at once); empty it to go back to the model's "
    "value. Select the row and press Return to select the radiator in Archicad.":
        "Doppelklick auf Typ, Normwärmeleistung, Auslegungsleistung, Auslegungs-θi, Art, Raum, Pumpe, Strang oder Ventilbaureihe ändert "
        "den Wert für jede "
        "ausgewählte Zeile (so erhalten viele Heizkörper auf einmal eine Ventilbaureihe); leer lassen für den Wert des "
        "Modells. Zeile wählen und Eingabe drücken wählt den Heizkörper in Archicad aus.",
    "Type": "Typ",
    "Length A of the object": "Länge A des Objekts",
    "Height ZZYZX of the object": "Höhe ZZYZX des Objekts",
    "Standard output W": "Normwärmeleistung W",
    "Output at 75/65/20 °C: your entry, the property, or from the type and the size":
        "Leistung bei 75/65/20 °C: Ihre Eingabe, die Eigenschaft, oder aus Typ und Größe",
    "Kind": "Art",
    "Enter the series on the Network tab": "Die Baureihen auf der Registerkarte Netz eingeben",
    "Radiator types: the standard output at 75/65/20 °C from the type and the size. Confirm each type once with the "
    "manufacturer's value; double-click to change it.":
        "Heizkörpertypen: die Normwärmeleistung bei 75/65/20 °C aus Typ und Größe. Jeden Typ einmal mit dem Wert des "
        "Herstellers bestätigen; Doppelklick ändert ihn.",
    "Value": "Wert",
    "Per metre of length at a height, or per section": "Je Meter Baulänge bei einer Bauhöhe, oder je Glied",
    "Output at 75/65/20 °C per metre or per section": "Leistung bei 75/65/20 °C je Meter oder je Glied",
    "at height m": "bei Höhe m",
    "The height the value per metre is for; other heights scale with h^0.8":
        "Die Bauhöhe, für die der Meterwert gilt; andere Höhen werden mit h^0,8 umgerechnet",
    "Section width m": "Gliedteilung m",
    "The pitch of one section (60 mm for cast-iron radiators)": "Die Teilung eines Glieds (60 mm bei Gussradiatoren)",
    "Radiator exponent; empty: the project's": "Heizkörperexponent; leer: der des Projekts",
    "Network and pumps": "Netz und Pumpen",
    "Pumps (one per circuit)": "Pumpen (eine je Kreis)",
    "Location": "Lage",
    "Where the pipes start: the pump or heat generator. Pick it with Location from the selection.":
        "Wo die Rohrführung beginnt: die Pumpe oder der Wärmeerzeuger. Mit Lage aus der Auswahl wählen.",
    "Add pump": "Pumpe hinzufügen",
    "Location from the selection": "Lage aus der Auswahl",
    "Assign the selected radiators": "Ausgewählte Heizkörper zuordnen",
    "Remove": "Entfernen",
    "Assign: select the pump's row here and its radiators (or their zones) in Archicad.":
        "Zuordnen: hier die Zeile der Pumpe wählen und in Archicad ihre Heizkörper (oder deren Zonen).",
    "Risers": "Stränge",
    "Storeys": "Geschosse",
    "Balancing": "Abgleich",
    "What throttles the riser at its foot; double-click to change it":
        "Was den Strang an seinem Fuß drosselt; Doppelklick ändert es",
    "Risers are suggested from radiators stacked over each other; name them yourself in the Riser column of the "
    "Radiators tab or with a property.":
        "Stränge werden aus übereinander stehenden Heizkörpern vorgeschlagen; benennen Sie sie selbst in der Spalte "
        "Strang der Registerkarte Heizkörper oder mit einer Eigenschaft.",
    "Valve series (manufacturer data you enter)": "Ventilbaureihen (Herstellerdaten, die Sie eingeben)",
    "kv per setting (m³/h)": "kv je Voreinstellung (m³/h)",
    "Min. Δp kPa": "Min. Δp kPa",
    "Automatic flow limitation: the least pressure drop it needs":
        "Automatische Volumenstrombegrenzung: der kleinste Differenzdruck, den sie braucht",
    "Add series...": "Baureihe hinzufügen...",
    "Without a series a radiator still gets its flow, pressure drop and kv; its presetting needs the valve's data.":
        "Ohne Baureihe erhält ein Heizkörper trotzdem Volumenstrom, Druckverlust und kv; die Voreinstellung braucht "
        "die Daten des Ventils.",
    "Results": "Ergebnisse",
    "Press Calculate.": "Berechnen drücken.",
    "Load W": "Last W",
    "The room's heat load split by the standard outputs": "Die Heizlast des Raums, nach den Normwärmeleistungen aufgeteilt",
    "Q75 W": "Q75 W",
    "Standard output at 75/65/20 °C": "Normwärmeleistung bei 75/65/20 °C",
    "needs θF °C": "braucht θV °C",
    "The flow temperature this radiator needs at the design drop":
        "Die Vorlauftemperatur, die dieser Heizkörper bei der Auslegungsspreizung braucht",
    "Its temperature drop at the system's flow temperature": "Seine Spreizung bei der Vorlauftemperatur der Anlage",
    "Path m": "Weg m",
    "Assumed one-way pipe length from the pump": "Angenommene einfache Rohrlänge ab der Pumpe",
    "Path kPa": "Weg kPa",
    "Pipes, fittings and radiator, flow and return": "Rohre, Einzelwiderstände und Heizkörper, Vor- und Rücklauf",
    "Valve kPa": "Ventil kPa",
    "Pressure drop the valve throttles": "Der Differenzdruck, den das Ventil drosselt",
    "m³/h at 1 bar": "m³/h bei 1 bar",
    "Presetting": "Voreinstellung",
    "Pump / riser": "Pumpe / Strang",
    "Flow": "Volumenstrom",
    "Head / Δp kPa": "Förderhöhe / Δp kPa",
    "Head m": "Förderhöhe m",
    "Setting": "Einstellung",
    "Write to model (only when you press Write to model)": "In Modell schreiben (nur mit In Modell schreiben)",
    "Pick editable properties of the radiators (and of the pump elements); create them in the Property Manager first, "
    "with IFC4 names where IFC4 has them. Your entries go into the properties picked on the Project tab. Empty: not "
    "written.":
        "Bearbeitbare Eigenschaften der Heizkörper (und der Pumpenelemente) wählen; vorher im Eigenschaften-Manager "
        "anlegen, mit den IFC4-Namen, wo IFC4 welche hat. Ihre Eingaben gehen in die auf der Registerkarte Projekt "
        "gewählten Eigenschaften. Leer: nicht geschrieben.",
    "Problems": "Probleme",
    "Everything that was left out, is implausible or could not be calculated. Double-click a row to select its element "
    "in Archicad.":
        "Alles, was weggelassen wurde, unplausibel ist oder nicht berechnet werden konnte. Doppelklick auf eine Zeile "
        "wählt ihr Element in Archicad aus.",
    "Severity": "Gewicht",
    "Element": "Element",
    "Problem": "Problem",
    "Graphisoft's help on modelling MEP systems": "Hilfe von Graphisoft zur Modellierung von HKLSE-Anlagen",
    "Note": "Hinweis",
    # editing and pumps
    "Enter a number, or nothing to use the model's value.": "Eine Zahl eingeben, oder nichts für den Wert des Modells.",
    "Enter a positive number, or nothing to use the model's value.":
        "Eine positive Zahl eingeben, oder nichts für den Wert des Modells.",
    "Enter a positive number, or nothing for the suggestion.": "Eine positive Zahl eingeben, oder nichts für den Vorschlag.",
    "Select a pump's row first.": "Zuerst die Zeile einer Pumpe wählen.",
    "A circuit needs at least one pump.": "Ein Kreis braucht mindestens eine Pumpe.",
    "Select the pump or heat generator in Archicad first.": "Zuerst die Pumpe oder den Wärmeerzeuger in Archicad auswählen.",
    "The position of the selected element could not be read.": "Die Lage des ausgewählten Elements ließ sich nicht lesen.",
    "The location of {pump} is taken from the selected element.":
        "Die Lage von {pump} ist aus dem ausgewählten Element übernommen.",
    "Select the radiators or their zones in Archicad first.": "Zuerst die Heizkörper oder ihre Zonen in Archicad auswählen.",
    "{count} radiator(s) assigned to {pump}.": "{count} Heizkörper {pump} zugeordnet.",
    "Name (manufacturer and series)": "Name (Hersteller und Baureihe)",
    "kv per setting, setting=kv; ...": "kv je Voreinstellung, Stufe=kv; ...",
    "Minimum pressure drop (automatic flow limitation), kPa":
        "Mindestdifferenzdruck (automatische Volumenstrombegrenzung), kPa",
    "Example: 1=0.05; 2=0.09; 3=0.14; 4=0.22; 5=0.32; 6=0.45 (from the valve's data sheet, kv in m³/h at the valve's "
    "P-band)":
        "Beispiel: 1=0,05; 2=0,09; 3=0,14; 4=0,22; 5=0,32; 6=0,45 (aus dem Datenblatt des Ventils, kv in m³/h beim "
        "P-Bereich des Ventils)",
    "Enter the kv per setting as setting=kv; ...": "kv je Voreinstellung als Stufe=kv; ... eingeben",
    "Cancel": "Abbrechen",
    # start and reading
    "Press Read model to read the rooms and radiators.": "Modell lesen drücken, um Räume und Heizkörper zu lesen.",
    "Select the zones and radiators of the building or circuit in Archicad first.":
        "Zuerst die Zonen und Heizkörper des Gebäudes oder Kreises in Archicad auswählen.",
    "{count} element(s) taken. Press Read model.": "{count} Element(e) übernommen. Modell lesen drücken.",
    "{count} element(s) taken from the selection. Only the selected radiators and zones (and the rooms of those "
    "radiators) are read and shown; switch to the whole model and press Read model to go back.":
        "{count} Element(e) aus der Auswahl übernommen. Nur die ausgewählten Heizkörper und Zonen (und die Räume dieser "
        "Heizkörper) werden gelesen und gezeigt; zurück mit Das ganze Modell und Modell lesen.",
    "Pick the elements with Use the selection first, or read the whole model.":
        "Zuerst die Elemente mit Auswahl übernehmen wählen, oder das ganze Modell lesen.",
    "{zones} zone(s) and {objects} object(s) read: {radiators} radiator(s), {rooms} room(s) with a heat load. ":
        "{zones} Zone(n) und {objects} Objekt(e) gelesen: {radiators} Heizkörper, {rooms} Raum/Räume mit Heizlast. ",
    "{count} element(s) the current view hides are left out. ":
        "{count} Element(e), die die aktuelle Ansicht ausblendet, bleiben unberücksichtigt. ",
    "Mark the radiators' library parts on the Project tab. ":
        "Die Bibliothekselemente der Heizkörper auf der Registerkarte Projekt markieren. ",
    "Pick the zone property with the heat load on the Project tab, or enter the loads on the Rooms tab. ":
        "Die Zoneneigenschaft mit der Heizlast auf der Registerkarte Projekt wählen, oder die Lasten auf der "
        "Registerkarte Räume eingeben. ",
    "typical value of a panel radiator type {type}, 600 mm high: enter the manufacturer's":
        "typischer Wert eines Plattenheizkörpers Typ {type}, 600 mm hoch: den Wert des Herstellers eingeben",
    "type {type} and the size": "Typ {type} und Größe",
    "The inputs changed: press Calculate again.": "Die Eingaben haben sich geändert: erneut Berechnen drücken.",
    "The inputs changed: press Calculate again. The results below are those of the inputs before; they are not exported "
    "or written to the model.":
        "Die Eingaben haben sich geändert: erneut Berechnen drücken. Die Ergebnisse unten gehören zu den vorherigen "
        "Eingaben; sie werden nicht exportiert und nicht in das Modell geschrieben.",
    "Not exported: the inputs changed after the last calculation. Press Calculate, then Export.":
        "Nicht exportiert: die Eingaben haben sich seit der letzten Berechnung geändert. Berechnen drücken, dann "
        "Exportieren.",
    "Not written: the inputs changed after the last calculation. Press Calculate, then Write to model.":
        "Nicht geschrieben: die Eingaben haben sich seit der letzten Berechnung geändert. Berechnen drücken, dann In "
        "Modell schreiben.",
    "{pumps}: moved or deleted in the model; check the location on the Network and pumps tab. ":
        "{pumps}: im Modell verschoben oder gelöscht; die Position auf der Registerkarte Netz und Pumpen prüfen. ",
    "The project is not saved yet: your entries are kept only while this window is open. ":
        "Das Projekt ist noch nicht gespeichert: Ihre Eingaben bleiben nur, solange dieses Fenster offen ist. ",
    "R{number}": "S{number}",
    "heated, but no radiator": "beheizt, aber ohne Heizkörper",
    "radiators, but no heat load": "Heizkörper, aber keine Heizlast",
    "new": "neu",
    "changed": "geändert",
    "no room": "kein Raum",
    "nearest room": "nächster Raum",
    "missing: enter the output of this type": "fehlt: Leistung dieses Typs eingeben",
    "the selected element": "das ausgewählte Element",
    "assumed below its radiators": "unter ihren Heizkörpern angenommen",
    "In the model: {pipes} pipe or fitting object(s) by their library part names":
        "Im Modell: {pipes} Rohr- oder Formteilobjekt(e) nach den Namen ihrer Bibliothekselemente",
    "; MEP piping elements: {mep}.": "; HKLSE-Rohrleitungselemente: {mep}.",
    "; no MEP piping elements (or Archicad 27 and earlier, which do not list them).":
        "; keine HKLSE-Rohrleitungselemente (oder Archicad 27 und älter, die sie nicht auflisten).",
    # problems
    "underfloor or other heating: listed, not calculated (balance its loops at the manifold)":
        "Fußbodenheizung oder andere: aufgeführt, nicht berechnet (Heizkreise am Verteiler abgleichen)",
    "heated room ({load} W) without a radiator": "beheizter Raum ({load} W) ohne Heizkörper",
    "no heat load: its radiators are left out (pick the zone property or enter it on the Rooms tab)":
        "keine Heizlast: seine Heizkörper bleiben unberücksichtigt (Zoneneigenschaft wählen oder auf der Registerkarte "
        "Räume eingeben)",
    "{count} of its {total} radiators have no standard output: {uncovered} W of the room's load (their share by "
    "length) stay uncovered; the others are calculated with the rest":
        "{count} seiner {total} Heizkörper haben keine Normwärmeleistung: {uncovered} W der Raumheizlast (ihr Anteil "
        "nach Länge) bleiben ungedeckt; die anderen werden mit dem Rest berechnet",
    "ignored by your entry": "durch Ihre Eingabe ignoriert",
    "{kind}: balanced per loop or riser, not per radiator; listed, not calculated":
        "{kind}: Abgleich je Kreis oder Strang, nicht je Heizkörper; aufgeführt, nicht berechnet",
    "no room found (none within {distance} m): pick it in the Room column":
        "kein Raum gefunden (keiner innerhalb {distance} m): in der Spalte Raum wählen",
    "its size could not be read from the object": "seine Größe ließ sich nicht aus dem Objekt lesen",
    "no standard output: enter the output of the type {type} or of the radiator":
        "keine Normwärmeleistung: Leistung des Typs {type} oder des Heizkörpers eingeben",
    "outside the room's outline; taken as the nearest room's": "außerhalb des Raumumrisses; dem nächsten Raum zugeordnet",
    "{count} MEP terminal(s) of the piping domain are not read as radiators yet":
        "{count} HKLSE-Endgerät(e) der Rohrleitungen werden noch nicht als Heizkörper gelesen",
    "Press Read model first.": "Zuerst Modell lesen drücken.",
    "Enter {label} on the Project tab.": "{label} auf der Registerkarte Projekt eingeben.",
    "{label} cannot be negative.": "{label} kann nicht negativ sein.",
    "The temperature drop and the exponent must be above 0.": "Spreizung und Exponent müssen über 0 liegen.",
    "No radiator can be calculated yet: see the Problems tab.":
        "Noch kann kein Heizkörper berechnet werden: siehe Registerkarte Probleme.",
    "{pump} has no location: it is assumed 1 m below the middle of its radiators; pick it with Location from the "
    "selection":
        "{pump} hat keine Lage: angenommen 1 m unter der Mitte ihrer Heizkörper; mit Lage aus der Auswahl wählen",
    "Calculating...": "Wird berechnet...",
    "kv {kv} below the smallest setting of {series}: the valve cannot throttle that much":
        "kv {kv} unter der kleinsten Stufe von {series}: das Ventil kann nicht so stark drosseln",
    "kv {kv} above the largest setting of {series}: fully open is not enough":
        "kv {kv} über der größten Stufe von {series}: ganz offen reicht nicht",
    "{count} radiator(s) have no valve series: their presetting needs the valve's data (Network tab); flow, pressure "
    "drop and kv are given":
        "{count} Heizkörper ohne Ventilbaureihe: ihre Voreinstellung braucht die Daten des Ventils (Registerkarte Netz); "
        "Volumenstrom, Druckverlust und kv sind angegeben",
    "{series}: enter the minimum pressure drop of the automatic flow limitation; the thermostatic valve's value is "
    "used":
        "{series}: Mindestdifferenzdruck der Volumenstrombegrenzung eingeben; der Wert des Thermostatventils wird "
        "verwendet",
    "undersized: needs a flow temperature of {needed} °C, above the {limit} °C the heat generator gives; {uncovered} W "
    "of its {share} W are missing even at {limit} °C":
        "unterdimensioniert: braucht eine Vorlauftemperatur von {needed} °C, über den {limit} °C des Wärmeerzeugers; "
        "auch bei {limit} °C fehlen {uncovered} W seiner {share} W",
    "the critical radiator: it needs the highest flow temperature, {needed} °C, so the system runs at the heat "
    "generator's highest, {theta} °C":
        "der ungünstigste Heizkörper: er braucht die höchste Vorlauftemperatur, {needed} °C, daher läuft die Anlage "
        "mit der höchsten des Wärmeerzeugers, {theta} °C",
    "the critical radiator: sets the flow temperature of {theta} °C":
        "der ungünstigste Heizkörper: bestimmt die Vorlauftemperatur von {theta} °C",
    "Flow temperature of the system: {theta} °C, the heat generator's highest: {count} radiator(s) need more, most of "
    "all {type} in {room} ({needed} °C). ":
        "Vorlauftemperatur der Anlage: {theta} °C, die höchste des Wärmeerzeugers: {count} Heizkörper brauchen mehr, am "
        "meisten {type} in {room} ({needed} °C). ",
    "Without them {theta} °C would be enough. ": "Ohne sie würden {theta} °C genügen. ",
    "{count} radiator(s) cannot give their load, {missing} W are missing: see the Problems tab. ":
        "{count} Heizkörper können ihre Last nicht abgeben, es fehlen {missing} W: siehe Registerkarte Probleme. ",
    "stays cold: {missing} W missing": "bleibt kalt: {missing} W fehlen",
    "Missing W": "Fehlt W",
    "What the radiator cannot give of its load at the system's flow temperature: the room stays colder by it":
        "Was der Heizkörper bei der Vorlauftemperatur der Anlage von seiner Last nicht abgeben kann: um so viel bleibt "
        "der Raum kälter",
    "Heat load missing in rooms that stay cold W": "Fehlende Heizlast in Räumen, die kalt bleiben W",
    "{pump} / {riser}: the set point is raised to {dp} kPa, as its farthest radiator needs it":
        "{pump} / {riser}: der Sollwert ist auf {dp} kPa angehoben, da ihn sein fernster Heizkörper braucht",
    "the total flow {flow} m³/h is below the heat generator's minimum flow {minimum} m³/h":
        "der gesamte Volumenstrom {flow} m³/h liegt unter dem Mindestvolumenstrom des Wärmeerzeugers {minimum} m³/h",
    "below the valve's smallest setting": "unter der kleinsten Stufe des Ventils",
    "above the valve's largest setting": "über der größten Stufe des Ventils",
    "critical radiator": "ungünstigster Heizkörper",
    "needs valve data": "braucht Ventildaten",
    "(location assumed)": "(Lage angenommen)",
    "throttles {dp} kPa, kv {kv}": "drosselt {dp} kPa, kv {kv}",
    "set point {dp} kPa (throttles {rest} kPa)": "Sollwert {dp} kPa (drosselt {rest} kPa)",
    "Flow temperature of the system: {theta} °C at a {spread} K drop across the critical radiator ({type} in {room}). ":
        "Vorlauftemperatur der Anlage: {theta} °C bei {spread} K Spreizung am ungünstigsten Heizkörper ({type} in "
        "{room}). ",
    "{pump}: {flow} m³/h, head {head} kPa ({metres} m).": "{pump}: {flow} m³/h, Förderhöhe {head} kPa ({metres} m).",
    "{count} radiator(s) calculated, {errors} problem(s) to solve: see the Problems tab. ":
        "{count} Heizkörper berechnet, {errors} Problem(e) zu lösen: siehe Registerkarte Probleme. ",
    "Calculated: {theta} °C flow temperature.": "Berechnet: {theta} °C Vorlauftemperatur.",
    "Selected {count} element(s) in Archicad.": "{count} Element(e) in Archicad ausgewählt.",
    # properties and design outputs
    "Reading the MEP connections...": "HKLSE-Verbindungen werden gelesen...",
    "(built-in)": "(integriert)",
    "(project-specific)": "(projektspezifisch)",
    "Radiator design output (W): replaces its share of the room load":
        "Auslegungsleistung des Heizkörpers (W): ersetzt seinen Anteil an der Raumheizlast",
    "Design output W": "Auslegungsleistung W",
    "Optional: the radiator's design output, e.g. from an engineer's calculation. Where set, it replaces the "
    "radiator's share of the room load, and the room load only serves as a check":
        "Optional: die Auslegungsleistung des Heizkörpers, z. B. aus der Berechnung eines Fachplaners. Wo sie gesetzt "
        "ist, ersetzt sie den Anteil des Heizkörpers an der Raumheizlast; die Raumheizlast dient dann nur der Kontrolle",
    "Design θi °C": "Auslegungs-θi °C",
    "Optional: the room temperature the radiator is designed for, e.g. 15 °C from an engineer's calculation. Where "
    "set, it replaces the room's θi for this radiator":
        "Optional: die Raumtemperatur, für die der Heizkörper ausgelegt ist, z. B. 15 °C aus der Berechnung eines "
        "Fachplaners. Wo sie gesetzt ist, ersetzt sie die θi des Raums für diesen Heizkörper",
    "nearest radiators: {list}": "nächste Heizkörper: {list}",
    "{type} in {room}, {distance} m": "{type} in {room}, {distance} m",
    "no radiator on its storey": "kein Heizkörper in seinem Geschoss",
    "the design outputs of its radiators ({total} W) differ from the room's heat load ({load} W) by {percent} %; the "
    "design outputs are used":
        "die Auslegungsleistungen seiner Heizkörper ({total} W) weichen um {percent} % von der Raumheizlast ({load} W) "
        "ab; die Auslegungsleistungen werden verwendet",
    "the design outputs of some of its radiators ({total} W) exceed the room's heat load ({load} W): its other "
    "radiators get no load":
        "die Auslegungsleistungen einiger seiner Heizkörper ({total} W) übersteigen die Raumheizlast ({load} W): seine "
        "übrigen Heizkörper erhalten keine Last",
    "load from its design output": "Last aus seiner Auslegungsleistung",
    "Radiator design room temperature (°C): replaces the room's":
        "Auslegungs-Raumtemperatur des Heizkörpers (°C): ersetzt die des Raums",
    "its own design room temperature, {theta} °C": "eigene Auslegungs-Raumtemperatur, {theta} °C",
    "just undersized: needs a flow temperature of {needed} °C, the heat generator gives {limit} °C; {uncovered} W of "
    "its {share} W are missing":
        "knapp unterdimensioniert: braucht eine Vorlauftemperatur von {needed} °C, der Wärmeerzeuger gibt {limit} °C; "
        "es fehlen {uncovered} W seiner {share} W",
    # model check
    "Model check": "Modellprüfung",
    "Press Read model.": "Modell lesen drücken.",
    "What the full variant needs from the model: radiators as MEP terminals, a connected piping network without open "
    "connections that reaches a pump or heat generator, every part in a heating flow or return MEP system, and pumps "
    "and valves with their data. Double-click a row to select its elements in Archicad.":
        "Was das ausführliche Verfahren vom Modell braucht: Heizkörper als HKLSE-Endgeräte, ein verbundenes "
        "Rohrnetz ohne offene Anschlüsse, das eine Pumpe oder einen Wärmeerzeuger erreicht, jedes Teil in einem "
        "HKLSE-System für Heizungsvorlauf oder -rücklauf, und Pumpen und Ventile mit ihren Daten. Doppelklick auf eine "
        "Zeile wählt ihre Elemente in Archicad aus.",
    "Hint": "Hinweis",
    "MEP element": "HKLSE-Element",
    "Pipe route": "Rohrleitungsführung",
    "Pipe segment": "Rohrsegment",
    "Elbow": "Bogen",
    "Transition": "Übergang",
    "Branch": "Abzweig",
    "MEP terminal": "HKLSE-Endgerät",
    "Valve or accessory": "Ventil oder Armatur",
    "Pump or heat generator (MEP equipment)": "Pumpe oder Wärmeerzeuger (HKLSE-Gerät)",
    "Fitting": "Formteil",
    "Flexible segment": "Flexibles Segment",
    "MEP network": "HKLSE-Netz",
    "the MEP elements could not be read (Archicad 27 and earlier do not list them): {error}":
        "die HKLSE-Elemente ließen sich nicht lesen (Archicad 27 und älter listen sie nicht auf): {error}",
    "the MEP network could not be read": "das HKLSE-Netz ließ sich nicht lesen",
    "the model has no MEP piping network": "das Modell hat kein HKLSE-Rohrnetz",
    "a library part object, not an MEP terminal: no pipe of the model can reach it. Fix: replace it by an MEP terminal "
    "(radiator) with piping connections and connect the flow and return routes to them":
        "ein Bibliothekselement-Objekt, kein HKLSE-Endgerät: kein Rohr des Modells kann es erreichen. Abhilfe: durch ein "
        "HKLSE-Endgerät (Heizkörper) mit Rohranschlüssen ersetzen und die Vorlauf- und Rücklaufleitungen daran "
        "anschließen",
    "a heat generator or storage tank as a library part object, not MEP equipment: no pipe of the model can reach it. "
    "Fix: replace it by MEP equipment with piping connections":
        "ein Wärmeerzeuger oder Speicher als Bibliothekselement-Objekt, kein HKLSE-Gerät: kein Rohr des Modells kann "
        "ihn erreichen. Abhilfe: durch ein HKLSE-Gerät mit Rohranschlüssen ersetzen",
    "{count} radiator(s) are library part objects, not MEP terminals":
        "{count} Heizkörper sind Bibliothekselement-Objekte, keine HKLSE-Endgeräte",
    "{count} MEP terminal(s): not read as radiators by this version yet":
        "{count} HKLSE-Endgerät(e): von dieser Version noch nicht als Heizkörper gelesen",
    "no MEP terminal (radiator) in the piping network": "kein HKLSE-Endgerät (Heizkörper) im Rohrnetz",
    "{what} at x {x}, y {y}, z {z}": "{what} bei x {x}, y {y}, z {z}",
    "{count} open connection(s): {where}. Fix: connect each route end to the MEP connection of the next element (a "
    "radiator as an MEP terminal, a valve, the pump or the heat generator), or delete the loose piece":
        "{count} offene(r) Anschluss/Anschlüsse: {where}. Abhilfe: jedes Leitungsende an den HKLSE-Anschluss des "
        "nächsten Elements anschließen (ein Heizkörper als HKLSE-Endgerät, ein Ventil, die Pumpe oder der "
        "Wärmeerzeuger), oder das lose Stück löschen",
    "{count} open connection(s)": "{count} offene(r) Anschluss/Anschlüsse",
    "the connections could not be read: {error}": "die Verbindungen ließen sich nicht lesen: {error}",
    "the connections could not be read": "die Verbindungen ließen sich nicht lesen",
    "Network part ({system})": "Netzteil ({system})",
    "{count} connected element(s) reach no pump or heat generator. Fix: connect the part to the pump or heat "
    "generator; a pump drawn inline as an MEP accessory is found by its library part name or ID (\"pump\" or "
    "\"Pumpe\"), or select it and press Location from the selection on the Network tab":
        "{count} verbundene(s) Element(e) erreichen keine Pumpe und keinen Wärmeerzeuger. Abhilfe: das Netzteil an "
        "die Pumpe oder den Wärmeerzeuger anschließen; eine als HKLSE-Armatur in der Leitung gezeichnete Pumpe wird "
        "am Namen ihres Bibliothekselements oder an ihrer ID (\"Pumpe\") erkannt, oder sie auswählen und auf der "
        "Registerkarte Netz Lage aus der Auswahl drücken",
    "{count} connected network part(s): {flow} in a flow system, {back} in a return system. A network drawn in one "
    "piece has one part for the flow and one for the return of each circuit":
        "{count} verbundene(s) Netzteil(e): {flow} in einem Vorlaufsystem, {back} in einem Rücklaufsystem. Ein in "
        "einem Stück gezeichnetes Netz hat je Kreis ein Teil für den Vorlauf und eines für den Rücklauf",
    "{count} network part(s) reach no pump or heat generator":
        "{count} Netzteil(e) erreichen keine Pumpe und keinen Wärmeerzeuger",
    "pump or heat generator without data: it starts no circuit. Fix: select it, then Location from the selection on "
    "the Network tab":
        "Pumpe oder Wärmeerzeuger ohne Daten: beginnt keinen Kreis. Abhilfe: auswählen, dann Lage aus der Auswahl auf "
        "der Registerkarte Netz",
    "no location in the model. Fix: select the pump (an object, MEP equipment or an MEP accessory drawn inline) and "
    "press Location from the selection on the Network tab":
        "keine Lage im Modell. Abhilfe: die Pumpe auswählen (ein Objekt, ein HKLSE-Gerät oder eine in der Leitung "
        "gezeichnete HKLSE-Armatur) und auf der Registerkarte Netz Lage aus der Auswahl drücken",
    "{count} valve(s)": "{count} Ventil(e)",
    "{count} valve(s) of series {series}": "{count} Ventil(e) der Baureihe {series}",
    "{count} valve(s) without a valve series, so without kv data. Fix in Archicad: give each valve's MEP accessory a "
    "property with its valve series (the manufacturer's series, e.g. a custom property \"Valve series\" for the MEP "
    "accessories), then pick that property as Valve series on the Project tab and enter the series' kv per setting "
    "on the Network tab":
        "{count} Ventil(e) ohne Ventilbaureihe, also ohne kv-Daten. Abhilfe in Archicad: der HKLSE-Armatur jedes "
        "Ventils eine Eigenschaft mit ihrer Ventilbaureihe geben (die Baureihe des Herstellers, z. B. eine eigene "
        "Eigenschaft \"Ventilbaureihe\" für die HKLSE-Armaturen), dann diese Eigenschaft auf der Registerkarte "
        "Projekt als Ventilbaureihe wählen und den kv der Baureihe je Stufe auf der Registerkarte Netz eingeben",
    "valve series {series} has no kv data. Fix: add the series with its kv per setting on the Network tab":
        "Ventilbaureihe {series} hat keine kv-Daten. Abhilfe: die Baureihe mit ihrem kv je Stufe auf der "
        "Registerkarte Netz hinzufügen",
    "{count} pump(s), heat generator(s) or valve(s) without data":
        "{count} Pumpe(n), Wärmeerzeuger oder Ventil(e) ohne Daten",
    "not in a heating flow or return MEP system ({systems}). Fix: set its MEP system to the heating flow or return "
    "system in its settings":
        "in keinem HKLSE-System für Heizungsvorlauf oder -rücklauf ({systems}). Abhilfe: in seinen Einstellungen das "
        "HKLSE-System des Heizungsvorlaufs oder -rücklaufs wählen",
    "{count} element(s) without a heating flow or return MEP system":
        "{count} Element(e) ohne HKLSE-System für Heizungsvorlauf oder -rücklauf",
    "no element in a heating flow MEP system": "kein Element in einem HKLSE-System für den Heizungsvorlauf",
    "no element in a heating return MEP system": "kein Element in einem HKLSE-System für den Heizungsrücklauf",
    "Full variant possible: the model holds a complete heating network. This version still calculates the simplified "
    "variant.":
        "Ausführliches Verfahren möglich: das Modell enthält ein vollständiges Heizungsnetz. Diese Version berechnet "
        "noch das vereinfachte Verfahren.",
    "Simplified variant only: {reasons}.": "Nur vereinfachtes Verfahren: {reasons}.",
    # export
    "Press Calculate first; there is nothing to export yet.": "Zuerst Berechnen drücken; es gibt noch nichts zu exportieren.",
    "Export the hydraulic balancing": "Hydraulischen Abgleich exportieren",
    "Hydraulic balancing {stamp}.xlsx": "Hydraulischer Abgleich {stamp}.xlsx",
    "Room heat load W": "Heizlast des Raums W",
    "Load of the radiator W": "Last des Heizkörpers W",
    "Source of Q75": "Herkunft von Q75",
    "Needed flow temperature °C": "Benötigte Vorlauftemperatur °C",
    "Flow l/h": "Volumenstrom l/h",
    "Path pressure loss kPa": "Druckverlust des Wegs kPa",
    "Valve pressure drop kPa": "Differenzdruck am Ventil kPa",
    "Valves": "Ventile",
    "Cannot write {path}: {error}": "{path} kann nicht geschrieben werden: {error}",
    "Exported {count} valve(s) to {path}. The Excel workbook also holds the pumps, risers, inputs and report.":
        "{count} Ventil(e) nach {path} exportiert. Die Excel-Arbeitsmappe enthält auch Pumpen, Stränge, Eingaben und "
        "Bericht.",
    "Δp at the riser foot kPa": "Δp am Strangfuß kPa",
    "Throttled kPa": "Gedrosselt kPa",
    "Set point kPa": "Sollwert kPa",
    "Flow m³/h": "Förderstrom m³/h",
    "Head kPa": "Förderhöhe kPa",
    "Property: {label}": "Eigenschaft: {label}",
    "Radiator type {type}": "Heizkörpertyp {type}",
    "W/section": "W/Glied",
    "at {height} m height": "bei {height} m Bauhöhe",
    "section width {width} m": "Gliedteilung {width} m",
    "Valve series {series}": "Ventilbaureihe {series}",
    "Input": "Eingabe",
    "Unit": "Einheit",
    "Reference": "Quelle",
    "Date": "Datum",
    "Script": "Skript",
    "Method": "Verfahren",
    "Hydraulic balancing, method B (room by room), after the heat load of the rooms":
        "Hydraulischer Abgleich, Verfahren B (raumweise), nach der Heizlast der Räume",
    "Variant": "Variante",
    "simplified": "vereinfacht",
    "Why": "Warum",
    "What the model holds of the network": "Was das Modell vom Netz enthält",
    "Read": "Gelesen",
    "the selection only": "nur die Auswahl",
    "the whole model": "das ganze Modell",
    "Flow temperature of the system °C": "Vorlauftemperatur der Anlage °C",
    "Critical radiator": "Ungünstigster Heizkörper",
    "Heat load of the rooms read W": "Heizlast der gelesenen Räume W",
    "Heat load on the calculated radiators W": "Heizlast auf den berechneten Heizkörpern W",
    "Pump {pump}": "Pumpe {pump}",
    "{flow} m³/h, head {head} kPa ({metres} m)": "{flow} m³/h, Förderhöhe {head} kPa ({metres} m)",
    "{errors} to solve, {checks} to check (see Problems)": "{errors} zu lösen, {checks} zu prüfen (siehe Probleme)",
    "Sources": "Herkunft der Werte",
    "each value says whether it comes from the model, your entry, a manufacturer table you entered (your entry), is "
    "physically derived or a suggested default":
        "jeder Wert sagt, ob er aus dem Modell, aus Ihrer Eingabe, aus einer von Ihnen eingegebenen Herstellertabelle "
        "(Ihre Eingabe) stammt, physikalisch hergeleitet oder ein Vorschlagswert ist",
    "Pumps": "Pumpen",
    "Inputs": "Eingaben",
    "Report": "Bericht",
    "Item": "Punkt",
    "Exported {count} valve(s) to {path}.": "{count} Ventil(e) nach {path} exportiert.",
    # writing
    "Nothing to write: pick properties on the Results tab (and Calculate), or on the Project tab for your entries.":
        "Nichts zu schreiben: Eigenschaften auf der Registerkarte Ergebnisse wählen (und Berechnen), oder auf der "
        "Registerkarte Projekt für Ihre Eingaben.",
    "Checking what would change...": "Es wird geprüft, was sich ändern würde...",
    "{changing} of {count} value(s) change": "{changing} von {count} Wert(en) ändern sich",
    "{count} value(s)": "{count} Wert(e)",
    "The model already holds these values: nothing to write.": "Das Modell enthält diese Werte schon: nichts zu schreiben.",
    "Write into the model?\n\n{lines}\n\nIt is one step that Undo takes back.":
        "In das Modell schreiben?\n\n{lines}\n\nEs ist ein Schritt, den Rückgängig zurücknimmt.",
    "Writing...": "Wird geschrieben...",
    "{failed} of {count} value(s) were not written: is the property available for these elements? See the palette's "
    "output.":
        "{failed} von {count} Wert(en) wurden nicht geschrieben: ist die Eigenschaft für diese Elemente verfügbar? "
        "Siehe die Ausgabe der Palette.",
    "Wrote {count} value(s).": "{count} Wert(e) geschrieben.",
}


# ---- the self-test (no Archicad needed) ----

class MadeUpArchicad:
    """ Answers the commands the script reads a model with, from the README's example: storeys at 0, 3 and 6 m, a pump
    and five radiators, each alone in its room. It writes nothing. """

    def __init__(self):
        self.project = {"isUntitled": False, "projectName": "Example", "projectLocation": "C:/one/Example.pln"}
        self.objects: dict[str, dict] = {}
        self.zones: dict[str, dict] = {}
        self.add("pump", "Pumpe", 0.0, 0.0, 0, 0.0)
        for name, x, floor in (("A", 4.0, 0), ("B", 4.0, 1), ("C", 4.0, 2), ("D", 10.0, 0), ("E", 10.0, 1)):
            self.add(name, "Heizkörper", x, 0.0, floor, 1.0)

    def add(self, guid: str, part: str, x: float, y: float, floor: int, above: float) -> None:
        self.objects[guid] = {"part": part, "x": x, "y": y, "floor": floor, "z": 3.0 * floor + above}
        if part != "Pumpe":
            self.zones[f"room {guid}"] = {"x": x, "y": y, "floor": floor}

    def details(self, elements: list[dict], _fields: list[str]) -> list[dict]:
        answer = []
        for guid in (e["elementId"]["guid"] for e in elements):
            if guid in self.objects:
                o = self.objects[guid]
                answer.append({"type": "Object", "floorIndex": o["floor"], "details": {
                    "origin": {"x": o["x"], "y": o["y"], "z": o["z"]}, "libPart": {"name": o["part"]},
                    "dimensions": {"x": 1.0, "y": 0.1, "z": 0.6}, "angle": 0.0}})
            elif guid in self.zones:
                z = self.zones[guid]
                corners = ((-1, -1), (1, -1), (1, 1), (-1, 1))
                answer.append({"type": "Zone", "floorIndex": z["floor"], "details": {
                    "polygonOutline": [{"x": z["x"] + dx, "y": z["y"] + dy} for dx, dy in corners],
                    "zCoordinate": 3.0 * z["floor"], "height": 2.8, "name": guid, "numberStr": ""}})
            else:
                answer.append({"error": {"code": 1, "message": "no such element"}})
        return answer

    def run(self, command: str, parameters: dict | None = None) -> dict:
        parameters = parameters or {}
        if command == "GetProjectInfo":
            return self.project
        if command == "GetStories":
            return {"stories": [{"index": i, "name": str(i), "level": 3.0 * i} for i in range(3)]}
        if command == "GetElementsByType":
            guids = self.zones if parameters["elementType"] == "Zone" else self.objects
            return {"elements": [{"elementId": {"guid": g}} for g in guids]}
        if command == "Get2DBoundingBoxes":
            boxes = []
            for guid in (e["elementId"]["guid"] for e in parameters["elements"]):
                o = self.objects.get(guid)
                boxes.append({"boundingBox2D": {"xMin": o["x"] - 0.5, "xMax": o["x"] + 0.5, "yMin": o["y"] - 0.05,
                                                "yMax": o["y"] + 0.05}} if o else {"error": {"code": 1}})
            return {"boundingBoxes2D": boxes}
        if command == "SetPropertyValuesOfElements":
            raise AssertionError("the self-test writes nothing")
        return {}  # no properties, attributes or MEP elements


def self_test() -> int:
    """ Checks the numbers of the README's example and what must survive a change of the model, in a hidden window
    with a made-up model. Its files go into a temporary folder. """
    import tempfile
    model = MadeUpArchicad()
    failures = 0

    def check(label: str, got, wanted) -> None:
        nonlocal failures
        ok = abs(got - wanted) < 0.006 if isinstance(wanted, float) and got is not None else got == wanted
        failures += 0 if ok else 1
        shown = f"{got:.2f}" if isinstance(got, float) else got
        print(f"  {'ok  ' if ok else 'FAIL'} {label}: {shown}" + ("" if ok else f" (expected {wanted})"))

    def ask_no_file(**_options):
        raise AssertionError("Export asked for a file")

    def window() -> HydraulicBalancing:
        app = HydraulicBalancing()
        app.window.root.withdraw()
        app.load()
        return app

    def example(app: HydraulicBalancing) -> None:
        app.data["series"]["presettable"] = {"kind": "presettable", "minDp": "",
                                             "settings": "1=0.05; 2=0.09; 3=0.14; 4=0.22; 5=0.32; 6=0.45"}
        for name, load, standard in (("A", 1000, 2000), ("B", 1000, 2000), ("C", 1200, 1500), ("D", 800, 1600),
                                     ("E", 750, 1500)):
            app.data["rooms"][f"room {name}"] = {"load": str(load)}
            app.data["radiators"][name] = {"standard": str(standard), "series": "presettable"}

    def riser_of(app: HydraulicBalancing, guid: str) -> tuple[str, str]:
        r = app.rads[guid]
        return r["riser"], app._balancing(f"{r['pump']}/{r['riser']}")

    with tempfile.TemporaryDirectory() as folder:
        globals().update(
            run_tapir=model.run, run_command=lambda *_a: {"version": 30, "languageCode": "INT"},
            get_details_of_elements=model.details, show_progress=lambda *_a: False, end_progress=lambda: None,
            settings_folder=lambda: Path(folder), GLOBAL_SETTINGS=Path(folder) / "HydraulicBalancing.json")
        filedialog.asksaveasfilename = ask_no_file

        print("The README's example:")
        app = window()
        example(app)
        app.read_model()
        app.calculate()
        rows = app.result["rows"]
        check("flow temperature °C", round(app.result["flowTemperature"], 1), 69.9)
        check("critical radiator", app.result["critical"], "C")
        for name, drop, flow, valve, setting in (("A", 34.67, 24.8, 7.34, "2.0"), ("B", 34.67, 24.8, 6.56, "2.1"),
                                                 ("C", 15.0, 68.8, 5.78, "4.7"), ("D", 34.67, 19.8, 5.78, "1.8"),
                                                 ("E", 34.67, 18.6, 5.0, "1.8")):
            check(f"{name}: drop K", rows[name]["spread"], drop)
            check(f"{name}: flow l/h", round(rows[name]["flow"], 1), flow)
            check(f"{name}: valve kPa", rows[name]["valveDp"], valve)
            check(f"{name}: presetting", rows[name]["presetting"], setting)
        check("pump head kPa", app.result["pumps"]["P1"]["head"], 9.14)
        check("pump flow l/h", round(1000.0 * app.result["pumps"]["P1"]["flow"], 1), 156.8)

        print("An input changed after Calculate:")
        app.parameter_vars["roomTemperature"].set("22")
        check("the results are marked", app.stale and "inputs changed" in str(app.result_note.cget("text")), True)
        app.export()  # asks for no file
        check("Export refuses", str(app.window._status.cget("text")).startswith("Not exported"), True)
        app.properties["Flow"] = {"id": {"guid": "f"}, "guid": "f", "type": "Real", "builtIn": False, "editable": True}
        app.write_targets["flow"].set("Flow")
        app.write_back()  # writes nothing
        check("Write to model refuses", str(app.window._status.cget("text")).startswith("Not written"), True)
        app.write_targets["flow"].set("")
        app.calculate()
        check("calculated with the new input: flow temperature °C", round(app.result["flowTemperature"], 1), 71.9)
        check("the results are current", app.stale, False)
        app.data["rooms"]["room A"]["load"] = "1100"
        app._refresh()  # as every edit of a table does
        check("an edit in a table marks them too", app.stale, True)
        app.data["rooms"]["room A"]["load"] = "1000"
        app.parameter_vars["roomTemperature"].set("20")

        print("A radiator the heat generator cannot supply (C with 1000 W at 75 °C):")
        app.data["radiators"]["C"]["standard"] = "1000"
        app.calculate()
        row = app.result["rows"]["C"]
        given = 1000.0 * (15.0 / math.log(55.0 / 40.0) / DT_LN_REFERENCE) ** 1.3
        check("flow temperature °C: the heat generator's highest", app.result["flowTemperature"], 75.0)
        check("the others would need °C", round(app.result["enough"], 1), 57.4)
        check("missing W", row["uncovered"], 1200.0 - given)
        check("the room's note names the W", app.room_tree.set("room C", "notes"),
              f"stays cold: {1200.0 - given:.0f} W missing")
        check("the problem names the W", any(f"{1200.0 - given:.0f} W of its 1200 W are missing" in p["text"]
                                              for p in app.problems), True)
        app.data["radiators"]["C"]["standard"] = "1500"

        print("One radiator needs 75.3 °C, the rest 55 °C, the heat generator gives 75 °C:")
        parameters = {q["key"]: q["default"] for q in PARAMETERS}
        load = 937.0

        def output(needed: float) -> float:
            """ The standard output with which a radiator needs this flow temperature for the load. """
            lmtd = 15.0 / math.log((needed - 20.0) / (needed - 35.0))
            return load / (lmtd / DT_LN_REFERENCE) ** 1.3

        made = [{"key": n, "room": n, "standard": output(needed), "exponent": 1.3, "pump": "P1", "riser": "",
                 "x": 1.0, "y": 0.0, "z": 0.0, "series": ""} for n, needed in (("cold", 75.3), ("b", 55.0), ("c", 55.0))]
        result = balance(made, {r["key"]: {"load": load, "theta": 20.0} for r in made},
                         {"P1": {"x": 0.0, "y": 0.0, "z": 0.0}}, {}, {}, parameters)
        check("flow temperature °C", result["flowTemperature"], 75.0)
        check("missing W (490 W at 55 °C)", round(result["rows"]["cold"]["uncovered"]), 8)

        print("A new stack left of the risers:")
        app._riser_settings("P1/R1")["balancing"] = "valve"
        app._riser_settings("P1/R2")["balancing"] = "controller"
        for name, floor in (("X", 0), ("Y", 1)):
            model.add(name, "Heizkörper", 1.5, 0.0, floor, 1.0)
        app.read_model()
        check("the new riser", riser_of(app, "X"), ("R3", "none"))
        check("the riser of A, B and C", riser_of(app, "A"), ("R1", "valve"))
        check("the riser of D and E", riser_of(app, "D"), ("R2", "controller"))
        app.data["pumps"]["P2"] = {"x": 11.0, "y": 0.0, "z": 0.0}
        app._refresh()
        check("D and E on another pump", (app.rads["D"]["pump"], *riser_of(app, "D")), ("P2", "R2", "controller"))
        del app.data["pumps"]["P2"]
        for old, new in (("D", "D2"), ("E", "E2")):  # placed again at the same place, as new elements
            model.objects[new] = model.objects.pop(old)
        app.read_model()
        check("D and E replaced", riser_of(app, "D2"), ("R2", "controller"))
        for old, new in (("D2", "D"), ("E2", "E")):
            model.objects[new] = model.objects.pop(old)
        app.read_model()

        print("A pump moved in the model:")
        model.objects["pump"]["x"] = -2.0
        app.read_model()
        check("its new position", app.data["pumps"]["P1"]["x"], -2.0)
        app.data["pumps"]["P1"] = {"x": 7.0, "y": 0.0, "z": 0.0}  # a position linked to no element
        app.read_model()
        check("a position of your own stays", app.data["pumps"]["P1"]["x"], 7.0)

        print("The entries of each project:")
        app.save_data()
        app.window.root.destroy()
        app = window()
        app.read_model()
        check("read back: the riser of A", riser_of(app, "A"), ("R1", "valve"))
        check("read back: the pump", app.data["pumps"]["P1"]["x"], 7.0)
        first = app._data_file()
        app.window.root.destroy()
        model.project["projectLocation"] = "C:/two/Example.pln"
        app = window()
        check("a project of the same name elsewhere has none", app.data["pumps"], {})
        check("and a file of its own", app._data_file() != first, True)
        old = app._old_data_file()
        app.window.root.destroy()
        model.zones = {g: z for g, z in model.zones.items() if g not in ("room X", "room Y")}
        for name in "XY":
            del model.objects[name]
        with open(old, "w", encoding="utf-8") as file:  # as a version before this one saved them
            json.dump({"pumps": {"P1": {"x": 5.0, "y": 0.0, "z": 0.0}}, "risers": {"P1/R2": {"balancing": "valve"}}}, file)
        app = window()
        app.read_model()
        check("the entries saved by name alone carry over", app.data["pumps"]["P1"]["x"], 5.0)
        check("with the settings of the suggested risers", riser_of(app, "D"), ("R2", "valve"))
        app.save_data()
        check("into the project's own file", app._data_file().exists(), True)
        app.window.root.destroy()
        count = len(list((Path(folder) / "HydraulicBalancing").iterdir()))
        model.project.update(isUntitled=True, projectName="", projectLocation="")
        app = window()
        app.save_data()
        check("an untitled project reads and writes no file",
              (app.data["pumps"], len(list((Path(folder) / "HydraulicBalancing").iterdir()))), ({}, count))
        app.window.root.destroy()

    print("Library parts by their names:")
    for name, wanted in (("Heizkessel", "none"), ("Heizkörperventil", "none"), ("Heizkörper-Thermostatventil", "none"),
                         ("Radiator Valve 26", "none"), ("Heizkreisverteiler", "none"), ("Water Heater 28", "none"),
                         ("Heizkörper", "radiator"), ("Heizko\u0308rper 26", "radiator"),
                         ("Ventilheizkörper Typ 22", "radiator"), ("Heizkörper Ventilkompakt", "radiator"),
                         ("Radiator with valve", "radiator"), ("PHK 22", "radiator"), ("Konvektor", "radiator"),
                         ("Heizungspumpe", "pump")):
        check(name.replace("\u0308", "(combining)"), suggested_role(name), wanted)
    print("Panel types:")
    for name, part, wanted in (("Radiator 22", True, None), ("Heizkörper Typ 22", True, "22"), ("PHK 33", True, "33"),
                               ("Typ 33/500/160", True, "33"), ("22", False, "22"), ("Radiator 22", False, "22")):
        check(f"{name} ({'library part' if part else 'type'})", panel_type(name, part), wanted)
    print("All checks passed." if not failures else f"{failures} check(s) failed.")
    return 1 if failures else 0


if __name__ == "__main__":
    if SELF_TEST:
        sys.exit(self_test())
    require_archicad(SCRIPT_NAME)
    LANGUAGE = pick_language()
    HydraulicBalancing().run()
