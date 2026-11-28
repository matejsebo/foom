---
title: Generators
keywords: Scale bar, North lines, Legend, North arrow, Grid, Graticule, Name index, Trim marks, QR code, Regenerate
parent: Layout and Output
last_modified_date: 28 November 2026
nav_order: 0.4
---

A *generator* makes a piece of the sheet from a few parameters: a scale bar, north lines, a legend,
a north arrow, a coordinate grid, a graticule, an index of names, trim marks or a QR code.
The generators are in **Map > Generate**. What a generator makes are ordinary objects (lines, areas, texts,
a point), which can be edited like any others. They form one object group, which remembers its parameters,
so that **Map > Regenerate** can build it anew when the map has changed.


### Running a generator

Each command of **Map > Generate** opens a dialog with the parameters of the generator.
After **OK** the result is made as one step of **Edit > Undo**. Where it goes depends on the generator:

| Generator | Part | Place |
| --- | --- | --- |
| **Scale bar...**, **Legend...**, **Name index...**, **QR code...** | layout part | a click: the top left corner |
| **North arrow...** | layout part | a click: the centre of the arrow |
| **Trim marks...** | layout part | the corners of the print area or of an extent |
| **North lines...**, **Grid...**, **Graticule...** | map content | the whole outline chosen with **Clip to** |

The [layout part](layout_part.md) is made when the map has none. North lines, grid and graticule are map
content: they go to the first part which holds map objects, turn with the map and are part of an export of
geospatial vector data.

For the generators which are placed by a click, a dashed box of the size of the result follows the pointer
after **OK**, and the status bar says what to do. A click places the result; **Esc** or the choice of
another tool cancels, and nothing is added. When the parameters cannot give a result, the message comes
right after the dialog. The other generators add their result at once.

Afterwards the new group is selected in its part, which is the current part then, and the status bar
gives the number of objects.

#### The group

The objects of a result are one group, named after the generator: they are selected and moved together.
Every object carries the tags `generator` and `params`, which the [tag editor](object_tags.md) shows;
they hold the kind of generator and its parameters.

#### Symbols

Most dialogs have the fields **Line symbol (none: automatic)**, **Area symbol (none: automatic)** or
**Text symbol (none: automatic)**, which take a symbol of the map. Without a symbol, the generator makes
symbols for the group, which do not appear in the symbol window (see *Graphic objects* in
[Layout part](layout_part.md)): a line of 0.15 mm, a plain area and a text of 2.5 mm, all in the darkest
colour of the map. A map without colours gets a colour *Black*.

Where a generated object lies over map objects, the colours which stand above its colour in the colour
table cover it, as for every object.

#### Clip to

North lines, grid and graticule fill an outline, chosen with **Clip to**:

- *The extent of the map objects*: the bounding box of all objects outside the layout part.
- *The selected closed path*: the outline of a closed path which is selected when the command is called.
  Select it before opening the dialog. The outline is kept with the group, so the path may be deleted
  afterwards.

Each line is cut at the outline. A line which leaves the outline and enters it again gives several objects.


### Regenerate

**Map > Regenerate** rebuilds every generated group of which an object is selected, from the parameters
the group remembers. All groups are rebuilt in one undo step, and the status bar says how many.
It is the way to bring a group up to date:

- a scale bar after the scale of the map has changed. After **Map > Change map scale...** FOOM asks whether
  to rebuild the scale bars of the map;
- a north arrow, a grid or a graticule after a change of the georeferencing;
- a legend after symbols were added, renamed, hidden or come into use;
- a name index after texts were added or moved;
- trim marks after their extent was changed;
- north lines, grid or graticule over *the extent of the map objects* after the map has grown.

A group which was moved is rebuilt where it is now when it is one of those placed by a click.
North lines, grid, graticule and trim marks go back to the place their parameters give.

Changes made by hand to the objects of a group are lost by **Regenerate**. The automatic symbols are made
anew, so a look given to them with **Edit > Object style...** is lost too; name symbols of the map in the
dialog for a lasting look. A group taken apart with **Tools > Ungroup** is not rebuilt any more.
The parameters of an existing group cannot be changed in a dialog: delete the group and run the
generator again.

