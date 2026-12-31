# Pen Standard

Sets the pens of the model to one standard: one pen for everything that is cut, one for the view
lines, one for the fill backgrounds, and so on, by **pen rules** per element type. It shows the pens
the elements use today, then a preview of every change, and changes nothing until you press
**Apply**.

The window, the report and the exported tables are in German in a German, Austrian or Swiss
Archicad, and in English otherwise; *Language* switches it by hand (from the next start). Element
type names come from the running Archicad (Archicad 27 and later); the pen fields are named in the
words of the element settings from a table in the script (English and German), with the Archicad
API name next to them. The rules themselves keep the Archicad API's own names of the element types,
pen fields and GDL parameters, which no language translates; only a rule for a library part pen
by its shown name (below) uses a name the library translates.

## How to use it

1. Open the floor plan of the project (the script reads the elements of the window that is open; in
   a section it reads what the section shows).
2. Run the script. It reads nothing yet, as reading a large model takes a while.
3. Pick the **scope** at the top: the *whole project*, the *selection*, the *current story* or one
   *story*, and if you like *Only the elements the current view shows* (the layers and the
   renovation filter of the current view; with *Selection*, the selected elements the view shows).
   Elements outside the scope keep their pens.
4. Press **Read model**. **Pens in use** then lists, per element type and pen purpose, which pens
   the elements of the scope use and how many (`BM` where a cut fill pen follows the building
   material), with the API names of the pen fields. The element types and purposes of the rule
   editor now list only what these elements have. After changing the scope or an option, press
   *Read model* again; *Preview* says so until you do.
5. On **Rules**, write the rules. A rule is: element types + purpose + pen.
   - Pick the element types in the list (none or *All types* means all types; hold Ctrl or Shift
     for several), the purpose in the tree next to it, and the pen by number, from the list of the
     active pen table, or with **Pen table...**: the pens as a matrix of their colours with their
     numbers, the current pen framed, as in Archicad's pen palettes; a click picks one (its colour
     and weight are shown next to the field). A pen the active pen table does not have is refused.
     Picking a purpose fills in the pen most elements of the chosen types use for it, until you type
     or pick a pen yourself; after *Add rule* the next purpose fills in its own again.
   - For *Cut fill foreground* and *Cut fill background*, the pen *Building material (follow it)*
     (first in the list) gives the pen back to the building material: the elements no longer
     override it, as when *Override* is switched off in their settings. Other pens cannot follow a
     building material, and are listed as skipped.
   - The purpose tree groups the purposes: *Cut* (cut lines, cut fill foreground and background),
     *Surface and cover fill*, *View lines* (view lines, hidden lines), *Outline*, *Drafting*
     (drafting lines, drafting fill foreground and background), then *Other pen
     fields of the element* per element type, then *Library part parameters*. A pen field picked
     under its element type, with the mouse or the keyboard, while the rule is for all types sets
     the rule to that type, as another type's field of the same API name (`pen`, `textPen`, ...) is
     another pen.
   - A rule for fewer types overrides one for more types: with *All types, cut fill background → 12*
     and *Slab, cut fill background → 19*, slabs get 19 and everything else 12. Of two rules for the
     same purpose and as many types, the lower one in the list counts: *Move up* and *Move down*
     change the order, and the column *On a tie* says which rule wins over which (*wins over 2*,
     *loses to 5*, by the numbers of the first column).
   - On *Pens in use*, *Rule from the most frequent pen* turns the selected rows into rules with the
     pen most elements use today, as a start.
   - *Export rules...* writes the rules as a `.json`, Excel or CSV file; *Import rules...* reads
     any of them back, in their order, also after editing in Excel. A table's first three columns
     are read: the element types separated by `|` (or `;`, `,`), `*` for all types; the purpose key;
     the pen, `material` for the building material (cut fills), or `0` (transparent) or `-1` (window
     background) for a fill background. A CSV file may be separated by commas or semicolons (as
     Excel saves it in German) and be UTF-8 or Windows-1252. The element types may be API names
     (`Wall`) or the names Archicad shows (`Wand`), which are looked up in Archicad. Import names
     every row it leaves out and why (an unknown element type or purpose, a pen the purpose cannot
     have), then asks: *Yes* replaces the rules, *No* adds the imported ones, *Cancel* imports
     nothing.
   - The columns of every table can be made wider or narrower one by one, by dragging the line
     between two headings; they keep their widths while the window is open.
