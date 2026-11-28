---
title: Colour Tools
keywords: Colors, Swatch, CMYK, Load colours, Colour usage, Unused colours, Color group, Blend mode
parent: Colors and Symbols
last_modified_date: 28 November 2026
nav_order: 0.7
---

FOOM adds to the [colour window](color_dock_widget.md) the button **More**, whose menu holds four tools:
**Import swatch...**, **Load colours from file...**, **Colour usage...** and **Delete unused colours...**.
The colour editor, which opens by a double click on a colour, has two more settings:
**Color group** and **Blend mode**.

The four tools are not steps of **Edit > Undo**. Each of them ends with a message which sums up what it
did; the details of the message list the colours by name.


### Import swatch...

**More > Import swatch...** gives the map's colours the CMYK values of a swatch text file
(`*.txt` or `*.csv`), for example the values which a printer recommends for a paper.

The file is a table in text form:

```
No;Name;Cyan;Magenta;Yellow;Black;Overprint;Opacity
1;Black;0;0;0;100;1;100
2;Brown;0;56;100;18;0;100
```

- The header is the first row with a cell `Name` (capitals or not). Rows above it are skipped.
- The cells are separated by tabs when the header has a tab, else by semicolons, else by commas.
- The four cells after the name are cyan, magenta, yellow and black in percent.
  When the header has two more cells, they are the overprint setting (0 or 1) and the opacity in percent.
  A cell before the name is taken as a number of the colour and not used; further cells are not read.
- A row whose four ink cells are not all numbers is skipped, so titles and empty rows do no harm.
  A decimal comma is read where commas do not separate the cells. Values are held to 0 to 100.
- The text is UTF-8, with or without a byte order mark; a file which is not valid UTF-8 is read as Latin-1.

A row goes to the map colour of the same name; capitals and spaces at the ends do not count, and of
several rows with one name the first counts. The dialog says how many colours the file has and offers:

| Option | Meaning |
| --- | --- |
| **Take the overprint setting of spot colours** | A spot colour, or a colour mixed from spot colours, gets its knockout switched off where the file says 1 and on where it says 0. |
| **Take the opacity** | The colours take the opacity of the file. |
| **Add the colours which the map does not have** | A row without a colour of its name becomes a new colour at the bottom of the list, in the order of the file. |

A colour which took its CMYK values from its spot colours or from its RGB values has values of its own
afterwards. The message counts the colours updated, unchanged, added and not in the map.


### Load colours from file...

**More > Load colours from file...** takes the colours of another map file (any format which FOOM opens).
After the file it asks how:

- *Replace: colours of the same name take the file's definition and order*. A colour which both have
  takes everything from the file: the values, the spot colour settings, the knockout, the opacity, the
  colour group, the blend mode and the spelling of the name. A colour which the map lacks is added.
  Afterwards the list has the file's colours in the file's order, followed by the colours which only the
  map has, in their old order.
- *Append: add only the colours which the map does not have*. The new colours come at the bottom of the
  list in the file's order; the map's colours stay as they are.

Colours are matched by name, without regard to capitals and to spaces at the ends. The map's colours stay
the same colours for the symbols, the objects and the templates which use them, and no colour is deleted.
A colour mixed from spot colours refers to the map's spot colours of the same names afterwards.

The message says how many colours were changed and added; its details list the colours changed,
unchanged, already in the map, added, only in the map and left out.

#### Through a cross-reference table

The next question is **Go through a cross-reference table of colour numbers?** Answer **No** to match by
name alone. A table serves when the two maps name the same colours differently, as maps in two languages
do, and both came from OCD files, whose colours have numbers. FOOM keeps these numbers with the colours.

The table is a text file (`*.ocdCrt`, `*.crt` or `*.txt`) with one row per line: the number of a colour in
the file, then the number of the colour in the map which it goes to.

```
10;1
11;2
13;-1
```

- The two numbers are separated by tabs, spaces, a semicolon or a comma. Further cells are ignored.
- The target -1 means that the colour is not loaded.
- Of several rows for one colour the first counts. Empty lines are skipped; other lines which are not two
  numbers are skipped too, and a message says how many.

A colour of the file which the table lists goes to the map colour of the target number, whatever the
names; when no map colour has that number, it is added with it. Colours which the table does not list,
or which have no number, are matched by name. When two colours of the file go to one map colour, the
first is taken and the other is left out.


### Colour usage...

**More > Colour usage...** says how many colours the map has and how many of them are not used.
The details have one line per colour, in the order of the list, with the symbols below it:

```
Black: 2 symbol(s), 3 object(s)
  501 Road
  502 Track
Spot brown: mixed into Brown 50%
Green: not used
```

A colour is used when a symbol draws in it (hidden symbols and helper symbols count),
when a template is printed on its plate (see [Template extras](template_extras.md)),
or when a colour which is used is mixed from it.


### Delete unused colours...

**More > Delete unused colours...** lists the colours which are not used in that sense and asks whether to
delete them. **Yes** deletes them all. When every colour is used, it says so.


### Color group

The colour editor has the list **Color group**: *Automatic*, *Black*, *Brown*, *Blue*, *Green*, *Yellow*,
*Purple* and *Other*. The [legibility check](legibility_check.md) uses the group: it tests gaps only
between objects of one colour group.

With *Automatic* FOOM finds the group itself and shows it in brackets. It takes the group from a colour
word in the name (black, brown, blue, green, yellow, purple, violet or magenta), and from the CMYK values
when the name has none. Set the group by hand where this goes wrong, for example for a colour with a name
in another language and unusual values.


### Blend mode

**Blend mode** in the colour editor says how a colour is combined with the colours below it in output:

| Mode | Meaning |
| --- | --- |
| *Normal* | The colour covers what lies below it, as far as its opacity goes. |
| *Multiply* | The colour is multiplied with what lies below it, so that lower colours show through and the result is darker than both. |
| *Darken* | Of the colour and what lies below it, the darker value is taken. |

Blend modes are applied in raster output and in the CMYK plates. The screen and vector graphics draw such
a colour as a normal colour. When a map with such colours in use is printed or exported as vector graphics,
FOOM names the colours and asks whether to continue; choose raster graphics to have them blended
(see [Print and output](print_output.md)).

The colour group and the blend mode are saved in FOOM's own map files. OCD files hold neither.
