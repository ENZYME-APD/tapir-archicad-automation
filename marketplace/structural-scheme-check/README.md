# Structural Scheme Check

> **A scheme-stage estimate, not structural design.** It helps an architect see early whether the columns are
> roughly the right size and whether the cores make the building twist in an earthquake. An engineer designs the
> structure; check every number before you rely on it.

It does two things, each switched on or off in its window:

1. **Column loads (load takedown).** It divides each slab between the columns and load-bearing walls that carry it,
   gives each column the loads of its tributary area on every floor, adds them story by story down to the
   foundation, and suggests a square concrete section and a footing.
2. **Centres of mass and rigidity per story.** It finds each story's centre of mass and centre of rigidity, their
   eccentricity, the torsional radii, and checks the Eurocode 8 regularity in plan.

It lists everything in a table you can export to Excel or CSV, and draws the tributary areas and both centres on a
layer of its own.

## How to use it

1. Model the structure: columns, slabs and walls, with their building materials. Give the load-bearing walls the
   Structural Function *Load-Bearing* (or use a property of your own, below). Give the rooms zones, with zone
   categories or names that the live load table knows.
2. Run the script. Choose what to check and the units, and set the loads and tables (below).
3. Press *Calculate*. The *Column loads* tab lists each column with its story, tributary area, loads and suggested
   size; the *Centres of mass and rigidity* tab lists each story. Columns and stories above the limits are red.
4. *Draw* asks first, saying what it deletes, then draws on the layer: each column's tributary area as a coloured
   fill with its area and load, the areas the walls carry in grey, a text at each column with its load at its foot,
   its suggested size and footing, and on each story a cross at the centre of mass (CM), a square at the centre of
   rigidity (CR), a line between them and their numbers.
5. *Export...* saves both tables as an Excel workbook (`.xlsx`, one sheet each) or as CSV files (the second table
   gets a file of its own next to the first).

## How it works

### 1. Column loads

- **Which elements carry a slab**: the columns and load-bearing walls that come from below the slab and reach it
  (their top no more than 0.5 m below the slab's underside), whose position in plan is on the slab (within the plan
  tolerance). A column that runs through several stories carries every slab it passes. A slab of the lowest story
  that nothing carries rests on the ground; one higher up is listed as unsupported, and its load is not counted.
- **Tributary areas**: a **Voronoi diagram** of the supports (`scipy.spatial.Voronoi`): each point of the slab
  belongs to the nearest support. A load-bearing wall counts as a line support, sampled along its length, a curved
  one along its arc (every 0.5 m by default). Each cell is clipped to the slab's outline and holes (`shapely`).
- **Loads per m²**: the slab's self-weight, its thickness × its building material's density × g (a composite's
  skins weighted by their thickness; the default density when a material has none), plus the superimposed dead
  load (finishes, partitions): together **G**. The **live load Q** is that of the zones of the slab's story, from the
  table by zone category or name; where no zone is, the default.
- **Design load**: NEd = γG G + γQ Q (default Eurocode, 1.35 G + 1.5 Q). With *Live load reduction by area* the live
  load of each column's tributary area on each floor is multiplied by αA = 5/7 ψ0 + A0 / A ≤ 1.0 (EN 1991-1-1
  6.3.1.2(10), ψ0 = 0.7, A0 = 10 m²). The column's own weight is added to G on its story.
- **Takedown**: a column continues in the column below whose top is at its foot (within 0.5 m in height and the
  plan tolerance in plan), which gets its loads. A column without one at the lowest level stands on the
  foundation; one higher up stands on a load-bearing wall when one is below it, else the table says *nothing
  found (transfer?)*.
