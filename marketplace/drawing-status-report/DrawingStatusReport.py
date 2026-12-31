# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "documentation-layouts"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "1.8.0"
# changes = "model"
# ///

"""
Drawing Status Report

Lists every Drawing placed on the layouts and master layouts of the Layout
Book with the columns of Archicad's Drawing Manager: status, update type,
stored in project, source and path. Export the list to Excel or CSV, or
update the drawings whose source has changed: the script shows which drawings it will update and asks before
updating them, then reads the statuses again and reports the drawings that
were not updated. Reading takes
one pass without opening any layout; with a Tapir Add-On older than 2.0.2 it
opens each layout in turn (those give a drawing's data only from its own
layout) and then goes back to the window that was active. A drawing whose
status Archicad has not worked out yet (right after the project is opened,
or after a layout is opened) is listed as "Not checked": press Check Status in
the Drawing Manager, then press Refresh. The status is the one Archicad worked
out last: a drawing reads OK until Archicad checks it again, also when the
model was changed since. A drawing on a master layout for which Archicad gives
no status is listed as "Not available for master layouts". Based on the
get_drawing_manager_data.py workflow example.
"""

import datetime
import os
import tkinter as tk
from tkinter import filedialog, ttk

from utilities.archicad import ArchicadError, batched, get_details_of_elements, run_tapir
from utilities.export import FILE_TYPES, write_table
from utilities.ui import ScriptWindow, make_tree, require_archicad

SCRIPT_NAME = "Drawing Status Report"
# Unknown is both the Drawing Manager's "Not yet read" and a status Archicad has not worked out yet
# (#3344). Only the Drawing Manager works it out without opening the layout, and opening a layout
# would update its auto-update drawings, so the script does neither.
# A drawing on a master layout has no status: ACAPI_Drawing_CheckDrawingStatus refuses it
# (APIERR_BADINDEX, "the drawing comes from a master layout"), so GetDetailsOfElements leaves
# its status out (#3359). The script cannot change that, so it is not counted as not up to date.
NO_STATUS = "NoStatus"
STATUS_TEXT = {"UpToDate": "OK", "Modified": "Modified", "Unknown": "Not checked",
               NO_STATUS: "Not available for master layouts"}
SOURCE_TEXT = {
    "InternalView": "Internal view", "ExternalView": "External view", "Drawing": "Drawing file",
    "DXF_DWG": "DXF/DWG", "PDF": "PDF", "Image": "Image", "PlotMaker": "PlotMaker", "AddOn": "Add-On",
}
PREVIEW_LINES = 15


