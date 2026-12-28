# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "modeling-geometry"
# archicad-versions = [30]
# min-tapir-version = "2.0.0"
# changes = "model"
# ///

"""
Wall Cladding Auto-Place

Places a cladding object (any library part that takes its length in A and its
height in ZZYZX) along the outer face of the selected walls, straight or curved.
Curved walls are covered with straight pieces. At corners the pieces are mitred
when the object has mitre parameters, otherwise they are butt-jointed. Windows
and doors become openings when the object has opening parameters, otherwise the
cladding is split around them. Running it again on the same walls replaces what
it placed there before.
"""

import json
import math
import sys
import tkinter as tk
import tkinter.font  # noqa: F401 - tk.font for the help window
from pathlib import Path
from tkinter import ttk

try:
    from utilities.archicad import ArchicadError, item_errors, run_tapir
    from utilities.ui import ScriptWindow, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

SCRIPT_NAME = "Wall Cladding Auto-Place"

# ---- settings (defaults of the window) ----
DEFAULT_PART = ""            # library part name, as in the Object Settings dialog
DEFAULT_THICKNESS = ""       # m; empty: measured from the object's 3D extent
DEFAULT_GAP = "0"            # m between the wall's outer face and the cladding
DEFAULT_SEGMENT = "1.0"      # m, the longest straight piece on a curved wall

# Optional mitre and opening parameters. When the library part has all four mitre
# parameters, corners are mitred: the mode parameters get MITRE_ON / MITRE_OFF and
# the angle parameters the corner angle (+ outer corner, - inner corner).
# The values below are those of the "Corrugated steel cladding panel" family the
# script was written for; change them to match your own object, or leave them:
# an object without these parameters is simply butt-jointed.
MITRE = {"modeStart": "cornerS", "angleStart": "angS", "modeEnd": "cornerE", "angleEnd": "angE"}
MITRE_ON = "마이터(각도)"     # the value of the mode parameter meaning "mitre at this angle"
MITRE_OFF = "없음"            # the value meaning "square end"
# Pieces that meet in line (a straight wall running on into a curved one, the cut beside a window): an object
# with the RUN parameter (Length) gets MITRE_JOIN at both ends, meaning "runs on into the next piece" (no end
# line, one shared stud), and in RUN the distance along the run from its first piece to the start of this one,
# so a ribbed or patterned object carries its pattern on from piece to piece.
MITRE_JOIN = "이어짐(선 없음)"
RUN = "runPos"
# Curved walls: an object with mitre parameters and these two bends itself along the whole wall: ARC["on"]
# (Boolean) turns bending on, ARC["radius"] (Length) is the radius of its face against the wall, + when
# the centre is on the wall side (a convex face), - otherwise; its length A is then measured along the curve.
# Any other object covers a curved wall with straight pieces.
ARC = {"on": "arcOn", "radius": "arcR"}
# Openings: op1On..op4On (Boolean) with op<n>X, op<n>Sill, op<n>W, op<n>H (Length),
# x measured from the start of the piece, sill from its bottom.
MAX_OPENINGS = 4

HELP = """\
1. Select the walls to clad on the floor plan.
2. Choose the cladding object, one of three ways:
   - select one placed object of it on the floor plan and press Use selected;
   - or select it together with the walls (it is used, not clad);
   - or type its name in Library part name, exactly as the Object Settings dialog shows it (the list keeps the last ones used).
3. Press Place. The script says what it will place and delete before it changes anything.

THE FIELDS
Use the settings of the selected object - the pieces get all the settings of the object chosen with Use selected or selected with the walls (its materials, pens, sub-frame and so on); only the length, height, mitre and openings are set for each piece. Off: the object's defaults.
Library part name - the object to place. Its length is A, its height ZZYZX; its origin is at the start of the piece, on the face touching the wall, at the bottom; it runs along +x and reaches out from the wall along +y.
Thickness - how far the object reaches out from the wall, in metres. Empty: the script places the object once at the origin, measures it and deletes it. Butt-jointed corners need it.
Gap from the wall face - space between the wall and the cladding (an air gap or a sub-frame), in metres.
Longest piece on curved walls - for an object that cannot bend, a curved wall is covered with straight pieces no longer than this, and short enough to stand off the curve by no more than 10 mm. An object that bends (see ARC at the top of the script) is placed as one object along each curved wall instead.
Clad the other side - tick it when the cladding comes out on the inside of the walls.

CORNERS AND OPENINGS
An object with the mitre parameters (see MITRE at the top of the script) is mitred at the corners. Any other object is butt-jointed: at an outer corner one piece covers the end of the other.
Where two pieces meet in line (a straight wall running on into a curved one, or the cut between windows), an object that also has the RUN parameter is told so (MITRE_JOIN): it draws no end line there, and its ribs or pattern run on from one piece to the next.
An object with the opening parameters op1On..op4On gets the windows and doors as openings. Any other object is split beside, below and above them.

WHICH SIDE IS OUTSIDE
Walls joined end to end are clad on one side all along, so the cladding does not jump from one face to the other at a joint. When they form a closed loop, that side is outside the loop. Otherwise it is the side that most of the run of walls (by length) faces away from the centre with. If it is the wrong side, select any wall of that run, tick Clad the other side and press Place: the whole run moves to the other side.

RUNNING IT AGAIN
Place on the same walls again: the objects this script placed there before are deleted and placed anew (after you change the walls, for example).
Remove placed: deletes what the script placed on the selected walls, or on every wall when no wall is selected. Objects placed by hand are never touched.
The list of placed objects is kept in Documents/Tapir/wall_cladding_auto_place.json, the last names used in wall_cladding_auto_place_settings.json next to it.

UNDO
The new objects are one undo step; deleting the old ones is another.

More: archicad-api.com/scripts/?s=wall-cladding-auto-place
"""

