# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "modeling-geometry"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "2.0.1"
# changes = "model"
# ///

"""
Story Level, Keep Model

Changes the level of one story (for example a basement from -3.00 to -3.10) and keeps the
whole 3D model exactly where it was. Archicad moves the elements of a story with its level;
this script moves them back, and keeps the tops of the walls, columns, zones and stairs that
are linked to a story where they were.

How it works:
1. It lists the 3D elements of the project and works out which of them Archicad would move,
   and which top links would move their top. Nothing changes until you confirm.
2. Hidden and locked layers are shown and unlocked for the time of the change, and set back
   as they were at the end, also when something fails.
3. The top-linked walls, columns, zones and stairs whose top would move are unlinked first
   (with their current height), the story level is changed (ModifyStory), the elements of
   the story are moved back by the difference, and the top links are set again with a
   topOffset that keeps the top where it was.
4. Doors, windows, skylights and openings are compared with their 3D position before the
   change, and the ones that moved are moved back.

Original by sta.arch (Discord), shared in #share-a-script under the MIT licence.
"""

import sys
import tkinter as tk
from dataclasses import dataclass, field
from tkinter import ttk

try:
    from utilities.archicad import ArchicadError, batched, get_details_of_elements, get_elements, item_errors, run_tapir
    from utilities.ui import ScriptWindow, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

SCRIPT_NAME = "Story Level, Keep Model"

# 3D element types that move with their home story and are moved back.
MOVED_TYPES = [
    "Wall", "Column", "Beam", "Slab", "Roof", "Shell", "Morph", "Object", "Lamp",
    "Stair", "Railing", "CurtainWall", "Zone", "Mesh",
]
# Elements placed in another element: they move with it, so they are only checked afterwards
# (3D position before and after) and moved back when they moved.
OPENING_TYPES = ["Door", "Window", "Skylight", "Opening"]

# The Tapir commands that set the top link of an element type, with their list key.
MODIFY_COMMANDS = {
    "Wall": ("ModifyWalls", "wallsWithDetails"),
    "Column": ("ModifyColumns", "columnsWithDetails"),
    "Zone": ("ModifyZones", "zonesWithDetails"),
    "Stair": ("ModifyStairs", "stairsWithDetails"),
}

LEVEL_TOLERANCE = 0.0001   # metres; ModifyStory treats closer levels as the same
ZERO = 1e-6                # metres
MATCH_TOLERANCE = 0.001    # metres: a stair top or an opening closer than this counts as unchanged
UNITS = {"m": 1.0, "cm": 0.01, "mm": 0.001, "ft": 0.3048, "in": 0.0254}


@dataclass
class Story:
    index: int
    name: str
    level: float


@dataclass
class Plan:
    story: Story
    new_level: float
    moved: list[str] = field(default_factory=list)                    # guids moved back by -dz
    unlink: dict[str, list[dict]] = field(default_factory=dict)        # per type: items that unlink the top
    relink: dict[str, list[dict]] = field(default_factory=dict)        # per type: items that link it again
    restore_links: dict[str, list[dict]] = field(default_factory=dict) # per type: the links as they were
    openings: list[str] = field(default_factory=list)
    hotlinked: int = 0

    @property
    def dz(self) -> float:
        return self.new_level - self.story.level

    def link_count(self) -> int:
        return sum(len(items) for items in self.unlink.values())


# ---- reading ----

def read_stories() -> list[Story]:
    stories = run_tapir("GetStories").get("stories", [])
    return sorted((Story(int(s["index"]), s.get("name") or "", float(s["level"])) for s in stories),
                  key=lambda s: s.index)


def floor_plan_is_current() -> bool:
    return run_tapir("GetCurrentWindowType").get("currentWindowType") == "FloorPlan"


def guids_of_types(types: list[str]) -> list[str]:
    guids = [e["elementId"]["guid"] for e in get_elements("project", types)]
    return list(dict.fromkeys(guids))


def element_id(guid: str) -> dict:
    return {"elementId": {"guid": guid}}


def z_bounds(guids: list[str]) -> dict[str, tuple[float, float]]:
    """ zMin and zMax of each element that has a 3D bounding box. """
    bounds = {}
    for chunk in batched(guids):
        boxes = run_tapir("Get3DBoundingBoxes", {"elements": [element_id(g) for g in chunk]}).get("boundingBoxes3D", [])
        for guid, item in zip(chunk, boxes):
            box = item.get("boundingBox3D") if isinstance(item, dict) else None
            if isinstance(box, dict) and "zMin" in box and "zMax" in box:
                bounds[guid] = (float(box["zMin"]), float(box["zMax"]))
    return bounds