class DrawingStatusReport:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Lists the drawings of the layouts and master layouts with their Drawing Manager status. "
            "Select drawings and press Update drawings to update them; with nothing selected, the modified "
            "drawings in the list are updated.",
            min_width=760, min_height=480)
        self.drawings: list[dict] = []
        self.listed: list[dict] = []
        self._build_body()
        self.window.add_button("Export...", self.export)
        self.window.add_button("Update drawings...", self.update_drawings)
        self.window.add_button("Refresh", self.refresh, primary=True)

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(2, weight=1)

        options = ttk.Frame(body)
        options.grid(row=0, column=0, sticky="ew")
        self.only_outdated = tk.BooleanVar(value=False)
        ttk.Checkbutton(options, text="Only drawings that are not up to date", variable=self.only_outdated,
                        command=self._fill_tree).grid(row=0, column=0, sticky="w")

        summary = ttk.Frame(body, padding=(0, 10, 0, 6))
        summary.grid(row=1, column=0, sticky="ew")
        self.count_label = ttk.Label(summary, text="–", style="Big.TLabel")
        self.count_label.grid(row=0, column=0, rowspan=2, sticky="w", padx=(0, 10))
        self.summary_label = ttk.Label(summary, text="Press Refresh to read the drawings.")
        self.summary_label.grid(row=0, column=1, sticky="sw")
        self.detail_label = ttk.Label(summary, text="", style="Muted.TLabel")
        self.detail_label.grid(row=1, column=1, sticky="nw")

        self.tree = make_tree(body, [
            ("layout", "Placed on", 190, "w"),
            ("title", "Custom name", 150, "w"),
            ("status", "Status", 110, "w"),
            ("update", "Update type", 85, "w"),
            ("stored", "Stored in project", 110, "w"),
            ("source", "Source", 100, "w"),
            ("path", "Path", 200, "w"),
        ], height=12)
        self.tree.container.grid(row=2, column=0, sticky="nsew")
        self.tree.tag_configure("Modified", foreground="#c62828")
        self.tree.tag_configure("Unknown", foreground="#a15c00")

    # ---- reading ----

    def refresh(self) -> None:
        with self.window.busy("Reading the layouts..."):
            layouts = run_tapir("GetDatabases", {"types": ["Layout", "MasterLayout"]}).get("databases", [])
            drawings, details, failed_layouts, unread = self._read_without_opening(layouts)
            if unread:
                # an Add-On before 2.0.2, or a layout whose drawings it could not read from
                # here: those layouts are opened one by one, as before
                more_drawings, more_details, more_failed = self._read_by_opening(unread)
                drawings += more_drawings
                details += more_details
                failed_layouts += more_failed

        self.drawings = []
        unreadable = 0
        for drawing, detail in zip(drawings, details):
            if "error" in detail or detail.get("fromOtherDatabase"):
                unreadable += 1
                print(f"Cannot read the Drawing Manager data of a drawing on layout {drawing['layout']}.")
                continue
            d = detail.get("details", {})
            self.drawings.append({
                **drawing,
                "title": d.get("customName", ""),
                "status": d.get("status", NO_STATUS if drawing["onMasterLayout"] else "Unknown"),
                "manualUpdate": d.get("manualUpdate", False),
                "storedInProject": d.get("storedInProject", False),
                "source": SOURCE_TEXT.get(d.get("linkType", ""), d.get("linkType", "")),
                "path": d.get("linkPath", ""),
            })
        self.drawings.sort(key=lambda d: (d["layout"].lower(), d["title"].lower()))
        self._fill_tree()

        outdated = sum(1 for d in self.drawings if self._not_up_to_date(d))
        self.count_label.configure(text=str(outdated), foreground="#c62828" if outdated else "#1b7f3b")
        self.summary_label.configure(text=f"drawing{'s' if outdated != 1 else ''} not up to date")
        masters = sum(1 for layout in layouts if layout.get("type") == "MasterLayout")
        self.detail_label.configure(text=f"{len(self.drawings)} drawings on {len(layouts) - masters} layouts "
                                         f"and {masters} master layouts")
        problems = []
        if failed_layouts:
            problems.append(f"{failed_layouts} layout(s) could not be read")
        if unreadable:
            problems.append(f"{unreadable} drawing(s) could not be read")
        unchecked = sum(1 for d in self.drawings if d["status"] == "Unknown")
        if problems:
            self.window.set_status("Done, but " + " and ".join(problems) + ". See the palette output.", "warning")
        elif unchecked:
            self.window.set_status(f"{unchecked} drawing(s) not checked: Archicad has not worked out their status. "
                                   "Press Check Status in the Drawing Manager, then Refresh.", "info")
        else:
            self.window.set_status("No drawing is out of date as of Archicad's last check. For changes made since, press "
                                   "Check Status in the Drawing Manager, then Refresh." if not outdated else "Done.",
                                   "ok" if not outdated else "info")

    @staticmethod
    def _not_up_to_date(drawing: dict) -> bool:
        return drawing["status"] not in ("UpToDate", NO_STATUS)

    @staticmethod
    def _layout_name(layout: dict) -> str:
        name = " ".join(part for part in (layout.get("referenceId", ""), layout.get("name", "")) if part)
        return f"{name} (master layout)" if layout.get("type") == "MasterLayout" else name

    @classmethod
    def _drawing(cls, element: dict, layout: dict) -> dict:
        return {"elementId": element["elementId"], "layout": cls._layout_name(layout),
                "onMasterLayout": layout.get("type") == "MasterLayout"}

    def _read_without_opening(self, layouts: list[dict]) -> tuple[list[dict], list[dict], int, list[dict]]:
        """ Lists the drawings of every layout and reads them all with readFromOtherDatabases,
        which reads a drawing in its own layout without opening it (#2791). Returns the drawings,
        their details, the number of layouts that could not be listed, and the layouts still to
        be read by opening them: every layout when the Add-On does not know readFromOtherDatabases,
        else the layouts with a drawing it could not read from here. """
        listed = []  # (layout index, drawing)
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
            listed += [(index, self._drawing(e, layout)) for e in elements]

        details = []
        self.window.set_status(f"Reading {len(listed)} drawings...")
        try:
            for chunk in batched([{"elementId": drawing["elementId"]} for _, drawing in listed]):
                details += run_tapir("GetDetailsOfElements", {
                    "elements": chunk, "fields": ["details"], "readFromOtherDatabases": True}).get("detailsOfElements", [])
        except ArchicadError:
            # an Add-On before 2.0.2 refuses readFromOtherDatabases: every layout is opened
            return [], [], 0, layouts

        unread = {index for (index, _), detail in zip(listed, details) if detail.get("fromOtherDatabase")}
        kept = [(drawing, detail) for (index, drawing), detail in zip(listed, details) if index not in unread]
        return ([drawing for drawing, _ in kept], [detail for _, detail in kept], failed_layouts,
                [layouts[index] for index in sorted(unread)])

    def _read_by_opening(self, layouts: list[dict]) -> tuple[list[dict], list[dict], int]:
        """ GetDetailsOfElements of an Add-On before 2.0.2 returns the details of the current
        database's elements only (a drawing of another layout comes back with fromOtherDatabase
        and no details), so each layout is opened before its drawings are read, and the user's
        window is brought back afterwards. """
        drawings = []
        details = []
        failed_layouts = 0
        start_database = run_tapir("GetCurrentWindowType").get("databaseId")
        try:
            for index, layout in enumerate(layouts):
                self.window.set_status(f"Reading the drawings of the layouts... {index + 1} / {len(layouts)}")
                name = self._layout_name(layout)
                try:
                    run_tapir("ChangeWindow", {"databaseId": layout["databaseId"]})
                    elements = run_tapir("GetElementsByType", {
                        "elementType": "Drawing", "databases": [{"databaseId": layout["databaseId"]}]}).get("elements", [])
                    layout_details = get_details_of_elements(
                        [{"elementId": e["elementId"]} for e in elements], ["details"])
                except ArchicadError as e:
                    failed_layouts += 1
                    print(f"Cannot read the drawings of layout {name}: {e}")
                    continue
                drawings += [self._drawing(e, layout) for e in elements]
                details += layout_details
        finally:
            if start_database is not None:
                try:
                    run_tapir("ChangeWindow", {"databaseId": start_database})
                except ArchicadError as e:
                    print(f"Cannot go back to the window the script started in: {e}")
        return drawings, details, failed_layouts

    def _fill_tree(self) -> None:
        self.tree.delete(*self.tree.get_children())
        self.listed = [d for d in self.drawings if not self.only_outdated.get() or self._not_up_to_date(d)]
        for index, d in enumerate(self.listed):
            self.tree.insert("", "end", iid=str(index), tags=(d["status"],), values=(
                d["layout"], d["title"] or "–", STATUS_TEXT.get(d["status"], d["status"]),
                "Manual" if d["manualUpdate"] else "Auto", "Yes" if d["storedInProject"] else "No",
                d["source"], d["path"]))

    # ---- actions ----

    def _label(self, drawing: dict) -> str:
        return f"{drawing['layout']}: {drawing['title']}" if drawing["title"] else drawing["layout"]

    def update_drawings(self) -> None:
        rows = self.tree.selection()
        if rows:
            targets = [self.listed[int(r)] for r in rows]
        else:
            targets = [d for d in self.listed if d["status"] == "Modified"]
        if not targets:
            self.window.set_status("No modified drawings in the list. Select the drawings to update.", "warning")
            return

        lines = [f"• {self._label(d)} ({STATUS_TEXT.get(d['status'], d['status'])})" for d in targets[:PREVIEW_LINES]]
        if len(targets) > PREVIEW_LINES:
            lines.append(f"… and {len(targets) - PREVIEW_LINES} more")
        if not self.window.ask_ok_cancel(SCRIPT_NAME, f"Update {len(targets)} drawing(s)?\n\n" + "\n".join(lines)):
            return

        failures = []
        failed = set()
        with self.window.busy("Updating the drawings..."):
            for index, drawing in enumerate(targets):
                self.window.set_status(f"Updating the drawings... {index + 1} / {len(targets)}")
                # one drawing per call: UpdateDrawings reports one result for all the drawings it is given
                try:
                    run_tapir("UpdateDrawings", {"elements": [{"elementId": drawing["elementId"]}]})
                except ArchicadError as e:
                    failures.append(f"{self._label(drawing)}: {e}")
                    failed.add(drawing["elementId"]["guid"])

        self.refresh()
        # Archicad also answers that it updated a drawing whose source it cannot reach
        status = {d["elementId"]["guid"]: d["status"] for d in self.drawings}
        for drawing in targets:
            guid = drawing["elementId"]["guid"]
            now = status.get(guid, "Unknown")
            if guid not in failed and now not in ("UpToDate", NO_STATUS):
                failures.append(f"{self._label(drawing)}: its status is still {STATUS_TEXT.get(now, now)} after the update, "
                                "so Archicad may not have updated it")
        for failure in failures:
            print(f"Not updated: {failure}")

        if failures:
            self.window.set_status(f"Updated {len(targets) - len(failures)} of {len(targets)} drawings. "
                                   f"First failure: {failures[0]}", "warning")
        else:
            self.window.set_status(f"Updated {len(targets)} drawing(s).", "ok")

    def export(self) -> None:
        if not self.drawings:
            self.window.set_status("Press Refresh first.", "warning")
            return
        stamp = datetime.datetime.now().strftime("%Y-%m-%d %H-%M")
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the drawing list",
                                            initialfile=f"Drawings {stamp}.xlsx", defaultextension=".xlsx",
                                            filetypes=FILE_TYPES)
        if not path:
            return
        rows = [[d["layout"], d["title"], STATUS_TEXT.get(d["status"], d["status"]),
                 "Manual" if d["manualUpdate"] else "Auto", "Yes" if d["storedInProject"] else "No",
                 d["source"], d["path"], d["elementId"]["guid"]] for d in self.listed]
        write_table(path, ["Placed on", "Custom name", "Status", "Update type", "Stored in project", "Source", "Path", "GUID"],
                    rows, "Drawings")
        self.window.set_status(f"Exported {len(rows)} drawing(s) to {os.path.basename(path)}.", "ok")

    def run(self) -> None:
        self.window.run(on_start=self.refresh)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    DrawingStatusReport().run()
