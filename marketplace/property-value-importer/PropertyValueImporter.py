# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "import-export"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "2.0.0"
# changes = "model"
# ///

"""
Property Value Importer

Reads a CSV or Excel (.xlsx) file in the layout of the Property Value Exporter and writes
its values into the properties of the elements, after showing what would change.

The file needs a header row. The columns are:
  GUID        identifies the element (optional when there is an Element ID column)
  Element ID  identifies the element when the row has no GUID
  Type, Story ignored (the exporter writes them for reading)
  then one column per property, headed "<property group>: <property name>"
An empty cell leaves the value as it is. Only cells that differ from the current value are
listed. Nothing is written until the preview has been confirmed; then one
SetPropertyValuesOfElements call writes all values in one Undo step. Lengths, areas, volumes and
angles are read in the project's calculation units, or in SI units for a file with precise numbers,
and sent to Archicad in SI units, the only ones SetPropertyValuesOfElements reads.
"""

import csv
import io
import math
import os
import re
import zipfile
import tkinter as tk
import xml.etree.ElementTree as ET
from decimal import Decimal
from tkinter import filedialog, ttk

from utilities.archicad import ArchicadError, batched, get_details_of_elements, get_elements, run_command, run_tapir
from utilities.ui import ScriptWindow, make_tree, require_archicad

SCRIPT_NAME = "Property Value Importer"
FIXED_HEADERS = {"guid", "element id", "type", "story"}
# the propertyValueType of GetAllProperties whose values are read and compared as numbers
NUMBER_TYPES = {"Integer", "Real"}
UNDEFINED = "<Undefined>"  # what GetPropertyValuesOfElements, and so the exporter, gives for an undefined value
# the units of GetCalculationUnits in m, m² and m³; the feet and inch lengths and the angles are read by their marks
UNIT_FACTORS = {
    "Meter": 1.0, "Decimeter": 0.1, "Centimeter": 0.01, "Millimeter": 0.001,
    "SquareMeter": 1.0, "SquareCentimeter": 1e-4, "SquareMillimeter": 1e-6, "SquareFoot": 0.09290304,
    "SquareInch": 0.00064516,
    "CubicMeter": 1.0, "Liter": 1e-3, "CubicCentimeter": 1e-6, "CubicMillimeter": 1e-9, "CubicFoot": 0.028316846592,
    "CubicInch": 1.6387064e-5, "CubicYard": 0.764554857984, "Gallon": 0.0037854,  # the gallon Archicad counts with
}
FOOT, INCH = 0.3048, 0.0254
SI_UNITS = {"length": {"unit": "Meter"}, "area": {"unit": "SquareMeter"}, "volume": {"unit": "CubicMeter"},
            "angle": {"unit": "DecimalDegree"}}
MAX_PREVIEW_ROWS = 5000
SPREADSHEET_NS = "{http://schemas.openxmlformats.org/spreadsheetml/2006/main}"
RELATIONSHIP_NS = "{http://schemas.openxmlformats.org/officeDocument/2006/relationships}"
PACKAGE_RELATIONSHIP_NS = "{http://schemas.openxmlformats.org/package/2006/relationships}"


def property_header(prop: dict) -> str:
    """ The column heading the Property Value Exporter writes. """
    return f"{prop.get('propertyGroupName', '')}: {prop.get('propertyName', '')}"


# ---- reading the file ----

def read_csv(path: str) -> list[list[str]]:
    with open(path, newline="", encoding="utf-8-sig") as file:
        text = file.read()
    first_line = text.split("\n", 1)[0]
    delimiter = ";" if first_line.count(";") > first_line.count(",") else ","
    return [row for row in csv.reader(io.StringIO(text, newline=""), delimiter=delimiter)]


def _column_index(reference: str) -> int:
    letters = re.match(r"[A-Za-z]+", reference)
    index = 0
    for char in (letters.group(0).upper() if letters else "A"):
        index = index * 26 + ord(char) - 64
    return index - 1


def _text_of(element: ET.Element | None) -> str:
    if element is None:
        return ""
    # the text itself and its formatted runs, not the phonetic readings (rPh) Japanese Excel adds
    runs = element.findall(f"{SPREADSHEET_NS}t") + element.findall(f"{SPREADSHEET_NS}r/{SPREADSHEET_NS}t")
    return "".join(t.text or "" for t in runs)


