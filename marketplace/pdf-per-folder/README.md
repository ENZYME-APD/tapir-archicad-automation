# PDF per Folder

Publishes the layouts of the folders you check in a Publisher Set and combines the layouts of
each folder into **one PDF, named after the folder**: one PDF per folder, its pages in the order
of the Publisher Set, with a bookmark for each layout.

## How to use it

1. In Archicad, make a Publisher Set whose folders hold the layouts of each PDF, e.g. by
   dragging subsets of the Layout Book into it. Set its items to publish as PDF.
2. Open the project and run the script.
3. Pick the *Publisher Set*. Its folders and layouts are listed; the *Layouts* column counts the
   layouts in each folder, its subfolders included.
4. Click the *One PDF* column of each folder you want as a PDF, or use *Check all folders* and
   *Uncheck all*.
5. Pick the output *Folder* with *Browse...* and press *Publish*.
6. Archicad publishes the layouts one at a time, and Archicad is busy meanwhile. The Tapir
   palette shows the progress in a ring with a red Stop button (Tapir 3.0.0 or later); the
   window's *Stop* button does the same. A stop finishes the current layout and writes no PDF of
   a folder that is not complete.
7. The *PDFs* table lists each folder's PDF with its pages, or why it was not written.

## Settings

- *Add a bookmark for each layout* (default on): each layout's first page gets a bookmark with
  its ID and name, as the Publisher Set shows them.

## What it changes

Nothing in the project. It writes one PDF per checked folder, `<folder name>.pdf`, into the
folder you picked, and **replaces a PDF of the same name there**. Two checked folders of the same
name get `name.pdf` and `name (2).pdf`. Archicad publishes each layout into a temporary folder,
which the script deletes when it is done; while it writes a PDF it uses `<name>.pdf.combining.tmp`
next to it, which it deletes when it fails.

## Limits

- Each layout is published as the Publisher Set publishes it (paper size, PDF settings); the
  folder saved in the Publisher Set is not used. Items that publish to another format than PDF
  (DWG, images) cannot go into a PDF: the folder's PDF is then not written, and the table says
  which layout is missing.
- A folder's PDF holds the layouts of its subfolders too. Check a subfolder as well to get a PDF
  of its own. Layouts that are in no folder of the set are not published.
- The layouts are published one at a time, so a set of many layouts takes longer than
  publishing it in one go.
- A folder's PDF is built in memory, so a very large folder needs about as much memory as its
  PDF's size.
- On Windows a PDF that is open in a PDF viewer cannot be replaced: close it and run the
  script again.
- Works in Archicad 25 to 30 with Tapir 2.0.1 or later. The progress ring in the palette needs
  Tapir 3.0.0.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)), and the
  package `pypdf` (BSD-3-Clause, combines the PDFs), which `uv` installs on first run, with
  Python 3.11 to 3.14.

## Credits

Requested by Trthvlu on Discord in #4358, written with the Tapir issue bot.