STATE_FILE = Path.home() / "Documents" / "Tapir" / "wall_cladding_auto_place.json"
SETTINGS_FILE = Path.home() / "Documents" / "Tapir" / "wall_cladding_auto_place_settings.json"
RECENT = 10  # library part names remembered in the list
TOL = 0.02  # m, walls whose ends are closer than this are taken as connected
MAX_BULGE = 0.01  # m, the most a straight piece may stand off a curved wall (more pieces when needed)


# ---- vectors ----

def sub(a, b): return (a[0] - b[0], a[1] - b[1])
def add(a, b): return (a[0] + b[0], a[1] + b[1])
def mul(a, k): return (a[0] * k, a[1] * k)
def dot(a, b): return a[0] * b[0] + a[1] * b[1]
def crs(a, b): return a[0] * b[1] - a[1] * b[0]
def dist(a, b): return math.hypot(a[0] - b[0], a[1] - b[1])
def left(a): return (-a[1], a[0])


def nrm(a):
    length = math.hypot(*a)
    return (a[0] / length, a[1] / length)


def dirof(piece): return nrm(sub(piece[1], piece[0]))


# ---- placed elements, remembered per wall ----

def state_load() -> dict:
    try:
        return json.loads(STATE_FILE.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}


def state_save(state: dict) -> None:
    STATE_FILE.parent.mkdir(parents=True, exist_ok=True)
    STATE_FILE.write_text(json.dumps(state, indent=1), encoding="utf-8")


def existing(guids: list[str]) -> list[str]:
    """ The guids that still exist in the project (the user may have deleted some). """
    if not guids:
        return []
    found = run_tapir("GetDetailsOfElements", {"elements": [{"elementId": {"guid": g}} for g in guids]})
    return [g for g, d in zip(guids, found.get("detailsOfElements", [])) if isinstance(d, dict) and "error" not in d]


def delete_placed(state: dict, wall_ids: list[str]) -> int:
    ids = []
    for w in wall_ids:
        ids += state.pop(w, [])
    ids = existing(ids)
    if ids:
        run_tapir("DeleteElements", {"elements": [{"elementId": {"guid": g}} for g in ids]})
    return len(ids)


# ---- the library part ----

# Parameters never copied from a sample object: the script sets them for each piece.
NOT_COPIED_TYPES = {"Title", "Separator"}


def settings_load() -> dict:
    try:
        return json.loads(SETTINGS_FILE.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}


def settings_save(settings: dict) -> None:
    SETTINGS_FILE.parent.mkdir(parents=True, exist_ok=True)
    SETTINGS_FILE.write_text(json.dumps(settings, indent=1, ensure_ascii=False), encoding="utf-8")


def selected_objects() -> list[tuple[dict, str]]:
    """ (element, library part name) of the selected objects. """
    elements = run_tapir("GetSelectedElements").get("elements", [])
    if not elements:
        return []
    details = run_tapir("GetDetailsOfElements", {"elements": elements})["detailsOfElements"]
    out = []
    for e, d in zip(elements, details):
        if d.get("type") != "Object":
            continue
        lp = d.get("details", {}).get("libPart") or d.get("details", {}).get("libraryPart") or {}
        name = lp.get("name") if isinstance(lp, dict) else lp
        if name:
            out.append((e, name))
    return out


def sample_parameters(element: dict) -> dict:
    """ The settings of a placed object, without those the script sets for each piece. """
    result = run_tapir("GetGDLParametersOfElements", {"elements": [element]})["gdlParametersOfElements"][0]
    skip = {"A", "ZZYZX"} | set(MITRE.values()) | set(ARC.values())
    out = {}
    for prm in result.get("parameters", []):
        name, value = prm["name"], prm.get("value")
        if (name in skip or prm.get("type") in NOT_COPIED_TYPES or name.lower().startswith("ac_")
                or (name.startswith("op") and name[2:3].isdigit()) or value is None or isinstance(value, list)):
            continue
        out[name] = value
    return out

def part_parameters(name: str) -> dict:
    try:
        result = run_tapir("GetGDLParametersOfLibraryParts", {"libraryParts": [{"libraryPartName": name}]})
        params = result["gdlParametersOfLibraryParts"][0]["parameters"]
    except (ArchicadError, KeyError, IndexError):
        raise ArchicadError(f"The library part '{name}' was not found in the loaded libraries.")
    return {p["name"]: p.get("value") for p in params}


def measure_thickness(name: str, floor: int, params: dict | None = None) -> float:
    """ Places the object once, reads how far it reaches out (+y), and deletes it again. """
    probe = {"libraryPartName": name, "floorIndex": floor, "coordinates": {"x": 0, "y": 0, "z": 0}, "angle": 0}
    if params:
        probe["parameters"] = [{"name": k, "value": v} for k, v in params.items()]
    created = run_tapir("CreateObjects", {"objectsData": [probe]})
    element = created["elements"][0]
    if "elementId" not in element:
        raise ArchicadError(f"Could not place '{name}' to measure it: {item_errors(created['elements'])}")
    try:
        boxes = run_tapir("Get3DBoundingBoxes", {"elements": [element]}).get("boundingBoxes3D", [])
        box = boxes[0].get("boundingBox3D", boxes[0]) if boxes else {}
        if "error" in box or "yMax" not in box:
            raise ArchicadError(f"Could not measure the thickness of '{name}' (it has no 3D body). "
                                "Type the thickness in metres.")
        return float(box["yMax"])
    finally:
        run_tapir("DeleteElements", {"elements": [element]})


# ---- walls ----

class Wall:
    pass


