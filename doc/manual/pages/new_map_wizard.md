---
title: New Map Wizard
keywords: New map, Wizard, Georeferencing, OpenStreetMap, Elevation, USGS 3DEP
last_modified_date: 28 November 2026
nav_order: 0.12
---

**File > New map wizard...** makes a new map of an area which is chosen on a background map.
The new map is georeferenced, holds the OpenStreetMap data of the area drawn with the symbols of the chosen
symbol set, and can have a map service as a template and the terrain of the area as an elevation grid.
The wizard saves the map and opens it.

The command is there when FOOM is built with [GDAL](gdal.md).
The wizard needs a connection to the internet for the background map and the downloads; data which were
downloaded before can be opened from files instead. **File > New** makes an empty map without any of this,
see [Starting a New Map](new_map.md).


### The order of work

1. The dialog of **File > New** comes first: choose the scale and the symbol set there
   (see [Starting a New Map](new_map.md)).
   When the scale differs from the scale of the symbol set, the symbols are scaled to the chosen scale.
2. **Area**: the box which the map covers.
3. **Georeferencing**: the coordinate reference system and the declination.
4. **Data**: where the OpenStreetMap data and the elevation come from.
5. **Run**: the file of the map. **Finish** does the work.

Nothing is downloaded or written before **Finish**, apart from the pictures of the background map
and a look-up of the declination.


### Area

**Background map** chooses what the page shows under the box: *No background map*, or one of the services
of the list in [Add map service](map_services.md).

- Drag with the left mouse button to draw the box.
- Drag with the right mouse button to move the picture, and turn the wheel to zoom.
- **S**, **W**, **N** and **E** hold the bounds of the box as latitude and longitude in degrees.
  Typing a bound moves the box and the picture.

Under the bounds the page gives the area of the box in square kilometres. A box of more than 25 square
kilometres is allowed, but its OpenStreetMap data cannot be downloaded by the wizard and must come from a file.
The box and the background map of the last run are offered again.


### Georeferencing

The reference point of the map is the centre of the box. It lies at the origin of the map's paper coordinates.

- The first choice is the UTM zone in which the centre of the box lies, with its EPSG code.
- **Other coordinate reference system** takes an EPSG code written as `EPSG:32613`, or a PROJ specification.
- **Declination** is the angle from true north to magnetic north in degrees. **Look up online** asks a
  geomagnetic model for the value at the centre of the box today. When that fails, the value stays as typed.
- **Rotate the map to magnetic north** is checked at first: the map's north is magnetic north by the
  declination. Unchecked, grid north is up, and the declination of the page is not used.

See [Georeferencing](georeferencing.md) for these terms and for changing them later.


### Data

#### OpenStreetMap

- *Download from* and the address of the Overpass server: the wizard asks that server for everything
  OpenStreetMap has in the box and saves the answer beside the map, as a file with the name of the map and
  the ending `.osm`. This choice is disabled for a box of more than 25 square kilometres.
  When the server is busy, the request is made once more after half a minute; after that the wizard says so,
  and the data can be downloaded by other means and opened as a file.
- **Open a downloaded file** takes an `.osm` or `.pbf` file.

The data are clipped to the box and get the map's symbols by the rule table for OpenStreetMap and the symbol
set (see [Rule tables](rule_tables.md)). For a symbol set without such a table the objects keep the default
symbols of the import, and the wizard says so.

The check box below, *Add ... as a template* with the name of the background map of the first page,
adds that [map service](map_services.md) to the new map as a template.

#### Elevation

**Elevation (optional)** takes a file with the terrain of the area:

- an elevation grid, in any format which **Elevation > Import elevation data...** reads. It is brought into
  the map's coordinate system, cut to the area of the box and saved beside the map as `<map>_terrain.tif`;
- a point cloud (`.las` or `.laz`). A terrain model and a surface model are made of it and saved as
  `<map>_DTM.tif` and `<map>_DSM.tif`.

**Download the terrain from USGS 3DEP (United States)** fetches the bare earth elevation model of the
3D Elevation Program of the U.S. Geological Survey for the box, in place of a file. It is offered when the
centre of the box lies in the United States. The line under it says how many cells would be fetched.
One request holds at most 8000 cells on a side; for a larger box the line names the cell size which fits.

**Cell size for a point cloud or a download** is the size of a cell of the grid, from 0.25 to 100 m,
1 m at first. It is not used for a grid file.

The grids become the elevation data of the map, see [Importing elevation data](elevation_import.md).
The wizard draws no contours; make them afterwards with [Contours](elevation_contours.md).


### Run

**Save the map as** is the file of the new map, a `.foom` file. The wizard asks before it replaces a file.
The downloaded data and the grids are saved in the same folder, under the name of the map.

**Finish** then works in this order:

1. The elevation file is read, or the terrain is downloaded.
   A file which cannot be read, or which does not overlap the box, stops the run before anything else
   is downloaded. A grid which covers only part of the box is kept, with a warning.
   A box which is too large for one request of the terrain at the chosen cell size stops the run as well.
   A download of the terrain which fails does not stop the run: the map is made without elevation data,
   with a warning.
2. The OpenStreetMap data are downloaded, unless a file was chosen, and imported.
3. The map service is added as a template.
4. The map is saved and opened.

When a step fails, the wizard shows the message and stays on the page, so that a choice can be changed
on an earlier page and the run started again.


### What the new map holds

- the colours and symbols of the symbol set, at the chosen scale;
- the georeferencing of the second page, with the centre of the box as reference point;
- the objects of the OpenStreetMap data inside the box;
- the map service as a visible template, when it was asked for;
- the terrain grid, and for a point cloud the surface grid too, as its elevation data.

The history of **Edit > Undo** of the new map is empty.
The same map can be made without the windows by the `new-map` step of the [job runner](job_runner.md).
