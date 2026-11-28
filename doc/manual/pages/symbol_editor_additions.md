---
title: Symbol Editor Additions
keywords: Symbols, Symbol editor, Taper, Mid symbol, Line text, Font weight, Box framing, Irregular pattern
parent: Colors and Symbols
last_modified_date: 28 November 2026
nav_order: 0.65
---

The symbol editor opens with **Edit** in the context menu of the [symbol pane](symbol_dock_widget.md),
or by a double click on a symbol. This page describes the settings which FOOM adds to it, tab by tab.
The other settings are described with the symbol pane.

As every change in the symbol editor, these settings take effect with **OK** and are not steps of
**Edit > Undo**.


### All symbols: the minimum gap

The tab **General** has **Minimum gap to other objects:**, in millimetres on the map (0 to 50).
The [legibility check](legibility_check.md) then requires this gap around the objects of the symbol in
place of its own value. At 0 the field shows *as in the legibility check* and the check's value holds.


### Line symbols

The settings are on the tab **Line settings**, under the heading **Taper**.

#### Taper

A taper makes the mid symbols of a line smaller toward one end or both, for example for a line of
shrinking dots or ticks.

| Setting | Meaning |
| --- | --- |
| **Taper the mid symbols:** | *None*, *Toward the end*, *Toward both ends* or *Toward the start*. Start and end are those of the drawn line. |
| **Last symbol size:** | The size of the smallest mid symbol, in percent of its full size (1 to 100). |
| **Taper the spacing too** | The distances between the mid symbols shrink with the symbols. |
| **Taper the line width too** | The line itself becomes narrower in the same way. |

The mid symbols of one line go from their full size to the last symbol size in equal steps, counted by
symbol. *Toward both ends* has the full size in the middle of the line.

**Taper the spacing too** keeps the first and the last mid symbol where they are and sets the others
between them. It has no effect on a dashed line, where the mid symbols belong to the dashes.

**Taper the line width too** works for a line which is not dashed and which has no pointed line ends on an
open path; other lines keep their width.

OCD files have no taper toward the start: on export it is written as a taper toward the end, and the
export says so in a warning.

#### Secondary mid symbol

Besides **Start symbol**, **Mid symbol**, **End symbol** and **Dash symbol**, a line symbol has the tab
**Secondary mid symbol**. A symbol drawn there takes turns with the mid symbol along the line: the first
spot has the mid symbol, the second the secondary one, and so on. With several **Mid symbols per spot:**
all symbols of a spot are the same. An empty secondary mid symbol changes nothing.

#### Preferred drawing tool

**Preferred drawing tool:** names the tool which starts when the symbol is chosen in the symbol pane:
*Draw paths*, *Draw circles and ellipses*, *Draw rectangles*, *Draw free-handedly* or
*Fill bounded areas*. With *None* no tool is started for the symbol.
The tool does not start while an object is being edited, or when the symbol is hidden or protected.

#### Dashes of symbols from OCD files

A dashed line symbol which is read from an OCD file keeps the way in which that format sets dashes along
a line, so that its lines look as the file meant them. FOOM applies it to single dashes without mid
symbols:

- a line always has at least one gap; the number of dashes is the one which fits the line best, the gaps
  keep their length and the dashes share the rest;
- the dash at each end of the line has the end length of the file; with an end length of 0 the line
  begins and ends with a gap;
- a corner point ends the pattern and begins it again; a dash point carries the middle of a dash.

There is no setting for this in the editor. A symbol which is made in FOOM sets its dashes as described
with the symbol pane.


### Area symbols

A pattern fill of points has two more rows on its tab:

- **Random variation:** takes two percentages (0 to 100), the first along the rows of the pattern and the
  second across them. Each element of the pattern is moved from its place in the grid by a random amount,
  at most the given share of half the distance to the next place.
- **Minimum distance:** is the clear space, in millimetres, which two elements keep between them whatever
  the variation. Where the size of the elements and this distance fill the grid, the pattern stays regular.

No element is left out. The pattern is the same whenever the map is drawn, and it runs on across the
border of two neighbouring objects of the same symbol. Line patterns have no variation.


### Text symbols

#### Text settings

- **Font weight:** is a weight from 100 (thin) over 400 (normal) and 700 (bold) to 900 (black), in steps
  of 100, for fonts which have such weights. At 0 the field shows *From bold* and the box **bold**
  decides.
- **Word spacing:** is the width of the space between words in percent; 100 is the font's own.
- **Frame symbol:** names a point symbol which is drawn at the centre of every text of this symbol,
  turned with the text, such as a sign around a number. As everywhere, the colours decide what lies on
  top.

#### Line text

**Text along a line (line text)** turns the symbol into one for texts which follow a path.
**Alignment along the line:** says where the text stands:

| Part of the entry | Meaning |
| --- | --- |
| *Bottom* | The letters stand on the line. |
| *Middle* | The line runs through the middle of the capital letters. |
| *Top* | The capital letters hang from the line. |
| *start*, *centre*, *end* | The text begins at the start of the line, is centred on it, or ends at its end. |
| *whole line* | The letters are spread over the whole length of the line. |

**Space the letters closer on slanted lines (legacy mode)** sets the text closer together on a slanted or
curved line, by up to a tenth. Symbols which are read from OCD files have it switched on, so that their
texts fit their lines; a symbol made in FOOM has it off.

The preview of the editor shows a line text on an arc. With such a symbol active, **Write text** first
draws the path and then takes the text. A text which is longer than its path is found by
**Edit > Select line text objects with too short a line** and by the map check, and
**Map > Topology > Lengthen line text...** makes its path longer.

Switching the setting off draws the existing line texts of the symbol as ordinary texts at the start of
their paths; switching it on does not change texts which have a single anchor.

#### Framing

The tab **Framing** has a third kind beside **Line framing** and **Shadow framing**:
**Box framing** fills a rectangle in the framing colour behind the text. The rectangle is the box around
all lines of the text, made larger by **Left offset:**, **Right offset:**, **Top offset:** and
**Bottom offset:**, each in millimetres.

#### Indents

The tab with the compatibility settings has, under **Indents**, **First line:** and **Other lines:**, in
millimetres. They move the start of the first line of a paragraph and of its other lines to the right
and shorten the lines of a text box accordingly. Indents apply to left-aligned and justified text only.
