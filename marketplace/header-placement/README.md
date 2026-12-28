# Place Header Over Doors and Windows

Places a header (a beam) over each selected door and window. The beam takes the
current Beam tool settings (cross section, layer, pens, ...) and is placed a set
gap above the opening, extended past it at each end and set back a set distance
from the outside face of the wall.

## How to use it

1. Set up the Beam tool's default settings the way your headers should be (cross
   section, building material, layer, ...).
2. Select the doors and windows that need a header.
3. Run the script from the Tapir palette. It reads the selection and lists each
   door and window with the length and the bottom height its header will get, or
   why it is skipped.
4. Change the distances under **Header position** if needed. The list updates as
   you type.
5. Press **Apply** and confirm. The new beams are selected in Archicad.

Select other elements and press **Read selection** to start again.

## Settings

All distances are shown and typed in the project's working units
(Options > Project Preferences > Working Units), metric or imperial. A value with
a unit written out (`6 mm`, `1/4"`, `0'-3 1/2"`) is read in that unit.

| Setting | Default |
| --- | --- |
| Gap above the element | 1/4" (6.35 mm) |
| Extend past element, left end | 3 1/2" (88.9 mm) |
| Extend past element, right end | 3 1/2" (88.9 mm) |
| Gap from the wall's outside face | 1/2" (12.7 mm) |

Left and right are seen standing outside the wall, looking at it.

The top of a window is the top of its 3D box. The top of a door is the bottom of
its 3D box plus its built-in property **W/D Opening Height on the Reveal Side**
(group **Window/Door**), as a door's 3D box often follows the leaf rather than
the opening. The property's name and group are set at the top of the script
(`DOOR_HOLE_HEIGHT_PROPERTY_NAME`, `DOOR_HOLE_HEIGHT_PROPERTY_GROUP`).

## What it changes

- It changes the model: it creates one beam per door or window it lists as
  ready, and moves each new beam once to its exact place (the Beam tool's anchor
  and offset decide where a new beam lies, so the script measures it and moves
  it). Nothing else is changed.
- Creating and moving are separate steps, so Undo in Archicad may take more than
  one step to remove the headers.
- It writes no files.

## Limits

- Archicad 29 and 30, with the Tapir Add-On 2.0.1 or later.
- Only doors and windows in straight walls. Doors and windows in curved,
  trapezoid or polygonal walls, and other selected elements, are skipped, with
  the reason in the Status column.
- When the host wall has a reference line offset, the Status column asks you to
  check the header's position.
- A beam wider than the wall is placed, with a warning.
- Doors are found by the English name of their opening height property. In
  Archicad in another language, doors are skipped ("door opening height not
  available") until the property's name and group at the top of the script are
  changed to the ones your Archicad shows. Windows are not affected.

## Credits

Original by Shoegnome (Discord), shared in `#share-a-script` under the MIT
licence. Adapted for the marketplace for
[#4332](https://github.com/ENZYME-APD/tapir-archicad-automation/issues/4332).
