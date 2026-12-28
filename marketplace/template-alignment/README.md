# Template Alignment

Brings a project that was upgraded from an older Archicad (say 26 to 28) onto the template of the
new version in one pass. It lists the attributes of the project next to those of a template you
pick, and applies your decisions for all of them at once, after showing what will change. It can
give the template's attributes the template's index, so the template's library parts and Favorites
find them. Two more tabs move the values of an old property to another one before it is deleted,
and move the elements of an old classification system to the items of the same ID in a new one.

The window is in German when Archicad is a German version, and in English otherwise; *Language*
switches it by hand.

## How to use it

Save the project first, or work on a copy.

1. Run the script with the upgraded project open. On the *Template* line, pick the template file
   (`.tpl`, or a `.pln` that holds the attributes you want).
2. Archicad reads Layers, Surfaces, Building Materials and MEP Systems only from an open project. To
   compare those too, and to know their indexes in the template, open the same template in a second
   Archicad that has Tapir, press *Find* and pick it under *Template open in*.
3. Press *Compare*. Every attribute of the project gets a row, with its type, its index, whether the
   project uses it (*Used*), and what the template has:
   - *same*: an attribute of the same name (green),
   - *similar*: a name that differs only in case, spaces or separators (`Punktlinie, eng` and
     `Punktlinie eng`), that differs in a few letters (marked *(close name)*), or that is the template's
     name once an office prefix is taken off (marked *(without prefix)*), in orange, named in
     *Template attribute*, with its index in the template. Names with other numbers are never similar:
     `Beton 1` and `Beton 2`, `Stahlbeton C25` and `Stahlbeton C30`, `Linie 0.25` and `Linie 0.35`,
     `24 Wand` and `Wand`,
   - *none*: nothing like it,
   - *template only*: an attribute only the template has (blue rows),
   - *template not read*: the template's attributes of this type could not be read (see step 2).
   *Used* is `?` where Archicad cannot tell: Operation Profiles and MEP Systems, and every attribute of
   a type whose used attributes Archicad counts differently from the check (it then sees a use the
   check does not, such as an index typed into a GDL script), so those need a replacement like a used
   one. A Layer Combination counts as used when a view of the View Map uses it, a Pen Set when an
   element or a view that stores its pen set uses it.
   The filters above the list show one type, one kind of match, the rows whose project or template
   attribute has the text typed under *Name* in its name, or only the rows still to decide: the
   *similar* and *none* rows on *Keep*, and the suggested imports. A click on a column heading sorts
   the list by it, a second click the other way.
