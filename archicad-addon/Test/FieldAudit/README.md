# Field round trip audit

The [field coverage page](https://archicad-api.com/field-coverage/) is a static estimate read from the
code: "key, written" means some code of the add-on writes the field by name, not that the command
applies the value. In #3054 `ModifyColumns` answered success for `isFlipped` and left the column as it
was. [`field_round_trip_audit.py`](field_round_trip_audit.py) measures it on a live Archicad (#3227).

## What it does

For each element type in its `RECIPES` (walls, columns, beams, slabs, roofs, meshes, morphs, shells,
zones, windows, doors, objects, lamps, texts, hatches, polylines, lines, arcs, circles, splines and
hotspots) it creates one element 5 km from the origin, then:

1. **generic:** writes every writable field with `SetElementFields`, one at a time, with a value that
   differs from the element's, reads it back with `GetElementFields` and sets it back;
2. **typed:** for every field the page marks with a key, writes it through the type's own command
   (`Modify<Type>s`, or `SetDetailsOfElements` for lines, arcs, circles, splines and hotspots) with the
   key of the same name that `GetDetailsOfElements` returns (or a probe of `TYPED_PROBES`, for keys
   named otherwise and for enumerations), reads it back and sets it back.

It deletes the element at the end of its type. Each write is classified as

| Result | Meaning |
|---|---|
| applied | the value read back is the value sent |
| clamped | the value changed, but not to the value sent |
| no effect | the command answered success and the value did not change |
| refused | the command answered with an error item and the value did not change |
| conditional | not applied on its own, applied with the setting `CONDITIONS` names (e.g. `beamShape VerticallyCurved` for a beam's `verticalCurveHeight`) |
| skipped | no different value to send (a Guid), read only, not in the element's active union member, or a key of `GetDetailsOfElements` that the type's command does not take (Archicad refuses it with 4002 before the command runs) |
| crashed | Archicad stopped answering during this write (found by `--resume`) |

A typed write that was not applied (no effect or clamped) while the command reported neither an error nor
a warning is marked **silent**: it breaks rule 3 of *Command design* in [CLAUDE.md](../../../CLAUDE.md)
("No success when nothing happened") and should be fixed in the command.

## Running it

Open an empty, untitled project in Archicad 29 or later (the field commands need the field table of
Archicad 29 or 30) with the Tapir Add-On 2.0.1 or later, then, from any folder:

```
python archicad-addon/Test/FieldAudit/field_round_trip_audit.py                         # every type
python archicad-addon/Test/FieldAudit/field_round_trip_audit.py --types Column,Beam     # some types
python archicad-addon/Test/FieldAudit/field_round_trip_audit.py --skip-generic          # typed keys only
python archicad-addon/Test/FieldAudit/field_round_trip_audit.py --max-fields 10         # a quick try
python archicad-addon/Test/FieldAudit/field_round_trip_audit.py --resume                # after a crash
```

- `--port` picks the Archicad, as in every script that uses `aclib`.
- `--coverage` gives the page's data, a path or a URL; by default the published
  `field-coverage.json` of the `api-coverage` branch is downloaded. Without it nothing counts as keyed,
  and the measured coverage cannot be compared with the page.
- `--out-dir` (default `field-audit-out`) receives the results. Every probe is appended to
  `field-round-trip.partial.jsonl` as it finishes, and the probe that is running is in
  `field-round-trip.current.json`: when Archicad quits on a write, `--resume` records that probe as
  crashed and goes on after it.

Writing arbitrary values into every field can make Archicad refuse or misbehave; run it on a throwaway
project, never on a real one.

## Output

- `field-round-trip.json`: every probe (element type, field path, pass, value before, sent and read back,
  the command's message or warnings, the fields a typed key changed) and the summary.
- `field-round-trip.md`: per element type,
  - **measured (key)**: the fields whose write through a key of their own took effect (applied or
    conditional), out of the page's denominator: every field but the read-only and not-needed ones,
    so it compares directly with the page's share;
  - **page (key)**: the page's own static share for the same types;
  - **SetElementFields**: the fields the generic command wrote;
  - **claimed, not applied**: the fields the page marks "key, written" whose typed write had no effect
    or was clamped, listed with the value sent and read back, and whether it was silent.

The summary also says how many "key, written" fields had no typed key the script could match: those are
not measured, rather than counted as failures. Add a probe to `TYPED_PROBES` (and a condition to
`CONDITIONS`) to measure one.

## On the field coverage page

[`results/field-round-trip.json`](results/field-round-trip.json) is the run the
[field coverage page](https://archicad-api.com/field-coverage/) shows: `tools/generate_field_coverage.py` joins
its results to the fields, and the page gives each field its result through its own key and through
`SetElementFields`, with the share of the measured fields that took effect. To update it, run the full audit
on an empty, untitled project and commit its `field-round-trip.json` there. The file names the Archicad it
was measured on (`archicad`) and when (`generatedAt`); say which Tapir version you ran in the commit message.

The script uses only the standard library and `aclib`. Its classification and summary are tested without
Archicad by [`tools/tests/test_field_round_trip_audit.py`](../../../tools/tests/test_field_round_trip_audit.py)
(`python -m unittest tools/tests/test_field_round_trip_audit.py`), which the add-on build check runs with the rest of `tools/tests/`.