def read_walls(guids: list[str]) -> list[Wall]:
    details = run_tapir("GetDetailsOfElements",
                        {"elements": [{"elementId": {"guid": g}} for g in guids]})["detailsOfElements"]
    walls = []
    for g, e in zip(guids, details):
        if e.get("type") != "Wall":
            continue
        d = e["details"]
        w = Wall()
        w.id = g
        w.floor = e["floorIndex"]
        w.layer = e.get("layerIndex")
        w.b = (d["begCoordinate"]["x"], d["begCoordinate"]["y"])
        w.e = (d["endCoordinate"]["x"], d["endCoordinate"]["y"])
        w.arc = d.get("arcAngle", 0) or 0
        w.h = d["height"]
        w.bot = d.get("bottomOffset", 0)
        w.pts = [(q["x"], q["y"]) for poly in e.get("floorPlanPolygons", []) for q in poly["coordinates"]]
        w.t = d.get("begThickness", 0.2)
        if abs(w.arc) > 1e-6:
            chord = dist(w.b, w.e)
            w.R = chord / (2 * math.sin(abs(w.arc) / 2))
            h = w.R * math.cos(abs(w.arc) / 2)
            dd = nrm(sub(w.e, w.b))
            m = mul(add(w.b, w.e), 0.5)
            # arcAngle > 0 bulges to the right of the direction: the centre is on the left
            w.c = add(m, mul(left(dd), h if w.arc > 0 else -h))
        walls.append(w)
    return walls


def arc_points(w: Wall):
    """ Start angle and sweep of the reference line around the centre. arcAngle > 0 runs counter-clockwise
    (the centre is on the left); taking the sweep from it also settles a half circle, whose end points
    alone do not tell which way it bulges. """
    a0 = math.atan2(w.b[1] - w.c[1], w.b[0] - w.c[0])
    return a0, w.arc


def ref_poly(walls: list[Wall]):
    """ The reference lines as a closed polygon when the walls form a loop, else None. """
    if len(walls) < 3:
        return None
    segs = []
    for w in walls:
        if abs(w.arc) > 1e-6:
            a0, da = arc_points(w)
            segs.append([add(w.c, (w.R * math.cos(a0 + da * k / 16), w.R * math.sin(a0 + da * k / 16)))
                         for k in range(17)])
        else:
            segs.append([w.b, w.e])
    chain = segs.pop(0)
    while segs:
        for i, s in enumerate(segs):
            if dist(chain[-1], s[0]) < TOL:
                chain += s[1:]
                segs.pop(i)
                break
            if dist(chain[-1], s[-1]) < TOL:
                chain += s[::-1][1:]
                segs.pop(i)
                break
        else:
            return None
    return chain if dist(chain[0], chain[-1]) < TOL else None


def inside(p, poly) -> bool:
    c = False
    for i in range(len(poly) - 1):
        a, b = poly[i], poly[i + 1]
        if (a[1] > p[1]) != (b[1] > p[1]) and p[0] < a[0] + (p[1] - a[1]) * (b[0] - a[0]) / (b[1] - a[1]):
            c = not c
    return c


def guess_out_left(w: Wall, poly, centre) -> bool:
    """ Whether the outer face is on the left of the wall's own direction (start to end): outside the
    loop, or the side farther from centre. """
    if abs(w.arc) > 1e-6:
        a0, da = arc_points(w)
        rdir = (math.cos(a0 + da / 2), math.sin(a0 + da / 2))  # towards the middle of the arc
        bulge = add(w.c, mul(rdir, w.R))
        probe_out = add(bulge, mul(rdir, w.t + 0.05))
        probe_in = add(bulge, mul(rdir, -(w.t + 0.05)))
        away = (not inside(probe_out, poly)) if poly else dist(probe_out, centre) > dist(probe_in, centre)
        # arcAngle > 0 bulges to the right of the direction, so the convex face is the right one
        return away != (w.arc > 0)
    d = nrm(sub(w.e, w.b))
    n = left(d)
    m = mul(add(w.b, w.e), 0.5)
    s = [dot(sub(p, w.b), n) for p in w.pts] or [-w.t / 2, w.t / 2]
    po = add(m, mul(n, max(s) + 0.05))
    pi_ = add(m, mul(n, min(s) - 0.05))
    return (not inside(po, poly)) if poly else dist(po, centre) > dist(pi_, centre)


def set_face(w: Wall, out_left: bool) -> None:
    """ Sets up the outer face on the left (True) or right of the wall's own direction. """
    if abs(w.arc) > 1e-6:
        rs = [dist(p, w.c) for p in w.pts] or [w.R - w.t / 2, w.R + w.t / 2]
        w.kind = "arc"
        w.away = out_left != (w.arc > 0)  # the outer face is the convex one
        w.Rf = max(rs) if w.away else min(rs)
        return
    d = nrm(sub(w.e, w.b))
    n = left(d)
    s = [dot(sub(p, w.b), n) for p in w.pts] or [-w.t / 2, w.t / 2]
    off = max(s) if out_left else min(s)
    w.kind = "line"
    w.P = add(w.b, mul(n, off))             # a point on the outer face
    w.u = d if out_left else mul(d, -1)     # running direction: the outside is on the left
    w.ref0, w.ref1 = (w.b, w.e) if out_left else (w.e, w.b)
    ts = [dot(sub(p, w.P), w.u) for p in w.pts]
    w.t0, w.t1 = (min(ts), max(ts)) if ts else (dot(sub(w.ref0, w.P), w.u), dot(sub(w.ref1, w.P), w.u))


def wall_length(w: Wall) -> float:
    return w.R * abs(w.arc) if abs(w.arc) > 1e-6 else dist(w.b, w.e)


