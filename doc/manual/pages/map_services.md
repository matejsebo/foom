---
title: Map Services
keywords: Templates, Map service, WMS, WMTS, XYZ, Tiles, Online
parent: Templates and Data
last_modified_date: 28 November 2026
nav_order: 0.5
---

A map service is a map which a server on the internet draws on request: aerial photographs,
a topographic map, a hill shading. FOOM shows such a service as a [template](templates.md)
which reaches as far as the map window is moved and which fetches what the window shows.
**Templates > Add map service...** opens the *Add map service* dialog, where a service is chosen
or described and then added. The command is also in the **Add template...** menu of the template setup window.

The map must be georeferenced with a projected coordinate system (see [Georeferencing](georeferencing.md)),
because a service is placed by its coordinates alone. Without that the command is disabled and its tool tip
says why. It is also disabled when the program was built without the WMS and WMTS drivers of [GDAL](gdal.md).
The [online map](online_map.md) is a shorter way to a picture of the map's surroundings from the same services.


### Kinds of service

| Kind | The URL is | What else is needed |
| --- | --- | --- |
| *WMS* | the address of a Web Map Service, version 1.1.1 or 1.3.0 | the layers, an image format and a coordinate system |
| *WMTS* | the address of the capabilities document of a Web Map Tile Service 1.0.0 | a layer and a tile matrix set |
| *Tiles (XYZ)* | a pattern for tile addresses with `${z}`, `${x}` and `${y}` (or `{z}`, `{x}`, `{y}`) for zoom level, column and row | the range of zoom levels |

Tiles of the kind *Tiles (XYZ)* are always in web mercator, `EPSG:3857`.


### The services which ship with the program

| Name | Kind | What it shows | Finest detail | Download extent |
| --- | --- | --- | --- | --- |
| OpenStreetMap | Tiles (XYZ) | the map of the OpenStreetMap project | zoom level 19 | no |
| OpenTopoMap | Tiles (XYZ) | a topographic map made from OpenStreetMap data | zoom level 17 | no |
| USGS NAIP imagery | WMS | aerial photographs of the National Agriculture Imagery Program | 0.3 m per pixel | yes |
| USGS 3DEP hillshade | WMS | a hill shading from the elevation models of the 3D Elevation Program | 1 m per pixel | yes |
| USGS 3DEP slope | WMS | a slope map from the same elevation models | 1 m per pixel | yes |

The three services of the U.S. Geological Survey cover the United States.
The [online map](online_map.md) offers two more services of The National Map.

The list of services belongs to the user, not to the map: it is kept in the program's settings and is the same
for every map. **New** adds an empty service, **Remove** takes the chosen one out of the list.
Changes to the list are kept when the dialog is closed, with whichever button.


### The fields of a service

| Field | Meaning |
| --- | --- |
| **Name** | The name in the list, and the name of the template. |
| **Kind** | *WMS*, *WMTS* or *Tiles (XYZ)*. |
| **URL** | The address, as the table of the kinds says. |
| **Zoom levels** | For tiles: the coarsest and the finest level the server has, from 0 to 24. |
| **Layers** | For a WMS the names of the layers, separated by commas; for a WMTS the layer. |
| **Image format** | For a WMS: the format in which pictures are asked for, such as `image/png`. |
| **Coordinate system** | For a WMS: the system in which pictures are asked for, such as `EPSG:3857`. |
| **Tile matrix set** | For a WMTS: the set of tiles to use. |
| **Attribution** | The credit which the service asks for. It is shown at the lower right of the map window while the template is visible. |
| **Allow Download extent** | Whether a part of the service may be saved as a file (see Download extent below). |
| **User name**, **Password** | For a server which asks for them. They are used until the program is closed and are never written to the settings, to a map file or to a service file. |

**Connect** asks a WMS or WMTS server what it offers and fills the table **Layers offered by the server**
with the id, the title, the scale range, the formats or tile matrix sets and the coordinate systems
of each layer. Selecting a layer there (for a WMS, several) fills **Layers** and offers the layer's
coordinate systems or tile matrix sets. FOOM chooses the map's own coordinate system when the server offers it, otherwise `EPSG:3857`.
When the server does not offer the map's system, or the map's system has no EPSG code, a note says that the
template will reproject the images. A server which asks for a user name and a password gets those of the fields;
when they are empty, FOOM asks.

**Add online** adds the service to the map as a template and closes the dialog. It needs a URL and,
for a WMS or WMTS, a layer.


### The template of a map service

The template stands in the template setup window under the name of the service. Its visibility, its opacity and
its place in the order of the templates are set as for every template. It is always georeferenced:
it cannot be moved by hand or adjusted.

