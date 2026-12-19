# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = [
#     "numpy==2.2.6",
#     "scipy==1.15.3",
# ]
# ///

# /// tapir
# category = "quality-assurance"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "3.0.1"
# changes = "model"
# ///

"""
Railing Auto-Fix

A design aid, not a compliance certificate: check every number against the code that applies to the project.

1. Check (read only). Each railing and its segments are read (GetDetailsOfElements, GetRailingSegmentPatterns) and
   compared with the limits of the window:
   - top rail height: the segment's height plus its vertical offset, at least the minimum (a higher minimum from a
     height of fall);
   - handrail height: the height of the segment's handrail model plus the vertical offset, within the range;
   - gap below the bottom rail: the height of the segment's rail model plus the vertical offset;
   - clear gap between balusters: the centre spacing of the baluster set minus the baluster's width. The baluster
     set spans its pattern without its begin and end offsets; Archicad divides it by the set's distribution
     (Divisions: patternAmount equal divisions; PatternLength: a fixed spacing; BestDivisionByLength: equal
     divisions no longer than the length). The width is the first of the GDL parameters named in the window that
     a placed baluster of the segment has, else the library part's default, else the width of the window;
   - distance between posts: the length of one pattern when the pattern has inner posts, else the segment.
   The lengths are taken in plan, so a sloping segment is measured as Archicad's horizontal clear gap.

2. Solve. For each failing segment the number of patterns (n) and of baluster divisions per pattern (k) are chosen
   as a small integer programme (scipy.optimize.milp): every limit met, and the least of
       baluster weight x n x (k + 1) + post weight x n x inner posts per pattern + change weight x (|n - n now| + |k - k now|).
   The distribution type stays as it is: Divisions gets the count, a length type gets the length that gives it.
   Heights move to the nearest allowed value. "python RailingAutoFix.py --self-test" compares the solver with
   trying every count and checks the worked example of the README, without Archicad.

3. Apply. The chosen railings are changed in one ModifyRailings call (one Undo step), read back and checked again.
   ModifyRailings fails a railing whose value Archicad did not keep and puts it back; such railings are listed as
   refused, and nothing is listed as fixed that the read-back does not show.

Only segment heights, the handrail and rail model heights and the distributions of the pattern and its baluster set
are written; rail ends, connections and library parts are never touched. Archicad 29 and older make every segment
follow the pattern of segment 0, so there the pattern of segment 0 is set to the best division by the post distance
and the baluster spacing, which fits every segment.

The settings are saved in Documents/Tapir/RailingAutoFix.json.
"""

import json
import math
import sys
import tkinter as tk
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
LENGTH_MARGIN = 1e-6  # m: added to a written distribution length, so Archicad's ceil(L / length) gives the count
EXTRA_COUNTS = 6  # how many more patterns and baluster divisions than the least the solver may choose

FAIL_COLOR = [200, 40, 40, 255]
FIX_COLOR = [230, 140, 0, 255]
FIXED_COLOR = [0, 130, 200, 255]
DIMMED_COLOR = [200, 200, 200, 160]

UNITS = {"mm": ("Millimetres", 0.001, 0), "in": ("Inches", 0.0254, 2)}

