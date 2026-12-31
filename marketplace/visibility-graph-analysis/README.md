# Visibility Graph Analysis

Space syntax visibility graph analysis (VGA) of a floor plan, in Archicad. It lays a grid of points over
the zones of a story, joins every two points that can see each other, and measures for every point how
much it sees and how central it is: connectivity, visual mean depth, visual integration and the visual
clustering coefficient, and optionally the isovist area. It draws the chosen measure as a colour map on
the plan and lists the average and highest value per zone, for Excel or CSV.

VGA shows which parts of a plan are central and visible and which are hidden, and it predicts where
people walk, gather and get lost. It is used to place receptions, nurse stations, signs and shop units
and to compare layout options. The method is the one of Turner, Doxa, O'Sullivan and Penn, *From
isovists to visibility graphs* (2001), the method of UCL's depthmapX. The measures are normalised as
depthmapX does, so the numbers compare with depthmapX's.

## How to use it

1. Give every room and corridor a zone: the open space is the floor of the zones.
2. Run the script. Pick the story (the current one is preset), or select some zones in Archicad and press
   *Use selected zones* to analyse only those.
3. Set the grid spacing and the eye height, and the obstacles (below).
4. Press *Count points*. It says how many grid points the plan gets, how many sight lines that means and
   about how much memory the graph needs. Make the grid spacing larger if that is too many.
