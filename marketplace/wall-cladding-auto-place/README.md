# Wall Cladding Auto-Place

Places a cladding object along the outer face of the selected walls, straight or curved.
Corners are mitred or butt-jointed, and the cladding is opened around windows and doors.
Run it again on the same walls and it replaces what it placed there before.

## How to use it

1. Select the walls to clad on the floor plan.
2. Run the script.
3. Choose the cladding object, one of three ways:
   - select one placed object of it on the floor plan and press *Use selected*;
   - or select one placed object of it together with the walls: it is taken as the sample and is
     not clad;
   - or type its name in *Library part name*, exactly as the Object Settings dialog shows it. The
     list keeps the last ten names used.

   With *Use the settings of the selected object* ticked, the pieces get all the settings of that
   sample (materials, pens, sub-frame and so on). Only the length, the height, the mitres and the
   openings are set for each piece. Set up one object the way you want it, then clad the walls with
   it.
4. Press *Place*. The script says how many objects it will place, and how many earlier ones it
   will delete, before it changes anything.
5. *Remove placed* deletes what the script placed on the selected walls, or on every wall when
   no wall is selected.
6. *Help* opens a short guide to the fields in a window of its own.

Walls joined end to end are clad on one side all along, so the cladding never jumps from one
face to the other at a joint. When they form a closed loop, that side is outside the loop.
Otherwise it is the side that most of the run (by length) has away from its centre. If it picks
the wrong side, select any wall of that run, tick *Clad the other side of the selected walls* and
place again: the whole run moves to the other side.

## The cladding object

Any object library part works if:

- its length is `A` and its height is `ZZYZX`;
- its origin is at the start of the piece, on the face that touches the wall, at the bottom;
- it runs along +x and reaches out from the wall along +y.

The object gets the length of each piece and the height of the wall. All other parameters keep
the object's defaults.

Corners and openings depend on the parameters the object has:

| The object has | Corners | Windows and doors |
| --- | --- | --- |
| Mitre parameters (see *Settings*) | Mitred at the corner angle | — |
| Mitre parameters and the bending parameters `arcOn`, `arcR` (see *Settings*) | Mitred; on a curved wall one object bends along the whole wall | — |
| Mitre parameters and the run parameter `runPos` (see *Settings*) | Where two pieces meet in line (a straight wall running on into a curved one, the cut between windows): no end line, the pattern runs on | — |
| Opening parameters `op1On`…`op4On` with `op<n>X`, `op<n>Sill`, `op<n>W`, `op<n>H` | — | Openings in the object; a piece with more than 4 is split between them |
| Neither | Butt-jointed: at an outer corner the first piece runs on by the thickness and covers the end of the next one; at an inner corner it stops short by the thickness | The cladding is split into pieces beside, below and above each window and door |

## Examples

All three were tried on a closed rectangle of four walls, 6 × 4 m, 3 m high and 200 mm thick,
with a 1.2 × 1.2 m window at a sill of 0.9 m, and on one curved wall of the same height.

**A plain board, butt-jointed.** A box object (`A` × 30 mm × `ZZYZX`) with no mitre or opening
parameters, *Thickness* empty:

- the thickness is measured as 30 mm;
- each corner is closed: at an outer corner the first board runs on by 30 mm and covers the end
  of the next;
- the wall with the window gets four boards: left of the window, below it (0.9 m high), above it
  (from 2.1 m to the top) and right of it;
- the curved wall gets straight boards of at most 1 m, touching the curve from outside.

**A cladding panel with mitre and opening parameters.** The panel the script was written for
(235 mm deep, measured):

- one panel per wall, mitred at ±90° at the corners;
- the window becomes an opening in its panel instead of a split;
- the panel bends, so the curved wall gets one panel along its whole length, square to the curve
  where it meets a straight wall in line.

**Walls on an upper story.** The same rectangle on a story at +3 m, with a bottom offset of
0.2 m: the cladding starts at the wall's bottom (3.2 m), and the window's split follows the
window's own height.

## Questions

**The cladding came out on the inside of the walls.** Tick *Clad the other side of the selected
walls* and press *Place* again: it replaces what it placed. Selecting the whole loop of walls
usually avoids this.

