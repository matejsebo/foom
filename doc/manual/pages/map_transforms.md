---
title: Transforming the Map
keywords: Transform, Move map, Stretch, Mirror, Rotate, Magnetic north, Coordinate system, Center map
last_modified_date: 28 November 2026
nav_order: 0.14
has_children: true
---

The submenu **Map > Transform** holds the commands which change the whole map at once:
**Move map...**, **Stretch / shrink map...**, **Mirror map...**, **Rotate map...**,
**Rotate map to magnetic north...**, **Change coordinate system...**, **Affine...**, **Rubbersheeting...**,
**Local transformation...** and **Center map in drawing area...**.

This page describes the commands which ask for numbers in a dialog. The three which work with clicks on
the map, **Affine...**, **Rubbersheeting...** and **Local transformation...**, are on the subpage named at
the end. The commands are not available while an object is being drawn or edited.


### What is transformed

The commands of this page transform the objects of every map part, whatever their symbols, hidden and
protected ones included. Only coordinates change: symbols and texts keep their sizes, and a text moves by
its anchor. To change the scale of the map with its symbols, use **Map > Change map scale...**
(see [Map menu](map_menu.md)). The selection is cleared.

What else follows the objects:

- Templates: a template which is not georeferenced moves with the map. A georeferenced template is
  placed by the [georeferencing](georeferencing.md) and stays where the world puts it.
- Layout objects, extents and bookmarks: the objects of the [layout part](layout_part.md), the named
  [extents](extents.md) and the bookmarks follow; several dialogs have an option for it.
- Course data: courses are made of objects of the map and move with them. The routes stored for the
  [route analysis](route_analysis.md) and its perimeter always follow.
- Elevation grids: the grids are files with coordinates of their own and are never changed. They meet
  the map through the georeferencing, as georeferenced templates do.

Whether the map still lies at the same place in the world afterwards depends on the command:

| Command | Georeferencing | Place of the objects in the world |
| --- | --- | --- |
| **Move map...**, **Stretch / shrink map...**, **Mirror map...** | Unchanged | Changes |
| **Rotate map...** | As its options say | As its options say |
| **Rotate map to magnetic north...** | Takes the new declination | Kept |
| **Change coordinate system...** | Takes the new system | Kept |
| **Center map in drawing area...** | Reference point moves with the map | Kept |

After a command of the first row, georeferenced templates and elevation grids no longer fit the objects;
that is the purpose when the map itself lay at the wrong place.


### Undo

Each command except **Rotate map...** is one step of **Edit > Undo**. The step brings back the objects,
the placement of the templates, the extents, the bookmarks, the stored routes and, where the command
changed it, the georeferencing.

**Rotate map...** cannot be undone, and it empties the list of steps which can be undone. Save the map
before it.


### Move map...

Moves the map by a distance on the ground.

- **Easting:** and **Northing:** are the distances to the east and to the north, in metres.
  They are taken along the grid of the map's coordinate reference system, so on a map which is turned to
  magnetic north the objects move slightly aslant on the paper.
- **Also move templates, layout objects, extents and bookmarks** (on at first) takes these along.
  Without it, they and the objects of the layout part stay where they are.

The georeferencing does not change, so every object gets other coordinates in the world.
This corrects a map which lies off by a known amount.
To shift the map on the paper and keep its place in the world, use **Center map in drawing area...**.


### Stretch / shrink map...

Scales the map about the origin of the map coordinates.

- **Horizontal stretch / shrink:** and **Vertical stretch / shrink:** are percentages from 1 to 10000;
  100 leaves the direction as it is.
- **Mirror horizontally** and **Mirror vertically** mirror the map in the same step.
- **Also transform templates, layout objects, extents and bookmarks** works as for **Move map...**.

The scale of the map and the sizes of the symbols stay; only the places of the objects change.


### Mirror map...

Opens the same dialog under the title **Mirror map**, with both mirror boxes ticked. Untick one to mirror
in one direction: **Mirror horizontally** exchanges left and right, **Mirror vertically** top and bottom,
both about the origin of the map coordinates.

A path keeps the order of its points, so a line symbol with ticks on one side has them on the other side
afterwards. Point objects keep their rotation, and texts stay readable: only their anchors are mirrored.


### Rotate map...

