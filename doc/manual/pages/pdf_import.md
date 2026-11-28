---
title: Importing PDF Files
keywords: Import, PDF, Vector, Text, Colours, Symbols
parent: Templates and Data
last_modified_date: 28 November 2026
nav_order: 0.58
---

FOOM imports the vector content of one page of a PDF file as map objects: filled shapes become area objects,
stroked paths line objects and text text objects. This brings a map which exists only as a PDF, or a drawing
such as a plan or a logo, into a map where it can be edited.

**File > Import...** of a `.pdf` file opens the *Import PDF* dialog.
The objects are added to the current map part, with new colours and symbols for them.
The whole import is one step of **Edit > Undo**.

The import makes objects, not a [template](templates.md): the page is not shown as a picture under the map.
It is available when FOOM was built with its PDF reader.


### The dialog

| Field | Meaning |
| --- | --- |
| **Page** | The page to import, with its size in millimetres. One page is imported at a time; run the import again for another page. |
| **Scale of the PDF** | The scale at which the page is drawn. It starts at the scale of the map. With another scale the content is enlarged or reduced, so that a distance on the ground stays the same: a page drawn at 1:15000 comes into a map of 1:10000 one and a half times as large. |
| **Centre of the page at** | Where the middle of the page goes: **The map's origin**, **The centre of the view**, or **This point (mm)** with x and y in millimetres on the map. |
| **Make text objects** | Checked: the text of the page becomes text objects. Unchecked: text is left out. |

Under the fields the dialog states how much the page covers on the ground, in metres, and on the map,
in millimetres, at the chosen scale.


### What becomes of the content

| On the page | In the map |
| --- | --- |
| A filled shape | An area object. The parts of a shape with holes become one object with holes. |
| A stroked path | A line object, with the curves kept as curves. |
| Text | A text object for each run of letters on one line, left-aligned on its baseline and rotated as on the page. |
| An embedded picture, a shading, a pattern fill | Nothing. The import counts them and says so afterwards. |
| Invisible text, such as the text layer of a scanned page | Nothing. It is counted too. |

A page which is a scan, or a map which was exported as a picture, has no vector content: the import says so
and adds nothing. Such a page can only serve as a picture: convert it to an image file and open that
as a template.

Layers of the PDF are not kept as layers: what the page draws is imported into the current map part.
Clipping on the page is not applied, so shapes which the page shows only in part come in whole.


### Colours and symbols

The objects do not get symbols of the map's symbol set, because a PDF does not say what its shapes mean.
The import makes its own symbols and colours:

- A colour is made for every colour of the page. A spot colour of the PDF at full tone becomes a spot colour
  under its name. A CMYK colour keeps its CMYK values, every other colour its RGB value; both are named by
  their RGB value, such as `#3c8c3c`.
  A transparent colour keeps its opacity and has it in its name, such as `#3c8c3c 50%`.
- An area symbol *PDF area* is made for every fill colour.
- A line symbol *PDF line* is made for every combination of colour, line width, cap, join and dash.
  A dash pattern with more than one dash and gap is reduced to its first dash and gap, and the import says so.
- A text symbol *PDF text* is made for every combination of font, bold, italic, size and colour.
  The font is taken by its name and must be installed on the computer to look as on the page.

The names say what a symbol is, such as *PDF line 0.25 mm #3c8c3c*.
The symbols are numbered after the highest symbol number of the map.
To bring the objects to the symbols of the map, select them by symbol and use **Switch symbol**,
or write a [CRT file](crt_files.md) and apply it with **Symbols > Load CRT file...**.


### Position and georeferencing

The import does not read georeferencing from a PDF. The page is placed by the scale and by the point which
is given for its centre, upright on the map sheet. To bring it into place on a georeferenced map,
import it, select the imported objects, and then move, rotate or scale them, or use the commands of
[Map transforms](map_transforms.md).


### Messages after the import

The import lists what it left out: the number of embedded images, shadings, pattern fills and invisible
text runs, the dash patterns which were simplified, and letters which the PDF does not map to characters
and which are therefore missing in the texts.

The `import-pdf` step of the [job runner](job_runner.md) does the same import without the dialog.
