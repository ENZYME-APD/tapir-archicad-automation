# Wheelchair Turning Circle

Checks whether a free wheelchair turning circle fits in accessible WCs, bathrooms and kitchens:
in each room it removes the fixtures and furniture and the door swings from the zone, finds the
largest free circle, and shows the rooms where the circle you need does not fit in red, with the
diameter that does fit, and the others in green.

**A design check, not a sign-off.** What counts as an obstacle and where a door swings are worked
out from the model (see *How it works*). Check the result against the code that applies to the
project before you rely on it.

## How to use it

1. Open the floor plan (the outlines of the objects are read from it).
2. Run the script. Pick the rooms:
   - *Selected zones*: select the zones in Archicad first; or
   - *Zones whose name, number or category contains*: one or more texts separated by commas
     (default `WC, Bath, Accessible`, not case sensitive), on the *Current story* or in the
     *Whole project*.
3. Set the turning circle and what counts as an obstacle (see *Settings*), and click *Check*.
4. The table lists each room with the required and the available diameter (*Fits*: the largest free
   circle) and the result: *Fits*, *Does not fit* or *No free area*. The zones are highlighted in
   Archicad: green where the circle fits, red where it does not. *Notes* says how many objects and
   door swings were counted, and which door swings could not be.
5. *Draw in rooms* draws, in each checked room, the largest free circle as a green or red fill with a
   text (`1500 mm fits` or `1500 mm does not fit / fits 1320 mm`) on its centre, and the outlines of
   the door swings that were counted, on the drawing layer.
6. *Export...* saves the table as an Excel workbook (`.xlsx`, with a second sheet of the settings) or
   as a CSV file.
7. *Clear highlight* removes the highlight; closing the window does too.

## Settings

- *Units*: *Metric (mm)* or *Imperial (in)*, for the diameter and the table.
- *Diameter*: 1500 mm (UK Approved Document M) or 60 in (1525 mm, the US standards). Codes differ:
  set the one that applies.
- *Door swings*:
  - *Into the room (Archicad's To zone)* (default): a door's swing counts in the zone Archicad lists as
    its *To Zone*, the zone it opens into. A door that opens out of the room does not block it. A
    door without a From/To zone (for example when the zones were not updated after the door was
    placed) is counted, so the check stays on the safe side, and *Notes* names it.
  - *Every door of the room*: every door in the zone's walls counts on the room's side, whichever way
    it opens.
  - *No door swings*.
- *Also windows that open into the room*: off. When on, windows count like doors.
- *Obstacles*: *All objects* (default), *Only objects on these layers* (pick one or more), or *Only
  objects whose classification contains* a text (one or more, separated by commas; compared with the
  ID and name of the object's classification in every classification system). So a movable chair need
  not block the circle.
- *Drawing layer*: `Turning circles`, created when the project has no layer of that name. Pick another
  layer or type a new name to use another.
- *Also draw the door swings that were counted*: on.

## How it works

- The room is the zone's outline, with its holes, minus what the walls, columns and curtain walls of
  the zone's home story cover on the floor plan. So a column in a zone drawn by hand, or a zone drawn to
  the middle of its walls, is measured right too.
- An object's obstacle is the convex hull of what Archicad draws for it on the floor plan (its lines,
  arcs, fills and pictures; texts are left out), the same outline as in Wall Clearance. An object
  counts when it overlaps the zone and stands on the zone's home story.
- A door's swing is drawn from its wall: a quarter circle with the door's width as its radius, from
  the wall face on the room's side. The model does not tell reliably on which jamb a door is hinged,
  so both quarter circles count, which covers either hinge.
- The free area is the room minus the obstacles and the swings; the largest circle in it is found with
  [shapely](https://shapely.readthedocs.io/)'s `maximum_inscribed_circle`, to half a millimetre. When the free
  area falls into several parts, the largest circle of all of them counts.

## What it changes

*Check* and *Export...* change nothing in the project; *Check* highlights the zones (not saved).
*Draw in rooms* asks first, then adds fills, texts and polylines on the drawing layer, on the zones'
stories. Running it again first deletes the fills, texts and polylines on that layer inside the rooms
it draws in (what an earlier run drew there), and says how many before it does. Use a layer of its
own: anything else of those types on that layer inside the rooms is deleted too.
*Export...* writes one file, where you choose in the save dialog (default name
`Turning circles <date> <time>.xlsx`).

## Limits

- Furniture modelled as morphs, slabs or other elements is not counted, nor is a column or wall whose
  home story is another one than the zone's.
- An object whose 2D symbol draws more than the object itself (a clear floor space, a turning circle,
  a door swing of a cabinet) blocks all of it: turn that part of the symbol off, or leave the object
  out with the layer or classification setting.
- An L-shaped object, such as a kitchen counter in one piece, blocks the whole triangle of its convex
  hull.
- The swing of a door in a curved wall, in a curtain wall or of an opening without a width is not
  counted; *Notes* names the door.
- Doors in the *To zone* mode need Archicad 26 or later. Works in Archicad 26 to 30 with Tapir 1.8.0
  or later.
- Needs the Python package `shapely` (2.1.2), which the Tapir palette installs with `uv` from the
  script's header, on Windows and macOS.
- It needs the `utilities/` and `aclib/` folders of [`builtin-scripts/`](../../builtin-scripts/) next
  to it (see [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).
- Teamwork: drawing needs the drawing layer and the stories to be editable.

## Credits

Requested by @parikshit99 in #4176, written with the Tapir issue bot.
