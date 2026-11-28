---
title: Contours
keywords: Elevation, Contours, Form lines, Index contours, Depressions, Merge contour lines
parent: Elevation
last_modified_date: 28 November 2026
nav_order: 0.3
---

**Elevation > Contours...** traces contour lines on the map's terrain grid and adds them to the map as
line objects. **Elevation > Merge contour lines...** joins pieces of contour lines of the same height,
for instance where the contours of two neighbouring grids meet.

The contours need a terrain grid, see [Elevation grids and point clouds](elevation_import.md).
The [elevation wizard](elevation_wizard.md) draws the same contours as part of its run.


### The two sets

The dialog *Contours* has two sets of lines, which can be made in the same run:

- **Unsmoothed contours** (on at first) follow the grid as it is.
  They show every detail of the data, its noise included.
- **Smoothed contours** (off at first) are traced on a copy of the grid which is smoothed once,
  and the lines themselves are smoothed. With **Convert to curves** (on at first) they become curves.

Each set has these fields:

- **Smallest interval**, for the smoothed set **Form line interval**: the height between two lines.
  The list offers 0.1, 0.25, 0.5, 1, 1.25, 2, 2.5, 3, 4 and 5 m; another value can be typed.
  At first it is 1 m for the unsmoothed and 2.5 m for the smoothed set.
- **Main interval**: lines whose height is a multiple of it are contours. 5 m at first.
- **Index interval**: lines whose height is a multiple of it are index contours. 25 m at first.
- **Separate depression symbols**: closed lines around lower ground get symbols of their own.

Under the fields, each set shows how many heights it will draw: *25 level(s) in the range*.
The number follows the interval and the range as they are changed, so a too fine interval is seen
before the lines are made.


### The range of heights

**Lowest level** and **Highest level** limit the heights which are drawn, for both sets.
They start at the lowest and the highest height of the grid.

The heights drawn are the multiples of the smallest interval.
The first is the first multiple above the lowest height of the grid:
a line at exactly the lowest height of the grid would have no ground below it.
A **Lowest level** above that is drawn itself when it is a multiple of the interval.
With a grid from 212.0 to 220.0 m and an interval of 1 m, the lines are 213 to 220;
with **Lowest level** 215 and **Highest level** 218 they are 215, 216, 217 and 218.

When no line lies in the range, FOOM says *No contour lies in the chosen range.* and draws nothing.


### The lines

The lines are added to the current map part and selected.
The lines of both sets together are one step of **Edit > Undo**.

A line is closed when it lies wholly inside the grid, and open where it reaches the edge of the grid
or void cells. Every line runs with the higher ground on its left.

Each line has the [tag](object_tags.md) `ele` with its height in metres, such as `512.5`.
A closed line around lower ground has the tag `depression` with the value `yes` as well,
whether or not it gets a symbol of its own.


### The symbols

The lines take symbols which FOOM finds in the map by their number, or adds to the map when they are missing:

| Lines | Unsmoothed | Smoothed | Added as |
|-------|------------|----------|----------|
| of the smallest interval | 10050.0 | 10060.0 | *Form line*, dashed, 0.10 mm wide |
| of the main interval | 10051.0 | 10061.0 | *Contour*, 0.14 mm wide |
| of the index interval | 10052.0 | 10062.0 | *Index contour*, 0.25 mm wide |

With **Separate depression symbols**, depressions take the symbols 10050.1 to 10052.1 and 10060.1 to 10062.1,
which are added with the same look. The names of the added symbols end in *, depression* and *, smoothed*
where that applies.
An index contour is a line whose height is a multiple of the index interval;
of the others, a contour is a line whose height is a multiple of the main interval.

A symbol which is added is drawn in the first colour of the map whose name contains *brown*.
A map without such a colour gets a new colour *Brown* at the top of its colour list.

Because the symbols are found by number, they can be changed after the first run
(their width, their colour, their name) and later runs use them as they are.
To draw the lines with the contour symbols of the map's symbol set instead,
select them and use **Switch symbol**.


### Merge contour lines

**Elevation > Merge contour lines...** works on the line objects of the current map part whose symbols
are selected in the symbol pane. Select the contour symbols there first.

It asks for **Join ends closer than (mm)**, a distance on the map, 0.01 mm at first.
Two open lines are joined when

- they have the same symbol,
- they have the same value of the tag `ele` (lines without the tag are joined among themselves), and
- an end of one lies within the distance of an end of the other.

The nearest ends are joined first, and a line is turned round when needed.
Lines of different heights are never joined, even where their ends touch.

The small distance joins ends which lie on the same place, as the pieces of a contour do where two grids
or two runs meet. A larger distance also closes gaps, but along the edge of a grid it may join
pieces which only end near each other.

All joins together are one step of **Edit > Undo**. The status bar reports the number of joins,
or *No contour lines to merge.*
For joining lines of any kind see [Topology](topology.md).


### Limits

- The contours are made from the terrain grid only.
- The whole grid is traced; to draw a part, crop the grid first or set the range of heights
  (see [Grid utilities](elevation_grids.md)).
- The lines are simplified: a vertex is left out when the line stays within half a cell of the grid without it.
- A fine interval on a large grid gives very many objects. Look at the number of levels before **OK**.
