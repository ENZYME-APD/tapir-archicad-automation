# Label Finder

Finds labels by text in the current view (floor plan, section or elevation),
the whole project's floor plans or the current selection. It lists the hits, highlights the
rows chosen in the list in red (all other elements grey) and selects them in
Archicad on request.

Text labels are searched by their displayed text, autotexts resolved. Symbol
labels (GDL label objects such as property labels) are searched by the text
Archicad actually draws for them, read with GetDrawingPrimitivesOfElements,
which needs Tapir 1.8 or newer and only works on the floor plan.

The script talks to Archicad through the Tapir add-on on
http://127.0.0.1:19723 and uses the Python standard library only. It is a
window-based tool; run it from the Tapir palette.

## Requirements

- Archicad with the **Tapir** add-on installed and its command server running
  (default port `19723`). Tapir **1.8 or newer** is required.
- A Python with **tkinter**. The python.org installer and Homebrew's
  `python-tk` include it; without tkinter the script cannot start.
- Reading the floor plan's labels while another view is in front (the
  whole-project search from a section or elevation) needs **Tapir 2.0.2 or
  newer**, or Archicad 29 (which reads them in full anyway). With older Tapir
  such labels are skipped with a note.

## Usage

Run the file from the Tapir palette — it has no external dependencies. It opens
its own window; there is no command-line mode.

### The window

1. **Contains text** — type the text a label must contain. Leave it empty to
   list every label in the chosen scope.
2. **Match case** — off by default, so `door` also finds `Door`.
3. **Search in** — one of:
   - **Current view** — labels of the view in front: the floor plan, a section,
     an elevation, an interior elevation, a detail or a worksheet. In a floor
     plan only the story shown there is searched.
   - **Whole project** — labels of the whole floor plan, all stories. Sections,
     elevations, detail and worksheet drawings, 3D documents and layouts are
     not searched.
   - **Selection** — only labels of the elements currently selected in
     Archicad. Select the elements (e.g. a wall) before searching, then their
     labels are included. Selecting nothing gives a clear error. Because a
     selection only holds elements of the open view, this searches that view
     only. After **Select in Archicad**, a new Selection search uses the labels
     themselves as the selection, not the elements you picked before.
4. Press **Search** (or Enter). The list shows the label text, its class and
   where it is: the story in a floor plan, or the view type for a label found
   in the current view.
5. Select one or more rows in the list. They are highlighted **red** in the
   view while everything else is dimmed grey. Selecting no row clears the
   highlight. A label that is not in the view in front can only be highlighted
   there: open that view first. The summary line says how many results lie in
   another view.
6. **Select in Archicad** selects the rows you picked — or every result if you
   picked none — in the view in front. Double-click a row to add just that
   label to the existing selection.
7. **Close** (or Escape) closes the window and removes the highlight.

The highlight is only visible on the label's own story. Labels from other
stories are listed with their story name but are not visible in the current
floor plan; the script does not change stories or zoom.

Searching a whole project reads thousands of labels and takes several seconds.
Symbol labels need one drawing read to get their displayed text; it is the
slowest part of a whole-project search. The window is frozen during that time;
there is no progress bar or cancel.

### What can be found

- **Text labels** are searched by the text they display. Autotexts are resolved
  first, so searching for a displayed value such as `3,13%` works.
- **Symbol labels** (GDL label objects, including the standard property label)
  are searched by the **text Archicad draws on the floor plan**, read with
  `GetDrawingPrimitivesOfElements`. That includes the Element ID, property
  values, dimensions and custom text exactly as shown, e.g. `IW 05a`,
  `EI2 30-C` or `DD D=, 96`. The library part name is not searched, so a wall
  label drawing `AW` is not found by `EI` merely because its part is called
  "Eigenschaften Etikett".
- **Symbol labels in sections and elevations cannot be read as drawn text.**
  Archicad exposes that text only on the floor plan, so those labels are listed
  by their library part name and can only be found that way. Text labels work
  in every view. A whole-project search started from a section or elevation
  likewise lists the floor plan's symbol labels by library part name; start it
  from the floor plan to search their drawn text.
- Labels on hidden layers are not found, and neither are labels hidden by the
  active renovation filter or the view's design option combination. The
  whole-project search reads the floor plan only, never details, worksheets, 3D
  documents, layouts, master layouts, placed drawings, sections or elevations;
  "Current view" reads whichever view is in front.

### Exit codes

`0` — the window was closed normally. `1` — tkinter is missing or the window
could not be opened.

## Original by radry