---
title: Topology Commands
keywords: Topology, Join, Smooth, Rectangular, Buildings, Generalize, Overshoot, Intersection, Vertices
parent: Checking the Map
last_modified_date: 28 November 2026
nav_order: 0.3
---

The submenu **Map > Topology** holds commands which mend and tidy the geometry of line and area objects:
they join lines, smooth them, square the corners of buildings, close areas, trim line ends and work on
the places where objects cross.

| Command | Works on | Asks for |
| --- | --- | --- |
| **Join lines...** | the selected lines | a distance |
| **Smooth...** | the selected lines and areas | a tolerance and what to keep |
| **Make rectangular...** | the selected closed lines and areas | an angle and a reference line |
| **Generalize buildings...** | the selected closed lines and areas | the kind of generalization |
| **Close areas...** | all objects, the objects of symbols, or the selection | the scope |
| **Areas anticlockwise...** | all objects, the objects of symbols, or the selection | the scope |
| **Remove overshoots and undershoots...** | the selected lines and areas | a tolerance |
| **Intersections...** | the selected lines and areas | what to do at a crossing |
| **Remove duplicate vertices** | the selected lines and areas | nothing |
| **Lengthen line text...** | the selected texts which follow a line | a distance or a percentage |

All lengths are millimetres on the map. A command which works on the selection is greyed until fitting
objects are selected, and the status bar says what it needs. Objects among the selection which the
command cannot treat are left as they are.

Every command is one step of **Edit > Undo**. A changed object keeps its symbol and its tags.

The faults which these commands mend are found by the [map check](map_check.md) and by the commands of
[Selection queries](selection_queries.md).


### Join lines

**Join lines...** makes one line of lines which meet end to end. It needs at least two selected objects.

**Join ends closer than:** is the largest distance between two ends which are still joined, 0.25 mm
at first.

Two lines are joined when they have the same symbol, both are open and of one piece, and an end of the one
lies within the distance of an end of the other. The nearest ends are joined first, and a line which
was joined goes on joining at its other end, so that a chain of pieces becomes one line. The two ends
become one vertex halfway between them. Areas and closed lines are not touched.

When fewer than two open lines are selected, the program says *Select at least two open line objects.*


### Smooth

**Smooth...** removes the small unevenness of a line and turns it into flowing curves. It works on the
selected line and area objects.

| Field | Meaning |
| --- | --- |
| **Tolerance:** | How far the smoothed line may leave the drawn one, 0.01 to 100 mm, 0.10 mm at first. Vertices are removed as long as the line stays within this distance. |
| **Keep corners sharper than:** | Keeps every vertex where the line turns by more than the angle (1 to 179 degrees, 30 at first) as a corner. Off at first. |
| **Keep where the curvature changes direction** | Keeps the vertices where a left bend becomes a right bend or the reverse. Off at first. |
| **Contour lines: keep the height within** | Keeps a contour on its height, see below. |

The ends of an open line and its dash points are always kept. Between the kept vertices the line becomes
a sequence of curves which pass smoothly through the vertices which remain; at a kept corner the line
keeps its bend. A straight piece between two corners stays straight.

The contour option needs a terrain grid (see [Elevation grids](elevation_grids.md)); without one the box
is greyed. With it, the smoothed contour may nowhere lie further from its own height on the grid than
the drawn line did at that place, by more than the tolerance, which is given in centimetres of height
(0 to 1000, 3 cm at first). Where it would, vertices of the drawn line are kept until it does not.
The height of a contour is the number in its tag `ele`, or else the middle value of the grid heights
along it; a line outside the grid is smoothed as without the option.
Smooth contours in this way where a plain smoothing would cut through the small bends of re-entrants
and spurs.


### Make rectangular

**Make rectangular...** squares outlines which are meant to have right angles, such as buildings.
It works on the selected closed lines and areas; of an area with holes the outer outline is squared
and the holes stay.

| Field | Meaning |
| --- | --- |
| **Angle tolerance:** | How far a side may be off the main direction, or off the direction across it, and still be turned into it: 0 to 90 degrees, 15 at first. |
| **Align to the first selected line** | Takes the main direction from a reference line instead of from the object. |
| **Place at distance from it:** | Moves the squared object so that its nearest side along the reference line lies at this distance from the line, 0 to 100 mm. |

Without a reference line the main direction of an object is the direction of most of its outline, counted
by length. Every side within the tolerance of that direction or of the direction across it becomes exactly
parallel or square to it; sides which follow one another in one direction become one side. A side outside
the tolerance, such as a cut-off corner, keeps its direction. Curves become straight pieces.

For a reference line, select the line first and then the buildings, with at least two objects in all.
The direction is that from the first vertex of the line to its last. The reference line is not changed.

An object is skipped when fewer than three sides would remain, when its outline would cross itself or when
its area would change by more than 20 percent. The skipped objects are listed with their symbol number
and the reason after the others have been changed.