# the limits in metres; the fall height and its threshold in metres too
PRESETS = {
    "uk": ("UK Approved Document K (guarding of 1.1 m)",
           {"topLow": 1.1, "topHigh": 1.1, "fallThreshold": 0.0, "handrailMin": 0.9, "handrailMax": 1.0,
            "gap": 0.1, "gapBelow": 0.1, "postSpacing": 1.5}),
    "uk-dwelling": ("UK Approved Document K (dwellings: 0.9 m stairs, 1.1 m from 0.6 m of fall)",
                    {"topLow": 0.9, "topHigh": 1.1, "fallThreshold": 0.6, "handrailMin": 0.9, "handrailMax": 1.0,
                     "gap": 0.1, "gapBelow": 0.1, "postSpacing": 1.5}),
    "us": ("US IBC (guards 42 in, handrails 34-38 in, 4 in sphere)",
           {"topLow": 1.0668, "topHigh": 1.0668, "fallThreshold": 0.0, "handrailMin": 0.8636, "handrailMax": 0.9652,
            "gap": 0.1016, "gapBelow": 0.1016, "postSpacing": 1.8288}),
    "fall": ("By height of fall (1.0 m, 1.1 m from 12 m of fall)",
             {"topLow": 1.0, "topHigh": 1.1, "fallThreshold": 12.0, "handrailMin": 0.9, "handrailMax": 1.0,
              "gap": 0.12, "gapBelow": 0.12, "postSpacing": 1.5}),
    "custom": ("Custom", None),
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
    ("balusterWidth", "Baluster width when it cannot be read", "L"),
    ("weightBaluster", "Weight of one baluster", "N"),
    ("weightPost", "Weight of one inner post", "N"),
    ("weightChange", "Weight of a change by one (pattern or division)", "N"),
]
FIELD_KINDS = {key: kind for key, _label, kind in LIMIT_FIELDS + SOLVER_FIELDS}
DEFAULTS = {**PRESETS["uk"][1], "fall": 0.0, "balusterWidth": 0.02, "weightBaluster": 1.0, "weightPost": 3.0,
            "weightChange": 2.0}
DEFAULT_WIDTH_PARAMETERS = "A"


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
    return {"length": round(length / count + LENGTH_MARGIN, 7)}


def plan_length(points: list[dict], arcs: list[dict], index: int) -> float:
    a, b = points[index], points[index + 1]
    chord = math.hypot(b["x"] - a["x"], b["y"] - a["y"])
    for arc in arcs or []:
        if {arc.get("begIndex"), arc.get("endIndex")} == {index, index + 1}:
            angle = abs(float(arc.get("arcAngle") or 0.0))
            if angle > EPSILON:
                return chord * (angle / 2) / math.sin(angle / 2)
    return chord


def measure(segment: dict, pattern: dict | None = None, baluster_distribution: dict | None = None) -> dict:
    """ What the segment's settings give: its patterns, the span between posts, the baluster spacing and gap, the
    heights. A changed pattern or baluster distribution can be given to predict the result of a change. """
    entry = segment["entry"]
    pattern = pattern or entry["distribution"]
    baluster_distribution = baluster_distribution or entry["balusterSet"]["distribution"]
    length = segment["length"]
    patterns, pattern_length = divisions(length, pattern)
    frame = entry["balusterSet"].get("frame") or {}
    begin, end = float(frame.get("beginOffset") or 0.0), float(frame.get("endOffset") or 0.0)
    has_posts = int(entry.get("innerPostCount") or 0) > 0
    has_balusters = int(entry.get("balusterSetCount") or 0) > 0
    span = pattern_length if has_posts else length
    result = {"patterns": patterns, "patternLength": pattern_length, "span": span, "hasPosts": has_posts,
              "hasBalusters": has_balusters, "begin": begin, "end": end, "balusterSpan": None, "divisions": None,
              "spacing": None, "gap": None}
    if has_balusters:
        baluster_span = pattern_length - begin - end
        result["balusterSpan"] = baluster_span
        if baluster_span > EPSILON:
            count, spacing = divisions(baluster_span, baluster_distribution)
            result.update(divisions=count, spacing=spacing, gap=spacing - segment["width"])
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
    if key == "gap":
        return value <= limits["gap"] + TOLERANCE
    if key == "span":
        return value <= limits["postSpacing"] + TOLERANCE
    return False


