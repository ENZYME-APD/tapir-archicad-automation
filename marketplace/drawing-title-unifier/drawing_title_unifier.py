# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "documentation-layouts"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "3.0.0"
# changes = "model"
# ///

"""
Drawing Title Unifier

Lists every Drawing placed on the layouts and master layouts with the
settings of its title (Drawing Settings > Title: font, style, text size,
text pen, symbol pen, flipped) and marks the titles that look different
from the reference. The reference is the most common title style, or the
drawing you pick: a row of the list, or the drawing selected in Archicad.
Apply copies the reference's title settings to every other drawing in one
call, so one Undo takes it all back; the script says what it will change
and asks first, then reads the drawings again and names the ones Archicad
did not change. The list can be exported to Excel or CSV.
"""

import datetime
import os
import sys
import tkinter as tk
from collections import Counter
from tkinter import filedialog, ttk

try:
    from utilities.archicad import ArchicadError, batched, item_errors, run_tapir
    from utilities.export import FILE_TYPES, write_table
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

SCRIPT_NAME = "Drawing Title Unifier"
PREVIEW_LINES = 15

# The groups of title settings the script compares and copies, as (key, label, the
# SetDetailsOfElements keys it writes). The font group also copies titleUseUniformTextFormat
# and the symbol pen group titleUseUniformSymbolPens: without them the title object keeps its
# own font or pens, and a copied font or pen would not show.
GROUPS = [
    ("font", "Font and style", ["titleUseUniformTextFormat", "titleFontName", "titleBold", "titleItalic", "titleUnderline"]),
    ("size", "Text size", ["titleTextSize"]),
    ("textPen", "Text pen", ["titleTextPenIndex"]),
    ("symbolPen", "Symbol pen", ["titleUseUniformSymbolPens", "titlePenIndex"]),
    ("flip", "Flipped", ["titleFlipped"]),
]
GROUP_LABEL = {key: label for key, label, _ in GROUPS}


def _group_value(d: dict, group: str):
    """ The comparable value of one group of a drawing's title settings. """
    if group == "font":
        return (d["titleUseUniformTextFormat"], d["titleFontName"], d["titleBold"], d["titleItalic"], d["titleUnderline"])
    if group == "size":
        return round(d["titleTextSize"], 4)
    if group == "textPen":
        return d["titleTextPenIndex"]
    if group == "symbolPen":
        return (d["titleUseUniformSymbolPens"], d["titlePenIndex"])
    return d["titleFlipped"]


def _font_text(d: dict) -> str:
    styles = [name for name, on in (("bold", d["titleBold"]), ("italic", d["titleItalic"]),
                                     ("underline", d["titleUnderline"])) if on]
    text = d["titleFontName"] or f"font #{d['titleFontIndex']}"
    if styles:
        text += " " + ", ".join(styles)
    if not d["titleUseUniformTextFormat"]:
        text += " (title's own)"
    return text


def _symbol_pen_text(d: dict) -> str:
    return str(d["titlePenIndex"]) if d["titleUseUniformSymbolPens"] else f"{d['titlePenIndex']} (title's own)"


