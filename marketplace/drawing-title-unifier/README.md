# Drawing Title Unifier

Finds the drawings on your layouts whose titles look different from the rest (another font, style,
text size or pen, or flipped) and gives them all the title style of one drawing you pick, in one
click and one Undo. The list can be saved to Excel.

## How to use it

1. Open the project and run the script. It reads every drawing placed on the layouts and master
   layouts, without opening any layout.
2. The window lists each drawing with the layout it is placed on, its name, and its title settings
   from Drawing Settings > Title: font and style, text size, text pen, symbol pen and whether it is
   flipped. *Differs in* names what differs from the reference, in red; the reference is green.
3. The reference is the most common title style at first. To use another one, select its row and
   press *Use selected row as reference*, or select that drawing on a layout in Archicad and press
   *Use Archicad's selection*.
4. The ticks of *Compare and copy* choose which settings are compared and copied: Font and style,
   Text size, Text pen, Symbol pen, Flipped. *Only drawings whose title differs* hides the others.
5. *Apply to the others...* lists the drawings it will change and asks first, then gives every
   drawing that differs the reference's ticked settings, reads the drawings again and says which
   ones Archicad did not change.
6. *Export...* saves the listed rows as an Excel workbook (`.xlsx`) or a CSV file.
7. *Refresh* reads the drawings again.

## Settings

- *Compare and copy*: every setting ticked.
- *Only drawings whose title differs*: off.

## What it changes

*Apply to the others...* changes the title settings of the drawings that differ, after you confirm,
in one call, so one Undo in Archicad takes the whole change back. *Font and style* also copies
whether the title uses the font of the Title panel for all its texts, and *Symbol pen* whether it
uses the pen of the Title panel for its lines; without that a copied font or pen would not show.
Nothing else of a drawing changes. Reading changes nothing.

*Export...* writes one file, where you choose in the save dialog; its default name is
`Drawing titles <date> <time>.xlsx`, with the columns of the list and each drawing's GUID.

## Limits

- It compares and copies the settings of the Title panel of Drawing Settings. It does not change
  the title type (the library part of the title), the title's own parameters or its position.
  A drawing showing no title is listed with *no title shown*.
- Text sizes are shown in millimetres, as the Archicad API gives them.
- A drawing in Teamwork that you have not reserved, or on a locked layer, is not changed; the
  script names it.
- Works in Archicad 25 to 30 with Tapir 3.0.0 or later.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by parikshit wadhwa on the Tapir Discord (#share-a-script) and filed as #4167, written
with the Tapir issue bot.