**The corners overlap or leave a gap.** Butt joints use *Thickness*. When the object's 3D box is
deeper than its real depth (a fixing that sticks out, for example), type the depth yourself.

**Can I clad only part of a wall, or a different height?** Not in the window. Place it, then
change the objects like any other: the script only remembers which objects it placed, so you can
edit them, and *Place* on the same wall replaces them again.

**I deleted some pieces by hand.** That is fine: the script skips objects that no longer exist.

**Does it work with walls of different stories at once?** Yes. Each story's walls are handled on
their own, and each piece goes to its wall's story and layer.

**Where do I change which parameters mean "mitre"?** At the top of the script, in `MITRE`,
`MITRE_ON` and `MITRE_OFF` (see *Settings*).

## Settings

In the window:

- *Library part name*: the name used last, or empty the first time.
- *Use the settings of the selected object*: on. Off: the pieces get the object's defaults.
- *Thickness*: empty. The script then places the object once at the project origin, reads how
  far it reaches out from the wall, and deletes it. Type a value (in metres) to skip this.
- *Gap from the wall face*: 0 m.
- *Longest piece on curved walls*: 1.0 m. For an object that cannot bend, a curved wall is
  covered with straight pieces no longer than this, and short enough to stand off the curve by
  no more than 10 mm. The pieces touch the curve from outside. An object that bends ignores it.
- *Clad the other side of the selected walls*: off.

At the top of the script:

- `MITRE`: the names of the mitre parameters (`cornerS`, `angS`, `cornerE`, `angE`). The mode
  parameters get `MITRE_ON` at a mitred end and `MITRE_OFF` at a square end; the angle parameters
  get the corner angle (+ outer corner, − inner corner). The defaults match the cladding panel
  family the script was written for. Change them for your own object, or leave them: an object
  without these parameters is butt-jointed.
- `ARC`: the names of the bending parameters (`arcOn`, `arcR`). An object with these and the
  mitre parameters is placed as one object on each curved wall: the Boolean gets on, the radius
  gets the radius of the face against the wall (+ when the centre is on the wall side, a convex
  face; − for a concave one), and `A` the length along that curve. The corner angles at its ends
  are measured from the curve's tangent. Openings are placed by their distance along the curve.
- `MITRE_JOIN` and `RUN`: for an object that has the mitre parameters and the Length parameter
  `RUN` (`runPos`), the ends where two pieces meet in line get `MITRE_JOIN` (`이어짐(선 없음)`)
  instead of `MITRE_OFF`, and `RUN` gets the distance along the run of in-line pieces from its
  first piece to the start of this one, so the object can carry its ribs or pattern on without
  an end line. An object without `RUN` gets `MITRE_OFF` there, as before.
- `MAX_OPENINGS`: 4, the number of openings the object takes.
- `DEFAULT_...`: the values the window starts with.

## What it changes

- It creates the cladding objects on the walls' stories and layers. They are created in one
  undo step.
- It deletes the objects it placed earlier on the same walls. That is a separate undo step.
- Measuring the thickness places one object and deletes it again.
- It writes two files in `Documents/Tapir`: `wall_cladding_auto_place.json` lists the objects it
  placed for each wall, so it knows what to replace or remove (objects you delete yourself are
  skipped), and `wall_cladding_auto_place_settings.json` keeps the last names used.
- The sample object is only read: it is not moved, changed or deleted, unless this script placed
  it on one of the walls being clad, when it is replaced like the others.

## Limits

- Walls only. Tried with straight and curved walls; the wall's structure (basic, composite,
  profile) does not matter, the outer face is read from the wall's floor plan outline.
- Walls meet when their reference line ends are within 20 mm of each other.
- A wall's height and bottom are used as they are. Slanted walls and walls with a varying top are
  clad as if vertical and flat-topped.
- Tried in Archicad 30 (Korean) with Tapir 2.0.0. It needs `GetGDLParametersOfLibraryParts`, which came in
  Tapir 2.0.0.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Original by AhnHG (@Archi-AHG).
