# Evacuation Simulation (JuPedSim)

Simulates the evacuation of one story: it places people in the rooms (zones), lets every person walk
to the nearest exit with [JuPedSim](https://www.jupedsim.org), the open-source pedestrian dynamics
library of Forschungszentrum Jülich, and tells you how long the story takes to empty, how many people
leave through each exit and how fast, and where crowds form. The highest density each part of the
floor reached can be drawn on the plan as coloured fills, and a sequence of PNG images can be saved
for a presentation.

**This is a design-stage study, not a fire engineer's certified analysis.** The rules of your country
and the authority decide how an evacuation is assessed; a fire engineer signs it off.

## How to use it

1. Give every room and corridor a zone; people walk through the zones and the doors between them.
2. Select the exit doors, and the zones that count as exits (stair cores, protected lobbies), in
   Archicad. Run the script, and press *Use selection as exits*. *Show exits* selects them again.
   The exits are remembered between runs, as in Escape Travel Distances.
3. Pick the story (the current one is preset).
4. Say how many people are in each zone (see *People* below), and the pre-movement time.
5. Press *Simulate*. A progress ring with a Stop button shows in the Tapir palette while it runs; a
   large floor takes minutes.
6. Read the result: the total evacuation time, and per exit the number of people, the first and the
   last person out, the flow (people per second), the door's width, the flow per metre of width and
   the hand estimate N / (1.3 × w).
7. *Draw density* draws the highest density each part of the floor reached as coloured fills with a
   legend, on a layer of its own. It asks first, saying what it deletes.
8. *Export...* saves the results as an Excel workbook (sheets *Summary*, *Exits* and *Zones*) or as
   CSV (the exits, and the zones in a second file ending in ` - zones.csv`).

## How it works

- **The walkable floor** is the zones of the story, joined by the openings of the doors in their
  walls, minus the floor plan cut fill of the walls, columns and curtain walls: the same geometry
  [Escape Travel Distances](../escape-travel-distances/) uses. Windows stay part of their wall.
- **The exits** are the picked doors (their opening, their whole width) and zones, the zones whose
  name contains the text you give, and, when ticked, the stairs placed on the story. A person is out
  on reaching one. In the simulation they walk on for about a metre behind the door, or into the exit
  zone, before they are taken away, so they still hold up the people behind them, as in a real door.
- **People** are placed at random in each zone, at least a body apart and a body from the walls. The
  *Random seed* makes the same placement every time; change it to see another. A person waits where
  they stand for their pre-movement time, then walks.
- **Routes:** each person is given the exit nearest to them by walking route (the exact shortest
  route around the walls, as in Escape Travel Distances), and JuPedSim walks them there. People do
  not switch to another exit when its queue is long. When nobody gets through an exit for 2 seconds
  because people block each other shoulder to shoulder, those within a metre of it turn sideways (three
  quarters of their width) for a second; without that, some queues at doors of 0.8 to 1 m never end.
- **The model** is the collision-free speed model by default; the generalized centrifugal force
  model and the social force model can be picked instead (each only when the installed JuPedSim has
  it). The walking speed and body radius are the model's defaults (shown in the window) unless you
  give them.
- **Density** is counted on a grid (1 m by default) every half second of the simulation: the people
  in a cell divided by the walkable area of the cell (at least half a cell, so a sliver along a wall
  does not read as a crowd). The highest value of each cell is kept.
- The simulation stops at the *time limit* (30 minutes by default); the people still inside then are
  counted and named in the result.

## People

The box *By zone name or category* takes one line per kind of room, and the first line whose text is
part of the zone's number, name or zone category counts:

```
Office = 10
Assembly = 1
Meeting 2.04 = 12 people
Corridor = 0
```

- `<text> = <area>`: one person per that much walkable floor of the zone (m² or ft², as the units),
  rounded up as occupant loads are: a 9 m² office at 10 m² per person holds one person.
- `<text> = <number> people`: that many people in the zone.
- `0` puts nobody there. *Other zones, area per person* counts for the zones no line matches (10 by
  default; empty or 0 puts nobody in them).
- Zones that are exits themselves get nobody, nor does the floor under a stair that counts as an exit.

When more people are asked for than fit in a zone at the spacing of their bodies, the window says how
many did not fit.

## Checking the numbers by hand

A room of N people with one door of width w empties in about **N / (1.3 × w)** seconds once the queue
has formed: about 1.3 people per metre of door width per second is the specific flow fire engineering
guides use. The *Hand estimate* column gives that for each door, to compare with the time between the
first and the last person out of it.

To try it: draw a room of 10 × 10 m with one door of 1 m in its wall, make that door the only exit,
put `= 100 people` in it (e.g. a line with the room's name) and set the pre-movement time to 0. The
hand estimate is 100 / 1.3 ≈ 77 s; the simulation's time from the first to the last person out should
be close to it. Measured in Archicad 30 with JuPedSim 1.4.3 (100 people, this room):

| Model | First to last person out | Flow per metre of width |
| --- | --- | --- |
| Collision-free speed model | 80 s | 1.23 people/m/s |
| Social force model, body radius 0.25 m | 118 s | 0.84 people/m/s |
| Generalized centrifugal force model | 416 s | 0.24 people/m/s |

So use the collision-free speed model unless you have your own values for the others: with JuPedSim's
defaults their queues at a door are much slower than the guides say. With the social force model's
default body radius of 0.30 m a person who is alone gets stuck in front of a 1 m door; give 0.25 m.

## Settings

- *Story*: the current story.
- *Use selection as exits*: none picked at first.
- *Also exits: zones whose name contains*: empty (e.g. `Stair`; separate several texts with `;`).
- *Stairs of the story*: ticked.
- *By zone name or category*: `Office = 10`, `Assembly = 1`, `Corridor = 0`.
- *Units*: metres, or feet. Areas per person, speed, body radius, grid, widths and densities are given
  and shown in that unit; times are in seconds.
- *Other zones, area per person*: 10 m².
- *Pre-movement time from ... to ...*: 0 to 0 s. With a range, each person's time is drawn at random
  between the two.
- *Random seed*: 1.
- *Model*: collision-free speed model.
- *Walking speed*, *Body radius*: empty, the model's defaults. The generalized centrifugal force model
  sets the body size itself; there the body radius only spaces the people when they are placed.
- *Time limit*: 1800 s.
- *Density grid*: 1 m.
- *Layer*: `Evacuation density`. A layer that does not exist is created.
- *Save a PNG image every 5 s in*: off. Pick a folder with *Browse...*.

The settings and the picked exits are remembered between runs.

## What it changes

*Simulate* changes nothing in the model.

*Draw density* first deletes every fill and text on the chosen layer of that story, then draws one
fill per density band (below 1, 1 to 2, 2 to 3, 3 to 4 and above 4 people per m², the last in red),
the legend's swatches and its texts, on that layer. So running it again replaces the drawing before:
keep that layer for the density alone. It asks before it changes anything. Nothing else is changed.

It writes its settings to `Documents/Tapir/EvacuationSimulation.json`, *Export...* writes the file you
choose (default name `Evacuation simulation <date> <time>.xlsx`), and the images go into a new folder
`Evacuation <date> <time>` inside the folder you pick, as `evacuation_0001.png`, `evacuation_0002.png`,
and so on.

## Limits

- One story at a time. Stairs, ramps and lifts are not followed to other stories: they count as exits
  (the stairs when ticked, the others as exit zones).
- Doors are walked through when they are in a straight wall of the story; doors in curved walls and in
  curtain walls are not (the window says how many). Their whole width counts, not the clear width of
  the leaf. Furniture is not an obstacle.
- The flow per width is given for doors only; an exit zone or stair has no single width.
- A stair takes everybody who steps on it, from any side, without a queue on its steps, so an open stair
  empties a floor faster than a real one. Behind a door, that door sets the pace.
- Everyone goes to the nearest exit by walking route; nobody changes their mind when a queue is long.
  Nobody walks through an exit door to another exit behind it. An exit door used from the rooms on both
  its sides lets each side through as if it had the door to itself.
- The floor plan should be the current window for *Draw density*.
- Works in Archicad 25 to 30 with Tapir 1.8.1 or later. The first time it runs it installs from PyPI
  `jupedsim` (LGPL-3.0), `shapely`, `numpy` and `matplotlib`. JuPedSim comes as ready-built packages
  (wheels) for Windows (64-bit), macOS (Intel and Apple silicon) and Linux; on a computer without one
  for its Python, the window says that JuPedSim cannot be loaded.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @parikshit99 in #4191, written with the Tapir issue bot. The simulation is
[JuPedSim](https://github.com/PedestrianDynamics/jupedsim) by Forschungszentrum Jülich.
