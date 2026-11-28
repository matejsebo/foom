---
title: Drawing and Editing Additions
keywords: Tools, Drawing, Editing, Lasso, Stairway, Reshape, Mirror, Interpolate, Move parallel, WKT
parent: Editing and View Additions
last_modified_date: 28 November 2026
nav_order: 0.2
---

This page describes the drawing tools and the object commands which FOOM adds to the **Tools** menu,
and the two commands for well-known text in the **Edit** menu.
The older tools are described in [Toolbars](toolbars.md) and [Tools menu](tools_menu.md).
Aligning, vertex types, groups and cropping are in [Arranging objects](editing_arrange.md),
typed vertices in [Numeric entry](numeric_entry.md).

The commands work in the current map part. Each is one step of **Edit > Undo**, and the objects which
a command makes or changes are selected afterwards. A command which cannot do its work says why in a
message and changes nothing. The commands of this page have no toolbar buttons and no shortcuts at first;
[Shortcuts](shortcuts.md) can give them one. Most of the dialogs keep their values until the map is closed.


### Lasso selection

**Tools > Lasso selection** selects by an outline of any shape. Drag around the objects and release:
the objects of the current map part inside the outline are selected. With Shift held, their selection
is toggled instead. The tool stays active for the next outline.

Whether an object which is only partly inside counts is the choice **Rectangle selection:** of the
settings, which the selection box of the edit tools follows too (see [Shortcuts and settings](shortcuts.md)).
Objects of hidden and of protected symbols are not selected.


### Rectangle box and stairway

Both tools draw their footprint with the [Draw rectangles](toolbars.md) tool: the first two corners
give one side, the last corner the depth. The objects they make share a new group
(see [Arranging objects](editing_arrange.md)), so a click selects them all.

**Tools > Rectangle box...** draws a frame of the active symbol, with a grid of cells and numbers
when wanted. It needs a line, area or combined symbol. The dialog starts from the same values every time.

| Field | Meaning |
| --- | --- |
| **Corner radius:** | Rounds the corners of the frame, in mm. 0 gives sharp corners |
| **Cell width:**, **Cell height:** | The size of a cell, in mm. *No grid* (0) in either leaves the frame empty. The cells are fitted to the frame: their number is the frame's size over the cell size, rounded |
| **Grid line symbol:** | The symbol of the lines between the cells. *- none -* takes the symbol of the frame |
| **Number the cells** | Writes a number into the top left corner of every cell of the grid, row by row from the first corner drawn |
| **Count from the bottom** | Starts the numbers in the last row instead of the first |
| **Number text symbol:** | The text symbol of the numbers |
| **Un-numbered cells:** | So many cells at the end of the count show the text below instead of a number |
| **Text of un-numbered cells:** | That text; it may be empty |

**Tools > Stairway...** asks for the **Tread depth (mm):** on the map (0.05 to 20, at first 0.5) and
needs a symbol with a line. The first side of the footprint is the first tread. Lines of the active
symbol are repeated from it to the opposite side, at equal distances as near to the tread depth as the
footprint allows.

**Tools > Leave rectangles open** is a switch for the **Draw rectangles** tool: while it is checked,
a rectangle of a line symbol is drawn without its closing side. A rectangle of a symbol with an area
stays closed. The rectangle box and the stairway do not follow the switch.


### Frame around map

**Tools > Frame around map...** adds a closed rectangle of the active line or area symbol around
everything the map holds. The dialog asks for the margin in mm (0 to 100) by which the frame lies outside
the extent of the map's objects. A map without objects gets no frame.


### Points along a line

**Tools > Points along a line...** places point objects of the active point symbol along a line which
is drawn for the purpose. The dialog is that of **Tools > Distribute points along path**
(see [Toolbars](toolbars.md)): the number of points, whether points lie on the ends, and their rotation.
Then draw a path as with the **Draw paths** tool. When the path is finished, the points are placed along it
and the path itself is not kept. The tool stays active for the next path.


### Shape of a given size

**Tools > Shape of a given size...** places circles, ellipses, lines and rectangles of exact measures.
It needs a line, area or combined symbol.

