---
title: Profile
keywords: Elevation, Profile, Ascent, Descent, Climb, CSV
parent: Elevation
last_modified_date: 28 November 2026
nav_order: 0.5
---

**Elevation > Profile...** shows the heights of the terrain along a line of the map:
a chart of height against distance, with the length, the lowest and highest point,
and the ascent and descent along the line.

The command needs a terrain grid (see [Elevation grids and point clouds](elevation_import.md))
and exactly one selected object, a line or an area. Otherwise it says *Select one line or area.*
The profile does not change the map.


### The line

The profile follows the selected object from its first point to its last, curves included.
Of an area it follows the outline; of an object with several parts, such as an area with holes,
only the first part.
To see the profile of a route, draw it as a line with any line symbol, select it, and delete it afterwards.

The height is read from the terrain grid at every step of one grid cell along the line, and at its end,
and interpolated between the centres of the cells.
Where the line leaves the grid or crosses void cells there is no height:
the chart has a gap there, and the figures leave these places out.


### The chart

The chart draws the heights in brown over the distance along the line.
The number at the foot of the vertical axis is the lowest height, the number at the right end
of the horizontal axis the length of the line, both in metres.

**Vertical factor** stretches the heights against the distances, from 1 to 20; it is 5 at first.
With 1, a metre of height is as long on the chart as a metre of distance.
A profile which would become higher than the chart is drawn as high as the chart, whatever the factor.


### The figures

Under the chart, in metres with one decimal:

| Figure | Meaning |
|--------|---------|
| *Length* | The length of the line on the ground, without the heights. |
| *start*, *end* | The first and the last height known along the line. |
| *lowest*, *highest* | The lowest and the highest height along the line. |
| *ascent*, *descent* | The sum of the climbs and of the descents along the line. |

A change of height counts for the ascent or the descent only once it reaches 1 m from the height
counted last. Small ripples of the data therefore add nothing,
and the last part of a climb is left out while it is below 1 m.
When the line has no height anywhere, the heights are shown as *-* and the chart stays empty.


### Saving

**Save CSV...** writes the samples as a text file with the header `distance;easting;northing;height`
and one line per sample: the distance from the start of the line, the easting and northing of the place
in the projected coordinates of the map, and the height, all in metres with two decimals
and separated by semicolons. A sample without a height has an empty last field.

```
distance;easting;northing;height
0.00;12400.00;8300.00;212.40
1.00;12400.80;8300.60;212.55
```

**Save image...** writes the chart as it is shown, with the chosen vertical factor, as a PNG file.

**Close** closes the dialog. The profile is not kept: after changing the line, open it again.

The climb of the legs of a course is worked out by the [route analysis](route_analysis.md).
