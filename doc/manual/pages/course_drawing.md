---
title: Drawing a Course
keywords: Courses, Compose course, Controls, Marked route, Map exchange, Renumber, Punching unit
parent: Course Setting
last_modified_date: 28 November 2026
nav_order: 0.2
---

A course is a sequence of course objects: a start, controls, a finish, and where they are needed marked
routes, mandatory crossing points and passages, map exchanges and text blocks.
The objects are placed in the map, and the course is the order in which it visits them.
The quickest way is the tool **Courses > Compose course**, which is also on the toolbar *Course setting*:
it places start, controls and finish by clicks and puts them into the course at the same time.
Course objects can also be drawn with the ordinary drawing tools and put into courses in the
[course dock](course_dock.md).

The commands **Insert course object into courses...**, **Delete course object from courses...**,
**Renumber all controls...** and **Punching unit IDs...** of the **Courses** menu change many courses or
many controls at once.


### The order of work

1. **Courses > Add course symbols** gives the map the symbols of course setting, once.
2. **Courses > Course setting** opens the course dock. **New...** makes a course, and **Course:** chooses
   the course which is worked on.
3. Place the start, the controls and the finish with **Compose course**, or draw them with the drawing
   tools and put them into the course with **Insert**.
4. Draw the marked routes with the symbol 707 *Marked route* and put them into the course where they are
   run; add crossing points, passages and map exchanges with **Insert other...**.
5. Fill in the [control descriptions](course_descriptions.md) and place a description object.
6. Check the courses and print or export them:
   [Course statistics, check and report](course_reports.md), [Course maps](course_maps.md),
   [Importing and exporting courses](course_interchange.md).


### The Compose course tool

The tool works on the course which is chosen in the course dock, and opens the dock when it is hidden.
When the dock shows *All course objects*, the tool asks for the course first:
for its name when the map has no course yet, otherwise for one of the courses.

| Action | Effect |
| --- | --- |
| Click on free ground | Places the start when the course has none, and a control at the end of the course afterwards. |
| Click on a start, control, finish or marked route | Puts that object at the end of the course. |
| Double click on free ground | Places the finish there. The course is complete then and takes nothing more at its end; inserting on a line and removing still work. |
| Click on a connection line | Begins inserting at this leg: every following click puts a control, a new one or one which is there, into the course at this place. **Esc** stops inserting. |
| **Ctrl** + click on a course object | Takes the object out of the course. When the course visits it more than once, the last visit is taken out. The object stays in the map. |

A dashed line from the end of the course to the mouse shows the leg which a click would add;
while inserting, two dashed lines show the two legs.
The status bar says what a click does at the moment.

New objects are made with the symbols which have the course role of the start, the control and the finish,
in the current [map part](map_parts.md). When the map has no such symbol, the status bar says which role
is missing; **Add course symbols** provides it.
An object is not put beside itself in a course; the status bar then says that it stands there already.
A course with variations cannot be composed with this tool: the branches of a relay are filled in the
dock, see [Relays](course_relays.md).

Every click is one step of **Edit > Undo**.


### Drawing course objects with the drawing tools

An object which is drawn with a symbol of course setting becomes a course object with the next code and
appears in the list of the course dock, in red as long as no course uses it:

- a point object of 701 *Start*, 703 *Control point* or 706 *Finish*;
- a line of 707 *Marked route*, drawn in the direction in which it is run;
- a point object of 720 *Control descriptions*, at the upper left corner of the place where the
  description is to stand;
- a text object of 721 *Course title*, 722 *Start number* or 722.1 *Variant code*.

Select the rows in the dock and click **Insert**, or double click a row, to put the objects into the
chosen course behind its current item. In this way a control which is there is shared by many courses,
and a control is visited twice by one course.

Course objects are moved and deleted with the editing tools like every other object.
The connection lines, the numbers and the length of the course follow.
Deleting the object takes it out of all courses; one undo brings it back into them.


### Marked routes, crossing points and map exchanges

A *marked route* is a course object of its own. It stands in the course at the place where it is run:
before the start, between two controls, or between the last control and the finish.
The course is measured along its path. Connection lines lead to its first point and from its last point,
unless the route begins or ends at the symbol of the neighbouring item itself.
**Funnel only** in the dock marks a route which is not taped all the way but is the funnel before the
finish.

