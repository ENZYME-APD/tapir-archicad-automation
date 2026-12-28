# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = [
#     "numpy==2.2.6",
#     "scipy==1.15.3",
# ]
# ///

# /// tapir
# category = "quality-assurance"
# archicad-versions = [25, 27, 28, 29, 30]
# min-tapir-version = "3.0.1"
# changes = "model"
# ///

"""
Railing Auto-Fix

A design aid, not a compliance certificate: check every number against the code that applies to the project.

1. Check (read only). Each railing and its segments are read (GetDetailsOfElements, GetRailingSegmentPatterns,
   GetSubelementsOfHierarchicalElements) and compared with the limits of the window. Every height is measured from the
   railing's own base, not from the floor:
   - top rail height: the segment's height plus its vertical offset, at least the minimum (a higher minimum from a
     height of fall);
   - handrail height: the highest handrail placed in the segment plus the vertical offset, within the range;
   - gap below the bottom rail: the lowest rail placed in the segment plus the vertical offset;
   - clear gap between balusters: the centre spacing of the baluster set minus the baluster's width. The baluster
     set spans its pattern without its begin and end offsets; Archicad divides it by the set's distribution
     (Divisions: patternAmount equal divisions; PatternLength: a fixed spacing; BestDivisionByLength: equal
     divisions no longer than the length). The width is the smallest of the GDL parameters named in the window that
     a placed baluster of the segment has, else the width of the window;
   - distance between posts: the length of one pattern when the pattern has an inner post, else the segment.
   The lengths are taken in plan, so a sloping segment is measured as Archicad's horizontal clear gap.
   The settings only count when the balusters Archicad placed agree with them. What cannot be measured (several inner
   posts or baluster sets in a pattern, a pattern over a corner, a rest of unknown size without a baluster, panels, an unknown width, a railing that cannot be
   read) is listed as not checked, is not changed, and never counts as meeting the limits.

2. Solve. For each failing segment the number of patterns (n) and of baluster divisions per pattern (k) are chosen
   as a small integer programme (scipy.optimize.milp): every limit met, and the least of
       baluster weight x n x (k + 1) + post weight x n x inner posts per pattern + change weight x (|n - n now| + |k - k now|).
   The distribution type stays as it is: Divisions gets the count, a length type gets the length that gives it.
   Heights move to the nearest allowed value; the only rail of a segment is never moved, as it may be a middle rail.
   "python RailingAutoFix.py --self-test" compares the solver with trying every count, checks the worked example of
   the README and what is said about made-up railings, without Archicad.

3. Apply. The chosen railings are changed in one ModifyRailings call (one Undo step, and one more for each
   railing it has to put back), read back and checked again.
   ModifyRailings can leave a part of a refused railing changed (when Archicad refuses its second segment outright, the
   first one stays changed), so the settings are compared with those before, and the list says which of the two it is.
   Nothing is listed as fixed that the read-back, with the balusters Archicad placed, does not show.

Only segment heights, the heights of a placed handrail and rail, and the distributions of the pattern and its baluster
set are written; rail ends, connections and library parts are never touched. Archicad 29 and older (30 too, until a segment gets a pattern of its own) make every segment
follow the pattern of segment 0, so there the pattern of segment 0 is set to the best division by the post distance
and the baluster spacing, which fits every segment. Archicad 26 is left out: ModifyRailings cannot change a segment
there (#4565).

The settings are saved in Documents/Tapir/RailingAutoFix.json.
"""

import json
import math
import sys
import tkinter as tk
from itertools import zip_longest
from pathlib import Path
from tkinter import filedialog, ttk

try:
    from utilities.archicad import (ArchicadError, batched, get_details_of_elements, get_elements, get_story_names,
                                    run_command, run_tapir, select_elements)
    from utilities.export import FILE_TYPES, write_table
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    if "--self-test" not in sys.argv:
        sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
                 "utilities and aclib folders of builtin-scripts "
                 "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this "
                 "script.")


SCRIPT_NAME = "Railing Auto-Fix"
DISCLAIMER = ("A design aid, not a compliance certificate: check the limits and the results against the code that "
              "applies to the project.")
EPSILON = 1e-9
TOLERANCE = 0.0005  # m: a measured value this close to a limit passes
HEIGHT_STEP = 0.001  # m: heights are rounded to whole millimetres, away from the limit
LENGTH_STEP = 1e-4  # m: written distribution lengths are whole tenths of a millimetre. Archicad 30 ignores a change of a
                    # length by less than about 0.01 mm, and ModifyRailings then refuses the railing
EXTRA_COUNTS = 6  # how many more patterns and baluster divisions than the least the solver may choose

FAIL_COLOR = [200, 40, 40, 255]
FIX_COLOR = [230, 140, 0, 255]
FIXED_COLOR = [0, 130, 200, 255]
UNCHECKED_COLOR = [130, 70, 170, 255]
DIMMED_COLOR = [200, 200, 200, 160]

UNITS = {"mm": ("Millimetres", 0.001, 0), "in": ("Inches", 0.0254, 2)}

# name, the limits in metres (the fall height and its threshold too), and where the limits come from
UK_SOURCE = ("Source: Building Regulations 2010 (England), Approved Document K, 2013 edition: heights Diagram 3.1 (with 1.38 "
             "and 3.2), handrails 1.34, 100 mm sphere 1.39 and 3.3. The distance between posts is not from the code.")
PRESETS = {
    "uk-1100": ("UK Approved Document K: landings, floor edges, balconies, roof edges (1.1 m)",
                {"topLow": 1.1, "topHigh": 1.1, "fallThreshold": 0.0, "handrailMin": 0.9, "handrailMax": 1.0,
                 "gap": 0.1, "gapBelow": 0.1, "postSpacing": 1.5}, UK_SOURCE),
    "uk-900": ("UK Approved Document K: stair flights, and floors inside a house (0.9 m)",
               {"topLow": 0.9, "topHigh": 0.9, "fallThreshold": 0.0, "handrailMin": 0.9, "handrailMax": 1.0,
                "gap": 0.1, "gapBelow": 0.1, "postSpacing": 1.5}, UK_SOURCE),
    "fall": ("Your own rule by height of fall (1.0 m, 1.1 m from 12 m of fall)",
             {"topLow": 1.0, "topHigh": 1.1, "fallThreshold": 12.0, "handrailMin": 0.9, "handrailMax": 1.0,
              "gap": 0.12, "gapBelow": 0.12, "postSpacing": 1.5},
             "Not from a code: example numbers for a rule of your own. Enter the ones of the code that applies."),
    "custom": ("Custom", None, "Your own limits."),
}

# the fields of the window: key, label, kind ("L" a length in the window's unit, "N" a plain number), default
LIMIT_FIELDS = [
    ("topLow", "Top rail height at least", "L"),
    ("topHigh", "... at least, from the fall height below", "L"),
    ("fallThreshold", "Fall height from which the higher minimum applies", "L"),
    ("fall", "Height of fall at these railings", "L"),
    ("handrailMin", "Handrail height from", "L"),
    ("handrailMax", "Handrail height to", "L"),
    ("gap", "Clear gap between balusters at most", "L"),
    ("gapBelow", "Gap below the bottom rail at most", "L"),
    ("postSpacing", "Distance between posts at most", "L"),
]
SOLVER_FIELDS = [
    ("balusterWidth", "Baluster width when it cannot be read (0: not known)", "L"),
    ("weightBaluster", "Weight of one baluster", "N"),
    ("weightPost", "Weight of one inner post", "N"),
    ("weightChange", "Weight of a change by one (pattern or division)", "N"),
]
FIELD_KINDS = {key: kind for key, _label, kind in LIMIT_FIELDS + SOLVER_FIELDS}
DEFAULTS = {**PRESETS["uk-1100"][1], "fall": 0.0, "balusterWidth": 0.0, "weightBaluster": 1.0, "weightPost": 3.0,
            "weightChange": 2.0}
# The size of the balusters of Archicad's library (Railing Post), 0.04 x 0.04 m by default (#2823). A, which every library
# part has, is not it. Which of the two lies along the railing is not known, so the smaller one is used: the gap can only
# be measured too wide.
DEFAULT_WIDTH_PARAMETERS = "ac_postWidth, ac_postThickness"
BASE_NOTE = ("Heights are measured from the railing's own base, not from the floor. If the base is not on the finished "
             "floor or the pitch line (a kerb, a railing fixed to the slab edge), check them by hand.")


def settings_folder() -> Path:
    """ Documents/Tapir, where Tapir keeps its own config.json as well. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


SETTINGS_FILE = settings_folder() / "RailingAutoFix.json"


def segment_text(index: int | None) -> str:
    """ Segments are shown counting from 1, as Archicad's settings dialog does; a row of the whole railing has none. """
    return "" if index is None else str(index + 1)


def parse_number(text) -> float | None:
    try:
        value = float(str(text).strip().replace(",", "."))
    except ValueError:
        return None
    return value if math.isfinite(value) else None


# ---- the railing's numbers -----------------------------------------------------------------------------------------

def divisions(length: float, distribution: dict) -> tuple[int, float]:
    """ How many repetitions Archicad makes of a distribution over a length, and the length of one: Divisions gives
    patternAmount equal ones, BestDivisionByLength the fewest equal ones no longer than its length, PatternLength
    repetitions of its length (the last one cut). """
    kind = distribution.get("type")
    if kind == "Divisions":
        count = max(1, int(distribution.get("patternAmount") or 1))
        return count, length / count
    step = float(distribution.get("length") or 0.0)
    if step <= EPSILON or length <= EPSILON:
        return 1, max(length, 0.0)
    count = max(1, math.ceil(length / step - EPSILON))
    return count, (min(step, length) if kind == "PatternLength" else length / count)


def distribution_for(count: int, length: float, distribution: dict) -> dict:
    """ The change to a distribution that makes it give count repetitions over length, keeping its type. """
    if distribution.get("type") == "Divisions":
        return {"patternAmount": int(count)}
    return {"length": round(math.ceil(round(length / count / LENGTH_STEP, 4)) * LENGTH_STEP, 4)}


def kept_length(length: float) -> float:
    """ The length rounded down to LENGTH_STEP, so that a gap never gets wider than its limit. """
    return round(math.floor(round(length / LENGTH_STEP, 4)) * LENGTH_STEP, 4)


def changed_limits(shown: dict, preset: dict, unit: str) -> bool:
    """ Whether the limits shown (texts, in the window's unit) are no longer the ones of the preset (in metres). """
    _name, factor, decimals = UNITS[unit]
    return any(value is None or abs(value - round(preset[key] / factor, decimals)) > EPSILON
               for key, value in ((key, parse_number(shown.get(key))) for key in preset))


def plan_length(points: list[dict], arcs: list[dict], index: int) -> float:
    a, b = points[index], points[index + 1]
    chord = math.hypot(b["x"] - a["x"], b["y"] - a["y"])
    for arc in arcs or []:
        if {arc.get("begIndex"), arc.get("endIndex")} == {index, index + 1}:
            angle = abs(float(arc.get("arcAngle") or 0.0))
            if angle > EPSILON:
                return chord * (angle / 2) / math.sin(angle / 2)
    return chord


def corner_slack(points: list[dict], arcs: list[dict], segments: list[dict], index: int, closed: bool) -> float | None:
    """ How much longer or shorter than its reference line a segment can be, because it is offset sideways from it and meets
    its neighbours at their offset lines; None when that cannot be told. The sign is not known, so it is a range. """
    def offset(i):  # Archicad applies the offset only to a segment whose reference line is at its left or right
        return 0.0 if segments[i].get("referenceLineLocation") == "Center" else float(segments[i].get("lateralOffset") or 0.0)

    def angle(i):
        return math.atan2(points[i + 1]["y"] - points[i]["y"], points[i + 1]["x"] - points[i]["x"])

    curved = {min(arc.get("begIndex", -1), arc.get("endIndex", -1)): abs(float(arc.get("arcAngle") or 0.0)) for arc in arcs or []}
    count, own = len(segments), offset(index)
    slack = abs(own) * curved.get(index, 0.0)
    for other in (index - 1, index + 1):
        if not 0 <= other < count:
            if not closed:
                continue
            other %= count
        if abs(own) < EPSILON and abs(offset(other)) < EPSILON:
            continue
        if curved.get(index) or curved.get(other):
            return None
        turn = abs(math.remainder(angle(other) - angle(index), 2 * math.pi))
        same = abs(own - offset(other)) < 1e-6 and (segments[index].get("referenceLineLocation")
                                                    == segments[other].get("referenceLineLocation"))
        if same and turn < math.pi - 0.01:
            slack += abs(own) * math.tan(turn / 2)
        elif abs(math.sin(turn)) > 0.01:
            slack += (abs(offset(other)) + abs(own * math.cos(turn))) / abs(math.sin(turn))
        else:
            return None
    return slack