def choose_sides(ws: list[Wall], flips: set) -> None:
    """ Walls joined end to end are clad on the same side all along: one decision per chain of
    walls, by the length of wall that votes for each side, so a winding chain does not switch
    sides from one wall to the next. A chain with a selected wall in flips is clad on the other side. """
    seen = set()
    for root in ws:
        if root.id in seen:
            continue
        # walk the chain, giving each wall its direction along the chain (fwd: start to end)
        root.fwd = True
        chain, todo = [root], [root]
        seen.add(root.id)
        while todo:
            a = todo.pop()
            a_start, a_end = (a.b, a.e) if a.fwd else (a.e, a.b)
            for b in ws:
                if b.id in seen:
                    continue
                if dist(b.b, a_end) < TOL or dist(b.e, a_end) < TOL:
                    b.fwd = dist(b.b, a_end) < TOL          # b starts where a ends
                elif dist(b.b, a_start) < TOL or dist(b.e, a_start) < TOL:
                    b.fwd = dist(b.e, a_start) < TOL        # b ends where a starts
                else:
                    continue
                seen.add(b.id)
                chain.append(b)
                todo.append(b)
        poly = ref_poly(chain)
        ends = [p for w in chain for p in (w.b, w.e)]
        centre = (sum(p[0] for p in ends) / len(ends), sum(p[1] for p in ends) / len(ends))
        vote = 0.0
        for w in chain:
            left_of_chain = guess_out_left(w, poly, centre) == w.fwd
            vote += wall_length(w) * (1 if left_of_chain else -1)
        side = vote >= 0
        if any(w.id.upper() in flips for w in chain):
            side = not side
        for w in chain:
            set_face(w, side == w.fwd)


def arc_dir(w: Wall):
    """ Start angle, sweep and end points in the running direction (outside on the left). """
    a0, da = arc_points(w)
    a1 = a0 + da
    if (da > 0) == w.away:
        return a1, -da, w.e, w.b
    return a0, da, w.b, w.e


def face_end_pts(w: Wall):
    if w.kind == "line":
        return w.ref0, w.ref1
    _, _, r0, r1 = arc_dir(w)
    return r0, r1


def intersect(wa: Wall, wb: Wall, near):
    """ The intersection of two outer faces (line or circle) nearest to near. """
    def circ_line(c, r, P, u):
        f = sub(P, c)
        b = dot(f, u)
        disc = b * b - (dot(f, f) - r * r)
        if disc < 0:
            return []
        s = math.sqrt(disc)
        return [add(P, mul(u, -b + s)), add(P, mul(u, -b - s))]
    if wa.kind == "line" and wb.kind == "line":
        den = crs(wa.u, wb.u)
        if abs(den) < 1e-9:
            return None
        return add(wa.P, mul(wa.u, crs(sub(wb.P, wa.P), wb.u) / den))
    if wa.kind == "arc" and wb.kind == "arc":
        d = dist(wa.c, wb.c)
        if d < 1e-9:
            return None
        a = (wa.Rf ** 2 - wb.Rf ** 2 + d * d) / (2 * d)
        h2 = wa.Rf ** 2 - a * a
        if h2 < 0:
            return None
        ex = nrm(sub(wb.c, wa.c))
        m = add(wa.c, mul(ex, a))
        h = math.sqrt(h2)
        cands = [add(m, mul(left(ex), h)), add(m, mul(left(ex), -h))]
    else:
        ar, ln = (wa, wb) if wa.kind == "arc" else (wb, wa)
        cands = circ_line(ar.c, ar.Rf, ln.P, ln.u)
    return min(cands, key=lambda p: dist(p, near)) if cands else None


def face_pieces(w: Wall, seg: float):
    """ The outer face as straight pieces [(start, end)], up to the neighbours' outer faces. """
    if w.kind == "line":
        S = add(w.P, mul(w.u, w.t0))
        E = add(w.P, mul(w.u, w.t1))
        if w.prev is not None:
            S = intersect(w.prev, w, S) or S
        if w.next is not None:
            E = intersect(w, w.next, E) or E
        return [(S, E)]
    a0, da, _, _ = arc_dir(w)
    S = add(w.c, (w.Rf * math.cos(a0), w.Rf * math.sin(a0)))
    E = add(w.c, (w.Rf * math.cos(a0 + da), w.Rf * math.sin(a0 + da)))
    if w.prev is not None:
        S = intersect(w.prev, w, S) or S
    if w.next is not None:
        E = intersect(w, w.next, E) or E
    aS = math.atan2(S[1] - w.c[1], S[0] - w.c[0])
    aE = math.atan2(E[1] - w.c[1], E[0] - w.c[0])
    dd = (aE - aS + math.pi) % (2 * math.pi) - math.pi
    if abs(dd - da) > 1:
        dd += math.copysign(2 * math.pi, da)
    w.aS, w.dd = aS, dd
    if w.single:  # one bent object: its ends are the crossings with the neighbours' faces
        return [(S, E)]
    n = max(1, math.ceil(abs(dd) * w.Rf / seg))
    if w.Rf > MAX_BULGE:  # also short enough that a piece stands off the curve by no more than MAX_BULGE
        n = max(n, math.ceil(abs(dd) / (2 * math.acos(1 - MAX_BULGE / w.Rf)) - 1e-9))
    # convex face: pieces touch the arc from outside (do not cut into the wall); concave: chords
    rv = w.Rf / math.cos(abs(dd) / n / 2) if w.away else w.Rf
    vs = [add(w.c, (rv * math.cos(aS + dd * k / n), rv * math.sin(aS + dd * k / n))) for k in range(n + 1)]
    return list(zip(vs[:-1], vs[1:]))


# ---- windows and doors ----

