---
title: Canvases
keywords: Courses, Canvas, Extent, Export scale, Course maps, Course symbols
parent: Course Setting
last_modified_date: 28 November 2026
nav_order: 0.5
---

A canvas says how the maps of some courses are printed: which extent of the map, at which scale,
with which size of the control descriptions, and which course symbols and background maps are left out.
With canvases the short courses of an event can be printed on a small sheet at a larger scale and the long
courses on a large sheet, from one map file and in one export.

**Courses > Canvases...** opens the dialog. Every course, and every part of a course with a map exchange
or a map flip, belongs to one canvas at most.
The canvases are used when the course maps are exported as PDF files or printed, and by the preview of a
course map; see [Course maps](course_maps.md).


### The order of work

1. Define the extents of the sheets, with **Map > Extents > Define extent...** or with **Define...** in
   the dialog (see [Named Extents](extents.md)).
2. Open **Courses > Canvases...** and make a canvas for every sheet with **New...**.
3. Give each canvas its **Extent:** and its **Export scale:**, and check its courses under **Used for:**.
4. Check **Use the canvases in the export of the course maps** and confirm with **OK**.
5. Export the course maps with **By the canvases of the map**.


### The list of canvases

**Canvas:** lists the canvases. The fields beside it show the canvas which is current in the list.

- **New...** adds a canvas and asks for its name; it proposes *Canvas 1*, *Canvas 2* and so on.
- **Rename...** gives the current canvas another name.
- **Delete** removes the current canvas. Its courses are without a canvas then.
- **Load from XML...** and **Save as XML...** read and write a canvas XML file; see below.

A canvas needs a name which no other canvas has.


### The fields of a canvas

| Field | Meaning |
| --- | --- |
| **Export scale:** | The scale at which the maps of the canvas are printed, as *1:n*; the page is then as large as the extent at that scale. The lowest value, *Scale of the map*, sets no scale of its own: the maps are printed at the print scale and on the paper of the extent, which is the scale of the map unless the extent says otherwise. |
| **Extent:** | The named extent of the map which is printed, or *(none)*. **Define...** opens the dialog of **Define extent...** with the extent of the canvas, or with a new extent when the canvas has none, and makes the result the extent of the canvas. |
| **Load extent from background map:** | Takes a named extent from a map file which is a template of this map, and makes it the extent of the canvas. The list names every such extent with the file of its background map. It is empty when no template has extents. |
| **Description box:** | The size of a box of the control descriptions on the maps of the canvas, in millimetres, up to 20 mm. The lowest value, *As in the course options*, leaves the size of the course data. |
| **Rows of the description:** | The number of rows after which the description sheet goes on in a second block. The lowest value, *As in the course options*, leaves the number of the course data. |

A canvas without an extent of the map cannot be exported: the export stops and names the canvas.
For the description box and the rows see [Control descriptions](course_descriptions.md).


### Used for

The list has an entry for every course. A course with a map exchange or a map flip has an entry for each
of its parts instead, such as *Long - Map exchange #2*. The first entry, *All controls*, is kept with the
canvas for canvas XML files; FOOM prints no map of all controls.

Check the entries whose maps the current canvas prints.

- An entry on a yellow ground belongs to no canvas yet.
- An entry on a green ground belongs to the current canvas.
- An entry without a coloured ground belongs to another canvas. Checking it here takes it from that canvas.

The maps of a relay are printed by the canvas of the relay, whatever variant or runner they are for.


### Hidden course symbols and background maps

**Hidden course symbols:** lists the course symbols of the map: the symbols of the course objects,
the description symbols, and all symbols with the numbers 700 to 799.
The symbols which are checked are not printed on the maps of the current canvas.
In this way a symbol such as 721 *Course title* is left out of the sheets of one canvas while the sheets
of the others show it.

**Hidden background maps:** lists the templates of the map by their file names, and the names which
canvases from a file bring along. The templates which are checked are not printed on the maps of the
current canvas.


### Using the canvases

**Use the canvases in the export of the course maps** makes the canvases active:

- The dialog of **Courses > Export course maps...** and **Courses > Print course maps...** starts with
  **By the canvases of the map** checked.
  Every map then has the extent, the scale, the description box and the hidden symbols and background maps
  of the canvas of its course. A course which no canvas has gets no map.
  Every map is a file of its own, and the name of the canvas stands before the name of the course in
  the file name.
- While a course is chosen in the [course dock](course_dock.md), the extent of its canvas is drawn in the
  map window as a red frame with the name of the extent.
- **Courses > Preview course map** hides the symbols and the background maps which the canvas of the
  course hides, and shows the control descriptions with the box and the rows of the canvas.

A part of a course is printed by the canvas which has that part.
In the map window, a course of which *All parts* is chosen is shown with the canvas of its first part.


### Canvas XML files

**Save as XML...** writes the canvases into a canvas XML file: every canvas with its scale, its
description box, its courses and what it hides, and behind the name of its extent the rectangle of that
extent, in millimetres on the map. Where a canvas has *Scale of the map* or *As in the course options*,
the file gets the scale of the map and the values of the course data, as the format needs a value there.

**Load from XML...** replaces all canvases of the dialog by those of a file, and takes the rectangles of
the file in as extents under their names. A file without canvases is refused with a message.

Canvases are also read from and written to OCD files with course data.


### Undo

Nothing is changed in the map before **OK**; **Cancel** leaves canvases and extents as they were.
With **OK** the canvases are one step of **Edit > Undo**. The extents which were defined in the dialog,
loaded from a background map or read from a canvas XML file become extents of the map in a step of their
own; an extent of the same name is replaced.