6. Press **Preview**. *Preview and report* lists every change (element type, purpose, from pen, to
   pen, number of elements) and, under *Skipped*, what the rules cover but cannot change, with the
   reason. *Select these elements*, under either table, selects the elements of the selected rows
   in Archicad.
   **Check in Archicad (nothing changes)** sends the changes to Archicad as a dry run
   (`dryRun` of `SetElementFields` and `SetGDLParametersOfElements`): Archicad checks each one and
   changes nothing. What it would refuse moves to *Skipped* with Archicad's reason, as does a
   library part pen that the part's Parameter Script would set to another pen. The pens of
   Archicad 25 to 28, written with the `Modify<Type>` commands, have no dry run: Apply reports them.
7. Press **Apply...**. It asks first (after a check, it checks again and leaves out what Archicad
   would refuse), then changes the pens, reads the pens of the changed elements again to check
   which ones Archicad kept (the status line says so while it reads; the rest of the scope is not
   read again), and reports what was changed, what failed and anything Archicad did not keep. A
   second run on the same model says *Nothing to do*.
8. *Export report...* saves an Excel workbook with the sheets *Report*, *Rules*, *Changes* (every
   pen of every element), *Skipped* and *Pens in use*; a CSV file holds the changes only.

**Cancel** at the top, Esc, closing the window or the Stop button of the Tapir palette stops
reading at the next batch, and applying before the next command; the window stays open and says what
was done. Pens changed before that stay changed (Undo takes them back). While it reads, checks or
applies, only Cancel works: the scope, the options and the rules are locked, so the pens read are
those of the scope chosen when *Read model* was pressed.

## The pen purposes

The script asks Archicad which pen fields each element type has (Archicad 29 and later), and sorts
each into a purpose:

| Purpose | Pen fields (Archicad API) |
| --- | --- |
| Cut lines | `contPen` of walls (`contourPen` of `ModifyWalls` in Archicad 25 to 28), `cutLinePen`, `cutContourLinePen`, `sectContPen`, `corePen`, `venLinePen`, the curtain wall's `frameCutLinePen` and `panelCutLinePen` |
| Cut fill foreground | `cutFillPen`, `sectFillPen` |
| Cut fill background | `cutFillBackgroundPen`, `sectBGPen` |
| Cover fill foreground | `floorFillPen`, `coverFillForegroundPen`, `coverFillPen` |
| Cover fill background | `floorFillBGPen`, `coverFillBackgroundPen`, `coverFillBGPen` |
| View lines (beyond the cut plane) | `aboveViewLinePen`, `belowViewLinePen`, `uncutLinePen`, `overheadLinePen`, the stair's `visibleLinePen` |
| Hidden lines | `hiddenLinePen`, `hiddenContourLinePen` |
| Outline (uncut contour) | `pen` and `contPen` of slabs, roofs, shells, meshes, objects and openings, `contourLinePen`, `contourPen` (except of walls), the zone's `floorContLPen` |
| Drafting lines (lines, arcs, polylines, splines, fill contours) | the pen of lines, arcs, circles, polylines and splines, and the contour pen of fills (Fill tool) |
| Drafting fill foreground and background | the fill pen and background pen of fills of the *Drafting* fill category |

