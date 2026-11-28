---
title: Elevation Grids and Point Clouds
keywords: Elevation, DEM, DTM, DSM, LiDAR, Point cloud, LAS, LAZ, GeoTIFF
parent: Elevation
last_modified_date: 28 November 2026
nav_order: 0.1
---

A map can have up to three elevation grids: a *terrain* grid (the ground, DTM), a *surface* grid
(the top of vegetation and buildings, DSM) and a *canopy* grid (heights above the ground).
The commands of the **Elevation** menu make contours, relief rasters, profiles and objects from them.
A grid is read from a raster file with **Elevation > Import elevation data...**,
or computed from the points of a laser scan with **Elevation > Import point cloud...**.
The [elevation wizard](elevation_wizard.md) does the import and the products in one run.

The grids are not map objects. Importing, replacing or closing a grid marks the map as changed,
but it is no step of **Edit > Undo**.


### Where the grids are kept

A grid stays in a file of its own. The map file holds the path of each grid:
relative to the map file when the grid lies in the map's folder or below it, absolute otherwise.
A map and its grids can therefore be moved together when they are kept in one folder.
A grid is read when a command first needs it; when its file cannot be opened then,
the command says so and names the file.

The grids which FOOM writes itself (a converted grid, the models of a point cloud, the results of the
[grid utilities](elevation_grids.md)) are GeoTIFF files beside the map, named after the map,
such as `birch_hill_terrain.tif` for the map `birch_hill.foom`.
While the map has not been saved yet, they are written beside the imported file and named after it,
so it is better to save a new map before importing.

One more grid can be stored inside the map file for course setting,
see **Embed grid for course setting...** in the [grid utilities](elevation_grids.md).


### What the map needs

A grid is placed by the map's [georeferencing](georeferencing.md).
A grid in another coordinate reference system than the map's is transformed into the map's system
every time it is read. A grid file which names no system is taken to be in the map's projected coordinates.
A map without a coordinate reference system takes the coordinates of the grid as its own projected
coordinates, so the reference point of the map decides where the grid lies.

A raster file must be north up (not rotated), have square cells and carry its position.
The first band holds the heights; cells with the file's no-data value are *void*.


### Units

Grids are kept in metres, in the plane and in the height.

- A file in a projected system which counts in feet is read in the same projection in metres.
- Heights are turned into metres when the file says that they are feet
  (the unit of its band, or its vertical system).
  When the file does not say so, tick **Heights are in feet; convert to metres** in the import dialog.
- In a map whose own system counts in feet, the grids are in metres all the same and lie where they belong.
  A file which names no system is then taken to be in the map's system, in feet.
- A point cloud in a system which counts in feet is read in metres, coordinates and heights.
  **Analyse** reports it: *The files are in feet; their coordinates and heights are read in metres.*


### Import elevation data

**Elevation > Import elevation data...** first asks for the file. The file dialog lists GeoTIFF (`.tif`, `.tiff`),
ESRI ASCII grids (`.asc`), XYZ grids (`.xyz`), `.hgt`, `.img`, `.vrt` and `.dem` files,
OCD grids (`.ocdDem`) and OCD DEMs for course setting (`.ocdCsDem`);
with *All files*, every raster which [GDAL](gdal.md) reads can be chosen.

The dialog *Import elevation data* then asks:

- **Grid**: which grid of the map the file becomes: *Terrain (DTM)*, *Surface (DSM)* or *Canopy height*.
  A grid of that kind which the map has already is replaced.
- **Heights are in feet; convert to metres**: multiplies the heights by 0.3048.
  It is not applied a second time to a file which says itself that its heights are feet.
- **Heights are in millimetres; convert to metres**: divides the heights by 1000.
- **Shift values below sea level**: when the lowest height is negative,
  the whole grid is raised so that its lowest height is 0.

The status bar then shows the file and its lowest and highest height.

Without one of the three options the map refers to the chosen file itself.
With an option, the converted grid is saved beside the map as `<map>_terrain.tif`, `<map>_surface.tif`
or `<map>_canopy.tif`, and the map refers to that file, so that the grid is read again as it was imported.
The same happens for a file without a system in a map which counts in feet. The chosen file is not changed.

Most commands of the menu work on the terrain grid and ask to import elevation data first when there is none.


### Import point cloud

