# Template Alignment

Brings a project that was upgraded from an older Archicad (say 26 to 28) onto the template of the
new version in one pass. It lists the attributes of the project next to those of a template you
pick, and applies your decisions for all of them at once, after showing what will change. Two more
tabs move the values of an old property to another one before it is deleted, and move the elements
of an old classification system to the items of the same ID in a new one.

## How to use it

Save the project first, or work on a copy.

1. Run the script with the upgraded project open. On the *Template* line, pick the template file
   (`.tpl`, or a `.pln` that holds the attributes you want).
2. Archicad reads Layers, Surfaces and Building Materials only from an open project. To compare those
   too, open the same template in a second Archicad that has Tapir, press *Find* and pick it under
   *Template open in*.
3. Press *Compare*. Every attribute of the project gets a row, with its type, whether the project uses
   it (*Used*), and what the template has:
   - *same*: an attribute of the same name (green),
   - *similar*: a name that differs only in case, spaces or a few letters (orange), named in
     *Template attribute*,
   - *none*: nothing like it,
   - *template only*: an attribute only the template has (blue rows),
   - *template not read*: the template's attributes of this type could not be read (see step 2).
   The filters above the list show one type, one kind of match, or only the rows still to decide.
4. Select one or more rows, pick a decision below the list and press *Set*:
   - *Keep*: nothing changes (the default).
   - *Take template*: an attribute of the same name is overwritten with the template's version; a
     similar one is replaced by the template's attribute, which is imported first.
   - *Replace with*: the attribute is deleted, and the one picked under *Replacement* (of the project,
     or of the template, which is imported first) takes its place on every element, in the tool
     settings, Favorites, other attributes and graphic override rules.
   - *Delete*: an unused attribute is deleted. A used one needs a replacement, as with *Replace with*.
   - *Rename (prefix)*: the attribute keeps its settings and gets the prefix (default `Own - `), so
     your own attributes do not clash with the template's.
   - *Import* / *Leave out*: for rows only the template has.
   *Suggest decisions* fills in the usual ones for the rows still on *Keep*: the template's version for
   the same name, the similar attribute as replacement, and deleting unused attributes the template
   does not have. Check them before you apply them.
5. *Save decisions* keeps them for this project; the next time you run the script for it, *Compare*
   restores them. Closing the window asks whether to save them.
6. *Apply...* lists every change it will make and asks first. Then it imports, replaces, deletes and
   renames, and the *Report* tab lists each change with what was done and what failed.
7. *Export...* writes the list and the report into an Excel workbook.

### Properties

Pick the old custom property and the one its values go to, and press *Move values...*. Every
element with a value in the old property gets it in the new one; an element that already has a
value in the new property keeps it, unless you tick *Overwrite values*. An element the new property
is not available for (by its classification) keeps its value in the old property, and the report
names it. With *Delete the old property* (on by default) the old property is deleted only when every
value was moved.

### Classifications

Import the new system first (*Classification Manager > Import*). Pick the old and the new system and
press *Move elements...*: every element classified in the old system gets the item of the same ID in
the new one (or, with *Match an item without the same ID by its name*, the item of the same name). The
items without a match, and those whose elements could not be read, are listed in the report and left alone. *Delete the old system* deletes it
only when every element was moved.

## Settings

- *Template file*: empty; the one of the saved decisions when there are any.
- *Template open in*: none.
- *Prefix for Rename*: `Own - `.
- *Keep references by index*: off. With it, an imported Composite, Profile or Layer Combination refers
  to the Building Material, Surface or Layer of the same index in the project; use it only when the
  project and the template come from the same template.
- *Overwrite values* (Properties): off. *Delete the old property*: on.
- *Match an item without the same ID by its name* (Classifications): on. *Delete the old system*: off.

## What it changes

*Apply...* imports attributes from the template file, overwrites the attributes you chose with the
template's version, deletes attributes and puts their replacement in their place, deletes unused
attributes and renames attributes, after you confirm. *Move values...* writes property values and may
delete the old property; *Move elements...* classifies elements and may delete the old system.

Each command is one Undo step in Archicad: an *Apply* makes one per attribute type imported, one per
type replaced, one for the deletions and one for the renames, so Undo several times to take it all
back. Comparing, saving and exporting change nothing in the project.

Files it writes:
- `Documents/Tapir/template-alignment/<project name>.json`: the saved decisions.
- The Excel workbook of *Export...*, where you choose; its default name is
  `Template Alignment <project> <date> <time>.xlsx`.

Besides the Archicad it was started from, it asks the other Archicads on this computer
(`127.0.0.1`, ports 19723 to 19743) for their project name when you press *Find*, and reads the
attributes of the one you pick. It contacts nothing else.

## Limits

- Archicad 27 to 30, Tapir 2.2.0 or later.
- Archicad does not read Layers, Surfaces, Building Materials and MEP Systems from a closed file, so
  it cannot import them: for those, *Take template* is not offered, and a replacement must already be in
  the project (pick it with *Replace with*). Compare them by opening the template in a second Archicad.
  MEP Systems are not listed.
- Composites, Pen Sets, Layer Combinations and Operation Profiles cannot be replaced: Archicad has no
  Delete and Replace for them. They can be imported, overwritten by the template's version of the same
  name, renamed, or deleted when unused (Layer Combinations and Operation Profiles always).
- An imported Composite, Profile or Layer Combination that refers to Building Materials, Surfaces or
  Layers is not imported unless *Keep references by index* is on (see Settings); the report says so.
- Attribute names read from a template file are Archicad's short (8-bit) names, so a name with
  characters outside them may not match.
- Moving property values copies the value as text, as the old property shows it; an element showing
  the old property's default value gets that value too when the default could not be told apart.
- Elements of hotlinked modules keep the old attribute; the report names them.
- In a Teamwork project, reserve the attributes, properties and classifications first.
- Moving the project to the new Global Library (libpacks) is not part of this script.

It needs the `utilities/` and `aclib/` folders of [`builtin-scripts/`](../../builtin-scripts/) next to
it (see [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @weltmaister in #4173, written with the Tapir issue bot.
