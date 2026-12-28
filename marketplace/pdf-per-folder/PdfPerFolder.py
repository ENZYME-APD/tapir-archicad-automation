# /// script
# requires-python = ">=3.11,<3.15"
# dependencies = ["pypdf==5.1.0"]
# ///

# /// tapir
# category = "documentation-layouts"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "2.0.1"
# changes = "files"
# ///

"""
PDF per Folder

Publishes the layouts of the folders you check in a Publisher Set and
combines the layouts of each folder into one PDF, named after the folder:
one PDF per folder, its pages in the order of the Publisher Set, with a
bookmark for each layout. The layouts of a folder's subfolders go into the
folder's PDF too. Each layout is published by Archicad exactly as the
Publisher Set publishes it (its PDF settings), into a temporary folder that
is deleted afterwards. It never changes the project.
"""

import os
import re
import shutil
import sys
import tempfile
import tkinter as tk
from tkinter import filedialog, ttk

try:
    from utilities.archicad import ArchicadError, end_progress, run_command, run_tapir, show_progress
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

from pypdf import PdfReader, PdfWriter
from pypdf.errors import PdfReadError

SCRIPT_NAME = "PDF per Folder"
CHECKED, UNCHECKED = "☑", "☐"
TEMP_SUFFIX = ".combining.tmp"


class StopRequested(Exception):
    pass


def file_name_of(text: str) -> str:
    """ A file name of the folder's name: characters Windows or macOS do not allow replaced by _. """
    name = re.sub(r'[<>:"/\\|?*\x00-\x1f]', "_", text).strip().rstrip(".")
    return name or "Folder"


