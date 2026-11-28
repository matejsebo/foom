---
title: Elevation Wizard
keywords: Elevation, Wizard, DEM, LiDAR, Point cloud, Contours, Hill shading
parent: Elevation
last_modified_date: 28 November 2026
nav_order: 0.2
---

**Elevation > Elevation wizard...** goes in one run from elevation files to a base map:
it imports elevation grids or point clouds, writes the chosen rasters, attaches them as templates
and draws contours and features into the map.
Every step is one of the single commands of the **Elevation** menu with the same settings,
so the result is the same as when the commands are used one after the other.

The wizard has up to ten pages. A page for the settings of a product is shown only when the product is chosen.
Nothing is read into the map or written before **Finish** on the last page.

Save a new map before running the wizard: the files are written beside the map and named after it.
For the georeferencing which the map needs and for the units of the data,
see [Elevation grids and point clouds](elevation_import.md).


### The pages

| Page | Shown |
|------|-------|
| *Source* | always |
| *Settings* | always |
| *Products* | always |
| *Contours* | when **Contours** is chosen |
| *Hill shading* | when **Hill shading** is chosen |
| *Slope gradient* | when **Slope gradient** is chosen |
| *Hypsometric map* | when **Hypsometric map** is chosen |
| *Extract features* | when **Extract features: knolls, small depressions, trees** is chosen |
| *Point-cloud products* | for point clouds, when the vegetation height, the vegetation base map or the feature map is chosen |
| *Output* | always |


### Source

Choose the kind of data:

- **Elevation grid (GeoTIFF, ESRI ASCII grid, XYZ, SRTM HGT, OCD DEM...); several are merged**:
  every file which **Import elevation data...** opens.
  Several grids become one terrain grid; they must have the same cell size,
  and where they overlap a file lower in the list wins.
- **Point cloud (LAS, LAZ)**: one or more `.las` or `.laz` files.
  This choice is greyed when FOOM was built without support for point clouds.

**Add files...** adds files to the list, **Remove** takes the selected ones out.
Changing the kind of data empties the list. **Next** needs at least one file.


### Settings

For grids, the page has the **Units** of the heights, which apply to every file:
**Heights in feet: convert to metres**, **Heights in millimetres: convert to metres**
and **Shift values below sea level**, with the meaning they have in **Import elevation data...**.
Below them it reports the first file: its cells and cell size, the eastings and northings it covers
and its lowest and highest height, and how many more grids will be merged after it.
**Next** needs a first file which can be read as a grid.

For point clouds, the page has the **Gridding**:

- **Analyse** reads the files again and reports the number of points, their extent,
  the density in points per square metre, the heights and the coordinate reference system.
  The report is also made when the page opens.
- **Cell size**: 0.1 to 100 m; 1 m at first.
- **Terrain model (DTM), from:** and **Surface model (DSM), from:**
  with the classes and returns of each model, the same choice which **Import point cloud...** offers.

**Next** needs files which the analysis could read.


### Products

| Product | Grids | Point clouds |
|---------|-------|--------------|
| **Contours** | ticked | ticked |
| **Hill shading** | ticked | ticked |
| **Slope gradient** | ticked | ticked |
| **Hypsometric map** | not ticked | not ticked |
| **Extract features: knolls, small depressions, trees** | not ticked | not ticked |
| **Vegetation height** | not offered | ticked |
| **Vegetation base map** | not offered | ticked |
| **Feature map** | not offered | not ticked |
| **Intensity map** | not offered | ticked |
| **Classification map** | not offered | not ticked |

The ticks are set again when the kind of data is changed on the first page.
With nothing ticked, the wizard only imports the elevation data.


### Contours

The page has the two sets of [Contours](elevation_contours.md), **Unsmoothed set** (on at first) and
**Smoothed set** (off at first), each with its **Smallest interval** (for the smoothed set **Form line interval**),
**Main interval**, **Index interval** and **Separate depression symbols**,
and for the smoothed set **Convert to curves**. The intervals are chosen from lists, in metres.
The wizard draws the whole range of heights of the grid; a lowest and a highest level can only be given
in **Elevation > Contours...**.


