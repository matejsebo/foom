---
title: Comparing and Updating Symbols
keywords: Symbols, Compare, Update, Symbol descriptions, CSV, Replace font, Replace colour, Renumber
parent: Colors and Symbols
last_modified_date: 28 November 2026
nav_order: 0.6
---

The **Symbols** menu has commands which work on the whole symbol set, or on the symbols selected in the
[symbol pane](symbol_dock_widget.md):

- **Compare with file...** reports how the symbols and colours differ from those of another map file.
- **Update from file...** takes changed and new symbols from another map file.
- **Export symbol descriptions...** and **Import symbol descriptions...** write and read the names and
  descriptions of the symbols as a table.
- **Replace font...**, **Replace colour...** and **Renumber symbols...** change many symbols at once.

In all of them a symbol is known by its number, such as 101 or 101.1.
None of these commands is a step of **Edit > Undo**: save the map before a change which may have to be
taken back.


### Compare with file...

**Symbols > Compare with file...** asks for a map file (any format which FOOM opens), then for the options:

| Option | Meaning |
| --- | --- |
| **Only the symbols used in this map** | Symbols of this map which no object uses are left out. |
| **List identical symbols** | The symbols which are the same in both maps are listed as well. |
| **Compare descriptions** | A different description counts as a difference. On at first. |
| **Compare colours** | The colours are compared as well. On at first. |

The report opens in a window of its own. **Copy** puts the text on the clipboard, **Save...** writes it
as a text file. It has these parts, each only when it has entries:

- the symbols which only this map has, and those which only the other map has
  (the latter whatever the first option says);
- the symbols which differ, each with what differs: *type*, *name*, *description* or *definition*.
  *definition* stands for everything else, such as widths, distances and colours.
  When the type differs, nothing else is compared;
- the identical symbols;
- the colours which only one of the maps has, the colours which differ, and a line which says that the
  colours common to both maps are in another order.

Symbols are matched by number, colours by name. A colour of a symbol counts by its values, not by its
name, so a colour which differs makes the symbols drawn in it differ in their definition.
The command changes nothing in the map.


### Update from file...

**Symbols > Update from file...** brings the symbol set up to the state of another map file without
taking anything away. It asks for the map file and then for **Scale the new definitions to:**, a
percentage (100 leaves the sizes as they are in the file).

Each symbol of the file is looked up in the map by its number:

- A symbol which the map has, and which differs, is replaced by the file's definition, with its name and
  description. It keeps its place in the symbol pane, its objects, and whether it is hidden or protected.
- A symbol which the map lacks is added after the map's symbols.
- A symbol which is the same in both is left alone.

The colours which the new definitions need come with them: a colour which equals one of the map is shared,
any other is added to the map's colours.
With a scale other than 100 every symbol of the file is taken, scaled, also where the map's symbol is
the same.

The report lists the changed and the added symbols and counts the unchanged ones.
Symbols which only the map has stay, and no object gets another symbol. To exchange the whole set and
assign symbols anew, use **Symbols > Replace symbol set...** (see
[Symbol Replacement Dialog](symbol_replace_dialog.md)).


### Symbol descriptions as a table

**Symbols > Export symbol descriptions...** writes a CSV file with one row per symbol:

```
number;name;description
101;Contour;A line which joins points of equal height.
102;Index contour;"Every fifth contour; drawn thicker."
```

The file is UTF-8 text with semicolons between the fields and a header row. A field which holds a
semicolon, a quotation mark or a line break is put in quotation marks, with quotation marks in it
doubled.

**Symbols > Import symbol descriptions...** reads such a file and gives every symbol whose number stands
in a row the name and the description of that row. The header row is skipped. The message afterwards says
how many symbols changed, which numbers of the file no symbol has, and how many rows had fewer than three
fields and were skipped.

This serves to translate a symbol set: export the table, translate the second and third column, and
import it into the same set. It also serves to edit many descriptions in a spreadsheet.


### Replace font...

**Symbols > Replace font...** gives text symbols another font. **Replace:** lists the fonts which the
map's text symbols use, **With:** every font of the computer.
With **Only the selected symbols** the change is limited to the symbols selected in the symbol pane;
when none is selected, nothing changes.
The status bar says how many symbols changed. Sizes and styles stay.


### Replace colour...

**Symbols > Replace colour...** makes symbols draw in another colour of the map. **Replace:** and
**With:** each list the map's colours. Every part of a symbol which is drawn in the first colour is drawn
in the second afterwards: lines, fills, patterns, the point symbols on lines and the framing of texts.
**Only the selected symbols** limits the change as above.

The first colour stays in the colour table. When no symbol uses it any more, **More > Delete unused
colours...** in the colour window removes it (see [Colour tools](color_additions.md)).


### Renumber symbols...

**Symbols > Renumber symbols...** numbers the symbols anew in the order which they have in the symbol
set: the first symbol gets **First number:**, each next one that number plus **Step:**.
The new numbers have one part only, so 101.1 may become 102.
With **Only the selected symbols** the selected symbols are numbered and the others keep their numbers.

The favourites, the [symbol groups](symbol_tree.md) and the [status sets](status_sets.md) follow the
new numbers. FOOM does not check that the new numbers differ from the numbers which the other symbols
keep; choose the first number and the step so that they do.


### Choosing the symbols

The symbols for **Only the selected symbols** are selected in the symbol pane, by clicking or with
**Select symbols > Select by property...** of its context menu, which finds symbols by colour, font, type,
status or number pattern (see [Symbol groups and favourites](symbol_tree.md)).

The symbol editor has new settings as well; they are described in
[Symbol editor additions](symbol_editor_additions.md).