def lengths(segment: dict) -> tuple[float, float]:
    """ The shortest and the longest a segment can be: its plan length give or take the corners, narrowed by the number of
    patterns Archicad placed in it. """
    slack = segment["slack"] or 0.0
    low, high = max(0.0, segment["length"] - slack), segment["length"] + slack
    distribution, placed = segment["entry"]["distribution"], len(segment["balusterCounts"] or [])
    step = float(distribution.get("length") or 0.0)
    if slack and placed and step > EPSILON and distribution.get("type") != "Divisions":
        least, most = max(low, (placed - 1) * step), min(high, placed * step)
        if least <= most:
            return least, most
    return low, high


def measure(segment: dict, pattern: dict | None = None, baluster_distribution: dict | None = None) -> dict:
    """ What the segment's settings give: its patterns, the span between posts, the baluster spacing and gap, the
    heights, for the longest the segment can be. A changed pattern or baluster distribution can be given to predict the
    result of a change. """
    entry = segment["entry"]
    pattern = pattern or entry["distribution"]
    baluster_distribution = baluster_distribution or entry["balusterSet"]["distribution"]
    shortest, length = lengths(segment)
    patterns, pattern_length = divisions(length, pattern)
    # A fixed pattern length is cut off at the end of the segment, not squeezed: its balusters stay as far apart.
    step = float(pattern.get("length") or 0.0) if pattern.get("type") == "PatternLength" else 0.0
    fixed = step > EPSILON
    set_length = step if fixed else pattern_length
    frame = entry["balusterSet"].get("frame") or {}
    begin, end = float(frame.get("beginOffset") or 0.0), float(frame.get("endOffset") or 0.0)
    has_posts = int(entry.get("innerPostCount") or 0) > 0
    has_balusters = int(entry.get("balusterSetCount") or 0) > 0
    span = pattern_length if has_posts else length
    # a width that is not known counts as none, so the gap is measured too wide, never too narrow
    result = {"patterns": patterns, "patternLength": pattern_length, "span": span, "hasPosts": has_posts,
              "hasBalusters": has_balusters, "begin": begin, "end": end, "balusterSpan": None, "divisions": None,
              "divisionsLeast": None, "spacing": None, "gap": None}
    if has_balusters:
        baluster_span = set_length - begin - end
        result["balusterSpan"] = baluster_span
        if baluster_span > EPSILON:
            count, spacing = divisions(baluster_span, baluster_distribution)
            least = count if fixed else divisions(max(EPSILON * 2, shortest / patterns - begin - end), baluster_distribution)[0]
            if least != count:  # just short of one more division the balusters are a whole length apart
                spacing = min(baluster_span, float(baluster_distribution.get("length") or 0.0))
            result.update(divisions=count, divisionsLeast=least, spacing=spacing, gap=spacing - (segment["width"] or 0.0))
    return result


def required_top(limits: dict) -> float:
    high = limits["fallThreshold"] > 0 and limits["fall"] >= limits["fallThreshold"] - EPSILON
    return max(limits["topLow"], limits["topHigh"]) if high else limits["topLow"]


def passes(key: str, value: float, limits: dict) -> bool:
    """ Whether a value of the check key meets its limit. """
    if key == "top":
        return value >= required_top(limits) - TOLERANCE
    if key == "handrail":
        return limits["handrailMin"] - TOLERANCE <= value <= limits["handrailMax"] + TOLERANCE
    if key == "rail":
        return value <= limits["gapBelow"] + TOLERANCE
    if key in ("gap", "rest"):
        return value <= limits["gap"] + TOLERANCE
    if key == "span":
        return value <= limits["postSpacing"] + TOLERANCE
    return False


def last_cut(segment: dict) -> tuple[float, float] | None:
    """ The least and the most that is left at the end of a segment for the last pattern of a fixed length, or None when
    that pattern is whole. """
    distribution, counts = segment["entry"]["distribution"], segment["balusterCounts"]
    step = float(distribution.get("length") or 0.0)
    if distribution.get("type") != "PatternLength" or step <= EPSILON or not counts:
        return None
    low, high = (value - (len(counts) - 1) * step for value in lengths(segment))
    return None if low >= step - TOLERANCE else (max(low, 0.0), min(high, step))


def whole_sets(segment: dict) -> list[int]:
    """ The balusters Archicad placed in each set, without the set of a last pattern that is cut off. """
    counts = segment["balusterCounts"] or []
    return counts[:-1] if last_cut(segment) else counts


def pattern_doubt(segment: dict) -> str | None:
    """ Why the numbers of measure() do not hold for a segment, or None. They describe patterns of at most one inner post
    and one baluster set that end at the segment's ends, with the balusters the settings give. A last pattern that is cut
    off is judged apart (judge_rest). """
    entry = segment["entry"]
    if segment["patternContinues"]:
        return "Its pattern continues over a corner into the next segment."
    posts, sets = int(entry.get("innerPostCount") or 0), int(entry.get("balusterSetCount") or 0)
    if posts > 1:
        return f"Its pattern has {posts} inner posts."
    if sets > 1:
        return f"Its pattern has {sets} baluster sets."
    if segment["slack"] is None:
        return "Its length between its corners cannot be told, as it is offset sideways from its reference line."
    numbers, counts = measure(segment), segment["balusterCounts"]
    if sets and counts is None:
        return "Its placed balusters could not be read."
    if sets and len(counts) != numbers["patterns"]:
        return f"Archicad placed {len(counts)} baluster sets, its settings give {numbers['patterns']}."
    if posts and segment["innerPosts"] < numbers["patterns"] - 1:
        return f"Archicad placed {segment['innerPosts']} inner posts, its settings give {numbers['patterns']} patterns."
    if not sets or numbers["divisions"] is None:
        return None
    if last_cut(segment) and entry["distribution"].get("alignment", "StartWithPattern") != "StartWithPattern":
        return "Its pattern has a fixed length and does not start with a whole pattern, so it is cut off elsewhere than at the end."
    whole, divided = whole_sets(segment), numbers["divisions"]
    if not any(counts):
        return "Archicad placed no balusters."
    # one more or fewer than the divisions: a baluster at both ends of the set, or at none
    if whole and min(whole) < max(1, numbers["divisionsLeast"] - 1):
        return f"Archicad placed {min(whole)} balusters in a set, its settings give {divided} divisions."
    over = segment.get("balustersOver")
    if whole and over is not None and not numbers["divisionsLeast"] <= max(whole) - over <= divided:
        return f"Archicad placed {max(whole)} balusters in a set, {divided + over} were expected after the change."
    return None


def balusters_over(segment: dict) -> int | None:
    """ How many balusters Archicad placed in a whole set above its number of divisions. """
    divided, whole = measure(segment)["divisions"], whole_sets(segment)
    return max(whole) - divided if divided is not None and whole else None


def judge_rest(segment: dict, limits: dict) -> tuple[float | None, bool | None, str]:
    """ The last pattern when the segment's end cuts it off: what is left there, whether it is closed (True, False, None: not
    known), and why. Without a baluster the whole length left is an opening. """
    cut = last_cut(segment)
    if cut is None:
        return None, True, ""
    (least, most), placed = cut, segment["balusterCounts"][-1]
    numbers, over = measure(segment), balusters_over(segment)
    if placed:
        # Archicad 30 places no baluster at the ends of a set between inner posts: then one more spacing follows the last one
        after_last = 1 if over == -1 or (over is None and numbers["hasPosts"]) else 0
        reach = numbers["begin"] + (placed + after_last) * (numbers["spacing"] or 0.0)
        if (over or 0) <= 1 and least <= reach + TOLERANCE:
            return None, True, ""
        return None, None, f"The last pattern is cut off and has {placed} balusters, fewer than its length asks for: not checked."
    if abs(segment["slope"]) < 0.1:
        if passes("rest", most, limits):
            return most, True, ""
        if not passes("rest", least, limits):
            return least, False, "The last pattern is cut off and has no baluster: the opening is at least this wide."
    return most, None, "The last pattern is cut off and has no baluster. It may be up to this wide: not checked."


def pattern_lock(segment: dict) -> str | None:
    """ Why the solver must leave the pattern of a segment alone, or None. """
    doubt = pattern_doubt(segment)
    if doubt or not measure(segment)["hasBalusters"]:
        return doubt
    if segment["width"] is None:
        return "The width of its balusters is not known: enter it in the window."
    if (balusters_over(segment) or 0) > 1:
        return "Its baluster set repeats several balusters at spacings that cannot be read."
    return None


def shown(rails: list[dict] | None) -> list[dict]:
    return [r for r in rails or [] if r["visible"]]


def check_segment(segment: dict, limits: dict, options: dict) -> list[dict]:
    """ One finding per check of the segment: item, now, limit (text), ok (True, False, or None: not checked). """
    findings = []

    def add(key: str, item: str, now: float | None, limit: str, ok: bool | None, note: str = "") -> None:
        findings.append({"key": key, "item": item, "now": now, "limit": limit, "ok": ok, "note": note})

    if not segment["visible"]:
        add("segment", "Segment", None, "", None, "The segment is hidden: not checked.")
        return findings
    offset = segment["verticalOffset"]
    top = segment["height"] + offset
    ok, note = passes("top", top, limits), ""
    if ok and segment["toprails"] is None:
        ok, note = None, "It could not be read whether the segment has a top rail: not checked."
    elif ok and not shown(segment["toprails"]):
        ok, note = None, "The segment shows no top rail: not checked."
    elif ok and segment["base"] < -TOLERANCE:
        ok, note = None, "The railing's base is below its story's level, so its height above the floor is not checked."
    add("top", "Top rail height", top, f">= {required_top(limits)}", ok, note)

    if options["handrail"]:
        limit = f"{limits['handrailMin']} to {limits['handrailMax']}"
        handrails = shown(segment["handrails"])
        if segment["handrails"] is None:
            add("handrail", "Handrail height", None, limit, None, "The handrails could not be read: not checked.")
        elif not handrails:
            add("handrail", "Handrail height", None, limit, None, "The segment shows no handrail: not checked.")
        else:
            value = max(r["height"] for r in handrails) + offset
            add("handrail", "Handrail height", value, limit, passes("handrail", value, limits))

    if options["bottomRail"]:
        item, limit = "Gap below the bottom rail", f"<= {limits['gapBelow']}"
        rails = shown(segment["rails"])
        fixed = [r["height"] + offset for r in rails if not r["relative"]]
        if segment["rails"] is None:
            add("rail", item, None, limit, None, "The rails could not be read: not checked.")
        elif not rails:
            add("rail", item, None, limit, None, "The segment shows no rail: the gap at the bottom is not checked.")
        elif fixed and passes("rail", min(fixed), limits):
            add("rail", item, min(fixed), limit, True)
        elif len(fixed) < len(rails):
            add("rail", item, None, limit, None, "The height of a rail is relative: not checked.")
        else:
            add("rail", item, min(fixed), limit, False)

    numbers, doubt = measure(segment), pattern_doubt(segment)
    item, limit = "Clear gap between balusters", f"<= {limits['gap']}"
    if not numbers["hasBalusters"]:
        panel = segment["entry"].get("panel") or {}
        has_panel = int(segment["entry"].get("panelCount") or 0) > 0 and panel.get("visible", True)
        add("gap", item, None, limit, None, "The pattern has panels, no balusters: not checked." if has_panel else
            "The pattern has no baluster set or panel: the infill is not checked.")
    elif doubt:
        add("gap", item, None, limit, None, doubt + " Not checked.")
    elif numbers["gap"] is None:
        add("gap", item, None, limit, False, "The pattern is shorter than its baluster set's offsets.")
    elif passes("gap", numbers["gap"], limits):
        add("gap", item, numbers["gap"], limit, True)
    elif pattern_lock(segment):
        add("gap", item, None, limit, None, pattern_lock(segment) + " Not checked.")
    else:
        add("gap", item, numbers["gap"], limit, False)
    if numbers["hasBalusters"] and not doubt:
        left, ok, note = judge_rest(segment, limits)
        add("rest", "Opening in the last, cut off pattern", left, limit, ok, note)
    if numbers["hasBalusters"]:
        widest_end = max(numbers["begin"], numbers["end"])
        if widest_end > limits["gap"] + TOLERANCE:
            add("ends", "Baluster set end offset", widest_end, limit, False,
                "The space at the ends of the baluster set comes from its begin and end offsets, which the script does "
                "not change: set them in the pattern's baluster set.")
        frame = segment["entry"]["balusterSet"].get("frame") or {}
        if max(abs(float(frame.get(k) or 0.0)) for k in ("topOffset", "bottomOffset")) > limits["gap"] + TOLERANCE:
            add("frame", "Opening above or below the balusters", None, limit, None,
                "The baluster set has a top or bottom offset wider than the gap: the opening there is not checked.")

    # Inner posts are at most one pattern apart, however many a pattern has.
    ok, note = passes("span", numbers["span"], limits), ""
    several = not segment["patternContinues"] and int(segment["entry"].get("innerPostCount") or 0) > 1
    if doubt and not (ok and several):
        ok, note = None, doubt + " Not checked."
    add("span", "Distance between posts", None if ok is None else numbers["span"], f"<= {limits['postSpacing']}", ok, note)
    return findings


