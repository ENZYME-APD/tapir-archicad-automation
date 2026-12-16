# /// script
# requires-python = ">=3.11,<3.15"
# dependencies = ["Pillow==12.0.0"]
# ///

# /// tapir
# category = "navigator-views"
# archicad-versions = [27, 28, 29, 30]
# min-tapir-version = "3.0.0"
# changes = "files"
# ///

"""
Exploded Axonometric

Makes an exploded axonometric picture of the building: the stories you pick,
each drawn alone in the 3D window with the same axonometric projection and the
same zoom, then stacked into one image with a gap between them and dashed
lines joining them, as in a presentation drawing.

How it works:
  1. The 3D window is opened with the projection you chose (the current one,
     or an isometric, dimetric, monometric or frontal axonometry).
  2. For each story, 'Filter and Cut Elements in 3D' is set to that story
     alone and the window is saved as a picture. The zoom is the same for
     every story, so the pictures fit on each other.
  3. The pictures are cut out of their background and stacked with the gap,
     the lowest story at the bottom, and saved as one PNG.
  4. The 3D window gets its projection, story filter and zoom back.

Nothing in the project changes. The picture is as large as the 3D window, and
drawn in its current 3D style: pick a style with a plain background.
"""

import os
import re
import sys
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, ttk

try:
    from utilities.archicad import ArchicadError, end_progress, run_tapir, show_progress
    from utilities.ui import ScriptWindow, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

from PIL import Image, ImageChops, ImageDraw

SCRIPT_NAME = "Exploded Axonometric"
CURRENT_VIEW = "Current 3D view"
PROJECTIONS = [CURRENT_VIEW, "Isometric", "Dimetric", "Monometric", "Frontal"]
DEFAULT_AZIMUTH = 270.0     # degrees; an isometric at 270 looks from the south-east
DEFAULT_GAP = 100           # percent of the tallest story's drawn height: the stories just clear each other
BACKGROUND_TOLERANCE = 10   # how far a channel may be from the background colour and still be background
CONNECTOR_COLOUR = (70, 70, 70, 255)
ZOOM_KEYS = ("zoomScaleX", "zoomScaleY", "zoomDispX", "zoomDispY")


# ---------------------------------------------------------------------------
#  The picture: cut each story out of its background and stack them
# ---------------------------------------------------------------------------

class StoryPicture:
    """ One story's picture with the mask of what the model covers in it. """

    def __init__(self, name: str, image: Image.Image):
        self.name = name
        self.image = image.convert("RGB")
        self.background = self.image.getpixel((0, 0))
        self.mask = silhouette(self.image, self.background)
        self.box = self.mask.getbbox()  # (left, top, right, bottom) or None for an empty story

    def column(self, x: int) -> tuple[int, int] | None:
        """ The top and bottom (exclusive) of the model in pixel column x. """
        if not 0 <= x < self.mask.width:
            return None
        box = self.mask.crop((x, 0, x + 1, self.mask.height)).getbbox()
        return (box[1], box[3]) if box else None

    def lowest_x(self) -> int:
        """ The middle of the model's lowest pixel row: its front corner in an axonometry. """
        bottom = self.box[3]
        box = self.mask.crop((0, bottom - 1, self.mask.width, bottom)).getbbox()
        return (box[0] + box[2] - 1) // 2


def silhouette(image: Image.Image, background: tuple[int, int, int]) -> Image.Image:
    """ The mask (L, 0 or 255) of what the model covers: every pixel that is not the background colour, and the
    pixels between such pixels both in their row and in their column, so a white wall stays opaque on white. """
    plain = Image.new("RGB", image.size, background)
    drawn = ImageChops.difference(image, plain).convert("L").point(lambda v: 255 if v > BACKGROUND_TOLERANCE else 0)
    box = drawn.getbbox()
    if box is None:
        return drawn
    left, top, right, bottom = box
    rows = Image.new("L", image.size, 0)
    draw = ImageDraw.Draw(rows)
    for y in range(top, bottom):
        span = drawn.crop((left, y, right, y + 1)).getbbox()
        if span:
            draw.line((left + span[0], y, left + span[2] - 1, y), fill=255)
    columns = Image.new("L", image.size, 0)
    draw = ImageDraw.Draw(columns)
    for x in range(left, right):
        span = drawn.crop((x, top, x + 1, bottom)).getbbox()
        if span:
            draw.line((x, top + span[1], x, top + span[3] - 1), fill=255)
    return ImageChops.lighter(drawn, ImageChops.darker(rows, columns))


