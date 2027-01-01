# /// script
# requires-python = ">=3.11,<3.15"
# dependencies = ["pypdfium2==4.30.0", "Pillow==12.0.0"]
# ///

# /// tapir
# category = "documentation-layouts"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "2.0.1"
# changes = "files"
# ///

"""
Flattened PDF Publisher

Publishes a Publisher Set, or only the items you check, into a folder you
pick, exactly as Archicad publishes it, then turns every PDF it wrote into a
flattened PDF ("Print as Image"): each page is rendered to an image at the
resolution you choose (150, 200 or 300 DPI, or your own) in colour,
greyscale or black and white, and written back as a PDF with the same page
sizes and orientation. Such PDFs open and scroll fast on site tablets and in
e-mail, but have no selectable text, layers or vector lines. Keep the vector
originals next to the flattened files ("name (flattened).pdf") or replace
them. Pages are rendered and written one at a time, so a large set does not
need much memory. Other files the set writes (DWG, images) are left as they
are. The table lists each file with its size before and after; Export saves
it to Excel or CSV. It never changes the project.
"""

import datetime
import io
import os
import sys
import tkinter as tk
import zlib
from pathlib import Path
from tkinter import filedialog, ttk

try:
    from utilities.archicad import ArchicadError, end_progress, run_command, run_tapir, show_progress
    from utilities.export import FILE_TYPES, write_table
    from utilities.ui import ScriptWindow, make_tree, require_archicad
except ModuleNotFoundError as error:
    # The palette of a Tapir newer than 2.0.0 provides the helpers; an older one needs copies next to the script.
    if (error.name or "").split(".")[0] not in ("utilities", "aclib"):
        raise
    sys.exit("Error: the Tapir helpers utilities and aclib were not found. Update the Tapir Add-On, or copy the "
             "utilities and aclib folders of builtin-scripts "
             "(https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts) next to this script.")

import pypdfium2 as pdfium
from PIL import Image

SCRIPT_NAME = "Flattened PDF Publisher"
CHECKED, UNCHECKED, PARTLY = "☑", "☐", "▣"
DPI_PRESETS = ["150", "200", "300"]
MIN_DPI, MAX_DPI = 50, 600
COLOUR_MODES = {"Colour": "RGB", "Greyscale": "L", "Black and white": "1"}
JPEG_QUALITY = 85
FLATTENED_SUFFIX = " (flattened)"
TEMP_SUFFIX = ".flattening.tmp"


def format_size(size: int | None) -> str:
    if size is None:
        return ""
    if size >= 1024 * 1024:
        return f"{size / (1024 * 1024):.2f} MB"
    return f"{size / 1024:.0f} KB"


def megabytes(size: int | None) -> float | str:
    return "" if size is None else round(size / (1024 * 1024), 3)


