# Property Value Importer

Reads a CSV or Excel file in the layout of the
[Property Value Exporter](../property-value-exporter/) and writes its values into the properties of
the elements, after showing what would change. Export, edit the values in Excel, import.

## How to use it

1. Run the script. If the file was exported with *Precise numbers*, tick *The file was exported
   with Precise numbers*. Press *Open file...* and choose the `.xlsx` or `.csv` file.
2. The list shows each value that would change as *Current* → *New*, and the rows and cells that
   cannot be written, in red, with the reason: no element with that GUID or Element ID, an
   Element ID used by several elements, a property that is not available for the element, a text
   that is not a number (or not a whole number), an option the property does not have.
3. Press *Write to Archicad* and confirm. The *Result* column then says *Written* or why a value
   was refused (for example, the property is read-only for that element).

## The file

A header row, then one row per element. The columns *GUID*, *Element ID*, *Type* and *Story* are
what the exporter writes; the others are properties, headed `<group>: <name>` as in
Archicad (upper and lower case do not matter). A column that is not a property of the project is
skipped and listed in the palette's output.

- A row is matched by its GUID when it has one, otherwise by its Element ID. A row whose GUID is
  not in the project is not written, even when another element has its Element ID.
- An empty cell leaves the value as it is; `<Undefined>`, which the exporter writes for a value that
  is not set, makes the value undefined. A value equal to the current one is not listed
  (in a number property `2,50` equals `2.5`; in a text property `007` and `7` are different).
- CSV: UTF-8 (Excel's "CSV UTF-8"), separated by a comma or a semicolon (found from the header
  line). Excel: the first sheet.
- Lengths, areas, volumes and angles are in the project's calculation units (*Project Preferences >
  Calculation Units*), the ones the exporter writes, such as `1,235` in millimeters, `4'-1"` or
  `12° 30'`. With *The file was exported with Precise numbers* they are in m, m², m³ and degrees.
- `.` or `,` can be the decimal separator. With both, the last one is; a separator that repeats
  groups the thousands. `1,235` is 1235 in a whole number property and in a unit the project shows
  without decimals, otherwise 1.235.

## Settings

- *The file was exported with Precise numbers (SI units: m, m², m³, degrees)*: off.

## What it changes

The property values listed in the preview, in the open project, in one Undo step, and only after
you confirm. It writes no file.

## Limits

- Displayed values are rounded: a length shown as `1.23` that you move to another element is written
  as 1.23, not 1.2345. Export with *Precise numbers* to carry the exact numbers over.
- A column whose name several properties of the element have is not written for that element.
- A value Archicad cannot convert to the property's type, or a read-only property, is refused for
  that value only; the rest is written.
- Only elements of the open project match; a GUID or Element ID from another project does not.
- Works in Archicad 25 to 30 with Tapir 2.0.0 or later.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @parikshit99 in #2006, written with the Tapir issue bot.