4. Select one or more rows, pick a decision below the list and press *Set*. The list of decisions
   offers only those that fit every selected row (for example no *Import* for a row of the project, no
   *Replace with* for a type Archicad cannot replace):
   - *Keep*: nothing changes (the default).
   - *Take template*: an attribute of the same name is overwritten with the template's version. A
     *similar* one (`Beton, rauh` for the template's `Beton rauh`) is not overwritten but replaced: the
     template's attribute is imported, and the project's one is deleted with the template's taking its
     place everywhere, as with *Replace with*.
   - *Replace with*: the attribute is deleted, and the one picked under *Replacement* (of the project,
     or of the template, which is imported first) takes its place on every element, in the tool
     settings, Favorites, other attributes and graphic override rules.
   - *Delete*: an unused attribute is deleted. A used one needs a replacement, as with *Replace with*.
   - *Rename (prefix)*: the attribute keeps its settings and gets a new name, so your own attributes
     do not clash with the template's. For one selected row, type the new name under *Replacement / new
     name* (it starts as the prefix and the name); several selected rows each get the prefix (default
     `Own - `).
   - *Import* / *Leave out*: for rows only the template has. A template-only attribute that a *similar*
     row of the project points to is set to *Import* by *Compare*, shown as *Import (suggested)*; it is
     imported unless you change it, but counts as decided only once you set it yourself.
   *Suggest decisions* fills in the usual ones for the rows still on *Keep*: the template's version for
   the same name, the template's attribute as replacement when the names differ only in case, spaces
   or separators, and deleting unused attributes the template does not have. A name similar
   *(without prefix)* or as a *(close name)* stays on *Keep*: such a name may mean another attribute,
   so you pick its replacement yourself; with the row selected, the template's close names come first
   under *Replacement*. Check the suggestions before you apply them.
5. *Save decisions* keeps them for this project; the next time you run the script for it, *Compare*
   restores them. Closing the window asks whether to save them. Pressing *Compare* again in the same
   session (for example after changing the office prefixes) keeps the decisions you made, saved or not;
   one that no longer fits the new comparison goes back to the default, and the palette's output lists
   it. Enter runs *Compare* only in the *Template file* field.
6. For several hundred rows it can be quicker to decide in Excel: *Export...*, fill in the *Decision*
   column (the decisions as the list names them, in English or German) and *Replacement / new name*
   (the replacement, or for *Rename (prefix)* the new name; empty takes the prefix), save, and
   *Read from Excel...*. Rows are found by their *GUID*, else by *Type* and name; rows that do not fit
   are listed in the *Report* tab. A replacement name that is in neither the project nor the template
   is reported with the names close to it. A row left on *Import (suggested)* stays a suggestion;
   *Import* confirms it.
7. *Preview* lists every change *Apply...* would make in the *Report* tab, and changes nothing: it asks
   Archicad with the dry runs of the commands (`dryRun`), so each row says *would be done*, *would fail*
   (with the reason: a name not found in the template file, a Composite or Profile reference the
   project has no attribute for, a replacement that would not be imported, a new name already taken)
   or *check*: done, but worth a look first, for an import whose Building Material, Surface or Layer
   taken by index (*Keep references by index*) has another name in the project than in the template,
   for elements of hotlinked modules that keep the old attribute, and for Archicad's warnings. The
   names by index are compared only when the template is open in a second Archicad, as only then are
   its names of these types known. Decisions that cannot be carried out are listed as *skipped*, also
   those that contradict each other: a replacement by an attribute that is itself deleted or replaced
   in the same *Apply*, and two attributes that would replace each other.
8. *Apply...* runs the same preview first, so the *Report* tab shows the whole list, and asks. Then it
   imports, replaces, deletes and renames, and the *Report* tab lists each change with what was done
   and what failed. After each step it reads the project again: an attribute that Archicad did not
   delete, or kept a copy of, is reported as such, never as done. Just before deleting unused
   attributes it reads again which are used, and skips one that is used now (drawn since *Compare*,
   say).
9. *Export...* writes the list and the report (the preview, or the result of *Apply*) into an Excel
   workbook.

### Keeping the template's indexes

Archicad links elements, library parts and Favorites to attributes by their index. In an upgraded
project the template's indexes are mostly taken by other attributes. With *Give the template's
attributes the template's index* ticked, *Apply...* also:

1. before the import, moves every attribute of the project that has a name of the template to the
   template's index, and the attributes in the way to free indexes from the number in *free indexes
   from*, never to an index of the template, which a later import may want (see *Free indexes from*
   below);
2. after the import, the replacements, deletions and renames, does the same for the attributes that
   were imported.

It does so only for the attribute types that have a decision in this *Apply* (one that changes
something, not *Keep* or *Leave out*), so a type you did not decide on keeps its indexes. With no
decision at all, *Apply...* only gives every type the template's indexes.

This works for Line Types, Fill Types, Surfaces, Building Materials, Zone Categories and Layers, the
types Archicad can move to another index. The indexes of Surfaces, Building Materials and Layers are
known only from a second Archicad with the template open (step 2). Index 1 (the Archicad Layer, the
solid line) is left alone. As the template's Building Materials, Surfaces and Layers then have their
template index, *Keep references by index* (see Settings) imports Composites, Profiles and Layer
Combinations right.

#### Free indexes from

With `auto` (the default; an empty field is the same), the attributes in the way go, per type, to
the index just above the highest one of the project and of the template. To move an attribute to an
index, Archicad first fills every free index below it with a temporary attribute, so a start far
above the indexes in use (like 1000 when they end near 250) makes every move create and delete
hundreds of them, and the moved attributes keep that high index for good. Type a number to choose
the start yourself: the preview then lists as *check*, per type, a start that is not above the
template's highest index (the attributes in the way skip the template's indexes but fill the gaps
between them) or more than 50 above the highest index in use.