def _excel_number(value: str) -> str:
    """ A number cell as Excel shows it: 15 digits, no exponent (the file holds 1E-3 or 2.4500000000000002). """
    try:
        return format(Decimal(f"{float(value):.15g}"), "f")
    except (ValueError, OverflowError):
        return value


def read_xlsx(path: str) -> list[list[str]]:
    """ The first sheet of the workbook as rows of text. """
    with zipfile.ZipFile(path) as archive:
        names = set(archive.namelist())
        shared: list[str] = []
        if "xl/sharedStrings.xml" in names:
            root = ET.fromstring(archive.read("xl/sharedStrings.xml"))
            shared = [_text_of(si) for si in root.iter(f"{SPREADSHEET_NS}si")]
        sheet_path = None
        if "xl/workbook.xml" in names and "xl/_rels/workbook.xml.rels" in names:
            workbook = ET.fromstring(archive.read("xl/workbook.xml"))
            first = next(workbook.iter(f"{SPREADSHEET_NS}sheet"), None)
            if first is not None:
                relationship_id = first.get(f"{RELATIONSHIP_NS}id")
                for rel in ET.fromstring(archive.read("xl/_rels/workbook.xml.rels")).iter(f"{PACKAGE_RELATIONSHIP_NS}Relationship"):
                    if rel.get("Id") == relationship_id:
                        target = rel.get("Target", "").lstrip("/")
                        sheet_path = target if target.startswith("xl/") else f"xl/{target}"
        if sheet_path not in names:
            sheets = sorted(n for n in names if n.startswith("xl/worksheets/") and n.endswith(".xml"))
            if not sheets:
                raise ValueError("The workbook has no sheet.")
            sheet_path = sheets[0]
        rows: list[list[str]] = []
        for row in ET.fromstring(archive.read(sheet_path)).iter(f"{SPREADSHEET_NS}row"):
            cells: dict[int, str] = {}
            for position, cell in enumerate(row.iter(f"{SPREADSHEET_NS}c")):
                column = _column_index(cell.get("r", "")) if cell.get("r") else position
                kind = cell.get("t")
                if kind == "inlineStr":
                    value = _text_of(cell.find(f"{SPREADSHEET_NS}is"))
                else:
                    v = cell.find(f"{SPREADSHEET_NS}v")
                    value = v.text or "" if v is not None else ""
                    if kind == "s":
                        value = shared[int(value)] if value.isdigit() and int(value) < len(shared) else ""
                    elif kind == "b":
                        value = "True" if value == "1" else "False"
                    elif kind in (None, "n"):
                        value = _excel_number(value)
                cells[column] = value
            width = max(cells, default=-1) + 1
            rows.append([cells.get(i, "") for i in range(width)])
        return rows


def read_table(path: str) -> list[list[str]]:
    return read_xlsx(path) if path.lower().endswith(".xlsx") else read_csv(path)


# ---- comparing values ----

def _number(text: str, decimals: int | None = None) -> float | None:
    """ The number in text, with '.' or ',' as the decimal separator, or None. The other one, or one that repeats,
    groups the thousands. So does a single one before three digits when Archicad shows no decimals (decimals 0). """
    cleaned = re.sub(r"[\s']", "", text).replace("−", "-")
    if not re.fullmatch(r"[-+]?(\d+([.,]\d+)*[.,]?|[.,]\d+)([eE][-+]?\d+)?", cleaned):
        return None
    decimal = cleaned[max(cleaned.rfind("."), cleaned.rfind(","))] if re.search(r"[.,]", cleaned) else ""
    other = {".": ",", ",": ".", "": ""}[decimal]
    if decimal and other in cleaned:
        if cleaned.count(decimal) > 1:
            return None
        cleaned = cleaned.replace(other, "")
    elif decimal and (cleaned.count(decimal) > 1
                      or (decimals == 0 and re.fullmatch(r"[-+]?[1-9]\d{0,2}[.,]\d{3}", cleaned))):
        return float(cleaned.replace(decimal, ""))
    return float(cleaned.replace(",", "."))