The items without an object in the map come from **Insert other...** in the dock:

- *Mandatory crossing point* and *Mandatory passage* add their row to the control descriptions between
  the two controls where they stand. The symbols of the crossing point and of the out-of-bounds area are
  drawn in the map with the drawing tools, as ordinary objects.
- *Map exchange* and *Map flip* end a part of the course. The items behind them are the next part.
  Every part needs a control, and a part behind the first begins with a start; the consistency check
  reports a part which does not. No connection line is drawn across a map exchange or flip, and the
  controls are numbered through the whole course. Each part has a map of its own;
  see [Course maps](course_maps.md).

A *text block* is made with **Add text block...** and put into a course like a control.
It is a line of text in the control descriptions at that place.


### How the course is shown

While the course dock is shown and a course is chosen, the map shows its connection lines, from circle to
circle, and its control numbers beside the controls, on the side where no line runs.
A control which the course visits more than once has its numbers joined by a slash, such as *3/6*.
Lines and numbers are drawn with the symbols 705 *Course line* and 704 *Control number*;
without these two symbols they are drawn plainly in purple.
The course objects of other courses stay visible; **Courses > Preview course map** shows the chosen
course alone (see [Course maps](course_maps.md)).

A course which was read from an OCD file can bring changed places of numbers and changed shapes of lines
for single courses. They are drawn as the file has them.


### Insert course object into courses

**Courses > Insert course object into courses...** puts one object into many courses in one step.

- **Course object:** the start, control, marked route, finish or text block which is put in, or one of
  *Mandatory crossing point*, *Mandatory passage*, *Map exchange* and *Map flip*.
  It starts with the course object which is selected in the map.
- **To courses:** the courses which are checked. **All** and **None** check and uncheck all of them.
- **Where:** *After* or *Before* every item of the object which the list below names, or *Between* an item
  of the first object and an item of the second which follows it at once.

The object is not put beside an item of itself. Courses which have no such place are not changed,
and the status bar names them after the command.


### Delete course object from courses

**Courses > Delete course object from courses...** takes the items of one object out of the checked
courses (**From courses:**). **Where:** is *All* for every item of the object, or *After*, *Before* or
*Between* as above for the items which stand at such a place.
The course object itself stays in the map and in the list of the dock.


### Renumber all controls

**Courses > Renumber all controls...** gives new codes to the controls whose code is a number.

- **Old first code:** the controls with this code and above are renumbered. It starts as the lowest code.
- **New first code:** the code which the first of them gets. The others are shifted by the same amount.
- **Close numbering gaps** gives them the new first code and the numbers which follow without a gap,
  in the order of their old codes.

The courses follow the new codes. Controls whose code is not a number, or a number with a leading zero,
are not touched. The command is refused when a new code belongs to a course object which is not
renumbered.


### Punching unit IDs

**Courses > Punching unit IDs...** gives the controls the IDs of the punching units which stand at them.
A control can have several.

The table lists the controls by **Control code**. The cell **Punching unit IDs** is edited in place:
whole numbers, separated by semicolons, commas or blanks. They are kept in ascending order without
repeats and without leading zeros.
A double click on a number of the list **Punching unit IDs:** adds it to the control of the current row.
The list offers the numbers 31 to 276 without 68, 86, 89, 98, 99, 186, 189, 198 and 199.

**Add default punching unit IDs** fills the table for all controls at once. The default ID of a control
is its code, when the code is a number, with every **Punching system:**.

- **Only add to controls without a punching unit ID** leaves controls which have an ID as they are.
- **Add and replace punching unit IDs which are already assigned** makes the default the only ID of every
  control.
- **Add but do not replace punching unit IDs which are already assigned** adds the default to the IDs
  which a control has.

**Add** changes the table only; **OK** puts the IDs into the map as one step of **Edit > Undo**,
and **Cancel** leaves the map as it was. A cell which holds anything but numbers is refused with a message.
The IDs are written with the course data of IOF XML and are compared in the consistency check;
see [Importing and exporting courses](course_interchange.md) and
[Course statistics, check and report](course_reports.md).

Each of the four commands is one step of **Edit > Undo**.
