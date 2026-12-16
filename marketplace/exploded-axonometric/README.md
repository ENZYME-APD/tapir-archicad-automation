# Exploded Axonometric

Makes an exploded axonometric picture of the building for a presentation: every story you pick
is drawn alone in the 3D window, with the same axonometric projection and the same zoom, and the
pictures are stacked into one PNG, the lowest story at the bottom, with a gap and dashed lines
between them.

## How to use it

1. Open the project. In the 3D window, set the 3D style the picture should have (one with a
   **plain background**, for example a white model with contours) and show the layers you want.
   Make the 3D window as large as the picture should be: the picture has its pixels.
2. Run the script and pick the stories (all are picked at first).
3. Choose the projection, the distance between the stories and the folder, and press
   *Make exploded view*.
4. Archicad shows each story in the 3D window in turn, then the window gets its projection,
   stories and zoom back. The status line names the picture when it is saved.
5. Put the PNG on a layout or a worksheet (drag it in, or *File > External Content > Place
   External Drawing*).

## Settings

- *Stories*: the stories to draw; all by default.
- *Projection*: *Isometric* (default), *Dimetric*, *Monometric* or *Frontal*, or *Current 3D
  view*, which keeps the axonometry the 3D window has.
- *Azimuth (degrees)*: 270 (default), the direction the model is seen from, as in Archicad's 3D
  Projection Settings. Not used with *Current 3D view*.
- *Distance between stories (%)*: 100 (default), from 10 to 400. How far each story is raised
  above the one below, in percent of the drawn height of the tallest story: at 100 the stories
  just clear each other, less makes them overlap, more leaves air between them.
- *Trim elements that span several stories to each story* (on): a column or wall that runs
  through several stories is cut at each story instead of being drawn whole with its home story.
- *Dashed lines between the stories* (on): vertical dashed lines at the left and right ends and
  at the front corner of each story, up to the story above.
- *Transparent background* (off): the picture has no background, so it can lie on a drawing.
- *Keep the picture of each story too* (off): leaves `<project> exploded story <index>.png` next
  to the result.
- *Folder*: `Documents/Tapir/Exploded Axonometric` by default.

## What it changes

Nothing in the project. While it runs it changes the 3D window's projection, its 'Filter and Cut
Elements in 3D' stories and its zoom, and puts them back at the end. It writes
`<project> exploded.png` into the folder (an older one is overwritten), and the pictures of the
stories, which it deletes again unless you keep them.

## Limits

- The result is a picture, not a live view: run the script again after the model changed.
- It is as large as the 3D window. For print, enlarge the window (a second or a larger screen
  helps) before you run it.
- The 3D style needs a background of one plain colour; a sky or a gradient cannot be cut away.
- An axonometry only: a perspective's stories do not fit on each other.
- A story shows what its elements' home story puts there, as in 'Filter and Cut Elements in 3D':
  a roof belongs to its home story, a slab to the story it is the floor of.
- The dashed lines follow each story's outline in the picture, so they suit stories with a
  similar footprint; switch them off for others.
- Archicad 27 or later (the story filter of the 3D window can be set from there), Tapir 3.0.0 or
  later. Needs the package `Pillow` (MIT-CMU), which `uv` installs on first run.

## Credits

Original by Parikshit Wadhwa (@parikshit99), written with Claude Code.