def check_segment(segment: dict, limits: dict, options: dict) -> list[dict]:
    """ One finding per check of the segment: item, now, limit (text), ok (True, False, or None: not checked). """
    findings = []
    offset = segment["verticalOffset"]
    top = segment["height"] + offset
    need = required_top(limits)
    findings.append({"item": "Top rail height", "key": "top", "now": top, "limit": f">= {need}",
                     "limitValue": need, "ok": top >= need - TOLERANCE})
    handrail = segment["handrailModel"]
    if options["handrail"]:
        if handrail and handrail.get("visible") and handrail.get("height") is not None:
            value = float(handrail["height"]) + offset
            findings.append({"item": "Handrail height", "key": "handrail", "now": value,
                             "limit": f"{limits['handrailMin']} to {limits['handrailMax']}",
                             "ok": limits["handrailMin"] - TOLERANCE <= value <= limits["handrailMax"] + TOLERANCE})
        else:
            findings.append({"item": "Handrail height", "key": "handrail", "now": None, "limit": "",
                             "ok": None, "note": "The segment shows no handrail: not checked."})
    rail = segment["railModel"]
    if options["bottomRail"] and rail and rail.get("visible"):
        if rail.get("relative"):
            findings.append({"item": "Gap below the bottom rail", "key": "rail", "now": None, "limit": "",
                             "ok": None, "note": "The rail's height is relative: not checked."})
        elif rail.get("height") is not None:
            value = float(rail["height"]) + offset
            findings.append({"item": "Gap below the bottom rail", "key": "rail", "now": value,
                             "limit": f"<= {limits['gapBelow']}", "ok": value <= limits["gapBelow"] + TOLERANCE})
    numbers = measure(segment)
    if numbers["hasBalusters"]:
        if numbers["gap"] is None:
            findings.append({"item": "Clear gap between balusters", "key": "gap", "now": None, "limit": "",
                             "ok": False, "note": "The pattern is shorter than its baluster set's offsets."})
        else:
            findings.append({"item": "Clear gap between balusters", "key": "gap", "now": numbers["gap"],
                             "limit": f"<= {limits['gap']}", "ok": numbers["gap"] <= limits["gap"] + TOLERANCE})
        widest_end = max(numbers["begin"], numbers["end"])
        if widest_end > limits["gap"] + TOLERANCE:
            findings.append({"item": "Baluster set end offset", "key": "ends", "now": widest_end,
                             "limit": f"<= {limits['gap']}", "ok": False,
                             "note": "The space at the ends of the baluster set comes from its begin and end offsets, "
                                     "which the script does not change: set them in the pattern's baluster set."})
    else:
        panel = segment["entry"].get("panel") or {}
        has_panel = int(segment["entry"].get("panelCount") or 0) > 0 and panel.get("visible", True)
        findings.append({"item": "Clear gap between balusters", "key": "gap", "now": None, "limit": "", "ok": None,
                         "note": "The pattern has panels, no balusters: not checked." if has_panel else
                                 "The pattern has no baluster set or panel: the infill is not checked."})
    findings.append({"item": "Distance between posts", "key": "span", "now": numbers["span"],
                     "limit": f"<= {limits['postSpacing']}", "ok": numbers["span"] <= limits["postSpacing"] + TOLERANCE})
    return findings


# ---- the solver ----------------------------------------------------------------------------------------------------

def counts_problem(segment: dict, limits: dict, weights: dict, pattern: dict | None = None) -> dict:
    """ The integer programme of one segment: the candidate pattern counts n with the least baluster divisions k each
    needs, and the cost terms. Without inner posts the pattern count stays as it is (more patterns add no post). """
    entry = segment["entry"]
    numbers = measure(segment)
    length = segment["length"]
    now_patterns = numbers["patterns"]
    has_posts, has_balusters = numbers["hasPosts"], numbers["hasBalusters"]
    posts_per_pattern = int(entry.get("innerPostCount") or 0)
    step = limits["gap"] + segment["width"]
    if has_posts:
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
        baluster_span = pattern_length - numbers["begin"] - numbers["end"]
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
        written = distribution_for(candidate["patterns"], segment["length"], entry["distribution"])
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
        height = nearest_height(top["now"], top["limitValue"], None) - offset
        if height <= 0:
            unsolved.append("The top rail cannot be set by the segment height: its vertical offset is above the "
                            "height asked for.")
        else:
            update["height"] = round(height, 4)
            changes.append(("Segment height", segment["height"], height))
    handrail = findings.get("handrail")
    if handrail and handrail["ok"] is False:
        height = nearest_height(handrail["now"], limits["handrailMin"], limits["handrailMax"]) - offset
        if height <= 0:
            unsolved.append("The handrail cannot be set to the range: the segment's vertical offset is above it.")
        else:
            update["handrailModel"] = {"height": round(height, 4)}
            changes.append(("Handrail height", float(segment["handrailModel"]["height"]), height))
    rail = findings.get("rail")
    if rail and rail["ok"] is False:
        height = nearest_height(rail["now"], None, limits["gapBelow"]) - offset
        if height <= 0:
            unsolved.append("The bottom rail cannot be lowered enough: the segment's vertical offset is higher "
                            "than the gap allowed.")
        else:
            update["railModel"] = {"height": round(height, 4)}
            changes.append(("Bottom rail height", float(segment["railModel"]["height"]), height))
    if "ends" in findings:
        unsolved.append(findings["ends"]["note"])

    numbers = measure(segment)
    pattern_failed = findings["span"]["ok"] is False or findings["gap"]["ok"] is False
    after = numbers
    if pattern_failed and findings["span"]["ok"] is False and not numbers["hasPosts"]:
        unsolved.append("The pattern has no inner posts, so the distance between the posts is the whole segment: "
                        "add inner posts to the pattern in Archicad.")
    if pattern_failed and not uniform:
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


