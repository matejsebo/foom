---
title: Arranging Objects
keywords: Tools, Align, Distribute, Vertex type, Dash point, Virtual gap, Group, Crop
parent: Editing and View Additions
last_modified_date: 28 November 2026
nav_order: 0.25
---

This page describes the commands of the **Tools** menu which line objects up, set the type of their
vertices, hold them together as groups and crop them to a shape.
The drawing tools and the commands which change the shape of objects are in
[Drawing and editing additions](editing_tools.md).

The commands work on the selected objects in the current map part, and each is one step of **Edit > Undo**.


### Align and distribute

The submenu **Tools > Align** moves the selected objects into line. The extent of an object is the box
around its vertices; the width of its symbol does not count. For a text it is the text box, or the anchor
of a text without a box.

The six align commands need two or more objects. The object which was selected first stays where it is,
and every other object is moved so that its extent meets that of the first:

| Command | Moves the objects | Until they share |
| --- | --- | --- |
| **Align left** | left or right | the left edge |
| **Align centers horizontally** | left or right | the centre between left and right |
| **Align right** | left or right | the right edge |
| **Align top** | up or down | the top edge |
| **Align centers vertically** | up or down | the centre between top and bottom |
| **Align bottom** | up or down | the bottom edge |

To choose the object which stays, click it first and add the others with Shift.

**Distribute horizontally** and **Distribute vertically** need three or more objects.
The two outermost objects stay, and the ones between are moved along the direction until the centres of
all extents lie at equal distances.


### Vertex type

The submenu **Tools > Vertex type** gives every vertex of the selected lines and areas one type.
The handles of curves are not vertices and are left alone.

| Type | Effect |
| --- | --- |
| **Normal** | A plain vertex |
| **Dash point** | A dashed line starts its pattern anew at the vertex, and a line symbol with a dash symbol places it there, as with dash points drawn by the [Draw paths](toolbars.md) tool |
| **Corner point** | Is drawn as a dash point. It is a type of its own because OCD files have corner vertices beside dash vertices; a corner point is written to such a file as a corner vertex |
| **Virtual gap** | The line symbol is not drawn from this vertex to the next one. The object keeps its shape and its length, and the fill of an area stays; only the line, or the border of an area, has a gap |

The types exclude each other: setting one removes the others.

**Keep first and last vertex** is checked at first. While it is checked, the commands leave the two ends
of every line, and of every part of an object, as they are.

The commands set all vertices of the selected objects at once.
**Tools > Object information...** lists the type of every vertex of an object.
Virtual gaps are read from OCD files and written to those of version 12 and later.


### Groups

A group holds objects together, such as the lines of a stairway or a frame with its grid and numbers.
A group changes nothing in how the objects are drawn. An object belongs to one group at most,
and groups are saved with the map.

**Tools > Group...** needs two or more selected objects and asks for a name, which may stay empty.
The objects become a new group; objects which were in another group leave it.

With the **Edit objects** and **Edit lines** tools, a click on an object of a group selects the whole group
in the current map part. Alt+click selects the one object alone. A click with Shift, which adds one
object to the selection or takes it away, and the selection box do not follow groups.

**Tools > Select group** adds to the selection every object of the groups to which the selected objects
belong. **Tools > Ungroup** takes the selected objects out of their groups; objects of the group which
are not selected stay grouped.

The name of an object's group is shown by **Tools > Object information...**.
**Tools > Rectangle box...** and **Tools > Stairway...** make a group of what they draw.


### Crop

**Tools > Crop...** cuts the objects of the current map part along a shape and removes what lies outside
it, or, as a hole, what lies inside. The [Clip area and Erase area](toolbars.md) tools do this for the
selection by one area; this command works on the whole part or on chosen symbols, takes lines and
several shapes, and takes a rectangle by its numbers.

#### Objects to crop

- **All objects**: every object of the part.
- **Objects of the symbols selected in the symbol pane**: only those; all other objects are left alone.

Objects of hidden and of protected symbols are never cropped.

#### Cropping shape

- **The selected lines and areas**: the shape is what the selected objects enclose together.
  An open line is closed by a straight line between its ends. Select the shapes before the command;
  the choice is greyed when no line or area is selected. The shapes themselves are not cropped.
- **A rectangle**: **Left:**, **Top:**, **Right:** and **Bottom:** in mm of map coordinates.
  The y values grow downwards here, the opposite of the map coordinates in the status bar.
  The fields start with the extent of the selection, or of the whole map when nothing is selected.

#### Options

- **Delete the cropping objects** removes the selected shapes after the crop. It is for selected shapes only.
- **Crop a hole** removes what lies inside the shape and keeps the rest.

Areas are clipped to the shape, and lines are cut where they cross its edge. Point objects and texts are
kept or removed whole, by the place of the point or of the text's anchor.

Without **Crop a hole**, everything outside the shape goes, also objects far away from it.
Check the two choices under **Objects to crop** before pressing **OK**.
