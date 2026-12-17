# Pen Standard

Sets the pens of the model to one standard: one pen for everything that is cut, one for the view
lines, one for the fill backgrounds, and so on, by **pen rules** per element type. It shows the pens
the elements use today, then a preview of every change, and changes nothing until you press
**Apply**.

The window, the report and the exported tables are in German in a German, Austrian or Swiss
Archicad, and in English otherwise; *Language* switches it by hand (from the next start). Element
type names come from the running Archicad (Archicad 27 and later). The script never relies on a
name that a language translates: it works with the Archicad API's own names of the element types,
pen fields and GDL parameters.

## How to use it

1. Open the floor plan of the project (the script reads the elements of the window that is open; in
   a section it reads what the section shows).
2. Run the script. It reads the model at once and lists on **Pens in use**, per element type and
   pen purpose, which pens the elements use and how many (`BM` where a cut fill pen follows the
   building material).
3. Pick the **scope** at the top: the *whole project*, the *selection*, the *current story* or one
   *story*, and if you like *Only the elements the current view shows* (the layers and the
   renovation filter of the current view). Elements outside the scope keep their pens.
4. On **Rules**, write the rules. A rule is: element types + purpose + pen.
   - Pick the element types in the list (none or *All types* means all types; hold Ctrl or Shift
     for several), the purpose, and the pen by number or from the list of the active pen table
     (its colour and weight are shown next to it). A pen the active pen table does not have is
     refused.
   - A rule for fewer types overrides one for more types: with *All types, cut fill background → 12*
     and *Slab, cut fill background → 19*, slabs get 19 and everything else 12. Of two rules for the
     same types, the later one counts.
   - On *Pens in use*, *Rule from the most frequent pen* turns the selected rows into rules with the
     pen most elements use today, as a start.
   - *Export rules...* writes the rules as a `.json` file (or as Excel or CSV for reading);
     *Import rules...* reads a `.json` or a CSV file back (its first three columns: the element
     types as API names separated by `;` or `*` for all types, the purpose key, the pen).
5. Press **Preview**. *Preview and report* lists every change (element type, purpose, from pen, to
   pen, number of elements) and, under *Skipped*, what the rules cover but cannot change, with the
   reason. *Select these elements* selects them in Archicad.
6. Press **Apply...**. It asks first, then changes the pens, reads the model again and reports what
   was changed, what failed and anything Archicad did not keep. A second run on the same model says
   *Nothing to do*.
7. *Export report...* saves an Excel workbook with the sheets *Report*, *Rules*, *Changes* (every
   pen of every element), *Skipped* and *Pens in use*; a CSV file holds the changes only.

**Cancel** at the top, or the Stop button of the Tapir palette, stops reading or applying at the
next batch. Pens changed before that stay changed (Undo takes them back).

## The pen purposes

The script asks Archicad which pen fields each element type has (Archicad 29 and later), and sorts
each into a purpose:

| Purpose | Pen fields (Archicad API) |
| --- | --- |
| Cut lines | `contPen` of walls, `cutLinePen`, `cutContourLinePen`, `sectContPen`, `corePen`, `venLinePen`, the curtain wall's `frameCutLinePen` and `panelCutLinePen` |
| Cut fill foreground | `cutFillPen`, `sectFillPen` |
| Cut fill background | `cutFillBackgroundPen`, `sectBGPen` |
| Cover fill foreground | `floorFillPen`, `coverFillForegroundPen`, `coverFillPen`, the fill pen of hatches |
| Cover fill background | `floorFillBGPen`, `coverFillBackgroundPen`, `coverFillBGPen`, the background pen of hatches |
| View lines (beyond the cut plane) | `aboveViewLinePen`, `belowViewLinePen`, `uncutLinePen`, `overheadLinePen`, the stair's `visibleLinePen` |
| Hidden lines | `hiddenLinePen`, `hiddenContourLinePen` |
| Outline (uncut contour) | `pen` and `contPen` of slabs, roofs, shells, meshes, objects and openings, `contourLinePen`, `contourPen`, the zone's `floorContLPen`, the pen of lines, arcs, circles, polylines and splines |

A pen field that fits none of these (the mesh's level lines, a beam's reference line, the pens of
texts, labels, dimensions, markers and drawings, the 3D contour of walls) keeps its own field name
as its purpose, so a rule can still set it. A purpose that no element type of this Archicad has is
marked *(not available here)*.

