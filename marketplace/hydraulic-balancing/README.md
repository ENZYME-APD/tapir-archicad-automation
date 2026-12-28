# Hydraulic Balancing

Works out what to set on an existing hot-water heating system: the flow temperature the whole
system needs and its critical radiator, the flow, temperature drop, valve pressure drop, kv and
presetting of every radiator valve, the setting of riser balancing valves and differential pressure
controllers, and the flow and head of every pump. It starts from the heat load of each room (for
example the one [Room Heat Load](../room-heat-load/) wrote into a zone property) and the radiators
placed in the model.

It follows method B of hydraulic balancing, room by room, in its **simplified variant**: the pipe
lengths are assumed from the positions of the pump and the radiators, as the trade rule allows when
large parts of an old network are hidden in walls. The report says so. It is a planning aid, not a
certified calculation.

## How to use it

1. Run it from the Tapir palette. Nothing is read when the window opens.
2. **Project** tab: choose what to read (the whole model, or only what you select first and take
   with **Use the selection**: one building, one pump's circuit), then press **Read model**.
3. **Project** tab, *Where the model keeps the values*: pick the zone property that holds the heat
   load (Room Heat Load's *Design heat load* property), and if you have them, the properties of the
   radiators with their type, their standard output, their design output (an engineer's value per
   radiator), their design room temperature (where an engineer designed a radiator for another room
   temperature than its zone's, e.g. 15 °C), their valve series and their riser. Each property says whether it is *built-in*
   (Archicad's own) or *project-specific*, so a project's own group cannot be mixed up with a built-in
   group of the same name (*Heizung* in a German Archicad); your choice is kept by the property's GUID.
4. **Project** tab, *Library parts*: check which library parts are radiators and which are pumps.
   They are suggested from their names (Heizkörper, radiator, PHK, pump, ...), but not a boiler
   (*Heizkessel*) or a radiator's valve, thermostat or connection (*Heizkörperventil*); double-click
   *Is a* to change it.
5. **Rooms** tab: each room's heat load and temperature, and where they come from. Double-click to
   enter your own, or to mark a room as heated by an underfloor heating (listed, not calculated) or
   unheated.
6. **Radiators** tab: each radiator with its room, type, size and standard output at 75/65/20 °C.
   In the *Radiator types* table below it, confirm the output of each type once (per metre at a
   height, or per section with the section width); every radiator of the type then gets its output
   from its length and height. Double-click a cell to change it for every selected row: a type, an
   output, a design output, a design room temperature (*Design θi*), a valve series, a riser, the
   room, the pump, or the kind (radiator, underfloor loop, single-pipe system, ignored).
7. **Network and pumps** tab: pick each pump's location (select the pump or the heat generator in
   Archicad and press **Location from the selection**; a pump object, or a pump drawn inline in an MEP
   route as an MEP accessory whose library part name or ID says *pump* or *Pumpe*, is found by
   itself), add pumps for more circuits and assign their radiators, set the balancing of each riser,
   and enter your valve series (kv per setting from the data sheet, or an automatic flow limitation
   with its minimum pressure drop). The location follows its element: when the pump moves in the model,
   the next **Read model** takes its new position; when it is deleted, the next pump found, else an
   assumed place. A position in the saved entries that is linked to no element is never changed.
8. Press **Calculate**. The **Results** tab shows the flow temperature, the critical radiator, every
   valve and every pump and riser; the **Problems** tab lists everything left out or implausible.
   When you change an input afterwards, a red note says so, and **Export** and writing the results wait
   until you press **Calculate** again.
   A heated room without a radiator names the three radiators nearest to it on its storey, with their
   distance and room, so you can tell whether the zone or the radiator is wrong.
   Double-click a row, or select it and press Return, to select its element in Archicad.
9. **Model check** tab, filled on *Read model*: whether the model holds what the full variant needs,
   with one line per element, its findings joined, and the modelling step that fixes it
   (double-click to select it in Archicad), and the verdict, full or simplified, with its reasons. It
   lists radiators, heat generators and storage tanks that are library part objects rather than MEP
   terminals or equipment, the network parts (the elements joined by their connected MEP
   connections, followed at both ends of every segment, fitting and accessory) and how many are in a
   flow and in a return system, the open connections of the MEP piping (one line per network part,
   with their places), network parts that reach no pump or heat generator (MEP equipment, or a pump
   drawn inline as an MEP accessory), pumps and heat generators without data (not the start of a
   circuit), valves without a valve series or without kv data for it (one line for all of them, the
   valves listed underneath), and MEP elements in no heating flow or return MEP system (by the
   system's name: Vorlauf, Rücklauf, flow, return, supply, Heizung, heating). This version calculates
   the simplified variant either way.
10. **Export...** writes the workbook for the confirmation of the hydraulic balancing;
   **Write to model...** writes the results into the properties you pick.

Every table sorts by any column (click its heading) and keeps the column widths you set. The
tooltips of the inputs and column headings say where a value or default comes from.

## The calculation

1. **Heat load per radiator.** A radiator with a design output carries that; the rest of the room's
   heat load is split over its other radiators in proportion to their standard outputs. When every
   radiator of a room has one, the room's heat load only serves as a check: a difference of more than
   10 % is listed. When some radiators of a room have no standard output, the others are
   still calculated with their part of the load (by length); the part of those without one is
   reported as uncovered.
2. **Standard output.** Your entry, else the radiator's property, else from its type: the type's
   output per metre at its height, scaled to the radiator's height with h^0.8, times its length A;
   or the type's output per section times the number of sections (length / section width).
   Panel types 10, 11, 20, 21, 22 and 33 found in the type's name get a typical catalogue value
   (600 mm high) as a suggestion, to be confirmed with the manufacturer's value. Where the only name is
   the library part's, a number at its end counts only after a word like *Typ*, *Type* or *PHK*:
   the parts of older Archicad libraries end with the version of their library, so *Radiator 22* gets
   no suggestion, and you enter its type or output.
3. **Flow temperature.** For each radiator the logarithmic mean temperature difference it needs,
   ΔT_ln = ΔT_ln,N · (Q / Q_N)^(1/n) with ΔT_ln,N = 10 / ln(55/45) = 49.83 K, and the flow
   temperature that gives it at the design temperature drop σ: θF = θi + σ · e / (e − 1),
   e = exp(σ / ΔT_ln). The highest of those is the system's flow temperature, but at most the
   heat generator's highest; its radiator is the critical one, named in the result. A radiator that
   needs more than the heat generator gives is *undersized*, an error: the system then runs at the heat
   generator's highest, so no room stays colder than it has to, and the radiator is calculated fully
   open at the design drop. One that misses at most 2 % of its load, or needs at most 0.5 K more, is
   *just undersized*: a note, not an error. The heat each of them misses is always given in watts: per
   radiator (*Missing W* and the Problems tab), per room (the notes of the Rooms tab, which also count
   radiators without an output and rooms without a radiator) and in the export. The result also says
   which flow temperature would do without the undersized radiators: whether to replace them and run
   the system cooler is your decision. If the data of such a radiator is wrong, correct it or mark it
   ignored, as it raises the flow temperature of the whole system. A radiator with its own design room temperature uses it for θi instead of
   its room's.
4. **Flow per radiator.** At that flow temperature each radiator's own drop σ solves
   σ / ln((θF − θi) / (θF − θi − σ)) = ΔT_ln, and its flow is Q / (1.163 Wh/(l K) · σ).
   A radiator with a drop well below the others' (below 0.6 of the median) is undersized; one whose
   return is close to the room temperature is very oversized. Both are listed.
5. **Pressure losses.** Radiators stacked over each other (within 0.8 m in plan, on different
   storeys) are suggested as one riser. A suggested riser keeps its number and its balancing as long as
   the model holds its radiators, or others at its place, so a new stack takes a new number and changes
   no other. The one-way pipe length to a radiator is the rectilinear
   distance from the pump to the riser's foot plus the riser up to the radiator; flow and return
   together lose 2 · L · R · (1 + fittings share). The path needing the most sets the pump head:
   its pipes, the radiator and the least valve pressure drop (an automatic flow limitation's own
   minimum instead). Every other valve throttles the rest. A riser balancing valve throttles the
   difference between its riser and the most unfavourable one; a differential pressure controller
   holds its set point across the riser (raised when its farthest radiator needs more).
6. **Valve settings.** kv = flow / √(Δp / 1 bar); the presetting is interpolated in the kv per
   setting of the valve series. Without a series the result says "needs valve data". An automatic
   flow limitation is set to the flow itself.
7. **Special cases** are listed, not calculated: underfloor heating loops and rooms heated by them,
   single-pipe systems, radiators you mark as ignored.

## Settings

On the **Project** tab, each with its source in the window and in the report:

| Input | Default | Source of the default |
| --- | --- | --- |
| Temperature drop at the critical radiator | 15 K | trade rule: 10–20 K for standard systems, 8–10 K with a heat pump |
| Room temperature where the model has none | 20 °C | commonly used design room temperature |
| Highest flow temperature the heat generator gives | 75 °C | rough estimate: enter the heat generator's |
| Radiator exponent n where the type has none | 1.3 | panel and sectional radiators (EN 442 test data) |
| Pipe friction per metre | 100 Pa/m | rough estimate |
| Fittings as a share of the pipe friction | 0.3 | rough estimate |
| Pressure drop across a thermostatic valve on the critical path | 5 kPa | trade rule: 5–10 kPa |
| Pressure loss of a radiator and its connection | 0.5 kPa | rough estimate |
| Pressure drop across a riser balancing valve on the critical path | 3 kPa | rough estimate |
| Set point of a riser differential pressure controller | 15 kPa | trade rule: about 15 kPa |
| Pressure drop of the controller itself | 0 kPa | enter it from the data sheet |
| Pressure loss of the heat generator and boiler room | 0 kPa | enter it |
| Minimum flow of the heat generator | empty | from the data sheet; empty: not checked |

For the documentation only (they go into the report): the design external temperature, the output
set on the heat generator, the controller setting (heating curve), the pre-charge, fill and final
pressure of the expansion vessel, the residual head of a pump built into the heat generator, and the
state and date of the heat load and of the radiators.

The language follows Archicad (German in a German, Austrian or Swiss Archicad, English otherwise);
*Language* on the Project tab switches it from the next start.

## What it changes and which files it writes

Nothing in the model, until you press **Write to model...**. It then checks first, without changing
anything, which values would change, shows how many per property, and writes them in one call, which
is one step that Undo takes back:

- your entries per radiator (type, standard output, design output, design room temperature, valve series, riser)
  and per room (heat load,
  temperature) into the properties picked on the Project tab, so they are read back on the next run;
- the results you pick properties for on the Results tab: the radiator's heat load, flow,
  temperature drop, flow and return temperature, valve pressure drop, kv and presetting, and the
  pump's flow and head (on the pump element whose location you picked).

Create these properties in the Property Manager first, available for the radiators' (and pumps')
classifications, with IFC4 names where IFC4 has them. Archicad's built-in *Hydronics* properties
appear in the lists only when Archicad lets them be written.

Files:

- `Documents/Tapir/HydraulicBalancing/<project name> <code>.json`: your entries for the project, which
  also mark new and changed rooms and radiators on the next run. The code stands for the place the project
  is saved in, so two projects of the same name do not share their entries. Entries that a test version
  saved by the project name alone are read once and carry over. A project that is not saved yet has no
  file: its entries are kept only while the window is open;
- `Documents/Tapir/HydraulicBalancing.json`: the language you picked;
- the workbook (Valves, Risers, Pumps, Rooms, Inputs, Problems, Model check, Report) or the CSV file of the
  valves that you export, where you save it.

## Limits

- **Simplified variant only.** The pipes in the model are counted (pipe and fitting objects by their
  names, and MEP piping elements from Archicad 28), but their lengths, diameters and connections are
  not used yet: neither the separate pipe objects of MEP Modeler projects nor the native MEP routes
  of Archicad 27 and later. The full variant, from the network found in the model, is still to come;
  the *Model check* tab already says whether the model would allow it (MEP elements from Archicad 28).
- Radiators are library part objects (MEP Modeler parts or any other). Radiators placed as native MEP
  terminals are counted in the problem list and the model check but not read yet.
- A radiator belongs to the smallest zone with a heat load that holds the middle of its plan box,
  else to the nearest outline of a zone with a heat load within 0.6 m (niches, radiators in front of
  the outline), and only without one to a zone without a load. So overlapping zone sets of other
  categories (areas, fire compartments) do not take the radiators from their rooms. Zones that hold
  other zones (a plot, the gross area of a building) and zone categories you mark are never rooms.
- The properties picked as sources can be single values or single-choice enumerations (read as
  their text, e.g. a radiator type); results are written only into single-value properties.
- The output per metre of a type is scaled to other heights with h^0.8, an approximation; enter the
  manufacturer's value per height, or the radiator's own output, where it matters.
- Pumps and heat generators are found by their library part names; elsewhere pick their location.
  A pump without a location is assumed 1 m below the middle of its radiators, and the report says so.
- The valve's own P-band, the valve authority and the expansion vessel are not calculated; the
  vessel's pressures are your entries for the report.
- Units: metres, W, °C, kPa, l/h and m³/h.
- Teamwork: reading works on any project; writing properties needs the elements reserved.

## Example checked by hand

One pump, two risers, five radiators, each radiator alone in its room:

- Storeys at 0, 3 and 6 m. A pump object at x = 0, y = 0, z = 0 (its location taken with
  *Location from the selection*).
- Riser R1 at x = 4, y = 0: radiators A (storey 0, z = 1 m), B (storey 1, z = 4 m), C (storey 2,
  z = 7 m). Riser R2 at x = 10, y = 0: D (z = 1 m) and E (z = 4 m). The risers are suggested by the
  script, as the radiators stand over each other; no riser balancing.
- Heat loads and standard outputs entered: A 1000 W / 2000 W, B 1000 W / 2000 W, C 1200 W / 1500 W,
  D 800 W / 1600 W, E 750 W / 1500 W. Room temperature 20 °C, n = 1.3, every input at its default.
- One valve series, *presettable*, 1=0.05; 2=0.09; 3=0.14; 4=0.22; 5=0.32; 6=0.45, on all five.

**Flow temperature.** C has the highest load for its size (Q / Q_N = 0.8):
ΔT_ln = 49.833 · 0.8^(1/1.3) = 41.97 K, e = exp(15 / 41.97) = 1.4296,
θF = 20 + 15 · 1.4296 / 0.4296 = **69.9 °C**; C is the critical radiator. A, B, D and E
(Q / Q_N = 0.5) need ΔT_ln = 49.833 · 0.5^(1/1.3) = 29.24 K, which at 15 K would be a flow
temperature of 57.4 °C.

**Drops and flows** at 69.9 °C (θF − θi = 49.92 K): for A, B, D and E,
σ / ln(49.92 / (49.92 − σ)) = 29.24 K gives σ = **34.7 K** (return 35.3 °C).

| Radiator | Load W | σ K | Flow l/h | One-way path m | Path kPa | Valve kPa | kv m³/h | Presetting |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A | 1000 | 34.7 | 1000 / (1.163 · 34.67) = **24.8** | 4 + 1 = 5 | 1.80 | **7.34** | 0.092 | **2.0** |
| B | 1000 | 34.7 | **24.8** | 4 + 4 = 8 | 2.58 | **6.56** | 0.097 | **2.1** |
| C | 1200 | 15.0 | 1200 / (1.163 · 15) = **68.8** | 4 + 7 = 11 | 3.36 | **5.78** | 0.286 | **4.7** |
| D | 800 | 34.7 | **19.8** | 10 + 1 = 11 | 3.36 | **5.78** | 0.083 | **1.8** |
| E | 750 | 34.7 | **18.6** | 10 + 4 = 14 | 4.14 | **5.00** | 0.083 | **1.8** |

**Pressures.** With 100 Pa/m and 0.3 for the fittings, flow and return lose 2 · 0.13 = 0.26 kPa per
metre of one-way path. Path kPa = 0.26 · L + 0.5 (radiator). Riser R1 needs at its foot the most of
its radiators: C, 0.26 · 7 + 0.5 + 5 = 7.32 kPa, so from the pump 0.26 · 4 + 7.32 = 8.36 kPa. Riser R2
needs E: 0.26 · 4 + 0.5 + 5 = 6.54 kPa, from the pump 0.26 · 10 + 6.54 = **9.14 kPa**, the pump head
(**0.93 m**). Every valve throttles what is left of it: A 9.14 − 1.80 = 7.34 kPa, ..., E exactly the
5 kPa of the critical path. kv = flow / √(Δp / 100 kPa), e.g. A 0.0248 / √0.0734 = 0.092, between
setting 2 (0.09) and 3 (0.14): **2.0**.

**Pump:** 24.8 + 24.8 + 68.8 + 19.8 + 18.6 = **156.8 l/h = 0.16 m³/h**, head **9.14 kPa**.

C is also listed as undersized: its 15 K drop is below 0.6 of the median drop (34.7 K), so it is the
radiator to replace first, for example before a heat pump is installed.

`python HydraulicBalancing.py --self-test` (no Archicad needed; with the `utilities` and `aclib` folders
of `builtin-scripts` next to the script or on `PYTHONPATH`) reads this example from a made-up model and
compares the script's results with these numbers. It also checks undersized radiators, kept risers, moved
pumps, changed inputs, the files of the entries and the names of library parts.

## Compared with a real building

@weltmaister ran a test version (commit 6e7d8bf of #4337) on a real building with an engineer's calculation
to compare with, with the engineer's standard output, design output and design room temperature per radiator:

| 201 radiators compared | Script | Engineer |
| --- | --- | --- |
| Load | 438.3 kW | 438.3 kW |
| Flow temperature | 86.1 °C | 84.6 °C |
| Temperature drop, least / median / largest | 15.0 / 16.9 / 17.2 K | 7.8 / 13.5 / 14.8 K |
| Flow, script / engineer, 10 % / median / 90 % of the radiators | 0.88 / 0.89 / 0.89 | |

The flows are about 11 % lower throughout: the script was given a 15 K drop at the critical radiator, and
the engineer's drops are smaller. No radiator was undersized there. In his earlier runs some were, and the
script gave 74.8 °C (heat generator up to 75 °C) and 89.5 °C (up to 90 °C); it now runs such a system at
the 75 or 90 °C.

**Not compared yet:** the pressure losses, valve presettings and pump head with an engineer's. In Archicad 30
this version gives the values of the example above.

**Open:** the pump head was 25.6 kPa in the Archicad 26 model and 30.6 kPa in the Archicad 30 model of the
same building, and 88 instead of 2 valves were above 20 kPa. The pipes drawn in the Archicad 30 model are
not the cause, as this version uses none of them for lengths. The head follows only from the positions and
the pressure inputs: with the default inputs 5 kPa are 19 m more one-way path to the farthest radiator.
Neither model had a pump, so its place was assumed in the middle of the calculated radiators, and it
moves when other radiators are calculated. Which of the two it was, the published figures do not tell;
the *Path m* column and the pump's location in both exports would.

## Sources

- VdZ / ZVSHK: *Optimierung von Heizungsanlagen im Bestand* (2022), method B of the hydraulic
  balancing, and the published single values offered as suggestions above (no text or figures of it
  are in this script). Gebäudeenergiegesetz / GModG § 60c: when it is required.
- EN 442: the standard output of radiators at 75/65/20 °C and the radiator exponent; the
  logarithmic mean temperature difference is physics.
- The typical panel radiator outputs are rough catalogue values: enter the manufacturer's.

Requested by @weltmaister in #4336, written with the Tapir issue bot.
