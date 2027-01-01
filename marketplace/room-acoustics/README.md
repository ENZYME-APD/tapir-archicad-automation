# Room Acoustics (RT60, C50, D50)

Works out the acoustics of the rooms (zones) you select, or of every zone on a story: the
reverberation time RT60 per octave band by the **Sabine** and the **Eyring** formulas, and, for convex
rooms that are not too large, a **simulation** of the room with
[pyroomacoustics](https://github.com/LCAV/pyroomacoustics), which also gives the speech measures **C50**
(clarity) and **D50** (definition). Each room is compared with its target. The rooms outside it are
highlighted in Archicad, and the window says how much ceiling tile would bring each too reverberant room
onto its target.

**A design-stage estimate, not an acoustician's report.** It finds the room surfaces with the
simplifications listed under *Limits*. The absorption coefficients are table values, not those of the
products you will build. Have an acoustician check the rooms that matter.

## How to use it

1. Give every room a zone, and update the zones so that they reach the faces of the walls, the floor
   and the ceiling around them.
2. Select the zones in Archicad, or pick *Every zone on the story* and the story.
3. Run the script and press **Calculate**. The first run installs `numpy`, `scipy` and `pyroomacoustics`.
4. The **Rooms** tab lists each room with its volume, floor area, its reverberation time by Sabine, by
   Eyring and by the simulation, C50 and D50 (each the mean of 500 and 1000 Hz), its target, its status
   and the notes. Pick a room to see its six bands and its surfaces below (each surface with its element,
   its material, the table row it got and its area). Double-click a room to select its zone in Archicad.
5. The **Materials** tab shows the material table, and under it the materials no row matches, with
   their area and rooms. Double-click one of them to add a row for it. Edit the table and press
   **Calculate** again.
6. **Export...** saves an Excel workbook (sheets *Rooms*, *Bands*, *Surfaces*, *Materials*, *Not in the
   table* and *About*) or a CSV file (one row per room and band).
7. **Write property...** (optional) writes the reverberation time the rooms are judged by (the mean of
   500 and 1000 Hz, in seconds) into a zone property you pick on the **Settings** tab, in one Undo step.
   Create the property first in the Property Manager, as a number or text property available for zones.
8. **Clear highlight**, or closing the window, ends the highlight.

## How the surfaces are found

- **Volume and total surface:** from the zone's own 3D body (Get3DGeometryOfElements). When the zone has
  no 3D body (zones are often filtered out of the 3D window), from its net floor area × its height.
- **Surfaces:** the zone's boundaries as Archicad works them out (GetZoneBoundaries, the same as for
  Energy Evaluation): every part of the zone's 3D body that touches a wall, slab, roof or curtain wall,
  with its area. Archicad leaves columns out of them, so the script finds the zone's faces that lie
  against the faces of a column itself. A face leaning less than about 70° from horizontal is a floor in
  the lower half of the room and a ceiling in the upper half; the others are walls.
- **What faces the room:** the surface attribute of the face of the touching element's 3D model that lies
  in the same plane as the boundary. So an overridden surface, and the outer skin of a composite on the
  room side, count as they show in 3D. A face whose surface is not a project attribute (some objects)
  gets the element's type as its name (e.g. `Object`).
- **Curtain walls:** their whole area, shared out over the surfaces of their panels and frames in the
  proportion of their faces along the wall (Archicad leaves the glazed panels out of the boundary).
- **Doors and windows** in straight walls: the part of their width × height that lies in front of the
  room's wall boundary. Their name for the table is `Door: <library part>` or `Window: <library part>`.
  When Archicad already left the opening out of the wall boundary, it is not taken off twice.
- **Open boundary:** what is left of the zone's total surface with no element at all (an open side to
  another room, also where the two zones touch, a virtual boundary, a missing ceiling) is one surface, `Open boundary (no element)`, when
  it is more than 1 % of the surface and more than 0.1 m². The default table gives it an absorption of 1:
  sound that leaves through an open side does not come back. Change that row for rooms open to a
  reverberant hall.

## The material table

Each surface takes the coefficients (125, 250, 500, 1000, 2000 and 4000 Hz) of the **first** row of the
table with a word that is part of its material's name (not case-sensitive; a row's words are separated
by `;`). So put rows for single materials first and broad rows (`paint`, `concrete`) after them.

The default rows take their coefficients from the material database that comes with pyroomacoustics
(published values, mostly from M. Vorländer, *Auralization*, Springer 2008), each row naming its
material in *Source*:

