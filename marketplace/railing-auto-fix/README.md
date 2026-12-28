# Railing Auto-Fix

Checks the railings you pick against code limits: the top rail height, the handrail height, the clear gap
between balusters, the gap below the bottom rail and the distance between posts. Then it works out, for each
failing segment, the settings that meet every limit with the least change and the least material, shows them
before and after, and applies them in one Undo step.

**A design aid, not a compliance certificate.** The presets are starting points: check the limits and the
results against the code that applies to your project. Heights are measured from the railing's own base, **not from
the floor** (see [Limits](#limits)).

## How to use it

1. Select railings in Archicad, or pick *Current story* or *Whole project* in the window.
2. Pick a preset, which fills in the limits, and change any of them to match your code.
3. Press **Check**. The list shows every check that fails (red: cannot be solved here; orange: will change),
   the settings that will change with their value now and after, and a line per segment with its length,
   slope, baluster width and where that width came from. Grey rows name what was **not checked**, and why. The status
   line counts a railing as meeting the limits only when every check was made and met. Failing railings are highlighted
   in red and orange, those not checked completely in purple.
4. Press **Apply** to change all the railings with orange rows, or select rows first to change only their
   railings. The railings are read back and checked again: blue rows are fixed, red rows still fail or were
   refused by Archicad, grey rows could not be checked after the change.
5. **Export...** writes the list to an Excel or CSV file. **Select in Archicad** (or a double-click) selects the
   railings of the selected rows.

## What it checks

| Check | Measured as |
| --- | --- |
| Top rail height | the segment's height plus its vertical offset, when the segment shows a top rail |
| Handrail height | the height of the highest handrail placed in the segment plus the vertical offset |
| Gap below the bottom rail | the height of the lowest rail placed in the segment plus the vertical offset (a rail whose height is relative is not checked) |
| Clear gap between balusters | the baluster spacing minus the baluster's width |
| Distance between posts | one pattern's length when the pattern has an inner post, else the whole segment |

The baluster spacing follows Archicad's distribution of the baluster set over its span (the pattern without the
set's begin and end offsets): *Divisions* divides it into that many equal parts, *Best division by length* into
the fewest equal parts no longer than the length, *Pattern length* uses the length itself. Lengths are taken in
plan, so a sloping segment gets the horizontal gap between its vertical balusters.

The baluster's width is the smallest of the GDL parameters in the window's list that a placed baluster of each set has;
else the width set in the window. The list starts as `ac_postWidth, ac_postThickness`, the size of the balusters of
Archicad's library. Which of the two lies along the railing is not known, so the smaller one is used, which can only make
the gap look wider than it is. For balusters of another library, enter the parameter that holds their width. When the
width is not known, the gap passes only if the spacing itself is within the limit; otherwise it is not checked.

The settings only count when the balusters Archicad placed agree with them: as many baluster sets as patterns, and in
each set as many balusters as divisions, give or take one for the ends. After **Apply** the number must also have
followed the change. Otherwise the gap is listed as not checked.

### The rest at the end of a segment

A pattern of a fixed length is cut off at the end of the segment, and a short rest can be left without a baluster. It is
judged by its size: the segment's length less the whole patterns before it.

| Rest without a baluster | Result |
| --- | --- |
| no longer than the gap allowed | meets the limit |
| longer | fails; more balusters per pattern can close it, else change the pattern in Archicad |
| may be either, or the segment slopes | not checked |

A railing drawn beside its reference line gets longer or shorter segments at a corner, and Tapir does not say which. So
the script takes both: a 3 m segment 50 mm beside its line can be 2.95 to 3.05 m long at a square corner, and four
patterns of 1 m placed in it leave a rest of at most 50 mm. The gaps are measured for the longest it can be.
An empty set before the last one, or a railing without any baluster, never passes.

### What is listed as not checked

- a railing or segment that cannot be read, or a hidden segment;
- a segment with no top rail, handrail or rail to measure;
- a top rail height when the railing's base is below its story's level;
- panels, and a pattern without balusters or panels;
- the gap in a pattern with several baluster sets or inner posts, or one that continues over a corner: they cannot be
  measured with what Archicad gives, and their pattern is not changed. The distance between several inner posts passes
  when the whole pattern is no longer than the limit;
- a segment whose patterns of a fixed length do not start with a whole pattern and do not fit exactly, as it is cut off
  elsewhere than at its end;
- a last, cut off pattern with fewer balusters than its length asks for;
- a segment beside its reference line next to an arc, or with another offset than a neighbour in line with it: its length
  cannot be told;
- a baluster set with a top or bottom offset wider than the gap.

A begin or end offset of the baluster set wider than the gap is listed as failing; the script does not change it.

## How it solves

For each failing segment it chooses two whole numbers: the number of patterns *n* along the segment (which sets
the distance between the inner posts) and the number of baluster divisions *k* in each pattern. Every limit must
be met, and among those it takes the one with the least

> baluster weight × *n* × (*k* + 1) + inner post weight × *n* × inner posts per pattern
> + change weight × (|*n* − *n* now| + |*k* − *k* now|)

as a small integer programme (`scipy.optimize.milp`). The weights are settings: raise the change weight to keep
the railings closer to what they are, raise the material weights to use fewer balusters and posts. The
distribution type stays as it is: *Divisions* gets the new count, a length type gets the length that gives it.
Heights move to the nearest allowed value, in whole millimetres. A bottom rail that is too high is lowered only when
the segment has another rail above it: a single rail may be a middle rail, so it is listed as failing and left where it is.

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
  give the counts, gaps and spans it predicted. It also checks what the script says about made-up railings: without
  balusters, not readable, refused halfway, with several inner posts or baluster sets, with a single rail, with a corner.

## Settings

| Setting | Default (first UK preset) |
| --- | --- |
| Top rail height at least | 1100 mm |
| ... at least, from the fall height below | 1100 mm |
| Fall height from which the higher minimum applies | 0 (off) |
| Height of fall at these railings | 0 |
| Handrail height from / to | 900 / 1000 mm |
| Clear gap between balusters at most | 100 mm |
| Gap below the bottom rail at most | 100 mm |
| Distance between posts at most | 1500 mm |
| Baluster width when it cannot be read | 0 (not known) |
| GDL parameters of the baluster width | `ac_postWidth, ac_postThickness` |
| Weights: baluster / inner post / change | 1 / 3 / 2 |
| Check the handrails, check the gap below the bottom rail | on |

| Preset | Limits | Where they come from |
| --- | --- | --- |
| UK Approved Document K: landings, floor edges, balconies, roof edges | 1.1 m top rail, 0.9 to 1.0 m handrail, 100 mm gaps | Approved Document K, 2013 edition (England): Diagram 3.1 with paragraphs 1.38 and 3.2; 1.34; 1.39 and 3.3 |
| UK Approved Document K: stair flights, and floors inside a house | 0.9 m top rail, the rest the same | the same |
| Your own rule by height of fall | 1.0 m, 1.1 m from 12 m of fall, 120 mm gaps | no code: example numbers for a rule of your own |

The document is at
[gov.uk](https://www.gov.uk/government/publications/protection-from-falling-collision-and-impact-approved-document-k).
Diagram 3.1 asks for 0.9 m on stairs, landings, ramps and internal floor edges of a single family dwelling, and on the
flights of other buildings; and for 1.1 m on external balconies and roof edges, and on landings and floor edges of other
buildings. Its 800 mm cases (in front of fixed seating, at opening windows) have no preset. The 600 mm of paragraph 1.41
is the drop from which a stair in a dwelling needs guarding at all, not one that asks for a higher one. The 100 mm sphere
applies to buildings that children under five may use. There is no preset for the US IBC, because its text could not be
opened to check the numbers: enter them under *Custom*.

The distance between posts is not a code limit in any preset: set what your railing system needs. Lengths are entered in
millimetres or inches. The settings are saved in `Documents/Tapir/RailingAutoFix.json`.

## What it changes

Only when you press **Apply**, and only the railings with orange rows, in one `ModifyRailings` call (one Undo
step):

- the segment's height (top rail), the height of its highest handrail and of its lowest rail;
- the distribution of the segment's pattern and of the pattern's baluster set.

Rail ends, connections, library parts and anything else are never touched. Each railing is read back and compared with what
it was. When Archicad refuses one, `ModifyRailings` does not always put all of it back: if a later segment is refused
outright, the earlier ones stay changed. The list then says **NOT put back** and names the segments and settings that did
change, or says that nothing changed. Undo in Archicad, up to and including *Modify Railings*, takes the changes of all
railings back; each railing `ModifyRailings` had to put back adds one more Undo step. Nothing is listed as fixed that the
read-back does not show.

It writes no files except the export you ask for and its settings file.

## Limits

- Railings only, in Archicad 25 and 27 to 30, with Tapir 3.0.1 or later (`ModifyRailings` with segment patterns, and
  `GetRailingSegmentPatterns`). Not in Archicad 26: Archicad refuses every change to a railing's segment there (#4565).
- **Heights start at the railing's own base, not at the floor.** Tapir gives the base's height above its story, but not
  where the finished floor or the pitch line of a stair is. When the base stands on a kerb or is fixed to the edge of a
  slab, measure the height above the floor by hand.
- Openings above the balusters, at the posts, and between the treads and the bottom rail of a stair are not measured, nor
  whether a railing is easy to climb (Approved Document K, 3.3b).
- Archicad 29 and older make every segment of a railing follow the pattern of its first segment, and Archicad 30 does so
  until a segment gets a pattern of its own. There, a railing
  of several segments gets the pattern of segment 0 set to the best division by the post distance and by the
  baluster spacing (gap + width), which fits every segment whatever its length.
- The gap between the last baluster and a post comes from the baluster set's offsets, and the gap below the
  bottom rail is measured to the rail's height as Archicad stores it, not to its underside: leave a margin.
- At a corner the length of a segment is known only within the range its sideways offset gives. A gap or post distance
  close to the limit can then be listed as failing although it is just met.
- A pattern without inner posts cannot get any here: the script lists it, and you add them in Archicad.
- Balusters of one set are taken to be alike: the width is read from one of them.
- Teamwork: reserve the railings first.

Requested by @parikshit99 in #4202, written with the Tapir issue bot.
