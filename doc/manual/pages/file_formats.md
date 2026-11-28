---
title: Map File Formats
keywords: Files, foom, omap, xmap, OCD
parent: Reference
last_modified_date: 28 November 2026
nav_order: 0.6
---

FOOM keeps a map in a file of its own format, *FOOM map*, with the extension `.foom`.
It also opens, imports and saves OCD files.
This page says what each kind of file holds and what is lost when a map goes from one to the other.
The commands themselves (**File > Open...**, **Save as...**, **Import...**) are on the page of the
[File menu](file_menu.md).


### FOOM map files

The format is XML. Three extensions belong to it:

| Extension | Use |
| --- | --- |
| `.foom` | The extension which **File > Save as...** offers first. |
| `.omap` | The same content. Files of OpenOrienteering Mapper with this extension are opened. |
| `.xmap` | The same content, written with line breaks and indentation, so that the file can be read and compared as text. It is larger. |

A file written by FOOM holds, besides the colours, symbols, objects, templates and views,
everything which the pages of this manual describe as part of the map:
the course data, the layout part and its images, the named extents, the bookmarks and guides,
the saved selections, the status sets, the favourite symbols and the symbol tree,
the object groups, the references to the elevation grids and the grid embedded for course setting,
the sketch, and the records of field copies.
These additions are written whatever the extension is.
A program which reads `.omap` or `.xmap` files but does not know the additions may leave them out
or refuse the file; keep such files for FOOM.

Every addition is optional in the file. A map which has none of them is read as before,
and a file which was written without them opens unchanged.

When a file comes from a newer version of FOOM than the one which opens it, the program says
*Unsupported new FOOM file format revision. Some map features will not be loaded or saved by this
version of the program.* Saving such a map with the older version loses what it did not read.


### OCD files

FOOM opens OCD files of the versions 8 to 12 and 2018 and saves the versions 8 to 12 and 2018.
The version is chosen in the file type list of **File > Save as...**.
Reading and writing an OCD file is lossy: the two formats do not hold the same things,
and the warnings after opening or saving list what did not come through.
Keep the work in a `.foom` file and write an OCD file when one is needed.

From an OCD file FOOM reads, in addition to the colours, symbols, objects, templates and georeferencing:

- the dates of creation and of the last change of the objects, and their heights (version 12 and 2018);
- text along a line, and the box framing and the attached point symbol of text symbols;
- line symbols which get thinner towards an end, the second symbol along a line, and dashed lines in
  legacy mode with the end length of the file;
- the irregular pattern of area symbols (version 12 and 2018);
- corner vertices and virtual gaps of lines;
- graphic objects and layout objects, which have no symbol in the file: each gets a symbol of its own
  (see [The layout part](layout_part.md));
- the images of the layout (see [Image objects](image_objects.md));
- the sketch (see [Sketch](sketch.md));
- the bookmarks and the guides (see [View additions](view_additions.md));
- the named extents (see [Extents](extents.md));
- the course data of version 12 and 2018: course objects, courses, classes, canvases, the settings and
  the routes of the route analysis (see [Course setting](course-index.md));
- the elevation grid which is embedded for course setting (see [Grid utilities](elevation_grids.md)).

A symbol of a line which the file switches off, such as an end symbol, is not imported; a warning says so.


### What is kept of an OCD file

A record of an OCD file which FOOM does not read is not thrown away. The parameter strings of the kinds
which have no meaning for FOOM, and the objects which could not be converted, are kept in the map as they
are in the file. They are saved in the `.foom` file, and they are written back when the map is saved as an
OCD file of the same version (a file of version 2018 also when it is saved as version 12).

They are not written back when the map is saved as another version, or when the map has to be moved to
fit into the drawing area of the file. Then one warning gives their number and the reason.
FOOM does not follow what such a record refers to: when a symbol or an object which it names has been
changed or deleted in the meantime, the record is written as it was read.


### Writing OCD files

Besides what was written before, FOOM writes:

- the items of the list above, where the version of the file can hold them;
- plain lines and plain fills of graphic objects as objects without a symbol, and the lines, areas and
  single-anchor texts of the layout part as layout objects (version 12 and 2018);
- the course data and the named extents (version 12 and 2018);
- the routes of the route analysis, when the map has the symbols for them;
- the images (version 2018) and the guides (version 12 and 2018);
- the grid embedded for course setting (version 2018).

What a version cannot hold is left out with a warning, for example:

- *The course data are not written: OCD files of this version cannot hold them.*
- *... image(s) are not saved: OCD files of this version cannot hold images.*
- *... guide(s) are not saved: OCD files of this version cannot hold guides.*
- *The grid embedded for course setting is not written: only OCD version 2018 can hold it.*

The differences between the formats which a saved file cannot avoid are named in the warnings as well:
texts of OCD files are always kerned and cannot be underlined, and a line which gets thinner towards
its start is written as one which gets thinner towards its end.
A dash point is written as a dash point only on a dashed line without a symbol at its dash points;
on every other line it is written as a corner point.

A map which is written without a view, as the [job runner](job_runner.md) writes it, has its templates
written as visible and not dimmed.
