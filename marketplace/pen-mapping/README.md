# Pen Mapping

Replaces one pen number with another across the project: in the pen parameters of library parts
(objects, doors, windows, lamps, skylights, labels), in the pens of model elements and 2D drafting
elements, and, if you ask for it, in building materials and composites. Handy when cleaning up
imported drawings or moving a template to a new pen set.

## How to use it

1. Optionally select elements in Archicad, to change only those.
2. Run the script from the Tapir palette. A small window opens.
3. Type the **Old Pen Index** and the **New Pen Index** (0 to 255).
4. Tick what to change under **Scope** (below).
5. Press **Replace** (or Enter). The script lists what it is about to change and asks first.
6. When it is done, a summary says how many elements, parameters, pen fields and attributes were
   changed, with notes on anything Archicad refused.

**Cancel** (or Esc) closes the window without changing anything.

## Settings

| Setting | Default |
| --- | --- |
| GDL elements: the pen parameters of objects, windows, doors, lamps, skylights and labels, also pen arrays | on |
| Construction elements: the pens of walls, slabs, roofs, columns, beams, meshes, morphs, shells and zones | off |
| 2D elements: the pens of polylines, fills, texts, labels, dimensions and level dimensions | off |
| Building Materials & Composites (global attributes) | off |
| Selected elements only | on when elements are selected when the script starts, else off and greyed out |

For model and 2D elements, every pen field of the element settings that holds the old pen is
changed (cut lines, cut fill foreground and background, view lines, contour, text pens and so on),
and a pen override that is switched on and uses the old pen. A pen that follows the building
material is not an override and is left alone: change the building material instead.

For texts and labels, the text pen, the pens of the text frame and its background, a symbol
label's pens and the pens of the leader line and its arrow are changed. A text or text label whose
text pen changes gets the new pen on all of its text, also on parts that had a pen of their own,
and a text label's text no longer wraps (Archicad rewrites its content). A text whose content
holds an autotext keeps its text pen; the summary lists it under *Notes*.

For building materials, the cut fill foreground and background pens are changed. For composites,
the frame pen of each skin is changed; the pens of the skin separator lines are not.

## What it changes

- It changes the model: the pens of the elements in the chosen scope, and with *Building
  Materials & Composites* the attributes themselves, which changes every element that uses them,
  whatever is selected.
- It writes no files.
- The changes are made in groups (one Tapir command per element type, up to 100 or 200 elements
  at a time), so undoing them in Archicad may take more than one Undo step.
- Elements Archicad does not let it change (on a locked layer, not reserved in Teamwork, ...) keep
  their pens; the summary lists them under *Notes* and does not count them.

## Limits

- Archicad 25 to 30, with the Tapir Add-On 2.0.1 or later.
- Lines are read, but Tapir has no command that changes the pen of a line, so lines that use the
  old pen are left as they are and counted under *Notes*.
- Arcs, circles, splines, curtain walls, stairs, railings, openings and MEP elements are not
  changed.
- *Selected elements only* does not apply to building materials and composites, which are always
  changed in the whole project.
- When it is run outside the Tapir palette, it connects to the first Archicad it finds on this
  computer.
- On Windows the window opens over the Archicad window; on macOS in the middle of the screen.

## Credits

Original by sta.arch (Discord), shared in `#share-a-script` under the MIT licence. Adapted for the
marketplace for [#4528](https://github.com/ENZYME-APD/tapir-archicad-automation/issues/4528).