### Properties

Pick the old custom property and the one its values go to, and press *Move values...*. Both must
hold the same kind of value (a text, a number, a length, an option set, a list ...); otherwise
nothing is moved and the window says why. Every element with a value of its own in the old property
gets it in the new one, exactly as stored (all decimals, whatever the project's units); an element
showing the old property's default is left alone. An element that already has a value of its own in
the new property keeps it, unless you tick *Overwrite values*. An option of an option set goes to
the option of the same non-localized value, else the same text, in the new property; an element
whose option the new property does not have keeps its value in the old property, and the
confirmation names those options. An element the new property is not available for (by its
classification) keeps its value in the old property, and the report names it. With *Delete the old
property* (on by default) the old property is deleted only when every value was moved.

### Classifications

Import the new system first (*Classification Manager > Import*). Pick the old and the new system and
press *Move elements...*: every element classified in the old system gets the item of the same ID in
the new one (or, with *Match an item without the same ID by its name*, the item of the same name, when
only one item of the new system has that name; the confirmation and the report name each item matched
by its name). An item whose name several items of the new system have (as "Other" or "General" often
are, in different branches) is not guessed: it is listed with the IDs of those items. The items
without a match, and those whose elements could not be read, are listed in the report and left alone.
*Delete the old system* deletes it only when every element was moved.

## Settings

- *Template file*: empty; the one of the saved decisions when there are any.
- *Template open in*: none.
- *Language*: like Archicad (German for a German, Austrian or Swiss Archicad, English for every other).
  Kept for the next run.
- *Match names without an office prefix*: on. Takes off the text before ` | `, the text before `, `
  when it is one of your prefixes or shorter than the rest, a short first word in capital letters
  followed by a space, `:` or `|` (`MW Kalksandstein` → `Kalksandstein`, `Decke | Holzrahmen` →
  `Holzrahmen`, `AB, Kies` → `Kies`), and the prefixes you type, separated by `;` (empty by default).
  `WU-Beton`, `KS-Mauerwerk`, `0.25 Linie` and `Beton, rauh` stay whole. Such a match is always
  *similar*, never *same*, only counts when the rest is the template's name and has the same numbers,
  and is never suggested as a replacement.
- *Prefix for Rename of several rows*: `Own - ` (`Eigen - ` in German).
- *Keep references by index*: off. With it, an imported Composite, Profile or Layer Combination refers
  to the Building Material, Surface or Layer of the same index in the project; use it only when the
  project and the template come from the same template, or with the template's indexes kept.
- *Give the template's attributes the template's index*: off; *free indexes from*: `auto` (just above
  the highest index of the project and the template, per type). A decisions file of version 1.2.0 or
  earlier that holds 1000, the old default, opens with `auto`; another number in it is kept.
- *Overwrite values* (Properties): off. *Delete the old property*: on.
- *Match an item without the same ID by its name* (Classifications): on. *Delete the old system*: off.

The options of the Attributes tab are saved with the decisions.

## What it changes

*Apply...* imports attributes from the template file, overwrites the attributes you chose with the
template's version, deletes attributes and puts their replacement in their place, deletes unused
attributes, renames attributes and, with the template's indexes kept, moves attributes to other
indexes, after you confirm. *Move values...* writes property values and may delete the old property;
*Move elements...* classifies elements and may delete the old system.

Each command is one Undo step in Archicad: an *Apply* makes up to two per attribute type imported (the
imports and the overwrites), one per type replaced, one for the deletions and one for the renames, and
with the template's indexes kept up to four per type moved, so Undo several times to take it all back.
Comparing, the preview, saving, exporting and reading from Excel change nothing in the project.

Files it writes:
- `Documents/Tapir/template-alignment/<project name>.json`: the saved decisions and options.
- `Documents/Tapir/template-alignment-settings.json`: the language picked.
- The Excel workbook of *Export...*, where you choose; its default name is
  `Template Alignment <project> <date> <time>.xlsx`.

It reads the workbook you pick with *Read from Excel...*.

Besides the Archicad it was started from, it asks the other Archicads on this computer
(`127.0.0.1`, ports 19723 to 19743) for their project name when you press *Find*, and reads the
attributes of the one you pick. It contacts nothing else.

## Limits

- Archicad 27 to 30, Tapir 2.2.0 or later. In Archicad 27 the window is in English unless you pick
  German, as Archicad 27 does not tell its language.
- Archicad does not read Layers, Surfaces, Building Materials and MEP Systems from a closed file, so
  it cannot import them: for those, *Take template* is not offered, and a replacement must already be in
  the project (pick it with *Replace with*). Compare them by opening the template in a second Archicad.
- Composites, Pen Sets, Layer Combinations, Operation Profiles and MEP Systems cannot be replaced:
  Archicad has no Delete and Replace for them. They can be imported (not MEP Systems), overwritten by the
  template's version of the same name, renamed, or deleted when unused (Layer Combinations no view uses
  and Operation Profiles always; MEP Systems never, as their use is not known).
