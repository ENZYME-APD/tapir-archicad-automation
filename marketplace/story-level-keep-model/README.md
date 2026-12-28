# Story Level, Keep Model

Changes the level of one story, for example a basement from -3.00 to -3.10, and keeps the
whole 3D model exactly where it was. Archicad moves the elements of a story with its level;
this script moves them back, and keeps the tops of walls, columns, zones and stairs that are
linked to a story where they were.

## How to use it

1. Open the Floor Plan (the script refuses to run in any other window), and try it on a copy
   of the project first.
2. Run the script from the Tapir palette. Pick the story, type its new level and pick the unit.
3. Press **Change level**. The script works out what moves and shows it: the story's old and
   new level, how many elements are moved back, how many top links are unlinked and linked
   again, and how many doors, windows, skylights and openings are checked. Nothing changes
   until you press OK.
4. When it is done the status line says what it did, and names any element it could not
   change (the palette's output lists them all).

## Settings

- *Story*: the story to change, with its current level. Default: story 0.
- *New level*: filled in with the story's current level.
- *Unit*: m (also cm, mm, ft and in) for the levels shown and typed.

## What it changes

It changes the model:

- the level of the chosen story (only that story; the stories above and below stay where they
  are, so the story below gets taller or shorter);
- the 3D elements whose home story it is (walls, columns, beams, slabs, roofs, shells, morphs,
  objects, lamps, stairs, railings, curtain walls, zones and meshes), which are moved back by
  the difference, so they stay at the same height;
- the walls, columns and zones whose top is linked to a story and would otherwise move: they
  are unlinked with their current height before the level changes, and linked to the same
  story again afterwards with a top offset that keeps their top where it was. Stairs whose top
  is linked to the story above are treated the same way;
- doors, windows, skylights and openings that still moved (compared with their 3D position
  before) are moved back;
- hidden and locked layers are shown and unlocked for the time of the change, and set back as
  they were at the end, also when something fails.

If Archicad refuses the new level, the top links are set back as they were and nothing else
changes. The change takes several steps of Archicad's Undo. It writes no files.

## Limits

- Only one story at a time. The new level must stay between the levels of the stories below
  and above.
- Hotlinked elements are left as they are (they are read-only); a hotlink placed on the
  story moves with it, so check hotlinks afterwards.
- Archicad does not report whether a stair's top is linked. A stair whose top is exactly at
  the level of the story above plus its top offset is taken as linked to the story above;
  stairs linked to another story, and multi-story stairs, should be checked afterwards.
- 2D elements (lines, texts, dimensions, labels) and manual 2D drawings in sections are not
  moved; check them afterwards.
- In a Teamwork project, elements you have not reserved cannot be moved; the status line
  counts them as problems.
- Levels are read and written in metres by the Archicad API and shown in the unit you pick,
  so it works in metric and imperial projects.
- Works in Archicad 25 to 30 with Tapir 2.0.1 or later (ModifyStory and ModifyLayers).
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Original by sta.arch (Discord), shared in `#share-a-script` under the MIT licence.
Adapted for the marketplace for
[#3315](https://github.com/ENZYME-APD/tapir-archicad-automation/issues/3315).