The [job runner](job_runner.md) runs the generators with its steps `generate` and `regenerate`.


### Scale bar

| Field | Unit | Default | Meaning |
| --- | --- | --- | --- |
| **Style** | | *Alternating blocks* | *Alternating blocks*: a frame with every other division filled. *Line with ticks*: a base line with a tick at each division. |
| **Length (0: automatic)** | m | 0 | The length on the ground. |
| **Divisions** | | 5 | From 1 to 50. |
| **Show the scale as a ratio** | | on | A text such as *1:10 000* below the bar. |
| **Contour interval (0: not shown)** | m | 0 | A text such as *Contour interval 5 m* below the bar. |
| **Line symbol (none: automatic)**, **Area symbol (none: automatic)**, **Text symbol (none: automatic)** | | automatic | See *Symbols* above. |

The automatic length is the largest of 1, 2 and 5 times a power of ten metres which is at most 60 mm
on paper: 500 m at 1:10 000 and at 1:15 000, 200 m at 1:4 000.
The bar is 1.2 mm high. Labels stand above its start, each division and its end; the last one has the
unit, metres, or kilometres from 2000 m on. A bar which would be shorter than 1 mm or longer than 2 m on
paper is refused with a message.


### North lines

| Field | Unit | Default | Meaning |
| --- | --- | --- | --- |
| **Spacing on the ground (0: default)** | m | 0 | The distance between two lines, measured across them. |
| **Angle, clockwise from up** | degrees | 0 | Turns the lines, from -180 to 180. |
| **Clip to** | | *The extent of the map objects* | See *Clip to* above. |
| **Line symbol (none: automatic)** | | automatic | Automatic is the line symbol with the number 601 when the map has one, and the automatic line otherwise. |

The lines run straight up the sheet, which is magnetic north on a map that is rotated to magnetic north;
the angle is for a map which is drawn to another north. One of the lines would pass through the origin of
the map, so north lines generated again fall on the same places.

The default spacing is 120 m for a symbol set whose ID begins with *ISSprOM* and 300 m for one whose ID
begins with *ISOM*; for other symbol sets it is 120 m at scales larger than 1:7 500 and 300 m otherwise.
Lines which would be less than 0.5 mm apart on the map, and more than 5000 lines, are refused.


### Legend

| Field | Unit | Default | Meaning |
| --- | --- | --- | --- |
| **Point symbols**, **Line symbols**, **Area symbols**, **Text symbols** | | on | The kinds of symbols which are listed. |
| **Only symbols which are used** | | off | Lists only symbols which have an object outside the layout part. |
| **Include hidden symbols** | | on | |
| **Show the symbol number** | | off | Puts the number before the name. |
| **Headings from the symbol groups** | | on when the map has symbol groups | See below. |
| **Sample width**, **Sample height** | mm | 10, 5 | The box of a sample. |
| **Space between rows** | mm | 1 | |
| **Label width** | mm | 45 | A longer name is wrapped. |
| **Column height (0: one column)** | mm | 0 | A new column begins when the next row would pass this height. |
| **Text symbol (none: automatic)** | | automatic | The symbol of the labels. |

The legend has one row per symbol, in the order of the symbol window, with a sample of the symbol and its
name. Helper symbols are left out. The sample of a point symbol stands in the middle of the box; a line
symbol gets a horizontal line as long as the box is wide, and longer when a full period of its dashes or
two of its mid symbols need more; an area symbol gets a rectangle of the size of the box; a text symbol
the text *Abc*. A combined symbol is shown as an area when it has an area part, and as a line otherwise.
The label begins 2 mm right of the sample. A row is as high as the sample or the label, whichever is
higher. A further column begins the sample width, the label width and 5 mm right of the column before.

With **Headings from the symbol groups** the rows follow the top-level groups of the
[symbol tree](symbol_tree.md) in their order: the name of the group in bold, then the symbols of the group
and of its subgroups. A symbol which is in several groups is listed under the first of them. The symbols in
no group follow at the end without a heading. A heading is never the last row of a column.