# ---- the solver ----------------------------------------------------------------------------------------------------

def counts_problem(segment: dict, limits: dict, weights: dict, pattern: dict | None = None) -> dict:
    """ The integer programme of one segment: the candidate pattern counts n with the least baluster divisions k each
    needs, and the cost terms. The pattern count stays as it is without inner posts (more patterns add no post), and when
    the last pattern is cut off but the posts are close enough (that rest is no pattern to save). """
    entry = segment["entry"]
    numbers = measure(segment)
    length = lengths(segment)[1]
    now_patterns = numbers["patterns"]
    has_posts, has_balusters = numbers["hasPosts"], numbers["hasBalusters"]
    posts_per_pattern = int(entry.get("innerPostCount") or 0)
    step = limits["gap"] + segment["width"]
    if has_posts and not (last_cut(segment) and passes("span", numbers["span"], limits)):
        least = max(1, math.ceil(length / limits["postSpacing"] - EPSILON))
        counts = range(least, max(least, now_patterns) + EXTRA_COUNTS + 1)
    else:
        counts = [now_patterns]
    candidates = []
    for count in counts:
        # the pattern keeps its settings at the count it has now, unless its length (a PatternLength longer than the
        # post distance) breaks the limit; any other count is written as count equal patterns
        pattern_length = numbers["patternLength"] if count == now_patterns else length / count
        write_pattern = count != now_patterns
        if has_posts and pattern_length > limits["postSpacing"] + TOLERANCE:
            pattern_length, write_pattern = length / count, True
        baluster_span = (numbers["balusterSpan"] if has_balusters and not write_pattern
                         else pattern_length - numbers["begin"] - numbers["end"])
        if has_balusters:
            if baluster_span <= EPSILON:
                continue
            least_k = max(1, math.ceil(baluster_span / step - EPSILON))
            now_k = divisions(baluster_span, entry["balusterSet"]["distribution"])[0]
        else:
            least_k = now_k = 0
        candidates.append({"patterns": count, "leastK": least_k, "nowK": now_k, "balusterSpan": baluster_span,
                           "patternLength": pattern_length, "writePattern": write_pattern})
    most_k = max([c["leastK"] for c in candidates] + [c["nowK"] for c in candidates] + [0]) + EXTRA_COUNTS
    return {"candidates": candidates, "mostK": most_k if has_balusters else 0, "nowPatterns": now_patterns,
            "hasBalusters": has_balusters, "postsPerPattern": posts_per_pattern if has_posts else 0,
            "weights": weights}


def counts_cost(problem: dict, candidate: dict, k: int) -> float:
    w = problem["weights"]
    n = candidate["patterns"]
    balusters = n * (k + 1) if problem["hasBalusters"] else 0
    return (w["weightBaluster"] * balusters + w["weightPost"] * n * problem["postsPerPattern"]
            + w["weightChange"] * (abs(n - problem["nowPatterns"]) + abs(k - candidate["nowK"])))


def solve_by_trying(problem: dict) -> tuple[dict, int, float] | None:
    """ The best counts found by trying every pattern count and every baluster division count. """
    best = None
    for candidate in problem["candidates"]:
        for k in range(candidate["leastK"], problem["mostK"] + 1):
            cost = counts_cost(problem, candidate, k)
            if best is None or cost < best[2] - EPSILON:
                best = (candidate, k, cost)
    return best


def solve_by_milp(problem: dict) -> tuple[dict, int, float] | None:
    """ The same choice as a mixed integer linear programme (scipy.optimize.milp). Per candidate pattern count j:
    y_j (0 or 1, the chosen one), k_j (its baluster divisions, 0 unless chosen) and d_j >= |k_j - k_now,j y_j|. """
    import numpy as np
    from scipy.optimize import Bounds, LinearConstraint, milp

    candidates = problem["candidates"]
    if not candidates:
        return None
    w = problem["weights"]
    count = len(candidates)
    most_k = problem["mostK"]
    c = np.zeros(3 * count)
    rows, lower, upper = [], [], []
    for j, candidate in enumerate(candidates):
        y, k, d = 3 * j, 3 * j + 1, 3 * j + 2
        n = candidate["patterns"]
        balusters = 1 if problem["hasBalusters"] else 0
        c[y] = (w["weightBaluster"] * n * balusters + w["weightPost"] * n * problem["postsPerPattern"]
                + w["weightChange"] * abs(n - problem["nowPatterns"]))
        c[k] = w["weightBaluster"] * n * balusters
        c[d] = w["weightChange"]
        for coefficients, low, high in (({k: 1, y: -candidate["leastK"]}, 0, np.inf),
                                        ({k: 1, y: -most_k}, -np.inf, 0),
                                        ({d: 1, k: -1, y: candidate["nowK"]}, 0, np.inf),
                                        ({d: 1, k: 1, y: -candidate["nowK"]}, 0, np.inf)):
            row = np.zeros(3 * count)
            for index, value in coefficients.items():
                row[index] = value
            rows.append(row)
            lower.append(low)
            upper.append(high)
    choose_one = np.zeros(3 * count)
    choose_one[0::3] = 1
    rows.append(choose_one)
    lower.append(1)
    upper.append(1)
    integrality = np.tile([1, 1, 0], count)
    bounds = Bounds(np.tile([0, 0, 0], count), np.tile([1, most_k, np.inf], count))
    result = milp(c, constraints=LinearConstraint(np.array(rows), lower, upper), integrality=integrality,
                  bounds=bounds)
    if not result.success or result.x is None:
        return None
    chosen = int(np.argmax(result.x[0::3]))
    k = int(round(result.x[3 * chosen + 1]))
    return candidates[chosen], k, counts_cost(problem, candidates[chosen], k)


def apply_choice(segment: dict, problem: dict, candidate: dict, k: int, limits: dict) -> tuple[dict, list, dict]:
    """ What a chosen pattern count and baluster division count write: the change for ModifyRailings'
    segments[].pattern, the rows of the preview and the numbers the written settings give. A length type keeps its
    type and gets the length that gives the count; a PatternLength spacing that still breaks the gap is rewritten. """
    entry = segment["entry"]
    numbers = measure(segment)
    change, rows = {}, []
    pattern = dict(entry["distribution"])
    balusters = dict(entry["balusterSet"]["distribution"])
    if candidate["writePattern"]:
        written = distribution_for(candidate["patterns"], lengths(segment)[1], entry["distribution"])
        change["distribution"] = written
        pattern.update(written)
        if candidate["patterns"] != numbers["patterns"]:
            rows.append(("Patterns (inner post spacing)", numbers["patterns"], candidate["patterns"]))
        else:
            rows.append(("Pattern length", numbers["patternLength"], candidate["patternLength"]))
    if problem["hasBalusters"]:
        predicted = measure(segment, pattern, balusters)
        if k != candidate["nowK"] or predicted["gap"] is None or predicted["gap"] > limits["gap"] + TOLERANCE:
            written = distribution_for(k, candidate["balusterSpan"], entry["balusterSet"]["distribution"])
            change["balusterSet"] = {"distribution": written}
            balusters.update(written)
            rows.append(("Baluster divisions per pattern", numbers["divisions"], k))
    return change, rows, measure(segment, pattern, balusters)


def nearest_height(value: float, low: float | None, high: float | None) -> float:
    """ The allowed value nearest to value, rounded to whole millimetres towards the inside of the range. """
    if low is not None and value < low - TOLERANCE:
        return math.ceil(low / HEIGHT_STEP - EPSILON) * HEIGHT_STEP
    if high is not None and value > high + TOLERANCE:
        return math.floor(high / HEIGHT_STEP + EPSILON) * HEIGHT_STEP
    return value


def solve_segment(segment: dict, limits: dict, weights: dict, options: dict, uniform: bool) -> dict:
    """ The changes that make one segment meet every limit: an update for ModifyRailings' segments[], the rows of
    the preview (setting, before, after), the predicted numbers and what cannot be solved, with the reason. """
    findings = {f["key"]: f for f in check_segment(segment, limits, options)}
    update, changes, unsolved = {}, [], []
    offset = segment["verticalOffset"]

    top = findings["top"]
    if top["ok"] is False:
        height = nearest_height(top["now"], required_top(limits), None) - offset
        if height <= 0:
            unsolved.append("The top rail cannot be set by the segment height: its vertical offset is above the "
                            "height asked for.")
        else:
            update["height"] = round(height, 4)
            changes.append(("Segment height", segment["height"], height))
    handrail = findings.get("handrail")
    if handrail and handrail["ok"] is False:
        placed = max(shown(segment["handrails"]), key=lambda r: r["height"])
        height = nearest_height(handrail["now"], limits["handrailMin"], limits["handrailMax"]) - offset
        if height <= 0:
            unsolved.append("The handrail cannot be set to the range: the segment's vertical offset is above it.")
        else:
            update["handrails"] = [{"index": placed["index"], "height": round(height, 4)}]
            changes.append(("Handrail height", placed["height"], height))
    rail = findings.get("rail")
    if rail and rail["ok"] is False:
        placed = min(shown(segment["rails"]), key=lambda r: r["height"])
        height = nearest_height(rail["now"], None, limits["gapBelow"]) - offset
        if len(shown(segment["rails"])) == 1:
            unsolved.append("The segment's only rail may be a middle rail, so it is not moved: lower it in Archicad if it is "
                            "the bottom rail, or add a bottom rail.")
        elif height <= 0:
            unsolved.append("The bottom rail cannot be lowered enough: the segment's vertical offset is higher "
                            "than the gap allowed.")
        else:
            update["rails"] = [{"index": placed["index"], "height": round(height, 4)}]
            changes.append(("Bottom rail height", placed["height"], height))
    if "ends" in findings:
        unsolved.append(findings["ends"]["note"])

    if findings.get("rest", {}).get("ok") is False and findings["gap"]["ok"] and findings["span"]["ok"]:
        unsolved.append("The last pattern is cut off and left without a baluster: divide the segment equally into patterns in "
                        "Archicad, or change the pattern's length.")

    numbers = measure(segment)
    pattern_failed = findings["span"]["ok"] is False or findings["gap"]["ok"] is False
    after = numbers
    if pattern_failed and findings["span"]["ok"] is False and not numbers["hasPosts"]:
        unsolved.append("The pattern has no inner posts, so the distance between the posts is the whole segment: "
                        "add inner posts to the pattern in Archicad.")
    lock = pattern_lock(segment)
    if pattern_failed and lock:
        unsolved.append("The pattern is not changed. " + lock)
    elif pattern_failed and not uniform:
        problem = counts_problem(segment, limits, weights)
        best = solve_by_milp(problem)
        if best is None:
            unsolved.append("The segment is too short for its pattern: no pattern count leaves room for the "
                            "baluster set's begin and end offsets.")
        else:
            candidate, k, _cost = best
            pattern_change, rows, after = apply_choice(segment, problem, candidate, k, limits)
            changes += rows
            if pattern_change:
                update["pattern"] = pattern_change
    elif pattern_failed:
        # Archicad 29 and older: segment 0's pattern is every segment's; the railing's solver sets it (uniform_pattern)
        after = None
    return {"update": update, "changes": changes, "unsolved": unsolved, "after": after}


def same_patterns(segments: list[dict]) -> bool:
    """ Whether every segment has the same pattern settings. Archicad 30 too lets the segments of a railing follow
    segment 0 until one gets a pattern of its own, and refuses a change to another segment then; Tapir does not tell
    which it is. Equal ones are therefore changed through segment 0, and the read-back says when one did not follow. """
    def settings(segment: dict) -> tuple:
        entry = segment.get("entry") or {}
        return entry.get("distribution"), (entry.get("balusterSet") or {}).get("distribution")
    return all(settings(s) == settings(segments[0]) for s in segments[1:])


