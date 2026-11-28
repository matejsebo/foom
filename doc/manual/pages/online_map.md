---
title: Online Map and Geoviewer
keywords: Templates, Online map, Background map, Download, Geoviewer, GeoTIFF
parent: Templates and Data
last_modified_date: 28 November 2026
nav_order: 0.51
---

**Templates > Online map...** opens a window which shows the surroundings of the map as a
[map service](map_services.md) draws them, and saves an area of it as a background map:
a GeoTIFF file which is added to the map as a [template](templates.md).
It is the short way to aerial photographs or a hill shading under a map.

The map must be georeferenced with a projected coordinate system (see [Georeferencing](georeferencing.md));
otherwise the command is disabled and its tool tip says why.
Opening the window fetches the first picture from the service at once.

**Tools > Open geoviewer**, described at the end of this page, opens a web page with photographs
of a place of the map in the web browser.


### The window

The window starts on the area of the map's objects with a margin around it, at least 1 km across,
and draws the outline of that area in red. For a map without objects it shows 2 km around the reference point
of the georeferencing. The picture is in the map's coordinate system.

- Drag the picture to move it. Turn the mouse wheel to zoom about the pointer.
  After each change the picture is fetched again; meanwhile *Loading the map...* is shown.
- **Service** chooses the service. The choice is remembered for the next time.
- The credit of the service stands at the lower right of the picture.
- When the service has nothing for the place, or the server does not answer, its message stands in the
  middle of the picture.
- **Open in web viewer** opens the geoviewer at the centre of the picture, looking north.
- **Close** closes the window. When a background map was added, the template setup window is shown.

The list of services holds these, and after them the services of the list in
[Add map service](map_services.md) whose names are not among them:

| Service | What it shows | Download |
| --- | --- | --- |
| USGS Imagery | aerial photographs of The National Map, as tiles to zoom level 16 | yes |
| USGS Topo | the topographic map of The National Map, as tiles to zoom level 16 | yes |
| USGS NAIP imagery | aerial photographs of the National Agriculture Imagery Program, to 0.3 m per pixel | yes |
| USGS 3DEP hillshade | a hill shading from the elevation models of the 3D Elevation Program, to 1 m per pixel | yes |
| USGS 3DEP slope | a slope map from the same elevation models, to 1 m per pixel | yes |
| OpenStreetMap | the map of the OpenStreetMap project | no |
| OpenTopoMap | a topographic map made from OpenStreetMap data | no |

The services of the U.S. Geological Survey cover the United States.


### Load as background map

**Load as background map** saves the area which the window shows and adds it to the map.
What is saved depends on the service.

A service which allows downloads is fetched again for the file, at a resolution of its own:

1. FOOM states the size of the area shown in metres and asks for the resolution in metres per pixel.
   It proposes 1 m, or a coarser value, to a tenth of a metre, with which no side of the picture
   exceeds 20000 pixels. The value can be made coarser, up to 1000 m, but not finer than the proposal;
   for a finer picture of a smaller area use **Download extent...** of [Add map service](map_services.md).
2. It asks for the file. The proposal is the name of the map followed by `_online_` and the first free number,
   as a `.tif` file beside the map; for a map which was never saved, in the documents folder.
3. The area is downloaded, with a progress window which has **Cancel**.

A service which does not allow downloads (OpenStreetMap and OpenTopoMap) gives only the picture as it is
shown: FOOM says so, states the picture's metres per pixel and asks whether to keep it. Zoom in first for
more detail. The credit of the service is written into the lower right corner of such a picture.

In both cases the result is a GeoTIFF in the map's coordinate system, added as a georeferenced template
at the place which the window showed. The window stays open, so that another area or another service can be
loaded as well. A file which is written again under the same name takes the place of its template.

Adding the template is not a step of **Edit > Undo**. Remove it in the template setup window, as any template.

For a service which follows the map window while drawing, or for a download of a typed box of coordinates,
use [Add map service](map_services.md) instead.


### The geoviewer

**Tools > Open geoviewer** is a tool; it is also on the *View* toolbar. It needs a georeferenced map.

- Click a place of the map: the web viewer opens at that place, looking north.
- Drag: the web viewer opens at the start of the drag, looking towards its end.
- The Esc key ends the tool.

The page opens in the web browser of the system. Its address is the **Geoviewer URL** on the page **GDAL/OGR**
of **File > Settings...**, under **Templates**. In the address, `{latitude}` and `{longitude}` are replaced by
the place in degrees and `{direction}` by the direction in whole degrees from true north, from 0 to 359.
An address without these words is opened as it is. **Default** puts back the address which ships with FOOM;
it opens Google Street View.