| Field | Meaning |
| --- | --- |
| **Shape:** | *Circle*, *Ellipse*, *Line* or *Rectangle* |
| **Unit:** | *mm on the map* or *m on the ground*, converted by the map scale |
| **Radius:** | Of a circle |
| **First axis:**, **Second axis:** | The full lengths of the axes of an ellipse |
| **Length:** | Of a line |
| **Width:**, **Height:** | Of a rectangle |
| **Angle:** | Turns the shape, in degrees counter-clockwise. At 0 a line runs to the right and the width of a rectangle lies across the sheet |

After **OK**, every click on the map places one shape of the active symbol: a line starts at the click,
the other shapes are centred on it. Esc ends the tool.


### Freehand smoothing and joining

**Tools > Freehand smoothing** sets how a line drawn with the **Draw free-handedly** tool is smoothed
when the mouse button is released: *Off*, *Slight*, *Medium* (the choice at first) or *Strong*.
A smoothed line is thinned and turned into curves; the stronger the choice, the fewer vertices stay and
the farther the line may leave the drawn track (0.05, 0.1 and 0.2 mm on the map). *Off* keeps straight
segments.

**Tools > Join while drawing** joins a line to its neighbour when it is finished. While it is checked,
a new open line whose end lies within 0.25 mm on the map of an end of another open line of the same symbol
becomes one object with that line. It joins with one line at most; closed lines and lines of other symbols
are left alone.

Both choices are remembered by the program.

How a drag at a vertex shapes a curve of the **Draw paths** tool is a choice of the settings:
**Bézier curves:** on the **Editor** page, see [Shortcuts and settings](shortcuts.md).


### Text along a line

A text symbol whose settings have **Text along a line (line text)** checked writes its text along a path.
With such a symbol active, **Write text** first draws the path, as the **Draw paths** tool does.
When the path is finished, type the text; it is shown along the path as it is typed.
Enter or Esc finishes the text, and so does a click on the map. Ctrl+Esc cancels it.
**Alignment along the line:** in the symbol says where on the path the text stands.

A path which is too short for its text is found by **Edit > Select line text objects with too short a line**
(see [Selection queries](selection_queries.md)) and lengthened by **Map > Topology > Lengthen line text...**
(see [Topology commands](topology.md)).


### Inserting a character by its code

While a text is written or edited with **Write text**, the small toolbar beside the text has
**Insert glyph...** (*Insert a character by its code*) after the alignment buttons.
It opens the *Insert Glyph* dialog:

- **Character code (hex):** takes the Unicode number of a character as hexadecimal digits, such as `00E9`.
  **Character:** shows the character in the font of the text symbol, and a message says when the digits
  are no character.
- **Special characters:** is a table of characters which are often needed and are on few keyboards:
  the degree, plus-minus and multiplication signs, dashes and quotation marks, arrows, fractions
  and others. A click on one puts its code into the field; its tool tip gives the code.

**OK** puts the character at the cursor of the text, in place of the selected characters if there are any.


### Reshape

**Tools > Reshape** replaces a stretch of a line or of an area border by a newly drawn one.

1. Click or drag on the line or border where the new stretch shall start. The start must lie on the object,
   within the snap distance of the settings. Where several objects are near, a selected one is taken.
2. Draw the new stretch as with the **Draw paths** tool, straight or curved.
3. Finish it on the same object.

The part of the object between the two ends is replaced by what was drawn. On a closed line or border the
shorter way round is replaced; hold Alt while finishing to replace the longer one.
The object keeps its symbol and its tags. The tool stays active.


### To polyline and to curve

**Tools > To polyline...** replaces the curves of the selected lines and areas by straight segments.
**Tolerance (mm):** is how far the segments may lie from the curve, on the map; a smaller value gives
more vertices. Objects without curves are left alone.

**Tools > To curve...** does the opposite: the straight segments become curves through the same vertices.
No vertex is moved, and segments which are curves already stay as they are.

- **Convert all segments (contours)** rounds every segment.
- **Keep the straight parts (roads)** leaves a segment straight when it is much longer than the usual
  segment of the object (four times the median length), and rounds the bends between.
- **Tangent length factor:** changes how round the curves are: 0 gives the natural curve through the
  vertices, larger values fuller bends, negative ones curves which stay nearer to the straight segments
  (-0.5 to 2).
