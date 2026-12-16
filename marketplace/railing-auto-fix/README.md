# Railing Auto-Fix

Checks the railings you pick against code limits: the top rail height, the handrail height, the clear gap
between balusters, the gap below the bottom rail and the distance between posts. Then it works out, for each
failing segment, the settings that meet every limit with the least change and the least material, shows them
before and after, and applies them in one Undo step.

**A design aid, not a compliance certificate.** The presets are starting points: check the limits and the
results against the code that applies to your project.

## How to use it

1. Select railings in Archicad, or pick *Current story* or *Whole project* in the window.
2. Pick a preset, which fills in the limits, and change any of them to match your code.
3. Press **Check**. The list shows every check that fails (red: cannot be solved here; orange: will change),
   the settings that will change with their value now and after, and a line per segment with its length,
   slope, baluster width and where that width came from. The failing railings are highlighted.
4. Press **Apply** to change all the railings with orange rows, or select rows first to change only their
   railings. The railings are read back and checked again: blue rows are fixed, red rows still fail or were
   refused by Archicad.
5. **Export...** writes the list to an Excel or CSV file. **Select in Archicad** (or a double-click) selects the
   railings of the selected rows.

## What it checks

| Check | Measured as |
| --- | --- |
| Top rail height | the segment's height plus its vertical offset |
| Handrail height | the height of the segment's handrail plus the vertical offset (only when the segment shows a handrail) |
| Gap below the bottom rail | the height of the segment's rail plus the vertical offset (only for a visible rail whose height is not relative) |
| Clear gap between balusters | the baluster spacing minus the baluster's width |
| Distance between posts | one pattern's length when the pattern has inner posts, else the whole segment |

The baluster spacing follows Archicad's distribution of the baluster set over its span (the pattern without the
set's begin and end offsets): *Divisions* divides it into that many equal parts, *Best division by length* into
the fewest equal parts no longer than the length, *Pattern length* uses the length itself. Lengths are taken in
plan, so a sloping segment gets the horizontal gap between its vertical balusters.

The baluster's width is the first GDL parameter of the window's list (default `A`) that a placed baluster of the
segment has; else that parameter's default in the baluster's library part; else the width set in the window.

A begin or end offset of the baluster set wider than the gap is listed too; the script does not change it.

## How it solves

For each failing segment it chooses two whole numbers: the number of patterns *n* along the segment (which sets
the distance between the inner posts) and the number of baluster divisions *k* in each pattern. Every limit must
be met, and among those it takes the one with the least

> baluster weight × *n* × (*k* + 1) + inner post weight × *n* × inner posts per pattern
> + change weight × (|*n* − *n* now| + |*k* − *k* now|)

as a small integer programme (`scipy.optimize.milp`). The weights are settings: raise the change weight to keep
the railings closer to what they are, raise the material weights to use fewer balusters and posts. The
distribution type stays as it is: *Divisions* gets the new count, a length type gets the length that gives it.
Heights move to the nearest allowed value, in whole millimetres.

Segments that already meet every limit are not changed, nor are the passing parts of a failing one.

### Check the numbers

- A straight 3 m segment with 20 mm balusters, one pattern and a 100 mm gap limit: the balusters must be at most
  120 mm apart (centre to centre), so the set needs ceil(3000 / 120) = 25 divisions of 120 mm, which leave a
  clear gap of exactly 100 mm. With a baluster at both ends that is 26 balusters, the ceil((3000 − 20) / 120) + 1
  = 26 of the request.
- A 4.2 m segment with a 1.5 m limit between posts needs ceil(4.2 / 1.5) = 3 patterns of 1.4 m.
- `python RailingAutoFix.py --self-test` (no Archicad needed; run it with `uv run` so numpy and scipy are
  installed) checks the first example, and on 300 random small segments compares the solver's answer with the
  best one found by trying every pattern count and every baluster count, and checks that the settings it writes
  give the counts, gaps and spans it predicted.

## Settings

| Setting | Default (UK preset) |
| --- | --- |
| Top rail height at least | 1100 mm |
| ... at least, from the fall height below | 1100 mm |
| Fall height from which the higher minimum applies | 0 (off) |
| Height of fall at these railings | 0 |
| Handrail height from / to | 900 / 1000 mm |
| Clear gap between balusters at most | 100 mm |
| Gap below the bottom rail at most | 100 mm |
| Distance between posts at most | 1500 mm |
| Baluster width when it cannot be read | 20 mm |
| GDL parameters of the baluster width | `A` |
| Weights: baluster / inner post / change | 1 / 3 / 2 |
| Check the handrails, check the gap below the bottom rail | on |

Presets: *UK Approved Document K* (1.1 m guarding), *UK Approved Document K, dwellings* (0.9 m, 1.1 m from
0.6 m of fall), *US IBC* (42 in guards, 34–38 in handrails, 4 in sphere) and *By height of fall* (1.0 m,
1.1 m from 12 m of fall, 120 mm gaps). The distance between posts is not a code limit in any of them: set what
your railing system needs. Lengths are entered in millimetres or inches. The settings are saved in
`Documents/Tapir/RailingAutoFix.json`.

## What it changes

Only when you press **Apply**, and only the railings with orange rows, in one `ModifyRailings` call (one Undo
step):

- the segment's height (top rail), its handrail model's height and its rail model's height;
- the distribution of the segment's pattern and of the pattern's baluster set.

Rail ends, connections, library parts and anything else are never touched. Each railing is read back: when
Archicad does not keep a value, `ModifyRailings` puts that railing back as it was and names the value, and the
list shows it as refused. Nothing is listed as fixed that the read-back does not show.

It writes no files except the export you ask for and its settings file.

## Limits

- Railings only, in Archicad 25 to 30, with Tapir 3.0.1 or later (`ModifyRailings` with segment patterns, and
  `GetRailingSegmentPatterns`).
- Archicad 29 and older make every segment of a railing follow the pattern of its first segment. There, a railing
  of several segments gets the pattern of segment 0 set to the best division by the post distance and by the
  baluster spacing (gap + width), which fits every segment whatever its length.
- The gap between the last baluster and a post comes from the baluster set's offsets, and the gap below the
  bottom rail is measured to the rail's height as Archicad stores it, not to its underside: leave a margin.
- A pattern without inner posts cannot get any here: the script lists it, and you add them in Archicad.
- Panels are not checked for gaps. A segment without balusters or panels is listed as not checked.
- Teamwork: reserve the railings first.

Requested by @parikshit99 in #4202, written with the Tapir issue bot.