This is the command which the **Map** menu has as well; its dialog is described with the
[Map menu](map_menu.md). FOOM adds the option **Include layout objects**: without it (as at first) the
objects of the layout part keep their places while the map turns under them. The option is available
when the map has a layout part.


### Rotate map to magnetic north...

Turns the map so that its north is magnetic north for a given declination, and writes that declination
into the georeferencing. Every object keeps its place in the world; the paper turns under the map.

For a map with a coordinate reference system the dialog begins with a map of the surroundings, on which
the area of the map's objects is outlined. It is fetched only when **Show map** is pressed, from the map
service chosen under **Map:** (see [Map services](map_services.md)); once that was done, later dialogs
fetch it at once.

| Field | Meaning |
| --- | --- |
| **Reference point:** | Latitude and longitude of the reference point of the georeferencing. |
| **Magnetic declination:** | The declination in degrees. Type it, or press **Lookup...** |
| **Grid convergence:** | The angle between true north and grid north at the reference point. |
| **Grid magnetic angle:** | The angle between grid north and the map's north after the rotation. |
| **Current angle:** | That angle as it is now. |
| **Rotate by:** | The difference: the angle by which the map is turned, counter-clockwise. |

**Lookup...** asks first and then fetches the declination for the reference point and today's date from
an online service. Below the field the dialog then shows the declination with its uncertainty and its
change per year.

- **Do not rotate objects of the selected symbols** leaves the objects of the symbols which are selected
  in the symbol pane where they are.
- **Do not rotate layout objects** (on at first) leaves the objects of the layout part where they are.

The map turns about the reference point of the georeferencing. Rotatable point objects and patterns turn
by the same angle. Templates which are not georeferenced, extents, bookmarks and stored routes turn along.

A map without a coordinate reference system has no picture and no lookup, and its grid convergence is 0.


### Change coordinate system...

Brings the map into another projected coordinate reference system. The map needs a projected system
(see [Georeferencing](georeferencing.md)); otherwise the command says so.

- **Change map from:** shows the current system, and below it **Easting offset:** and
  **Northing offset:**, the coordinates of the origin of the map coordinates in that system.
- **To:** chooses the new system, as in the georeferencing dialog, for example by a code such as
  `EPSG:32613`.
- The second **Easting offset:** and **Northing offset:** say which point of the new system comes to the
  origin of the map coordinates. FOOM proposes the place of the old origin, rounded to whole kilometres.

Every point of every object goes to the place which the new system gives its position on the earth.
As two grids differ a little in direction and scale, the map turns and changes its size slightly.
Only the points of the objects are moved; no points are added.
Rotatable point objects and patterns turn by the rotation at their place.
Extents, bookmarks and stored routes follow; a template which is not georeferenced is transformed as the
middle of the map is.

The georeferencing takes the new system and keeps the scale and the angle between the map's north and
grid north. When the map cannot be brought into the chosen system, the command says so and changes nothing.

An elevation grid which is open stays as it was read. Save the map and open it again so that the grids
are read for the new system.


A map which has no coordinate reference system yet is not changed with this command but given its
system in the dialog of **Map > Georeferencing...** (see [Georeferencing](georeferencing.md)).
There **Load from .prj file...** reads the system from the projection file which comes with a
shapefile, a raster or a point cloud: a file with the coordinate reference system as well-known text.
When the system is one with an EPSG code, the dialog shows that code, otherwise the PROJ specification
of the system. The file must hold a projected system; a file with a geographic system is refused with
*The coordinate reference system is not projected. The map needs one with coordinates in metres or feet.*


### Center map in drawing area...

Moves the map on the paper without moving it in the world. This is for a map whose objects lie far from
the origin of the map coordinates, for example after an import.

The dialog shows the **Existing map offset:**, the coordinates of the origin of the map coordinates in
the map's coordinate reference system, and asks for the **New map offset:**, **Easting:** and
**Northing:** in metres. FOOM proposes the middle of the map's objects, rounded to whole kilometres.

**Center map** moves all objects, the templates which are not georeferenced, the extents, the bookmarks
and the stored routes so that the new offset lies at the origin, and moves the reference point of the
georeferencing with them.

[Affine, rubbersheeting and local transformation](map_rubbersheeting.md){: .subpage}