def read_openings(walls: list[Wall], levels: dict) -> dict:
    """ Windows and doors per wall: centre offset, width, height and bottom above the wall bottom.
    The bottom is read from the opening's 3D box: the sill height in its details is measured in
    different ways depending on its anchor, its story link and the floor build-up. """
    out = {w.id: [] for w in walls}
    by_id = {w.id: w for w in walls}
    for typ in ("Window", "Door"):
        elements = run_tapir("GetElementsByType", {"elementType": typ}).get("elements", [])
        if not elements:
            continue
        details = run_tapir("GetDetailsOfElements", {"elements": elements})["detailsOfElements"]
        mine = [(el, d.get("details", {})) for el, d in zip(elements, details)
                if d.get("details", {}).get("ownerElementId", {}).get("guid") in out]
        if not mine:
            continue
        boxes = run_tapir("Get3DBoundingBoxes", {"elements": [el for el, _ in mine]}).get("boundingBoxes3D", [])
        for (el, d), box in zip(mine, boxes):
            w = by_id[d["ownerElementId"]["guid"]]
            H = d["height"]
            box = box.get("boundingBox3D", box)
            if "zMin" in box:
                z0 = box["zMin"] - (levels.get(w.floor, 0) + w.bot)
            else:
                z0 = d.get("sillHeight", 0)
            z0 = max(0.0, z0)
            if typ == "Door" and z0 < 0.3:  # a door raised by the floor build-up: open down to the wall bottom
                H += z0
                z0 = 0.0
            out[w.id].append({"off": d["centerOffset"], "W": d["width"], "H": H, "z": z0})
    return out


def opening_point(w: Wall, off: float):
    """ The point at centerOffset along the reference line. """
    if abs(w.arc) < 1e-6:
        return add(w.b, mul(nrm(sub(w.e, w.b)), off))
    a0, da = arc_points(w)
    a = a0 + math.copysign(off / w.R, da)
    return add(w.c, (w.R * math.cos(a), w.R * math.sin(a)))


# ---- pieces ----

def corner_angle(ua, ub) -> float:
    """ Bend from a to b in degrees: + outer (convex) corner, - inner (concave) corner. """
    ang = math.atan2(crs(ua, ub), dot(ua, ub))
    return 0.0 if abs(ang) < 1e-4 else -math.degrees(ang)


def butt_ext(ua, ub, thick: float):
    """ Butt joint: (extension of the end of a, extension of the start of b). """
    d = corner_angle(ua, ub)
    if abs(d) < 1e-6:
        return 0.0, 0.0
    if abs(d) < 45:  # slight bend (a curved wall in pieces): both reach the outer corner
        e = thick * math.tan(math.radians(d) / 2)
        return e, e
    return (thick if d > 0 else -thick), 0.0  # outer corner: a covers b; inner corner: a stops short


def tangent(w: Wall, a: float):
    """ Running direction of a bent object at the angle a around the centre. """
    s = 1 if w.dd > 0 else -1
    return (-math.sin(a) * s, math.cos(a) * s)


def dir_in(w: Wall):
    return tangent(w, w.aS) if w.single else dirof(w.pieces[0])


def dir_out(w: Wall):
    return tangent(w, w.aS + w.dd) if w.single else dirof(w.pieces[-1])


def end_values(w: Wall, n: int, fn):
    """ Per piece (start, end) values from fn(direction a, direction b) at each joint. """
    ex_s, ex_e = [0.0] * n, [0.0] * n
    for k in range(n - 1):
        a, b = fn(dirof(w.pieces[k]), dirof(w.pieces[k + 1]))
        ex_e[k] += a
        ex_s[k + 1] += b
    if w.next is not None:
        ex_e[-1] += fn(dir_out(w), dir_in(w.next))[0]
    if w.prev is not None:
        ex_s[0] += fn(dir_out(w.prev), dir_in(w))[1]
    return ex_s, ex_e


def mitre_params(eS: float, eE: float, jS: bool = False, jE: bool = False) -> dict:
    """ jS / jE: that end meets another piece (used only when it meets it in line). """
    return {MITRE["modeStart"]: MITRE_ON if abs(eS) > 0.01 else MITRE_JOIN if jS else MITRE_OFF,
            MITRE["modeEnd"]: MITRE_ON if abs(eE) > 0.01 else MITRE_JOIN if jE else MITRE_OFF,
            MITRE["angleStart"]: round(math.radians(eS), 6),  # Angle parameters are radians
            MITRE["angleEnd"]: round(math.radians(eE), 6)}


def opening_params(sub_ops: list) -> dict:
    prm = {}
    for j in range(1, MAX_OPENINGS + 1):
        prm[f"op{j}On"] = False
    for j, o in enumerate(sub_ops[:MAX_OPENINGS], 1):
        prm.update({f"op{j}On": True, f"op{j}X": round(o["x"], 6), f"op{j}Sill": round(o["z"], 6),
                    f"op{j}W": o["W"], f"op{j}H": o["H"]})
    return prm


def opening_cuts(mine: list, length: float) -> list:
    """ More openings than the object takes: cut between them. """
    cuts, count = [0.0], 0
    for j, o in enumerate(mine):
        if count == MAX_OPENINGS:
            cuts.append((mine[j - 1]["x"] + mine[j - 1]["W"] + o["x"]) / 2)
            count = 0
        count += 1
    cuts.append(length)
    return cuts


def build_arc(w: Wall, ops: list, cfg: dict, out: list) -> None:
    """ Objects that bend (ARC parameters): one object along the whole curved wall, corners mitred. """
    ang_s, ang_e = end_values(w, 1, lambda ua, ub: (corner_angle(ua, ub), corner_angle(ua, ub)))
    S = w.pieces[0][0]
    t0 = tangent(w, w.aS)
    centre_right = crs(t0, sub(w.c, S)) < 0           # convex face: the centre is on the right
    R = w.Rf + (cfg["gap"] if centre_right else -cfg["gap"])
    length = R * abs(w.dd)
    mine = []
    if cfg["ops"]:
        for o in ops:
            p = opening_point(w, o["off"])
            a = math.atan2(p[1] - w.c[1], p[0] - w.c[0])
            t = (a - w.aS) * (1 if w.dd > 0 else -1) % (2 * math.pi)  # angle from the start, running way
            if t > abs(w.dd) + math.pi:  # just before the start
                t -= 2 * math.pi
            s = t * R
            if -o["W"] / 2 < s < length + o["W"] / 2:
                mine.append({"x": s - o["W"] / 2, "W": o["W"], "z": o["z"], "H": o["H"]})
    mine.sort(key=lambda o: o["x"])
    cuts = opening_cuts(mine, length)
    for m in range(len(cuts) - 1):
        x0, x1 = cuts[m], cuts[m + 1]
        a = w.aS + math.copysign(x0 / R, w.dd)
        P0 = add(w.c, (R * math.cos(a), R * math.sin(a)))
        u = tangent(w, a)
        prm = dict(cfg["params"])
        prm.update({"A": round(x1 - x0, 6), "ZZYZX": w.h, ARC["on"]: True,
                    ARC["radius"]: round(R if centre_right else -R, 6)})
        last = m == len(cuts) - 2
        prm.update(mitre_params(ang_s[0] if m == 0 else 0.0, ang_e[0] if last else 0.0,
                                cfg["run"] and (m > 0 or w.prev is not None),
                                cfg["run"] and (not last or w.next is not None)))
        if cfg["ops"]:
            prm.update(opening_params([dict(o, x=o["x"] - x0) for o in mine if x0 <= o["x"] + o["W"] / 2 < x1]))
        out.append({"wall": w.id, "layer": w.layer, "x": P0[0], "y": P0[1], "z": w.z0, "floor": w.floor,
                    "ang": math.atan2(u[1], u[0]), "params": prm})