class DrawingTitleUnifier:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Lists the drawings of the layouts with their title settings and marks the titles that differ from "
            "the reference: the most common title style, or the drawing you pick. Apply gives every other "
            "drawing the reference's title settings, in one Undo step.",
            min_width=860, min_height=520)
        self.drawings: list[dict] = []
        self.listed: list[dict] = []
        self.reference: dict | None = None
        self.reference_picked = False
        self._build_body()
        self.window.add_button("Export...", self.export)
        self.window.add_button("Use selected row as reference", self.use_selected_row)
        self.window.add_button("Use Archicad's selection", self.use_archicad_selection)
        self.window.add_button("Apply to the others...", self.apply)
        self.window.add_button("Refresh", self.refresh, primary=True)

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(3, weight=1)

        options = ttk.Frame(body)
        options.grid(row=0, column=0, sticky="ew")
        ttk.Label(options, text="Compare and copy:").grid(row=0, column=0, sticky="w", padx=(0, 8))
        self.group_vars = {}
        for column, (key, label, _) in enumerate(GROUPS, start=1):
            var = tk.BooleanVar(value=True)
            ttk.Checkbutton(options, text=label, variable=var, command=self._compare).grid(
                row=0, column=column, sticky="w", padx=(0, 8))
            self.group_vars[key] = var
        self.only_different = tk.BooleanVar(value=False)
        ttk.Checkbutton(options, text="Only drawings whose title differs", variable=self.only_different,
                        command=self._fill_tree).grid(row=1, column=0, columnspan=len(GROUPS) + 1, sticky="w", pady=(4, 0))

        summary = ttk.Frame(body, padding=(0, 10, 0, 2))
        summary.grid(row=1, column=0, sticky="ew")
        self.count_label = ttk.Label(summary, text="–", style="Big.TLabel")
        self.count_label.grid(row=0, column=0, rowspan=2, sticky="w", padx=(0, 10))
        self.summary_label = ttk.Label(summary, text="Press Refresh to read the drawings.")
        self.summary_label.grid(row=0, column=1, sticky="sw")
        self.detail_label = ttk.Label(summary, text="", style="Muted.TLabel")
        self.detail_label.grid(row=1, column=1, sticky="nw")

        self.reference_label = ttk.Label(body, text="Reference: –", padding=(0, 0, 0, 6))
        self.reference_label.grid(row=2, column=0, sticky="w")

        self.tree = make_tree(body, [
            ("layout", "Placed on", 170, "w"),
            ("name", "Drawing", 140, "w"),
            ("font", "Title font", 150, "w"),
            ("size", "Text size", 70, "e"),
            ("textPen", "Text pen", 65, "e"),
            ("symbolPen", "Symbol pen", 90, "e"),
            ("flip", "Flipped", 60, "w"),
            ("differs", "Differs in", 170, "w"),
        ], height=12)
        self.tree.container.grid(row=3, column=0, sticky="nsew")
        self.tree.tag_configure("differs", foreground="#c62828")
        self.tree.tag_configure("reference", foreground="#1b7f3b")
        self.tree.tag_configure("notitle", foreground="#777777")

    # ---- reading ----

    @staticmethod
    def _layout_name(layout: dict) -> str:
        name = " ".join(part for part in (layout.get("referenceId", ""), layout.get("name", "")) if part)
        return f"{name} (master layout)" if layout.get("type") == "MasterLayout" else name

    def refresh(self) -> None:
        guid_before = self.reference["elementId"]["guid"] if self.reference and self.reference_picked else None
        with self.window.busy("Reading the layouts..."):
            layouts = run_tapir("GetDatabases", {"types": ["Layout", "MasterLayout"]}).get("databases", [])
            listed = []
            failed_layouts = 0
            for index, layout in enumerate(layouts):
                self.window.set_status(f"Listing the drawings of the layouts... {index + 1} / {len(layouts)}")
                try:
                    elements = run_tapir("GetElementsByType", {
                        "elementType": "Drawing", "databases": [{"databaseId": layout["databaseId"]}]}).get("elements", [])
                except ArchicadError as e:
                    failed_layouts += 1
                    print(f"Cannot list the drawings of layout {self._layout_name(layout)}: {e}")
                    continue
                listed += [{"elementId": e["elementId"], "layout": self._layout_name(layout)} for e in elements]

            self.window.set_status(f"Reading {len(listed)} drawings...")
            details = []
            for chunk in batched([{"elementId": d["elementId"]} for d in listed]):
                details += run_tapir("GetDetailsOfElements", {
                    "elements": chunk, "fields": ["details"], "readFromOtherDatabases": True}).get("detailsOfElements", [])

        self.drawings = []
        unreadable = 0
        for drawing, detail in zip(listed, details):
            d = detail.get("details", {}) if isinstance(detail, dict) else {}
            if "error" in detail or detail.get("fromOtherDatabase") or "titleTextSize" not in d:
                unreadable += 1
                print(f"Cannot read the title settings of a drawing on layout {drawing['layout']}.")
                continue
            name = d.get("customName", "")
            number = d.get("customNumber", "")
            self.drawings.append({
                **drawing,
                "name": " ".join(part for part in (number, name) if part),
                "hasTitle": "titleElementId" in d,
                **{key: d.get(key) for key in (
                    "titleUseUniformTextFormat", "titleFontIndex", "titleBold", "titleItalic",
                    "titleUnderline", "titleTextPenIndex", "titleTextSize", "titleFlipped",
                    "titleUseUniformSymbolPens", "titlePenIndex")},
                "titleFontName": d.get("titleFontName", ""),
            })
        self.drawings.sort(key=lambda d: (d["layout"].lower(), d["name"].lower()))

        self.reference = next((d for d in self.drawings if d["elementId"]["guid"] == guid_before), None)
        self.reference_picked = self.reference is not None
        self._compare()

        masters = sum(1 for layout in layouts if layout.get("type") == "MasterLayout")
        self.detail_label.configure(text=f"{len(self.drawings)} drawings on {len(layouts) - masters} layouts "
                                         f"and {masters} master layouts")
        problems = []
        if failed_layouts:
            problems.append(f"{failed_layouts} layout(s) could not be read")
        if unreadable:
            problems.append(f"{unreadable} drawing(s) could not be read")
        if problems:
            self.window.set_status("Done, but " + " and ".join(problems) + ". See the palette output.", "warning")
        elif not self.drawings:
            self.window.set_status("No drawings are placed on the layouts.", "info")
        else:
            different = sum(1 for d in self.drawings if d["differs"])
            self.window.set_status("All titles look the same." if not different else
                                   "Pick the drawing whose title is right, or keep the most common style, then Apply.",
                                   "ok" if not different else "info")

    # ---- comparing ----

    def _groups(self) -> list[str]:
        return [key for key, _, _ in GROUPS if self.group_vars[key].get()]

    def _most_common(self) -> dict | None:
        """ The first drawing with the most common title style among the drawings with a title. """
        with_title = [d for d in self.drawings if d["hasTitle"]] or self.drawings
        if not with_title:
            return None
        groups = [key for key, _, _ in GROUPS]
        counts = Counter(tuple(_group_value(d, g) for g in groups) for d in with_title)
        style, _ = counts.most_common(1)[0]
        return next(d for d in with_title if tuple(_group_value(d, g) for g in groups) == style)

    def _compare(self) -> None:
        if not self.reference_picked:
            self.reference = self._most_common()
        groups = self._groups()
        for d in self.drawings:
            d["differs"] = [] if self.reference is None or d is self.reference else [
                g for g in groups if _group_value(d, g) != _group_value(self.reference, g)]

        different = sum(1 for d in self.drawings if d["differs"])
        self.count_label.configure(text=str(different) if self.drawings else "–",
                                   foreground="#c62828" if different else "#1b7f3b")
        self.summary_label.configure(text=f"title{'s' if different != 1 else ''} differ{'' if different != 1 else 's'} "
                                          "from the reference" if self.drawings else "Press Refresh to read the drawings.")
        if self.reference is None:
            self.reference_label.configure(text="Reference: –")
        else:
            how = "picked by you" if self.reference_picked else "the most common title style"
            self.reference_label.configure(text=f"Reference ({how}): {self._label(self.reference)} – "
                                                f"{_font_text(self.reference)}, {self.reference['titleTextSize']:g} mm")
        self._fill_tree()

    def _fill_tree(self) -> None:
        self.tree.delete(*self.tree.get_children())
        self.listed = [d for d in self.drawings if not self.only_different.get() or d["differs"]]
        for index, d in enumerate(self.listed):
            if d is self.reference:
                tag, differs = "reference", "Reference"
            elif d["differs"]:
                tag, differs = "differs", ", ".join(GROUP_LABEL[g] for g in d["differs"])
            else:
                tag, differs = "", ""
            if not d["hasTitle"]:
                tag = tag or "notitle"
                differs = (differs + "; " if differs else "") + "no title shown"
            self.tree.insert("", "end", iid=str(index), tags=(tag,), values=(
                d["layout"], d["name"] or "–", _font_text(d), f"{d['titleTextSize']:g} mm",
                d["titleTextPenIndex"], _symbol_pen_text(d), "Yes" if d["titleFlipped"] else "No", differs))

    # ---- picking the reference ----

    def _set_reference(self, drawing: dict) -> None:
        self.reference = drawing
        self.reference_picked = True
        self._compare()
        self.window.set_status(f"Reference: {self._label(drawing)}.", "ok")

    def use_selected_row(self) -> None:
        rows = self.tree.selection()
        if len(rows) != 1:
            self.window.set_status("Select one row of the list whose title is right.", "warning")
            return
        self._set_reference(self.listed[int(rows[0])])

    def use_archicad_selection(self) -> None:
        selected = {e["elementId"]["guid"] for e in run_tapir("GetSelectedElements").get("elements", [])}
        found = [d for d in self.drawings if d["elementId"]["guid"] in selected]
        if len(found) != 1:
            self.window.set_status("Select one drawing on a layout in Archicad whose title is right "
                                   "(press Refresh first if you placed it since).", "warning")
            return
        self._set_reference(found[0])

    # ---- applying ----

    @staticmethod
    def _label(drawing: dict) -> str:
        return f"{drawing['layout']}: {drawing['name']}" if drawing["name"] else drawing["layout"]

    def apply(self) -> None:
        if self.reference is None:
            self.window.set_status("Press Refresh first.", "warning")
            return
        groups = self._groups()
        if not groups:
            self.window.set_status("Tick at least one setting to copy.", "warning")
            return
        targets = [d for d in self.drawings if d["differs"]]
        if not targets:
            self.window.set_status("Every title already looks like the reference.", "ok")
            return

        reference = self.reference
        settings = {}
        for key, _, keys in GROUPS:
            if key in groups:
                for setting in keys:
                    settings[setting] = reference[setting]
        if not reference["titleFontName"]:
            # a font index with no loaded font of that name: copy the index itself
            settings.pop("titleFontName", None)
            if "font" in groups:
                settings["titleFontIndex"] = reference["titleFontIndex"]

        lines = [f"• {self._label(d)} ({', '.join(GROUP_LABEL[g] for g in d['differs'])})" for d in targets[:PREVIEW_LINES]]
        if len(targets) > PREVIEW_LINES:
            lines.append(f"… and {len(targets) - PREVIEW_LINES} more")
        copied = ", ".join(GROUP_LABEL[g] for g in groups)
        if not self.window.ask_ok_cancel(
                SCRIPT_NAME, f"Give {len(targets)} drawing title(s) the {copied.lower()} of\n{self._label(reference)}?\n\n"
                             + "\n".join(lines) + "\n\nOne Undo in Archicad takes it all back."):
            return

        failures = []
        with self.window.busy(f"Changing {len(targets)} drawing titles..."):
            # one call for all drawings: Archicad makes it one Undo step
            result = run_tapir("SetDetailsOfElements", {"elementsWithDetails": [
                {"elementId": d["elementId"], "details": {"typeSpecificDetails": settings}} for d in targets]})
            results = result.get("executionResults", [])
            for drawing, item in zip(targets, results):
                errors = item_errors([item])
                if errors:
                    failures.append(f"{self._label(drawing)}: {errors[0]}")
        for failure in failures:
            print(f"Not changed: {failure}")

        self.refresh()
        still = sum(1 for d in self.drawings if d["differs"])
        if failures:
            self.window.set_status(f"Changed {len(targets) - len(failures)} of {len(targets)} titles. "
                                   f"First failure: {failures[0]}", "warning")
        elif still:
            self.window.set_status(f"Changed {len(targets)} titles, but {still} still differ when read back. "
                                   "See the list.", "warning")
        else:
            self.window.set_status(f"Changed {len(targets)} drawing title(s). Undo in Archicad takes it back.", "ok")

    def export(self) -> None:
        if not self.drawings:
            self.window.set_status("Press Refresh first.", "warning")
            return
        stamp = datetime.datetime.now().strftime("%Y-%m-%d %H-%M")
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the drawing titles",
                                            initialfile=f"Drawing titles {stamp}.xlsx", defaultextension=".xlsx",
                                            filetypes=FILE_TYPES)
        if not path:
            return
        rows = []
        for d in self.listed:
            differs = "Reference" if d is self.reference else ", ".join(GROUP_LABEL[g] for g in d["differs"])
            rows.append([d["layout"], d["name"], _font_text(d), d["titleTextSize"], d["titleTextPenIndex"],
                         _symbol_pen_text(d), "Yes" if d["titleFlipped"] else "No",
                         "Yes" if d["hasTitle"] else "No", differs, d["elementId"]["guid"]])
        write_table(path, ["Placed on", "Drawing", "Title font", "Text size (mm)", "Text pen", "Symbol pen",
                           "Flipped", "Title shown", "Differs in", "GUID"], rows, "Drawing titles")
        self.window.set_status(f"Exported {len(rows)} drawing(s) to {os.path.basename(path)}.", "ok")

    def run(self) -> None:
        self.window.run(on_start=self.refresh)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    DrawingTitleUnifier().run()