The 2D drafting elements have purposes of their own, so a rule for the model elements' *Outline* or
*Cover fill background* leaves the lines and fills you drew alone; a rule for *Drafting lines* sets
them. The fill and background pens of a fill (Fill tool) follow its **fill category** (*Fill
Category* in the fill's settings): a *Cut* fill's pens are *Cut fill foreground* and *background*, a
*Cover* fill's *Cover fill foreground* and *background*, a *Drafting* fill's *Drafting fill
foreground* and *background*. Its contour is always a drafting line.

A pen field that fits none of these (the mesh's level lines, a beam's reference line, the pens of
texts, labels, dimensions, markers and drawings, the 3D contour of walls) keeps its own field name
as its purpose, so a rule can still set it. It is listed under its element type, named in the words
of the element settings where the script's table knows the field (for example *Text, Text frame
pen* for `contourPen`), else as *Pen field* with its API name; in the rules it is always shown
with the element types that have it. A rule's purpose or type that the elements read do not have
is marked *(not in the scope)*.

**Library parts placed in the model** (objects, lamps, doors, windows, skylights): their pen
parameters (GDL type *Pen*) are read too and sorted by their GDL name, which no language
translates, but only when the name clearly says what the pen is for. The name is split into its
words (at `_` and at capitals: `textBgPen` is *text*, *bg*, *pen*), and it is sorted only when every
word is one of these or *gs*, *pen*, *line*: *fill*, *fg*/*fore* a fill pen (with *back*/*bg*/*bkg*
the background, with *cut*/*sect* the cut fill; *back* alone is a fill background too), *hidden*
hidden lines, *above*/*below*/*overhead*/*uncut*/*view* view lines, *cut*/*sect* cut lines,
*cont*/*contour*/*outline* the outline (for example `gs_cont_pen`, `gs_fill_pen`, `gs_back_pen`).
A name with any other word keeps its own name: `backrest_pen`, `feedback_pen`, `textBgPen`,
`gs_control_pen`, `gs_contact_pen`, `gs_preview_pen`, `gs_viewpoint_pen`, `gs_cutout_pen` and
`gs_fillcont_pen` are not sorted. *Pens in use*, *Preview* and the report mark a library part pen
sorted by its name *(by GDL name)*, as the purpose was read from the name. Any other pen
parameter is listed under the name its object settings show (its display name), as the same pen
often has a different GDL name in each library part (the text pen as `Pen-Font` in one and `T-Pen`
in another): *Text pen (12 library parts)* is one entry for all of them, with the GDL names in the
API name column, and a rule for it sets every one of them. When one shown name stands for GDL names
that are really different pens, the entry opens to one line per GDL name with the library parts that
have it (*only T-Pen: ...*), and a rule for one GDL name wins over one for the shown name. A shown
name is what the library writes, so it may differ between languages and libraries: then each
spelling is an entry of its own, and the number of library parts (of elements, for skylights) says
how many are behind it. Hidden
parameters are left alone; one the library part locks is listed as skipped. Untick *Pen parameters of
placed library parts follow the rules too* to leave them all alone.

## What it changes

Only the pens elements use: the pen fields of the elements (`SetElementFields`) and the pen
parameters of placed library parts (`SetGDLParametersOfElements`). It never changes the pen table
or a pen set. To change the colour or weight of a pen everywhere, change the pen in the pen set
(*Options > Element Attributes > Pens & Colors*); where a rule moves every element from one pen that
no other element and no building material uses, the preview says that changing that pen in the pen
set would look the same. It says so only when it read the whole project (hidden elements and library
parts too), and it cannot see the other attributes (composites, profiles, line types, zone
categories) or the drawings of worksheets, details and layouts: check those before you change the
pen set.

After *Apply* the report counts each element once, also one changed by both commands, and lists an
element of which Archicad kept only some of the pens as partly changed, with the pens it did not keep.

A cut fill pen that follows the building material (`BM` in the lists) is left alone and listed as
skipped, unless you tick *Override the pens that follow the building material*: then the element
gets its own pen, and no longer follows its building material. To change those pens for every
element of a building material, change the building material instead. A rule with the pen
*Building material (follow it)* does the opposite: it ends the override.

**Transparent and window background fills.** A fill background pen may be `0`, which draws the
background transparent, or `-1`, which draws it in the window's background colour. The lists show
them as *0 (Transparent)* and *-1 (Window background)*. With *Keep transparent and window background
fills* ticked (the default), a rule leaves such a background alone and the preview lists it as
skipped, so a rule like *All types, Cover fill background → 12* does not make transparent fills
opaque. A rule can also set a background to transparent or to the window background on purpose: pick
*0 – Transparent* or *-1 – Window background* in the pen list or under the pen matrix of *Pen
table...*; then they are changed whatever the option says. They are offered, and accepted, only for a
fill background: the cut, cover and drafting fill background purposes, and pen fields and library
part parameters with *back*, *bkg*, *bg* or *background* as a word of their name; a rule that would
set them on another pen lists that pen as skipped. *Rule from the most frequent pen* and the pen set
hint leave them out, as they are no pen of the pen table. A rule that gives a cut fill background
back to the building material leaves a transparent one alone too, unless you untick the option.

**Undo:** the changes of each command are one Undo step in Archicad, and the script sends all the
elements of a command in one call: the pen fields of every element are one step, the library part
pens another (in Archicad 25 to 28, one step per element type, as each type has its own
`Modify<Type>` command). The report says how many steps it made; *Edit > Undo* takes back one at a
time.

It writes the rules and choices of each project file to
`Documents/Tapir/PenStandard/<project name> <code>.json`, where the code is drawn from the project's
place on disk (or on BIMcloud), so two projects of the same name in different folders keep their own
rules; a project whose rules version 1.1.0 kept by its name alone (`<project name>.json`) starts
from those. Untitled projects share `Untitled.json`: an untitled project asks whether to start from
the rules of the last untitled one. The language goes to `Documents/Tapir/PenStandard.json`, and the
exports where you save them.

## Skipped, and why

- *in a hotlinked module*: elements placed by a hotlink belong to the module file. Change them there.
- *not editable*: the element is locked, on a locked or hidden layer, or in Teamwork not reserved by
  you. Unlock it, show and unlock its layer, or reserve it, then run the script again.
- *follows its building material*: see above.
- *Transparent is kept*, *Window background is kept*: see above; untick *Keep transparent and window
  background fills* to change them too.
- *Transparent is only for fill backgrounds*: a rule sets 0 or -1 on a pen that is no fill
  background.
- *the library part locks this parameter*: the library part does not let the parameter be changed.
- *this pen cannot follow a building material*: a rule with the pen *Building material* covers a pen
  that has no building material to follow (a library part parameter, the cut fill pens of doors and
  windows, or the pens of a fill).
- *Archicad would refuse it* and *the library part's Parameter Script would set it to pen ...*: found
  by *Check in Archicad*.
- Elements whose pens Archicad does not keep are reported after Apply.

## An example

A small test model, in an empty project:

1. Draw two walls, a slab, a column and a hatch. Set on purpose different pens: wall 1 cut fill
   background pen 5, wall 2 pen 6, the slab's cut fill background pen 7 (in each element's settings,
   *Floor Plan and Section > Cut Surfaces*, overriding the building material's pens), the column's
   above view line pen 3, the hatch's background pen 8.
2. Run the script, keep the scope *Whole project* and press *Read model*. *Pens in use* lists *Wall,
   Cut fill background: 5: 1, 6: 1*, and so on.
3. Write the rules *All types, Cut fill background → 12*, *Slab, Cut fill background → 19* and
   *All types, View lines → 7*.
4. *Preview* lists: Wall 5 → 12 and 6 → 12 (one element each), Slab 7 → 19, Column 3 → 7 (and
   every other view line pen of the column that is not 7). The hatch is not changed: it is a fill of the
   *Drafting* category, so its background is a *drafting* fill background, which no rule names.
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
- Pen parameters of library parts that are arrays (a list of pens in one parameter) are left alone
  and not listed, as the script sets one pen per parameter.
- The tool defaults and Favorites are not changed, so new elements still get the pens of their tool
  settings.
- Reading a large model (tens of thousands of elements) takes a while, mostly for the library part
  parameters; the progress shows in the window and the Tapir palette.
- Needs Tapir 3.0.0 or later.

Requested by @weltmaister in #4222, written with the Tapir issue bot.
