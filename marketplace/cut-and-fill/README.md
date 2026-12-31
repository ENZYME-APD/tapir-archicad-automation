# Cut and Fill

Measures the excavation (cut) and fill volumes between the existing terrain and the proposed
surface, in total and per zone or area you pick, and shows on the floor plan where there is cut
and where there is fill.

## How to use it

1. Model the proposed surface: another mesh, or a copy of the terrain mesh that you reshaped.
   Slabs and morphs also work as the proposed surface, e.g. a building platform.
2. Run the script. In Archicad, select the existing terrain (one or more meshes) and click *Use
   selection* on the *Existing terrain* row. Then select the proposed surface and click *Use
   selection* on the *Proposed surface* row.
3. Optionally select zones, fills or closed polylines and click *Use selection* on the
   *Boundaries* row. Only the area inside them is measured, and each gets a row of its own in the
   table. *Clear* measures again the whole area where both surfaces are.
4. Click *Calculate*. The table lists, for each boundary and in total, the plan area, the cut,
   the fill and the net balance; below it are the totals in m³, yd³ and ft³.
5. *Draw on plan* draws the cut and the fill on the current story of the floor plan: a coloured
   fill per band of depth (light to dark red for cut, light to dark blue for fill) and, to the
   right of it, a legend with the totals. *Remove drawing* deletes what the window drew. Drawing
   again, while the window is open, replaces its earlier drawing.
6. *Export...* saves the table as an Excel workbook (`.xlsx`, with a second sheet naming the
   surfaces, the boundaries and the grid size) or as a CSV file. Every volume is in m³, yd³ and
   ft³.

*Net (fill - cut)* is positive when there is more fill than cut, so soil has to be brought in, and
negative when soil is left over.

## Settings

- *Units*: *Metric (m)*. *Imperial (ft)* takes the grid size and the depth band in feet and shows
  the areas in ft².
- *Grid size*: 0.5 m (2 ft). The distance between the points at which both surfaces are compared.
- *Depth band*: 0.5 m (2 ft). The step of the colours on the plan: 0 - 0.5 m, 0.5 - 1.0 m, and so
  on, up to six bands; the last holds everything deeper.
- *Show volumes in*: m³, yd³ or ft³, for the table only.

## How it calculates, and how accurate it is

The script reads the 3D model of each surface (the same faces Archicad shows in the 3D window), so
it does not interpolate between points: it knows the exact height of every face. It lays a grid
of square cells over the area, takes the height of the top of each surface at the centre of each
cell, and multiplies the difference by the cell's area. Where the proposed surface is lower, the
cell counts as cut; where it is higher, as fill. A cell counts in a boundary when its centre is
inside it.

- Inside a face of the mesh the surface is flat, and the centre of a cell gives the exact average
  height of the cell, so a cell that lies within one face of each surface is exact. Only the cells
  crossed by a ridge or an edge of a face, or by the line where cut turns into fill (such a cell counts
  as the one that is larger in it), carry a small error, and those errors partly cancel.
- At the edge of a boundary, or without boundaries at the edge of a surface, a cell counts whole or not
  at all. A boundary whose sides run along
  the grid lines (a rectangle parallel to the project's X and Y axes, whose sides are a whole
  number of grid cells) is measured exactly. Along any other edge the error is at most half a
  cell's width times the depth along that edge, and usually much less.
- A smaller grid size makes both errors smaller, roughly in proportion, and takes longer. Halving
  it gives four times as many points. Compare the results of two grid sizes: when they agree to
  the precision you need, the grid is fine enough.

To check it by hand: make a flat mesh of 20 x 20 m at 0.00 and a copy of it at -1.00, and a zone
of 10 x 10 m inside them. Pick the first mesh as the existing terrain, the copy as the proposed
surface and the zone as the boundary: the cut is 100 m³ (130.8 yd³), the fill 0, the net -100 m³.

## What it changes

*Calculate* and *Export...* change nothing in the project. The meshes are never changed.
*Draw on plan* adds fills and texts on the current story of the floor plan, on the current layer,
after asking; *Remove drawing* deletes them again. *Export...* writes one file, where you choose in
the save dialog (default name `Cut and fill <date> <time>.xlsx`).

## Limits

- The surfaces are meshes, slabs and morphs; the top of each is used. When several picked elements
  lie above the same point, the highest counts.
- Where only one of the two surfaces is, nothing is measured. Inside a boundary that area is shown
  as *Not covered*.
- An element must be visible in the 3D model (its layer shown, not left out by the 3D window's
  filters), otherwise the script says it has no 3D model.
- A polyline is closed by a straight line from its last point to its first. One that encloses nothing (a
  single straight line) is left out, and the status line says so.
- The grid has at most 4,000,000 points; a larger site needs a larger grid size. Very large sites
  at a fine grid take a minute or more.
- Differences smaller than 5 mm are not drawn (they are still summed).
- The legend's text height is 2.5 mm at the drawing scale of the floor plan.
- Works in Archicad 25 to 30 with Tapir 1.7.2 or later. Teamwork: drawing needs the current layer
  to be editable.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @parikshit99 in #4177, written with the Tapir issue bot.