class ImagePdfWriter:
    """ Writes a PDF of one image per page, page by page, so only the current page is in memory. Each page gets
    exactly the given size in points, whatever the image's pixel size. """

    def __init__(self, path: str):
        self.file = open(path, "wb")
        self.offsets: dict[int, int] = {}
        self.page_numbers: list[int] = []
        self.next_number = 3  # 1 is the catalog, 2 the page tree, both written at the end
        self.file.write(b"%PDF-1.4\n%\xe2\xe3\xcf\xd3\n")

    def _object(self, number: int, dictionary: bytes, stream: bytes | None = None) -> None:
        self.offsets[number] = self.file.tell()
        self.file.write(b"%d 0 obj\n" % number)
        self.file.write(dictionary)
        if stream is not None:
            self.file.write(b"\nstream\n")
            self.file.write(stream)
            self.file.write(b"\nendstream")
        self.file.write(b"\nendobj\n")

    @staticmethod
    def _encode(image: Image.Image, lossless: bool) -> tuple[bytes, bytes, int, bytes]:
        """ (data, colour space, bits per component, filter) of the image. """
        if image.mode == "1":
            # packed rows, a set bit is white: the same as DeviceGray at 1 bit
            return zlib.compress(image.tobytes(), 6), b"/DeviceGray", 1, b"/FlateDecode"
        colour_space = b"/DeviceGray" if image.mode == "L" else b"/DeviceRGB"
        if lossless:
            return zlib.compress(image.tobytes(), 6), colour_space, 8, b"/FlateDecode"
        buffer = io.BytesIO()
        # no chroma subsampling, so thin coloured lines keep their colour
        image.save(buffer, "JPEG", quality=JPEG_QUALITY, subsampling=0)
        return buffer.getvalue(), colour_space, 8, b"/DCTDecode"

    def add_page(self, width: float, height: float, image: Image.Image, lossless: bool) -> None:
        image_number, content_number, page_number = self.next_number, self.next_number + 1, self.next_number + 2
        self.next_number += 3
        data, colour_space, bits, image_filter = self._encode(image, lossless)
        pixels_wide, pixels_high = image.size
        self._object(image_number, b"<< /Type /XObject /Subtype /Image /Width %d /Height %d /ColorSpace %s "
                     b"/BitsPerComponent %d /Filter %s /Length %d >>"
                     % (pixels_wide, pixels_high, colour_space, bits, image_filter, len(data)), data)
        size = b"%.4f 0 0 %.4f 0 0" % (width, height)
        content = b"q " + size + b" cm /Im0 Do Q"
        self._object(content_number, b"<< /Length %d >>" % len(content), content)
        self._object(page_number, b"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 %.4f %.4f] "
                     b"/Resources << /XObject << /Im0 %d 0 R >> >> /Contents %d 0 R >>"
                     % (width, height, image_number, content_number))
        self.page_numbers.append(page_number)

    def close(self) -> None:
        kids = b" ".join(b"%d 0 R" % number for number in self.page_numbers)
        self._object(2, b"<< /Type /Pages /Kids [%s] /Count %d >>" % (kids, len(self.page_numbers)))
        self._object(1, b"<< /Type /Catalog /Pages 2 0 R >>")
        xref = self.file.tell()
        count = self.next_number
        self.file.write(b"xref\n0 %d\n0000000000 65535 f \n" % count)
        for number in range(1, count):
            self.file.write(b"%010d 00000 n \n" % self.offsets[number])
        self.file.write(b"trailer\n<< /Size %d /Root 1 0 R >>\nstartxref\n%d\n%%%%EOF\n" % (count, xref))
        self.file.close()

    def abandon(self) -> None:
        self.file.close()


class StopRequested(Exception):
    pass


