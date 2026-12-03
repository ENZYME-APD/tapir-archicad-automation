# Hatch to 3D

Turns floor plan hatches into Morph volumes. Each volume gets its height either
from the hatch's **Element ID** or from a height you give its **foreground fill
pen**. The volumes are grouped per layer and get a building material you choose.

## How to use it

1. Open the floor plan and select the hatches you want to turn into volumes.
   Other selected elements are ignored. Hatches in sections, elevations,
   details and worksheets are not processed.
2. Start **Hatch to 3D** from the Tapir palette. The window reads the selection
   and lists the fill pens used by the hatches: a square in the pen's colour,
   the pen number and a height field. If you change the selection, press
   **Reload selection**.
3. Press **Run**. The result line says how many volumes and groups were
   created, and which hatches were skipped or failed.
4. **Close** (or Escape) closes the window.

## Settings

- **Height source** — *By foreground fill pen* (default) or *By hatch Element
  ID*.
  - *By foreground fill pen*: type a height for every pen used. All of them
    must be positive; otherwise nothing is created. A hatch whose fill uses an
    RGB colour instead of its pen is skipped, because the RGB colour overrides
    the pen.
  - *By hatch Element ID*: each hatch's Element ID must be a positive number.
    Hatches with other IDs are skipped and listed; the rest are still created.
    The window warns in red beside the option when the selection contains such
    IDs.
  - Heights are entered in the project's working unit (mm, cm, dm, m, ft or in)
    and converted to metres automatically. A decimal comma works.
- **Layer** — *Same layer as each hatch* (default), or one **existing layer**
  for all volumes. Layers that are locked or hidden are marked and cannot be
  chosen. Hatches on locked or hidden layers are skipped and named in the
  result.
- **Material** — **Morph tool default** (default), which keeps the material the
  Morph tool currently uses, or any building material in the project, sorted
  alphabetically.
- **Keep on top** — on by default. Keeps the window above other windows.

## What it changes

It creates new Morph volumes and groups them per layer. It does not delete or
change the hatches, so running it twice gives you two sets of volumes. It
writes no files. Everything is created in one Undo step per batch of volumes;
nothing is written back to the hatches.

## Limits

- Archicad with the Tapir add-on, Tapir **1.7.3 or newer**, and a Python with
  **tkinter** (the python.org installer and Homebrew's `python-tk` include it).
  Without tkinter the script cannot start.
- The floor plan must be the current window. Only hatches are processed.
- Each volume sits on the hatch's home story. Curved edges become short
  straight facets (15° per segment), because a Morph has no true arcs. Holes in
  a hatch become holes through the volume.
- The new volumes use the current Morph tool settings for everything except
  geometry, layer, story and material.
- The window is frozen while Archicad reads the selection or creates volumes;
  there is no progress bar or cancel. Reading gives up after 30 seconds,
  creating after 10 minutes per batch. If a batch fails, the volumes created
  before it are kept and reported, and the remaining batches are not attempted.
- Teamwork: the script does not reserve elements. Archicad reports elements it
  cannot create; nothing is released or sent.
- Pen colours need Tapir 1.8.0 or newer; with an older Tapir the squares stay
  white and the script still works.
- Tested in Archicad 27–30. Run it on a copy of the project first if you are
  unsure.

Original by radry.
