---
title: View Additions
keywords: View, Bookmarks, Rulers, Guides, Draft view, Find selected, Coordinates, Impassable
parent: Editing and View Additions
last_modified_date: 28 November 2026
nav_order: 0.4
---

This page describes what FOOM adds to the **View** menu: a history of views, bookmarks, rulers and
guides, two commands which bring a place or an object into view, the draft view, and overlays which
mark objects of a kind. The older commands are described in [View menu](view_menu.md).

Nothing on this page changes the objects of the map, and nothing of it is printed or exported.


### Back and Forward

**View > Back** returns to the place and zoom which the map window showed before, and **View > Forward**
goes the other way again. FOOM records a view once it has stood still for half a second, and keeps the
last 32. The rotation of the view is not part of it. Moving the map after going back starts a new
branch: the views which **Forward** would have reached are dropped.
The history belongs to the window and is not saved.


### Bookmarks

A bookmark is a named place of the map with its zoom. Bookmarks are saved with the map.

**View > Bookmarks > Add bookmark...** asks for a name and stores the centre and the zoom of the map window.
Every bookmark then has an entry of its own in the **Bookmarks** submenu, which shows that view again.

**View > Bookmarks > Manage bookmarks...** lists the bookmarks. **Go to**, or a double click, shows the
chosen one; **Rename...** gives it another name; **Update to current view** stores the present view in it;
**Delete** removes it. These changes are not steps of **Edit > Undo**.

The bookmarks of an OCD file are read with the file.


### Move to coordinates

**View > Move to coordinates...** centres the map window on a typed position, at the same zoom.
**Coordinates:** chooses the kind:

| Kind | Fields | Unit |
| --- | --- | --- |
| *Map coordinates* | **X:**, **Y:** | mm on the map, x to the right and y upwards, as in the status bar |
| *Projected coordinates* | **Easting:**, **Northing:** | m, in the map's coordinate reference system |
| *Geographic coordinates* | **Latitude:**, **Longitude:** | degrees |

*Geographic coordinates* are offered only for a map with a coordinate reference system
(see [Georeferencing](georeferencing.md)). The fields start with the centre of the present view,
so the dialog also tells where the view is.


### Find selected

**View > Find selected** centres the map window on a selected object. When the object does not fit into
the window, the view is zoomed out until it does; it is never zoomed in. With several objects selected,
every further call shows the next one, and after the last the first again.
A change of the selection starts with the first object anew.


### Rulers

**View > Rulers** shows a ruler along the top and one along the left edge of the map. The top ruler counts
to the right, the left ruler upwards. A right click on a ruler chooses the unit, **Millimetres on paper** or
**Metres on the ground** at the map scale. The program remembers whether the rulers are shown, and the unit.

The rulers count from the origin of the map coordinates. To measure from another place, drag from the
small square in the corner between the rulers to that place in the map. A double click on the square, or
**Reset origin** of the right click menu, puts the origin back. The moved origin is not saved.


### Guides

A guide is a straight helper line across the whole map, horizontal or vertical on the sheet.
Guides are drawn as thin cyan lines above the map and are saved with it.

- To make a guide, show the rulers, then drag from the top ruler into the map for a horizontal guide,
  or from the left ruler for a vertical one.
- To move a guide, drag it with the **Edit objects** tool. Where an object lies under the cursor,
  the object is taken, not the guide.
- To remove a guide, drag it out of the map window.

The tools which snap to objects (see [Toolbars](toolbars.md)) also snap to the guides while these are
shown: when no object is within the snap distance, the position is put on the nearest guide, and near a
horizontal and a vertical guide on their crossing. Guides come before the grid.

The submenu **View > Guides** has three commands:

- **Show guides** shows or hides the guides. Hidden guides do not snap. A new guide shows them again.
- **Lock guides** keeps the guides where they are: none can be made, moved, removed or cleared.
- **Clear guides** removes all guides.

Making, moving, removing and clearing guides are steps of **Edit > Undo**; showing and locking are not.
The guides of an OCD file are read with the file and written to it.


### Draft view

**View > Draft view** dims the map and the templates on the screen, so that one can be seen through
the other while drawing. Printing and export are not dimmed.

How much is dimmed is set in the toolbar **Draft view**, which **View > Toolbars > Draft view** shows.
It holds the switch itself and two sliders, **Map** and **Background maps** (the templates), from not
dimmed at the left to invisible at the right. Both start in the middle.
The opacity which a template has in the template window stays as it is; the draft view dims on top of it.
The switch and the two values are saved with the map.


### Show impassable features

**View > Show impassable features** marks every object which the route analysis takes as impassable,
with a broad translucent red line along its outline; the status bar says how many there are.
This makes gaps in fences, walls and other barriers visible before routes are analysed.

Which symbols are impassable is part of the route settings (see [Route analysis](route_analysis.md)).
Objects of hidden symbols and objects of the layout part are not marked.
The marks follow the map while it is edited.


### Show objects without symbol

**Symbols > Show objects without symbol** marks, in the same way but in magenta, the objects which have
no symbol of the map's symbol set and are drawn with a placeholder for an unknown symbol.
The status bar says how many there are. Point objects are marked by a ring, texts by a frame.


### More in the View menu

- **View > Spot colour view** shows the plate of one spot colour of the map alone;
  see [Printing and export](print_output.md).
- **View > Active extent** is described in [Named extents](extents.md).
- **View > Favourite templates only** is described in [Template additions](template_extras.md).
- **View > Hide layout** is described in [Layout part and graphic objects](layout_part.md).
- **View > Issues window** is described in [Map check and the issues window](map_check.md).