class FlattenedPdfPublisher:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Publishes a Publisher Set into the folder you pick, then turns each PDF it wrote into a flattened PDF "
            "(\"Print as Image\"): every page becomes an image, with the same page size. Flattened PDFs open fast, "
            "but have no selectable text, layers or vector lines. Other files (DWG, images) are left as they are. "
            "The project is not changed.",
            min_width=820, min_height=720)
        self.publisher_sets: list[dict] = []
        self.items: dict[str, dict] = {}  # tree row -> {"children": [rows], "leaf": bool}
        self.checked: set[str] = set()  # the checked leaf rows (navigator item GUIDs)
        self.rows: list[dict] = []
        self.working = False
        self.stop_requested = False
        self._build_body()
        self.export_button = self.window.add_button("Export...", self.export)
        self.stop_button = self.window.add_button("Stop", self.stop)
        self.publish_button = self.window.add_button("Publish and flatten", self.publish, primary=True)
        self.export_button.state(["disabled"])
        self.stop_button.state(["disabled"])

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(1, weight=1)
        body.rowconfigure(4, weight=2)

        top = ttk.Frame(body)
        top.grid(row=0, column=0, sticky="ew")
        top.columnconfigure(1, weight=1)
        ttk.Label(top, text="Publisher Set:").grid(row=0, column=0, sticky="w")
        self.set_name = tk.StringVar()
        self.set_box = ttk.Combobox(top, textvariable=self.set_name, state="readonly")
        self.set_box.grid(row=0, column=1, sticky="ew", padx=(6, 0))
        self.set_box.bind("<<ComboboxSelected>>", lambda _e: self.window.guarded(self.load_items)())

        items = ttk.LabelFrame(body, text="Items to publish (click to check or uncheck)", padding=(10, 6))
        items.grid(row=1, column=0, sticky="nsew", pady=(8, 0))
        items.columnconfigure(0, weight=1)
        items.rowconfigure(0, weight=1)
        self.item_tree = make_tree(items, [("check", "Publish", 70, "center")], height=6, show_tree=True)
        self.item_tree.heading("#0", text="Item", anchor="w")
        self.item_tree.column("#0", width=420, stretch=True)
        self.item_tree.column("check", stretch=False)
        self.item_tree.container.grid(row=0, column=0, columnspan=3, sticky="nsew")
        self.item_tree.bind("<ButtonRelease-1>", self._on_item_click)
        self.item_tree.bind("<space>", lambda _e: self._toggle(self.item_tree.focus()))
        ttk.Button(items, text="Check all", command=lambda: self._set_all(True)).grid(row=1, column=1, pady=(6, 0))
        ttk.Button(items, text="Uncheck all", command=lambda: self._set_all(False)).grid(
            row=1, column=2, padx=(6, 0), pady=(6, 0))

        output = ttk.LabelFrame(body, text="Output", padding=(10, 6))
        output.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        output.columnconfigure(1, weight=1)
        ttk.Label(output, text="Folder:").grid(row=0, column=0, sticky="w")
        self.folder = tk.StringVar()
        ttk.Entry(output, textvariable=self.folder).grid(row=0, column=1, sticky="ew", padx=(6, 0))
        ttk.Button(output, text="Browse...", command=self._browse).grid(row=0, column=2, padx=(6, 0))
        self.keep_originals = tk.BooleanVar(value=True)
        ttk.Radiobutton(output, text="Keep the vector PDFs and add name (flattened).pdf next to each",
                        value=True, variable=self.keep_originals).grid(row=1, column=0, columnspan=3, sticky="w", pady=(6, 0))
        ttk.Radiobutton(output, text="Replace the vector PDFs with the flattened ones",
                        value=False, variable=self.keep_originals).grid(row=2, column=0, columnspan=3, sticky="w", pady=(2, 0))

        image = ttk.LabelFrame(body, text="Flattening", padding=(10, 6))
        image.grid(row=3, column=0, sticky="ew", pady=(8, 0))
        ttk.Label(image, text="Resolution (DPI):").grid(row=0, column=0, sticky="w")
        self.dpi = tk.StringVar(value="200")
        ttk.Combobox(image, textvariable=self.dpi, values=DPI_PRESETS, width=6).grid(row=0, column=1, sticky="w", padx=(6, 18))
        ttk.Label(image, text="Render in:").grid(row=0, column=2, sticky="w")
        self.colour = tk.StringVar(value="Colour")
        ttk.Combobox(image, textvariable=self.colour, values=list(COLOUR_MODES), state="readonly", width=16).grid(
            row=0, column=3, sticky="w", padx=(6, 18))
        ttk.Label(image, text="Images:").grid(row=0, column=4, sticky="w")
        self.compression = tk.StringVar(value="JPEG (smaller)")
        ttk.Combobox(image, textvariable=self.compression, values=["JPEG (smaller)", "Lossless (sharper)"],
                     state="readonly", width=18).grid(row=0, column=5, sticky="w", padx=(6, 0))
        ttk.Label(image, text="Black and white is always lossless. A flattened page has no selectable text, "
                              "layers or vector lines.", style="Muted.TLabel").grid(
            row=1, column=0, columnspan=6, sticky="w", pady=(6, 0))

        results = ttk.LabelFrame(body, text="Files", padding=(10, 6))
        results.grid(row=4, column=0, sticky="nsew", pady=(8, 0))
        results.columnconfigure(0, weight=1)
        results.rowconfigure(0, weight=1)
        self.result_tree = make_tree(results, [("file", "File", 300, "w"), ("pages", "Pages", 60, "e"),
                                               ("before", "Before", 90, "e"), ("after", "After", 90, "e"),
                                               ("result", "Result", 220, "w")], height=8)
        self.result_tree.container.grid(row=0, column=0, sticky="nsew")
        self.result_tree.tag_configure("failed", foreground="#c62828")
        self.result_tree.tag_configure("ok", foreground="#1b7f3b")
        self.result_tree.tag_configure("skipped", foreground="#777777")

    # ---- publisher sets and their items ----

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
        for row in self.items:
            if self.items[row]["leaf"]:
                self.checked.add(row)
        self._refresh_marks()
        leaves = len(self.checked)
        if not leaves:
            self.window.set_status(f"The Publisher Set {name} has no items.", "warning")
        else:
            self.window.set_status(f"{name}: {leaves} item(s). Pick an output folder and press Publish and flatten.")

    def _insert_item(self, parent: str, item: dict) -> None:
        row = item["navigatorItemId"]["guid"]
        prefix = item.get("prefix") or ""
        text = f"{prefix} {item.get('name', '')}".strip() or item.get("type", "")
        self.item_tree.insert(parent, "end", iid=row, text=text, values=("",), open=True)
        children = [child.get("navigatorItem", child) for child in item.get("children", [])]
        self.items[row] = {"children": [c["navigatorItemId"]["guid"] for c in children],
                           "leaf": not children and item.get("type") != "FolderItem"}
        for child in children:
            self._insert_item(row, child)

    def _leaves(self, row: str) -> list[str]:
        item = self.items[row]
        if item["leaf"]:
            return [row]
        return [leaf for child in item["children"] for leaf in self._leaves(child)]

    def _refresh_marks(self) -> None:
        for row in self.items:
            leaves = self._leaves(row)
            done = sum(leaf in self.checked for leaf in leaves)
            mark = "" if not leaves else CHECKED if done == len(leaves) else UNCHECKED if not done else PARTLY
            self.item_tree.set(row, "check", mark)

    def _toggle(self, row: str) -> None:
        if not row or self.working:
            return
        leaves = self._leaves(row)
        if all(leaf in self.checked for leaf in leaves):
            self.checked.difference_update(leaves)
        else:
            self.checked.update(leaves)
        self._refresh_marks()

    def _on_item_click(self, event) -> None:
        if self.item_tree.identify_column(event.x) == "#1" and self.item_tree.identify_region(event.x, event.y) == "cell":
            self._toggle(self.item_tree.identify_row(event.y))

    def _set_all(self, state: bool) -> None:
        if self.working:
            return
        self.checked = {row for row, item in self.items.items() if item["leaf"]} if state else set()
        self._refresh_marks()

    def _browse(self) -> None:
        folder = filedialog.askdirectory(parent=self.window.root, title="Publish into",
                                         initialdir=self.folder.get() or None)
        if folder:
            self.folder.set(folder)

    # ---- publishing and flattening ----

    def _settings(self) -> tuple[str, int, str, bool]:
        """ (folder, dpi, PIL mode, lossless), checked before anything is published. """
        folder = self.folder.get().strip()
        if not folder:
            raise ValueError("Pick the folder to publish into.")
        if not os.path.isdir(folder):
            raise ValueError(f"The folder does not exist: {folder}")
        try:
            dpi = int(float(self.dpi.get().strip()))
        except ValueError:
            dpi = 0
        if not MIN_DPI <= dpi <= MAX_DPI:
            raise ValueError(f"Give the resolution as a number of DPI from {MIN_DPI} to {MAX_DPI}, e.g. 200.")
        return folder, dpi, COLOUR_MODES[self.colour.get()], self.compression.get().startswith("Lossless")

    def _set_working(self, working: bool) -> None:
        self.working = working
        self.stop_requested = False
        for button in (self.publish_button, self.export_button):
            button.state(["disabled"] if working else ["!disabled"])
        if not working and not self.rows:
            self.export_button.state(["disabled"])
        self.stop_button.state(["!disabled"] if working else ["disabled"])
        self.set_box.state(["disabled"] if working else ["!disabled"])
        self.window.root.configure(cursor="watch" if working else "")

    def stop(self) -> None:
        self.stop_requested = True
        self.window.set_status("Stopping after this page...", "warning")

    def _check_stop(self, text: str, done: int, total: int) -> None:
        if show_progress(text, done, total):
            self.stop_requested = True
        self.window.root.update()
        if self.stop_requested:
            raise StopRequested()

    def publish(self) -> None:
        name = self.set_name.get()
        if not name:
            self.window.set_status("The project has no Publisher Sets.", "warning")
            return
        leaves = [row for row, item in self.items.items() if item["leaf"]]
        if not self.checked:
            self.window.set_status("Check at least one item to publish.", "warning")
            return
        try:
            folder, dpi, mode, lossless = self._settings()
        except ValueError as e:
            self.window.set_status(str(e), "error")
            return

        parameters = {"publisherSetName": name, "outputPath": folder}
        if len(self.checked) < len(leaves):
            parameters["selectedNavigatorItemIds"] = [
                {"navigatorItemId": {"guid": row}} for row in leaves if row in self.checked]

        self.rows = []
        self.result_tree.delete(*self.result_tree.get_children())
        self._set_working(True)
        try:
            self.window.set_status(f"Publishing {name}... A large set takes minutes; Archicad is busy meanwhile.")
            show_progress(f"Publishing {name}...")
            self.window.root.update()
            answer = run_tapir("PublishPublisherSet", parameters)
            written = answer.get("writtenFiles")
            if written is None:
                raise ArchicadError("Archicad published the set, but Tapir could not list the files it wrote "
                                    "(the folder holds more than 20000 files and folders?). Pick an empty folder.")
            self._flatten_all(folder, [path for path in written if os.path.isfile(path)], dpi, mode, lossless)
        finally:
            end_progress()
            self._set_working(False)

    def _flatten_all(self, folder: str, written: list[str], dpi: int, mode: str, lossless: bool) -> None:
        pdfs = [path for path in written if path.lower().endswith(".pdf")]
        for path in written:
            if path not in pdfs:
                self._add_row(folder, path, None, os.path.getsize(path), None, "Skipped: not a PDF", "skipped")
        if not pdfs:
            self.window.set_status("Archicad wrote no PDF. The publisher set's items publish to other formats, "
                                   "or Archicad wrote nothing.", "warning")
            return

        page_counts = {}
        for path in pdfs:
            try:
                document = pdfium.PdfDocument(path)
                page_counts[path] = len(document)
                document.close()
            except (pdfium.PdfiumError, OSError) as e:
                page_counts[path] = 0
                print(f"Cannot open {path}: {e}")
        total = sum(page_counts.values())

        done = 0
        before_total = after_total = flattened = failed = 0
        stopped = False
        for path in pdfs:
            before = os.path.getsize(path)
            if stopped:
                self._add_row(folder, path, page_counts[path] or None, before, None, "Not flattened: stopped", "skipped")
                continue
            try:
                target = self._flatten(path, dpi, mode, lossless, done, total)
            except StopRequested:
                stopped = True
                self._add_row(folder, path, page_counts[path] or None, before, None, "Not flattened: stopped", "skipped")
                continue
            except (pdfium.PdfiumError, OSError, ValueError, MemoryError) as e:
                failed += 1
                done += page_counts[path]
                print(f"Cannot flatten {path}: {e}")
                self._add_row(folder, path, page_counts[path] or None, before, None, f"Failed: {e}", "failed")
                continue
            done += page_counts[path]
            after = os.path.getsize(target)
            flattened += 1
            before_total += before
            after_total += after
            result = "Flattened, original replaced" if target == path else f"Flattened: {os.path.basename(target)}"
            self._add_row(folder, path, page_counts[path], before, after, result, "ok", target)

        summary = (f"Flattened {flattened} PDF(s): {format_size(before_total)} as vectors, "
                   f"{format_size(after_total)} flattened.") if flattened else "No PDF was flattened."
        if stopped:
            self.window.set_status(f"Stopped. {summary}", "warning")
        elif failed:
            self.window.set_status(f"{summary} {failed} could not be flattened; see the table.", "warning")
        else:
            self.window.set_status(summary, "ok")

    def _flatten(self, path: str, dpi: int, mode: str, lossless: bool, done: int, total: int) -> str:
        """ Writes the flattened PDF of path and returns its path. """
        stem, _extension = os.path.splitext(path)
        target = f"{stem}{FLATTENED_SUFFIX}.pdf" if self.keep_originals.get() else path
        temporary = stem + TEMP_SUFFIX
        name = os.path.basename(path)
        document = pdfium.PdfDocument(path)
        writer = None
        try:
            page_count = len(document)
            if not page_count:
                raise ValueError("the PDF has no pages")
            writer = ImagePdfWriter(temporary)
            for index in range(page_count):
                self._check_stop(f"Flattening {name}, page {index + 1} of {page_count}", done + index, total)
                self.window.set_status(f"Flattening {name}, page {index + 1} of {page_count}...")
                page = document[index]
                try:
                    width, height = page.get_size()
                    bitmap = page.render(scale=dpi / 72, grayscale=mode != "RGB", fill_color=(255, 255, 255, 255),
                                         draw_annots=True)
                    try:
                        # converted (a copy) before the bitmap is closed, as to_pil may share the bitmap's memory
                        image = bitmap.to_pil()
                        image = (image.convert("L").convert("1", dither=Image.Dither.NONE) if mode == "1"
                                 else image.convert(mode))
                    finally:
                        bitmap.close()
                finally:
                    page.close()
                writer.add_page(width, height, image, lossless)
                del image
            writer.close()
            writer = None
            document.close()  # before replacing the file: Windows does not replace an open file
            os.replace(temporary, target)
        except BaseException:
            if writer is not None:
                writer.abandon()
            document.close()
            if os.path.exists(temporary):
                os.remove(temporary)
            raise
        return target

    def _add_row(self, folder: str, path: str, pages: int | None, before: int | None, after: int | None,
                 result: str, tag: str, target: str | None = None) -> None:
        try:
            shown = os.path.relpath(path, folder)
        except ValueError:
            shown = path
        change = round((after - before) / before * 100, 1) if before and after is not None else ""
        self.rows.append({"file": shown, "pages": pages, "before": before, "after": after, "change": change,
                          "result": result, "target": os.path.relpath(target, folder) if target else ""})
        self.result_tree.insert("", "end", values=(shown, pages or "", format_size(before), format_size(after), result),
                                tags=(tag,))
        self.window.root.update_idletasks()

    # ---- export ----

    def export(self) -> None:
        if not self.rows:
            self.window.set_status("Publish and flatten first; then the table can be exported.", "warning")
            return
        default = f"Flattened PDFs {datetime.datetime.now():%Y-%m-%d %H-%M}.xlsx"
        path = filedialog.asksaveasfilename(parent=self.window.root, title="Export the table", filetypes=FILE_TYPES,
                                            defaultextension=".xlsx", initialfile=default,
                                            initialdir=self.folder.get() or None)
        if not path:
            return
        headers = ["File", "Pages", "Size before (MB)", "Size after (MB)", "Change (%)", "Result", "Flattened file"]
        rows = [[row["file"], row["pages"] or "", megabytes(row["before"]), megabytes(row["after"]), row["change"],
                 row["result"], row["target"]] for row in self.rows]
        try:
            write_table(path, headers, rows, sheet_name="Flattened PDFs")
        except OSError as e:
            self.window.set_status(f"Cannot write {path}: {e}", "error")
            return
        self.window.set_status(f"Saved the table to {Path(path).name}.", "ok")

    def can_close(self) -> bool:
        if self.working:
            self.stop()
            return False
        return True

    def run(self) -> None:
        self.window.run(on_start=self.load, can_close=self.can_close)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    FlattenedPdfPublisher().run()