**Library parts placed in the model** (objects, lamps, doors, windows, skylights): their pen
parameters (GDL type *Pen*) are read too and sorted by their GDL name, which no language
translates: a name with *fill* is a fill pen (with *back*/*bg* the background, with *cut*/*sect* the
cut fill), *hidden* hidden lines, *above*/*below*/*view* view lines, *cut*/*sect* cut lines,
*cont*/*outline* the outline (for example `gs_cont_pen`, `gs_fill_pen`, `gs_back_pen`). Any other pen
parameter keeps its own name as its purpose (*Library part: Pen of the symbol (sym_pen)*). Hidden
parameters are left alone; one the library part locks is listed as skipped. Untick *Pen parameters of
placed library parts follow the rules too* to leave them all alone.

## What it changes

Only the pens elements use: the pen fields of the elements (`SetElementFields`) and the pen
parameters of placed library parts (`SetGDLParametersOfElements`). It never changes the pen table
or a pen set. To change the colour or weight of a pen everywhere, change the pen in the pen set
(*Options > Element Attributes > Pens & Colors*); where a rule moves every element from one pen that
nothing else uses, the preview says that changing that pen in the pen set would look the same.

A cut fill pen that follows the building material (`BM` in the lists) is left alone and listed as
skipped, unless you tick *Override the pens that follow the building material*: then the element
gets its own pen, and no longer follows its building material. To change those pens for every
element of a building material, change the building material instead.

**Undo:** the changes of each command are one Undo step in Archicad, and the script sends up to
5000 elements per command: the pen fields of up to 5000 elements are one step, the library part pens
another. The report says how many steps it made; *Edit > Undo* takes back one at a time.

It writes the rules and choices of each project to `Documents/Tapir/PenStandard/<project name>.json`,
the language to `Documents/Tapir/PenStandard.json`, and the exports where you save them.

## Skipped, and why

- *in a hotlinked module*: elements placed by a hotlink belong to the module file. Change them there.
- *not editable*: the element is locked, on a locked or hidden layer, or in Teamwork not reserved by
  you. Unlock it, show and unlock its layer, or reserve it, then run the script again.
- *follows its building material*: see above.
- *the library part locks this parameter*: the library part does not let the parameter be changed.
- Elements whose pens Archicad does not keep are reported after Apply.

## An example

A small test model, in an empty project:

1. Draw two walls, a slab, a column and a hatch. Set on purpose different pens: wall 1 cut fill
   background pen 5, wall 2 pen 6, the slab's cut fill background pen 7 (in each element's settings,
   *Floor Plan and Section > Cut Surfaces*, overriding the building material's pens), the column's
   above view line pen 3, the hatch's background pen 8.
2. Run the script. *Pens in use* lists *Wall, Cut fill background: 5: 1, 6: 1*, and so on.
3. Write the rules *All types, Cut fill background → 12*, *Slab, Cut fill background → 19* and
   *All types, View lines → 7*.
4. *Preview* lists: Wall 5 → 12 and 6 → 12 (one element each), Slab 7 → 19, Column 3 → 7 (and
   every other view line pen of the column that is not 7). The hatch is not changed: its background
   is a *cover* fill background, which no rule names.
5. *Apply*. The walls now have cut fill background pen 12, the slab 19, the column's view lines 7.
   *Preview* again says *Nothing to do*.
6. *Edit > Undo* in Archicad: the pens are back as they were.

## Limits

- **Per Archicad version:** in Archicad 29 and later the pens of all element types are read and
  written through the element fields (`GetElementFields`, `SetElementFields`). In Archicad 25 to 28
  there is no field table, so the script reads walls, slabs, columns, beams, roofs, shells, morphs,
  curtain walls, doors, windows and skylights with `GetDetailsOfElements` and writes them with their
  `Modify<Type>` command (`ModifyWalls`, ...), sorted into the same purposes by the names of the pen
  keys, plus the pen parameters of placed library parts. Meshes, stairs, zones, hatches, lines,
  texts and the other types are listed as not reachable, and the cover fill pens inside the floor
  fill setting of slabs and roofs are not covered. A *Nothing to do* in Archicad 25 to 28 therefore
  does not say the unlisted types are fine. Whether Archicad keeps each pen there is shown by the
  read-back after Apply (*not kept*).
- The pen table (pen numbers, colours and descriptions) is read in Archicad 27 and later; before
  that pens are picked by number only, from 1 to 255.
- The elements of the window that is open: the floor plan's elements, or in a section, elevation,
  worksheet or detail its own. Elements on layouts are not read from the floor plan.
- The parts of stairs and railings that Archicad generates (treads, posts, balusters) and zone stamps
  are not listed on their own; the stair's and railing's own pens are.
- The tool defaults and Favorites are not changed, so new elements still get the pens of their tool
  settings.
- Reading a large model (tens of thousands of elements) takes a while, mostly for the library part
  parameters; the progress shows in the window and the Tapir palette.
- Needs Tapir 3.0.0 or later.

Requested by @weltmaister in #4222, written with the Tapir issue bot.
