# Escape Travel Distances

For every room (zone) of a story, finds the point farthest from an exit and the shortest walking
route from it to the nearest exit, around walls, columns and curtain walls and through door
openings, never through a wall. It draws each route on the plan as a polyline with its length,
colours the rooms over your limit red and the others green, and lists them in a table you can save
to Excel or CSV.

**This is a design check, not a sign-off.** The rules of your country and the authority decide
how travel distances are measured and what counts as an exit; check the routes yourself.

## How to use it

1. Give every room and corridor a zone; the routes run through the zones and the doors between them.
2. Select the exit doors, and the zones that count as a protected route (stair cores, protected
   lobbies), in Archicad. Run the script, and press *Use selection as exits*. *Show exits* selects
   them again in Archicad. The exits are remembered between runs.
3. Pick the story (the current one is preset), the units and the travel distance limit.
4. Press *Check*. The list shows each zone's longest route, the exit it uses, the limit and the
   result. The zones over the limit are highlighted red, those within it green, those without a
   route orange, and the exits blue. Double-click a row, or press *Select in Archicad*, to select
   the zone.
5. Press *Draw routes* to draw the routes on the plan. It asks first, saying what it deletes.
6. *Export...* saves the list as an Excel workbook (`.xlsx`) or a CSV file.

How it measures:

- The walkable floor is the zones of the story, joined by the openings of the doors in their walls,
  minus the floor plan cut fill of the walls, columns and curtain walls (and of objects, when
  ticked). Windows stay part of their wall. A way narrower than 1 cm is closed.
- A route ends where it reaches an exit: a door's opening at the face of its wall, or the outline of an
  exit zone or stair.
- The shortest routes are found exactly on a visibility graph over the corners of the walkable floor
  (Dijkstra's algorithm). Each zone is searched on a grid (every 0.5 m, coarser in very large zones)
  and at its corners, and then in ever smaller steps from the farthest of these points, for the point
  whose route is the longest.
- The routes hug the wall corners: a real person walks a little further.

## Settings

- *Story*: the current story.
- *Use selection as exits*: none picked at first.
- *Also exits: zones whose name contains*: empty (e.g. `Stair`; separate several texts with `;`).
- *Stairs of the story*: ticked. The stairs placed on the story count as exits.
- *Units*: metres (m), or feet and inches. Lengths and limits are shown and exported in that unit.
- *Travel distance limit*: 30 m (100 ft).
- *One-way distance (dead end) limit*: off, 15 m (50 ft). When ticked, it also measures how far a
  person walks from the farthest point before the routes to the two nearest different exits part
  (the whole route when only one exit is in reach), and flags the zones where that is over the limit.
  The routes part where they head 45° or more apart, or where a wall comes between them.
- *Objects (furniture) are obstacles*: off. When ticked, the outline of each object's floor plan
  symbol is an obstacle.
- *Also walk where there is no zone*: off. When ticked, the routes may run anywhere that is not a
  wall, column or curtain wall, also outside the building; use it only when the corridors have no
  zones.
- *Layer*: `Escape routes`. A layer that does not exist is created.
- *Pen within the limit*, *over it*: empty, which uses the Polyline and Text tool defaults.
- *Text height*: 2.0 mm.

The settings and the picked exits are remembered between runs.

## What it changes

*Check* changes nothing; it only highlights the zones, and closing the window clears the highlight.

*Draw routes* first deletes every polyline and text on the chosen layer of that story, then draws one
polyline per route, from the room's farthest point to its exit, and one text with the length and the
zone number at the start of the route, on that layer. So running it again replaces the routes it drew
before: keep that layer for the routes alone. It asks before it changes anything. Deleting, drawing
the polylines and drawing the texts are each one Undo step; a new layer is created too when needed.

It writes its settings to `Documents/Tapir/EscapeTravelDistances.json`, and *Export...* writes the
file you choose (default name `Escape travel distances <date> <time>.xlsx`), with each zone's GUID.

## Limits

- One story at a time. Stairs, ramps and lifts are not followed to other stories: they count as
  exits (the stairs when ticked, the others as exit zones).
- Doors are walked through when they are in a straight wall of the story; doors in curved walls and
  in curtain walls are not (the window says how many). Their whole width counts, not the clear
  width of the leaf.
- Walls, columns and curtain walls count by their floor plan cut fill on their home story; a wall of
  another story shown on this one is not an obstacle. A wall that the floor plan does not cut (a low
  parapet) is measured from its reference line and thickness; a column or curtain wall that it does
  not cut is not an obstacle.
- Curves (of zones, walls, round columns and stairs) are followed in short straight pieces, 5° each.
- The floor plan should be the current window, for *Draw routes* and for objects as obstacles.
- Works in Archicad 25 to 30 with Tapir 1.8.1 or later. It installs `shapely` and `numpy` from PyPI
  the first time it runs.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @parikshit99 in #4175, written with the Tapir issue bot.
