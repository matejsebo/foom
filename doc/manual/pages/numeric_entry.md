---
title: Numeric Entry
keywords: Numeric entry, Coordinates, Length, Angle, Drawing
parent: Editing and View Additions
last_modified_date: 28 November 2026
nav_order: 0.1
---

The numeric entry bar adds vertices to a path from typed numbers instead of clicks:
as a position, or as a length and an angle from the vertex before.
It serves for lines whose measures are known, such as a fence of 25 m which runs due east from a surveyed
corner.

The bar is a toolbar which is hidden at first. **Edit > Numeric entry** shows and hides it,
and so does **View > Toolbars > Numeric entry**. It takes a toolbar row of its own.


### Which tools take typed vertices

The two fields and **Add** are enabled while the [Draw paths](toolbars.md) tool is active,
and with the tools which draw a path in the same way:
**Tools > Points along a line...** and **Write text** with a symbol for text along a line
(both in [Drawing and editing additions](editing_tools.md)).
With every other tool they are greyed. The rectangle and the circle tool do not take typed vertices.

A typed vertex does what a click at that place would do: the first one starts a path, the next ones
extend it by straight segments. When the tool draws dash points, a typed vertex is a dash point too.
Typed vertices and clicks can be mixed in one path, and the path is finished as always with the tool.
Backspace takes the last vertex away again, whether it was typed or clicked.
While the tool follows an existing object or picks a direction from one, a typed vertex is ignored.


### The fields

The box at the left chooses what the two fields mean.

| Mode | Map | First field | Second field |
| --- | --- | --- | --- |
| *Position* | with a coordinate reference system | **Easting:** | **Northing:** |
| *Position* | without | **X (mm):** | **Y (mm):** |
| *Length and angle* | with a coordinate reference system | **Length (m):** | **Angle (°):** |
| *Length and angle* | without | **Length (mm):** | **Angle (°):** |

- *Position* on a map with a coordinate reference system is a position in the map's projected coordinates,
  as the status bar shows them with **View > Display coordinates as...** set to projected coordinates.
  On a map without one (see [Georeferencing](georeferencing.md)) it is a position on the map sheet
  in millimetres, x to the right and y upwards, as the status bar shows map coordinates.
- *Length and angle* places the vertex at the given distance from the last vertex of the path
  which is being drawn. The length is in metres on the ground, converted by the map scale,
  or in millimetres on the map when the map has no coordinate reference system.
  The angle is in degrees, clockwise from the top of the map sheet: 0 points up, 90 to the right.
- **Add grid angle** is for *Length and angle*. It adds the angle between the top of the sheet and grid north
  to the typed angle, so that 0 points to grid north and 90 to grid east, whatever the rotation of the map.

The first vertex of a path has no vertex before it. Typed as *Length and angle*, it is refused with
*Enter the first vertex as a position.* in the status bar; start the path with a position or with a click.


### Keys

Enter in either field adds the vertex, as the button **Add** does.
Both fields must hold a number, otherwise the status bar says *Enter two numbers.*
Numbers are read as the language of the system writes them, with a decimal comma or a decimal point;
a decimal point is understood in every language.

The fields keep their numbers after a vertex was added. In *Length and angle* mode, Enter pressed again
adds another vertex of the same length and angle from the new end, which draws a row of equal steps.


### An example

A line of 25 m to grid east, starting at a known point of a map in `EPSG:32613`:

1. Choose the line symbol and the **Draw paths** tool, and show the bar.
2. Choose *Position*, type 432100 as **Easting:** and 4512300 as **Northing:**, and press Enter.
3. Choose *Length and angle*, check **Add grid angle**, type 25 as **Length (m):** and 90 as **Angle (°):**,
   and press Enter.
4. Finish the path as usual with the tool.
