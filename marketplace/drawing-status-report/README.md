# Drawing Status Report

Lists every drawing placed on the layouts and master layouts of the Layout Book with the columns of Archicad's
Drawing Manager, so you see which drawings are out of date. You can export the list, or update
the drawings you choose.

## How to use it

1. Open the project and run the script. With Tapir 2.0.2 or later it reads every drawing in one
   pass, without opening any layout. With an older Tapir it opens each layout in turn to read its
   drawings (those give a drawing's data only from its own layout), then goes back to the window
   you were in.
2. The window lists each drawing with the layout or master layout it is placed on (*Placed on*,
   a master layout marked "(master layout)"), custom name, status (OK, Modified, Not checked or
   Not available for master layouts), update type (Auto or Manual), whether it is stored in the project, its source and
   its path. *Only drawings that are not up to date* hides the drawings that are OK.
   *Not checked* is the Drawing Manager's Unknown: a drawing never generated, or one whose status
   Archicad has not worked out yet, as right after the project is opened or a layout is opened.
   **The status is the one Archicad worked out last**: a drawing reads OK until Archicad checks it
   again, also when the model was changed since. Press *Check Status* in the Drawing Manager to
   work the statuses out, then press *Refresh*. A drawing on a master layout for which Archicad
   gives no status reads *Not available for master layouts* (see Limits); it is not counted or
   listed as not up to date.
3. To update drawings, select their rows and press *Update drawings...*; with no row selected,
   every listed drawing with the status Modified is updated. The script shows which drawings it
   will update and asks first, then reads the list again.
4. *Export...* saves the listed rows as an Excel workbook (`.xlsx`) or a CSV file.
5. *Refresh* reads the drawings again.

## Settings

- *Only drawings that are not up to date*: off.

## What it changes

*Update drawings...* updates the chosen drawings, after you confirm, one drawing at a time.
Then it reads the statuses again: drawings that could not be updated, or whose status is still not
OK, are named in the palette's output, and the first one in the window's status line. With Tapir 2.0.2 or later reading changes nothing in the project. With an
older Tapir it opens each layout and then the window you started in; opening a layout updates
its auto-update drawings, so those are then read as OK.

*Export...* writes one file, where you choose in the save dialog; its default name is
`Drawings <date> <time>.xlsx`, with the columns of the list and each drawing's GUID.

## Limits

- The Archicad API cannot work out a drawing's status the way the Drawing Manager does
  (`ACAPI_Drawing_CheckDrawingStatus` only reads what Archicad has worked out), so a status that
  is not worked out yet stays *Not checked*, and one worked out before a model change stays *OK*,
  until Archicad checks the drawing (*Check Status* in the Drawing Manager).
- The Archicad API can refuse the status of a drawing placed on a master layout
  (`ACAPI_Drawing_CheckDrawingStatus`, "the drawing comes from a master layout"), although the
  Drawing Manager shows one. The script then lists the drawing with its source and path, and
  *Not available for master layouts* as its status; check it in the Drawing Manager.
- With a Tapir older than 2.0.2, reading takes a moment per layout in a project with many layouts.
- Works in Archicad 25 to 30 with Tapir 1.8.0 or later. Updating drawings needs Archicad 27 or
  later; in Archicad 25 and 26 the list and the export work, and an update is reported as not
  supported.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @parikshit99 in #1992, written with the Tapir issue bot, based on the
`get_drawing_manager_data.py` workflow example.