5. Press *Analyse*. With more points than *Ask above* it asks first. A ring in the Tapir palette and the
   status line show the progress; *Stop* (in the window, or the palette's red Stop button) stops it,
   and nothing of that run is kept. The list then shows, per zone, the average and the highest value of
   each measure.
6. Pick a *Measure* and press *Draw map*. It asks first, saying what it deletes, then draws the map with
   a legend next to the plan.
7. *Export...* saves the list as an Excel workbook (`.xlsx`) or a CSV file.
8. To see what one place sees, put a Hotspot (or an object) there, select it and press *Draw isovist*: it
   draws the isovist as a polyline with its area, perimeter and the farthest it sees.

## What it measures

- **Open space**: the zones of the story (or the ones picked), joined through the openings of the doors in
  their walls, minus what blocks the view at eye height: the floor plan cut fill of the walls, columns and
  curtain walls whose height spans the eye height (a low wall or a parapet below eye height does not
  block), and, when ticked, the floor plan outline of objects that reach from below to above eye height.
- **Grid**: one point at the centre of each grid cell that lies in the open space. The grid starts at the
  project origin, so the same plan always gets the same points.
- **Visibility graph**: two points are joined when the straight line between them crosses no obstacle.
  A gap narrower than 1 cm between two walls is closed.
- **Connectivity**: how many points a point sees.
- **Visual mean depth**: the average number of visual steps from the point to every point it can reach
  (1 when it sees all of them).
- **Visual integration [HH]**: the mean depth normalised with Hillier and Hanson's D value, as depthmapX's
  *Visual Integration [HH]*: with k the number of points reached, RA = 2 (MD − 1) / (k − 2) and integration
  = D(k) / RA, D(k) = 2 (k (log2((k + 2) / 3) − 1) + 1) / ((k − 1)(k − 2)). Higher is more integrated.
  A point that sees every point it can reach (mean depth 1) has no defined integration: depthmapX writes
  −1, this script leaves the value empty and draws those points dark red, *above the highest*.
- **Visual clustering coefficient**: of the points a point sees, the share of their pairs that also see
  each other. Low where the view opens up into other spaces (junctions, doors), high inside a convex room.
- **Isovist area, perimeter, farthest view** (when ticked): the polygon a point sees, its area and
  perimeter, and how far it reaches. Exact up to a hair: rays are cast at every corner of the open space.
- When the open space falls into parts that cannot see each other (a room without a door), each part is
  measured on its own and the window says so.

## Checking the numbers

Cases whose answer is known, to try on a new plan:

- **An empty square room** (one zone, no furniture): every point sees every other. Connectivity is the
  same everywhere (the number of points − 1), mean depth is 1 and clustering is 1 everywhere, and the
  integration is not defined anywhere: the whole map is one colour (dark red for integration).
- **An L-shaped corridor**: the points in the square where the two arms meet see both arms completely,
  so their mean depth is 1, the lowest, and their connectivity the highest; their integration is above
  every other point's (drawn dark red). Along each arm the integration falls and the mean depth rises
  towards its end, the farthest points from the corner being the least integrated. Clustering is lowest
  at and near the corner, where a point sees into both arms.
- **Two rooms joined by a door**: the points in the door opening see into both rooms and have the highest
  integration; with *Doors are closed* the rooms are two parts measured on their own.

**Grid spacing**: the measures depend on it. Connectivity counts points, so it grows with their number
(about four times as many at half the spacing): compare connectivity only between runs of the same
spacing. The isovist measures do not depend on the spacing. Mean depth and integration change little with the spacing once it is fine enough to put
several points across the narrowest corridor and door; a grid too coarse for a door leaves the rooms on
either side unconnected. 0.5 m (1.5 ft) suits buildings; use 1 m for a quick first look at a large floor.

**Speed and memory**: the graph grows with the square of the number of points. Testing the sight lines
takes about n² / 2 line tests and the depths about n³ multiply-adds done by numpy, so twice the points
take about four to eight times as long, and the graph needs about 4 × n² bytes (100 MB at 5,000 points).
As a rough guide: a floor of 1,000 m² of open space gets about 4,000 points at 0.5 m and 1,000 at 1 m,
taking of the order of a minute or two and of a few seconds; curved walls take longer. The script computes at
most 12,000 points.

## Settings

- *Story*: the current story. *All zones of the story*, or *Picked zones* (with *Use selected zones*).
- *Units*: metres, or feet. Lengths, areas, the grid spacing and the eye height are in that unit.
- *Grid spacing*: 0.5 m (1.5 ft).
- *Eye height*: 1.6 m (5.25 ft), above the story's floor level.
- *Ask above*: 4,000 points. With more it asks before it starts.
- *Doors are closed*: off. When ticked, the view does not pass through the doors.
- *Objects taller than eye height block the view*: off. When ticked, objects that reach from below to
  above eye height (by their height in their settings) block the view by the outline of their floor plan
  symbol.
- *Isovist area, perimeter and farthest view*: off. It makes the analysis slower.
- *Measure*: Visual integration [HH].
- *Colour bands*: 10 bands of equal width from the lowest to the highest value, blue (low) to red (high).
- *Merge the cells of a band into one fill*: on. Off draws one fill per grid cell.
- *Layer*: `Visibility analysis`. A layer that does not exist is created.

The settings and the picked zones are remembered between runs.

## What it changes

*Count points*, *Analyse* and *Export...* change nothing in the model; they only read it.

*Draw map* and *Draw isovist* first delete every fill, text and polyline on the chosen layer of that
story, then draw the map (fills, one per band and separate area, or one per grid cell, with no contour)
and the legend texts, or the isovist polyline and its text, on that layer. So running it again replaces
what it drew before: keep that layer for the analysis alone. It asks before it changes anything. It
changes nothing else in the model.

It writes its settings to `Documents/Tapir/VisibilityGraphAnalysis.json`, and *Export...* writes the file
you choose (default name `Visibility graph analysis <date> <time>.xlsx`), with each zone's GUID.

## Limits

- One story at a time, in plan: the view does not pass between stories, through stairs or voids.
- Doors are opened when they are in a straight wall of the story; doors in curved walls and in curtain
  walls stay closed (the window says how many). Their whole width counts.
- Windows count as part of their wall, and curtain walls block the view: the analysis does not see
  through glass.
- Walls, columns and curtain walls count by their floor plan cut fill on their home story; a wall of
  another story shown on this one does not block. A wall that the floor plan does not cut is taken from
  its reference line and thickness; a column or curtain wall that it does not cut does not block.
- Curves (of zones, walls, round columns and objects) are followed in short straight pieces, at most 5 mm
  off the curve.
- The floor plan should be the current window, for *Draw map*, *Draw isovist* and for objects as obstacles.
- Works in Archicad 25 to 30 with Tapir 1.8.1 or later; the progress ring in the palette needs Tapir 3.0.0
  (an older one shows the progress in the window only). It installs `numpy` and `shapely` from PyPI
  the first time it runs.
- It needs the `utilities/` and `aclib/` folders of
  [`builtin-scripts/`](../../builtin-scripts/) next to it (see
  [The helpers `utilities` and `aclib`](../README.md#the-helpers-utilities-and-aclib)).

## Credits

Requested by @parikshit99 in #4192, written with the Tapir issue bot.
