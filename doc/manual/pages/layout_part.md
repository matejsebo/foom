---
title: Layout Part and Graphic Objects
keywords: Layout, Map parts, Graphic objects, Object style
parent: Layout and Output
last_modified_date: 28 November 2026
nav_order: 0.1
---

A printed sheet carries more than the map: a title, a legend, a scale bar, logos, a frame.
FOOM keeps these in the *layout part*, a [map part](map_parts.md) with a role of its own.
Its objects are ordinary points, lines, areas, texts and [images](image_objects.md). They are drawn with
the map's symbols and colours and are printed with the map, but the commands which work on the map
content leave them alone.

**Map > Create layout part** adds a part named *Layout* at the end of the list of parts and makes it the
current part. A map has one layout part at most, so the command is disabled while the map has one.
It is one step of **Edit > Undo**.

The layout part is also made when it is needed: by the [generators](generators.md) which write to it,
by **Import layout...**, and when an OCD file is opened which holds layout objects or images.


### Working in the layout part

Choose *Layout* in the map part toolbar to draw and edit in the layout part, as in any other part.

**Edit > Move to layout** moves the selected objects of the current part to the layout part.
**Edit > Move to map** moves the selected objects of the layout part to the first part which holds map content.
Each needs a selection and is one undo step. **Move to layout** is enabled while another part is current,
**Move to map** while the layout part is current.

**View > Hide layout** hides the layout part and shows it again. A hidden layout is not drawn on the
screen and is in no print and no export; the print dialog names the hidden part and asks before it goes on
(see [Printing and export](print_output.md)). When the layout part is the current part as it is hidden,
the first part with map content becomes current, so that new objects stay visible.
Hiding is not an undo step.


### What treats the layout differently

The layout is part of every print, PDF and image export, and **Map > Change map scale...** scales its
objects with the rest of the map. These commands leave it out:

- **Map > Rotate map...** turns the layout objects only with **Include layout objects**, which is off at
  first and is enabled when the map has a layout part. The other commands of **Map > Transform** each have
  an option of their own for the layout objects, see [Map transforms](map_transforms.md).
- **Map > Check map** and **Map > Check legibility...** do not look at layout objects
  (see [Map check](map_check.md) and [Legibility check](legibility_check.md)).
- **File > Export as... > Geospatial vector data** writes no layout objects, and no layer for a symbol
  which only the layout uses.
- A legend with **Only symbols which are used** counts the objects outside the layout, so its own samples
  do not make a symbol used. The name index lists no text of the layout, and *the extent of the map
  objects* of the generators is taken without it.


### Saving and importing a layout

A layout which serves several maps, such as a club's frame with its logos, can be kept in a file of its own.

**File > Layout > Save layout...** writes the layout part as a map file (.foom, .omap or .xmap; a name
without an extension gets .foom). The file has one part, the layout, with the symbols its objects use,
their colours, and the scale and georeferencing of the map. The command needs a layout part.

**File > Layout > Import layout...** adds the objects of the layout part of such a file to this map's
layout part, which is made when the map has none. The objects keep their coordinates on the sheet,
whatever the scale and georeferencing of the two maps. A symbol of the file which equals a symbol of the
map is not added a second time. The import is one undo step; the symbols which it added stay after an undo.
A file without a layout part is refused with a message, and the map is left as it is.


### Graphic objects

Every object has a symbol, and a change of the symbol changes all its objects. A title or a logo line
often needs a look of its own instead. A *graphic object* is an object with a private copy of its symbol:
the copy belongs to that object, does not appear in the symbol window, and is not changed when the
symbol it was copied from is edited.

**Edit > Convert to graphic** gives every selected object its own copy of its symbol, as one undo step.
The parts of a combined symbol are copied too, so the object depends on no symbol of the symbol window.
An object which is the only user of a private symbol already is left alone.
The status bar says how many objects were converted.

A graphic object is drawn and printed as before, in the colours of the map, and can be in any part.
When it is selected, the symbol window keeps its selection, so no tool draws with a private symbol.
Copied to another map, a graphic object brings a symbol of its own along. A duplicate shares the private
symbol with its original until one of the two is converted again.
A private symbol which no object uses any more is removed when the map is saved, as soon as no undo or redo
step could bring it back into use.


### Object style

**Edit > Object style...** is enabled when the selected objects share one private symbol, which is the
case for a single graphic object and for its duplicates. The dialog shows what the symbol has:

| Group | Fields |
| --- | --- |
| **Line** | **Colour**, **Width** in millimetres (at least 0.01 mm) |
| **Fill** | **Colour** |
| **Text** | **Colour**, **Font**, **Size** in millimetres (at least 0.1 mm) |

**Line** is shown for a line symbol and for the line parts of a combined symbol, **Fill** for an area
symbol and the area parts of a combined symbol, **Text** for a text symbol. The values are those of the
symbol, or of its first line part and its first area part; **OK** sets them on all line parts and all area
parts. The colours are chosen from the colours of the map. A point symbol has nothing to set here, and
the dialog says so.

**OK** changes the selected objects only: objects which share the old symbol and are not selected keep it.
The change is one undo step. Without a changed value nothing happens.

**Symbol editor...** closes the dialog and opens the symbol editor on the private symbol, for everything
the dialog does not have, such as dashes, patterns and the elements of a point symbol. A change made in the
symbol editor applies to every object which shares the symbol and cannot be undone.