def uniform_pattern(segments: list[dict], limits: dict) -> tuple[dict, list[str]]:
    """ For Archicad 29 and older, where every segment follows the pattern of segment 0: the best division by the post
    distance and by the baluster spacing, which gives each segment the fewest patterns and balusters that meet the
    limits, whatever its length. Only the distributions that some segment needs are changed, and none when the pattern of
    one segment must be left alone. """
    if any(pattern_lock(s) for s in segments):
        return {}, []
    first = segments[0]["entry"]
    change, rows = {}, []
    if any(measure(s)["hasPosts"] and measure(s)["span"] > limits["postSpacing"] + TOLERANCE for s in segments):
        change["distribution"] = {"type": "BestDivisionByLength", "length": kept_length(limits["postSpacing"])}
        rows.append(f"pattern: best division by {change['distribution']['length']:.4f} m")
    if any(measure(s)["gap"] is not None and measure(s)["gap"] > limits["gap"] + TOLERANCE for s in segments):
        width = min(s["width"] for s in segments if measure(s)["hasBalusters"])
        length = kept_length(limits["gap"] + width)
        change["balusterSet"] = {"distribution": {"type": "BestDivisionByLength", "length": length}}
        rows.append(f"balusters: best division by {length:.4f} m")
    if not change:
        return {}, []
    predicted = {}
    for segment in segments:
        pattern = {**first["distribution"], **change.get("distribution", {})}
        balusters = {**first["balusterSet"]["distribution"], **change.get("balusterSet", {}).get("distribution", {})}
        predicted[segment["index"]] = measure(segment, pattern, balusters)
    return {"pattern": change, "predicted": predicted}, rows


# ---- reading the railings ------------------------------------------------------------------------------------------

def _results(command: str, parameters: dict, key: str, elements: list[dict], element_key: str = "elements") -> list:
    answers = []
    for chunk in batched(elements, 200):
        answers += run_tapir(command, {**parameters, element_key: chunk}).get(key, [])
    return answers


def _width_from(parameters: list[dict], names: list[str]) -> float | None:
    """ The smallest of the named parameters. """
    names = {name.lower() for name in names}
    values = [parse_number(p.get("value")) for p in parameters or [] if str(p.get("name", "")).lower() in names]
    return min((v for v in values if v is not None and v > EPSILON), default=None)


def _error_of(answer: dict | None) -> str | None:
    if not isinstance(answer, dict):
        return "Archicad gave no answer for it."
    if "error" in answer:
        return str((answer["error"] or {}).get("message") or "Archicad gave an error for it.")
    return None


def read_railings(elements: list[dict], width_names: list[str], fallback_width: float) -> tuple[list[dict], list[dict]]:
    """ The railings with their segments: length, slope, heights, the placed rails and handrails, the pattern entry, the
    baluster width (and where it came from) and the balusters Archicad placed; and the railings that cannot be read, each
    with the reason. A segment that cannot be read is in the railing's unread list. """
    stories = get_story_names()
    details = get_details_of_elements(elements, ["elementId", "type", "id", "floorIndex", "details"])
    patterns = _results("GetRailingSegmentPatterns", {}, "railings", elements)
    railings, unread = [], []
    for element, detail, pattern in zip_longest(elements, details, patterns):
        guid = element["elementId"]["guid"]
        known = detail if isinstance(detail, dict) else {}
        railing = {"elementId": element["elementId"], "guid": guid, "label": (known.get("id") or "").strip() or guid[:8],
                   "story": stories.get(known.get("floorIndex"), ""), "segments": [], "unread": []}
        data = known.get("details") or {}
        reason = _error_of(detail) or _error_of(pattern) or (None if data.get("segments") else "It has no segments.")
        if reason:
            unread.append({**railing, "reason": reason})
            continue
        points, nodes = data.get("referenceLine") or [], data.get("nodes") or []
        closed = len(points) > 2 and math.dist((points[0]["x"], points[0]["y"]), (points[-1]["x"], points[-1]["y"])) < 1e-6
        entries = {s["segmentIndex"]: s for s in pattern.get("segments", [])}
        last = len(data["segments"]) - 1
        for index, segment in enumerate(data["segments"]):
            if index + 1 >= len(points) or index not in entries:
                railing["unread"].append(index)
                continue
            length = plan_length(points, data.get("referenceLineArcs") or [], index)
            rise = 0.0
            if index + 1 < len(nodes):
                rise = float(nodes[index + 1].get("elevation") or 0.0) - float(nodes[index].get("elevation") or 0.0)
            corners = [n for n in (index, index + 1) if closed or 0 < n <= last]
            instances = entries[index].get("instances") or {}
            railing["segments"].append({
                "index": index, "length": length,
                "slack": corner_slack(points, data.get("referenceLineArcs"), data["segments"], index, closed),
                "slope": math.degrees(math.atan2(rise, length)) if length else 0.0,
                "height": float(segment.get("height") or 0.0),
                "verticalOffset": float(segment.get("verticalOffset") or 0.0),
                "visible": segment.get("visible", True), "base": float(data.get("bottomOffset") or 0.0),
                "patternContinues": any(n < len(nodes) and nodes[n].get("unifyPatterns") for n in corners),
                "guid": (entries[index].get("segmentId") or {}).get("guid"), "entry": entries[index]["entry"],
                "sets": [item["elementId"]["guid"] for item in instances.get("balusterSets") or []],
                "innerPosts": len(instances.get("innerPosts") or []),
                "toprails": None, "handrails": None, "rails": None, "balusterCounts": None,
                "width": fallback_width or None, "widthSource": "setting" if fallback_width else "not known"})
        if railing["segments"]:
            railings.append(railing)
        else:
            unread.append({**railing, "unread": [], "reason": "Its segments could not be read."})
    _read_placed(railings, width_names)
    return railings, unread


def _read_placed(railings: list[dict], width_names: list[str]) -> None:
    """ The rails, handrails, top rails and balusters Archicad placed in each segment, and the baluster width from one
    placed baluster of each set. What cannot be read stays None. """
    if not railings:
        return
    try:
        answers = _results("GetSubelementsOfHierarchicalElements", {}, "subelements",
                           [{"elementId": r["elementId"]} for r in railings])
    except ArchicadError as e:
        print(f"The rails and balusters could not be listed: {e}")
        return
    kinds = {"railingToprails": "toprails", "railingHandrails": "handrails", "railingRails": "rails",
             "railingBalusters": None}
    placed = [(railing, kinds[key], item) for railing, answer in zip(railings, answers) if _error_of(answer) is None
              for key in kinds for item in answer.get(key) or []]
    details = get_details_of_elements([{"elementId": item["elementId"]} for _r, _k, item in placed],
                                      ["details"]) if placed else []
    for railing, answer in zip(railings, answers):
        if _error_of(answer) is None:
            for segment in railing["segments"]:
                segment.update(toprails=[], handrails=[], rails=[], balusterCounts=[0] * len(segment["sets"]))
    first_of_set = []
    lost = []
    for (railing, kind, item), detail in zip_longest(placed, details):
        data = (detail or {}).get("details") or {}
        owner = (data.get("ownerElementId") or {}).get("guid")
        if kind is None:
            segment = next((s for s in railing["segments"] if owner in s["sets"]), None)
            if segment is None:
                continue  # its set then has too few balusters, which pattern_doubt () names
            number = segment["sets"].index(owner)
            segment["balusterCounts"][number] += 1
            if segment["balusterCounts"][number] == 1:
                first_of_set.append((segment, item))
            continue
        segment = next((s for s in railing["segments"] if owner and owner == s["guid"]), None)
        if segment is None or (kind != "toprails" and data.get("height") is None):
            lost.append((railing, kind))
            continue
        segment[kind].append({"index": len(segment[kind]), "visible": bool(data.get("visible", True)),
                              "relative": bool(data.get("relative")), "height": float(data.get("height") or 0.0)})
    for railing, kind in lost:
        for segment in railing["segments"]:
            segment[kind] = None
    if not width_names or not first_of_set:
        return
    try:
        answers = _results("GetGDLParametersOfElements", {"parameterNames": width_names, "includePossibleValues": False},
                           "gdlParametersOfElements", [{"elementId": b["elementId"]} for _s, b in first_of_set])
    except ArchicadError as e:
        print(f"The sizes of the balusters could not be read: {e}")
        return
    widths = {}
    for (segment, _b), answer in zip_longest(first_of_set, answers):
        widths.setdefault(id(segment), (segment, []))[1].append(_width_from((answer or {}).get("parameters"), width_names))
    for segment, values in widths.values():
        if None not in values:
            segment["width"], segment["widthSource"] = min(values), "placed baluster"


# ---- what the checks add up to -------------------------------------------------------------------------------------

def check_summary(total: int, failing: int, solvable: int, unchecked: int, unread: int, off: list[str]) -> tuple[str, str]:
    """ The status line after Check, and its kind. Only a railing with every check made and met counts as meeting the
    limits. unchecked are the railings that fail nothing but have something not checked. """
    meets = total - failing - unchecked - unread
    parts = [f"{meets} of {total} railing(s) meet every limit checked."]
    if failing:
        parts.append(f"{failing} fail, of which {solvable} can be changed (orange): check the preview, then press Apply.")
    if unchecked:
        parts.append(f"{unchecked} could not be checked completely (grey rows).")
    if unread:
        parts.append(f"{unread} could not be read (grey rows).")
    if off:
        parts.append(f"Turned off: {' and '.join(off)}.")
    return " ".join(parts), "ok" if meets == total else "warning"


def written_settings(segment: dict) -> dict:
    """ The settings of a segment ModifyRailings may have changed. """
    entry = segment["entry"]
    return {"height": segment["height"],
            "rail heights": segment["rails"] and [r["height"] for r in segment["rails"]],
            "handrail heights": segment["handrails"] and [r["height"] for r in segment["handrails"]],
            "pattern": {k: entry["distribution"].get(k) for k in ("type", "length", "patternAmount")},
            "baluster set": {k: entry["balusterSet"]["distribution"].get(k) for k in ("type", "length", "patternAmount")},
            "placed balusters": segment["balusterCounts"]}


def _same(a, b) -> bool:
    if isinstance(a, dict) and isinstance(b, dict):
        return a.keys() == b.keys() and all(_same(a[k], b[k]) for k in a)
    if isinstance(a, list) and isinstance(b, list):
        return len(a) == len(b) and all(_same(x, y) for x, y in zip(a, b))
    if isinstance(a, float) or isinstance(b, float):
        return a is not None and b is not None and abs(a - b) < 1e-6
    return a == b


def refusal_text(before: dict, after: dict | None, reason: str) -> str:
    """ What a refused railing really is now, from its settings before and after: ModifyRailings puts back what it finds
    not kept, but leaves the earlier segments changed when Archicad refuses a later one outright. """
    reason = f"Archicad's answer (it counts segments from 0): {reason}"
    old = {s["index"]: s for s in before["segments"]}
    new = {s["index"]: s for s in after["segments"]} if after else {}
    lost = old.keys() != new.keys() or after["unread"] != before["unread"] or any(
        written_settings(new[i])[name] is None and value is not None
        for i in old for name, value in written_settings(old[i]).items())
    if lost:
        return f"It could not be read back completely, so it may be changed: look at it, or press Undo in Archicad. {reason}"
    changed = []
    for index in sorted(old):
        was, now = written_settings(old[index]), written_settings(new[index])
        names = [name for name in was if not _same(was[name], now[name])]
        if names:
            changed.append(f"segment {segment_text(index)} ({', '.join(names)})")
    if changed:
        return (f"NOT put back: {'; '.join(changed)} did change. Undo in Archicad, up to and including Modify Railings, "
                f"takes the changes of all railings back. "
                f"{reason}")
    return f"Nothing changed: its settings read back as before. {reason}"


def read_back_result(before: dict, after: dict | None, refused: str | None, limits: dict,
                     options: dict) -> tuple[str, list[dict]]:
    """ What became of one railing after Apply: its state (fixed, refused, failing, unchecked) and its findings as (segment
    index, finding) rows. Fixed needs every check made and met, with the balusters Archicad placed. """
    if refused:
        text = refusal_text(before, after, refused)
        rows = [{"segment": None, "item": "Refused by Archicad", "ok": False, "note": text}]
    elif after is None:
        return "unchecked", [{"segment": None, "item": "Railing", "ok": None,
                              "note": "It could not be read back after the change: check it in Archicad."}]
    else:
        rows = []
    old = {s["index"]: s for s in before["segments"]}
    for index in (after or {}).get("unread", []):
        rows.append({"segment": index, "item": "Segment", "ok": None, "note": "It could not be read: not checked."})
    for segment in (after or {}).get("segments", []):
        if not refused and segment["index"] in old:
            # Placed as before the change: as many balusters above the number of divisions as then.
            segment = {**segment, "balustersOver": balusters_over(old[segment["index"]])}
        for finding in check_segment(segment, limits, options):
            if finding["ok"] is not True:
                rows.append({"segment": segment["index"], **finding, "note": finding["note"] or "Still fails (read back)."})
    if refused:
        return "refused", rows
    return ("failing" if any(r["ok"] is False for r in rows) else "unchecked" if rows else "fixed"), rows


