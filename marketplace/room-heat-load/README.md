# Room Heat Load (EN 12831-1)

Works out the design heat load of every heated room, following the method of EN 12831-1, from the
zones of the model and the walls, windows, doors, curtain walls, slabs and roofs around them. It takes
everything it can from the model and asks only for what the model cannot tell. For every input it
shows where it came from. The first national data set is Germany's, DIN/TS 12831-1:2020-04.

**A planning aid, not a certified heat load calculation.** The script finds the rooms' boundaries
from the geometry with the simplifications listed under *Limits*. Some values are derived from
building physics or suggested where the norm has its own (see *Where the values come from*). A heat
load that looks plausible but is wrong sizes the heating wrongly, so check every input. Compare the
result with a heat load program before you size a heating system with it.

The window, the report and the exported tables follow the language of the running Archicad: German
in a German, Austrian or Swiss Archicad, English otherwise. You can also pick the language. The
German texts use German Archicad's own terms (Raum, Raumkategorie, Fassade, Baustoff, mehrschichtiges
Bauteil, Netz for the terrain), and the model problems name the element types as the running
Archicad names them (Archicad 27 and later). Names that come from the project (zone categories,
building materials, composites, properties, storeys) are shown as they are in the project, in the
language it was made in, also when it is opened in an Archicad of another language.

## How to use it

1. Every room needs a zone, and so does every unheated space (a garage, an unheated staircase, an
   attic) whose temperature matters. Update the zones so that they reach the inner faces of their
   walls. **How to model for this calculation...** on the Project tab lists what the result depends
   on in the model and opens Graphisoft Germany's *BIM Modellierungsrichtlinien für Archicad* (a
   German PDF per Archicad version; no English edition is known) in your browser.