def _feet_and_inches(text: str, unit: str) -> float | None:
    """ The meters in 4'-1 1/2", 4.05' or 49"; a number without a mark is in feet, or in inches in an inch unit. """
    match = re.fullmatch(r"""([-+]?)\s*(?:([\d.,]+)\s*')?\s*-?\s*(?:([\d.,]+)?(?:\s*(?<![\d.,])(\d+)/(\d+))?\s*")?""", text.strip())
    if not match or not any(match.groups()[1:]):
        number = _number(text)
        return None if number is None else number * (INCH if unit in ("FracInch", "DecInch") else FOOT)
    sign, feet, inches, top, bottom = match.groups()
    numbers = [_number(part or "0", 0 if unit.endswith("FracInch") else None) for part in (feet, inches)]
    if None in numbers or bottom and not int(bottom):
        return None
    meters = numbers[0] * FOOT + (numbers[1] + (int(top) / int(bottom) if top else 0)) * INCH
    return -meters if sign == "-" else meters


def _degrees(text: str, unit: str) -> float | None:
    """ The decimal degrees in 12.5°, 12° 30' 36", 13.9G, 0.2183R or N 77° 29' 24" E. """
    text = text.strip()
    bearing = re.fullmatch(r"([NS])(.*)([EW])", text, re.IGNORECASE) if unit == "Surveyors" else None
    if bearing:
        angle = _degrees(bearing.group(2), "DegreeMinSec")
        if angle is None:
            return None
        north, east = bearing.group(1).upper() == "N", bearing.group(3).upper() == "E"
        return (90 - angle if east else 90 + angle) if north else (270 + angle if east else 270 - angle)
    match = re.fullmatch(r"""([-+]?)\s*([\d.,]+)\s*°(?:\s*([\d.,]+)\s*')?(?:\s*([\d.,]+)\s*")?""", text)
    if match:
        parts = [_number(part or "0") for part in match.groups()[1:]]
        if None in parts:
            return None
        angle = parts[0] + parts[1] / 60 + parts[2] / 3600
        return -angle if match.group(1) == "-" else angle
    mark, factor = {"Grad": ("G", 0.9), "Radian": ("R", 180 / math.pi)}.get(unit, ("", 1.0))
    number = _number(text[:-1] if mark and text.upper().endswith(mark) else text)
    return None if number is None else number * factor


def si_numbers(text: str, prop: dict, units: dict) -> list[float] | None:
    """ The numbers of a value in m, m², m³ or degrees, read in the given units: one, or those of a list.
    None when the text is not such a value. """
    measure = prop.get("propertyMeasureType", "").lower()
    unit, decimals = units.get(measure, {}).get("unit", ""), units.get(measure, {}).get("decimals")
    is_list = prop.get("propertyCollectionType") == "List"
    numbers = []
    for part in text.split(";") if is_list else [text]:
        if measure == "angle":
            number = _degrees(part, unit)
        elif measure == "length" and unit not in UNIT_FACTORS:
            number = _feet_and_inches(part, unit)
        else:
            number = _number(part, 0 if prop.get("propertyValueType") == "Integer" else decimals)
            if number is not None:
                number *= UNIT_FACTORS.get(unit, 1.0)
        if number is None or prop.get("propertyValueType") == "Integer" and number != round(number):
            return None
        numbers.append(number)
    return numbers


def is_number_property(prop: dict) -> bool:
    return prop.get("propertyValueType") in NUMBER_TYPES and prop.get("propertyCollectionType", "Single") in ("Single", "List")


def same_value(current: str, new: str, prop: dict, units: dict) -> bool:
    """ Whether writing new would change nothing. Only number properties compare as numbers ("2,50" is 2.5); in a
    text, "007" and "7" are different values. """
    if current.strip() == new.strip():
        return True
    if prop.get("propertyValueType") == "Boolean":
        return current.strip().lower() == new.strip().lower()  # Excel writes TRUE for True
    if not is_number_property(prop):
        return False
    a, b = si_numbers(current, prop, units), si_numbers(new, prop, units)
    return a is not None and b is not None and len(a) == len(b) and all(
        abs(x - y) <= 1e-9 * max(1.0, abs(x), abs(y)) for x, y in zip(a, b))