# ---- the window ----------------------------------------------------------------------------------------------------

class RailingAutoFix:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Checks the railings against code limits (rail heights, the gap between balusters, the distance between "
            "posts) and solves the settings of the failing segments with the least change and material. Press "
            "Check for the list and the preview, then Apply. " + DISCLAIMER,
            min_width=1060, min_height=820)
        self.vars: dict[str, tk.StringVar] = {}
        self.unit = "mm"
        self.railings: list[dict] = []
        self.rows: list[dict] = []
        self.plans: dict[str, dict] = {}
        self.checked_snapshot = None
        self.applied = False
        self.archicad_version = None
        self._build_body()
        self.unread: list[dict] = []
        self.window.add_button("Clear highlight", self.clear_highlight)
        self.window.add_button("Select in Archicad", self.select_rows)
        self.window.add_button("Export...", self.export)
        self.window.add_button("Apply", self.apply)
        self.window.add_button("Check", self.check, primary=True)

    # ---- the window's parts ----

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(2, weight=1)

        top = ttk.LabelFrame(body, text="Railings", padding=(10, 6))
        top.grid(row=0, column=0, sticky="ew")
        top.columnconfigure(8, weight=1)
        self.scope = tk.StringVar(value="selection")
        for column, (value, text) in enumerate((("selection", "Selection"), ("story", "Current story"),
                                                ("project", "Whole project"))):
            ttk.Radiobutton(top, text=text, value=value, variable=self.scope).grid(row=0, column=column, sticky="w",
                                                                                   padx=(0 if column == 0 else 10, 0))
        ttk.Label(top, text="Units:").grid(row=0, column=4, sticky="e", padx=(24, 4))
        self.unit_var = tk.StringVar(value=UNITS["mm"][0])
        unit_box = ttk.Combobox(top, textvariable=self.unit_var, values=[u[0] for u in UNITS.values()],
                                state="readonly", width=12)
        unit_box.grid(row=0, column=5, sticky="w")
        unit_box.bind("<<ComboboxSelected>>", lambda _e: self.window.guarded(self._change_unit)())
        ttk.Label(top, text="Preset:").grid(row=0, column=6, sticky="e", padx=(24, 4))
        self.preset = tk.StringVar(value=PRESETS["uk-1100"][0])
        preset_box = ttk.Combobox(top, textvariable=self.preset, values=[p[0] for p in PRESETS.values()],
                                  state="readonly", width=70)
        preset_box.grid(row=0, column=7, columnspan=2, sticky="w")
        preset_box.bind("<<ComboboxSelected>>", lambda _e: self.window.guarded(self._apply_preset)())
        self.source = ttk.Label(top, style="Muted.TLabel", wraplength=1000, justify="left")
        self.source.grid(row=1, column=0, columnspan=9, sticky="w", pady=(4, 0))

        settings = ttk.Frame(body)
        settings.grid(row=1, column=0, sticky="ew", pady=(8, 0))
        settings.columnconfigure(0, weight=1)
        settings.columnconfigure(1, weight=1)
        limits = ttk.LabelFrame(settings, text="Limits", padding=(10, 6))
        limits.grid(row=0, column=0, sticky="nsew")
        self.unit_labels = []
        for row, (key, label, kind) in enumerate(LIMIT_FIELDS):
            self._field(limits, row, key, label, kind)
        self.check_handrail = tk.BooleanVar(value=True)
        self.check_bottom_rail = tk.BooleanVar(value=True)
        ttk.Checkbutton(limits, text="Check the handrails", variable=self.check_handrail).grid(
            row=len(LIMIT_FIELDS), column=0, sticky="w", pady=(4, 0))
        ttk.Checkbutton(limits, text="Check the gap below the bottom rail", variable=self.check_bottom_rail).grid(
            row=len(LIMIT_FIELDS), column=1, columnspan=2, sticky="w", pady=(4, 0))
        ttk.Label(limits, text=BASE_NOTE, wraplength=480, justify="left").grid(
            row=len(LIMIT_FIELDS) + 1, column=0, columnspan=3, sticky="w", pady=(4, 0))

        solver = ttk.LabelFrame(settings, text="Balusters and solver", padding=(10, 6))
        solver.grid(row=0, column=1, sticky="nsew", padx=(8, 0))
        for row, (key, label, kind) in enumerate(SOLVER_FIELDS):
            self._field(solver, row, key, label, kind)
        ttk.Label(solver, text="GDL parameters of the baluster width:").grid(row=len(SOLVER_FIELDS), column=0,
                                                                           sticky="w", pady=(2, 0))
        self.width_names = tk.StringVar(value=DEFAULT_WIDTH_PARAMETERS)
        ttk.Entry(solver, textvariable=self.width_names, width=32).grid(row=len(SOLVER_FIELDS), column=1,
                                                                       columnspan=2, sticky="w", pady=(2, 0))
        ttk.Label(solver, text="The smallest of these (comma separated) a baluster has is its width. The weights "
                               "trade material (balusters, posts) against changes to the current settings.",
                  style="Muted.TLabel", wraplength=440, justify="left").grid(
            row=len(SOLVER_FIELDS) + 1, column=0, columnspan=3, sticky="w", pady=(4, 0))

        results = ttk.Frame(body, padding=(0, 8, 0, 0))
        results.grid(row=2, column=0, sticky="nsew")
        results.columnconfigure(0, weight=1)
        results.rowconfigure(1, weight=1)
        self.summary = ttk.Label(results, text="Press Check to check the railings.")
        self.summary.grid(row=0, column=0, sticky="w", pady=(0, 4))
        self.tree = make_tree(results, [("railing", "Railing", 110, "w"), ("story", "Story", 80, "w"),
                                        ("segment", "Segment", 70, "w"), ("item", "Check or setting", 210, "w"),
                                        ("now", "Now", 70, "e"), ("limit", "Limit", 100, "e"),
                                        ("after", "After", 70, "e"), ("result", "Result", 330, "w")], height=14)
        self.tree.container.grid(row=1, column=0, sticky="nsew")
        self.tree.tag_configure("fail", foreground="#c62828")
        self.tree.tag_configure("fix", foreground="#a15c00")
        self.tree.tag_configure("fixed", foreground="#0060a0")
        self.tree.tag_configure("note", foreground="#777777")
        self.tree.bind("<Double-1>", lambda _e: self.window.guarded(self.select_rows)())

    def _field(self, parent, row: int, key: str, label: str, kind: str) -> None:
        ttk.Label(parent, text=label + ":").grid(row=row, column=0, sticky="w", pady=1)
        var = tk.StringVar()
        ttk.Entry(parent, textvariable=var, width=10).grid(row=row, column=1, sticky="w", padx=(6, 4), pady=1)
        unit = ttk.Label(parent, text="", style="Muted.TLabel")
        unit.grid(row=row, column=2, sticky="w")
        if kind == "L":
            self.unit_labels.append(unit)
        var.trace_add("write", lambda *_args: self._show_source())
        self.vars[key] = var

    # ---- units, presets and settings ----

    def _factor(self) -> float:
        return UNITS[self.unit][1]

    def _show_value(self, key: str, value: float) -> None:
        if FIELD_KINDS[key] == "L":
            self.vars[key].set(f"{value / self._factor():.{UNITS[self.unit][2]}f}")
        else:
            self.vars[key].set(f"{value:g}")

    def _show_values(self, values: dict) -> None:
        for key, value in values.items():
            if key in self.vars:
                self._show_value(key, float(value))
        for label in self.unit_labels:
            label.configure(text=self.unit)

    def _values(self, quiet: bool = False) -> dict | None:
        """ The fields in metres, or None (with a message) when one is not a number. """
        values = {}
        for key, var in self.vars.items():
            value = parse_number(var.get())
            if value is None or value < 0:
                if not quiet:
                    self.window.set_status(f"Enter a number of zero or more for every setting ({key}).", "error")
                return None
            values[key] = value * self._factor() if FIELD_KINDS[key] == "L" else value
        return values

    def _change_unit(self) -> None:
        values = self._values()
        new = next(code for code, unit in UNITS.items() if unit[0] == self.unit_var.get())
        if values is None:
            self.unit_var.set(UNITS[self.unit][0])
            return
        self.unit = new
        self._show_values(values)

    def _apply_preset(self) -> None:
        code = next(code for code, preset in PRESETS.items() if preset[0] == self.preset.get())
        if PRESETS[code][1]:
            self._show_values(PRESETS[code][1])
        self._show_source()

    def _show_source(self) -> None:
        """ Where the limits come from, as long as they are the preset's. """
        _name, preset, source = next(p for p in PRESETS.values() if p[0] == self.preset.get())
        if preset and changed_limits({key: var.get() for key, var in self.vars.items()}, preset, self.unit):
            source = "Your own limits: they are no longer the ones of this preset. Choose it again to get them back."
        self.source.configure(text=source)

    def _settings_data(self) -> dict:
        return {"scope": self.scope.get(), "unit": self.unit, "preset": self.preset.get(),
                "values": self._values(quiet=True), "widthNames": self.width_names.get(),
                "handrail": self.check_handrail.get(), "bottomRail": self.check_bottom_rail.get()}

    def load_settings(self) -> None:
        values = dict(DEFAULTS)
        try:
            data = json.loads(SETTINGS_FILE.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            data = {}
        if data.get("scope") in ("selection", "story", "project"):
            self.scope.set(data["scope"])
        if data.get("unit") in UNITS:
            self.unit = data["unit"]
            self.unit_var.set(UNITS[self.unit][0])
        if data.get("preset") in [p[0] for p in PRESETS.values()]:
            self.preset.set(data["preset"])
        for key, value in (data.get("values") or {}).items():
            if key in values and isinstance(value, (int, float)) and value >= 0:
                values[key] = float(value)
        if isinstance(data.get("widthNames"), str):
            self.width_names.set(data["widthNames"])
        self.check_handrail.set(bool(data.get("handrail", True)))
        self.check_bottom_rail.set(bool(data.get("bottomRail", True)))
        self._show_values(values)
        self._show_source()

    def save_settings(self) -> None:
        data = self._settings_data()
        if data["values"] is None:
            return
        try:
            SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
            SETTINGS_FILE.write_text(json.dumps(data, indent=2), encoding="utf-8")
        except OSError as e:
            print(f"The settings could not be saved: {e}")

    def _read_settings(self) -> dict | None:
        values = self._values()
        if values is None:
            return None
        if values["gap"] <= 0 or values["postSpacing"] <= 0:
            self.window.set_status("The gap between balusters and the distance between posts must be more than 0.",
                                   "error")
            return None
        if values["handrailMin"] > values["handrailMax"]:
            self.window.set_status("The handrail height range is empty: its lower limit is above the upper one.",
                                   "error")
            return None
        names = [n.strip() for n in self.width_names.get().split(",") if n.strip()]
        return {"limits": values, "weights": values, "widthNames": names, "scope": self.scope.get(),
                "options": {"handrail": self.check_handrail.get(), "bottomRail": self.check_bottom_rail.get()}}

    # ---- checking and solving ----

    def _uniform_patterns(self) -> bool:
        """ Archicad 29 and older make every segment follow the pattern of segment 0. """
        if self.archicad_version is None:
            try:
                self.archicad_version = int(run_command("GetProductInfo").get("version") or 0)
            except (ArchicadError, ValueError, TypeError):
                self.archicad_version = 0
        return self.archicad_version < 30

    def check(self) -> bool:
        settings = self._read_settings()
        if settings is None:
            return False
        self.save_settings()
        with self.window.busy("Reading the railings..."):
            elements = get_elements(settings["scope"], ["Railing"])
            if not elements:
                self.rows, self.railings, self.unread, self.plans = [], [], [], {}
                self._show_rows()
                run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
                self.window.set_status("There are no railings to check: select railings in Archicad, or pick "
                                       "Current story or Whole project." if settings["scope"] == "selection"
                                       else "There are no railings here.", "warning")
                return False
            self.railings, self.unread = read_railings(elements, settings["widthNames"],
                                                       settings["limits"]["balusterWidth"])
            self.window.set_status("Solving...")
            self._plan(settings)
        self.checked_snapshot = json.dumps(self._settings_data(), sort_keys=True)
        self.applied = False
        self._show_rows()
        self._highlight()
        plans = self.plans.values()
        self.window.set_status(*check_summary(
            len(elements), sum(1 for p in plans if p["failing"]), sum(1 for p in plans if p["update"]["segments"]),
            sum(1 for p in plans if p["unchecked"] and not p["failing"]), len(self.unread),
            [name for key, name in (("handrail", "the handrail check"), ("bottomRail", "the check of the gap below the "
                                                                                     "bottom rail"))
             if not settings["options"][key]]))
        return True

    def _plan(self, settings: dict) -> None:
        """ The checks and the solution of every railing, as rows of the list and one ModifyRailings item each. """
        limits, weights, options = settings["limits"], settings["weights"], settings["options"]
        uniform = self._uniform_patterns()
        self.rows, self.plans = [], {}
        for railing in self.railings:
            plan = {"railing": railing, "failing": False, "unchecked": bool(railing["unread"]),
                    "update": {"elementId": railing["elementId"], "segments": []}, "rows": []}
            many = len(railing["segments"]) > 1 and (uniform or same_patterns(railing["segments"]))
            solutions = {}
            for segment in railing["segments"]:
                findings = check_segment(segment, limits, options)
                failed = [f for f in findings if f["ok"] is False]
                solution = solve_segment(segment, limits, weights, options, many) if failed else None
                solutions[segment["index"]] = (findings, solution)
                plan["failing"] = plan["failing"] or bool(failed)
                plan["unchecked"] = plan["unchecked"] or any(f["ok"] is None for f in findings)
            shared = {}
            if many and any(s and any(f["key"] in ("gap", "span") and f["ok"] is False for f in fs)
                            for fs, s in solutions.values()):
                shared, notes = uniform_pattern(railing["segments"], limits)
                if shared:
                    plan["sharedNotes"] = notes
                else:
                    for index, (fs, s) in solutions.items():
                        if s and any(f["key"] in ("gap", "span") and f["ok"] is False for f in fs):
                            s["unsolved"].append("Archicad gives every segment of this railing one pattern, "
                                                 "and the pattern of a segment of this railing must be left alone.")
            for segment in railing["segments"]:
                findings, solution = solutions[segment["index"]]
                update = dict(solution["update"]) if solution else {}
                if shared and segment["index"] == 0:
                    update["pattern"] = shared["pattern"]
                if update:
                    plan["update"]["segments"].append({"index": segment["index"], **update})
                after = solution["after"] if solution else None
                if shared:
                    after = shared["predicted"][segment["index"]]
                self._segment_rows(railing, segment, findings, solution, after, plan, shared, limits)
            self.rows += [self._note_row(railing, index, "Segment", "It could not be read: not checked.")
                          for index in railing["unread"]]
            self.plans[railing["guid"]] = plan
        self.rows += [self._note_row(railing, None, "Railing", f"It could not be read: not checked. {railing['reason']}")
                      for railing in self.unread]

    @staticmethod
    def _note_row(railing: dict, segment: int | None, item: str, text: str, status: str = "note") -> dict:
        return {"railing": railing, "segment": segment, "kind": "note", "key": "", "item": item, "now": None, "limit": "",
                "after": None, "status": status, "result": text}

    def _segment_rows(self, railing, segment, findings, solution, after, plan, shared, limits) -> None:
        """ The rows of one segment: its failing checks (with the value after the change), the checks a change
        moves, the settings to change, what cannot be solved, what is not checked, and, when it has any of those, a line
        with its length, slope and baluster width. A segment with every check made and met gets none. """
        unit = self._factor()
        predicted = {}
        if solution:
            for name, before, value in solution["changes"]:
                key = {"Segment height": "top", "Handrail height": "handrail", "Bottom rail height": "rail"}.get(name)
                if key:
                    predicted[key] = value + segment["verticalOffset"]
        if after:
            if after.get("gap") is not None:
                predicted["gap"] = after["gap"]
            predicted["span"] = after["span"]
            rest = next((f for f in findings if f["key"] == "rest"), None)
            if rest and rest["ok"] is False and after.get("gap") is not None and (shared or "pattern" in solution["update"]):
                # a cut set keeps the spacing of a whole one, so no wider opening is left
                predicted["rest"] = min(rest["now"], after["gap"])
        base = {"railing": railing, "segment": segment["index"]}
        rows, notes = [], []
        for finding in findings:
            key, now = finding["key"], finding["now"]
            if finding["ok"] is None:
                notes.append({**base, "kind": "note", "key": key, "item": finding["item"], "now": now,
                              "limit": self._limit_text(finding["limit"]), "after": None, "status": "note",
                              "result": finding["note"]})
                continue
            value = predicted.get(key)
            if finding["ok"] is True and (value is None or now is None or abs(value - now) < EPSILON):
                continue
            if finding["ok"] is True or (value is not None and passes(key, value, limits)):
                status, result = "fix", "To change." if finding["ok"] is False else "Passes; moves with the change."
            else:
                status, result = "fail", finding.get("note") or "Fails; cannot be solved here."
            rows.append({**base, "kind": "check", "key": key, "item": finding["item"], "now": now,
                         "limit": self._limit_text(finding["limit"]), "after": value, "status": status,
                         "result": result})
        if solution:
            for name, before, value in solution["changes"]:
                rows.append({**base, "kind": "setting", "key": "", "item": name, "now": before, "limit": "",
                             "after": value, "status": "fix", "result": "Setting to change."})
            for reason in solution["unsolved"]:
                if not any(r["result"] == reason for r in rows):
                    rows.append({**base, "kind": "note", "key": "", "item": "Not solved", "now": None, "limit": "",
                                 "after": None, "status": "fail", "result": reason})
        if shared and segment["index"] == 0:
            for note in plan.get("sharedNotes", []):
                rows.append({**base, "kind": "setting", "key": "", "item": "Pattern of every segment",
                             "now": None, "limit": "", "after": None, "status": "fix",
                             "result": f"Archicad gives every segment the pattern of "
                                       f"segment 1, which is set to: {note}."})
        if not rows and not notes:
            return
        balusters = segment["balusterCounts"]
        width = "not known" if segment["width"] is None else (
            f"{segment['width'] / unit:.{max(1, UNITS[self.unit][2])}f} {self.unit} ({segment['widthSource']})")
        digits = UNITS[self.unit][2]
        notes.append({**base, "kind": "note", "key": "", "item": "Segment", "now": None, "limit": "", "after": None,
                      "status": "note",
                      "result": f"{segment['length'] / unit:.{digits}f} {self.unit} long, slope "
                                f"{segment['slope']:.1f}°, baluster width {width}"
                                + (f", Archicad made {min(balusters)} to {max(balusters)} balusters per set"
                                   if balusters else "") + "."})
        self.rows += rows + notes

    def _limit_text(self, text: str) -> str:
        """ The limit of a finding in the window's unit. """
        parts = []
        for word in text.split():
            value = parse_number(word)
            parts.append(self._length(value) if value is not None else word)
        return " ".join(parts)

    def _length(self, value) -> str:
        if value is None:
            return ""
        if isinstance(value, int) and not isinstance(value, bool):
            return str(value)
        return f"{value / self._factor():.{UNITS[self.unit][2]}f}"

    # ---- showing ----

    def _show_rows(self) -> None:
        self.tree.delete(*self.tree.get_children())
        for index, row in enumerate(self.rows):
            self.tree.insert("", "end", iid=str(index), tags=(row["status"],), values=(
                row["railing"]["label"], row["railing"]["story"], segment_text(row["segment"]), row["item"],
                self._length(row["now"]), row["limit"], self._length(row["after"]), row["result"]))
        if not self.rows:
            self.summary.configure(text="Nothing to list: every railing meets every limit checked."
                                   if self.railings else "Press Check to check the railings.")
            return
        self.summary.configure(text=f"Lengths in {UNITS[self.unit][0].lower()}. Red fails and cannot be solved here, "
                                    "orange will change with Apply, blue is fixed and read back, grey is NOT checked. "
                                    "Segments count from 1. Double-click a row to select its railing.")

    def _highlight(self) -> None:
        colors = {}
        colors.update({railing["guid"]: UNCHECKED_COLOR for railing in self.unread})
        for guid, plan in self.plans.items():
            if plan.get("fixed"):
                colors[guid] = FIXED_COLOR
            elif any(r["status"] == "fail" for r in self.rows if r["railing"]["guid"] == guid):
                colors[guid] = FAIL_COLOR
            elif plan["failing"]:
                colors[guid] = FIX_COLOR
            elif plan["unchecked"]:
                colors[guid] = UNCHECKED_COLOR
        if not colors:
            run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
            return
        run_tapir("HighlightElements", {"elements": [{"elementId": {"guid": g}} for g in colors],
                                        "highlightedColors": list(colors.values()),
                                        "nonHighlightedColor": DIMMED_COLOR})

    def _selected_railings(self) -> list[dict]:
        seen, railings = set(), []
        for item in self.tree.selection():
            railing = self.rows[int(item)]["railing"]
            if railing["guid"] not in seen:
                seen.add(railing["guid"])
                railings.append(railing)
        return railings

    def select_rows(self) -> None:
        railings = self._selected_railings()
        if not railings:
            self.window.set_status("Pick one or more rows of the list first.", "warning")
            return
        select_elements([{"elementId": r["elementId"]} for r in railings])
        self.window.set_status(f"Selected {len(railings)} railing(s) in Archicad.", "ok")

    def export(self) -> None:
        if not self.rows:
            self.window.set_status("There is nothing to export: press Check first.", "warning")
            return
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the list", filetypes=FILE_TYPES,
                                            defaultextension=".xlsx", initialfile="Railing check.xlsx")
        if not path:
            return
        headers = ["Railing", "Story", "Segment", "Check or setting", f"Now ({self.unit})", f"Limit ({self.unit})",
                   f"After ({self.unit})", "Result"]
        rows = [[r["railing"]["label"], r["railing"]["story"], segment_text(r["segment"]), r["item"], self._length(r["now"]),
                 r["limit"], self._length(r["after"]), r["result"]] for r in self.rows]
        write_table(path, headers, rows + [[], [DISCLAIMER]], "Railings")
        self.window.set_status(f"Exported {len(rows)} row(s) to {path}.", "ok")

    # ---- applying ----

    def apply(self) -> None:
        settings = self._read_settings()
        if settings is None:
            return
        if self.checked_snapshot != json.dumps(self._settings_data(), sort_keys=True):
            if self.check():
                self.window.set_status("The list is updated to the current settings. Check it, then press Apply again.",
                                       "warning")
            return
        if self.applied:
            self.window.set_status("These railings are already changed. Press Check to check again.", "warning")
            return
        chosen = {r["guid"] for r in self._selected_railings()}
        plans = [p for p in self.plans.values() if p["update"]["segments"] and (not chosen or p["railing"]["guid"]
                                                                                 in chosen)]
        if not plans:
            self.window.set_status("There is nothing to change" + (" in the selected rows." if chosen else "."),
                                   "warning")
            return
        settings_count = sum(1 for r in self.rows if r["kind"] == "setting" and r["railing"]["guid"]
                             in {p["railing"]["guid"] for p in plans})
        if not self.window.ask_ok_cancel(SCRIPT_NAME, (
                f"Change {len(plans)} railing(s), {settings_count} setting(s) in all, in one Undo step?\n\n"
                "Each railing is read back afterwards, and the list says what Archicad did. A railing it refuses can be "
                "partly changed. Undo up to and including Modify Railings takes all of it back (a railing put back adds an "
                "Undo step of its own).\n\n" + DISCLAIMER)):
            return

        with self.window.busy(f"Changing {len(plans)} railing(s)..."):
            try:
                results = run_tapir("ModifyRailings", {"railingsWithDetails": [p["update"] for p in plans]}).get(
                    "executionResults", [])
            except ArchicadError as e:
                results = [{"success": False, "error": {"message": str(e)}}] * len(plans)
            results += [{"success": False, "error": {"message": "No result."}}] * (len(plans) - len(results))
            outcomes = {}
            for plan, result in zip(plans, results):
                if isinstance(result, dict) and result.get("success", "error" not in result):
                    outcomes[plan["railing"]["guid"]] = None
                else:
                    error = (result.get("error") or {}) if isinstance(result, dict) else {}
                    outcomes[plan["railing"]["guid"]] = error.get("message", "unknown error")
            self.window.set_status("Reading the railings back...")
            self.applied = True  # also when the read-back fails: the model may be changed
            read_error = self._read_back(settings, plans, outcomes)
        self._show_rows()
        if read_error:
            self.window.set_status(f"The change was sent, but the railings could not be read back: {read_error} They may be "
                                   "changed. Look at them in Archicad and press Check to check again.", "error")
            return
        self._highlight()
        states = [p["state"] for p in plans]
        text = f"Fixed {states.count('fixed')} of {len(plans)} railing(s) (blue)."
        for state, words in (("refused", "refused by Archicad: the list says whether a part of them changed"),
                             ("failing", "still failing a limit"), ("unchecked", "not checked completely after the change")):
            if states.count(state):
                text += f" {states.count(state)} {words}."
        self.window.set_status(text, "ok" if states.count("fixed") == len(plans) else "warning")

    def _read_back(self, settings: dict, plans: list[dict], outcomes: dict) -> str | None:
        """ Reads the changed railings again and lists, per railing, what Archicad kept and what still fails. Returns why
        they could not be read; they are listed as not checked then. """
        limits, options = settings["limits"], settings["options"]
        elements = [{"elementId": p["railing"]["elementId"]} for p in plans]
        fresh, read_error = {}, None
        try:
            fresh = {r["guid"]: r for r in read_railings(elements, settings["widthNames"], limits["balusterWidth"])[0]}
        except ArchicadError as e:
            read_error = str(e)
        changed = {p["railing"]["guid"] for p in plans}
        self.rows = [r for r in self.rows if r["railing"]["guid"] not in changed]
        for plan in plans:
            guid = plan["railing"]["guid"]
            railing = fresh.get(guid)
            plan["state"], results = read_back_result(plan["railing"], railing, outcomes.get(guid), limits, options)
            plan["fixed"] = plan["state"] == "fixed"
            plan["railing"] = railing or plan["railing"]
            for result in results:
                row = self._note_row(plan["railing"], result["segment"], result["item"], result["note"],
                                     "note" if result["ok"] is None else "fail")
                if result.get("key"):
                    row.update(now=result["now"], limit=self._limit_text(result["limit"]))
                self.rows.append(row)
            if plan["fixed"]:
                self.rows.append(self._note_row(plan["railing"], None, "Railing",
                                                "Fixed: read back, every limit checked is met.", "fixed"))
            print(f"{plan['railing']['label']}: {plan['state']}"
                  + (f". {results[0]['note']}" if plan["state"] == "refused" else ""))

    # ---- the rest ----
        return read_error

    def clear_highlight(self) -> None:
        run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
        self.window.set_status("The highlight is cleared.")

    def load(self) -> None:
        self.load_settings()

    def close(self) -> None:
        self.save_settings()
        run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})

    def run(self) -> None:
        self.window.run(on_start=self.load, on_close=self.close)


