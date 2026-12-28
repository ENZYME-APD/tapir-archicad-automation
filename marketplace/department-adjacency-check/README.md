# Department Adjacency and Travel Check

Checks a hospital, school or laboratory plan against its brief: which departments must be next to
each other (or must not be), how far the daily trips between them walk, and which swaps of
departments would shorten that walking. It reads the brief from an Excel or CSV file, finds each
department's zones in the model, highlights the departments whose adjacencies are broken, and saves
an adjacency diagram, a heat map of the walking distances and a table for Excel.

**A planning aid, not a design.** It measures the plan as it is drawn and suggests swaps from the
numbers alone; the clinical, educational and operational planning decides.

The method follows published research that treats a layout as a *quadratic assignment problem* with
walking (geodesic) distances (TU Delft and University of Twente, "Hospital layout design renovation
as a Quadratic Assignment Problem with geodesic distances").

## How to use it

1. Give every room and corridor a zone, and every department's zones something in common: the same
   zone category, the same value of a property, or names or numbers that start the same
   (`ED 01`, `ED 02`, ...).
2. Run the script and press *Write a template...* to get a brief to fill in (Excel or CSV), or pick
   your own with *Browse...*. The line under the file says what was read (departments, required,
   desirable and avoid pairs, trips a day) and anything it left out.
3. Choose how the zones are found (*Find the zones by*) and press *Preview*. The *Departments* tab
   lists each department with its zones, area and stories; departments with no zones come first, in
   red. The zones found are highlighted blue in Archicad.
4. Set the walking options and press *Check*:
   - *Adjacencies* lists each pair of the brief as *Met*, *Broken* (a required pair that does not
     touch, or an avoid pair that does), *Not met* (a desirable pair apart), *Kept apart* (an avoid
     pair apart) or *Not in the model*, with the doors or open edges that join them. The share of
     required adjacencies met is above the list.
   - *Travel* lists each pair with trips: the walking distance, the time, the story changes, and
     trips x distance and trips x time. The total travel of the layout a day is above the list, so
     options can be compared.
   - The zones of departments with a broken adjacency are highlighted red, the others green.
5. *Suggest arrangement* (needs flows in the brief) looks for the assignment of departments to the
   current departments' blocks that lowers the total walking time, only swapping departments whose
   areas are within the tolerance. The *Suggestion* tab lists where each department would go; the
   status line gives the saving. Nothing is moved in the model.
6. *Save diagram...* saves the adjacency diagram, *Save heat map...* the distance matrix as a heat
   map (both PNG), and *Export table...* everything as an Excel workbook (sheets *Pairs*,
   *Departments*, *Distances* and, after a suggestion, *Suggestion*) or the pairs as a CSV file.
   Double-click a row, or press *Select in Archicad*, to select its departments' zones.

## The brief

An Excel workbook with the sheets *Departments*, *Adjacency* and *Flows*, or a CSV file (comma or
semicolon separated) with the same three tables one after the other, each starting with a row
holding only its title. *Write a template...* writes an example of either.

- **Departments** (optional): a row of headings, then one row per department: *Department* (its
  name) and *Match* (the zone category, property value, or name or number prefix of its zones; the
  name when empty). Without this table the departments are the names of the adjacency matrix.
- **Adjacency**: a matrix, department names across the first row and down the first column. Each
  cell is `R` (required), `D` (desirable), `N` or empty (neutral) or `X` (avoid); the words work too,
  and so do Muther's closeness letters (`A` required, `E` and `I` desirable, `O` and `U` neutral,
  `X` avoid). Fill one half of the matrix or both; when the two halves differ, the line under the
  file says so and the first one read is used; a required, desirable or avoid pair goes before a neutral one.
- **Flows** (optional): a matrix of the same layout with the trips per day from the row's
  department to the column's. The trips of a pair are both directions added.

Names are compared without regard to case or extra spaces.

## How it measures

- **Touching:** two departments touch when a door joins a zone of one with a zone of the other: the
  zones on the two sides of the door's opening, and the From and To zones Archicad gives for the door
  (Archicad 26 and later). With *Zones meeting with no wall between them touch*, two zones that meet
  along at least 0.8 m of edge that no wall, column or curtain wall covers touch too.
- **The walkable floor** is built as in the *Escape Travel Distances* script: the zones of the story,
  joined by the openings of the doors in their walls, minus the floor plan cut fill of the walls,
  columns and curtain walls. The shortest routes run on a visibility graph over its corners (exact
  shortest paths, solved with `networkx`), so they go around walls and through doors, never through
  a wall.