When no symbol passes the filters, a message says so.


### North arrow

| Field | Unit | Default | Meaning |
| --- | --- | --- | --- |
| **Design** | | *Arrow* | *Arrow*: a shaft with a filled head. *Compass needle*: a rhombus whose north half is filled. *Line with a barb*: a shaft with a barb on one side. |
| **Height** | mm | 15 | The height of the whole figure, from 2 to 500 mm. |
| **Points to** | | *Magnetic north* | *Magnetic north*, *True north* or *Grid north*. |
| **Letter N above the tip** | | on | |

The arrow is one point object with a symbol of its own, in the darkest colour of the map.
Magnetic north is straight up the sheet. For true north the arrow is turned by the declination of the
[georeferencing](georeferencing.md), for grid north by the angle between grid north and magnetic north.
After a change of the georeferencing, **Regenerate** turns the arrow.


### Grid

The grid consists of lines of constant easting and northing in the projected coordinates of the map.

| Field | Unit | Default | Meaning |
| --- | --- | --- | --- |
| **Easting spacing (0: automatic)** | m | 0 | The distance between the lines of constant easting. |
| **Northing spacing (0: as easting)** | m | 0 | |
| **Easting offset**, **Northing offset** | m | 0 | A line stands at the offset and at every multiple of the spacing from it. |
| **Lines of constant easting**, **Lines of constant northing** | | on | The two families of lines. |
| **Vertices where lines cross** | | off | Gives every line a vertex where it crosses a line of the other family. |
| **Labels at the frame** | | on | The coordinate in whole metres at both ends of each line, 1 mm beyond the end. |
| **Clip to** | | *The extent of the map objects* | See *Clip to* above. |
| **Line symbol (none: automatic)**, **Text symbol (none: automatic)** | | automatic | See *Symbols* above. |

The automatic spacing is the smallest of 1, 2 and 5 times a power of ten metres which is at least 40 mm
on paper: 500 m at 1:10 000, 1000 m at 1:15 000, 200 m at 1:4 000.
On a map without a coordinate reference system the grid uses the local coordinates of the georeferencing.
Lines which would be less than 0.5 mm apart on the map, and more than 2000 lines of a family, are refused.


### Graticule

The graticule consists of meridians and parallels. It needs a map whose
[georeferencing](georeferencing.md) gives latitude and longitude.

| Field | Unit | Default | Meaning |
| --- | --- | --- | --- |
| **Interval (0: automatic)** | minutes of arc | 0 | The distance between two meridians and between two parallels. |
| **South bound (all 0: automatic)**, **North bound**, **West bound**, **East bound** | degrees | 0 | The lines are drawn between these bounds. |
| **Lines** | | on | Off gives the labels alone. |
| **Labels at the frame** | | on | |
| **Clip to** | | *The extent of the map objects* | See *Clip to* above. |
| **Line symbol (none: automatic)**, **Text symbol (none: automatic)** | | automatic | See *Symbols* above. |

The automatic interval is the smallest of 1, 2, 5, 10, 15, 20 and 30 seconds, the same numbers of minutes,
and 1, 2, 5 and 10 degrees for which two parallels are at least 40 mm apart on paper: 15 seconds at
1:10 000, 2 minutes at 1:50 000. The automatic bounds are those of the outline, widened by one interval.

A line stands at every multiple of the interval inside the bounds. The lines follow the projection of the
map, so they may be curved, and are cut at the outline. A label stands where a line meets the outline,
1 mm outside it. It gives degrees and minutes with the letter N, S, E or W, and seconds too when the
interval is not a whole number of minutes. A line which ends at a typed bound inside the outline has no
label there. More than 2000 lines are refused.


### Name index

The name index lists the names on the map in alphabetical order, each with the cells in which it is found.