# ---- the self-test (no Archicad) -----------------------------------------------------------------------------------

def _test_segment(length: float, width: float | None, pattern: dict, balusters: dict, inner_posts: int = 1,
                  begin: float = 0.0, end: float = 0.0, **changes) -> dict:
    """ A made-up segment of 1.1 m with a handrail at 0.95 m and a bottom rail at 0.1 m, whose placed balusters agree with
    its settings (one at both ends of each set). """
    def rail(height):
        return [{"index": 0, "visible": True, "relative": False, "height": height}]
    segment = {"index": 0, "length": length, "slack": 0.0, "slope": 0.0, "height": 1.1, "verticalOffset": 0.0, "visible": True, "base": 0.0,
               "patternContinues": False, "toprails": rail(0.0), "handrails": rail(0.95), "rails": rail(0.1),
               "width": width, "widthSource": "test", "innerPosts": 0, "balusterCounts": [],
               "entry": {"distribution": pattern, "innerPostCount": inner_posts, "balusterSetCount": 1, "panelCount": 0,
                         "balusterSet": {"distribution": balusters,
                                         "frame": {"beginOffset": begin, "endOffset": end}}}}
    _place(segment)
    segment.update(changes)
    return segment


def _place(segment: dict) -> None:
    """ Gives a made-up segment the balusters and inner posts its settings ask for. """
    numbers = measure(segment)
    segment["balusterCounts"] = [(numbers["divisions"] or 0) + 1] * numbers["patterns"]
    segment["innerPosts"] = numbers["patterns"] * segment["entry"]["innerPostCount"]