- **Suggested section**: the side of a square concrete column with NEd ≤ utilisation × fcd × side², with
  fcd = 0.85 fck / 1.5, rounded up to 50 mm (2 in), at least 250 mm (10 in). The default utilisation 0.6 leaves room
  for bending and buckling, which it does not check. *Utilisation now* is NEd / (fcd × the column's section now).
- **Footing**: for a column on the foundation, the side of a square footing with (G + Q) / side² ≤ the allowable
  soil pressure, on characteristic loads, rounded up to 0.1 m (3 in), without the footing's own weight.

### 2. Centres of mass and rigidity

- **Centre of mass** of a story: the self-weight of its slabs (each by its outline and holes), walls (by their
  floor plan outline × height) and columns (section × height), with their building materials' densities, plus the
  superimposed dead load and **ψ2 × the live load** (default 0.3) on its slabs. The elements of a story are those
  whose home story it is.
- **Centre of rigidity** from the lateral stiffness of the story's load-bearing walls and, when ticked, its columns:
  - a wall is a cantilever with bending and shear deformation, k = 1 / (h³ / (3 E I) + 1.2 h / (G A)), with
    I = t L³ / 12 and A = t L for a push along it (and L and t swapped across it), G = E / 2.4; a curved wall bends as
    one section, with I and A of its plan, along the line between its ends and across it;
  - a column is fixed at both ends, k = 12 E I / h³ in each direction of its section;
  - E is from the table by the name of the building material (a composite's thickest core skin): the first line
    one of whose names is in the material's name; `*` for the rest. Each element counts with its stiffness in x and
    in y at the centre of its outline.
- **Eccentricity** e0x, e0y: the distances between the two centres in x and in y.
- **Torsional radii**: rx = √(KT / Σky), ry = √(KT / Σkx), KT = Σ (kx (y − yCR)² + ky (x − xCR)²).
- **Radius of gyration** of the floor mass, ls = √(Ip / m) about the centre of mass.
- **EC8 regularity in plan** (EN 1998-1 4.2.3.2(6)): in x, e0x ≤ 0.30 rx and rx ≥ ls; in y, e0y ≤ 0.30 ry and
  ry ≥ ls. A story that fails either is red.
- **Accidental eccentricity** (EN 1998-1 4.3.2): ±5 % of the story's extent across the direction of the earthquake,
  listed beside them.

## Checking the numbers

Cases anyone can work out by hand, to try first:

- **A regular 3 × 3 grid of columns at 6 m** under a 12 × 12 m slab whose edges run along the outer columns: the
  inner column carries 6 × 6 = **36 m²**, each edge column 6 × 3 = **18 m²** and each corner column 3 × 3 = **9 m²**
  (36 + 4 × 18 + 4 × 9 = 144 m², the whole slab). With a 200 mm slab of density 2500 kg/m³, no superimposed dead load
  and 2.0 kN/m² live load, the inner column gets G = 36 × 0.2 × 2500 × 9.81 / 1000 = 176.5 kN plus its own weight,
  Q = 72 kN and NEd ≈ 1.35 × 176.5 + 1.5 × 72 = 346 kN.
- **A column between two parallel load-bearing walls** 6 m apart, in the middle of a 6 × 6 m slab spanning between
  them: the line between a point support and a line support is a parabola, so the column carries the points nearer
  to it than to either wall, ∫ (3 − u² / 3) du from −3 to 3 = **12 m²**, and each wall 12 m² (about, as the walls
  are sampled every 0.5 m).
- **A symmetric plan with a central core**: the centres of mass and rigidity are both at the centre and the
  eccentricity is zero.
- **Moving the core sideways** moves the centre of rigidity towards it, and the eccentricity grows; with a slab of
  20 × 20 m and a 4 × 4 m core moved 4 m, the centre of rigidity moves the full 4 m with it (the core is all the
  stiffness), while the centre of mass moves only a little.
- **A bare square floor of side a** has ls = a / √6 (8.16 m for 20 m).

## Settings

- *What to check*: *1. Column loads* and *2. Centres of mass and rigidity*, both on.
- *Units*: metric (kN, m, MPa) or imperial (kip, ft, ksi; area loads and soil pressure in psf, density in lb/ft³).
  Changing it converts the numbers and the tables.
- *Load-bearing walls*: *Structural Function is Load-Bearing* (default), *All walls*, *No walls*, or a custom
  property of your own that is true (or "yes") for them.
- *Columns add to the stiffness*: on.
- *Live load reduction by area*: off.
- *Layer*: `Structural scheme check`. A layer that does not exist is created.
- *Superimposed dead load*: 1.5 kN/m². *Live load where no zone matches*: 2.0 kN/m².
- *γG* 1.35, *γQ* 1.5, *ψ2* 0.3.
- *Density when a material has none*: 2500 kg/m³.
- *Concrete strength fck*: 30 MPa. *Utilisation for the suggested section*: 0.6.
- *Allowable soil pressure*: 200 kN/m².
- *Mark columns above this load (NEd)*: empty (off). *Mark columns above this utilisation*: 1.0.
- *Plan tolerance*: 0.3 m. *Wall sampling along its length*: 0.5 m.
- *Live load per zone category or name* (kN/m², first match wins, matched in the zone category's name first, then
  in the zone's name, ignoring case): residential 2.0, office 3.0, corridor 3.0, assembly 5.0, retail 4.0,
  storage 7.5, parking 2.5. Edit the lines as `name, other name = load`.
- *E per building material name* (MPa): concrete 30000, steel 210000, masonry 5000, timber 11000, `*` (the rest)
  30000.

The settings are remembered between runs.

## What it changes

*Calculate* and *Export...* change nothing in the model; they only read it.

*Draw* first deletes every fill, text and polyline on the chosen layer, on every story, then draws the fills,
polylines and texts on that layer. So running it again replaces what it drew before: keep that layer for this
script alone. It asks before it changes anything, and changes nothing else in the model.

It writes its settings to `Documents/Tapir/StructuralSchemeCheck.json`, and *Export...* writes the file you choose
(default name `Structural scheme check <date> <time>.xlsx`), with each column's GUID.

## Limits

- It is a scheme-stage estimate: it checks no bending, buckling, punching, beams, transfer structures, wind or
  foundations beyond a footing area, and it applies no reduction for the number of stories (αn). The reduction by
  area is the plain formula for every live load: EN 1991-1-1 keeps αA at 0.6 or more for assembly and shops
  (categories C and D, which matters above 100 m² per column) and does not give it for storage, so leave it off there.
- Beams are not read: a slab goes straight to the columns and walls under it. The loads the walls carry are drawn
  in grey but not listed.
- The supports of a slab are found by height (0.5 m) and in plan (the plan tolerance); a column that stops well
  short of the slab, under a deep beam, is not counted.
- A slanted column is taken at its base point. A wall drawn as a polygon is taken as the smallest rectangle round it
  for its stiffness and as that rectangle's middle line where it carries a slab.
- The centre of rigidity is the simplified one of the lateral stiffnesses in x and in y of each element on its own;
  coupled walls, openings in walls and the floor's flexibility are not modelled. A column's width is taken along its
  axis rotation.
- The floor plan should be the current window for *Draw*.
- Works in Archicad 25 to 30 with Tapir 1.8.1 or later. It installs `numpy`, `scipy` and `shapely` from PyPI the
  first time it runs.
- It needs the `utilities/` and `aclib/` folders of [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @parikshit99 in #4196, written with the Tapir issue bot.
