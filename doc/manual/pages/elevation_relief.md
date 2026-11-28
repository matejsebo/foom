---
title: Hill Shading, Slope Gradient and Hypsometric Map
keywords: Elevation, Hill shading, Slope, Hypsometric, Relief, GeoTIFF, Template
parent: Elevation
last_modified_date: 28 November 2026
nav_order: 0.6
---

Three commands of the **Elevation** menu turn the map's terrain grid into a picture of the relief:
**Elevation > Hill shading...**, **Elevation > Slope gradient...** and **Elevation > Hypsometric map...**.
Each writes a GeoTIFF file and, when asked, puts it under the map as a template.
The pictures are aids for drawing: they show the forms of the ground, the steep places and the heights
before any contour is drawn.

All three need a terrain grid (see [Elevation Grids and Point Clouds](elevation_import.md)).
Without one FOOM asks to import elevation data first.
The [elevation wizard](elevation_wizard.md) makes the same rasters in one run with the import,
and the [job runner](job_runner.md) has the step `hill-shade`.
The rasters of vegetation and of point clouds are on the page
[Vegetation and Point Cloud Rasters](elevation_vegetation.md).


### The file and the template

The file is written beside the map file and named after it, with an ending which tells the raster:
for a map file named `alder_bank` these are `alder_bank_hillshade.tif`, `alder_bank_slope.tif` and
`alder_bank_hypsometric.tif`. When the map has not been saved yet, the file is written beside the
terrain grid's file and named after that file.
The file is a compressed GeoTIFF which carries its position and, when the grid has one, its coordinate
reference system. Hill shading and slope
gradient have one grey channel, the hypsometric map has three colour channels.
A cell without a height is black.

Every dialog has **Attach as template**, which is checked at first. With it, the file becomes a template
directly under the map, above the other templates in the background.
When the map is georeferenced and the file names its coordinate reference system, the template is
georeferenced; otherwise it is placed by the extent of the grid.
**View > Hide all templates** is switched off and the template setup window opens,
where the template can be hidden, made transparent or closed like every other
[template](templates.md).
Without **Attach as template** only the file is written, and the status bar says where.

A second run of a command writes the same file again, and its template takes the place of the earlier one.
To keep two variants, copy the first file under another name before the second run and open the copy
as a template.

Writing the file and attaching the template are not steps of **Edit > Undo**.
Close the template in the template setup window; the file stays on the disk.
The dialogs start with their defaults every time.


### Hill shading

**Elevation > Hill shading...** shades the ground as if light fell on it.

**Method** has three choices:

- *Slope shading*: flat ground is white, and the ground is the darker the steeper it is, whichever way
  it faces.
- *Oblique light* (the default): the light comes from one side, so that slopes which face the light are
  light and slopes which face away are dark. Flat ground is a light grey.
- *Oblique light and slope shading*: the two multiplied, darker on all steep ground.

| Field | Meaning | Range | Default |
| --- | --- | --- | --- |
| **Multi-directional light** | Four lights from the south-west, the west, the north-west and the north in place of one. Each slope is lit mostly by the lights which strike it from the side, so that forms of every direction show. | | on |
| **Light azimuth** | The direction from which the single light comes, in degrees clockwise from north. Not used with **Multi-directional light**. | 0 to 360 | 315 (north-west) |
| **Sun elevation** | The height of the light above the horizon, in degrees. | 1 to 90 | 45 |
| **Vertical exaggeration** | The factor by which the heights are multiplied before the shading. A larger factor brings out gentle relief. | 1.0 to 10.0 | 4.0 |
| **Cell size** | The size of a pixel of the picture, in metres on the ground. | 0.01 to 1000 | the grid's cell size |
| **Bicubic resampling** | How the grid is brought to another cell size: with a smooth curve through the neighbouring cells when checked, by straight interpolation between them when not. | | on |
| **Gradient on cell corners (legacy mode)** | Where the slope is measured, see below. | | on |

**Multi-directional light**, **Light azimuth** and **Sun elevation** are greyed with *Slope shading*,
which has no light.
**Bicubic resampling** matters only when **Cell size** is not the grid's cell size.
A smaller cell size gives a smoother picture, but no detail which the grid does not hold.

With **Gradient on cell corners (legacy mode)** the slope is measured where four cells of the grid meet,
from these four cells. The picture then has one pixel for every such corner: one column and one row fewer
than the grid, and an extent which is half a cell smaller on every side.
A corner which touches a cell without a height is black. A grid of fewer than two cells each way
gives the message *The grid is too small*.
Without the option the slope is measured at the centre of every cell from its eight neighbours;
the picture has the cells and the extent of the grid.


### Slope gradient

**Elevation > Slope gradient...** shows how steep the ground is, without light and shadow.

- **Continuous: from white to dark grey at the threshold and above** (the default):
  flat ground is white, the grey darkens evenly with the slope angle, and ground at the threshold and
  steeper is one dark grey.
- **Black and white: white below the threshold, black above**: two tones only.
  Ground at the threshold and steeper is black. This form shows cliffs and impassable slopes at a glance.

| Field | Meaning | Range | Default |
| --- | --- | --- | --- |
| **Threshold** | The slope angle in degrees, measured from the horizontal. | 1 to 90 | 45 |
| **Cell size** | The size of a pixel, in metres on the ground. For another cell size than the grid's, the grid is interpolated first. | 0.01 to 1000 | the grid's cell size |
| **Gradient on cell corners (legacy mode)** | As for hill shading. | | on |

The slope is taken from the grid as it is. A grid with noise gives a speckled picture; smooth the grid
first (see [Grid Utilities](elevation_grids.md)).
Cliffs as map objects come from **Elevation > Extract features...**,
see [Extracting Features](elevation_features.md).


### Hypsometric map

**Elevation > Hypsometric map...** colours the ground by its height.
The picture has one pixel for every cell of the terrain grid.
The colours run evenly from the lowest cell of the grid to its highest cell.

**Colours** offers these ramps. Their names read from high to low:

| Ramp | From the lowest to the highest ground |
| --- | --- |
| *Brown-yellow-green* (the default) | green, light green, yellow, orange, brown |
| *Brown-yellow* | pale yellow to brown |
| *Red-yellow-green* | green through pale yellow to red |
| *Red-yellow-blue* | blue through pale yellow to red |
| *Red-green-blue* | blue, cyan, green, yellow, red |
| *Red-yellow* | pale yellow to red |
| *Greyscale* | black to white |
| *Greyscale interval* | one grey for every band of heights, see **Interval** |
| *Viridis (colour-blind safe)* | dark violet through blue and green to yellow, evenly lighter upwards |

**Interval** (1 to 10000 m, default 100 m) is used by *Greyscale interval* only.
The heights are cut into bands of this many metres, counted from multiples of the interval:
with 25 m the bands are 100 to 125 m, 125 to 150 m and so on.
The lowest band which the grid reaches is black and every band above it is one step lighter.
The highest band is never white.

**White at elevation 0** (off at first) makes every cell whose height is exactly 0 white,
whatever the ramp. This sets apart the sea, or a surrounding which a grid has filled with 0.

Because the colours are spread between the lowest and the highest cell, a single wrong height far above
or below the ground compresses all the other colours.
Crop the grid to the area of the map first (see [Grid Utilities](elevation_grids.md)).