- Only Line Types, Fill Types, Surfaces, Building Materials, Zone Categories and Layers can be moved
  to the template's index. Moving one rewrites every element, view, Favorite and attribute that uses
  it, which takes time in a large project. Layers moved keep their Favorites on the old index (Archicad
  does not update them), and indexes typed into GDL scripts are not found.
- An imported Composite, Profile or Layer Combination that refers to Building Materials, Surfaces or
  Layers is not imported unless *Keep references by index* is on (see Settings), nor when the project
  has no attribute for one of its references; the report names those references, by the template's
  index and, when the template is open in a second Archicad, by name, so you can import or map them
  first.
- The preview asks Archicad about the project as it is. A replacement that is imported first is only
  checked for its import, the moves to the template's indexes are counted, not tried, and a reference
  the dry run cannot map but the moves would put in place is listed as *check*. Renames are checked
  by name, as Archicad has no dry run for them.
- The *Template file* must be the template, not the open project itself; *Compare* and *Apply...* say
  so when it is.
- Replacing or moving an attribute that windows and doors use (a line type or surface of their
  parameters) needs Tapir 3.0.1 or later; an older Tapir reports those windows and doors as elements
  that could not be changed and leaves the attribute as it was.
- When Archicad cannot put the replacement in every place an attribute was used (a Favorite, a tool
  default, a rule), it keeps a copy of the old attribute under its name; the report names it as
  *partly*, with Archicad's warnings.
- Attribute names read from a template file are Archicad's short (8-bit) names, so a name with
  characters outside them may not match.
- Elements of hotlinked modules keep the old attribute; the report names them.
- In a Teamwork project, reserve the attributes, properties and classifications first.
- Moving the project to the new Global Library (libpacks) is not part of this script.

It uses the `utilities/` and `aclib/` helpers of [`builtin-scripts/`](../../builtin-scripts/), which
the Tapir palette provides; nothing needs to be copied next to it (see
[The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @weltmaister in #4173, written with the Tapir issue bot. Version 1.1.0 follows their
test on a real project in #4185, version 1.2.0 their second test in #4218, with their German wording,
and version 1.3.0 their review of the script in #4256 to #4258 and #4260 to #4264.
