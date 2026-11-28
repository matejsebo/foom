---
title: Printing and Export
keywords: Print, Export, Extent, Two-sided, TIFF, CMYK, Spot colour plates, Halftone, GIF, Tiles, SVG, DXF
parent: Layout and Output
last_modified_date: 28 November 2026
nav_order: 0.5
---

**File > Print...** and the entries **Image** and **PDF** of **File > Export as...** open the print dialog,
which the [File menu](file_menu.md) page introduces. This page describes what FOOM adds to it:
the output of a [named extent](extents.md) and of sheets with two sides, questions about content which
will be missing, more image formats and options, files for a print shop (a CMYK image and spot colour
plates), and saving the settings as a job. It also describes four further entries of
**File > Export as...** (**SVG...**, **DXF with cross-reference table...**, **Part of the map...** and
**Objects...**) and **View > Spot colour view**, which shows a single plate on the screen.


### Output of an extent

Under **Map area** the dialog has the box **Extent**, with *None* and the extents of the map.
Choosing an extent sets the map area to *Custom area* and takes from the extent the print scale (when the
extent names one), the page format and its orientation, and the area: the rectangle of the extent less its
margin. The rules are on the page [Named extents](extents.md).

When the extent is the front of a sheet with two sides, its back sides are printed as further pages after
the front. The PDF export then writes a file with a page for each side, and a printer which prints on both
sides gives one sheet. In the mode **Color separations** every side is separated. An image export holds
the front alone.

The back sides belong to the chosen extent. Changing the area afterwards, or choosing *None*, prints
one side again.


### Questions before the output

**Print** and **Export...** ask before they go on in these cases. **Cancel** returns to the dialog.

- *Hidden symbols and parts will not be in the output*: the map has hidden symbols with objects, or hidden
  parts with objects, such as a hidden [layout part](layout_part.md). The message lists them with their
  numbers of objects. Helper symbols are not listed, since they are never printed.
- *Vector graphics cannot show blend modes*: the mode is **Vector graphics** and a colour with the blend
  mode *Multiply* or *Darken* is in use (see [Colour additions](color_additions.md)). Such colours are drawn
  as normal colours in vector output. Choose **Raster graphics** to have them blended. An image export
  blends them always.
- With **Show templates**, a [map service](map_services.md) among the visible templates: it is printed from
  the tiles which were fetched for the screen only.

The option **Show sketch** adds the [sketch](sketch.md) to the output.


### Image export: formats, colours and tiles

**File > Export as... > Image** offers, besides PNG, BMP, TIFF and JPEG, the file type *GIF* and the
plates of the next section. GIF needs [GDAL](gdal.md).

Two options stand below **Save world file**:

**Colours** is *RGB*, *256 colours* or *Greyscale*.
With *256 colours* the image has a palette of white and the colours of the map, in the order of the colour
table (256 at most). Every pixel takes the nearest of these colours, so the image holds no mixed colours
at the edges of objects. *Greyscale* writes 8 bits of grey per pixel.

| File type | RGB | 256 colours | Greyscale |
| --- | --- | --- | --- |
| PNG, BMP, TIFF | yes | yes | yes |
| JPEG | yes | no: written as RGB, with a message | yes |
| GIF | no: written with 256 colours | yes | yes |

**Transparent background** needs *RGB* and a file type which can hold it; otherwise a message says that
the background is white.

**Tiles** is *None* or the side of square tiles in pixels. The image is then cut into tiles, in rows from
the top and columns from the left; the last row and the last column hold what is left and are smaller.
The files are named after the chosen file with the row and the column appended, both counted from 1:
`sheet.png` gives `sheet_1_1.png`, `sheet_1_2.png` and so on. The whole image is not written.
With **Save world file** every tile gets a world file of its own, so the tiles can be opened as
georeferenced templates. The status bar says how many files were written.


### Files for the print shop: CMYK and spot colour plates

The file types of **File > Export as... > Image** also hold the following entries. They use the area and
the **Resolution** of the dialog and need [GDAL](gdal.md), except the first three kinds of spot colour
plates.

*TIFF, CMYK* writes one TIFF file with the four process colours cyan, magenta, yellow and black, 8 bits
each. The values are the CMYK values which the colours of the map have in the colour table, not a
conversion from the screen colours. Colours with a blend mode are blended.
[Image objects](image_objects.md) without a spot colour are converted from their RGB values.

*Spot colour plates* are offered when the map has spot colours. One file is written for every spot colour.
It shows the ink of that colour as the mode **Color separations** prints it, with knockout and with the
tints of mixed colours. The files are named after the chosen file with a hyphen and the name of the spot
colour appended: `sheet.tif` gives `sheet-Brown.tif`, `sheet-Black.tif` and so on.

