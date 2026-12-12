# Field coverage rules

The rules of the element field coverage (`tools/generate_field_coverage.py`, #2883). The generator reads
every `*.json` file of this folder, sorted by file name, and merges them. One file per family of element
types (railings, curtain walls, labels, ...), so pull requests on different families do not change the
same file. Two files must not have a rule for the same struct and path: the generator stops with an error.

Each file has a short `_comment` and these lists:

- `notNeeded`: fields that need no command key of their own, each with the reason. The share of fields
  with a key leaves them out. Add a rule only for a field that is not a setting a user makes (a computed
  count, the position of one placed sub-element, a link to another element), with a short reason (shown on
  every row of the field coverage) and, in `note`, the DevKit header comment it rests on; never to make the
  number look better.

A path is a field's path as `archicad-addon/Sources/ElementFieldTable.cpp` writes it, or a prefix ending
in `.*`; array indices are ignored. A rule only applies to a field no code names: a field that gets a key
counts as having one, and the generator warns about a rule that then matches nothing.