def build_mitred(w: Wall, ops: list, cfg: dict, out: list) -> None:
    """ Objects with mitre parameters: one object per piece, corners mitred. """
    n = len(w.pieces)
    ang_s, ang_e = end_values(w, n, lambda ua, ub: (corner_angle(ua, ub), corner_angle(ua, ub)))
    for k, (S, E) in enumerate(w.pieces):
        u = dirof((S, E))
        L = dist(S, E)
        mine = []
        if cfg["ops"]:
            for o in ops:
                t = dot(sub(opening_point(w, o["off"]), S), u)
                if -o["W"] / 2 < t < L + o["W"] / 2 and (n == 1 or 0 <= t < L or (k == n - 1 and t >= L)):
                    mine.append({"x": t - o["W"] / 2, "W": o["W"], "z": o["z"], "H": o["H"]})
        mine.sort(key=lambda o: o["x"])
        cuts = opening_cuts(mine, L)
        for m in range(len(cuts) - 1):
            x0, x1 = cuts[m], cuts[m + 1]
            prm = dict(cfg["params"])
            prm.update({"A": round(x1 - x0, 6), "ZZYZX": w.h})
            if cfg["arc"]:
                prm[ARC["on"]] = False
            last = m == len(cuts) - 2
            prm.update(mitre_params(ang_s[k] if m == 0 else 0.0, ang_e[k] if last else 0.0,
                                    cfg["run"] and (m > 0 or k > 0 or w.prev is not None),
                                    cfg["run"] and (not last or k < n - 1 or w.next is not None)))
            if cfg["ops"]:
                prm.update(opening_params([dict(o, x=o["x"] - x0) for o in mine if x0 <= o["x"] + o["W"] / 2 < x1]))
            P0 = add(add(S, mul(u, x0)), mul(left(u), cfg["gap"]))
            out.append({"wall": w.id, "layer": w.layer, "x": P0[0], "y": P0[1], "z": w.z0, "floor": w.floor,
                        "ang": math.atan2(u[1], u[0]), "params": prm})


def build_butt(w: Wall, ops: list, cfg: dict, out: list) -> None:
    """ Plain objects: butt-jointed corners, split around windows and doors. """
    n = len(w.pieces)
    ex_s, ex_e = end_values(w, n, lambda ua, ub: butt_ext(ua, ub, cfg["thick"]))
    H = w.h
    for k, (S, E) in enumerate(w.pieces):
        u = dirof((S, E))
        L = dist(S, E)
        x0, x1 = -ex_s[k], L + ex_e[k]
        holes = []
        for o in ops:
            t = dot(sub(opening_point(w, o["off"]), S), u)
            a, b = t - o["W"] / 2, t + o["W"] / 2
            if b > x0 + 1e-4 and a < x1 - 1e-4:
                holes.append((max(a, x0), min(b, x1), max(0.0, o["z"]), min(H, o["z"] + o["H"])))
        xs = sorted({x0, x1} | {h[0] for h in holes} | {h[1] for h in holes})
        boxes = []
        for xa, xb in zip(xs[:-1], xs[1:]):
            if xb - xa < 0.005:
                continue
            xm = (xa + xb) / 2
            z = 0.0
            for za, zb in sorted((h[2], h[3]) for h in holes if h[0] <= xm <= h[1]):
                if za - z > 0.005:
                    boxes.append([xa, xb, z, za])
                z = max(z, zb)
            if H - z > 0.005:
                boxes.append([xa, xb, z, H])
        # neighbouring boxes of the same height range become one object
        boxes.sort(key=lambda b: (round(b[2], 4), round(b[3], 4), b[0]))
        merged = []
        for b in boxes:
            last = merged[-1] if merged else None
            if last and abs(last[2] - b[2]) < 1e-4 and abs(last[3] - b[3]) < 1e-4 and abs(last[1] - b[0]) < 1e-4:
                last[1] = b[1]
            else:
                merged.append(b)
        for xa, xb, za, zb in merged:
            prm = dict(cfg["params"])
            prm.update({"A": round(xb - xa, 6), "ZZYZX": round(zb - za, 6)})
            P0 = add(add(S, mul(u, xa)), mul(left(u), cfg["gap"]))
            out.append({"wall": w.id, "layer": w.layer, "x": P0[0], "y": P0[1], "z": w.z0 + za, "floor": w.floor,
                        "ang": math.atan2(u[1], u[0]), "params": prm})