class PdfPerFolder:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Publishes the layouts of the folders you check in a Publisher Set and combines each folder's layouts "
            "into one PDF named after the folder, in the order of the set, with a bookmark per layout. Layouts of "
            "subfolders go into their folder's PDF too. The project is not changed.",
            min_width=760, min_height=640)
        self.publisher_sets: list[dict] = []
        self.items: dict[str, dict] = {}  # tree row -> {"children", "leaf", "name"}
        self.checked: set[str] = set()  # the checked folder rows
        self.working = False
        self.stop_requested = False
        self._build_body()
        self.stop_button = self.window.add_button("Stop", self.stop)
        self.publish_button = self.window.add_button("Publish", self.publish, primary=True)
        self.stop_button.state(["disabled"])

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(1, weight=2)
        body.rowconfigure(3, weight=1)

        top = ttk.Frame(body)
        top.grid(row=0, column=0, sticky="ew")
        top.columnconfigure(1, weight=1)
        ttk.Label(top, text="Publisher Set:").grid(row=0, column=0, sticky="w")
        self.set_name = tk.StringVar()
        self.set_box = ttk.Combobox(top, textvariable=self.set_name, state="readonly")
        self.set_box.grid(row=0, column=1, sticky="ew", padx=(6, 0))
        self.set_box.bind("<<ComboboxSelected>>", lambda _e: self.window.guarded(self.load_items)())

        items = ttk.LabelFrame(body, text="Folders (click to check or uncheck; one PDF per checked folder)",
                               padding=(10, 6))
        items.grid(row=1, column=0, sticky="nsew", pady=(8, 0))
        items.columnconfigure(0, weight=1)
        items.rowconfigure(0, weight=1)
        self.item_tree = make_tree(items, [("check", "One PDF", 70, "center"), ("layouts", "Layouts", 70, "e")],
                                   height=10, show_tree=True)
        self.item_tree.heading("#0", text="Item", anchor="w")
        self.item_tree.column("#0", width=420, stretch=True)
        self.item_tree.column("check", stretch=False)
        self.item_tree.column("layouts", stretch=False)
        self.item_tree.container.grid(row=0, column=0, columnspan=3, sticky="nsew")
        self.item_tree.bind("<ButtonRelease-1>", self._on_item_click)
        self.item_tree.bind("<space>", lambda _e: self._toggle(self.item_tree.focus()))
        ttk.Button(items, text="Check all folders", command=lambda: self._set_all(True)).grid(
            row=1, column=1, pady=(6, 0))
        ttk.Button(items, text="Uncheck all", command=lambda: self._set_all(False)).grid(
            row=1, column=2, padx=(6, 0), pady=(6, 0))

        output = ttk.LabelFrame(body, text="Output", padding=(10, 6))
        output.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        output.columnconfigure(1, weight=1)
        ttk.Label(output, text="Folder:").grid(row=0, column=0, sticky="w")
        self.folder = tk.StringVar()
        ttk.Entry(output, textvariable=self.folder).grid(row=0, column=1, sticky="ew", padx=(6, 0))
        ttk.Button(output, text="Browse...", command=self._browse).grid(row=0, column=2, padx=(6, 0))
        self.bookmarks = tk.BooleanVar(value=True)
        ttk.Checkbutton(output, text="Add a bookmark for each layout", variable=self.bookmarks).grid(
            row=1, column=0, columnspan=3, sticky="w", pady=(6, 0))
        ttk.Label(output, text="A PDF of the same name in the folder is replaced.", style="Muted.TLabel").grid(
            row=2, column=0, columnspan=3, sticky="w", pady=(2, 0))

        results = ttk.LabelFrame(body, text="PDFs", padding=(10, 6))
        results.grid(row=3, column=0, sticky="nsew", pady=(8, 0))
        results.columnconfigure(0, weight=1)
        results.rowconfigure(0, weight=1)
        self.result_tree = make_tree(results, [("folder", "Folder", 220, "w"), ("file", "File", 220, "w"),
                                               ("pages", "Pages", 60, "e"), ("result", "Result", 260, "w")], height=6)
        self.result_tree.container.grid(row=0, column=0, sticky="nsew")
        self.result_tree.tag_configure("failed", foreground="#c62828")
        self.result_tree.tag_configure("ok", foreground="#1b7f3b")
        self.result_tree.tag_configure("skipped", foreground="#777777")

    # ---- publisher sets and their folders ----

    def load(self) -> None:
        self.publisher_sets = run_tapir("GetPublisherSets").get("publisherSets", [])
        names = [publisher_set["name"] for publisher_set in self.publisher_sets]
        self.set_box.configure(values=names)
        if not names:
            self.window.set_status("The project has no Publisher Sets.", "warning")
            return
        self.set_name.set(names[0])
        self.load_items()

    def load_items(self) -> None:
        name = self.set_name.get()
        tree = run_command("API.GetNavigatorItemTree", {"navigatorTreeId": {"type": "PublisherSets", "name": name}})
        self.item_tree.delete(*self.item_tree.get_children())
        self.items = {}
        self.checked = set()
        root = (tree.get("navigatorTree") or {}).get("rootItem") or {}
        for child in root.get("children", []):
            self._insert_item("", child.get("navigatorItem", child))
        self._refresh_marks()
        folders = [row for row, item in self.items.items() if not item["leaf"] and self._leaves(row)]
        if not folders:
            self.window.set_status(f"The Publisher Set {name} has no folders with layouts. Put the layouts of each "
                                   "PDF in a folder of the set (drag a subset of the Layout Book into it).", "warning")
        else:
            self.window.set_status(f"{name}: {len(folders)} folder(s). Check the folders, pick an output folder "
                                   "and press Publish.")

    def _insert_item(self, parent: str, item: dict) -> None:
        row = item["navigatorItemId"]["guid"]
        prefix = item.get("prefix") or ""
        text = f"{prefix} {item.get('name', '')}".strip() or item.get("type", "")
        self.item_tree.insert(parent, "end", iid=row, text=text, values=("", ""), open=True)
        children = [child.get("navigatorItem", child) for child in item.get("children", [])]
        self.items[row] = {"children": [c["navigatorItemId"]["guid"] for c in children],
                           "leaf": not children and item.get("type") != "FolderItem",
                           "name": item.get("name") or text}
        for child in children:
            self._insert_item(row, child)

    def _leaves(self, row: str) -> list[str]:
        """ The items to publish in row, in the order of the Publisher Set. """
        item = self.items[row]
        if item["leaf"]:
            return [row]
        return [leaf for child in item["children"] for leaf in self._leaves(child)]

    def _refresh_marks(self) -> None:
        for row, item in self.items.items():
            if item["leaf"]:
                continue
            count = len(self._leaves(row))
            mark = "" if not count else CHECKED if row in self.checked else UNCHECKED
            self.item_tree.set(row, "check", mark)
            self.item_tree.set(row, "layouts", count or "")

    def _toggle(self, row: str) -> None:
        if not row or self.working or row not in self.items or self.items[row]["leaf"] or not self._leaves(row):
            return
        if row in self.checked:
            self.checked.discard(row)
        else:
            self.checked.add(row)
        self._refresh_marks()

    def _on_item_click(self, event) -> None:
        if self.item_tree.identify_column(event.x) == "#1" and self.item_tree.identify_region(event.x, event.y) == "cell":
            self._toggle(self.item_tree.identify_row(event.y))

    def _set_all(self, state: bool) -> None:
        if self.working:
            return
        self.checked = {row for row, item in self.items.items() if not item["leaf"] and self._leaves(row)} if state else set()
        self._refresh_marks()

    def _browse(self) -> None:
        folder = filedialog.askdirectory(parent=self.window.root, title="Save the PDFs in",
                                         initialdir=self.folder.get() or None)
        if folder:
            self.folder.set(folder)

    # ---- publishing and combining ----

    def _set_working(self, working: bool) -> None:
        self.working = working
        self.stop_requested = False
        self.publish_button.state(["disabled"] if working else ["!disabled"])
        self.stop_button.state(["!disabled"] if working else ["disabled"])
        self.set_box.state(["disabled"] if working else ["!disabled"])
        self.window.root.configure(cursor="watch" if working else "")

    def stop(self) -> None:
        self.stop_requested = True
        self.window.set_status("Stopping after this layout...", "warning")

    def _check_stop(self, text: str, done: int, total: int) -> None:
        if show_progress(text, done, total):
            self.stop_requested = True
        self.window.set_status(text + "...")
        self.window.root.update()
        if self.stop_requested:
            raise StopRequested()

    def _folders_in_order(self) -> list[str]:
        """ The checked folder rows, in the order of the tree. """
        order = []

        def walk(parent: str) -> None:
            for row in self.item_tree.get_children(parent):
                if row in self.checked:
                    order.append(row)
                walk(row)

        walk("")
        return order

    def publish(self) -> None:
        name = self.set_name.get()
        if not name:
            self.window.set_status("The project has no Publisher Sets.", "warning")
            return
        if not self.checked:
            self.window.set_status("Check at least one folder.", "warning")
            return
        folder = self.folder.get().strip()
        if not folder:
            self.window.set_status("Pick the folder to save the PDFs in.", "error")
            return
        if not os.path.isdir(folder):
            self.window.set_status(f"The folder does not exist: {folder}", "error")
            return

        folders = self._folders_in_order()
        targets = self._target_names(folders)
        leaves = []
        for row in folders:
            for leaf in self._leaves(row):
                if leaf not in leaves:
                    leaves.append(leaf)

        self.result_tree.delete(*self.result_tree.get_children())
        self._set_working(True)
        temporary = tempfile.mkdtemp(prefix="TapirPdfPerFolder_")
        published: dict[str, list[str]] = {}  # leaf row -> the PDFs Archicad wrote for it
        problems: dict[str, str] = {}  # leaf row -> why it has no PDF
        stopped = False
        try:
            for index, leaf in enumerate(leaves):
                try:
                    self._check_stop(f"Publishing {self.item_tree.item(leaf, 'text')} ({index + 1} of {len(leaves)})",
                                     index, len(leaves))
                except StopRequested:
                    stopped = True
                    break
                published[leaf], problem = self._publish_one(name, leaf, os.path.join(temporary, str(index)))
                if problem:
                    problems[leaf] = problem
            for row in folders:
                self._combine(folder, row, targets[row], published, problems)
        finally:
            end_progress()
            shutil.rmtree(temporary, ignore_errors=True)
            self._set_working(False)

        written = sum(1 for row in self.result_tree.get_children() if "ok" in self.result_tree.item(row, "tags"))
        failed = len(folders) - written
        if stopped:
            self.window.set_status(f"Stopped. Wrote {written} PDF(s); the folders not finished were left out.", "warning")
        elif failed or problems:
            self.window.set_status(f"Wrote {written} of {len(folders)} PDF(s). See the table for the rest.", "warning")
        else:
            self.window.set_status(f"Wrote {written} PDF(s) in {folder}.", "ok")

    def _target_names(self, folders: list[str]) -> dict[str, str]:
        """ The file name of each folder's PDF; folders of the same name get (2), (3), ... """
        targets, used = {}, set()
        for row in folders:
            base = file_name_of(self.items[row]["name"])
            name, number = base, 2
            while name.lower() in used:
                name = f"{base} ({number})"
                number += 1
            used.add(name.lower())
            targets[row] = name + ".pdf"
        return targets

    def _publish_one(self, set_name: str, leaf: str, output: str) -> tuple[list[str], str]:
        """ Publishes one item of the set into its own empty folder: (the PDFs Archicad wrote, the problem). """
        os.makedirs(output, exist_ok=True)
        parameters = {"publisherSetName": set_name, "outputPath": output,
                      "selectedNavigatorItemIds": [{"navigatorItemId": {"guid": leaf}}]}
        try:
            answer = run_tapir("PublishPublisherSet", parameters)
        except ArchicadError as e:
            return [], f"Archicad did not publish it: {e}"
        written = answer.get("writtenFiles")
        if written is None:
            return [], "Tapir could not list the files Archicad wrote"
        files = sorted(path for path in written if os.path.isfile(path))
        pdfs = [path for path in files if path.lower().endswith(".pdf")]
        if not pdfs:
            return [], "Archicad wrote no PDF for it (its format in the Publisher Set is not PDF?)" if files else \
                "Archicad wrote nothing for it"
        return pdfs, ""

    def _combine(self, folder: str, row: str, file_name: str, published: dict[str, list[str]],
                 problems: dict[str, str]) -> None:
        shown = self.item_tree.item(row, "text")
        leaves = self._leaves(row)
        if any(leaf not in published for leaf in leaves):
            self._add_row(shown, file_name, None, "Not written: stopped", "skipped")
            return
        missing = [self.item_tree.item(leaf, "text") for leaf in leaves if leaf in problems]
        if missing:
            reason = problems[next(leaf for leaf in leaves if leaf in problems)]
            self._add_row(shown, file_name, None, f"Not written: {len(missing)} layout(s) missing, e.g. "
                                                  f"{missing[0]}: {reason}", "failed")
            return
        target = os.path.join(folder, file_name)
        temporary = target + TEMP_SUFFIX
        writer = PdfWriter()
        try:
            for leaf in leaves:
                first = len(writer.pages)
                for path in published[leaf]:
                    for page in PdfReader(path).pages:
                        writer.add_page(page)
                if self.bookmarks.get() and len(writer.pages) > first:
                    writer.add_outline_item(self.item_tree.item(leaf, "text"), first)
            pages = len(writer.pages)
            with open(temporary, "wb") as file:
                writer.write(file)
            os.replace(temporary, target)  # fails while the old PDF is open in a viewer on Windows
        except (PdfReadError, OSError, ValueError) as e:
            if os.path.exists(temporary):
                os.remove(temporary)
            print(f"Cannot write {target}: {e}")
            self._add_row(shown, file_name, None, f"Failed: {e}", "failed")
            return
        self._add_row(shown, file_name, pages, f"Written: {len(leaves)} layout(s)", "ok")

    def _add_row(self, folder: str, file_name: str, pages: int | None, result: str, tag: str) -> None:
        self.result_tree.insert("", "end", values=(folder, file_name, pages or "", result), tags=(tag,))
        self.window.root.update_idletasks()

    def can_close(self) -> bool:
        if self.working:
            self.stop()
            return False
        return True

    def run(self) -> None:
        self.window.run(on_start=self.load, can_close=self.can_close)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    PdfPerFolder().run()