def make_plan(stories: list[Story], story: Story, new_level: float) -> Plan:
    """ Works out what the change does, without changing anything. """
    plan = Plan(story, new_level)
    levels = {s.index: s.level for s in stories}
    delta = {story.index: plan.dz}

    def add_link(etype: str, unlink: dict, relink: dict, restore: dict) -> None:
        plan.unlink.setdefault(etype, []).append(unlink)
        plan.relink.setdefault(etype, []).append(relink)
        plan.restore_links.setdefault(etype, []).append(restore)

    guids = guids_of_types(MOVED_TYPES)
    details = get_details_of_elements([element_id(g) for g in guids], ["type", "floorIndex", "details", "hotlinkId"])
    for guid, det in zip(guids, details):
        if not isinstance(det, dict) or "error" in det or det.get("floorIndex") is None:
            continue
        if det.get("hotlinkId"):
            plan.hotlinked += 1   # read-only: it stays with its hotlink
            continue
        etype = str(det.get("type", ""))
        floor = int(det["floorIndex"])
        story_dz = delta.get(floor, 0.0)
        if abs(story_dz) >= ZERO:
            plan.moved.append(guid)

        d = det.get("details") or {}
        if etype in ("Wall", "Column", "Zone"):
            rel_top = int(round(float(d.get("relativeTopStory") or 0)))
            height = d.get("height")
            if rel_top != 0 and height is not None:
                top_dz = delta.get(floor + rel_top, 0.0)
                if abs(top_dz - story_dz) >= ZERO:
                    top_offset = float(d.get("topOffset") or 0.0)
                    add_link(etype,
                             {**element_id(guid), "height": float(height)},
                             {**element_id(guid), "relativeTopStory": rel_top, "topOffset": top_offset - top_dz},
                             {**element_id(guid), "relativeTopStory": rel_top, "topOffset": top_offset})
        elif etype == "Stair":
            # Archicad does not report a stair's top link; a stair whose top is exactly at the
            # story above plus its topOffset is taken as linked to the story above.
            total = d.get("totalHeight")
            top_offset = float(d.get("topOffset") or 0.0)
            base = d.get("zCoordinate")
            if base is None and d.get("level") is not None and floor in levels:
                base = levels[floor] + float(d["level"])
            above = floor + 1
            if total is None or base is None or above not in levels:
                continue
            linked = abs(float(base) + float(total) - (levels[above] + top_offset)) < MATCH_TOLERANCE
            above_dz = delta.get(above, 0.0)
            if linked and abs(above_dz - story_dz) >= ZERO:
                add_link("Stair",
                         {**element_id(guid), "relativeTopStory": 0, "totalHeight": float(total)},
                         {**element_id(guid), "relativeTopStory": 1, "topOffset": top_offset - above_dz},
                         {**element_id(guid), "relativeTopStory": 1, "topOffset": top_offset})

    opening_guids = guids_of_types(OPENING_TYPES)
    if opening_guids:
        opening_details = get_details_of_elements([element_id(g) for g in opening_guids], ["hotlinkId"])
        plan.openings = [g for g, d in zip(opening_guids, opening_details)
                         if isinstance(d, dict) and "error" not in d and not d.get("hotlinkId")]
    return plan


# ---- changing ----

def modify(etype: str, items: list[dict], errors: list[str], what: str) -> int:
    """ Runs the type's Modify command on all items in one call per batch; returns the count that succeeded. """
    command, key = MODIFY_COMMANDS[etype]
    done = 0
    for chunk in batched(items):
        try:
            results = run_tapir(command, {key: chunk}).get("executionResults", [])
        except ArchicadError as e:
            errors.append(f"{etype} {what}: {e}")
            continue
        failed = item_errors(results)
        done += len(chunk) - len(failed)
        if failed:
            errors.append(f"{etype} {what} ({len(failed)} failed): {failed[0]}")
    return done


def move_z(guids: list[str], dz: float, errors: list[str], what: str) -> int:
    done = 0
    for chunk in batched(guids):
        moves = [{**element_id(g), "moveVector": {"x": 0.0, "y": 0.0, "z": dz}} for g in chunk]
        try:
            results = run_tapir("MoveElements", {"elementsWithMoveVectors": moves}).get("executionResults", [])
        except ArchicadError as e:
            errors.append(f"{what}: {e}")
            continue
        failed = item_errors(results)
        done += len(chunk) - len(failed)
        if failed:
            errors.append(f"{what} ({len(failed)} failed): {failed[0]}")
    return done