class PropertyValueImporter:
    def __init__(self):
        self.window = ScriptWindow(
            SCRIPT_NAME,
            "Reads a CSV or Excel file written by the Property Value Exporter and writes its values into "
            "the properties of the elements. Open the file to see what would change; nothing is written "
            "until you press Write to Archicad and confirm.",
            min_width=860, min_height=560)
        self.properties: list[dict] = []
        self.changes: list[dict] = []
        self.path = ""
        self.file_name = ""
        self._build_body()
        self.window.add_button("Open file...", self.open_file)
        self.write_button = self.window.add_button("Write to Archicad", self.write, primary=True)
        self.write_button.state(["disabled"])

    def _build_body(self) -> None:
        body = self.window.body
        body.rowconfigure(0, weight=1)
        self.tree = make_tree(body, [("element", "Element ID", 110, "w"), ("property", "Property", 220, "w"),
                                     ("current", "Current", 130, "w"), ("new", "New", 130, "w"),
                                     ("result", "Result", 260, "w")], height=16)
        self.tree.container.grid(row=0, column=0, sticky="nsew")
        self.tree.tag_configure("problem", foreground="#b00020")
        self.tree.tag_configure("done", foreground="#1b7f3b")
        self.si_units = tk.BooleanVar(value=False)
        ttk.Checkbutton(body, text="The file was exported with Precise numbers (SI units: m, m², m³, degrees)",
                        variable=self.si_units, command=self.window.guarded(self.read_file)).grid(
            row=1, column=0, sticky="w", pady=(8, 0))

    def load_properties(self) -> None:
        with self.window.busy("Reading the properties..."):
            properties = run_tapir("GetAllProperties").get("properties", [])
        self.properties = [p for p in properties if "propertyId" in p]
        self.window.set_status("Press Open file... and choose the CSV or Excel file.")

    # ---- reading and previewing ----

    def _show(self, rows: list[tuple]) -> None:
        self.tree.delete(*self.tree.get_children())
        for index, (values, tag) in enumerate(rows[:MAX_PREVIEW_ROWS]):
            self.tree.insert("", "end", iid=str(index), values=values, tags=(tag,) if tag else ())

    def _read_current(self, guids: list[str], property_ids: list[dict]) -> dict[str, list[dict | None]]:
        """ By element GUID, one item per property: {"value": text, "available": bool}, or None when unreadable. """
        current: dict[str, list[dict | None]] = {}
        with_availability = True
        for chunk in batched([{"elementId": {"guid": g}} for g in guids], 500):
            parameters = {"elements": chunk, "properties": property_ids, "useSIUnits": self.si_units.get()}
            if with_availability:
                try:
                    result = run_tapir("GetPropertyValuesOfElements", {**parameters, "includeAvailability": True})
                except ArchicadError:
                    # Add-Ons before includeAvailability reject the parameter
                    with_availability = False
            if not with_availability:
                result = run_tapir("GetPropertyValuesOfElements", parameters)
            for element, entry in zip(chunk, result.get("propertyValuesForElements", [])):
                items = entry.get("propertyValues") or []
                row: list[dict | None] = []
                for item in items:
                    available = item.get("isAvailable", True)
                    if "propertyValue" in item:
                        value = item["propertyValue"].get("value", "")
                        row.append({"value": value if isinstance(value, str) else str(value), "available": available})
                    else:
                        row.append({"value": "", "available": available and "error" not in item})
                row += [None] * (len(property_ids) - len(row))
                current[element["elementId"]["guid"]] = row
        return current

    def open_file(self) -> None:
        path = filedialog.askopenfilename(parent=self.window.root, title="Open the property values",
                                          filetypes=[("Excel or CSV", "*.xlsx *.csv"), ("All files", "*.*")])
        if path:
            self.path = path
            self.read_file()

    def _options_of(self, props: list[dict]) -> dict[str, set[str]]:
        """ The options of the multiple choice properties, by property GUID. """
        chosen = [p for p in props if p.get("propertyCollectionType") == "MultipleChoiceEnumeration"]
        if not chosen:
            return {}
        details = run_command("GetDetailsOfProperties", {
            "properties": [{"propertyId": p["propertyId"]} for p in chosen]}).get("propertyDefinitions", [])
        return {p["propertyId"]["guid"]: {o["enumValue"].get("displayValue", "") for o in
                                          d["propertyDefinition"].get("possibleEnumValues", [])}
                for p, d in zip(chosen, details) if "propertyDefinition" in d}

    def _value_to_write(self, prop: dict, new: str, units: dict, options: dict[str, set[str]]) -> tuple[dict, str]:
        """ The value fields of the SetPropertyValuesOfElements item for new, or ({}, why it cannot be written). """
        if new == UNDEFINED:
            return {"valueStatus": "UserUndefined"}, ""
        if is_number_property(prop):
            numbers = si_numbers(new, prop, units)
            if numbers is None:
                whole = "whole " if prop.get("propertyValueType") == "Integer" else ""
                unit = units.get(prop.get("propertyMeasureType", "").lower(), {}).get("unit")
                return {}, f"Not a {whole}number" + (f" in the unit {unit}" if unit else "")
            is_integer = prop.get("propertyValueType") == "Integer"
            return {"propertyValue": {"value": "; ".join(str(int(n)) if is_integer else repr(n) for n in numbers)}}, ""
        known = options.get(prop["propertyId"]["guid"])
        if known and new not in known:
            unknown = [part.strip() for part in new.split(";") if part.strip() not in known]
            if unknown:
                return {}, f"No such option: {', '.join(unknown)}"
        return {"propertyValue": {"value": new}}, ""

    def read_file(self) -> None:
        path = self.path
        if not path:
            return
        self.write_button.state(["disabled"])
        self.changes = []
        try:
            table = read_table(path)
        except (OSError, ValueError, zipfile.BadZipFile, ET.ParseError, csv.Error, UnicodeDecodeError) as e:
            self.window.set_status(f"Cannot read {os.path.basename(path)}: {e}", "error")
            return
        self.file_name = os.path.basename(path)
        table = [row for row in table if any(cell.strip() for cell in row)]
        if len(table) < 2:
            self.window.set_status(f"{self.file_name} has no data rows.", "warning")
            return

        # the columns
        by_header: dict[str, list[dict]] = {}  # Archicad has some built-in properties with the same heading
        for prop in self.properties:
            by_header.setdefault(property_header(prop).strip().lower(), []).append(prop)
        header = [cell.strip() for cell in table[0]]
        guid_column = next((i for i, h in enumerate(header) if h.lower() == "guid"), None)
        id_column = next((i for i, h in enumerate(header) if h.lower() == "element id"), None)
        if guid_column is None and id_column is None:
            self.window.set_status(f"{self.file_name} needs a GUID or an Element ID column.", "error")
            return
        property_columns: list[tuple[int, list[dict]]] = []
        unknown: list[str] = []
        seen: set[str] = set()
        for index, name in enumerate(header):
            if not name or name.lower() in FIXED_HEADERS:
                continue
            props = by_header.get(name.lower())
            if props is None or name.lower() in seen:
                unknown.append(name)
                continue
            seen.add(name.lower())
            property_columns.append((index, props))
        for name in unknown:
            print(f"Column skipped (no such property, or the column is repeated): {name}")
        if not property_columns:
            self.window.set_status(f"No column of {self.file_name} is a property of this project "
                                   f"(headed like \"Group: Name\").", "error")
            return

        with self.window.busy("Reading the elements..."):
            units = SI_UNITS if self.si_units.get() else run_tapir("GetCalculationUnits")
            all_props = [prop for _, props in property_columns for prop in props]
            options = self._options_of(all_props)
            elements = get_elements("project")
            details = get_details_of_elements(elements, ["id"])
            guid_ids = {e["elementId"]["guid"]: d.get("id", "") for e, d in zip(elements, details)}
            by_element_id: dict[str, list[str]] = {}
            for guid, element_id in guid_ids.items():
                if element_id:
                    by_element_id.setdefault(element_id, []).append(guid)

            def cell(row: list[str], column: int | None) -> str:
                return row[column].strip() if column is not None and column < len(row) else ""

            rows_out: list[tuple] = []  # (values, tag) problems that need no property
            matched: list[tuple[str, str, list[str]]] = []  # (guid, label, row)
            used: set[str] = set()
            for number, row in enumerate(table[1:], start=2):
                guid, element_id = cell(row, guid_column), cell(row, id_column)
                label = element_id or guid
                if guid and guid in guid_ids:
                    target = guid
                elif guid:
                    rows_out.append(((label, "", "", "", f"Row {number}: no element with this GUID"), "problem"))
                    continue
                elif element_id:
                    candidates = by_element_id.get(element_id, [])
                    if not candidates:
                        rows_out.append(((label, "", "", "", f"Row {number}: no element with this Element ID"), "problem"))
                        continue
                    if len(candidates) > 1:
                        rows_out.append(((label, "", "", "", f"Row {number}: Element ID used by {len(candidates)} elements"), "problem"))
                        continue
                    target = candidates[0]
                else:
                    rows_out.append((("", "", "", "", f"Row {number}: neither GUID nor Element ID"), "problem"))
                    continue
                if target in used:
                    rows_out.append(((guid_ids[target] or label, "", "", "", f"Row {number}: element already in an earlier row, ignored"), "problem"))
                    continue
                used.add(target)
                matched.append((target, guid_ids[target] or label, row))

            property_ids = [{"propertyId": prop["propertyId"]} for prop in all_props]
            current = self._read_current([m[0] for m in matched], property_ids) if matched else {}

            changes: list[dict] = []
            change_rows: list[tuple] = []
            unchanged = 0
            for guid, label, row in matched:
                values = iter(current.get(guid, [None] * len(all_props)))
                for column, props in property_columns:
                    available = [(prop, now) for prop, now in zip(props, [next(values) for _ in props])
                                 if now is not None and now["available"]]
                    new = cell(row, column)
                    if not new:
                        continue
                    name = property_header(props[0])
                    if not available:
                        rows_out.append(((label, name, "", new, "Property not available for this element"), "problem"))
                        continue
                    if len(available) > 1:
                        rows_out.append(((label, name, "", new, "Several properties of this element have this name"), "problem"))
                        continue
                    prop, now = available[0]
                    fields, reason = self._value_to_write(prop, new, units, options)
                    if same_value(now["value"], new, prop, units):
                        unchanged += 1
                    elif reason:
                        rows_out.append(((label, name, now["value"], new, reason), "problem"))
                    else:
                        changes.append({"guid": guid, "property": prop, "fields": fields, "row": len(change_rows)})
                        change_rows.append(((label, name, now["value"], new, "Will change"), ""))

        self.changes = changes
        self._show(change_rows + rows_out)
        problems = len(rows_out)
        parts = [f"{len(changes)} value(s) would change", f"{unchanged} already the same"]
        if problems:
            parts.append(f"{problems} problem(s), not written")
        if unknown:
            parts.append(f"{len(unknown)} unknown column(s) skipped")
        shown = "" if len(change_rows) + problems <= MAX_PREVIEW_ROWS else f" Only the first {MAX_PREVIEW_ROWS} are listed."
        self.window.set_status(f"{self.file_name}: " + ", ".join(parts) + "." + shown,
                               "warning" if problems or unknown else "info")
        if changes:
            self.write_button.state(["!disabled"])

    # ---- writing ----

    def write(self) -> None:
        if not self.changes:
            self.window.set_status("Nothing to write. Open a file first.", "warning")
            return
        elements = len({c["guid"] for c in self.changes})
        if not self.window.ask_ok_cancel(
                SCRIPT_NAME, f"Write {len(self.changes)} value(s) into {elements} element(s) of the open project?\n\n"
                             "It is one Undo step in Archicad."):
            return
        parameters = {"elementPropertyValues": [
            {"elementId": {"guid": c["guid"]}, "propertyId": c["property"]["propertyId"],
             **c["fields"]} for c in self.changes]}
        with self.window.busy("Writing the values..."):
            results = run_tapir("SetPropertyValuesOfElements", parameters).get("executionResults", [])
        succeeded = failed = 0
        for change, result in zip(self.changes, results):
            iid = str(change["row"])
            if not self.tree.exists(iid):
                if result.get("success"):
                    succeeded += 1
                else:
                    failed += 1
                continue
            values = list(self.tree.item(iid, "values"))
            if result.get("success"):
                succeeded += 1
                values[4] = "Written"
                self.tree.item(iid, values=values, tags=("done",))
            else:
                failed += 1
                error = result.get("error") or {}
                values[4] = error.get("message", "Failed") if isinstance(error, dict) else str(error)
                self.tree.item(iid, values=values, tags=("problem",))
        self.changes = []
        self.write_button.state(["disabled"])
        self.window.set_status(f"Wrote {succeeded} value(s)" + (f"; {failed} could not be written (see Result)." if failed else "."),
                               "warning" if failed else "ok")

    def run(self) -> None:
        self.window.run(on_start=self.load_properties)


if __name__ == "__main__":
    require_archicad(SCRIPT_NAME)
    PropertyValueImporter().run()
