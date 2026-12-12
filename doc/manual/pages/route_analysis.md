---
title: Route Analysis
keywords: Courses, Routes, Route choice, Runnability, Elevation, Impassable, Perimeter, Via points
parent: Course Setting
last_modified_date: 28 November 2026
nav_order: 0.9
---

The route analysis searches the fastest route of every leg of a course: the way from one control to the
next which takes the least time, given how fast the map lets a runner go and how the ground rises.
It draws the routes over the map and gives their lengths, climbs and times.
A course setter sees with it how far a leg really is, where the route choices lie,
and how the running time of a course compares with its straight length.

The commands are in the **Courses** menu, below **Canvases...**.
Most of them work on the course which is chosen in the [course dock](course_dock.md).
The times are estimates for comparing routes and courses; they are not a forecast for a given runner.


### The order of work

1. Draw the map, or load it as a background map: the analysis reads the objects of the map and of
   every background map which is itself a map file and is loaded.
2. For times with climb, give the map an elevation grid; see the section on elevation below.
3. Look at **Courses > Route settings...** and at **View > Show impassable features**.
4. Choose a course in the course dock and use **Courses > Analyse routes of the course**,
   or analyse all at once with **Courses > Analyse routes of all courses**.
5. Study the legs: add routes of your own with **Add route via points**, search others with
   **Search alternative routes of the course**.
6. Write the result with **Export routes...** or **Print routes (PDF)...**, or put the routes on the
   course maps (see [Course Maps](course_maps.md)).

The routes are kept in the map file with the course data.
Analysing, deleting routes, a route over via points, the perimeter and the settings are each one step
of **Edit > Undo**.


### What the analysis uses

#### Runnability

Every line and area symbol has a runnability: a kind, and a percentage of the full speed.
Point and text symbols do not count. Where nothing is drawn, the map is forest and runs at 83 %.

| Kind | How it counts |
|---|---|
| *Does not count* | The symbol is ignored, as contours are. |
| *Open ground* | Open land and paved areas: the place runs at the percentage of the full speed. |
| *Forest with undergrowth* | The percentage of the speed in forest. It covers the ground below it. |
| *Hindrance* | Undergrowth drawn over ground or forest, and lines which are crossed, such as fences, walls and watercourses. Of all that covers a place, the slowest counts. |
| *Stony or broken ground* | Multiplies the speed of what is there. |
| *Road, path or ride* | Its percentage takes the place of everything else, and a path through an impassable area can be run. |
| *Impassable* | No route crosses it. |

FOOM knows the runnability of the symbols of ISOM 2017-2 by their numbers:
open land runs at 86 %, a footpath at 93 %, a road at 100 %; slow running, walk and fight are
65 %, 37 % and 10 % of the speed in forest; impassable cliffs, walls, fences and vegetation,
uncrossable water and marsh, buildings and out-of-bounds areas are impassable.
A symbol with another number does not count until it is given a runnability in the route settings.

A line counts with one small width whatever the width of its symbol, and an impassable line with twice
that width, so that no route slips through a fence or a cliff.

#### Elevation

With an elevation grid, a step uphill takes longer (a climb of 10 % about one and a half times as long
as on the flat), a gentle descent is a little faster, a steep descent slower again,
and running across a slope costs extra time. The routes then also have a climb: the sum of the ascents
along them.

The analysis takes the heights from the terrain grid of the map
(see [Elevation Grids and Point Clouds](elevation_import.md)).
When the map has none, it takes the grid which is embedded in the map file:
**Elevation > Embed grid for course setting...** stores the terrain grid in the map file itself,
in steps of 0.1 m, so that the map file alone is enough for the route analysis on another computer.
The dialog asks for the **Cell size (m)**, from the cell size of the terrain grid up to 100 m;
a larger cell makes a smaller file. The command needs a terrain grid
(see [Grid Utilities](elevation_grids.md)).
The embedded grid stays when the elevation grids of the map are closed;
**Elevation > Remove embedded grid** takes it out of the map file again.

Without any grid the analysis is flat, and the tables have no climb.

#### Impassable features

