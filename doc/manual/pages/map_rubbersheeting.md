---
title: Affine, Rubbersheeting and Local Transformation
keywords: Transform, Affine, Rubbersheeting, Local transformation, Point pairs, Perimeter
parent: Transforming the Map
last_modified_date: 28 November 2026
nav_order: 0.15
---

Three commands of **Map > Transform** fit the map to a reference by clicks on the map:
**Affine...** transforms the whole map evenly, **Rubbersheeting...** bends the part of the map inside a
perimeter, and **Local transformation...** pushes the map around one place.
The reference is whatever shows where the map should lie, as a rule a georeferenced
[template](templates.md) such as an aerial image or a map which is known to be right.

Each command starts a tool, which stays active until it has transformed the map or is ended.
The georeferencing does not change, and elevation grids and georeferenced templates stay where they are:
it is the objects which are brought to the right place.
The other commands of the submenu are described in [Transforming the map](map_transforms.md).


### Pairs of points

**Affine...** and **Rubbersheeting...** work with pairs of points: a point of the map and the place where
that point should be.

1. Click a point of the map, for example a path junction as the map has it.
2. Click the same point on the reference, for example the junction on the image.
3. Go on with further pairs. The status bar says which click comes next.

A pair is drawn as a circle at the point of the map and a line to a cross at the point on the reference.

| Key | Effect |
| --- | --- |
| **Enter** | Transforms the map by the pairs and ends the tool. |
| **Backspace** | Takes back the last point. |
| **Esc** | Ends the tool without a change. |

A window beside the map lists the pairs; the keyboard stays with the map.

| Column | Meaning |
| --- | --- |
| **Used** | Untick to leave the pair out. Such a pair is drawn grey. |
| **No.** | The number of the pair. |
| **x-Old**, **y-Old** | The point of the map, in metres in the map's coordinate reference system. |
| **x-New**, **y-New** | The point on the reference. |
| **Distance [m]** | The distance between the two. |

**Remove** removes the pair chosen in the table, **Remove all** all pairs, and **Transform** does what
**Enter** does. Closing the window, or **Esc** in it, ends the tool.

**Save...** writes the pairs as a points file, a text file which **Load...** reads in either tool.
Loading replaces the pairs of the table.

```
EPSG:32613
m
2
500120.00;4400310.00;500131.50;4400302.25;1;13.87
500480.00;4400650.00;500480.00;4400650.00;0;0.00
```

The first line names the coordinate system, the second the unit and the third the number of pairs.
Each further line holds the old and the new coordinates of a pair, 1 or 0 for used or not, and the
distance. Reading takes the pairs from the fourth line on and does not look at the first three.


### Affine...

The window is titled **Affine transformation**. The pairs which are used decide the transformation:

| Used pairs | Transformation |
| --- | --- |
| 1 | The map is moved. |
| 2 | The map is moved, turned and scaled evenly, so that both pairs fit exactly. |
| 3 | The map is moved, turned, scaled and sheared, so that all three pairs fit exactly. |
| 4 or more | As for three, with the best fit to all pairs. |

The table has the further column **Residual [m]**: how far the transformed point of the map lies from its
point on the reference. It is given for the pairs which are not used as well, which shows a pair that was
clicked wrongly: untick it and see whether the others then fit. From three used pairs on, the status bar
shows the largest residual in millimetres on the map.

Pairs cannot be fitted when two of them have the same point of the map, or when three or more points of
the map lie on one line; the status bar then says so and nothing changes.

**Enter** or **Transform** transforms all objects of every map part, the objects of the layout part
included. Rotatable point objects and patterns turn with the map. Templates which are not georeferenced,
extents, bookmarks and stored routes follow. The whole is one step of **Edit > Undo**.


### Rubbersheeting...

Rubbersheeting moves every point of the map by its own amount, so that the map can be corrected where it
is wrong and left alone where it is right. The window, titled **Rubbersheeting transformation**, has
three parts.

#### Rubbersheeting perimeter

Only what lies inside the perimeter is moved. When the tool starts, the perimeter is taken from the
selection: every closed path which is selected becomes a polygon of the perimeter. Without such a path the
perimeter is a rectangle around all objects of the map. It is drawn as a dashed outline, and the window
says how many polygons and vertices it has.

- **Define** adds a polygon by clicks on the map. While it is being defined the button reads **Finish**,
  and clicks add vertices instead of pairs. **Finish**, or **Enter** in the map, closes the polygon;
  it needs three vertices or more. **Backspace** takes back a vertex and **Esc** drops the polygon.
- **Remove** removes the whole perimeter.
- **Save...** and **Load...** write and read the perimeter as a text file of the same kind as the points
  file: the coordinate system, the unit, the number of polygons, then one line `x;y` for each vertex, each
  polygon ending with its first vertex again.

With several polygons, a point is inside the perimeter when it is inside any of them.

#### Rubbersheeting settings

- **Transform objects with protected symbols**: without it, objects of protected symbols stay.
- **Transform layout objects**: without it, the objects of the [layout part](layout_part.md) stay.
- **Decrease rubbersheeting near the perimeter**: the movement becomes smaller toward the perimeter and
  ends at it. Without it the movement goes on up to the perimeter and stops there at once.

All three are off at first.

#### Rubbersheeting points

The table of the pairs, as described above, with **Remove**, **Remove all**, **Load...**, **Save...** and
**Transform**.

#### What is moved

Each point of an object which lies inside the perimeter moves by a mean of the movements of the used
pairs, in which a pair counts the more the nearer it is. A point of the map which was clicked for a pair
moves exactly to its point on the reference. With one pair, everything inside the perimeter moves by that
pair.

- Points outside the perimeter stay, so an object which crosses the perimeter is moved in part.
- The handles of a curve move with their points. A text moves as a whole, by the movement at its anchor.
  No points are added to the objects.
- The stored routes of the [route analysis](route_analysis.md) follow. Templates, extents and bookmarks
  stay.

To hold the map where it is right, add pairs there with both clicks at the same place.

The order of work:

1. If only a part of the map is to change, draw a closed path around it and select it.
2. Choose **Map > Transform > Rubbersheeting...**.
3. Click the pairs, and set the options.
4. Press **Transform** or **Enter**.

The status bar then says how far the points were moved at most and on average, in metres on the ground,
and how many points moved; the tool ends. The transformation is one step of **Edit > Undo**.
It needs at least one used pair and a perimeter.


### Local transformation...

The local transformation pushes the map around one place by a drag of the mouse. Its dialog,
**Local transformation**, stays open beside the map:

- **Radius of transformation:** in millimetres on the map, from 1 to 1000 (10 at first).
- **Transform objects with protected symbols** and **Transform layout objects**, as for rubbersheeting.
- **Start interactive transformation** starts the tool.
- **Close** closes the dialog and ends the tool.

With the tool, press the mouse button at the centre of the transformation, drag to where that place
should be, and release. While dragging, a circle shows the radius around the centre.
The point at the centre moves by the whole drag; points farther away move less, evenly down to nothing at
the radius; points beyond the radius stay. The handles of a curve move with their points, and a text
moves as a whole.

The mouse must be released within the radius; otherwise nothing changes, and the status bar says so.

Each drag is one step of **Edit > Undo**. The tool stays for further drags. The radius and the options
can be changed in the dialog in between and hold from the next drag on.
**Esc** ends the tool and leaves the dialog open.