- The pictures are fetched in the background while the map stays usable. Until the pictures of the
  current zoom have arrived, coarser ones are shown enlarged.
- A service in another coordinate system than the map's is reprojected into the map's system.
- When the server does not answer, a warning sign stands before the name of the template, and the tool tip of
  the name gives the server's message. A picture which failed is asked for again after half a minute; the sign
  goes when pictures arrive again.
- The map file holds the description of the service, without user name and password. A map which is opened
  again shows the service again and needs the connection for it.
- Printing and export draw a map service only from the pictures already fetched for the screen, at the
  resolution of the screen; what was not seen on screen stays empty. The print window says so beside
  **Show templates** and asks **Continue?** before the output is made. For a complete print, save the area
  with **Download extent...** first.


### Download extent

**Download extent...** in the *Add map service* dialog saves a part of the chosen service as a GeoTIFF file
in the map's coordinate system and adds that file as an ordinary raster template. Such a template needs no
connection, prints completely and can be handed on with the map.

| Field | Meaning |
| --- | --- |
| **Window** | **Current view** takes what the map window shows. **Box in projected coordinates** takes the box of the four fields **Minimum easting**, **Minimum northing**, **Maximum easting** and **Maximum northing**, in the map's projected coordinates. |
| **Resolution** | The size of a pixel on the ground, from 0.01 to 1000 m per pixel. It starts at the resolution of the map window. |
| **Size** | The size of the picture in pixels. At most 20000 pixels on a side can be downloaded. |
| **File** | The GeoTIFF file. FOOM proposes the name of the map followed by the name of the service, beside the map. |

While the dialog is open, the map window shows the chosen window with a coloured outline, so that a typed box
can be checked against the map. The download shows its progress and can be stopped with **Cancel**.

The button is disabled for a service without **Allow Download extent**. OpenStreetMap and OpenTopoMap ship
without it: their tile servers are not meant for the download of whole areas.


### Service files

A service can be kept in a file of its own, a *service file* with the ending `.tms.xml`, so that it can be
passed on without a map.

- **Save...** writes the service of the fields to a service file.
- **Open...** adds the service of a file to the list.
- **Templates > Open template...** takes a service file as well and adds its service to the map as a template.
  The template then keeps the description in the map file and does not need the service file again.

FOOM ships no service files and does not search any folder for them: a service file is opened from the place
where it was saved. User name and password are never written to it.

The file is an XML file. Its root element `map_service` has the attribute `name`, the name of the service,
and holds one element `service` with these attributes:

| Key | Meaning | When it is absent |
| --- | --- | --- |
| `kind` | `wms`, `wmts` or `xyz` | `xyz` |
| `url` | the address, as in the field **URL** | the service cannot be used |
| `version` | for a WMS: `1.1.1` or `1.3.0` | `1.3.0` |
| `layers` | for a WMS the layer names, separated by commas; for a WMTS the layer | for a WMTS the first layer of the server |
| `styles` | for a WMS: the styles of the layers, separated by commas | the server's own |
| `format` | for a WMS: the image format | `image/png` |
| `crs` | for a WMS: the coordinate system in which pictures are asked for | `EPSG:3857` |
| `bbox` | for a WMS: the extent of the layer in that system, as `minx,miny,maxx,maxy` | the whole world |
| `resolution` | for a WMS: the finest size of a pixel which the layer has, in the units of `crs` | 0.1 m |
| `matrix_set` | for a WMTS: the tile matrix set | one is chosen when the service is opened |
| `min_zoom`, `max_zoom` | for tiles: the coarsest and the finest zoom level | 0 and 19 |
| `attribution` | the credit shown with the service | none |
| `bulk_download` | `true` or `false`: whether **Download extent...** is allowed | `true` |

A file whose root element is another one, or which has no `service` element, is refused with a message.

```
<?xml version="1.0" encoding="UTF-8"?>
<map_service name="Alder bank tiles">
    <service kind="xyz" url="https://tiles.example.org/${z}/${x}/${y}.png"
             min_zoom="0" max_zoom="17" attribution="Example attribution" bulk_download="false"/>
</map_service>
```


### Cache and network

- What was fetched is kept in a folder `tiles` in the program's cache folder on the disk, so that a place
  which was shown before does not have to come from the server again.
- Each map service template keeps its pictures in memory up to the size of **Map service cache** on the page
  **GDAL/OGR** of **File > Settings...**, under **Templates**: from 16 to 16384 MB, 256 MB at first.
  A change applies at once to the templates which are open.
- FOOM names itself to every server with its name, its version and the address of its project,
  as the public tile servers ask of a program.
- A tile server is given 10 seconds for an answer, a WMS 60 seconds for a picture.