- **Measure from:**
  - *Department doors*: from the nearest door out of one department to the nearest door out of the
    other. A door out is a door between a zone of the department and a zone of another department or
    a corridor; it is measured on the face of the wall outside the department.
  - *Department centre*: from the centre of the department's largest zone to the nearest door out of
    the other department, averaged over the two directions.
  A department without a door out is measured from its centre.
- **Several stories:** zones whose name contains one of the *stair and lift* texts join the stories:
  such a zone is joined to one on the story next above or below when their plans overlap, so a stair
  needs a zone on every story it passes. Each story
  climbed adds the *time per story*. The routes are the quickest ones; the distance is the walk on
  the floors, the time that walk at the walking speed plus the stories.
- **Better arrangements:** the departments' current blocks are the places, and the walking times
  between departments are the distances between places. The suggestion is the assignment of
  departments to places with the least trips x time, where a department only takes the place of one
  whose area is within the tolerance of its own (a share of the larger area). Up to 8 departments,
  every allowed arrangement is tried, so the suggestion is the best one. Above that it is the best
  found by `scipy.optimize.quadratic_assignment` (its FAQ and 2-opt methods) and a 2-opt search that
  keeps to the areas, from several starts: usually very good, not proven best.

## Check the numbers

Run `uv run DepartmentAdjacencyCheck.py --self-test` (no Archicad needed). It builds these cases and
compares the results with the numbers anyone can work out by hand:

- **Three departments along a corridor.** Rooms A, B and C, each 10 m x 6 m, 2 m apart, behind a
  0.2 m wall along a 2 m wide corridor, with a 1 m door in the middle of each room (at 5, 17 and
  29 m). Measured from the doors, A to B is 12 m, B to C 12 m and A to C 24 m: the distances between
  the doors along the corridor. Measured from the centres, A to B is 14.74 m: 3.24 m straight from
  the room's centre to the corridor-side jamb of its door (√(0.5² + 3.2²)), then 11.5 m along the
  corridor to B's door; A to C is 26.74 m.
- **Two stories.** A department and a stair zone on one story, the stair zone above it and a
  department on the next. 6 m to the stair, one story, 6 m to the other department: 12 m, and
  12 m / 1.2 m/s + 30 s = 40 s.
- **Arrangements.** For random cases of 3 to 7 departments with areas that allow some swaps, the
  suggestion equals the best found by trying every arrangement; it also says how often the search
  used above 8 departments finds that best on its own.

## Settings

- *File*: none at first.
- *Find the zones by*: Zone category. Also *Property value* (pick a custom property), *Zone name
  starts with* and *Zone number starts with* (the longest matching Match text wins).
- *Measure from*: Department doors.
- *Units*: metres. Feet show lengths in feet and areas in square feet; the walking speed stays in
  metres a second.
- *Walking speed*: 1.2 m/s.
- *Time per story*: 30 s.
- *Stair and lift zones: names containing*: `stair; lift; elevator` (separate several texts with `;`).
- *Zones meeting with no wall between them touch*: ticked.
- *Swap areas within*: 20%.

The settings are remembered between runs.

## What it changes

Nothing in the model: it only reads it and highlights zones; closing the window clears the
highlight. It writes its settings to `Documents/Tapir/DepartmentAdjacencyCheck.json`, and the files
you choose: the template, the diagram and heat map (PNG) and the table (`.xlsx` or `.csv`).

## Limits

- Doors are walked through when they are in a straight wall; doors in curved walls and in curtain
  walls are not (the status line says how many), but a door in a curved wall still makes the
  departments on its two sides touch. A door's whole width counts.
- Walls, columns and curtain walls count by their floor plan cut fill on their home story; windows stay
  part of their wall. Furniture is not an obstacle.
- Curves (of zones, walls and round columns) are followed in short straight pieces, at most 5 mm
  off the curve.
- Stories are joined only by zones named as stairs or lifts; a stair element alone does not join
  them, and ramps count only when their zone's name contains one of the texts.
- The suggested arrangement swaps whole departments between the current blocks; it does not
  reshape them, and it does not check whether a department fits the shape of its new block.
- A large floor (many wall corners) takes a while: the visibility graph grows with the square of
  the corners.
- Works in Archicad 25 to 30 with Tapir 1.8.1 or later; in Archicad 25 the zones of a door are found
  by its position only. It installs `networkx`, `shapely`, `numpy`, `scipy`, `matplotlib` and
  `openpyxl` from PyPI the first time it runs.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @parikshit99 in #4200, written with the Tapir issue bot.