def _test_railing(*segments: dict, name: str = "R1") -> dict:
    return {"elementId": {"guid": name}, "guid": name, "label": name, "story": "", "unread": [],
            "segments": [{**segment, "index": index} for index, segment in enumerate(segments)]}


class _FakeArchicad:
    """ The answers of the commands read_railings () sends, for made-up railings: "good" has one segment of 1 m with two
    rails, a handrail and 11 balusters 12 mm wide; "lost" cannot be read; "half" has a second segment without a pattern. """
    ArchicadError = type("ArchicadError", (Exception,), {})

    def details(self, elements, _fields):
        points = [{"x": 0.0, "y": 0.0}, {"x": 1.0, "y": 0.0}, {"x": 2.0, "y": 0.0}]
        parts = {"top": {}, "hand": {"height": 0.95}, "rail0": {"height": 0.6}, "rail1": {"height": 0.1}}
        answers = []
        for element in elements:
            guid = element["elementId"]["guid"]
            name, _, part = guid.partition("/")
            if name == "lost":
                answers.append({"error": {"message": "No access."}})
            elif part.startswith("baluster"):
                answers.append({"details": {"ownerElementId": {"guid": name + "/set"}}})
            elif part:
                answers.append({"details": {"ownerElementId": {"guid": name + "/segment"}, "visible": True, **parts[part]}})
            else:
                count = 2 if name == "half" else 1
                answers.append({"id": name, "floorIndex": 0, "details": {
                    "referenceLine": points[:count + 1], "nodes": [{}] * (count + 1), "bottomOffset": 0.0,
                    "segments": [{"height": 1.1, "verticalOffset": 0.0, "visible": True}] * count}})
        return answers

    def run(self, command, parameters):
        names = [e["elementId"]["guid"] for e in parameters.get("elements", [])]
        ids = lambda name, parts: [{"elementId": {"guid": f"{name}/{part}"}} for part in parts]
        if command == "GetRailingSegmentPatterns":
            entry = _test_segment(1.0, None, {"type": "Divisions", "patternAmount": 1},
                                  {"type": "Divisions", "patternAmount": 10}, inner_posts=0)["entry"]
            return {"railings": [{"segments": [{
                "segmentIndex": 0, "segmentId": {"guid": name + "/segment"}, "entry": entry,
                "instances": {"balusterSets": ids(name, ["set"]), "innerPosts": []}}]} for name in names]}
        if command == "GetSubelementsOfHierarchicalElements":
            return {"subelements": [{"railingToprails": ids(name, ["top"]), "railingHandrails": ids(name, ["hand"]),
                                     "railingRails": ids(name, ["rail0", "rail1"]),
                                     "railingBalusters": ids(name, [f"baluster{i}" for i in range(11)])} for name in names]}
        return {"gdlParametersOfElements": [{"parameters": [
            {"name": "A", "value": 1.0}, {"name": "ac_postWidth", "value": 0.012},
            {"name": "ac_postThickness", "value": 0.05}]} for _name in names]}