**View > Show impassable features** highlights in red every object of the map whose symbol is
impassable for the route analysis, by the route settings; the status bar says how many there are.
Use it before an analysis to see that fences and cliffs are closed where they shall be,
and that nothing is impassable by mistake. The highlight follows the route settings.
Objects of hidden symbols and of background maps are not highlighted.


### Route settings

**Courses > Route settings...** opens the settings, which are kept in the map file.

| Field | Meaning |
|---|---|
| **Base pace** | The pace on flat ground of full runnability, 30 to 1200 s/km; 200 s/km at first. It scales all times and does not change how the routes compare. |
| **Use runnability** | Off: everything which is not impassable runs at the full speed. |
| **Use elevation** | Off: the analysis is flat. Disabled, and marked *(the map has no elevation model)*, when the map has no grid. |

The table below lists every line and area symbol of the map and of its background maps with its
**Number**, its name under **Symbol**, the kind under **Runnability** and the **Percent**.
Change the kind and the percentage of a symbol as the terrain asks for;
a row which differs from the default is bold.
**Defaults** gives every symbol the runnability of its number in ISOM 2017-2 again.

Confirming changed settings deletes the routes which the map keeps, as they are no longer the routes
of these settings. **Edit > Undo** brings both back.


### Analysing

**Courses > Analyse routes of the course** searches every leg of the course which is chosen in the course
dock; with a part of a course or a variant of a relay chosen there, the legs of that part or variant.
A leg runs from where an object is left to where the next is entered. A marked route is followed along
its line. A message then gives the time and the length of the routes and the length of the course itself;
its details have the table of the legs.
A relay is analysed by the variant which is chosen in the dock.

**Courses > Analyse routes of all courses** searches every leg of all courses once, a relay variant by
variant, and replaces all routes which the map keeps. Routes over via points stay with the legs whose
ends are where they were. The message counts the routes and the courses; its details are the text of
**Export routes...**. A relay whose variations have a fault is left out and named.

A leg has no route when something impassable lies between its ends, or when one end is out of the
perimeter. Such a leg counts in the sums with its straight length.
A control which stands on something impassable is taken to the nearest passable place close by.

A kept route belongs to its leg as long as both its ends are where the leg begins and ends.
After a control is moved, the legs at it read *not analysed* until they are analysed again.
Other changes of the map do not mark the routes as old: analyse again after the map was edited.

#### What is shown

The routes of the course which is chosen in the course dock are drawn over the map:
the fastest route of every leg and the line of a marked route in red,
the routes over via points and the alternative routes dashed in blue,
and the perimeter as a dashed grey line.
**Courses > Hide routes** stops drawing them; they stay in the map.
**Courses > Show routes** draws them again.
**Courses > Delete routes** takes all routes out of the map.

Lengths, climbs and times are in the messages, in the table of the export and on the print.
A time is written in minutes and seconds, `05:01`.


### Routes of your own

**Courses > Add route via points** is a tool for the route which you expect runners to take.
It needs kept routes and a course in the course dock.
Press the mouse button on the route of a leg, drag to the place over which the route shall lead,
and release: FOOM searches the fastest route of the leg over that place, keeps it with the leg and
draws it dashed in blue. The status bar compares it with the fastest route:
*Leg 31-32 over the via points: 540 m in 03:10; the fastest route has 515 m in 02:58.*

- Hold Shift while releasing to add more via points first; each further click or drag adds one,
  and the route is searched when the button is released without Shift.
- Esc drops the via points which were not searched yet.
- Ctrl and a click on a route over via points removes it.

A leg whose fastest route is not kept gets no route over via points: analyse the routes first.
The same holds when the routes were analysed with another elevation setting than the map has now.

**Courses > Search alternative routes of the course** searches routes beside the fastest one by itself.
It asks for the number of **Alternative routes for every leg**, 1 to 5, and looks at the legs of the
chosen course whose fastest routes are kept. A new search replaces the alternatives of before.

Two routes are another way only when something lies between them which is slower than both:
a building, a fence or a cliff, a thicket, a hill whose flanks are slow to cross.
Two lines across open ground, or across an even slope, are one way however far apart they run.
For every such feature the search keeps the best route around its other side, if it is a way a
runner would weigh:

- it takes at most a quarter longer than the fastest route;
- the ground between it and the fastest route is slower than it by 2 s, or by a fiftieth of the time of
  the fastest route, whichever is more, and the feature is at least 15 m wide;
- it goes at least 45 m from the fastest route somewhere: two lines up the same open slope keep nearer;
- over its own stretch, from where it leaves the fastest route to where it meets it again, it takes
  at most twice as long as the fastest route over the same stretch: a loop around a bush beside a road
  is no choice;
- near the control and near the start, within 50 m or 15 % of the straight length of the leg,
  whichever is more, it goes the fastest way there: it does not run past the control and come back to it from behind;
- it does not go out from a place and come back to it, as into a pocket by a fence.

A leg without a real choice gets none.

An alternative follows the fastest route except where it goes its own way: where the leg splits,
around one feature. A leg can split more than once: one alternative goes around a building at the
beginning, another around a hill near the end, and each runs with the fastest route elsewhere.
A split which begins and ends near the ends of the leg, so that the routes share less than a fifth of
it, is a choice of the whole route. For every split the analysis also searches the route straight
across what lies between, over its slowest place on the straight line: over the top of the hill,
through the thicket. It is not kept, as it is slower; where the line crosses something impassable
there is none. The job runner writes all this into a file, see `analyse-routes` in
[Job Runner](job_runner.md).

**Courses > Draw leg and analyse route** is a tool which searches between any two places:
drag from the one to the other. The route is drawn in red, and the status bar gives its length,
its time and the length of the straight line. It needs no course, and the route is not kept.


### Perimeter

On a large map the analysis can be kept to the area of the event.
Draw an area or a line around it with any drawing tool, select it alone, and use
**Courses > Define route perimeter**: the outline of the selected object becomes the perimeter.
The object needs three or more points; it stays in the map and can be deleted afterwards.
Everything outside the perimeter is then impassable, and a leg with an end outside it has no route.
**Courses > Clear route perimeter** makes the analysis that of the whole map again.

Without a perimeter the analysis covers the whole map with its background maps.
An area of more than about 3.8 m on paper in either direction is too large: no route is found then.
Set a perimeter in that case.


### Export and print

**Courses > Export routes...** writes a text file, proposed as the name of the map file with
`.AllLegsRouteLengths.txt`. It begins with every leg once and the length of its fastest route,
and has then a table for every course and every variant of a relay:
a line for every leg with the length of its route, the sum so far, the climb along the route when the
analysis had heights, and the time; then the length of the course, the extra length of the routes over
it, the climb and the time along the course. The columns are separated by tabulators.
A leg which was not analysed, or not since an object of it was moved, reads *not analysed*,
a leg without a route *no route*. Routes over via points and alternatives are not in the file.

**Courses > Print routes (PDF)...** writes a PDF file, proposed as the name of the map file with
`.routes.pdf`, with a page for every course and every variant of a relay whose routes are kept.
A page shows the map with its background maps, without the courses, and the routes of the course.
Every route of 240 m or more has a caption beside its middle with its length, its climb and its time,
`308 m | 51 m | 02:14`, or without heights `291 m | 00:58`.
The name of the course with the length and the time of its routes stands in the upper left corner.
The page is the print area of the map, or the whole map when it has no print settings.

The course maps can have the routes too: **With the routes of the route analysis** in the dialog of
**Courses > Export course maps...** (see [Course Maps](course_maps.md)).
The job runner has the steps `analyse-routes` and `export-routes-map`, see [Job Runner](job_runner.md).


### The rasters of the analysis

For the search FOOM turns the map into two rasters, one of the runnability and one of what is
impassable. Making them takes a moment for a large map, so they are kept in a file beside the map file,
named as the map file with `.~route` behind it (`event.foom.~route`), and used again as long as nothing
changed which they are made of: the objects whose symbols count, the runnability of the symbols and
the perimeter.
FOOM sees such a change by itself and makes the rasters anew.
**Courses > Reset routing graph** removes the file and makes them anew at the next analysis in any case.
The file can be deleted at any time.
