---
title: Vegetation and Point Cloud Rasters
keywords: Elevation, Vegetation height, Vegetation base map, Feature map, Intensity, Point cloud, LAS
parent: Elevation
last_modified_date: 28 November 2026
nav_order: 0.7
---

Besides the relief, FOOM makes rasters which show what stands on the ground.
**Elevation > Vegetation height...** colours the height of the vegetation from the map's elevation grids.
The dialog of **Elevation > Import point cloud...** makes five rasters together with the import:
the vegetation height, a vegetation base map, a feature map, an intensity map and a classification map.
**Elevation > Vegetation statistics...** measures the vegetation inside sample areas and proposes thresholds
for the vegetation base map.

Every raster is a GeoTIFF file beside the map which can be attached as a template.
File, template and undo are as for the rasters of the relief:
see *The file and the template* on the page
[Hill Shading, Slope Gradient and Hypsometric Map](elevation_relief.md).
**Import point cloud...** and **Vegetation statistics...** are in the menu only when FOOM was built
with support for point clouds (`.las` and `.laz` files).


### Vegetation height

**Elevation > Vegetation height...** needs either a canopy height grid, or a surface grid and a terrain grid
(see [Elevation Grids and Point Clouds](elevation_import.md) and, for **Elevation > Surface less terrain**,
[Grid Utilities](elevation_grids.md)).
A canopy height grid is used as it is; otherwise the height of the vegetation is the surface grid less
the terrain grid. Without these grids FOOM says after **OK** that the map needs them.

The file is named after the map with the ending `_vegetation_height.tif`.
**Attach as template** (checked at first) puts it under the map.

#### Coloured classes

**Coloured classes** (the default) colours the heights through a table of classes.
A class has a height range, **From (m)** and **To (m)**, and two colours, **From colour** and **To colour**.
Inside a class the colour changes evenly from the first at the lower height to the second at the upper
height. These are the classes at first:

| From (m) | To (m) | From colour | To colour | The colours |
| --- | --- | --- | --- | --- |
| 0 | 0.1 | `#ffff37` | `#ffff37` | yellow: the ground |
| 0.1 | 2 | `#ffd700` | `#ff2d37` | from gold at 0.1 m to red at 2 m |
| 2 | 12 | `#00b400` | `#ffffff` | from green at 2 m to white at 12 m |
| 12 | 30 | `#ffffff` | `#ffffff` | white |

A height below the first class takes its first colour, a height above the last class its last colour.
A height in a gap between two classes is white. A cell without a height is black.

The cells of the table are edited in place. A colour is typed as `#rrggbb`, such as `#ffd700`;
the cell then shows the colour as its background.
**Add class** appends a white class of 10 m above the last one, **Remove class** removes the current row,
and **Reset to default** brings back the four classes above.
Each class must begin below its end and not below the end of the class before it;
FOOM names the row which breaks this rule when **OK** is pressed.

**Save...** writes the classes to a text file and **Load...** reads such a file.
The first line of the file is `from;to;from_colour;to_colour`; every further line is one class,
with the heights in metres and a decimal point:

```
from;to;from_colour;to_colour
0;0.1;#ffff37;#ffff37
0.1;2;#ffd700;#ff2d37
2;12;#00b400;#ffffff
12;30;#ffffff;#ffffff
```

A file which does not begin with that line, or which holds a line that is not a valid class, is refused
with the number of the line, and the table stays as it was.

#### Greyscale

**Greyscale** shows the ground white and the vegetation the darker the taller it is.
**Black at** (0.5 to 200 m, default 30 m) is the height which is black; taller vegetation is black too.
**Mapping** sets how the grey falls between the ground and that height:

- *Linear*: evenly.
- *Quadratic negative*: fast at first, so that low vegetation is already dark.
- *Quadratic positive*: slowly at first, so that low vegetation stays light and only tall trees are dark.


### Rasters of a point cloud import

The dialog of **Elevation > Import point cloud...** has a check box or a group for each of the following
rasters; the rest of the dialog is described on the page
[Elevation Grids and Point Clouds](elevation_import.md).
All of them are made over the extent of the terrain model and attached as templates.
They are named after the map, or after the first point cloud file when the map has not been saved yet:

| In the dialog | File ending | At first |
| --- | --- | --- |
| **Vegetation height (surface minus terrain model, coloured)** | `_vegetation_height.tif` | off |
| **Vegetation base map** | `_vegetation.tif` | off |
| **Feature map** | `_features.tif` | off |
| **Intensity map (first returns)** | `_intensity.tif` | on |
| **Classification map (colour by class)** | `_classes.tif` | off |

Every raster needs the terrain model, and the vegetation height also the surface model.
A model which is needed but not checked in the dialog is made for the rasters and not kept.
A height *above ground* is the height of a return above the terrain model.

#### Vegetation height

The same raster as that of **Elevation > Vegetation height...**, from the two models of this import and
always with the four classes shown above. For other classes or for grey, run the command afterwards.

#### Vegetation base map

A raster of classes of runnability, worked out from the share of the returns which the vegetation
sends back. It has cells of 1 m.

For every cell FOOM counts the returns from the ground (the classes ground and water of the files) and
the returns inside a band of heights above ground, over a square of cells around the cell (the kernel).
The index of the band is the returns in the band less the ground returns, divided by their sum:
-1 where every return comes from the ground, 0 where both are equal, +1 where none comes from the ground.
There are two bands with an index each, *undergrowth* and *vegetation*:

| Field | Meaning | Default |
| --- | --- | --- |
| **Undergrowth from** ... **to** ... **m above ground** | The band of the undergrowth index. | 0.3 to 1.3 m |
| **Kernel** (first) | The side of the square over which the undergrowth is counted, in cells (1 to 25). | 7 |
| **Thresholds** (first, two values) | The undergrowth index from which a cell is *some undergrowth*, and from which *dense undergrowth*. | -0.80, -0.60 |
| **Vegetation from** ... **to** ... **m above ground** | The band of the vegetation index. | 0.3 to 3.0 m |
| **Kernel** (second) | The side of the square over which the vegetation is counted, in cells (1 to 25). | 5 |
| **Thresholds** (second, three values) | The vegetation index from which a cell is *slow*, *walk* and *fight*. | -0.60, -0.30, -0.10 |
| **Show cells without returns in red** | Otherwise these cells are white. | on |

A cell takes the first class of this list which applies:

| Class | Rule | Colour |
| --- | --- | --- |
| No data | The cell has no return. | red, or white |
| Open | No return of the cell is 0.1 m or more above ground. | orange yellow |
| Dense undergrowth | The undergrowth index reaches its first threshold, is not below the vegetation index, and reaches its second threshold. | violet |
| Some undergrowth | As before, but below the second threshold. | light violet |
| Fight | The vegetation index reaches its third threshold. | strong green |
| Walk | The vegetation index reaches its second threshold. | green |
| Slow | The vegetation index reaches its first threshold. | light green |
| Runnable | Everything else: forest whose returns come from above the band, or from the ground. | white |

The classes are a first sketch of the vegetation for the survey, not a finished map:
the right thresholds depend on the forest, the season of the flight and the density of the points.
**Elevation > Vegetation statistics...** helps to find them, see below.

#### Feature map

A grey raster which shows what stands on the ground under the trees.
For every cell FOOM takes the highest return whose height above ground lies inside the band of
**Highest return from** ... **to** ... **m above ground** (each 0 to 10 m, default 0.0 to 2.0 m);
a cell without a return in the band counts as ground.
These heights are then shaded by their slope: level places are white, and the edges of everything which
rises inside the band are dark. Canopy above the band is left out.
A cell without any return is black.
The cells have the **Cell size** of the dialog.

**Legacy mode (the objects on the terrain)** (off at first) puts these heights on the terrain model
before the shading, so that the picture shows the slopes of the ground together with the objects on it.
The terrain is then shown wherever it is known, also in cells without a return.

#### Intensity map

A grey raster of the strength of the returns: for every cell the mean intensity of its first returns.
The greys are spread so that the weakest 2 percent of the cells are black and the strongest 2 percent white.
A cell without a first return is black. Surfaces of different material, such as asphalt, grass and water,
often differ clearly in this picture.
A point cloud whose intensities are all equal gives a picture which is almost white throughout.

#### Classification map

A colour raster of the classes which the points carry in the files: every cell has the colour of the class
with the most returns in it, and of the lower class number when two are equal.

| Class in the file | Colour |
| --- | --- |
| 0, never classified | light grey |
| 1, unclassified | grey |
| 2, ground | brown |
| 3, low vegetation | pale green |
| 4, medium vegetation | green |
| 5, high vegetation | dark green |
| 6, building | red |
| 7 and 18, noise | magenta |
| 9, water | blue |
| 17, bridge deck | orange yellow |
| every other class | dark grey |
| no return | black |

The map shows at a glance how well a point cloud has been classified, and with that which classes
are worth choosing for the terrain and surface models.

The feature map, the intensity map and the classification map are limited to 100 million cells.
For a larger area FOOM asks for a larger cell.


### Vegetation statistics

**Elevation > Vegetation statistics...** finds the thresholds of the vegetation base map from places
where the vegetation is known.

1. Import the terrain grid of the area.
2. Draw sample areas over vegetation which you know from the terrain, with one area symbol per class:
   for example one symbol for runnable forest, one for slow, one for walk and one for fight.
   Several areas of one symbol are one class.
3. Select the sample areas and choose **Elevation > Vegetation statistics...**.
4. Choose the point cloud files of the area.

FOOM works out the vegetation index and the undergrowth index as for the vegetation base map,
with its default bands and kernels and cells of 1 m, and reports for every class, named by its symbol:
the number of samples, the number of cells whose centre lies inside them, and the mean and the standard
deviation (in brackets) of each index. A `-` stands for an index which no cell of the class has.

Below the classes stand the **Proposed vegetation thresholds** and **Proposed undergrowth thresholds**:
the values half way between the means of neighbouring classes, so each list has one value fewer than
there are classes. Both lists are worked out from all the selected samples.
Select the samples for one question at a time: four classes of runnability for the three vegetation
thresholds of the base map, or three classes of undergrowth (none, some, dense) for its two undergrowth
thresholds. Type the values into the dialog of the next point cloud import.
A large standard deviation, or means which lie close together, say that the index does not tell
the classes apart.

**Save CSV...** writes the table as a text file with semicolons: the line
`class;samples;cells;vegetation_mean;vegetation_sd;undergrowth_mean;undergrowth_sd` and a line per class,
then an empty line, the line `threshold;number;value` and a line per proposed threshold.

The command needs a terrain grid and at least one selected area object;
otherwise it says *Select one or more area objects as samples, one area symbol per class.*
Of an area with holes only the outer boundary counts.
The points are taken at the coordinates which the files give, so the files must be in the coordinate
reference system of the map.
The map is not changed, and there is nothing to undo.