def read_layers() -> list[dict]:
    attributes = run_tapir("GetAttributesByType", {"attributeType": "Layer"}).get("attributes", [])
    if not attributes:
        return []
    layers = run_tapir("GetLayers", {"attributeIds": [{"attributeId": a["attributeId"]} for a in attributes],
                                     "fields": ["isHidden", "isLocked"]}).get("layers", [])
    return [la for la in layers if isinstance(la, dict) and "attributeId" in la]


def set_layers(layers: list[dict], errors: list[str], what: str) -> None:
    if not layers:
        return
    try:
        results = run_tapir("ModifyLayers", {"layers": layers}).get("executionResults", [])
    except ArchicadError as e:
        errors.append(f"{what}: {e}")
        return
    failed = item_errors(results)
    if failed:
        errors.append(f"{what} ({len(failed)} failed): {failed[0]}")


@dataclass
class Result:
    errors: list[str] = field(default_factory=list)
    layers: int = 0
    unlinked: int = 0
    moved: int = 0
    relinked: int = 0
    openings: int = 0


def apply_plan(plan: Plan) -> Result:
    result = Result()
    errors = result.errors

    hidden_or_locked = [la for la in read_layers() if la.get("isHidden") or la.get("isLocked")]
    result.layers = len(hidden_or_locked)
    set_layers([{"attributeId": la["attributeId"], "isHidden": False, "isLocked": False} for la in hidden_or_locked],
               errors, "Showing and unlocking layers")
    try:
        opening_z_before = z_bounds(plan.openings)

        for etype, items in plan.unlink.items():
            result.unlinked += modify(etype, items, errors, "unlinking the top")

        try:
            run_tapir("ModifyStory", {"storyIndex": plan.story.index, "level": plan.new_level})
        except ArchicadError as e:
            # Nothing moved: link the tops again as they were, and stop.
            for etype, items in plan.restore_links.items():
                modify(etype, items, errors, "restoring the top link")
            problems = (" Also: " + "; ".join(errors)) if errors else ""
            raise ArchicadError(f"The story level was not changed, the top links were set back: {e}.{problems}") from e

        result.moved = move_z(plan.moved, -plan.dz, errors, "Moving elements back")

        for etype, items in plan.relink.items():
            result.relinked += modify(etype, items, errors, "linking the top again")

        if opening_z_before:
            opening_z_after = z_bounds(list(opening_z_before))
            by_correction: dict[float, list[str]] = {}
            for guid, (z_before, _) in opening_z_before.items():
                after = opening_z_after.get(guid)
                if after is None:
                    continue
                correction = round(z_before - after[0], 6)
                if abs(correction) >= MATCH_TOLERANCE:
                    by_correction.setdefault(correction, []).append(guid)
            for correction, guids in by_correction.items():
                result.openings += move_z(guids, correction, errors, "Moving openings back")
    finally:
        # The layers are always set back as they were.
        set_layers([{"attributeId": la["attributeId"], "isHidden": bool(la.get("isHidden")),
                     "isLocked": bool(la.get("isLocked"))} for la in hidden_or_locked],
                   errors, "Setting the layers back")
    return result


# ---- window ----