| Field | Unit | Default | Meaning |
| --- | --- | --- | --- |
| **Text symbol numbers (empty: all)** | | empty | The numbers of the text symbols whose texts are names, separated by commas. |
| **Cells** | | *Letters and numbers* | *Letters and numbers*: cells of a fixed size on the sheet. *Latitude and longitude*: cells of the graticule. |
| **Left edge of column A**, **Top edge of row 1** | mm | the top left corner of the map objects | Where the cells begin, on the map. |
| **Cell width**, **Cell height** | mm | 50 | For *Letters and numbers*. |
| **Cell size, latitude and longitude** | minutes of arc | 1 | For *Latitude and longitude*. |
| **Names per column** | | 40 | |
| **Column width** | mm | 60 | The distance from one column of the index to the next. |
| **Text symbol (none: automatic)** | | automatic | |

The names are the text objects outside the layout part, without generated texts. A line break in a name
counts as a space. The cell of a text is the one which holds its anchor point. With *Letters and numbers*
the columns of cells are lettered from the left, A to Z, then AA and so on, and the rows are numbered from
the top, so a cell is called *B2*. A text left of column A or above row 1 is in no cell and is left out.
**Top edge of row 1** is measured downwards from the origin of the map, so it has the opposite sign of the
y coordinate which the status bar shows.
With *Latitude and longitude* a cell is named by the latitude and longitude of its corner; this needs a
georeferencing which gives them.

Texts which read the same are one entry with all their cells. The entries are sorted as the language of
the program sorts, numbers by their value, so *Hut 9* comes before *Hut 10*. The result is one text object
for every column of the index. Each line holds the name, a tabulator and the cells. The automatic text
symbol has its tab stop 20 mm before the next column; a text symbol of the map needs a tab stop of its own.

The index names the cells but does not draw them.
When no text of the chosen symbols lies in a cell, a message says so.


### Trim marks

Trim marks show the print shop where to cut the sheet.

| Field | Unit | Default | Meaning |
| --- | --- | --- | --- |
| **Trim rectangle** | | *The print area* | The print area of the map, or one of its [extents](extents.md). |
| **Bleed** | mm | 3 | How far the print goes beyond the cut, from 0 to 100 mm. |
| **Length of the marks** | mm | 5 | From 1 to 100 mm. |
| **Bleed rectangle** | | on | A rectangle the bleed outside the trim rectangle. It is left out when the bleed is 0. |
| **Line symbol (none: automatic)** | | automatic | |

At each corner two marks continue the two edges outwards. They begin 2 mm outside the corner, or at the
bleed when that is more. The marks lie outside the trim rectangle, so they are printed only on a sheet
which is larger than it: print an area which holds the marks.
**Regenerate** takes the print area or the extent as it is then.
A map without a print area needs an extent, and a message says so.


### QR code

| Field | Unit | Default | Meaning |
| --- | --- | --- | --- |
| **Text or address** | | empty | What the code holds, such as the address of a web page. It must not be empty. |
| **Module size** | mm | 0.5 | The side of one square of the code, from 0.1 to 20 mm. |
| **Quiet zone, in modules** | | 4 | The clear border around the code, from 0 to 20 modules. |
| **Error correction** | | *M (15 %)* | *L (7 %)*, *M (15 %)*, *Q (25 %)* or *H (30 %)*: the share of the code which may be damaged. |
| **White background** | | on | A white rectangle under the code and its quiet zone. |
| **Area symbol (none: automatic)** | | automatic | The symbol of the dark squares. |

The code takes the smallest size which holds the text at the chosen error correction. A longer text and
a higher error correction give more squares. The smallest code has 21 squares a side: with the defaults it
covers 14.5 by 14.5 mm with its quiet zone. A text which is too long for a QR code is refused; at *L* the
limit is 2953 bytes.

All dark squares are one area object. The place which is clicked is the top left corner of the quiet zone.

The white background is drawn in a colour *White*, which must stand directly below the colour of the code
in the colour table. When no white colour stands there, FOOM adds one; it stays in the colour table after an
undo. With the background the code can be read over map content. Colours above the colour of the code,
such as the overprint colour of courses, still print over it.