| Row | Matches names containing | pyroomacoustics material (the first the installed version has) |
| --- | --- | --- |
| Acoustic ceiling tile | acoustic; ceiling tile; ceiling - tile; mineral fibre; mineral fiber; fibreglass; fiberglass; absorber | ceiling_fissured_tile, ceiling_perforated_gypsum_board, ceiling_fibre_absorber |
| Carpet | carpet | carpet_tufted_9.5mm, carpet_cotton, carpet_thin |
| Curtain | curtain; drape; textile; fabric; velour | curtains_cotton_0.5, curtains_densely_woven, studio_curtains |
| Glass | window; glass; glazing | glass_window, glass_3mm |
| Wooden door | door | wooden_door |
| Plasterboard | plasterboard; gypsum board; gypsum; drywall | plasterboard |
| Wood | wood; timber; parquet; floorboard; oak; pine; beech; plywood | wooden_lining, wood_16mm, wood_1.6cm |
| Linoleum | lino; vinyl; pvc; rubber | linoleum_on_concrete |
| Ceramic tiles | tile; ceramic; marble; stone; granite; terrazzo | ceramic_tiles, marble_floor |
| Brickwork | brick; masonry; block | brickwork, brick_wall_rough |
| Concrete | concrete | rough_concrete, unpainted_concrete, concrete_floor |
| Plaster | plaster; paint; render; stucco | rough_lime_wash, hard_surface |
| Hard surface | metal; steel; aluminium; aluminum; corrugated | hard_surface |
| Open boundary | open boundary | 1 in every band (not from the database) |

A row whose materials the installed pyroomacoustics does not have is left out, and the Materials tab
names it. The words fit the surface names of the international Archicad template (`Paint - ...`,
`Concrete - ...`, `Glass - ...`); with another language or template, add rows for your names. A table
saved by version 1.0.0 keeps its old words (`Ceiling - Tile 60x60` then counts as ceramic tiles): press
*Reset to defaults*, or add `ceiling - tile` to the ceiling tile row.

- **Unmapped materials are listed, not guessed.** A surface no row matches absorbs nothing in the
  calculation, and the room's notes say how many m² that is: its reverberation time is then too long.
- **Save next to the project** writes the table as `<project name> - Room Acoustics materials.json` in
  the project's folder; the script loads it from there the next time this project is open. An untitled
  or Teamwork project asks where to save it. **Open...** loads a table from a file, **Reset to defaults**
  goes back to the database values. The table you last used is also kept in the settings.

## The calculation

Per room and octave band, with V the volume, S the total surface, A = Σ Sᵢ αᵢ the absorption area of
the surfaces, A_o the people and furniture, and m the air absorption:

- **Sabine:** T = 0.161 V / (A + A_o + 4 m V)
- **Eyring:** T = 0.161 V / (−S ln(1 − A / S) + A_o + 4 m V), shorter than Sabine and closer to the truth
  in rooms with a lot of absorption.
- **Air absorption** (on by default): m from ISO 9613-1 at 20 °C and 50 % relative humidity (0.45,
  1.32, 2.73, 4.66, 9.86 and 29.4 dB/km from 125 to 4000 Hz). It matters at 2000 and 4000 Hz in large rooms.
- **People and furniture** (off by default): A_o = floor area × the m² per m² of floor you give per band.
  The defaults (0.05, 0.10, 0.20, 0.30, 0.35, 0.35) are a rough guess for people seated about one per
  2 m² on light chairs; replace them with the values of your standard.
- **Simulation** (pyroomacoustics): the zone's plan outline extruded to its height (volume / floor area),
  each wall edge with the area-weighted absorption of the wall, door and window surfaces found along it
  (an edge with none takes the open boundary's coefficients when the room has an open side, else the
  mean of its walls), the floor and the ceiling with theirs (a missing one also takes the open
  boundary's), a scattering of 0.1, air absorption when it is on (pyroomacoustics' own values). Image sources up to order 3 and ray tracing give the impulse response at 16 kHz between a source
  at the room's centre and a listener 2/3 of the way from the centre to the corner farthest from it. From
  each octave band of it (a 4th-order Butterworth filter): the reverberation time from the Schroeder decay
  between −5 and −25 dB (T20; −5 to −20 dB, T15, when the decay is shorter), and, counted from the direct
  sound, C50 = 10 log₁₀(energy of the first 50 ms / the rest) in dB and D50 = the first 50 ms / all of it.
  Rooms that are not convex, have holes or curved edges, are larger than the *largest room to simulate*,
  or are lower than the source or the listener get the formulas only, and the notes say why.

## Targets

The **Settings** tab holds one line per kind of room; the first line whose text is part of the zone's
number, name or zone category counts:

```
Classroom = 0.6 ± 0.1
Office = 0.6 - 0.8
Meeting = 0.6 ± 0.1
```

