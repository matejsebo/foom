---
title: Legibility Check
keywords: Legibility, Minimum length, Minimum area, Gap, ISOM, ISSprOM, Halo
parent: Checking the Map
last_modified_date: 28 November 2026
nav_order: 0.2
---

A map is legible in the terrain only when its lines are long enough, its areas large enough and its
objects far enough apart. **Map > Check legibility...** measures the map against these minimum dimensions
and lists every line which is too short, every area which is too small and every pair of objects which
lie too close in the [issues window](map_check.md).
It also saves the objects found as selections and marks the gaps on the map.

The same minimums are shown while an object is drawn, see *While drawing* below.

The check measures line, area and point objects of every map part except the layout part.
Objects of hidden symbols and text objects are left out.


### The dialog

| Field | Meaning |
| --- | --- |
| **Minimum line length** | Reports line objects which are shorter than the minimum of their symbol. |
| **Minimum area size** | Reports area objects which are smaller than the minimum of their symbol. |
| **Gap between objects** | Reports two objects with less paper between them than the gap in the field beside it, in millimetres on the map (0.01 to 50). |
| **Same color group only** | Compares only objects whose colours belong to one group, such as two black objects or two brown ones. Without it, every object is compared with every other. |
| **Between contours** | Compares contours with one another too. Without it, two contours are never a conflict. |
| **Scope:** | *All objects*, or *Selected symbols*: only the objects of the symbols which are selected in the symbol pane. |
| **Extent:** | *Whole map*, or *Current view*: only the objects which reach into the part of the map which the map window shows. |

The three checks are on when the dialog opens, **Same color group only** is on and **Between contours**
is off. The gap starts with 0.15 mm at the base scale of the map's standard, enlarged with the map:
0.15 mm at 1:15,000 and 0.23 mm at 1:10,000 for a forest map, 0.15 mm at 1:4,000 for a sprint map.


### Minimum lengths and areas

The minimum of an object is the one its symbol carries: **Minimum line length:** of a line symbol and
**Minimum size:** of an area symbol, in the symbol editor.

A symbol without a minimum of its own takes the one which the standard of the International Orienteering
Federation states for the symbol of its number. FOOM knows the minimum lengths and areas of two standards:

- *ISOM 2017-2*, for forest maps. Its dimensions hold at 1:15,000.
- *ISSprOM 2019-2*, for sprint maps. Its dimensions hold at 1:4,000.

On a map of a larger scale the minimums grow with the scale: at 1:10,000 a length of the forest standard
is 1.5 times as long and an area 2.25 times as large. A fence (516) has to be 1.5 mm long at 1:15,000
and 2.25 mm at 1:10,000; a building (521) has to cover 0.25 square millimetres at 1:15,000.

Which standard holds follows from the symbol set ID of the map (**Symbols > Symbol set ID...**) and
its scale:

| Symbol set ID | Scale | Standard |
| --- | --- | --- |
| begins with `ISOM 2017` or `ISOM2017` | 1:7,500 and smaller | ISOM 2017-2 |
| begins with `ISSprOM` | larger than 1:7,500 | ISSprOM 2019-2 |
| empty, or `OCD` (a map read from an OCD file) | 1:7,500 and smaller | ISOM 2017-2 |
| empty, or `OCD` | 1:5,000 and larger | ISSprOM 2019-2 |
| anything else | | none |

A map whose ID and scale do not go together, such as a set named `ISOM 2017-2` at 1:5,000, or a map
without an ID at 1:6,000, follows no standard.
Without a standard only the minimums of the symbols themselves are checked.

Further rules:

- A dashed line has to be long enough for two of its dashes to be drawn. This holds where the standard
  states no length for the symbol, and beside a shorter minimum of the symbol itself.
- A line symbol whose name holds the word *tag*, such as the tag line of an earth bank, has no
  minimum of the standard.
- An object whose symbol has an area is checked by its size, also when the symbol draws an outline.
  The size of an area is that of its outline less its holes.
- An opening in an area of open land or of a vegetation screen, that is a hole in which no other coloured
  area lies, is reported when it is smaller than the standard allows an opening to be.
- Minimum widths, and minimums which the standard gives as a number of dashes or steps, are not checked.


### Gaps

The gap of two objects is the paper between what is drawn of them: between the edges of two lines, not
between their centre lines. A line of dashes or of dots is measured by its dashes and dots, a point
object by the shapes of its symbol, an area by its outline.

The limit is the gap of the dialog. A symbol can ask for its own gap, **Minimum gap to other objects:**
on the general page of the symbol editor (*as in the legibility check* when it is zero); for a pair of
objects the larger gap of the two symbols holds.