2. Open the view with the layer combination and renovation filter of the heat load (the existing
   or the new building, without the site plan's layers if you like). The script reads only the
   elements this view shows; untick *Read only the elements the current view shows* on the Project
   tab to read everything.
3. Run the script. It reads nothing of the model until you press **Read model**, so you can set the
   view and the inputs first (reading takes minutes on a large project). Every input, and every
   column heading of every table, explains itself when the pointer rests on it, with where its
   default comes from. Every table sorts by a column when you click its heading, and its columns
   keep the width you drag them to, while the last column takes up the rest of the window's width;
   the texts wrap at the window's width too. The window has five tabs:
   - **Project**: the national data set, the measurement basis, the ventilation, where the ground
     level comes from, the inputs the model cannot tell, what the zones of each **zone category**
     are and their internal temperature, and per storey what lies outside its rooms. Enter the
     **design external temperature θe** and the **annual mean external temperature θm,e** of the
     site. These two have no default. The project location of Archicad's Location settings is shown
     to look them up; they are not filled in from it, as no source is known that a script may query
     (see *Limits*).
   - **Rooms**: every zone with its zone category and its type (heated, unheated, outside such as
     a balcony, or *not a room*, which is ignored: a plot, a building's gross area), its
     internal temperature θint (a list from 10 to 30 °C in 0.5 K steps, for heated rooms only),
     minimum air change n_min (for an unheated room: its air change with outside, n_u) and
     heating-up allowance f_RH. Double-click a value to change it.
     Double-click the zone category to give a room another one for the calculation when the model's
     is wrong (the model is not changed): the room then gets that category's type and temperature as
     its suggestion. Double-click any other column to select the zone in Archicad. A type and a
     temperature stored in the zone (see step 7) count as the room's own, on every computer.
   - **Constructions**: every construction with what is behind it (outside air, the ground, or
     another room), its thermal resistance R and U-value from the model, and **Your U**, where you
     enter a U-value the model does not have or that you want to replace. Open a construction (▸)
     to see its layers with their thickness, thermal conductivity λ and R. Double-click a layer's λ
     to enter the value of its building material, or, where it has none, to pick the λ of a building
     material of the project with a similar name; it applies to every layer of that building
     material, and the U-values follow. Double-click any other column to select the elements of the
     construction in Archicad. Windows and doors are listed per library part, curtain walls
     together, unless they have their own U-value in a property (see *U-values of windows, doors and
     curtain walls* below).
   - **Results**: per room the transmission loss split by building element, the ventilation loss,
     the heating-up allowance, the design heat load Φ_HL in W and in W/m², and sums per storey and
     for the building. Double-click a room to select its zone.
   - **Model problems**: one list of everything that looks wrong or cannot be calculated, each with
     the reason: parts of a zone outline with no wall behind them, rooms with no wall found, terrain
     above a room's roof, zones lower than 1.5 m, constructions without a thermal conductivity or
     U-value, and after **Calculate** rooms whose heat load is below 10 or above 250 W/m².
     Double-click a problem to select its elements in Archicad, fix them and press **Read model**
     again.
4. Check the zone categories on the Project tab: set the type and the internal temperature once for
   a category (*Not a room* for the site plan's and the gross area's categories, *Unheated* for
   cellars or attics, 24 °C for bathrooms), and every zone of it follows, unless you gave a room its
   own. Double-click a category's name to select its zones, a storey's to select the zones of the
   storey.
5. Press **Calculate**. The note above the results says the measurement basis, which inputs keep
   the result from following the norm, and the simplifications of the method that apply.
6. **Export...** saves an Excel workbook with six sheets: *Rooms*, *Boundaries* (every boundary
   with its area, U-value, the source of the U-value and its heat loss), *Storeys*, *Inputs* (every
   input with its value, unit, source and reference), *Constructions* and *Report*. A CSV file holds
   the rooms only.
7. **Write to model...** (optional) writes the design heat load, the specific heat load and the
   internal temperature into zone properties you pick on the Results tab. **Pick...** lists, by
   property group and with a search, only the custom number or text properties that every
   calculated zone can take (their classification makes them available), and **New property...**
   creates one, in a group it creates when the project has none of that name, available for the
   classifications of those zones. They then appear in schedules and in IFC.
   With *Also store each room's type and θint in the model* (on by default) it also stores, for
   each calculated room and the unheated rooms next to them, the type (heated or unheated) and the
   internal temperature the calculation used, in two custom properties of the zones named after
   the IFC properties for them: `Pset_SpaceThermalRequirements` / `SpaceTemperatureWinterMin`
   (°C; Undefined for an unheated room) and `Pset_SpaceCommon` / `IsExternal` (false; true marks
   a zone as outside). It creates them, or makes them available for the zones' classifications,
   when needed, and reads them back: a zone without a classification cannot take them, and the
   status line says how many rooms kept them. **Read model** takes these values as the rooms' own
   on every computer, before the room category's, so they are no longer only in this computer's
   file; they replace this computer's entries for those rooms. Suggested values are stored too.
   An IFC translator can map the two properties to the IFC property sets of the same names.

Your entries are saved per project, by its name and where it is saved, so two projects of the same
name in different folders keep their own. A project that is not saved yet keeps them only while
the window is open: save it first to keep them. When you run the script again after a plan change,
the rooms that are new or have a changed area, volume or name are marked *new* or *changed*. So are
new constructions and suggested room types. *Only rooms to check* lists just those. *Calculate*
clears the marks of the rooms it worked out; with only the picked zones calculated, the other rooms
keep theirs. Everything else keeps your earlier answers.

To calculate one building or part of a larger model, select its zones in Archicad and press **Use
selected zones**, then pick *Only the picked zones*. The rooms around them still count as neighbours,
each with its own temperature. Only the picked rooms and the unheated rooms next to them are worked
out, so a large model is calculated in the time of the rooms you picked. The Rooms, Constructions
and Model problems tabs then show only the picked rooms and the rooms next to, above and below
them; untick *Only the picked rooms and their neighbours* on any of them to see the whole model.

### U-values of windows, doors and curtain walls

Windows of the same library part often have different glazing or sizes, and so different U-values.
At the top of the **Constructions** tab you can pick, separately for windows, doors and curtain
walls, a number or text property that holds each element's U-value in W/(m²K), for example a
property *ThermalTransmittance* in a group *Pset_WindowCommon* (the IFC4 name). Each element's value
is then read with that property:

- Elements of the same library part with different values are separate rows, each *from the model*
  with the property named in the notes. Curtain walls get a row per value, so each curtain wall can
  have its own U-value.
- An element without a value in the property (or with one that is not a number above 0 and below
  10) falls back as without a property: to your entry for its library part (for curtain walls, the
  entry for all curtain walls), else to the suggestion, marked *U?* and *no value in* the property.
- Your entry in a row still wins over the value read.

When you have not picked a property, the script looks for one named *ThermalTransmittance* or
*U-Wert* in the project, with Tapir's ResolveNames command, and never guesses: exactly one such
property (of the part's group, *Window*, *Door* or *Curtain wall* in its name, when there are several)
is preselected; several, or only similar names, are listed for you to pick from; with none, the note
says that the project has no such property and nothing is read. Your pick, also an empty one, is
saved with the project. Archicad's IFC properties that are not Archicad properties cannot be read:
map them to a property first.

## Settings

| Input | Default | Source of the default |
| --- | --- | --- |
| National data set | Germany: DIN/TS 12831-1:2020-04 | |
| Measurement basis | External dimensions (the German annex requires them) | |
| Ventilation | Window ventilation and infiltration | |
| Design external temperature θe | none: you enter it | |
| Annual mean external temperature θm,e | none: you enter it | |
| Thermal bridge allowance ΔU_TB | 0.10 W/(m²K) | GEG §24, without detailed proof (0.05 with details after DIN 4108 Beiblatt 2) |
| Air change rate at 50 Pa n50 | 3.0 1/h | GEG §26, the limit for buildings without a ventilation system |
| Infiltration as a share of n50 | 0.05 (n50/20) | rule of thumb of Kronvall and Persily, physically derived |
| Minimum air change n_min | 0.5 1/h | commonly published hygienic minimum for living rooms |
| Air change of unheated rooms n_u | 0.5 1/h | EN ISO 13789, air changes of unheated spaces: joints sealed, no ventilation openings (1 with small openings, 3 when not airtight, e.g. a tiled attic) |
| Heat recovery efficiency η | 0 | only with a ventilation system |
| Heating-up allowance f_RH | 0 W/m² | no setback |
| Annual variation factor f_g1 | 1.45 | EN 12831-1, a commonly published value |
| Groundwater factor G_w | 1.0 | 1.15 when groundwater is less than 1 m below the floor |
| Thermal conductivity of the ground λg | 2.0 W/(mK) | EN ISO 13370, clay or silt |
| Elements read | only those the current view shows (layer combination and renovation filter) | |
| Ground level | from the terrain meshes, also on hidden layers; else 0 (project zero) | |
| Room temperature | your entry for the room, else your entry for its zone category, else 24 °C bathrooms, 20 °C other rooms | commonly published values; check them against your annex |
| Thermal conductivity λ of a building material | your entry, else the building material's in the project, else none: the layer is marked and listed under *Model problems*, and double-clicking its λ offers the λ of the project's building materials whose names share words with it (most shared words first) to pick from, or to type a value; a similar name is never used by itself | no table of DIN 4108-4 or EN ISO 10456 is built in: they are copyrighted |
| Room type | your entry for the room, else your entry for its zone category, else: *not a room* for a zone that holds other zones (a plot, a gross area); *outside* for balconies, terraces and loggias; *unheated* for garages, carports, cellars (Keller), attics (Dachraum, Dachboden), cold stores, lift shafts and shafts; heated otherwise, read from the zone's name and its category's name | |
| Storeys: exterior walls touch | by the ground level: the ground below it, outside air above it | |
| Storeys: floor with no room below | by the ground level: the ground when the room's floor is at most 0.5 m above it, outside air higher up | |
| U-value of each window, door and curtain wall from the property | the one property named *ThermalTransmittance* or *U-Wert* of the part, if the project has it; else none | looked up with ResolveNames |

Suggested U-values where the model gives none are those of the reference building of the German
Buildings Energy Act (GEG 2020 Anlage 1): exterior wall 0.28, wall or floor to the ground 0.35, roof
or top ceiling 0.20, floor over outside air 0.28, window 1.3, exterior door 1.8 and curtain wall 1.4
W/(m²K). Between rooms the suggestions are rough estimates (wall 1.5, floor and ceiling 1.0, door
and window 2.0). Enter your own values for those.

## Where the values come from

Every value in the window and the export is marked as one of:

- **from the model**: zone outlines, heights, areas and volumes; the walls, windows, doors, slabs
  and roofs found around each zone; and U-values worked out from the composites and basic
  structures. Each layer gives R = thickness / thermal conductivity of its building material, and
  U = 1 / (Rsi + ΣR + Rse) with the surface resistances of EN ISO 6946: Rsi 0.13 for walls, 0.10
  upwards, 0.17 downwards, Rse 0.04 to outside air, 0 to the ground, Rsi on both sides between rooms.
  The U-values of windows, doors and curtain walls read from the property you picked are from the
  model too.
- **your entry**: what you typed. A project input counts as your entry once you edit its field,
  also when you type the suggested value itself; empty the field to go back to the suggestion and
  its source. To follow the norm, replace the derived and suggested values with the ones from your
  licensed copy of the norm.
- **norm-based**: a single, commonly published value of the norm (f_g1).
- **physically derived**: values the norm takes from its own tables, worked out here from
  building physics:
  - the U-value to the ground, from the EN ISO 13370 equations (floor on the ground or basement
    floor from B' = A / (0.5 P) of the heated building's floor and the equivalent thickness
    d_t = w + λg (Rsi + Rf + Rse), w the thickness of the external walls; basement walls from the
    depth z below ground level). Where the model gives no R, the suggested U of the construction
    (GEG reference building) is used as the equivalent U to the ground, which leaves the ground's
    own resistance out; it is labelled so, and your equivalent U replaces it. The heat loss to the
    ground is A · (U + ΔU_TB) · f_g1 · G_w · (θint − θm,e). That is the norm's f_g1 · f_g2 ·
    (θint − θe), because f_g2 = (θint − θm,e) / (θint − θe).
  - the infiltration, n50 × 0.05 per hour of the building's volume, shared out to the rooms by
    their envelope area (see *The calculation*).
  - the temperature of an unheated room, from its heat balance: the heat flowing in from the heated
    rooms around it equals the heat flowing out to outside air, the ground and through its
    air change with outside (n_u, the project's default for unheated rooms or the room's own
    entry). The German annex uses tabulated temperature factors instead.
- **suggested default**: everything else that has a default (see *Settings*), always with its source.

The result note and the report list the inputs that keep the result from following the norm (a
physically derived value or suggested default, a measurement basis other than the data set's) and
the simplifications of the method that apply:

- the infiltration is n50 × a share, shared out by each room's area to outside air and the ground,
  not the procedure of the norm or its national annex; this applies to every calculation;
- the heat loss to the ground follows the EN ISO 13370 equations instead of the annex's tables;
- the temperatures of unheated rooms come from their heat balance instead of the annex's
  temperature factors;
- the national data set (DIN/TS 12831-1) sets only the measurement basis the result must use; none
  of its tabulated values is applied, so enter them yourself.

So the report never says the result follows the norm; with every input your own it says *method of
EN 12831-1 with simplifications* and lists them. The script is not a certified program.

## The calculation

For each heated room:

- Transmission Φ_T = Σ H · (θint − θ behind), over every boundary:
  - to outside air: H = A · (U + ΔU_TB), θ behind = θe;
  - to the ground: H = A · (U_ground + ΔU_TB) · f_g1 · G_w, θ behind = θm,e;
  - to an unheated room: H = A · (U + ΔU_TB), θ behind = its temperature;
  - to a heated room: H = A · U, θ behind = its θint (a negative share when it is warmer).
- Infiltration q_inf,i = n50 × 0.05 · V_building · A_env,i / ΣA_env in m³/h: a building's
  infiltration, from the volume of its calculated heated rooms, is shared out by each room's envelope
  area A_env,i, its area to outside air and to the ground (walls, windows, doors, curtain walls,
  floors and ceilings or roofs). A room with no such boundary (a corridor, an inner bathroom) gets
  none, a corner room more than an inner room of the same volume, and the rooms of a building add up
  to n50 × 0.05 × their volume. A building is a piece the rooms' outlines form in plan, over every
  storey, closed over the walls between them. As in EN 12831-1, the leakage is tied to the envelope;
  the norm's shielding and height factors are not applied.
- Ventilation Φ_V = 0.34 Wh/(m³K) · q · (θint − θe), where q = max(q_inf, V · n_min) with
  window ventilation. With a ventilation system, q = q_inf + V · n_min · (1 − η): the
  system's supply air is warmed by the heat recovery to θe + η (θint − θe). V is the zone's
  internal volume. The export lists A_env and q_inf of every room.
- Heating-up Φ_RH = A · f_RH.
- Design heat load Φ_HL = Φ_T + Φ_V + Φ_RH, and Φ_HL / A in W/m² (A: the zone's floor area).

The sums per storey and for the building are sums of the rooms, not the building heat load of the
norm, which counts the ventilation of the whole building differently.

## How the boundaries are found

- **Rooms and neighbours**: zones marked *not a room* (by you, by their zone category, or suggested
  because they hold other zones, such as a plot or a building's gross area) are left out: they are
  neither calculated nor anybody's neighbour. Where zones still overlap, the smallest is the room.
  A neighbour beside a room must share at least 30 cm of its height.
- **Walls**: the outline of each zone is probed every 25 cm, looking outwards. The first wall or
  curtain wall whose face is within 12 cm of the outline is the boundary there, if its height
  overlaps the zone's, together with every wall lying against it (within 10 cm): a plaster wall or
  a timber lining in front of a wall, an insulation drawn as a wall of its own. Their thermal
  resistances add up; a thin layer without a thermal conductivity is left out of the sum and named
  in the notes. The room found beyond the last of them (12, 35 or 80 cm further) is the neighbour.
  With no room there, it is outside air above the ground level and the ground below it, the wall's
  area split at the ground level. A stretch with no wall but another zone behind it is an open
  connection and loses nothing. A stretch with neither counts as outside air, with an *unknown
  construction* to fill in. A curtain wall's height is that of its 3D model, so a curtain wall
  drawn once over several storeys bounds the rooms of each of them.
- **Windows and doors** in straight walls: width × height, taken off the wall they sit in. With a
  room on both sides of the wall the opening is between those rooms, with a room on one side only it
  is to outside air.
- **Floors and ceilings**: the rooms below and above are found by height, not by storey number: a
  room whose top (below) or bottom (above) is within 1.6 m of the room's bottom or top, the nearest
  first, each taking the part it covers. Floor or ceiling area within 60 cm of such a room (under
  the walls between the rooms above) goes to that room too. Of the rest, a part over (under) which
  another slab lies, on a floor where other rooms within 10 m stand, is a space without a zone, such
  as a corridor: it is taken at the room's own temperature and loses nothing, with a note to give it
  a zone if it is colder. An attic or crawl space with no rooms at all stays outside air. The rest of the
  floor is on the ground or over outside air, the rest of the ceiling to outside air. The
  construction is the slab whose top (floor) or bottom (ceiling) is within 60 cm of the zone's
  bottom or top, with every slab lying against it (a screed, an insulation, a plaster slab, the
  layers of a roof drawn as slabs). A ceiling with no slab takes the roof or shell above the zone,
  with its area multiplied by 1 / cos(pitch). A shell is taken where its 3D model lies in plan, and
  it is preferred to a roof further up only where it covers at least half of the room. When its 3D
  model cannot be read, only a room lying wholly inside the shell's bounding box takes it. After
  the calculation, the status line says how many rooms curtain walls bound and how many have a
  shell as their roof.
- **Ground level**: the terrain at each room, from the largest mesh under it (at least four times
  the room's area): its points nearest the room, at story level + mesh level + the point's height.
  Where no mesh is under the room, the *Ground level* input.
- **B'** of a floor on the ground: of the building the room stands in, the heated rooms at the same
  level whose outlines (closed over the walls between them) form one piece, not of every zone of the
  storey. An unheated garage or cellar beside them is not part of it: the wall to it belongs to the
  exposed perimeter P. P is the outer outline and the outline of every courtyard (a hole of at least
  1 m²). An unheated room on the ground takes the unheated rooms around it the same way. A room
  whose building outline cannot be found takes B' of its own outline.
- **w** in d_t: the mean thickness of the walls to outside air or the ground of those rooms (with the
  linings against them), weighted by area; partitions do not count. Without any, 0.30 m.
- **Volume**: Archicad's zone volume, which roofs and solid operations cut, where it is smaller than
  the zone's outline × height.
- **Measurement basis**:
  - *Internal dimensions*: the zone outline and its height.
  - *External dimensions*: each edge of the zone moved outwards to the outer face of an exterior
    wall (outside air or ground) or to the axis of a wall between rooms. Where short edges (a
    pilaster, a niche, a reveal) make the moved edges cross, the outline is closed over them and
    every edge is lengthened by the same factor. Heights run from the room's floor to the top of
    its ceiling or roof (level to level), and a floor on the ground or over outside air adds its
    slabs' thickness. The part of that band below the ground level counts as wall to the ground,
    the rest as wall to outside air. Floor and ceiling areas to the ground and outside air use the
    moved outline. The volume for the ventilation is always the internal one.

## What it changes

Nothing, unless you press **Write to model...**, which asks first and writes the chosen zone
properties of every room in one Undo step, however many rooms there are (and, when ticked, the rooms'
type and θint in a step of their own, creating their two properties first when the project has none),
or **New property...**, which creates a property. Each can be undone with Undo. It writes these files:

- `Documents/Tapir/RoomHeatLoad/<project name> <code>.json`: your entries for the project, where the
  code is worked out from where the project is saved (a file of 1.1.1 or earlier, named after the
  project alone, is read once when the project has none yet);
- `Documents/Tapir/RoomHeatLoad.json`: the language you picked;
- the workbook or CSV file you export, where you save it.

The script itself does not go online. **How to model for this calculation...** opens Graphisoft
Germany's PDF on pub.graphisoft.de in your browser, only after you confirm it.

## Limits

- Needs Tapir 3.0.0 or later. Written for Archicad 25 to 30, reading the model the same way in every
  version, but so far tried only in a German Archicad 26 (#4216, #4227, #4231); the other versions
  are untested.
- The first time it runs it installs `shapely` 2.1.1 and `numpy` 2.2.6 (both BSD-3-Clause) from
  PyPI, so that run needs the internet.
- The walls must be straight for their windows and doors to be counted. Windows and doors in curved
  or polygonal walls, skylights and roof windows are not counted, and the note says how many.
- Curved zone edges are taken as straight lines between their points.
- The layers of complex profile walls are not read: enter their U-value.
- Air layers and building materials without a thermal conductivity give no U-value from the model:
  the construction is marked, listed under *Model problems*, and its suggested default is used
  until you enter or pick λ for the layer or enter a U-value for the construction.
- θe, θm,e and the groundwater factor are not filled in from the project location: DIN/TS 12831-1's
  tables per postcode are copyrighted, the German states publish groundwater depths and terrain
  heights (DGM) each in their own way, and the script does not go online. Look them up for the
  location the Project tab shows (for example on the climate map of the Bundesverband Wärmepumpe)
  and enter them; model the terrain as a mesh for the ground level.
- The zone category you give a room on the Rooms tab is used by the script only; the zone in the
  model keeps its own.
- A wall's U-value is the same along its length: thermal bridges are covered by ΔU_TB only.
- Zones over two storeys, rooms whose ceiling height varies, and zones drawn to the walls'
  reference lines are approximated.
- A wall with no room behind it faces outside air (or the ground): a shaft or a gap without a zone
  of its own between two buildings counts as outside. Give such spaces a zone.
- The room types are suggested from the zone names, which are in the project's language; check them
  on the Rooms tab, or set them per zone category.
- Units: metres, square metres, W and °C.
- Teamwork: the script only reads, so it works on any project. Writing properties needs the zones
  reserved.

## Example: one room checked by hand

A single heated room on storey 0 at level 0, with no mesh under it (the ground level is then the
*Ground level* input, 0):

- two building materials made for the test: *HL 0.10* with a thermal conductivity of 0.10 W/(mK)
  and *HL 0.06* with 0.06 W/(mK);
- four walls, Basic structure *HL 0.10*, 300 mm thick, 2.80 m high, drawn around a 5.00 × 4.00 m
  rectangle with the walls on its outside, so the room inside is 5.00 × 4.00 m;
- a floor slab, Basic *HL 0.10*, 300 mm, top at 0, under the whole house (5.60 × 4.60 m);
- a roof slab, Basic *HL 0.06*, 300 mm, bottom at 2.50 m (top 2.80 m), over the whole house;
- one window, 1.50 × 1.25 m, in one wall;
- a zone *Living*, 5.00 × 4.00 m, from 0 to 2.50 m.

Inputs: θe = −12 °C, θm,e = 10 °C, every other input at its default.

The hand calculation with **internal dimensions** (data set *EN 12831-1 without a national annex*):

| Boundary | A m² | U W/(m²K) | H W/K | Φ W |
| --- | --- | --- | --- | --- |
| Walls to outside: 18.00 m × 2.50 m − window | 43.125 | 1 / (0.13 + 3.00 + 0.04) = 0.3155 | 43.125 × (0.3155 + 0.10) = 17.917 | × 32 K = **573.3** |
| Window | 1.875 | 1.3 (suggested) | 1.875 × (1.3 + 0.10) = 2.625 | **84.0** |
| Roof slab | 20.00 | 1 / (0.10 + 5.00 + 0.04) = 0.1946 | 20 × 0.2946 = 5.891 | **188.5** |
| Floor on the ground | 20.00 | B' = 20 / 9 = 2.222 m; d_t = 0.30 + 2.0 × (0.17 + 3.00 + 0.04) = 6.72 m ≥ B', so U = 2.0 / (0.457 × 2.222 + 6.72) = 0.2585 | 20 × 0.3585 × 1.45 = 10.398 | × (20 − 10) K = **104.0** |
| Transmission Φ_T | | | | **949.8** |
| Ventilation: V = 50 m³, q = 50 × max(0.15, 0.5) = 25 m³/h | | | 0.34 × 25 = 8.5 | × 32 K = **272.0** |
| **Design heat load Φ_HL** | | | | **1221.8 W, 61.1 W/m²** |

With **external dimensions** (data set *Germany*): the outline becomes 5.60 × 4.60 m (perimeter
20.40 m, 25.76 m²) and the height 2.50 + 0.30 (roof) + 0.30 (floor slab) = 3.10 m. The 0.30 m band
of the floor slab lies below the ground level (0), so it is wall to the ground: 20.40 × 0.30 =
6.12 m², U = 2 · 2.0 / (π · 0.30) · (1 + 0.5 · 6.72 / 7.02) · ln(0.30 / 6.34 + 1) = 0.2901
(d_w = 2.0 × (0.13 + 3.00 + 0.04) = 6.34 m), so 6.12 × 0.3901 × 1.45 × 10 = **34.6 W**. The walls to
outside are 20.40 × 2.80 − 1.875 = 55.245 m² → **734.5 W**. The window stays **84.0 W**. The roof
is 25.76 m² → **242.8 W**. For the floor, B' = 25.76 / 10.20 = 2.525 m and U = 0.2540, so
25.76 × 0.3540 × 1.45 × 10 = **132.2 W**. Ventilation stays **272.0 W** (internal volume). Together
**1500.1 W, 75.0 W/m²**.

This hand calculation checks that the script applies the formulas above to what it reads from the
model. **It has not yet been compared with the script's result in Archicad, nor with a heat load
program**: that is the test before this script is relied on. A heat load program following the German
annex will differ mainly in:

- the ground: the annex's equivalent U-values and its own correction factors, instead of the
  EN ISO 13370 equations;
- the infiltration: the annex's procedure from n50, building height and shielding, instead of
  n50 / 20 shared out by the envelope area alone;
- the window U-value: the product's Uw instead of the suggested 1.3;
- how far the external dimensions reach at the floor and the roof.

Enter the program's values as *your entry* (U-values, temperatures) and the remaining difference is
the boundaries and areas the script found.

## Sources

- EN 12831-1:2017 and DIN/TS 12831-1:2020-04: the method (no text or tables of them are in this
  script; enter their values from your licensed copy).
- EN ISO 6946: surface resistances. EN ISO 13370: heat transfer to the ground (the steady-state
  equations). EN ISO 13789: air changes of unheated spaces.
- Gebäudeenergiegesetz (GEG 2020): §24 thermal bridge allowance, §26 airtightness, Anlage 1
  reference building U-values.
- Kronvall, J., *Testing of houses for air leakage using a pressure method* (1978); Persily, A.,
  *Understanding air infiltration in homes* (1982): the n50 / 20 rule of thumb.

Requested by @weltmaister in #4187, written with the Tapir issue bot.