A room is judged by the mean of its 500 and 1000 Hz values of the method you pick (*Sabine* by default,
as DIN 18041 calculates; *Eyring*; or *Simulation*, where a room without one is judged by Eyring and the
status says so). Above the target it is **too reverberant** (red), below it **too dead** (blue), inside it
**on target** (green); a room no line matches is grey. These defaults are examples; take your targets from
your standard (DIN 18041, BB93, your country's school and workplace rules), which also set them by volume
and use.

For a too reverberant room, **Tile m²** is the area of the ceiling tile row you pick that, replacing that
much of the room's ceiling, brings Sabine's reverberation time at 500 and 1000 Hz to the middle of the
target (the larger of the two). `(> ceiling)` means more than the ceiling's area: the walls need
absorption too. `n/a` means the tile absorbs no more than the ceiling already does.

## Settings

| Setting | Default |
| --- | --- |
| Rooms | the selected zones |
| Targets | the three lines above |
| Judge the rooms by | Sabine |
| Air absorption | on |
| People and furniture | off; 0.05, 0.10, 0.20, 0.30, 0.35, 0.35 m² per m² of floor |
| Simulate the convex rooms | on |
| Source height | 1.5 m above the floor, at the room's centre |
| Listener height | 1.2 m above the floor |
| Listener, share of the way to the far side | 0.67 |
| Largest room to simulate | 2000 m³ |
| Ceiling tile | the *Acoustic ceiling tile* row |
| Zone property | none |

The settings are remembered between runs.

## What it changes

Nothing in the model, except:

- the zones are **highlighted** after *Calculate* (until *Clear highlight* or the window closes);
- **Write property...**, which asks first, writes one value into the property you pick of each room's
  zone, in one Undo step.

It writes these files:

- `Documents/Tapir/RoomAcoustics.json`: the settings and the material table you last used;
- `<project name> - Room Acoustics materials.json` in the project's folder, when you press *Save next to
  the project*;
- the workbook or CSV file you export, where you save it.

## Checking the numbers by hand

A room of 10 × 8 × 3 m: V = 240 m³, floor and ceiling 80 m² each, walls 2 × 30 + 2 × 24 = 108 m², so
S = 268 m². With the floor absorbing 0.10, the ceiling 0.60 and the walls 0.05 in every band:

- A = 80 × 0.10 + 80 × 0.60 + 108 × 0.05 = 8 + 48 + 5.4 = 61.4 m²;
- **Sabine:** T = 0.161 × 240 / 61.4 = 38.64 / 61.4 = **0.629 s**;
- **Eyring:** A / S = 0.2291, −S ln(1 − 0.2291) = 268 × 0.2602 = 69.73 m², T = 38.64 / 69.73 = **0.554 s**,
  12 % shorter than Sabine, as Eyring is for a room with this much absorption.

To try it: draw the room's four walls 3 m high on the inside of a 10 × 8 m rectangle well away from the
origin, a floor slab with its top at the walls' bottom and a ceiling slab with its bottom at 3 m, and a
zone of 10 × 8 m and 3 m height. Make three surfaces *Test floor*, *Test ceiling* and *Test wall*, and
override the slabs' top and bottom and both faces of the walls with them. In the Materials tab add three
rows: `Test floor` 0.10, `Test ceiling` 0.60 and `Test wall` 0.05 in every band.
Untick *Air absorption*, select the zone and press *Calculate*. The script's Sabine value must be 0.63 s
and its Eyring value 0.55 s in every band. The air absorption, ticked again, takes them down at 2000 and
4000 Hz only by more than a hundredth or two (at 4000 Hz, 4 m V = 6.5 m², so Sabine gives 0.57 s).

The **simulation** (measured with pyroomacoustics 0.11.1, 20 runs, no air absorption): in a cube of 6 m
with the same absorption everywhere, where Eyring's formula holds, it gives 1.55 s for a coefficient of
0.1 (Eyring 1.53 s), 0.74 s for 0.2 (0.72 s) and 0.33 s for 0.4 (0.32 s). In the 10 × 8 × 3 m room above
it gives 1.44 s, more than twice Sabine and Eyring, because sound bouncing between the hard walls hardly
meets the absorbing ceiling and decays slowly. Its rays start at random, so pressing *Calculate* again
gives slightly other values: in this room 1.15 to 1.65 s, C50 1.8 ± 0.5 dB and D50 60 ± 3 %.

## Limits

- Archicad 28, 29 and 30, with Tapir 1.8.0 or later: the zone boundaries (GetZoneBoundaries) need
  Archicad 28.
- The rooms' surfaces are only as good as the zones: a zone that does not reach the walls has an
  *open boundary* where it does not touch them. Update the zones first.
- Doors and windows in curved or polygonal walls, skylights and roof windows are not found as openings:
  their area stays part of the wall or roof around them.
- The simulation takes the room's plan outline straight up to one height: sloped ceilings and rooms over
  two storeys are simulated as flat. Only convex rooms are simulated; for an L-shaped room the formulas
  hold, but its two parts do not decay alike.
- Furniture, people and objects in the room are not obstacles in the simulation; the people and furniture
  option only adds their absorption.
- Areas and volumes are shown in m² and m³, also in a project in feet and inches.
- Teamwork: the script only reads, except *Write property...*, which needs the zones reserved.
- The first run installs `numpy`, `scipy` and `pyroomacoustics` (MIT licence) from PyPI. pyroomacoustics
  publishes ready-built packages (wheels) for Windows (64-bit), macOS and Linux; the script asks for
  Python 3.11 to 3.13, for which they are built. Should pyroomacoustics fail to load, the window says so
  and the rooms get the formulas only, with an empty material table to fill in.
- It needs the `utilities/` and `aclib/` folders of [`builtin-scripts/`](../../builtin-scripts/) next to
  it (see [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @parikshit99 in #4195, written with the Tapir issue bot. The simulation and the default
absorption coefficients are [pyroomacoustics](https://github.com/LCAV/pyroomacoustics) by R. Scheibler,
E. Bezzam and I. Dokmanić (MIT licence).