| File type | Content |
| --- | --- |
| *Spot colour plates, 8 bit* | Grey, the ink dark: a tint of 50 % is mid grey. TIFF or PNG. |
| *Spot colour plates, 1 bit* | Black and white: ink from 50 % on is black. TIFF or PNG. |
| *Spot colour plates, 1 bit halftone* | Black and white, tints as the dots of a screen. TIFF or PNG. |
| *Spot colour plates, 1 bit, fax compression* | As the 1 bit plates, with the compression CCITT group 4. TIFF. |
| *Spot colour plates, 1 bit halftone, fax compression* | As the halftone plates, with that compression. TIFF. |

The halftone uses the **Screen frequency** and **Screen angle** of each spot colour, which are set in the
colour editor (see [Color window](color_dock_widget.md)). A colour without a screen frequency gets
150 lines per inch, or an eighth of the resolution when that is less, at 45 degrees.
The resolution has to be at least eight times the screen frequency: 1200 dpi for 150 lines per inch.
Otherwise a message names the resolution which is needed, and no file is written.

With **Show templates**, a template which was given a spot colour is on the plate of that colour
(see [Template extras](template_extras.md)). Other templates and the grid are not on the plates.
An image object with a spot colour is on the plate of its colour.

When the map has a coordinate reference system, the TIFF files carry the position of the image and that
reference system. PNG plates do not.


### Save as job

**Save as job...** writes the settings of the dialog as a job file (.json) for the
[job runner](job_runner.md). The job opens the map file and exports the same area with the same scale,
resolution, mode, page format, page overlap and the options for templates, grid and overprinting.
Its output is a PDF, or a PNG image for the image export, named after the job file and written beside it.
For a printer the job writes a PDF on the same paper.

The button is there for printing, PDF and image export, not for KMZ. The job reads the map file, so the
map has to be saved first; when the map has changes which are not saved, a message says that the job
will use the file as it was last saved. The colours, the tiles and the plates of the image export are not
part of the job.


### SVG

**File > Export as... > SVG...** asks for a file and writes the print area of the map as an SVG file,
at the scale of the map: the width and the height of the picture are those of the print area in
millimetres. Lines and areas become paths in the screen colours of the map. Texts become paths too, so
they look as on the map but cannot be edited as text. Hidden symbols, helper symbols and templates are
not exported. The command has no options; set the print area in the print dialog before.


### DXF with cross-reference table

**File > Export as... > Geospatial vector data** with a file name which ends in .dxf writes a DXF file
whose layers are named after the symbols.
**File > Export as... > DXF with cross-reference table...** gives the layers and colours which
a table names instead. It needs [GDAL](gdal.md). It asks for the table, then for the DXF file, then
*Export only the symbols which the table lists?*: **Yes** leaves all other symbols out, **No** writes them
on their usual layers.

The table is a text file (.crt or .txt, UTF-8) with one row per symbol:

```
; symbol   layer          colour
101        contours       3
102        "index contours"
505.1      paths          1
```

A row has the number of the symbol, the name of the layer and, if wanted, a colour, separated by spaces or
tabs. A layer name with spaces stands in double quotes. The colour is a colour index of DXF from 1 to 255;
without it the symbol keeps its own colour. Empty lines and lines which begin with `;` are ignored.
A symbol number with `.0` at its end is the same as without it. When a number has two rows, the first
counts. Lines which are not a row are skipped, and a warning after the export says how many.
A table without a row stops the export with a message, and no file is written.

This table is of another kind than the [CRT files](crt_files.md) which assign symbols.


### Part of the map

**File > Export as... > Part of the map...** writes the objects inside a boundary as a new map file.
The boundary is one of:

- **The selected lines and areas**, when path objects are selected. The boundary objects themselves are
  not exported.
- **A named extent**, one of the [extents](extents.md) of the map.
- **A rectangle**, given by **Left**, **Top**, **Right** and **Bottom** in millimetres on the map. The
  fields begin with the extent of the selection, or of the whole map. **Top** and **Bottom** count
  downwards from the origin of the map, so they have the opposite sign of the y coordinate which the
  status bar shows.

All objects of the current part are taken and cut at the boundary, as **Tools > Crop...** cuts them.
The new map has the scale and the georeferencing of the map, and of its symbols and colours those which
the objects use. Templates, extents, print settings and the other parts are not carried over.
The map which is open is not changed.

The file dialog offers the map formats which can be saved; a name without an extension gets .foom.


### Objects

**File > Export as... > Objects...** writes some objects as a new map file, whole. It asks which:
**The selection**, or **The objects of the selected symbols**, which are the objects of the current part
whose symbols are selected in the symbol window. The file is made as for **Part of the map...**.


### Spot colour view

**View > Spot colour view** shows one plate in the map window, as a proof before plates or separations are
written. The submenu has *Off* and an entry for every spot colour of the map.
With a colour chosen, the window shows only what is printed in that colour, in the colour itself:
full where the colour is printed full, lighter for tints, and white where a colour with knockout covers it.
Templates, the grid and the editing aids are shown as usual.

The spot colour view and **View > Overprinting simulation** exclude each other: choosing one turns the
other off. The choice is not saved with the map. It goes back to *Off* when its colour is deleted or is
no spot colour any more, and the submenu is disabled while the map has no spot colours.
