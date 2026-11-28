---
title: Sketch
keywords: Sketch, Pen, Eraser, Note, Field work, Review
parent: Field Work
last_modified_date: 28 November 2026
nav_order: 0.3
---

The sketch is a layer of freehand strokes and notes over the map: remarks in the field, corrections for
later, comments of a reviewer. Its strokes and notes are no map objects. They are drawn on screen and left
out of print and export unless they are asked for, and each can later be turned into a map object.

The commands are in **Tools > Sketch** and on the **Sketch** toolbar, which is hidden at first and is
switched on under **View > Toolbars**.

The sketch lives in a [map part](map_parts.md) of its own, named *Sketch*, which the first stroke or note
makes. The current map part stays what it was, so drawing map objects and sketching can alternate.


### Pen

**Sketch pen** is a tool: drag to draw a stroke. Every stroke is one step of **Edit > Undo**.

**Pen colour** offers eight colours (red, orange, yellow, green, cyan, blue, magenta and black) and
**Pen width** three widths (0.25 mm, 0.5 mm and 1 mm). On the toolbar the two buttons show the colour and
the width which are chosen. The choice holds for all windows until the program is closed; notes use the
colour too.

A sketch colour which is used for the first time is added to the colours of the map, as *Sketch red* and
so on, and shows in the [color window](color_dock_widget.md). These colours stay after an undo.


### Eraser

**Sketch eraser** removes strokes and notes of the sketch. A click erases what lies under the cursor.
A drag shows its trail and erases along it when the button is released, as one step of **Edit > Undo**.

Of a stroke only the part under the eraser goes: a stroke which is crossed in the middle is left as two
strokes, and one which is touched at an end gets shorter. A note goes as a whole when the eraser touches
its marker or its text. Map objects are never touched.


### Note

**Sketch note** is a tool: click the place, type the text of the note and confirm. The note is a marker at
the place with the text beside it, in the colour of the pen. An empty text adds nothing.


### Draw sketch behind map

**Draw sketch behind map** moves the sketch colours to the bottom of the colour table, so that the map is
drawn over the sketch, or back to the top. It is grey while the map has no sketch.
The choice is kept in the file with the order of the colours. It is not a step of **Edit > Undo**.
Templates which lie behind the map stay behind the sketch.


### Manage sketch

**Manage sketch...** lists the strokes, each with its length, and the notes, each with its text.
Selecting a row moves the map to it.

**Convert to symbol** turns the selected row into a map object of the symbol chosen in **Symbol:** and
takes it off the list:

- a stroke becomes a line, or an area, for which it is closed;
- a note becomes a text at its place, or a point object at its marker with the text as the tag `note`.

The object goes into the current map part, or into the first part for map objects when the current one is
none. With a symbol of another kind nothing is converted, and the dialog says what the row can become.

**Delete** removes the selected stroke or note. Converting and deleting are each one step of
**Edit > Undo**.


### Flatten sketch to template

**Flatten sketch to template...** writes the sketch as a picture and opens the picture as a
[template](templates.md).

1. Choose the PNG file.
2. Give the **Resolution (dpi):**, from 50 to 1200, 300 at first.

FOOM draws the sketch alone, on a transparent ground with a margin of 1 mm, writes a world file beside the
image, and adds the image as the top template; hidden templates are shown again and the template window
opens. Opening the image can ask the questions which every image template with a world file asks.
The sketch itself is not changed. A sketch which would be wider or higher than 30,000 pixels at the
resolution is refused.


### Printing, and review copies

The print dialog has the option **Show sketch**, off at first, which puts the sketch into the print, the
PDF and the image export: see [the options of print and export](print_output.md).

A reviewer can be given a copy of the map in which only the sketch comes back:
see [Field copies](field_copies.md).