def plan(walls: list[Wall], cfg: dict, flips: set) -> list[dict]:
    levels = {s["index"]: s["level"] for s in run_tapir("GetStories")["stories"]}
    for w in walls:
        # CreateObjects takes z as an absolute height: the story level plus the wall's bottom offset
        w.z0 = levels.get(w.floor, 0) + w.bot
    placed = []
    for floor in sorted({w.floor for w in walls}):
        ws = [w for w in walls if w.floor == floor]
        choose_sides(ws, flips)
        for w in ws:
            w.prev = w.next = None
            w.single = cfg["arc"] and w.kind == "arc"
        for a in ws:
            for b in ws:
                if a is not b and dist(face_end_pts(a)[1], face_end_pts(b)[0]) < TOL:
                    a.next, b.prev = b, a
        ops = read_openings(ws, levels)
        for w in ws:
            w.pieces = face_pieces(w, cfg["seg"])
        # where two walls meet, both pieces end at the crossing of their lines
        for w in ws:
            if w.next is None or w.single or w.next.single:  # a bent object already ends on the crossing
                continue
            (a0, a1), (b0, b1) = w.pieces[-1], w.next.pieces[0]
            ua, ub = dirof((a0, a1)), dirof((b0, b1))
            den = crs(ua, ub)
            if abs(den) < 1e-6:  # (nearly) in line: meet halfway
                if dist(a1, b0) < 0.05:
                    P = mul(add(a1, b0), 0.5)
                    w.pieces[-1] = (a0, P)
                    w.next.pieces[0] = (P, b1)
                continue
            P = add(a0, mul(ua, crs(sub(b0, a0), ub) / den))
            if dist(P, a1) >= 1.0 and dist(a1, b0) < 0.05:  # almost in line: meet halfway
                P = mul(add(a1, b0), 0.5)
            if dist(P, a1) < 1.0:
                w.pieces[-1] = (a0, P)
                w.next.pieces[0] = (P, b1)
        for w in ws:
            build = build_arc if w.single else build_mitred if cfg["mitre"] else build_butt
            build(w, ops[w.id], cfg, placed)
        if cfg["run"]:
            run_positions(ws, placed)
    return placed


def run_positions(ws: list[Wall], placed: list[dict]) -> None:
    """ RUN of each piece: its distance from the first piece of its run of pieces joined in line. """
    mine = {w.id: [p for p in placed if p["wall"] == w.id] for w in ws}
    ends, busy = {}, set()

    def end_of(w):  # where the run stands at the end of the wall w
        if w.id in ends:
            return ends[w.id]
        busy.add(w.id)
        pos = 0.0
        for i, p in enumerate(mine[w.id]):
            if p["params"][MITRE["modeStart"]] != MITRE_JOIN:
                pos = 0.0
            elif i == 0:
                pos = end_of(w.prev) if w.prev is not None and w.prev.id not in busy and w.prev.id in mine else 0.0
            p["params"][RUN] = round(pos, 6)
            pos += p["params"]["A"]
        ends[w.id] = pos
        return pos

    for w in ws:
        end_of(w)


# ---- the window ----

def selected_walls() -> list[str]:
    elements = run_tapir("GetSelectedElements").get("elements", [])
    if not elements:
        return []
    details = run_tapir("GetDetailsOfElements", {"elements": elements})["detailsOfElements"]
    return [e["elementId"]["guid"] for e, d in zip(elements, details) if d.get("type") == "Wall"]


def number(text: str, name: str, allow_empty: bool = False):
    text = text.strip().replace(",", ".")
    if not text and allow_empty:
        return None
    try:
        return float(text)
    except ValueError:
        raise ArchicadError(f"{name}: '{text}' is not a number (metres).")