def _judgement_tests() -> list[tuple[str, bool]]:
    """ What the script says about made-up railings: (what is tested, whether it holds). """
    limits = dict(DEFAULTS)
    options = {"handrail": True, "bottomRail": True}
    one, ten = {"type": "Divisions", "patternAmount": 1}, {"type": "Divisions", "patternAmount": 10}
    five = {"type": "Divisions", "patternAmount": 5}
    tests = []

    def found(segment, key, **changed):
        return next(f for f in check_segment(segment, {**limits, **changed}, options) if f["key"] == key)

    def solved(segment):
        return solve_segment(segment, limits, limits, options, False)

    def planned(*railings, unread=()):
        """ The rows and the plans the window makes, without its window. """
        app = RailingAutoFix.__new__(RailingAutoFix)
        app.unit, app.archicad_version, app.railings, app.unread = "mm", 30, list(railings), list(unread)
        app._plan({"limits": limits, "weights": limits, "options": options})
        return app

    good = _test_segment(1.0, 0.02, one, ten)
    app = planned(_test_railing(good))
    tests.append(("a railing with every check met is listed nowhere", not app.rows and not app.plans["R1"]["unchecked"]))

    # 1. what is not checked is named and never counts as meeting the limits
    bare = _test_segment(1.0, 0.02, one, ten)
    bare["entry"]["balusterSetCount"] = 0
    panels = _test_segment(1.0, 0.02, one, ten)
    panels["entry"].update(balusterSetCount=0, panelCount=1, panel={"visible": True})
    for name, segment in (("no balusters or panels", bare), ("panels", panels)):
        app = planned(_test_railing(segment))
        tests.append((f"a railing with {name} is named as not checked", app.plans["R1"]["unchecked"] and any(
            r["key"] == "gap" and r["status"] == "note" for r in app.rows)))
    for name, changes, key in (("no handrail", {"handrails": []}, "handrail"), ("no rail", {"rails": []}, "rail"),
                               ("rails that cannot be read", {"rails": None}, "rail"),
                               ("no top rail", {"toprails": []}, "top"), ("a base below the floor", {"base": -0.3}, "top"),
                               ("a hidden segment", {"visible": False}, "segment"),
                               ("too few placed balusters", {"balusterCounts": [6]}, "gap"),
                               ("a pattern over a corner", {"patternContinues": True}, "gap")):
        tests.append((f"{name}: not checked", found({**good, **changes}, key)["ok"] is None))
    tests.append(("a low top rail fails, also when hidden", found({**good, "height": 0.9, "toprails": []}, "top")["ok"] is False))
    app = planned(unread=[{**_test_railing(name="R9"), "reason": "No access."}])
    tests.append(("a railing that cannot be read is named", app.rows[0]["railing"]["label"] == "R9"))
    text, kind = check_summary(1, 0, 0, 1, 0, [])
    tests.append(("one railing not checked: 0 of 1 meet the limits", text.startswith("0 of 1 ") and kind == "warning"))
    text, kind = check_summary(3, 1, 1, 0, 1, ["the handrail check"])
    tests.append(("fails, unread and turned off are all in the summary", text.startswith("1 of 3 ") and kind == "warning"
                  and "could not be read" in text and "Turned off" in text))
    tests.append(("all met: ok", check_summary(2, 0, 0, 0, 0, [])[1] == "ok"))
    unknown = _test_segment(1.0, None, one, ten)
    tests.append(("an unknown baluster width passes only when the spacing does", found(unknown, "gap")["ok"] is True
                  and found(unknown, "gap", gap=0.09)["ok"] is None))

    # 4. what a refused railing really is
    second = _test_segment(1.0, 0.02, one, five)
    before = _test_railing(good, second)
    half = _test_railing({**good, "height": 1.2}, second)
    state, rows = read_back_result(before, half, "Failed to modify segment 1.", limits, options)
    tests.append(("refused, segment 1 changed: said so", state == "refused" and "NOT put back: segment 1 (height)"
                  in rows[0]["note"]))
    state, rows = read_back_result(before, before, "Failed.", limits, options)
    tests.append(("refused, nothing changed: said so", state == "refused" and "Nothing changed" in rows[0]["note"]))
    for after in (None, _test_railing(good), _test_railing(good, {**second, "rails": None})):
        tests.append(("refused and not read back: not said to be as before", "may be changed" in read_back_result(
            before, after, "Failed.", limits, options)[1][0]["note"]))
    fixed = _test_segment(1.0, 0.02, one, ten)
    was = _test_railing(second)
    tests.append(("changed, and the balusters follow: fixed",
                  read_back_result(was, _test_railing(fixed), None, limits, options)[0] == "fixed"))
    tests.append(("changed, but the old balusters stand: not fixed", read_back_result(
        was, _test_railing({**fixed, "balusterCounts": [6]}), None, limits, options)[0] == "unchecked"))
    tests.append(("changed, one baluster too few: not fixed", read_back_result(
        was, _test_railing({**fixed, "balusterCounts": [10]}), None, limits, options)[0] == "unchecked"))
    tests.append(("not read back: not fixed", read_back_result(was, None, None, limits, options)[0] == "unchecked"))

    # shared patterns get lengths Archicad keeps, never a wider gap than the limit
    for width, gap in ((0.01905, 0.1016), (0.02125, 0.1), (0.02, 0.1)):
        wide = _test_railing(*[_test_segment(length, width, one, {"type": "Divisions", "patternAmount": 5})
                               for length in (1.0, 2.37)])["segments"]
        shared = uniform_pattern(wide, {**limits, "gap": gap, "postSpacing": 10.0})[0]
        length = shared["pattern"]["balusterSet"]["distribution"]["length"]
        tests.append((f"shared pattern, balusters {width * 1000:g} mm: a length of whole 0.1 mm, and the gaps are met",
                      abs(length - round(length, 4)) < 1e-12 and gap + width - length < LENGTH_STEP
                      and all(after["gap"] <= gap + EPSILON for after in shared["predicted"].values())))

    # the source of the limits is shown only while they are the preset's
    preset = PRESETS["uk-1100"][1]
    for unit, (_name, factor, decimals) in UNITS.items():
        texts = {key: f"{value / factor:.{decimals}f}" for key, value in preset.items()}
        tests.append((f"limits of the preset in {unit}: its source is shown", not changed_limits(texts, preset, unit)))
        for text in ("5", ""):
            tests.append((f"a gap of '{text}' {unit} by hand: its source is not shown",
                          changed_limits({**texts, "gap": text}, preset, unit)))

    # 6. several inner posts or baluster sets in a pattern
    def several(**counts):
        segment = _test_segment(2.4, 0.02, one, ten)
        segment["entry"].update(counts)
        segment["innerPosts"] = counts.get("innerPostCount", 1)
        return segment
    for name, segment in (("two baluster sets", several(balusterSetCount=2)), ("two inner posts", several(innerPostCount=2))):
        app = planned(_test_railing(segment))
        tests.append((f"{name}: the gap is not checked, no false failure and no change",
                      found(segment, "gap")["ok"] is None and not app.plans["R1"]["update"]["segments"]
                      and not app.plans["R1"]["failing"] and app.plans["R1"]["unchecked"]))
    short = _test_segment(1.4, 0.02, one, ten)
    short["entry"]["innerPostCount"] = 2
    tests.append(("two inner posts in a pattern shorter than the limit: the posts are close enough",
                  found(short, "span")["ok"] is True))

    # 7. a rail that may be a middle rail
    def with_rails(*heights):
        return {**good, "rails": [{"index": i, "visible": True, "relative": False, "height": h} for i, h in enumerate(heights)]}
    solution = solved(with_rails(0.5))
    tests.append(("a single rail at 500 mm fails and is not moved", found(with_rails(0.5), "rail")["ok"] is False
                  and "rails" not in solution["update"] and bool(solution["unsolved"])))
    tests.append(("of two rails the lower one moves", solved(with_rails(0.6, 0.2))["update"].get("rails")
                  == [{"index": 1, "height": 0.1}]))
    tests.append(("a middle rail above a good bottom rail is left alone", found(with_rails(0.5, 0.1), "rail")["ok"] is True))

    # a last pattern that the end of the segment cuts off; the railing with a corner tried in Archicad 30: (0,0), (3,0),
    # (3,2.2), patterns of 1 m, sets of 4 divisions, 0.05 m beside its reference line
    metre = {"type": "PatternLength", "alignment": "StartWithPattern", "length": 1.0, "patternAmount": 1}
    four = {"type": "Divisions", "patternAmount": 4}
    line, sides = [{"x": 0.0, "y": 0.0}, {"x": 3.0, "y": 0.0}, {"x": 3.0, "y": 2.2}], [
        {"lateralOffset": 0.05, "referenceLineLocation": "Right"}] * 2

    def cut(length, counts, sets=ten, slack=0.0, **changes):
        segment = _test_segment(length, 0.02, dict(metre), sets, slack=slack, balusterCounts=counts, **changes)
        segment["innerPosts"] = len(counts) - 1
        return segment
    slacks = [corner_slack(line, [], sides, i, False) for i in (0, 1)]
    tests.append(("corner: each segment may be 50 mm longer or shorter", all(abs(v - 0.05) < 1e-9 for v in slacks)))
    long, side = cut(3.0, [3, 3, 3, 0], four, slacks[0]), cut(2.2, [3, 3, 0], four, slacks[1])
    tests.append(("corner: 3 m [3, 3, 3, 0] is checked, at most 50 mm are left", found(long, "gap")["ok"] is False
                  and found(long, "span")["ok"] is True and found(long, "rest")["ok"] is True
                  and abs(found(long, "rest")["now"] - 0.05) < 1e-9))
    tests.append(("corner: 2.2 m [3, 3, 0] is checked, at least 150 mm are left open", found(side, "gap")["ok"] is False
                  and found(side, "span")["ok"] is True and found(side, "rest")["ok"] is False
                  and abs(found(side, "rest")["now"] - 0.15) < 1e-9))
    app = planned(_test_railing(long, side))
    tests.append(("corner: both segments get more balusters through segment 0, whose pattern they share", [
                  (u["index"], "balusterSet" in u["pattern"]) for u in app.plans["R1"]["update"]["segments"]] == [(0, True)]
                  and not any(r["status"] == "fail" for r in app.rows)))
    after = _test_railing(cut(3.0, [9, 9, 9, 0], ten, slacks[0]), cut(2.2, [9, 9, 2], ten, slacks[1]))
    tests.append(("corner: with 10 divisions [9, 9, 9, 0] and [9, 9, 2] are fixed", read_back_result(
        _test_railing(long, side), after, None, limits, options)[0] == "fixed"))
    tests.append(("corner: a last set still empty in 2.2 m is not fixed", read_back_result(_test_railing(long, side), _test_railing(
        cut(3.0, [9, 9, 9, 0], ten, slacks[0]), cut(2.2, [9, 9, 0], ten, slacks[1])), None, limits, options)[0] == "failing"))
    tests.append(("straight 3.05 m: an empty rest of 50 mm is fine", all(
        f["ok"] for f in check_segment(cut(3.05, [9, 9, 9, 0]), limits, options))))
    tests.append(("straight 3.15 m: an empty rest of 150 mm fails, and is said not to be solved", found(
        cut(3.15, [9, 9, 9, 0]), "rest")["ok"] is False and bool(solved(cut(3.15, [9, 9, 9, 0]))["unsolved"])))
    tests.append(("an empty rest of 70 to 130 mm is not checked", found(cut(3.1, [9, 9, 9, 0], ten, 0.03), "rest")["ok"] is None))
    tests.append(("an empty rest on a slope is not checked", found(cut(3.05, [9, 9, 9, 0], slope=30.0), "rest")["ok"] is None))
    tests.append(("a rest of 900 mm with one baluster is not checked", found(cut(2.9, [9, 9, 1]), "rest")["ok"] is None))
    for name, segment in (("in the middle", cut(3.05, [9, 0, 9, 0])), ("at the start", cut(3.05, [0, 9, 9, 9])),
                          ("in a whole last pattern", cut(3.0, [9, 9, 0])), ("in every pattern", cut(3.05, [0, 0, 0, 0])),
                          ("in the only, short pattern", cut(0.08, [0]))):
        tests.append((f"an empty set {name} never passes", found(segment, "gap")["ok"] is None))
    middle = cut(3.05, [9, 9, 9, 0])
    middle["entry"]["distribution"]["alignment"] = "CenterAligned"
    tests.append(("a pattern cut off at both ends is not checked", found(middle, "gap")["ok"] is None))
    tests.append(("a corner that cannot be told is not checked", found({**good, "slack": None}, "gap")["ok"] is None))
    tests.append(("balusters that cannot be read are not checked", found({**good, "balusterCounts": None}, "gap")["ok"] is None))
    equal = _test_segment(3.0, 0.02, {"type": "Divisions", "patternAmount": 1}, {"type": "Divisions", "patternAmount": 25})
    tests.append(("a segment that may be 50 mm longer is measured as the longest", found(equal, "gap")["ok"] is True
                  and found({**equal, "slack": 0.05}, "gap")["ok"] is False))

    # the presets: 600 mm is when a dwelling needs guarding (1.41), not when it needs 1.1 m
    flight = {**limits, **PRESETS["uk-900"][1], "fall": 3.0}
    tests.append(("a 900 mm railing on a flight meets the UK preset", required_top(flight) == 0.9))

    # reading: nothing is left out silently
    fake, names = _FakeArchicad(), ("ArchicadError", "batched", "get_details_of_elements", "get_story_names", "run_tapir")
    kept = {name: globals().get(name) for name in names}
    globals().update(ArchicadError=fake.ArchicadError, batched=lambda items, size: [items], run_tapir=fake.run,
                     get_details_of_elements=fake.details, get_story_names=lambda: {0: "Ground"})
    try:
        read, unread = read_railings([{"elementId": {"guid": g}} for g in ("good", "lost", "half")],
                                     [n.strip() for n in DEFAULT_WIDTH_PARAMETERS.split(",")], 0.0)
    finally:
        globals().update(kept)
    segment = read[0]["segments"][0]
    tests.append(("reading: the unreadable railing and segment are named", [r["label"] for r in unread] == ["lost"]
                  and "No access." in unread[0]["reason"] and read[1]["unread"] == [1]))
    tests.append(("reading: the placed balusters, rails and the smaller baluster size, not A", segment["balusterCounts"] == [11]
                  and segment["width"] == 0.012 and [r["height"] for r in segment["rails"]] == [0.6, 0.1]
                  and all(f["ok"] for f in check_segment(segment, limits, options))))
    return tests


def self_test() -> int:
    """ What is said about made-up railings, the worked example of the README, and the solver against trying every count
    on small segments. """
    import random

    failures = 0
    for name, ok in _judgement_tests():
        failures += not ok
        print(f"{'ok' if ok else 'WRONG'}: {name}")
    limits = {**DEFAULTS, "gap": 0.1, "postSpacing": 10.0}
    weights = {"weightBaluster": 1.0, "weightPost": 3.0, "weightChange": 0.0}
    # a straight 3 m segment, one pattern, 20 mm balusters and a 100 mm gap: 25 divisions of 120 mm, so 26 balusters
    segment = _test_segment(3.0, 0.02, {"type": "Divisions", "patternAmount": 1},
                            {"type": "Divisions", "patternAmount": 10})
    candidate, k, _cost = solve_by_milp(counts_problem(segment, limits, weights))
    after = measure(segment, None, {"type": "Divisions", "patternAmount": k})
    ok = candidate["patterns"] == 1 and k == 25 and k + 1 == math.ceil((3.0 - 0.02) / 0.12) + 1 and \
        abs(after["gap"] - 0.1) < 1e-9
    print(f"3 m segment, 20 mm balusters, 100 mm gap: {k} divisions, {k + 1} balusters, gap "
          f"{after['gap'] * 1000:.1f} mm: {'ok' if ok else 'WRONG'}")
    failures += not ok

    generator = random.Random(4202)
    types = ["Divisions", "PatternLength", "BestDivisionByLength"]
    for case in range(300):
        length = round(generator.uniform(0.3, 6.0), 3)
        pattern = {"type": generator.choice(types), "patternAmount": generator.randint(1, 5),
                   "length": round(generator.uniform(0.5, 2.5), 3)}
        balusters = {"type": generator.choice(types), "patternAmount": generator.randint(1, 20),
                     "length": round(generator.uniform(0.08, 0.3), 3)}
        segment = _test_segment(length, round(generator.uniform(0.01, 0.06), 3), pattern, balusters,
                                inner_posts=generator.choice([0, 1, 1, 2]), begin=round(generator.uniform(0, 0.05), 3),
                                end=round(generator.uniform(0, 0.05), 3))
        case_limits = {**limits, "gap": round(generator.uniform(0.08, 0.15), 3),
                       "postSpacing": round(generator.uniform(0.8, 2.0), 3)}
        case_weights = {"weightBaluster": generator.choice([0.5, 1.0, 2.0]), "weightPost": generator.choice([0, 3, 8]),
                        "weightChange": generator.choice([0, 1, 5, 20])}
        problem = counts_problem(segment, case_limits, case_weights)
        tried, solved = solve_by_trying(problem), solve_by_milp(problem)
        if (tried is None) != (solved is None) or (tried and abs(tried[2] - solved[2]) > 1e-6):
            failures += 1
            print(f"case {case}: trying every count gives {tried and tried[2]}, the solver {solved and solved[2]}")
            continue
        if solved:
            candidate, k = solved[0], solved[1]
            _change, _rows, predicted = apply_choice(segment, problem, candidate, k, case_limits)
            gap_ok = predicted["gap"] is not None and predicted["gap"] <= case_limits["gap"] + TOLERANCE
            span_ok = not predicted["hasPosts"] or predicted["span"] <= case_limits["postSpacing"] + TOLERANCE
            if not gap_ok or not span_ok or predicted["patterns"] != candidate["patterns"]:
                failures += 1
                print(f"case {case}: the written distributions give {predicted['patterns']} patterns, a span of "
                      f"{predicted['span']:.4f} and a gap of {predicted['gap']}")
    print("self-test: " + ("all cases agree" if not failures else f"{failures} failure(s)"))
    return 1 if failures else 0


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        sys.exit(self_test())
    require_archicad(SCRIPT_NAME)
    RailingAutoFix().run()
