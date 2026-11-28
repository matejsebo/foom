---
title: Extracting Features
keywords: Elevation, Knoll, Depression, Cliff, Tree, Feature extraction, Terrain
parent: Elevation
last_modified_date: 28 November 2026
nav_order: 0.8
---

**Elevation > Extract features...** looks for small features in the map's elevation grids and draws them
as map objects: knolls, small depressions, cliffs and single trees.
The objects are proposals for the survey. They show where to look in the terrain;
which of them belong on the map is decided there.

The command needs a terrain grid (see [Elevation Grids and Point Clouds](elevation_import.md)).
Trees also need a surface grid, which an import of a point cloud makes.
The [elevation wizard](elevation_wizard.md) can extract the same features in one run with the import.

In the dialog each kind of feature has a check box and its settings.
Knolls and small depressions are checked at first, cliffs and trees are not.
The dialog starts with these defaults every time.


### Knolls and small depressions

| Field | Meaning | Range | Default |
| --- | --- | --- | --- |
| **Knolls (symbol 109)** | Look for knolls. | | on |
| **Minimum height** | How far a knoll must rise, in metres. | 0.1 to 10.0 | 1.0 |
| **Small depressions (symbol 111)** | Look for small depressions. | | on |
| **Minimum depth** | How deep a depression must be, in metres. | 0.1 to 10.0 | 1.0 |

The terrain grid is smoothed slightly, and every cell which is higher than all its neighbours is a summit.
The height of a knoll is measured from its summit down to the saddle which joins it to higher ground:
a bump of 1.2 m on a slope counts as 1.2 m, however far the slope falls below it.
A summit is a knoll when this height reaches **Minimum height**.
The depth of a depression is measured in the same way, from its lowest cell up to the place where water
would run out of it.

The search around a summit ends after about 2000 square metres, at the edge of the grid and at cells
without a height; the feature counts with the drop which was found by then.
So a broad and gentle hill is not taken for a knoll.
Because of the smoothing, a small and pointed knoll measures somewhat lower than it is.

Each feature becomes a point object at the centre of its cell.


### Cliffs

| Field | Meaning | Range | Default |
| --- | --- | --- | --- |
| **Cliffs from the slope gradient (symbol 10080)** | Look for cliffs. | | off |
| **Slope threshold** | How steep the ground must be, in degrees; see below. | 1 to 89 | 45 |
| **Minimum area** | The fewest cells of a cliff which is drawn as an area. | 1 to 1000 px | 3 |
| **Minimum length** | The shortest cliff which is drawn as a line, in cells. | 1 to 1000 px | 3 |

The unit *px* is one cell of the terrain grid.

The slope is measured on the slightly smoothed grid. Places steeper than a limit form a region with
their steep neighbours, and a region is a cliff only when its steepest place passes that limit clearly,
by about a third of its gradient.
The limit is not the **Slope threshold** itself but lies above it.
With the default of 45 degrees, ground counts as steep from about 55 degrees on the smoothed grid;
with 40 degrees from about 48, with 30 degrees from about 35. Above 45 degrees the limit rises fast:
with 50 degrees it is about 69 degrees, and from about 57 degrees nothing is steep enough.
A lower threshold gives more and larger cliffs, a higher one fewer.

A region which is narrow, at most three cells wide and at least twice as long as it is wide,
becomes a line along its middle. The line runs so that the lower ground is on its right.
Every other region, also a ring around a block of rock, becomes an area with the outline of its cells.
**Minimum area** applies to the areas only and **Minimum length** to the lines only.

To see beforehand where the ground is steep, make the raster of
**Elevation > Slope gradient...** (see
[Hill Shading, Slope Gradient and Hypsometric Map](elevation_relief.md)).


### Trees

| Field | Meaning | Range | Default |
| --- | --- | --- | --- |
| **Trees (symbol 418)** | Look for single trees. | | off |
| **Minimum tree height** | How tall a tree must be, in whole metres. | 1 to 50 | 4 |

Trees are found in the height of the vegetation, which is the surface grid less the terrain grid.
Without a surface grid no tree is made, and the status bar says
*Trees need a surface model; import a point cloud with the surface model first.*

The heights are smoothed, and every top which reaches **Minimum tree height** is a tree.
The smoothing lowers a narrow crown considerably, so a slim tree must be a good deal taller than
the minimum to be found.
Tops which are closer than 7.5 m to one another are one tree, placed between them.
A crown which stays above the minimum height farther than 8 m from its top is taken for a canopy
and gives no tree: the command finds trees which stand alone, not the trees of a forest.

Each tree becomes a point object at its top.


### The objects

The objects are added to the current map part and are selected when the command ends.
The status bar gives their numbers. When nothing was found, FOOM says
*No knoll and no small depression was found.*

FOOM takes the map's symbol of the given number. When the map has none, it makes a plain one,
and with it the colour when the map lacks that too:

| Feature | Symbol | When the map has none | Tags of the object |
| --- | --- | --- | --- |
| Knoll | point symbol 109 | *Small knoll*, a dot of 0.8 mm in the map's brown | `feature` = `knoll`, `size` |
| Small depression | point symbol 111 | *Small depression*, a ring of 0.8 mm in the map's brown | `feature` = `depression`, `size` |
| Cliff, as an area | area symbol 10080 | *Cliff from slope gradient (area)*, in the map's black | `feature` = `cliff` |
| Cliff, as a line | line symbol 10082 | *Cliff from slope gradient (line)*, 0.18 mm wide, in the map's black | `feature` = `cliff` |
| Tree | point symbol 418 | *Prominent bush or tree*, a dot of 0.8 mm in the map's green | `feature` = `tree`, `height` |

The tag `size` holds the height of the knoll or the depth of the depression, and `height` the height
of the tree, in metres with two decimals.
By these [tags](object_tags.md) the objects can be found and selected again later,
for example with the query `feature = cliff` in [Find objects](find_objects.md).

The symbols 10080 and 10082 are working symbols for the proposals.
To give the cliffs which are kept a cliff symbol of the map, select them and use **Switch symbol**
(see [Toolbars](toolbars.md)), or draw them anew.


### Undo and repeating

All objects of one run are one step of **Edit > Undo**.
Symbols and colours which the run made stay in the map after the undo.

A second run does not know the objects of the first: it adds everything again.
To try other settings, undo the first run before the second.