- **Keep the angle at the start and end of open lines** lets a line leave its ends in the direction of its
  first and last segment.
- **Keep a corner where the direction turns by more than:** leaves a vertex sharp when the line turns there
  by more than the angle (1 to 179 degrees, at first 90).


### Mirror, move, rotate, stretch

These commands change the selected objects by typed values. Each dialog has **Keep the original**,
which leaves the objects as they are and adds the changed copies.

**Tools > Mirror...** reflects the objects about an axis through the centre of their common extent:
**Vertical axis (swap left and right)**, **Horizontal axis (swap top and bottom)**, or **Axis at angle:**
in degrees counter-clockwise from the horizontal. A line whose symbol has marks on one side, such as a
fence, shows them on the mirrored side, as a true mirror image does.

**Tools > Move by...** moves the objects **Right:** and **Up:** by millimetres on the map;
negative values move left and down.

**Tools > Rotate by...** turns the objects by the **Angle (counter-clockwise):** in degrees,
**About the common centre** of all of them or **Each object about its own centre**.
Rotatable point objects, texts and area patterns turn with their object.

**Tools > Stretch...** scales the objects about the centre of their common extent by the
**Horizontal factor:** and the **Vertical factor:**. 1 changes nothing, 2 doubles, a negative factor
also mirrors, and 0 is refused. **Lock ratio** keeps both factors the same.


### Move parallel

Moving parallel shifts every point of a line sideways by the same distance, so that the new line runs
beside the old one. A closed line stays closed, and an area grows or shrinks evenly, its holes with it.
Both commands need a selected line or area.

**Tools > Move parallel** is a tool: drag from the selected object to the side. The status bar shows the
offset in mm while dragging, and the objects are redrawn as they will be.

**Tools > Move parallel by...** opens a window which stays open beside the map.
**Distance:** is in *mm on the map* or *m on the ground*; **Side:** is **Left of the line direction** or
**Right of the line direction**, seen along the line from its first vertex.
**Move** shifts the selected objects, **Duplicate** keeps them and adds shifted copies.
The result is selected, so pressing **Duplicate** again adds the next parallel line at the same distance.


### Interpolate

**Tools > Interpolate...** draws new lines between two selected lines or areas, for example form lines
between two contours. Both objects must be open, or both closed.

- **Number of new objects:** 1 to 20; they are spaced evenly between the two.
- **Use the symbol selected in the symbol pane** gives them that symbol. Otherwise they take the symbol
  of one of the two objects, so choose a symbol when the two differ.
- **Fit curves** turns the new lines into curves; without it they consist of straight segments.

The two objects stay as they are.


### Object information

**Tools > Object information...** needs exactly one selected object and shows what the map holds of it:
its kind and symbol, the map part and its number in it, its group, its identifier, when it was created and
last changed, its rotation or text, its length and area on the map and on the ground, the colours of its
symbol, its tags, and every vertex with its coordinates in mm and its type.
**Copy** puts the text on the clipboard.


### Convert to point objects

**Tools > Convert to point objects...** replaces the selected objects by point objects of the point
symbol which is selected in the symbol pane. A line or an area becomes a point at its centre of gravity.
A text becomes a point at its anchor, moved by **Offset of texts, right:** and **Offset of texts, down:**
in mm, so that the point lands where the text's subject is. Tags and groups are kept.
Point objects in the selection are left alone, and a message says how many.


### Well-known text

**Edit > Copy as WKT** puts the selected objects on the clipboard as well-known text, one geometry per
line, in the map's projected coordinates. A point or a text gives `POINT`, a line `LINESTRING` or
`MULTILINESTRING`, an area `POLYGON` with its holes. Curves are written as short straight segments.

**Edit > Paste WKT** makes objects from well-known text on the clipboard, at the coordinates of the text.
They take the symbol which is selected in the symbol pane: points need a point symbol, lines and polygons
a line, area or combined symbol. The text may hold several geometries, also `MULTIPOINT`, `MULTIPOLYGON`
and `GEOMETRYCOLLECTION`. Heights and measures after the second number of a point are ignored, and so is a
leading `SRID=...;`: the coordinates are always read as the map's projected coordinates.
When a part of the text cannot be read or has no fitting symbol, nothing is added.