def dashed_vertical(draw: ImageDraw.ImageDraw, x: int, y_top: int, y_bottom: int, width: int) -> None:
    dash, space = 7 * width, 5 * width
    y = y_top
    while y < y_bottom:
        draw.line((x, y, x, min(y + dash, y_bottom)), fill=CONNECTOR_COLOUR, width=width)
        y += dash + space


def compose(pictures: list[StoryPicture], gap_percent: float, connectors: bool, transparent: bool) -> Image.Image:
    """ Stacks the pictures, lowest story first, each raised by gap_percent of the tallest story's drawn height above the one before it. """
    pictures = [p for p in pictures if p.box]
    if not pictures:
        raise ArchicadError("The 3D window showed no element on any of the stories.")
    for p in pictures:
        if p.box == (0, 0, p.image.width, p.image.height) and p.mask.getextrema()[0] == 255:
            raise ArchicadError("The background of the 3D window is not one plain colour, so the model cannot be "
                                "cut out of it. Pick a 3D style with a plain background and run again.")

    step = round(max(p.box[3] - p.box[1] for p in pictures) * gap_percent / 100.0)
    rises = [index * step for index in range(len(pictures))]
    left = min(p.box[0] for p in pictures)
    right = max(p.box[2] for p in pictures)
    top = min(p.box[1] - rise for p, rise in zip(pictures, rises))
    bottom = max(p.box[3] - rise for p, rise in zip(pictures, rises))
    margin = max(20, (right - left) // 20)
    size = (right - left + 2 * margin, bottom - top + 2 * margin)
    fill = (0, 0, 0, 0) if transparent else pictures[0].background + (255,)
    canvas = Image.new("RGBA", size, fill)

    if connectors:
        draw = ImageDraw.Draw(canvas)
        width = max(1, pictures[0].image.width // 1200)
        for (lower, lower_rise), (upper, upper_rise) in zip(zip(pictures, rises), zip(pictures[1:], rises[1:])):
            # at the model's left and right ends and at its front corner
            for x in sorted({lower.box[0] + 1, lower.box[2] - 2, lower.lowest_x()}):
                below, above = lower.column(x), upper.column(x)
                if below is None or above is None:
                    continue
                y_top = above[1] - upper_rise - top + margin
                y_bottom = below[0] - lower_rise - top + margin
                if y_top < y_bottom:
                    dashed_vertical(draw, x - left + margin, y_top, y_bottom, width)

    for p, rise in zip(pictures, rises):
        canvas.paste(p.image, (margin - left, margin - top - rise), p.mask)
    return canvas


# ---------------------------------------------------------------------------
#  Archicad: one picture per story from the 3D window
# ---------------------------------------------------------------------------

def get_stories() -> list[dict]:
    """ The stories, lowest first. """
    return sorted(run_tapir("GetStories").get("stories", []), key=lambda s: s.get("level", 0.0))


def story_label(story: dict) -> str:
    name = story.get("name") or "Story"
    return f"{story.get('index')}. {name}"


def safe_filename(text: str) -> str:
    return re.sub(r'[\\/:*?"<>|\x00-\x1f]+', "_", text).strip(" .") or "Archicad"


def project_name() -> str:
    info = run_tapir("GetProjectInfo")
    if info.get("isUntitled"):
        return "Untitled"
    return re.sub(r"\.(pln|pla|tpl)$", "", info.get("projectName") or "Archicad", flags=re.I)


def set_zoom(zoom: dict) -> None:
    """ Puts the 3D window's zoom to the given one, when it is another. """
    now = run_tapir("Get3DWindowSettings")
    if any(abs(now[key] - zoom[key]) > 1e-9 * max(1.0, abs(zoom[key])) for key in ZOOM_KEYS):
        run_tapir("Set3DWindowSettings", zoom)


def capture_stories(stories: list[dict], projection: str, azimuth: float, trim: bool, folder: Path,
                    base_name: str, on_step) -> list[tuple[str, Path]]:
    """ Saves one picture per story from the 3D window, all with the same projection and zoom, and puts the
    window's projection, story filter and zoom back. on_step (text, done) returns True to stop. """
    window = run_tapir("GetCurrentWindowType")
    run_tapir("ChangeWindow", {"windowType": "3DModel"})
    original_filter = run_tapir("Get3DFilterAndCutSettings")["settings"]
    original_projection = run_tapir("Get3DProjectionSettings")
    original_zoom = {key: value for key, value in run_tapir("Get3DWindowSettings").items() if key in ZOOM_KEYS}
    files = []
    try:
        if projection == CURRENT_VIEW:
            if original_projection.get("isPersp"):
                raise ArchicadError("The 3D window shows a perspective, whose stories cannot be stacked. Pick an "
                                    "axonometry under Projection, or set one in Archicad (View > 3D View Options > "
                                    "3D Projection Settings).")
        else:
            run_tapir("Set3DProjectionSettings", {"axonometry": {"projectionType": projection, "azimuth": azimuth}})

        # the zoom that shows all the picked stories, used for every picture so that they fit on each other
        indices = [story["index"] for story in stories]
        run_tapir("Set3DFilterAndCutSettings", {"rebuild": True, "settings": {
            "allStories": False, "firstStory3D": min(indices), "lastStory3D": max(indices), "trimToStoryRange": trim}})
        run_tapir("RebuildView", {})
        run_tapir("FitInWindow", {})
        zoom = {key: value for key, value in run_tapir("Get3DWindowSettings").items() if key in ZOOM_KEYS}

        for done, story in enumerate(stories):
            if on_step(f"Drawing {story_label(story)}...", done):
                raise ArchicadError("Stopped.")
            run_tapir("Set3DFilterAndCutSettings", {"rebuild": True, "settings": {
                "allStories": False, "firstStory3D": story["index"], "lastStory3D": story["index"],
                "trimToStoryRange": trim}})
            run_tapir("RebuildView", {})
            set_zoom(zoom)
            path = folder / f"{base_name} story {story['index']}.png"
            run_tapir("SaveCurrentWindowAsImage", {"imageFilePath": str(path), "format": "png"})
            files.append((story_label(story), path))
    finally:
        problems = []
        restore = [("Set3DFilterAndCutSettings", {"settings": original_filter, "rebuild": True})]
        if original_projection.get("isPersp"):
            restore.append(("Set3DProjectionSettings", {"perspective": original_projection.get("perspective")}))
        elif projection != CURRENT_VIEW:
            restore.append(("Set3DProjectionSettings", {"axonometry": original_projection.get("axonometric")}))
        restore.append(("RebuildView", {}))
        restore.append(("Set3DWindowSettings", original_zoom))
        if window.get("currentWindowType") != "3DModel" and window.get("databaseId"):
            restore.append(("ChangeWindow", {"databaseId": window["databaseId"]}))
        for command, parameters in restore:
            try:
                run_tapir(command, parameters)
            except ArchicadError as e:
                problems.append(str(e))
        if problems:
            print("The 3D window could not be put back completely: " + "; ".join(problems))
    return files


# ---------------------------------------------------------------------------
#  The window
# ---------------------------------------------------------------------------

class App:
    def __init__(self):
        self.window = ScriptWindow(SCRIPT_NAME, "Draws each story alone in the 3D window, with the same axonometry, "
                                   "and stacks the pictures into one exploded view. Changes nothing in the project.",
                                   min_width=520, min_height=560)
        body = self.window.body
        body.columnconfigure(1, weight=1)
        body.rowconfigure(1, weight=1)

        ttk.Label(body, text="Stories (lowest at the bottom of the picture):").grid(row=0, column=0, columnspan=3,
                                                                                    sticky="w")
        self.story_list = tk.Listbox(body, selectmode="extended", exportselection=False, height=8)
        self.story_list.grid(row=1, column=0, columnspan=3, sticky="nsew", pady=(2, 8))

        ttk.Label(body, text="Projection:").grid(row=2, column=0, sticky="w")
        self.projection = tk.StringVar(value="Isometric")
        ttk.Combobox(body, textvariable=self.projection, values=PROJECTIONS, state="readonly",
                     width=18).grid(row=2, column=1, sticky="w", padx=6, pady=2)

        ttk.Label(body, text="Azimuth (degrees):").grid(row=3, column=0, sticky="w")
        self.azimuth = tk.StringVar(value=f"{DEFAULT_AZIMUTH:g}")
        ttk.Entry(body, textvariable=self.azimuth, width=8).grid(row=3, column=1, sticky="w", padx=6, pady=2)

        ttk.Label(body, text="Distance between stories (%):").grid(row=4, column=0, sticky="w")
        self.gap = tk.StringVar(value=str(DEFAULT_GAP))
        ttk.Spinbox(body, textvariable=self.gap, from_=10, to=400, increment=10,
                    width=6).grid(row=4, column=1, sticky="w", padx=6, pady=2)

        self.trim = tk.BooleanVar(value=True)
        ttk.Checkbutton(body, text="Trim elements that span several stories to each story",
                        variable=self.trim).grid(row=5, column=0, columnspan=3, sticky="w")
        self.connectors = tk.BooleanVar(value=True)
        ttk.Checkbutton(body, text="Dashed lines between the stories",
                        variable=self.connectors).grid(row=6, column=0, columnspan=3, sticky="w")
        self.transparent = tk.BooleanVar(value=False)
        ttk.Checkbutton(body, text="Transparent background",
                        variable=self.transparent).grid(row=7, column=0, columnspan=3, sticky="w")
        self.keep_stories = tk.BooleanVar(value=False)
        ttk.Checkbutton(body, text="Keep the picture of each story too",
                        variable=self.keep_stories).grid(row=8, column=0, columnspan=3, sticky="w")

        ttk.Label(body, text="Folder:").grid(row=9, column=0, sticky="w", pady=(8, 0))
        self.folder = tk.StringVar(value=str(Path.home() / "Documents" / "Tapir" / "Exploded Axonometric"))
        ttk.Entry(body, textvariable=self.folder).grid(row=9, column=1, sticky="ew", padx=6, pady=(8, 0))
        ttk.Button(body, text="Browse...", command=self.browse).grid(row=9, column=2, pady=(8, 0))

        self.stories: list[dict] = []
        self.window.add_button("Make exploded view", self.make, primary=True)

    def browse(self) -> None:
        folder = filedialog.askdirectory(parent=self.window.root, initialdir=self.folder.get() or str(Path.home()))
        if folder:
            self.folder.set(folder)

    def load(self) -> None:
        self.stories = get_stories()
        # the list reads like the building: the top story first
        for story in reversed(self.stories):
            self.story_list.insert("end", story_label(story))
        self.story_list.selection_set(0, "end")
        self.window.set_status(f"{len(self.stories)} stories. Make the 3D window as large as the picture should be.")

    def number(self, text: str, name: str, low: float, high: float) -> float:
        try:
            value = float(text.replace(",", "."))
        except ValueError:
            raise ArchicadError(f"{name} must be a number.") from None
        if not low <= value <= high:
            raise ArchicadError(f"{name} must be between {low:g} and {high:g}.")
        return value

    def make(self) -> None:
        top_first = list(reversed(self.stories))
        picked = [top_first[i] for i in self.story_list.curselection()]
        picked.sort(key=lambda s: s.get("level", 0.0))
        if not picked:
            raise ArchicadError("Pick at least one story.")
        azimuth = self.number(self.azimuth.get(), "The azimuth", -360, 360)
        gap = self.number(self.gap.get(), "The distance", 10, 400)
        folder = Path(self.folder.get().strip() or ".").expanduser()
        if not folder.is_absolute():
            raise ArchicadError("Pick a folder for the picture.")
        folder.mkdir(parents=True, exist_ok=True)
        base_name = safe_filename(project_name()) + " exploded"

        def step(text: str, done: int) -> bool:
            self.window.set_status(text)
            self.window.root.update()
            return show_progress(text, done, len(picked) + 1)

        with self.window.busy("Opening the 3D window..."):
            try:
                files = capture_stories(picked, self.projection.get(), azimuth, self.trim.get(), folder, base_name,
                                        step)
                step("Stacking the pictures...", len(picked))
                pictures = []
                for label, path in files:
                    with Image.open(path) as image:
                        pictures.append(StoryPicture(label, image))
                result = compose(pictures, gap, self.connectors.get(), self.transparent.get())
                target = folder / f"{base_name}.png"
                result.save(target)
                if not self.keep_stories.get():
                    for _label, path in files:
                        os.remove(path)
            finally:
                end_progress()
        empty = [p.name for p in pictures if not p.box]
        note = f" Nothing was visible on: {', '.join(empty)}." if empty else ""
        self.window.set_status(f"Saved {target} ({result.width} x {result.height} pixels).{note}", "ok")
        print(f"Saved {target}")

    def run(self) -> None:
        self.window.run(on_start=self.load)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    App().run()
