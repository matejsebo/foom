---
title: Grid Utilities
keywords: Elevation, Grid, Export, Merge, Crop, Smooth, Canopy, Embedded grid, Course setting
parent: Elevation
last_modified_date: 28 November 2026
nav_order: 0.4
---

The **Elevation** menu has commands which work on the elevation grids of the map themselves:
they export the terrain grid, merge, crop and smooth it, compute the canopy heights,
and store a grid inside the map file for course setting.
How a map gets its grids is described in [Elevation grids and point clouds](elevation_import.md).

| Command | What it does |
|---------|--------------|
| **Export grid...** | Saves the terrain grid in another format. |
| **Merge elevation grids...** | Adds grid files to the terrain grid. |
| **Surface less terrain** | Makes the canopy grid from the surface and the terrain grid. |
| **Crop elevation grid...** | Cuts the terrain grid down to a box. |
| **Smooth elevation grid...** | Smooths the terrain grid. |
| **Embed grid for course setting...** | Stores the terrain grid in the map file. |
| **Remove embedded grid** | Removes the stored grid. |


### What the commands have in common

**Merge elevation grids...**, **Surface less terrain**, **Crop elevation grid...** and
**Smooth elevation grid...** write their result as a new GeoTIFF file beside the map:
`<map>_terrain.tif`, or `<map>_canopy.tif` for the canopy heights
(beside the grid, and named after it, while the map has not been saved).
The map then refers to the new file. The file which the grid was read from is not changed,
but a result of an earlier command with the same name is overwritten.

None of these commands is a step of **Edit > Undo**; the map is marked as changed.
To go back, import the original file again with **Elevation > Import elevation data...**.
When a command fails, it says why and the map keeps the grid it had.


### Export grid

**Elevation > Export grid...** saves the terrain grid under a name and in a format of your choice.
The file dialog proposes `<map>_dtm.tif`. The file types are:

| File type | Content |
|-----------|---------|
| *GeoTIFF* (`.tif`) | Heights as 32-bit numbers, compressed, with the coordinate reference system. |
| *ESRI ASCII grid* (`.asc`) | Text, heights with three decimals; void cells are -9999. |
| *XYZ grid* (`.xyz`) | Text, one line per cell with the easting and northing of its centre and its height; void cells are left out. |
| *OCD grid* (`.ocdDem`) | Heights and coordinates in centimetres. |
| *OCD DEM for course setting* (`.ocdCsDem`) | The compact grid which an OCD file can hold for course setting. |
| *ESRI ASCII grid, tiles of 1001 by 1001 points* (`.asc`) | The grid cut into several ESRI ASCII grids. |

Only the GeoTIFF names the coordinate reference system. The other formats hold plain coordinates,
in metres in the map's projected system.

With the tiles, the grid is cut from its north-west corner into pieces of at most 1001 by 1001 cells.
Neighbouring tiles share their row or column of cells at the edge, so with cells of 1 m a new tile
starts every 1000 m.
The files are named after the chosen name with the row and the column of the tile, counted from 0:
for `alder_bank.asc` they are `alder_bank_0_0.asc`, `alder_bank_0_1.asc` and so on.
A file with the chosen name itself is not written. The status bar reports the number of tiles.

Exporting does not change the map.


### Merge elevation grids

**Elevation > Merge elevation grids...** asks for one or more grid files, of the formats which
**Import elevation data...** reads, and merges them with the terrain grid into one grid which covers them all.
Without a terrain grid, the files are merged with each other.

- All grids must have the same cell size. Otherwise FOOM says *The grids have different cell sizes*.
- The cells of the result are those of the terrain grid (of the first file when there is none), continued outwards.
- Where grids overlap, the grid chosen later wins, and the files win over the terrain grid.
  A void cell never replaces a height.
- Cells which no grid covers are void.

The files are read in the map's coordinate reference system, as an imported grid is.
The command has no unit options: for files whose heights need converting,
use the [elevation wizard](elevation_wizard.md), which merges several files with the unit options.


### Surface less terrain

**Elevation > Surface less terrain** needs a surface grid and a terrain grid, as the import of a point cloud
makes them. It subtracts the terrain from the surface where the two overlap and makes the result
the map's canopy grid, `<map>_canopy.tif`: the height of vegetation and buildings above the ground.
The result has the cells of the surface grid; a cell is void where either grid is.
There is no dialog; the status bar names the file.

The canopy grid is used by **Elevation > Vegetation height...**,
see [Vegetation and point cloud rasters](elevation_vegetation.md).


### Crop elevation grid

**Elevation > Crop elevation grid...** keeps the part of the terrain grid inside a box.
The dialog asks for **West**, **South**, **East** and **North** in metres, in the projected coordinates
of the map, and starts with the extent of the grid.
Every cell which the box touches is kept, so the result can be up to a cell larger than the box on each side.
A box which lies outside the grid is refused: *The box lies outside the elevation grid.*

Cropping before making contours or rasters limits them to the area of interest and makes them faster.


### Smooth elevation grid

**Elevation > Smooth elevation grid...** asks for **Radius (passes)**, 1 to 10.
Each pass replaces every cell by a weighted mean of itself and its eight neighbours,
so more passes smooth more widely.
The cells at the edge of the grid, and cells beside a void cell, keep their height.

Contours and rasters made afterwards come from the smoothed grid.
The smoothed set of [Contours](elevation_contours.md) smooths a copy of the grid by itself;
it does not need this command.


### Embed grid for course setting

A map which is given to a course setter usually travels without its grid files.
**Elevation > Embed grid for course setting...** stores a copy of the terrain grid in the map file itself,
so that the [route analysis](route_analysis.md) still has the heights of the terrain for its climbs.

The command asks for the **Cell size (m)**. It proposes the cell size of the terrain grid, and at least 2 m;
it can be raised to 100 m, and it cannot be smaller than that of the terrain grid.
A larger cell makes the map file smaller. The status bar then gives the size of the embedded grid.

- The heights are stored in steps of 0.1 m, up to 6553.4 m above the lowest whole metre of the grid.
- The route analysis uses the map's terrain grid when its file can be read, and the embedded grid otherwise.
- **Elevation > Close elevation grids** keeps the embedded grid.
- The other commands of the **Elevation** menu do not use it, and **Show grid frame** does not draw it.
- Embedding again replaces the grid which was embedded before.
  The embedded grid does not follow later changes of the terrain grid.
- Saved as an OCD file, the grid is kept in version 2018 only; other versions give a warning and leave it out.
  An OCD file which holds such a grid is opened with it. See [File formats](file_formats.md).

**Elevation > Remove embedded grid** asks, and then removes the grid from the map file.

Embedding and removing are no steps of **Edit > Undo**.
