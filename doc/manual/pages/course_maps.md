---
title: Course Maps
keywords: Courses, Course map, PDF, Print, Preview, Map exchange, Relay, Pre-printed maps
parent: Course Setting
last_modified_date: 28 November 2026
nav_order: 0.7
---

A course map is the map with one course on it: what a runner is handed at the start.
FOOM makes the course maps from the one map which holds all courses.
**Courses > Preview course map** shows the course map of a course in the map window,
**Courses > Export course maps...** writes the course maps as PDF files or as map files,
and **Courses > Print course maps...** sends them to a printer.

The export and the printing need at least one course; they do not change the map.


### What a course map shows

A course map has the map as it is drawn, with its background maps as the map window shows them,
and of the course objects only those of its course:

- the start, the controls, the finish and the marked routes of the course,
  the start turned towards the first control;
- the lines between them and the numbers of the controls;
- the control description of the course, at the description objects of the map
  (see [Control Descriptions](course_descriptions.md));
- the title of the course, at the title objects of the map: the name of the course and its classes,
  each on a line of its own, as the course options say;
- for a relay the code of the variant, and on the map of one runner his start number,
  at the text objects for them.

The starts, controls, finishes, marked routes, descriptions and texts of the other courses are left out.
Everything else stays, also the other course symbols such as out-of-bounds areas and crossing points.

The lines and the numbers are drawn with the symbols for them among the course symbols.
A map without these symbols has neither on its course maps: add them with
**Courses > Add course symbols** (see [the course dock](course_dock.md)).


### Parts, variants and runners

A course with a map exchange or a map flip has parts, and each part has a course map of its own,
with the objects, lines and numbers of that part. The title says which: *Long (2)*.
A map exchange begins a new map, a map flip the back of the same sheet:
in a PDF file the two sides of a flip are two pages of one file.

A relay has a map for every variant, or a map for every runner; **Relays** in the dialog says which.
A one-man relay has a map for every loop.
A relay whose variations have a fault has no course maps and is named as left out
(see [Relays](course_relays.md)).


### Preview

**Courses > Preview course map** is a switch. While it is on, the map window shows the course which is
chosen in the [course dock](course_dock.md) alone, as its course map shows it; the dock opens with it.
The preview follows the course, the part and the variant chosen in the dock.
While the dock is hidden, the map is shown as it is.

When the canvases are active, the preview also hides the symbols and the background maps
which the canvas of the course hides (see [Canvases](course_canvases.md)).

The preview changes nothing in the map. Saving or exporting the map ends it.


### The dialog

**Courses > Export course maps...** and **Courses > Print course maps...** open the same dialog;
for printing it has no **Files** and no **Folder**.
The list at the top has all courses, checked; uncheck those which shall have no map.

| Field | Meaning |
|---|---|
| **Files** | *PDF files*, *FOOM map files (.foom)* or *OCD map files (.ocd)*. |
| **Placing** | *A file for every map*, or all maps in one file; see below. |
| **Content** | *Map and course*, *Course only, for pre-printed maps* or *Control descriptions*; see below. |
| **Intensity** | The opacity of the course, 10 to 100 %. The map under it is not changed. |
| **Line width** | The width of the lines of the course, 50 to 200 %: the lines between the controls, the circles, the start and the finish. Texts and the control description keep their size. |
| **Stretch** | For *Course only*: the horizontal and the vertical stretch, 90 to 110 %, about the bottom left corner of the page. |
| **Adjustment** | For *Course only*: moves the course to the right and upwards, -25 to 25 mm. |
| **Mirror** | For *Course only*: swaps left and right about the middle of the page. |
| **Relays** | *A map for every variant* or *A map for every runner*. A map for every runner has his start number, and needs the teams of the class of the relay. |
| **Extent** | What the page shows: *Print area* (*The drawn map* when the map has no print settings), or one of the named extents of the map (see [Named Extents](extents.md)). |
| **By the canvases of the map** | Every map has the extent, the scale and the hidden symbols of the canvas of its course; a course without a canvas has no map (see [Canvases](course_canvases.md)). |
| **With the routes of the route analysis** | The routes which the map keeps are painted over the map of their course (see [Route Analysis](route_analysis.md)). |
| **Folder** | Where the files are written; **Choose...** opens a folder dialog. It starts with the folder of the map. |

**Content**, **Intensity**, **Line width**, **Extent**, the canvases and the routes are for PDF files and
for printing. With map files they are disabled.
The canvases can be used only with *A file for every map*, and they take the place of **Extent**.
The two check boxes are also disabled when the map has no canvases, or keeps no routes.

**OK** needs at least one checked course, and for the export a folder.
Afterwards FOOM says how many files were written and which courses were left out.


### PDF files

With **Content** *Map and course*, a page shows the chosen extent at its scale, on the paper of the extent
when it has one. Without a named extent the page is as large as the print area of the map,
or as the drawn map with its background maps. The map is written as vector graphics.

*Course only, for pre-printed maps* leaves out the map and its background maps.
The page has the course, its description and its texts, the objects of the other course symbols,
and the routes when they are asked for.
The page itself is that of *Map and course*, so that the course falls on its place on a map which
was printed before with the same extent.
**Stretch**, **Mirror** and **Adjustment** fit the course to the printed sheets.

*Control descriptions* gives every map a page with its control description alone, at the scale of the map.
The page is as large as the description with 5 mm on every side.
**Extent** and the canvases are not used.

**Placing** for PDF files and for printing:

- *A file for every map*.
- *One file, a page for every map*: one file whose pages are the maps in the order of the list.
- *One file, all maps at their place on one page*: one page with all courses over the one map.
  This is not possible for *Control descriptions*.


### Map files

A map file of a course is a copy of the whole map without the course objects of the other courses,
and with what the course map draws as ordinary objects of the map's symbols:
the objects of the course, its lines and numbers, its texts, and its control description when the map
has the symbols of the control descriptions.
The file has no course data; it is a plain map which can be edited and printed as any other.
Every part of a course with a map exchange or a map flip is a file of its own.

**Placing** for map files:

- *A file for every map*.
- *One file, the maps beside each other* and *One file, the maps below each other*:
  one file with the map repeated for every course map, each copy 10 mm to the right of, or below,
  the one before. The background maps are not repeated.
- *One file, all maps at their place*: the map once, with all courses over each other.


### Names of the files

The names begin with the name of the map file (*map* for a map which has not been saved).
The examples are for a map file `event.foom`.

| Map | File |
|---|---|
| A course *Long* | `event.Long.pdf` |
| A course with a map exchange, PDF | `event.Long_1.pdf`, `event.Long_2.pdf` |
| The parts of a course, map files | `event.Long.1.foom`, `event.Long.2.foom` |
| A variant of a relay *Relay* | `event.Relay.1AA.pdf` |
| A loop of a one-man relay *Solo* | `event.Solo.AB.pdf` |
| A runner of a relay | `event.Relay.101.1.pdf` |
| By a canvas *A4 north* | `event.A4 north.Long.pdf` |
| Control descriptions | `event.Long.Descriptions.pdf` |
| All maps in one file | `event.Courses.pdf` |

A character which a file name cannot have becomes `_`.
A file which exists is written over.


### Printing

**Courses > Print course maps...** shows the dialog and then the print dialog of the system.
Every map is a print job of its own, named by its course; with *One file, a page for every map*
all maps are one job.
The paper, its orientation and the resolution are those of the printer.
A map which is larger than the paper is printed on several sheets.
Afterwards the status bar says how many maps were printed.

The job runner writes the course maps with its step `export-course-maps`,
see [Job Runner](job_runner.md).
