# Curtain Wall Panel Numbering

Numbers every panel of your curtain walls by where it sits on the facade: each curtain wall's panels
are sorted into rows (by height) and columns (along the curtain wall), and each panel gets an ID such
as `CW1-A03` (curtain wall CW1, row A, column 3). The IDs go to the panels' Element ID, a label can be
placed on each panel, and the panels are listed with their size, area and class in a table you can
save to Excel or CSV, with a count of the panels of each class and size for the fabricator.

## How to use it

1. Select the curtain walls to number (or pick *Current story* or *Whole project* in the window).
2. Run the script. It reads the panels at once and shows the preview: each panel with its curtain
   wall, row, column, current and new ID, class, width, height and area. Below it, the panels of each
   class and size are counted. Change the pattern, rows, columns, units or tolerance and the preview
   follows; after a change of *Curtain walls* or *Outside face*, of the selection or of the model,
   press *Read panels* to read the model again.
3. *Write IDs* asks first, then writes the new IDs to the panels' Element ID in one Undo step. With
   *Also place a label on each panel* ticked it then places a label on every panel in the current
   window (open the elevation first to label the panels there).
4. *Export...* saves the table as an Excel workbook (`.xlsx`, a *Panels* sheet and a *Summary* sheet of
   the classes and sizes) or as a CSV file (the panels only).

Running it again after a change to the facade renumbers every panel from the same pattern, so the IDs
always follow the current facade.

## Settings

The settings are kept for the next run, in `Documents/Tapir/CurtainWallPanelNumbering.json`.

- *Curtain walls*: *Selected curtain walls* (default), *Current story* (the curtain walls whose home story
  it is, not those of another story that only show on it) or *Whole project*.
- *ID pattern*: `{wall}-{row}{column}` (default). `{wall}` is the curtain wall's Element ID (`CW1`, ...
  in the order read when it has none), `{row}` and `{column}` the panel's row and column, `{segment}`
  the number of the curtain wall segment the panel is on (1 for the first). Anything else is kept as
  you type it.
- *Rows*: *Letters (A, B, C)* (default; after Z come AA, AB, ...) or *Numbers (1, 2, 3)*, with
  *Digits of row numbers* (1: `1`, 2: `01`).
- *Rows counted from the*: *Bottom* (default) or *Top*.
- *Columns counted from the*: *Left* (default) or *Right*, as you see the facade from outside. Columns
  run along the whole curtain wall, segment after segment, so the columns of a corner curtain wall
  continue round the corner.
- *Digits of columns*: 2 (`03`).
- *Outside face*: which side of the curtain wall is its outside, for left and right:
  - *Automatic (away from the building)* (default): the side facing away from the middle of all the
    walls and curtain walls of the project. When that cannot be told (a curtain wall standing alone,
    or through the middle of the building), the right of the reference line is taken and the status
    line names the curtain wall.
  - *Left of the reference line* / *Right of the reference line*, walking along it from where you
    started drawing it to its end, for every curtain wall read.
- *Units*: *Metric (mm, m²)* (default) or *Imperial (ft-in, sq ft)*, for the table, the export and the
  tolerance.
- *Tolerance*: 100 mm (4 in). Panels whose centres are closer than this, in height or along the curtain
  wall, share a row or a column, so panels that are not quite aligned are numbered together. Use less
  than the smallest panel.
- *Also place a label on each panel, in the current window, with*: off. *The new ID as text* places a
  text label with the ID; *The Label tool's settings* places the label the Label tool is set to, so a
  label with an ID autotext follows later renumbering on its own.

## How it works

- The panels of each curtain wall are read with `GetSubelementsOfHierarchicalElements` and
  `GetDetailsOfElements`: the panel's 3D centre (`centroid`), its segment (`segmentIndex`), class
  (`className`) and outline (`polygonCoordinates`, with `homeStoryLevel` for absolute heights).
- Rows: the panels' centre heights, grouped with the tolerance, over the whole curtain wall, so a row
  runs round its corners.
- Columns: on each segment, the panels' centres measured along the segment's reference line, grouped
  with the tolerance; then the segments one after the other.
- Width, height and area are measured in the panel's own plane: the width along the curtain wall, the
  height up the panel (the slope of a slanted curtain wall).
- The summary counts the panels of the same class with the same width and height (to the mm, or 1/16
  in).

## What it changes

*Write IDs* changes the Element ID of the panels whose ID differs from the new one, in one Undo step,
after asking. With the label option it then places one label per panel in the current window, as a
second Undo step. Labels placed by an earlier run are not removed: delete them before you label again,
or use an ID autotext label, which follows the new IDs without placing new labels.
Reading and the preview change nothing. *Export...* writes one file, where you choose in the save
dialog (default name `Curtain wall panels <date> <time>.xlsx`). The settings are saved in
`Documents/Tapir/CurtainWallPanelNumbering.json`.

## Limits

- Hidden and degenerate panels are left out and counted in the status line, as are panels that cannot
  be read.
- Doors and windows placed as curtain wall panels are numbered like the other panels; their class shows
  which they are, so they can be filtered out of the schedule.
- A panel twice as wide as its neighbours gets a column of its own when its centre falls between theirs
  by more than the tolerance; a bigger tolerance joins it to one of them.
- Curved segments are measured along the chord of the segment, so one that curves through more than half a
  circle is not numbered in order: split it into shorter segments.
- Rows go by height, so the panels of a horizontal curtain wall (a ceiling) all share row A; the status line
  warns of the repeated IDs.
- Two curtain walls with the same Element ID give their panels the same IDs: the status line warns of
  repeated IDs.
- Needs Tapir 3.0.0 or later (the panel's `centroid`), in Archicad 25 to 30.
- It needs the `utilities/` and `aclib/` folders of [`builtin-scripts/`](../../builtin-scripts/) next
  to it (see [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).
- Teamwork: the curtain walls must be reserved to write their panels' IDs.

## Credits

Requested by @parikshit99 in #4181, written with the Tapir issue bot.