def uniform_pattern(segments: list[dict], limits: dict) -> tuple[dict, list[str]]:
    """ For Archicad 29 and older, where every segment follows the pattern of segment 0: the best division by the post
    distance and by the baluster spacing, which gives each segment the fewest patterns and balusters that meet the
    limits, whatever its length. Only the distributions that some segment needs are changed. """
    first = segments[0]["entry"]
    change, rows = {}, []
    if any(measure(s)["hasPosts"] and measure(s)["span"] > limits["postSpacing"] + TOLERANCE for s in segments):
        change["distribution"] = {"type": "BestDivisionByLength", "length": round(limits["postSpacing"], 7)}
        rows.append(f"pattern: best division by {limits['postSpacing']:.3f} m")
    if any(measure(s)["gap"] is not None and measure(s)["gap"] > limits["gap"] + TOLERANCE for s in segments):
        width = max(s["width"] for s in segments)
        change["balusterSet"] = {"distribution": {"type": "BestDivisionByLength",
                                                  "length": round(limits["gap"] + width, 7)}}
        rows.append(f"balusters: best division by {limits['gap'] + width:.3f} m")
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
    by_name = {str(p.get("name", "")).lower(): p for p in parameters or []}
    for name in names:
        value = parse_number((by_name.get(name.lower()) or {}).get("value"))
        if value is not None and value > EPSILON:
            return value
    return None


def read_railings(elements: list[dict], width_names: list[str], fallback_width: float) -> list[dict]:
    """ The railings with their segments: length, slope, heights, handrail and rail models, the pattern entry, the
    baluster width (and where it came from) and the baluster counts Archicad made. """
    stories = get_story_names()
    details = get_details_of_elements(elements, ["elementId", "type", "id", "floorIndex", "details"])
    patterns = _results("GetRailingSegmentPatterns", {}, "railings", elements)
    railings = []
    for element, detail, pattern in zip(elements, details, patterns):
        data = (detail or {}).get("details") or {}
        if "error" in (detail or {}) or "error" in (pattern or {}) or not data.get("segments"):
            continue
        guid = element["elementId"]["guid"]
        railing = {"elementId": element["elementId"], "guid": guid,
                   "label": (detail.get("id") or "").strip() or guid[:8],
                   "story": stories.get(detail.get("floorIndex"), ""), "segments": []}
        points, nodes = data.get("referenceLine") or [], data.get("nodes") or []
        entries = {s["segmentIndex"]: s for s in pattern.get("segments", [])}
        for index, segment in enumerate(data["segments"]):
            if index + 1 >= len(points) or index not in entries:
                continue
            length = plan_length(points, data.get("referenceLineArcs") or [], index)
            rise = 0.0
            if index + 1 < len(nodes):
                rise = float(nodes[index + 1].get("elevation") or 0.0) - float(nodes[index].get("elevation") or 0.0)
            railing["segments"].append({
                "index": index, "length": length, "slope": math.degrees(math.atan2(rise, length)) if length else 0.0,
                "height": float(segment.get("height") or 0.0),
                "verticalOffset": float(segment.get("verticalOffset") or 0.0),
                "handrailModel": segment.get("handrailModel"), "railModel": segment.get("railModel"),
                "entry": entries[index]["entry"], "instances": entries[index].get("instances") or {},
                "width": fallback_width, "widthSource": "setting", "balusterCounts": []})
        if railing["segments"]:
            railings.append(railing)
    _read_balusters(railings, width_names)
    return railings