The colour group of an object is that of the main colour of its symbol. It is set for a colour as
**Color group** in the colour's dialog, and guessed from the name and the values of the colour otherwise
(see [Colours](color_additions.md)).

These pairs are no conflict:

- objects which touch, cross or overlap, objects which share a vertex, and an object which lies inside
  a closed object;
- two point objects of the same symbol, as the dots of an orchard set side by side;
- two contours (symbols 101 to 103), unless **Between contours** is on, and then not where a cliff
  (201, 202) covers the gap;
- a line of dashes or dots which runs up to the other object, though its last dash stops short of it;
- two lines which the numbers of their symbols show to be roads, tracks or paths, earth walls, walls,
  fences, watercourses, power lines or boundaries of cultivation and vegetation, one of which ends
  pointing at the other.

A join of the last two kinds excuses only what lies within 1 mm of it: a fence which runs beside a road
before it ends at the road is reported.

Where a standard holds, its own exceptions apply too:

- a contour beside an earth bank (104);
- in a forest map, any pair with an area which has no outline: open land and vegetation (401 to 414,
  except 411), sandy ground (213) and bare rock (214);
- in a sprint map, two such areas beside one another.


### The results

The issues window lists the findings under three rules. **Measured** and **Limit** hold the numbers.

| Rule | Message | Unit |
| --- | --- | --- |
| `line-short` | *The line is ... mm long; the minimum of symbol ... is ... mm.* | mm |
| `area-small` | *The area is ... mm²; the minimum of symbol ... is ... mm².* or *An opening in the area is ...* | square millimetres |
| `gap` | *... mm between objects of symbols ... and ...; the minimum is ... mm.* | mm |

Double-click a row to select its objects and to see them. The findings have no automatic fix:
lengthen, enlarge, move or delete the objects by hand, then press **Check again**, which repeats
the check with the options of the dialog.

Besides the list, every run leaves its results in the map:

- Selections: the objects of each check which ran are saved as the selections
  *Legibility: short lines*, *Legibility: small areas* and *Legibility: gaps*.
  **Edit > Reload selection...** selects them again (see [Selection queries](selection_queries.md)).
  A check which finds nothing removes its selection; a check which did not run leaves its selection alone.
- Markers: when the gap check ran, every gap is marked on the map by a red ring at its place and a red
  line between the nearest points of the two objects. The markers are objects of the map part
  *Legibility markers*, which the check adds, with the symbols *Legibility conflict (dot)* and
  *Legibility conflict (line)* at the end of the symbol set and the colour *Legibility conflict*
  at the top of the colour table.

Every run of the gap check removes the markers of the run before and draws new ones. A run without the
gap check leaves them. Replacing the markers is one step of **Edit > Undo**; the selections, the two symbols
and the colour are not undone.

The markers are objects like any other and are part of the map until they are removed. Before the map is
printed or exported, mend the gaps and check again until none is left, or delete the markers, or remove
their part (**Map > Remove current part**). The map check and the legibility check do not examine the markers.

The check also runs as the step `check` of the [job runner](job_runner.md).


### While drawing

While a line or an area is drawn with **Draw paths**, **Draw rectangles**, **Rectangle box...**,
**Draw circles and ellipses** or **Draw free-handedly**, FOOM shows two aids. Both follow the mouse.

#### The minimum in the status bar

When the symbol has a minimum length or area, by itself or by the standard, the status bar shows what is
drawn so far against it:

```
Length: 1.00 / 2.00 mm (50 % short)
Area: 2.39 / 1.13 mm²
```

The first number is the length of the line, or the area which the outline would enclose if it were closed
now; the second is the minimum. The text is red and names the shortfall in percent while the object
is too small, and green when the minimum is reached. A symbol without a minimum shows nothing.

#### The clearance halo

A translucent blue band lies under the object being drawn. It reaches the halo distance beyond the edge
of the line on both sides. Whatever the band touches is nearer to the new object than that distance.

#### Where the aids are shown and set

Neither aid is shown while a tool cuts a hole, nor by the **Stairway...** tool.

The aids are set on the page *Editor* of **File > Settings...**, under **Legibility:**

| Setting | Meaning |
| --- | --- |
| **Drawing tools: show length or area against the symbol minimum** | The readout in the status bar. On at first. |
| **Drawing tools: show the clearance halo around the preview** | The halo. On at first. |
| **Halo distance:** | The reach of the halo in millimetres on the map, up to 10 mm. At zero the field reads *Per specification* and the halo takes the gap which the legibility check proposes for the map. |