### Generalize buildings

**Generalize buildings...** simplifies the outlines of the selected closed lines and areas in one of two ways.

#### Simplify outlines

**Simplify outlines** removes the vertices which change the outline little.

| Field | Meaning |
| --- | --- |
| **Keep corner vertices (dash points)** | Never removes a dash point. On at first. |
| **Angle limit:** | Removes a vertex where the outline turns by less than this angle, 0 to 45 degrees, 1 at first. |
| **Offset tolerance:** | Removes a vertex which lies nearer than this to the straight line between its two neighbours, 0 to 10 mm, 0.10 mm at first. |
| **Compensate the area** | Scales the simplified outline about its centre so that its area is that of the original. On at first. |

The vertex which matters least is removed first, and at least three vertices stay. Curves become straight
pieces. Holes stay as they are.

#### Replace by rectangles

**Replace by rectangles** puts the smallest rectangle which holds an outline, in any direction, in the
place of the outline, scaled about its centre to the area asked for. Holes are dropped.

| Field | Meaning |
| --- | --- |
| **Mode:** | See the list below. |
| **Number in the series:** | For the series: the number of rectangles, 1 to 50. |
| **Area:** | The area of the result as a percentage of the area of the objects, 20 to 500, 100 at first. |

- *Each object by its own rectangle*
- *All objects by one rectangle*: one rectangle about all selected objects, with the sum of their areas.
  It has the symbol of one of them, so select objects of one symbol.
- *All objects by a series of rectangles*: that rectangle, cut across its long side into equal
  rectangles side by side.
- *Each object by an L-shaped rectangle*: the rectangle of each object less a rectangular notch
  at one of its corners, chosen so that the shape differs least from the object. An object which fits a plain
  rectangle better gets the plain rectangle.


### Close areas

**Close areas...** closes every open outline of area objects, by a straight side from the last vertex
to the first. Objects whose symbol also draws a line, closed outlines and other objects are not changed.

**Apply to:** gives the scope: **All objects** of the current map part, **Objects of the selected symbols**
(the symbols selected in the symbol pane) or **Selected objects**, which is chosen when the dialog opens
with a selection.


### Areas anticlockwise

**Areas anticlockwise...** gives the outlines of area objects one direction: the outer outline runs
anticlockwise as seen on the map, the outlines of holes clockwise. Outlines which run the other way are
reversed. The look of an area does not change. The scope is chosen as for **Close areas...**.


### Remove overshoots and undershoots

Where a line should end on another object, it often ends a little beyond it or a little before it.
**Remove overshoots and undershoots...** mends both among the selected objects. It needs at least two
selected lines or areas, and it changes only open lines of one piece; the other selected objects are what
the lines are measured against.

| Field | Meaning |
| --- | --- |
| **Remove overshoots** | An end which crosses another selected object and goes on for less than the tolerance is cut back to the crossing. |
| **Remove undershoots** | An end which, drawn on straight by at most the tolerance, would meet another selected object is moved to that object. |
| **Tolerance:** | 0 to 10 mm, 0.25 mm at first. |

A line which already ends exactly on another object is not changed.


### Intersections

**Intersections...** works on every place where two of the selected lines or area outlines cross.
It needs at least two selected lines or areas. **At each intersection of the selected paths:**

- **Insert vertex** adds a vertex to both objects at the crossing, unless one is there already.
  The list beside it chooses a *Normal point* or a *Dash point*.
- **Cut lines** cuts both objects at the crossing into separate objects. Objects of several parts,
  such as areas with holes, are not cut.
- **Add point object of symbol** with the number of a symbol puts a point object on every crossing and
  leaves the lines as they are. The symbol is the point symbol which is selected in the symbol pane.
  Without one the choice is greyed and reads *Add point object (select a point symbol first)*.

**Include touching objects** also counts the places where an object ends on another without crossing it.
On at first.


### Remove duplicate vertices

**Remove duplicate vertices** removes from the selected lines and areas every vertex which lies on the
same place as the vertex before it. A dash point or another mark of the removed vertex passes to the
vertex which stays. There is no dialog.


### Lengthen line text

A text which follows a line needs a line which is at least as long as the text. The map check
reports the texts whose line is shorter, and **Edit > Select line text objects with too short a line**
selects them.
**Lengthen line text...** makes the lines of the selected texts longer.

| Field | Meaning |
| --- | --- |
| **By distance:** | The added length, 0.1 to 1000 mm, 5.0 mm at first. |
| **By percentage:** | The added length as a percentage of the length of the line, 1 to 1000, 20 at first. |

The length is added where the text needs it: at the end of the line for a text aligned to the start,
at the start for a text aligned to the end, and half at each end for a centred text. A straight end is
drawn on in its direction; a curved end gets a straight piece in the direction in which the curve ends.
A text on a closed line is left alone, and the program says so.

The dialog offers the values of the last use again as long as the map stays open.
