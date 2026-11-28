---
title: Named Extents
keywords: Extent, Print area, Paper, Two-sided, Sheet
parent: Layout and Output
last_modified_date: 28 November 2026
nav_order: 0.2
---

An *extent* is a named rectangle on the map, together with what is needed to put it on paper:
a print scale, a paper format, a margin and, for a sheet which is printed on both sides, the extent
whose back it is. A map keeps any number of extents; they are saved in the map file.
The commands are in **Map > Extents**, and **View > Active extent** shows one extent in the map window.

An extent saves typing the same rectangle again and again, and it makes sure that every output of a sheet
uses the same rectangle:

- The print dialog and the PDF and image export set area, scale and paper from an extent
  (see [Printing and export](print_output.md)).
- **File > Export as... > Part of the map...** takes an extent as its boundary.
- The [trim marks](generators.md) are set at the corners of an extent.
- In course setting, a [canvas](course_canvases.md) names the extent which is printed for its courses,
  and the export of [course maps](course_maps.md) offers the extents.
- The `export` step of the [job runner](job_runner.md) takes the name of an extent.
- The commands of **Map > Transform** can move the extents along with the map
  (see [Map transforms](map_transforms.md)).


### Define extent

**Map > Extents > Define extent...** opens with a new name, such as *Extent 1*, and the rectangle of the
map's print area.

| Field | Meaning |
| --- | --- |
| **Name** | The name of the extent. An extent of the same name is replaced. With an empty name nothing is defined. |
| **Left**, **Top** | The top left corner in millimetres on the map, as the print dialog shows it (y upwards). |
| **Width**, **Height** | The size in millimetres on the map. |
| **Print scale** | The scale at which the extent is printed. The lowest value, *Map scale*, prints at the scale of the map. |
| **Paper** | *None*, or a paper format: A0 to A5, B4, B5, Letter, Legal or Tabloid. |
| **Orientation** | **Portrait** or **Landscape**, for **From paper format**. |
| **Margin** | A white border inside the sheet, in millimetres on paper. |
| **Back of** | *None*, or the extent of which this one is the back side. |

Three buttons fill in the rectangle:

- **From paper format** sets width and height to the size of the chosen paper in the chosen orientation,
  at the print scale. On a map at 1:10 000, A4 upright is 210 by 297 mm at the map scale and
  105 by 148.5 mm at a print scale of 1:5 000. The corner stays where it is. Without a paper nothing happens.
- **From current view** takes the rectangle which the map window shows.
- **From print area** takes the print area of the map.

The rectangle is typed or taken from one of these; it is not drawn with the mouse.
**OK** is one step of **Edit > Undo**.


### How an extent goes to paper

Every output of an extent follows the same rules.

- The print scale is the extent's, when it names one.
- With a paper, the page is that paper, landscape when the rectangle is wider than it is high and upright
  otherwise. Without a paper, the page has the size of the rectangle at the print scale.
- The print area is the rectangle less the margin on all four sides. It is centred on the page, so the
  margin stays white. A margin which leaves nothing of the rectangle is ignored.

For a sheet with two sides, define the front, then the back with **Back of** set to the front.
When the front is printed or exported, its back sides follow as further pages, in the order of the list of
extents, each at its own print scale when it names one and at the front's otherwise, on the page format
of the front. A PDF export then has two pages, and a printer which prints on both sides gives one sheet.
Printing the back extent by itself gives the back alone.


### Delete and import

**Map > Extents > Delete extent...** asks which extent to delete. It is one undo step.
The command is disabled while the map has no extent.

**Map > Extents > Import extents...** copies all extents of another map file (.foom, .omap, .xmap or .ocd)
into this map. An extent with the name of an existing one replaces it. The import is one undo step, and
the status bar says how many extents were imported.


### Active extent

**View > Active extent** lists *None* and the extents of the map. The chosen extent is drawn over the map
as a grey outline with its name above the top left corner, and with a dashed line for its margin.
This shows while drawing what will be on the sheet.
The choice belongs to the view: it is not saved with the map, and it goes back to *None* when its extent is
deleted.


### The extent named default

A map file in FOOM's format which has a print area and no extent gets one extent when it is opened.
It is named *default* and holds the print area, the print scale when that differs from the map scale, and
the paper when the page format is a standard size. This does not mark the map as changed.
