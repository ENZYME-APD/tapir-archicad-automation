# Wall Cladding Auto-Place

Places a cladding object along the outer face of the selected walls, straight or curved.
Corners are mitred or butt-jointed, and the cladding is opened around windows and doors.
Run it again on the same walls and it replaces what it placed there before.

## How to use it

1. Select the walls to clad on the floor plan.
2. Run the script.
3. Type the name of the cladding object in *Library part name*, exactly as the Object Settings
   dialog shows it. It must be in a loaded library.
4. Press *Place*. The script says how many objects it will place, and how many earlier ones it
   will delete, before it changes anything.
5. *Remove placed* deletes what the script placed on the selected walls, or on every wall when
   no wall is selected.

The outer face is found like this: when the selected walls of a story form a closed loop, it is
the face outside the loop. Otherwise it is the face farther from the centre of the selected
walls. If it picks the wrong side, tick *Clad the other side of the selected walls* and place
again.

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
| Opening parameters `op1On`…`op4On` with `op<n>X`, `op<n>Sill`, `op<n>W`, `op<n>H` | — | Openings in the object; a piece with more than 4 is split between them |
| Neither | Butt-jointed: at an outer corner the first piece runs on by the thickness and covers the end of the next one; at an inner corner it stops short by the thickness | The cladding is split into pieces beside, below and above each window and door |

## Settings

In the window:

- *Library part name*: empty.
- *Thickness*: empty. The script then places the object once at the project origin, reads how
  far it reaches out from the wall, and deletes it. Type a value (in metres) to skip this.
- *Gap from the wall face*: 0 m.
- *Longest piece on curved walls*: 1.0 m. A curved wall is covered with straight pieces no
  longer than this, touching the curve from outside.
- *Clad the other side of the selected walls*: off.

At the top of the script:

- `MITRE`: the names of the mitre parameters (`cornerS`, `angS`, `cornerE`, `angE`). The mode
  parameters get `MITRE_ON` at a mitred end and `MITRE_OFF` at a square end; the angle parameters
  get the corner angle (+ outer corner, − inner corner). The defaults match the cladding panel
  family the script was written for. Change them for your own object, or leave them: an object
  without these parameters is butt-jointed.
- `MAX_OPENINGS`: 4, the number of openings the object takes.
- `DEFAULT_...`: the values the window starts with.

## What it changes

- It creates the cladding objects on the walls' stories and layers. They are created in one
  undo step.
- It deletes the objects it placed earlier on the same walls. That is a separate undo step.
- Measuring the thickness places one object and deletes it again.
- It writes one file, `Documents/Tapir/wall_cladding_auto_place.json`. The file lists the
  objects it placed for each wall, so it knows what to replace or remove. Objects you delete
  yourself are skipped.

## Limits

- Walls only. Tried with straight and curved walls; the wall's structure (basic, composite,
  profile) does not matter, the outer face is read from the wall's floor plan outline.
- Walls meet when their reference line ends are within 20 mm of each other.
- A wall's height and bottom are used as they are. Slanted walls and walls with a varying top are
  clad as if vertical and flat-topped.
- Tried in Archicad 30 with Tapir 2.0.0. It needs `GetGDLParametersOfLibraryParts`, which came in
  Tapir 2.0.0.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Original by AhnHG (@Archi-AHG).