class StoryLevelWindow:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Changes the level of one story and keeps the 3D model where it is: the elements of the story "
            "are moved back, and tops linked to a story keep their height. Run it with the Floor Plan in front, "
            "and try it on a copy of the project first.",
            min_width=520, min_height=300)
        self.stories: list[Story] = []
        body = self.window.body
        body.columnconfigure(1, weight=1)

        ttk.Label(body, text="Story:").grid(row=0, column=0, sticky="w", pady=4)
        self.story_var = tk.StringVar()
        self.story_combo = ttk.Combobox(body, textvariable=self.story_var, state="readonly", width=44)
        self.story_combo.grid(row=0, column=1, columnspan=2, sticky="ew", pady=4)
        self.story_combo.bind("<<ComboboxSelected>>", lambda _e: self._fill_level())

        ttk.Label(body, text="New level:").grid(row=1, column=0, sticky="w", pady=4)
        self.level_var = tk.StringVar()
        ttk.Entry(body, textvariable=self.level_var, width=16).grid(row=1, column=1, sticky="w", pady=4)

        ttk.Label(body, text="Unit:").grid(row=2, column=0, sticky="w", pady=4)
        self.unit_var = tk.StringVar(value="m")
        unit_combo = ttk.Combobox(body, textvariable=self.unit_var, values=list(UNITS), state="readonly", width=6)
        unit_combo.grid(row=2, column=1, sticky="w", pady=4)
        unit_combo.bind("<<ComboboxSelected>>", lambda _e: self._refresh_labels())

        self.window.add_button("Change level", self.change_level, primary=True)

    def _unit(self) -> float:
        return UNITS[self.unit_var.get()]

    def _length(self, metres: float) -> str:
        text = f"{metres / self._unit():.4f}".rstrip("0").rstrip(".")
        return f"{'+' if metres > 0 else ''}{text if text not in ('-0', '') else '0'} {self.unit_var.get()}"

    def _selected(self) -> Story | None:
        position = self.story_combo.current()
        return self.stories[position] if 0 <= position < len(self.stories) else None

    def _refresh_labels(self, keep: int | None = None) -> None:
        position = self.story_combo.current() if keep is None else keep
        self.story_combo["values"] = [f"{s.index}: {s.name}  ({self._length(s.level)})" for s in self.stories]
        if self.stories:
            self.story_combo.current(min(max(position, 0), len(self.stories) - 1))
            self._fill_level()

    def _fill_level(self) -> None:
        story = self._selected()
        if story:
            self.level_var.set(f"{story.level / self._unit():.4f}".rstrip("0").rstrip("."))

    def load(self) -> None:
        with self.window.busy("Reading the stories..."):
            self.stories = read_stories()
        if not self.stories:
            raise ArchicadError("GetStories returned no stories.")
        ground = next((i for i, s in enumerate(self.stories) if s.index == 0), 0)
        self._refresh_labels(keep=self.story_combo.current() if self.story_combo.current() >= 0 else ground)
        self.window.set_status(f"{len(self.stories)} story(s). Pick one, type its new level and press Change level.")

    def change_level(self) -> None:
        story = self._selected()
        if story is None:
            self.window.set_status("Pick a story first.", "error")
            return
        try:
            new_level = float(self.level_var.get().strip().replace(",", ".")) * self._unit()
        except ValueError:
            self.window.set_status("The new level is not a number.", "error")
            return
        if abs(new_level - story.level) < LEVEL_TOLERANCE:
            self.window.set_status("The new level is the current one. Nothing to change.", "ok")
            return
        position = self.stories.index(story)
        if position > 0 and new_level <= self.stories[position - 1].level + LEVEL_TOLERANCE:
            self.window.set_status(f"The new level must be above the story below "
                                   f"({self._length(self.stories[position - 1].level)}).", "error")
            return
        if position + 1 < len(self.stories) and new_level >= self.stories[position + 1].level - LEVEL_TOLERANCE:
            self.window.set_status(f"The new level must be below the story above "
                                   f"({self._length(self.stories[position + 1].level)}).", "error")
            return

        with self.window.busy("Checking the current window..."):
            on_floor_plan = floor_plan_is_current()
        if not on_floor_plan:
            self.window.set_status("Switch to the Floor Plan window first, then press Change level again.", "error")
            return

        with self.window.busy("Reading the stories again..."):
            now = read_stories()
        if [(s.index, s.level) for s in now] != [(s.index, s.level) for s in self.stories]:
            self.load()
            self.window.set_status("The stories changed in Archicad. Check the story and the level again.", "warning")
            return
        with self.window.busy("Working out which elements move..."):
            plan = make_plan(self.stories, story, new_level)

        lines = [
            f"Story {story.index} \"{story.name}\": {self._length(story.level)} → {self._length(new_level)} "
            f"(Δ {self._length(plan.dz)}).",
            "",
            f"Elements moved back: {len(plan.moved)}",
            f"Top links to unlink and link again: {plan.link_count()}",
            f"Doors, windows, skylights and openings checked: {len(plan.openings)}",
        ]
        if plan.hotlinked:
            lines.append(f"Hotlinked elements left as they are: {plan.hotlinked}")
        lines += ["", "Hidden and locked layers are shown and unlocked during the change and set back afterwards.",
                  "The change takes several steps of Archicad's Undo. Change the level?"]
        if not self.window.ask_ok_cancel(SCRIPT_NAME, "\n".join(lines)):
            self.window.set_status("Cancelled. Nothing was changed.")
            return

        with self.window.busy("Changing the story level and moving the elements back..."):
            result = apply_plan(plan)
        self.load()
        summary = (f"Done: story {story.index} is at {self._length(new_level)}. {result.moved} element(s) moved back, "
                   f"{result.relinked} top link(s) set again, {result.openings} opening(s) corrected, "
                   f"{result.layers} layer(s) shown or unlocked for the change.")
        if result.errors:
            for error in result.errors:
                print(f"Warning: {error}")
            self.window.set_status(summary + f" {len(result.errors)} problem(s): " + "; ".join(result.errors[:3]),
                                   "warning")
        else:
            self.window.set_status(summary, "ok")

    def run(self) -> None:
        self.window.run(on_start=self.load)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    StoryLevelWindow().run()