def _read_balusters(railings: list[dict], width_names: list[str]) -> None:
    """ The baluster counts of each segment's baluster sets, and the baluster width: from a placed baluster of the
    segment, else from its library part's default, else the setting stays. """
    set_owner = {}
    for railing in railings:
        for segment in railing["segments"]:
            for item in (segment["instances"].get("balusterSets") or []):
                set_owner[item["elementId"]["guid"]] = segment
    if set_owner:
        sets = [{"elementId": {"guid": guid}} for guid in set_owner]
        for item, detail in zip(sets, get_details_of_elements(sets, ["details"])):
            count = ((detail or {}).get("details") or {}).get("balusterCount")
            if count is not None:
                set_owner[item["elementId"]["guid"]]["balusterCounts"].append(int(count))
    if not width_names or not set_owner:
        return
    try:
        subelements = _results("GetSubelementsOfHierarchicalElements", {}, "subelements",
                               [{"elementId": r["elementId"]} for r in railings])
    except ArchicadError as e:
        print(f"The balusters could not be listed ({e}); their widths come from their library parts.")
        subelements = []
    balusters = [b for item in subelements for b in (item or {}).get("railingBalusters", [])]
    one_per_segment = {}
    for baluster, detail in zip(balusters, get_details_of_elements(balusters, ["details"]) if balusters else []):
        owner = (((detail or {}).get("details") or {}).get("ownerElementId") or {}).get("guid")
        segment = set_owner.get(owner)
        if segment is not None and id(segment) not in one_per_segment:
            one_per_segment[id(segment)] = (segment, baluster)
    if one_per_segment:
        pairs = list(one_per_segment.values())
        try:
            answers = _results("GetGDLParametersOfElements",
                               {"parameterNames": width_names, "includePossibleValues": False},
                               "gdlParametersOfElements", [{"elementId": b["elementId"]} for _s, b in pairs])
        except ArchicadError as e:
            print(f"The placed balusters could not be read ({e}); their widths come from their library parts.")
            answers = []
        for (segment, _b), answer in zip(pairs, answers):
            width = _width_from((answer or {}).get("parameters"), width_names)
            if width is not None:
                segment["width"], segment["widthSource"] = width, "placed baluster"
    by_part = {}
    for railing in railings:
        for segment in railing["segments"]:
            name = ((segment["entry"].get("baluster") or {}).get("libPart") or {}).get("name")
            if segment["widthSource"] == "setting" and name:
                by_part.setdefault(name, []).append(segment)
    if by_part:
        names = list(by_part)
        try:
            answers = run_tapir("GetGDLParametersOfLibraryParts", {
                "libraryParts": [{"libraryPartName": n} for n in names], "parameterNames": width_names,
            }).get("gdlParametersOfLibraryParts", [])
        except ArchicadError as e:
            print(f"The baluster library parts could not be read ({e}); the width of the window is used.")
            answers = []
        for name, answer in zip(names, answers):
            width = _width_from((answer or {}).get("parameters"), width_names)
            if width is not None:
                for segment in by_part[name]:
                    segment["width"], segment["widthSource"] = width, "library part default"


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
        self.preset = tk.StringVar(value=PRESETS["uk"][0])
        preset_box = ttk.Combobox(top, textvariable=self.preset, values=[p[0] for p in PRESETS.values()],
                                  state="readonly", width=56)
        preset_box.grid(row=0, column=7, columnspan=2, sticky="w")
        preset_box.bind("<<ComboboxSelected>>", lambda _e: self.window.guarded(self._apply_preset)())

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

        solver = ttk.LabelFrame(settings, text="Balusters and solver", padding=(10, 6))
        solver.grid(row=0, column=1, sticky="nsew", padx=(8, 0))
        for row, (key, label, kind) in enumerate(SOLVER_FIELDS):
            self._field(solver, row, key, label, kind)
        ttk.Label(solver, text="GDL parameters of the baluster width:").grid(row=len(SOLVER_FIELDS), column=0,
                                                                           sticky="w", pady=(2, 0))
        self.width_names = tk.StringVar(value=DEFAULT_WIDTH_PARAMETERS)
        ttk.Entry(solver, textvariable=self.width_names, width=18).grid(row=len(SOLVER_FIELDS), column=1,
                                                                       columnspan=2, sticky="w", pady=(2, 0))
        ttk.Label(solver, text="The first of these (comma separated) a baluster has is its width. The weights trade "
                               "material (balusters, posts) against changes to the current settings.",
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
                self.rows, self.railings, self.plans = [], [], {}
                self._show_rows()
                run_tapir("HighlightElements", {"elements": [], "highlightedColors": []})
                self.window.set_status("There are no railings to check: select railings in Archicad, or pick "
                                       "Current story or Whole project." if settings["scope"] == "selection"
                                       else "There are no railings here.", "warning")
                return False
            self.railings = read_railings(elements, settings["widthNames"], settings["limits"]["balusterWidth"])
            self.window.set_status("Solving...")
            self._plan(settings)
        self.checked_snapshot = json.dumps(self._settings_data(), sort_keys=True)
        self.applied = False
        self._show_rows()
        self._highlight()
        failing = sum(1 for p in self.plans.values() if p["failing"])
        solvable = sum(1 for p in self.plans.values() if p["update"]["segments"])
        if not failing:
            self.window.set_status(f"All {len(self.railings)} railing(s) meet the limits.", "ok")
        else:
            self.window.set_status(f"{failing} of {len(self.railings)} railing(s) fail; {solvable} can be changed "
                                   "(orange). Check the preview, then press Apply.", "warning")
        return True

    def _plan(self, settings: dict) -> None:
        """ The checks and the solution of every railing, as rows of the list and one ModifyRailings item each. """
        limits, weights, options = settings["limits"], settings["weights"], settings["options"]
        uniform = self._uniform_patterns()
        self.rows, self.plans = [], {}
        for railing in self.railings:
            plan = {"railing": railing, "failing": False, "update": {"elementId": railing["elementId"], "segments": []},
                    "rows": []}
            many = len(railing["segments"]) > 1 and uniform
            solutions = {}
            for segment in railing["segments"]:
                findings = check_segment(segment, limits, options)
                failed = [f for f in findings if f["ok"] is False]
                solution = solve_segment(segment, limits, weights, options, many) if failed else None
                solutions[segment["index"]] = (findings, solution)
                plan["failing"] = plan["failing"] or bool(failed)
            shared = {}
            if many and any(s and any(f["key"] in ("gap", "span") and f["ok"] is False for f in fs)
                            for fs, s in solutions.values()):
                shared, notes = uniform_pattern(railing["segments"], limits)
                if shared:
                    plan["sharedNotes"] = notes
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
            self.plans[railing["guid"]] = plan

    def _segment_rows(self, railing, segment, findings, solution, after, plan, shared, limits) -> None:
        """ The rows of one segment: its failing checks (with the value after the change), the checks a change
        moves, the settings to change, what cannot be solved, and, when it has any of those, its "not checked"
        notes and a line with its length, slope and baluster width. A passing segment that does not change gets none. """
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
        base = {"railing": railing, "segment": segment["index"]}
        rows, notes = [], []
        for finding in findings:
            key, now = finding["key"], finding["now"]
            if finding["ok"] is None:
                notes.append({**base, "kind": "note", "key": key, "item": finding["item"], "now": None, "limit": "",
                              "after": None, "status": "note", "result": finding.get("note", "")})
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
                             "result": f"Archicad {self.archicad_version or 29} gives every segment the pattern of "
                                       f"segment 1, which is set to: {note}."})
        if not rows:
            return
        balusters = segment["balusterCounts"]
        digits = UNITS[self.unit][2]
        notes.append({**base, "kind": "note", "key": "", "item": "Segment", "now": None, "limit": "", "after": None,
                      "status": "note",
                      "result": f"{segment['length'] / unit:.{digits}f} {self.unit} long, slope "
                                f"{segment['slope']:.1f}°, baluster width {segment['width'] / unit:.{max(1, digits)}f} "
                                f"{self.unit} ({segment['widthSource']})"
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
            self.summary.configure(text="Nothing to list: every checked railing meets the limits."
                                   if self.railings else "Press Check to check the railings.")
            return
        self.summary.configure(text=f"Lengths in {UNITS[self.unit][0].lower()}. Red fails and cannot be solved here, "
                                    "orange will change with Apply, blue is fixed and read back, grey is not checked. "
                                    "Segments count from 1. Double-click a row to select its railing.")

    def _highlight(self) -> None:
        colors = {}
        for guid, plan in self.plans.items():
            if plan.get("fixed"):
                colors[guid] = FIXED_COLOR
            elif any(r["status"] == "fail" for r in self.rows if r["railing"]["guid"] == guid):
                colors[guid] = FAIL_COLOR
            elif plan["failing"]:
                colors[guid] = FIX_COLOR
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
                "Each railing is read back afterwards; a railing with a value Archicad does not keep is put back and "
                "listed as refused.\n\n" + DISCLAIMER)):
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
            self._read_back(settings, plans, outcomes)
        self.applied = True
        self._show_rows()
        self._highlight()
        fixed = sum(1 for p in plans if p.get("fixed"))
        refused = sum(1 for p in plans if outcomes.get(p["railing"]["guid"]))
        rest = len(plans) - fixed - refused
        text = f"Fixed {fixed} of {len(plans)} railing(s) (blue)."
        if refused:
            text += f" {refused} refused by Archicad and put back."
        if rest:
            text += f" {rest} changed but still failing a limit (see the list)."
        self.window.set_status(text, "ok" if fixed == len(plans) else "warning")

    def _read_back(self, settings: dict, plans: list[dict], outcomes: dict) -> None:
        """ Reads the changed railings again and lists, per railing, what Archicad kept and what still fails. """
        limits, options = settings["limits"], settings["options"]
        elements = [{"elementId": p["railing"]["elementId"]} for p in plans]
        fresh = {r["guid"]: r for r in read_railings(elements, settings["widthNames"], limits["balusterWidth"])}
        kept_rows = [r for r in self.rows if r["railing"]["guid"] not in {p["railing"]["guid"] for p in plans}]
        new_rows = []
        for plan in plans:
            guid = plan["railing"]["guid"]
            railing = fresh.get(guid, plan["railing"])
            plan["railing"] = railing
            refused = outcomes.get(guid)
            if refused:
                new_rows.append({"railing": railing, "segment": None, "kind": "note", "key": "",
                                 "item": "Refused by Archicad", "now": None, "limit": "", "after": None,
                                 "status": "fail", "result": f"Put back as it was: {refused}"})
            still = 0
            for segment in railing["segments"]:
                for finding in check_segment(segment, limits, options):
                    if finding["ok"] is False:
                        still += 1
                        new_rows.append({"railing": railing, "segment": segment["index"], "kind": "check",
                                         "key": finding["key"], "item": finding["item"], "now": finding["now"],
                                         "limit": self._limit_text(finding["limit"]), "after": None,
                                         "status": "fail", "result": finding.get("note")
                                         or "Still fails after the change (read back)."})
            if not refused and not still:
                plan["fixed"] = True
                new_rows.append({"railing": railing, "segment": None, "kind": "note", "key": "", "item": "Railing",
                                 "now": None, "limit": "", "after": None, "status": "fixed",
                                 "result": "Fixed: read back, every checked limit is met."})
            print(f"{railing['label']}: " + (f"refused ({refused})" if refused else
                                             "fixed" if plan.get("fixed") else f"{still} check(s) still fail"))
        self.rows = kept_rows + new_rows

    # ---- the rest ----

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

def _test_segment(length: float, width: float, pattern: dict, balusters: dict, inner_posts: int = 1,
                  begin: float = 0.0, end: float = 0.0) -> dict:
    return {"index": 0, "length": length, "slope": 0.0, "height": 1.1, "verticalOffset": 0.0,
            "handrailModel": None, "railModel": None, "width": width, "widthSource": "test", "balusterCounts": [],
            "entry": {"distribution": pattern, "innerPostCount": inner_posts, "balusterSetCount": 1, "panelCount": 0,
                      "balusterSet": {"distribution": balusters,
                                      "frame": {"beginOffset": begin, "endOffset": end}}}}


def self_test() -> int:
    """ The worked example of the README, and the solver against trying every count on small segments. """
    import random

    failures = 0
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