**Elevation > Import point cloud...** is in the menu only when FOOM was built with support for point clouds.
It takes one or more `.las` or `.laz` files and computes a terrain model and a surface model from their points.
The models are written as `<map>_DTM.tif` and `<map>_DSM.tif` and become the map's terrain and surface grid.

FOOM does not classify points. The models are made from the classes which the files give their points:
a cloud whose points are all unclassified has no ground points and gives no terrain model with the default choice.

The dialog *Import point cloud* shows the **Files** and has these fields:

- **Analyse** reads the files and reports the number of points, their extent, the density in points per
  square metre with the mean spacing, the lowest and highest height, the number of points per class
  and the coordinate reference system. For files which name no system it says *none, taken as the map's*.
- **Cell size**: the size of the grid cells, 0.1 to 100 m; 1 m at first.
  A cell much smaller than the spacing of the points leaves many cells to be filled in.
- **Terrain model (DTM), from:** and **Surface model (DSM), from:** switch each model on,
  and choose the points which go into it by class and by return.

The classes are ticked in ten boxes:

| Box | Classes of the file |
|-----|---------------------|
| **Unclassified** | 0 and 1 |
| **Ground** | 2 |
| **Low vegetation** | 3 |
| **Medium vegetation** | 4 |
| **High vegetation** | 5 |
| **Building** | 6 |
| **Low point (noise)** | 7 |
| **Water** | 9 |
| **Overlap points** | 12 |
| **Other** | every other class |

The list below the boxes takes the *First return* of each pulse, the *Last return*, or *All returns*.
At first the terrain model takes **Ground** and **Water**, last returns;
the surface model takes every box but **Low point (noise)**, first returns.
(Class 18, high noise, is left out of the surface model at first although **Other** is ticked.)

The height of a cell is the mean height of the chosen points which fall into it.
A cell without points is filled from the cells around it: up to 50 cells away inside the data,
and up to 10 cells beyond its outer edge. Cells farther from any point stay void.
The grid covers the extent of the points, rounded outwards to whole cells.

The rest of the dialog chooses rasters which are made from the cloud together with the models:
the vegetation height, the vegetation base map, the feature map, the intensity map and the classification map.
They are described in [Vegetation and point cloud rasters](elevation_vegetation.md).
**OK** is available when at least one model or raster is chosen.
A model which is not ticked but needed for a raster is computed and not kept.

A window shows the progress, such as *Gridding: row of tiles 3 of 10*.
**Cancel** stops the import, removes the files which it has written and leaves the map as it was.
At the end the status bar lists the files written.

Limits: models of up to 400 million cells are computed in memory when they fit into 2 GiB together;
larger ones are written to the disk piece by piece, up to 10,000 million cells.
Beyond that the import asks for a larger cell.
The other commands of the menu read a grid whole into memory, which sets the practical limit:
for a very large area choose a larger cell.


### Elevation information

**Elevation > Elevation information...** shows for the terrain grid: its file, the number of cells and
the cell size, the range of eastings and northings which it covers (in metres), the lowest and the highest
height, and the number of void cells.


### Show grid frame

**Elevation > Show grid frame** draws the outline of every grid of the map over the map and its templates:
a dashed line, dark cyan for the terrain grid, green for the surface grid and orange for the canopy grid.
For a grid in another coordinate reference system than the map's, the outline is the area which the file
covers, which is then not a rectangle on the map.
The frame is a setting of the window: it is not saved with the map and is not printed or exported.
With no grid in the map the status bar says *The map has no elevation grid.*
The grid embedded for course setting has no frame.


### Close elevation grids

**Elevation > Close elevation grids** asks, and then removes every grid from the map.
The files stay where they are. A grid embedded for course setting is kept;
it has its own command, **Remove embedded grid**.


### Further pages

- [Elevation wizard](elevation_wizard.md): import and products in one run.
- [Contours](elevation_contours.md) and [Profile](elevation_profile.md).
- [Grid utilities](elevation_grids.md): export, merge, crop, smooth, canopy height, the embedded grid.
- [Relief rasters](elevation_relief.md): hill shading, slope gradient, hypsometric map.
- [Vegetation and point cloud rasters](elevation_vegetation.md) and [Extract features](elevation_features.md).

The same operations can be run without the window from a job file, see [Job runner](job_runner.md).
