# Door and Window Numbering by Zone and Position

Gives every door and window an ID built from the zone it opens into, such as `1.04` or
`1.04-W2`, numbered within each zone, and writes it to the Element ID. You choose whether doors,
windows or both are numbered, and only those with a chosen Position (exterior, interior, ...) and
on visible layers, if you like. Repeated IDs can get a letter, such as `1.04a` and `1.04b`.

## How to use it

1. Open the floor plan and run the script. It reads the doors of the current story with the
   Position *Interior* on visible layers and shows the new IDs next to the current ones; nothing is
   changed yet.
2. Choose which elements to number in *Elements*, *Types*, *Position* and *Layers*, and which zone
   side comes first in *Zone side first*, then press *Read elements*.
3. Adjust the patterns, the start number and the digits; the list updates as you type.
4. Press *Rename* and confirm. The status column shows the elements that could not be changed
   and why.

Each door or window belongs to the zone on the side chosen in *Zone side first*, or the zone on
the other side when there is none. The *Zone* column shows which side was used, `(to)` or
`(from)`. Within a zone they are numbered clockwise around the zone stamp, starting from the
north. Zones with the same number continue one count, from north to south. Doors and windows
without a zone are listed separately, with the reason, and are not renamed.

## Settings

| Field | Default | Meaning |
| --- | --- | --- |
| *Elements* | Current story | *Selection*, *Current story* or *Whole project*. |
| *Zone side first* | From zone | *To zone* or *From zone*, as Archicad's To Zone and From Zone properties name them. |
| *Doors* | `{zone}` | The pattern of the doors' IDs. |
| *Windows* | `{zone}-W{n}` | The pattern of the windows' IDs. |
| *Start at* | 1 | The first number in each zone. |
| *Digits* | 1 | The least number of digits of `{n}`, padded with zeros (2 gives `01`). |
| *Types* | Doors only | *Doors and windows*, *Doors only* or *Windows only*. The pattern of a type that is not numbered is greyed out. |
| *Position* | Interior | *Any*, or one of the values of Archicad's Position (*Exterior*, *Interior*, *Undefined*), named in the language of your Archicad. When your Archicad has no value named *Interior*, the default is *Any*. |
| *Layers* | Visible layers only | *Visible layers only* or *All layers*. |
| *Number repeated IDs, adding* | on, `{a}` | When ticked, an ID that more than one element would get has this added, counted in numbering order: `{k}` is 1, 2, ..., `{a}` is a, b, ... z, aa, ab, ... and `{A}` the same in capitals. Pick one of the suggestions or type your own, such as `.{k}` or `-{A}`. Unique IDs stay as they are. |
| *Digits of {k}* | 1 | The least number of digits of `{k}`. |

In the patterns `{zone}` is the zone number, `{name}` the zone name (also used for `{zone}`
when the zone has no number), `{n}` the running number within the zone and `{id}` the Element ID
as it was when the elements were read. With the defaults, the doors of zone 1.04 get `1.04` when
there is one, and `1.04a`, `1.04b`, ... when there are several. The script warns when new IDs
repeat.

## What it changes

The Element ID of the doors and windows whose new ID differs from the current one, after you
confirm. You can undo it in Archicad. It writes no files.

## Limits

- Only doors and windows; skylights and curtain wall panels are not numbered.
- With *Selection* and *Visible layers only*, selected doors and windows on hidden layers are left
  out.
- A new ID built with `{id}` changes the ID it was built from: pressing *Read elements* again
  builds the next ID from the new one.
- Works in Archicad 26 to 30 with Tapir 1.8.0 or later; Archicad 25 cannot tell which zone a
  door or window opens into.
- In a Teamwork project, an element you have not reserved may not be changed; it is shown as
  not changed, with the reason.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).
- To write the ID to a property instead of the Element ID, use
  [Door and Window Numbering by Zone](../door-window-numbering-by-zone/), which this script is
  based on.

## Credits

Original by Shoegnome (Discord `_shoegnome_`), shared in #4333, based on
[Door and Window Numbering by Zone](../door-window-numbering-by-zone/) (requested by @parikshit99
in #2001, written with the Tapir issue bot).
