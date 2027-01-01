# Flattened PDF Publisher

Publishes a Publisher Set, or only the items you check, exactly as Archicad publishes it, and
then turns every PDF it wrote into a **flattened** PDF ("Print as Image"): each page becomes an
image at the resolution you choose, with the same page size and orientation. Large drawing sets
then open and scroll fast in PDF viewers, on site tablets and in e-mail.

**A flattened page is a picture.** It has no selectable or searchable text, no layers and no
vector lines: you cannot measure on it precisely or copy text from it. Keep the vector
originals (the default) when anyone needs those.

## How to use it

1. Open the project and run the script.
2. Pick the *Publisher Set*. Its items are listed with a check mark; click the *Publish* column
   of an item, or of a folder to check or uncheck everything in it, or use *Check all* and
   *Uncheck all*. With every item checked the whole set is published.
3. Pick the output *Folder* with *Browse...*.
4. Choose whether to keep the vector PDFs, the resolution, the colour and the image compression
   (see *Settings*), and press *Publish and flatten*.
5. Archicad publishes the set into the folder; a large set takes minutes, and Archicad is busy
   meanwhile. Then the script flattens the PDFs page by page. The Tapir palette shows its
   progress in a ring with a red Stop button (Tapir 3.0.0 or later); the window's *Stop* button
   does the same. A stop finishes the current page, deletes the half-written flattened file and
   leaves the rest as Archicad published them.
6. The *Files* table lists every file Archicad wrote with its pages, its size before and after
   flattening and what was done. *Export...* saves the table as an Excel workbook (`.xlsx`) or a
   CSV file.

## Settings

- *Keep the vector PDFs and add name (flattened).pdf next to each* (default), or *Replace the
  vector PDFs with the flattened ones*.
- *Resolution (DPI)*: 200 (default); 150, 200 or 300 from the list, or type any number from 50 to
  600. Higher is sharper and larger: a page of 300 DPI has 2.25 times the pixels of one of 200 DPI.
- *Render in*: *Colour* (default), *Greyscale* or *Black and white* (every pixel black or white,
  the smallest files for line drawings).
- *Images*: *JPEG (smaller)* (default, quality 85, without colour subsampling so thin coloured
  lines keep their colour) or *Lossless (sharper)* (no compression artefacts, usually larger).
  *Black and white* is always lossless.

## What it changes

Nothing in the project. Archicad publishes the set into the folder you picked (the folder saved
in the Publisher Set is not used), and the script writes its files only there: for each PDF
Archicad wrote, `name (flattened).pdf` next to it, or the flattened PDF in place of it. While it
writes one it uses a temporary `name.flattening.tmp` in the same folder, which it deletes when it
stops or fails. A flattened file of the same name from an earlier run is replaced; while it is open
in a PDF viewer that is not possible, and the file is listed as *Failed*. *Export...* writes the table where you choose in the save dialog.

## Limits

- PDFs only: files of other formats that the Publisher Set writes (DWG, DXF, images, ...) are
  left as they are and listed as *Skipped: not a PDF*. The format of each item is the one set in
  the Publisher Set; the Archicad API cannot choose it.
- The script finds the files Archicad wrote by what changed in the folder during publishing, so
  pick a folder that does not hold more than 20000 files and folders (an empty folder is best).
- The output folder must be a local or network folder. The Publisher Set's own destination (the
  Internet, a BIMcloud or Teamwork file server) is not used.
- Pages are rendered one at a time, so memory use stays at about one page. In colour an A1 page
  takes about 750 to 900 MB while it is rendered at 300 DPI and 350 to 400 MB at 200 DPI, an A0
  page twice that; greyscale and black and white take less than a quarter of it.
- A page keeps its size and orientation exactly. Links, bookmarks, layers and text of the
  original PDF are not carried over.
- Works in Archicad 25 to 30 with Tapir 2.0.1 or later. The progress ring in the palette needs
  Tapir 3.0.0; with an older Tapir the window shows the progress.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)), and the
  packages `pypdfium2` (Apache-2.0 or BSD-3-Clause, renders the pages with Google's PDFium) and
  `Pillow` (MIT-CMU, encodes the images), which `uv` installs on first run, with Python 3.11 to
  3.14.

## Credits

Requested by @parikshit99 in #4183, written with the Tapir issue bot.