def main() -> None:
    require_archicad(SCRIPT_NAME)
    win = ScriptWindow(SCRIPT_NAME, "Places a cladding object along the outer face of the selected walls. "
                                    "Lengths are in metres. Select the walls first.")
    body = win.body
    body.columnconfigure(1, weight=1)
    fields = {}
    settings = settings_load()
    recent = [n for n in settings.get("recent", []) if isinstance(n, str)]
    sample = {"element": None, "name": "", "params": {}}

    ttk.Label(body, text="Library part name").grid(row=0, column=0, sticky="w", pady=3, padx=(0, 10))
    fields["part"] = tk.StringVar(value=DEFAULT_PART or (recent[0] if recent else ""))
    combo = ttk.Combobox(body, textvariable=fields["part"], values=recent)
    combo.grid(row=0, column=1, sticky="ew", pady=3)

    def use_selected():
        objects = selected_objects()
        names = sorted({n for _, n in objects})
        if not names:
            win.set_status("Select one placed object of the cladding, then press Use selected.", "error")
            return
        if len(names) > 1:
            win.set_status("More than one kind of object is selected: " + ", ".join(names), "error")
            return
        take_sample(objects[0][0], names[0])
        win.set_status(f"'{names[0]}' with the settings of the selected object. Now select the walls and press "
                       "Place.", "success")

    def take_sample(element, name):
        sample.update(element=element, name=name, params=sample_parameters(element))
        fields["part"].set(name)

    ttk.Button(body, text="Use selected", command=win.guarded(use_selected)).grid(row=0, column=2, padx=(6, 0))
    rows = [("thick", "Thickness (empty: measured)", DEFAULT_THICKNESS),
            ("gap", "Gap from the wall face", DEFAULT_GAP),
            ("seg", "Longest piece on curved walls", DEFAULT_SEGMENT)]
    for r, (key, label, value) in enumerate(rows, start=1):
        ttk.Label(body, text=label).grid(row=r, column=0, sticky="w", pady=3, padx=(0, 10))
        var = tk.StringVar(value=value)
        ttk.Entry(body, textvariable=var).grid(row=r, column=1, columnspan=2, sticky="ew", pady=3)
        fields[key] = var
    copy_var = tk.BooleanVar(value=True)
    ttk.Checkbutton(body, text="Use the settings of the selected object (from Use selected, or selected with the "
                    "walls)", variable=copy_var).grid(row=len(rows) + 1, column=0, columnspan=3, sticky="w",
                                                      pady=(8, 0))
    flip_var = tk.BooleanVar(value=False)
    ttk.Checkbutton(body, text="Clad the other side of the selected walls (when the outside is guessed wrong)",
                    variable=flip_var).grid(row=len(rows) + 2, column=0, columnspan=3, sticky="w", pady=(4, 0))

    def place():
        part = fields["part"].get().strip()
        objects = selected_objects()
        names = sorted({n for _, n in objects})
        if len(names) == 1 and (not part or part == names[0]):
            take_sample(objects[0][0], names[0])  # an object selected with the walls is the sample
            part = names[0]
        if not part:
            win.set_status("Type the name of the library part, or select one placed object of it with the walls.",
                           "error")
            return
        params = sample["params"] if copy_var.get() and sample["name"] == part else {}
        guids = selected_walls()
        if not guids:
            win.set_status("No wall is selected. Select the walls to clad, then press Place.", "error")
            return
        gap = number(fields["gap"].get(), "Gap")
        seg = number(fields["seg"].get(), "Longest piece")
        if seg <= 0.05:
            raise ArchicadError("The longest piece on curved walls must be more than 0.05 m.")
        thick = number(fields["thick"].get(), "Thickness", allow_empty=True)
        with win.busy("Reading the walls..."):
            info = part_parameters(part)
            walls = read_walls(guids)
            if thick is None:
                thick = measure_thickness(part, walls[0].floor, params)
            cfg = {"params": params, "gap": gap, "seg": seg, "thick": thick,
                   "mitre": all(p in info for p in MITRE.values()),
                   "ops": all(f"op1{s}" in info for s in ("On", "X", "Sill", "W", "H"))}
            cfg["arc"] = cfg["mitre"] and all(p in info for p in ARC.values())
            cfg["run"] = cfg["mitre"] and RUN in info
            pieces = plan(walls, cfg, set(guids) if flip_var.get() else set())
        state = state_load()
        before = len(existing([g for w in guids for g in state.get(w, [])]))
        message = (f"Place {len(pieces)} '{part}' objects on {len(walls)} walls "
                   f"({thick * 1000:.0f} mm thick, corners {'mitred' if cfg['mitre'] else 'butt-jointed'}"
                   f"{', with the settings of the selected object' if params else ''})")
        message += f", and delete the {before} objects this script placed on them before?" if before else "?"
        if not win.ask_ok_cancel(SCRIPT_NAME, message):
            win.set_status("Nothing changed.")
            return
        with win.busy("Placing..."):
            removed = delete_placed(state, guids)
            objects = [{"libraryPartName": part, "coordinates": {"x": p["x"], "y": p["y"], "z": p["z"]},
                        "angle": p["ang"], "floorIndex": p["floor"],
                        "parameters": [{"name": k, "value": v} for k, v in p["params"].items()],
                        **({"layerIndex": p["layer"]} if p["layer"] else {})} for p in pieces]
            result = run_tapir("CreateObjects", {"objectsData": objects})["elements"]
            for p, r in zip(pieces, result):
                if "elementId" in r:
                    state.setdefault(p["wall"], []).append(r["elementId"]["guid"])
            state_save(state)
            settings["recent"] = ([part] + [n for n in recent if n != part])[:RECENT]
            recent[:] = settings["recent"]
            settings_save(settings)
            combo.configure(values=recent)
        made = sum(1 for r in result if "elementId" in r)
        errors = item_errors(result)
        text = f"Placed {made} of {len(pieces)} objects on {len(walls)} walls" + (f", deleted {removed} old ones." if removed else ".")
        win.set_status(text + (f" First error: {errors[0]}" if errors else ""), "error" if errors else "success")

    def remove():
        state = state_load()
        guids = selected_walls()
        scope = guids if guids else list(state.keys())
        count = len(existing([g for w in scope for g in state.get(w, [])]))
        if not count:
            win.set_status("This script has placed nothing on " + ("the selected walls." if guids else "any wall."))
            return
        where = "the selected walls" if guids else "all walls"
        if not win.ask_ok_cancel(SCRIPT_NAME, f"Delete the {count} objects this script placed on {where}?"):
            win.set_status("Nothing changed.")
            return
        with win.busy("Deleting..."):
            removed = delete_placed(state, scope)
            state_save(state)
        win.set_status(f"Deleted {removed} objects.", "success")

    def show_help():
        if getattr(show_help, "window", None) is not None and show_help.window.winfo_exists():
            show_help.window.lift()
            return
        top = tk.Toplevel(win.root)
        show_help.window = top
        top.title(f"{SCRIPT_NAME} - Help")
        top.transient(win.root)
        top.attributes("-topmost", win.keep_on_top.get())
        top.columnconfigure(0, weight=1)
        top.rowconfigure(0, weight=1)
        family = tk.font.nametofont("TkDefaultFont").actual("family")
        text = tk.Text(top, wrap="word", width=80, height=28, padx=14, pady=10, relief="flat",
                       font=(family, 10), spacing1=1, spacing3=1)
        bar = ttk.Scrollbar(top, orient="vertical", command=text.yview)
        text.configure(yscrollcommand=bar.set)
        text.grid(row=0, column=0, sticky="nsew")
        bar.grid(row=0, column=1, sticky="ns")
        text.tag_configure("head", font=(family, 10, "bold"),
                           spacing1=8, spacing3=2)
        for line in HELP.splitlines():
            text.insert("end", line + "\n", "head" if line.isupper() and line.strip() else ())
        text.configure(state="disabled")  # read-only, but the text can still be selected and copied
        ttk.Button(top, text="Close", command=top.destroy).grid(row=1, column=0, columnspan=2, sticky="e",
                                                                padx=12, pady=8)
        top.bind("<Escape>", lambda _e: top.destroy())

    win.add_button("Help", show_help)
    win.add_button("Remove placed", remove)
    win.add_button("Place", place, primary=True)
    win.run()


if __name__ == "__main__":
    main()