### Hill shading

**Method** (*Slope shading*, *Oblique light*, *Slope shading and oblique light*), **Multi-directional**,
**Azimuth**, **Sun elevation**, **Exaggeration**, **Cell size**, **Bicubic resampling** and
**Gradient on cell corners (legacy mode)**. A **Cell size** of *The grid's* keeps the cells of the terrain grid.
The settings are those of **Elevation > Hill shading...**, see [Relief rasters](elevation_relief.md).


### Slope gradient

**Continuous** or **Black and white**, the **Threshold** in degrees, the **Cell size** and
**Gradient on cell corners (legacy mode)**: the settings of **Elevation > Slope gradient...**,
see [Relief rasters](elevation_relief.md).

**Extract cliffs from black pixels** also draws cliffs where the slope is steeper than the threshold of this page,
with the **Minimum area** of the cliffs drawn as areas and the **Minimum length** of the narrow cliffs
drawn as lines, both in pixels. See [Extract features](elevation_features.md).


### Hypsometric map

The **Ramp** of colours, the **Interval** in metres (used by the ramp *Greyscale interval* only)
and **White at elevation 0**, see [Relief rasters](elevation_relief.md).


### Extract features

**Knolls (symbol 109)** with their **Minimum height**, **Small depressions (symbol 111)** with their
**Minimum depth**, and, for point clouds only, **Trees (symbol 418), from the surface model** with the
**Minimum tree height**, all in metres. See [Extract features](elevation_features.md).


### Point-cloud products

The page shows a box for each chosen product:

- **Vegetation height**: **Coloured classes (four)** or **Greyscale**; for grey, the **Grey mapping**
  (*Linear*, *Quadratic negative*, *Quadratic positive*) and the height which is **Black at**.
- **Vegetation base map**: the height bands **Undergrowth from, to** and **Vegetation from, to** in metres
  above the ground, the **Undergrowth kernel** and **Vegetation kernel** in cells, the
  **Undergrowth thresholds** and **Vegetation thresholds**, and **Show area with no data in red**.
- **Feature map**: the **Height band from, to** in metres above the ground and
  **Legacy mode (the objects on the terrain)**.

The products and their settings are described in [Vegetation and point cloud rasters](elevation_vegetation.md).
The intensity map and the classification map have no settings.


### Output

The page names the folder into which the files are written: the folder of the map,
or the folder of the first input file while the map has not been saved.
**Attach rasters as templates** (on at first) adds every raster to the map as a template;
without it the files are only written.
Below it the page lists what will be made.

**Finish** runs the wizard. A window shows the progress while a point cloud is gridded;
its **Cancel** stops the run, removes the files written so far and leaves the map as it was.


### What the wizard produces

In this order:

1. The grids.
   A single grid file becomes the map's terrain grid as with **Import elevation data...**.
   Several files, or a file with a unit option, are written as one grid `<map>_terrain.tif`.
   A point cloud gives `<map>_DTM.tif` and `<map>_DSM.tif`, the map's terrain and surface grid.
   The surface model is also made when it is not ticked but the vegetation height or trees are chosen.
2. The rasters of the point cloud: `<map>_vegetation.tif`, `<map>_features.tif`, `<map>_intensity.tif`,
   `<map>_classes.tif` and `<map>_vegetation_height.tif`.
3. The rasters of the terrain grid: `<map>_hillshade.tif`, `<map>_slope.tif` and `<map>_hypsometric.tif`.
4. The objects: the contours of the chosen sets, then knolls, depressions, cliffs and trees.
   They are added to the current map part and selected.

All objects are one step of **Edit > Undo**. The grids, the files and the templates are not undone.
A raster which is written again under the same name takes the place of its template.
When templates were attached, the template window is opened and hidden templates are shown again.
The status bar reports the number of files written and of contour lines and features added.

When a step fails, the wizard stops with its message; what earlier steps have written stays.

The same run can be started without the window as a step of a job file, see [Job runner](job_runner.md).
