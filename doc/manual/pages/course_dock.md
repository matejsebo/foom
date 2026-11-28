---
title: The Course Dock
keywords: Courses, Course setting, Course objects, Controls, Classes, Course symbols
parent: Course Setting
last_modified_date: 28 November 2026
nav_order: 0.1
---

The course dock holds everything of which courses are made: the *course objects* of the map (starts,
controls, finishes, marked routes, and the objects which place control descriptions and texts),
the *courses*, which are sequences of course objects, and the *classes* which run each course.
It is shown and hidden with **Courses > Course setting**.
It is not part of the [touch mode](touch-mode.md) interface.

From top to bottom the dock has the list of course objects, the description of the selected course object,
the course with its type, length and climb, the items of the course, and the classes of the course.
While the dock is shown and a course is chosen in it, that course is drawn over the map:
its connection lines, its control numbers and its control descriptions.

How a course is put together in the map is on the page [Drawing a course](course_drawing.md),
the description fields of the dock on [Control descriptions](course_descriptions.md),
and the type, the legs and the variations of a relay on [Relays](course_relays.md).


### Course symbols

A map object is a course object when its symbol has a *course role*: start, control, finish, marked route,
control description, course title, start number or variant code.
**Courses > Add course symbols** gives a map the symbols of course setting with their roles:

- the overprint symbols, among them 701 *Start*, 703 *Control point*, 704 *Control number*,
  705 *Course line*, 706 *Finish* and 707 *Marked route*;
- 720 *Control descriptions*, 721 *Course title*, 722 *Start number* and 722.1 *Variant code*;
- the description symbols: the pictograms of the columns C to H of a control description, and the rules,
  texts and background with which a description is drawn (the numbers 0 to 20).

Only the symbols whose number the map does not have are added. A symbol of the map with one of these
numbers is left as it is; when it is the start, the control, the finish or the marked route and has no
course role, it is given its role, so that the map's own overprint symbols can be used.
The colours of the new symbols come with them and are placed above the colours which the map had.
The overprint symbols are sized for the scale of the map.
A message says how many symbols were added, how many numbers were in use, and how many symbols were given
their role. Added symbols and colours are not taken back by **Edit > Undo**.

The command needs the symbol set *Course Design* among the symbol sets of the program.


### Course objects and the map

Course objects follow the objects of the map. Whatever tool makes an object of a symbol with a course role,
the object becomes a course object of that kind and gets the next code:

| Kind | Symbol | Codes |
| --- | --- | --- |
| Start | 701 *Start* | `S1`, `S2`, ... |
| Control | 703 *Control point* | `31`, `32`, ... |
| Marked route | 707 *Marked route* | `M1`, `M2`, ... |
| Finish | 706 *Finish* | `F1`, `F2`, ... |
| Control description | 720 *Control descriptions* | `D1`, `D2`, ... |
| Course title | 721 *Course title* | `N1`, `N2`, ... |
| Start number | 722 *Start number* | `U1`, `U2`, ... |
| Variant code | 722.1 *Variant code* | `V1`, `V2`, ... |
| Text block | none, see below | `T1`, `T2`, ... |

The symbols named here are those of **Add course symbols**; every symbol with the role counts.
The next code is the highest number in use for the kind plus one; a gap is not filled.
The codes of controls begin with 31.

Starts, controls, marked routes, finishes and text blocks can stand in courses.
A control description object is the place where the description of the chosen course is drawn
(see [Control descriptions](course_descriptions.md)).
Course title, start number and variant code are text objects whose text is filled in on the maps of the
courses (see [Course maps](course_maps.md)).
A text block has no object in the map; it is made in the dock.

When the map object of a course object is deleted, by any tool, the course object goes with it and is
taken out of every course which used it. The status bar then names the courses and the codes.
When an object is given a symbol with another course role it becomes a course object of the other kind,
with a new code, and leaves its courses.


### The list of course objects

The list has a row for every course object with its **Code**, its **Kind** and, for the kinds which can
stand in a course, the number of **Courses** which use it.
A start, control, marked route or finish which no course uses is shown in red.

Selecting rows selects the objects in the map, and selecting objects in the map selects their rows.
Only objects of the current [map part](map_parts.md) are selected in the map.
A double click on a row puts the object into the chosen course.

- **Change code...** gives the selected course object another code. A code is not empty, has no blank and
  is not the code of another course object. The courses follow the new code.
- **Delete** deletes the selected course objects together with their map objects.
  When courses use them, the dock names the courses and asks first.
- **Add text block...** asks for a text and makes a text block. A text block is a line of text in the
  control descriptions of the courses into which it is put.

Below the list are the six description lists **C** to **H**, **Size:**, **Funnel only** and **Text:**
of the one course object which is selected; see [Control descriptions](course_descriptions.md).


### Courses

**Course:** chooses the course which the rest of the dock shows and which is drawn over the map.
Its first entry, *All course objects*, stands for no course: nothing is drawn, and the lists below are empty.

- **New...** adds an empty course of the type *Normal course*.
- **Duplicate...** adds a copy of the course under another name, with its items and without its classes.
- **Rename...** renames the course; its classes stay with it.
- **Delete** removes the course with its classes, after a question. The course objects stay in the map.

A name of a course is not empty and is not the name of another course.

A course with a map exchange or a map flip has a second list beside **Course:**, with *All parts* and
*Part 1*, *Part 2* and so on, which chooses the part that is drawn.
A relay has a list of its variants there; see [Relays](course_relays.md).

**Type:** is *Normal course*, *Relay* or *One-man relay*, and **Legs:** the number of legs of a relay.

**Length:** is the length of the course in kilometres, rounded to 10 m: the straight lines from item to
item and the marked routes along their paths, at the scale of the map, plus the **Extra length:**.
The straight from a marked route with which the course begins to the start is not counted.
The length follows the objects when they are moved.
A relay is measured by the variant which is chosen.
A dash stands for a course which cannot be measured: one with an item whose course object is gone,
or one whose variations have a fault.

**Climb:** is the climb of the course in metres, as it is entered here.
**Extra length:** is a length in kilometres which is added to the measured one; it may be negative.


### The items of a course

The list shows the items of the course in their order. Starts, controls, marked routes, finishes and
text blocks are shown by their codes, and the controls are numbered in the column **No.**
when the course has no variation. An item whose code has no course object is shown in red.
A course object may stand in a course more than once.

- **Insert** puts the course objects which are selected in the upper list into the course, behind the
  current item, or at the end when no item is current. A double click on a course object does the same.
- **Remove** takes the current item out of the course. The course object stays in the map.
- **Up** and **Down** move the current item.
- **Insert other...** puts an item which is no course object behind the current item:
  *Mandatory crossing point*, *Mandatory passage*, *Map exchange* or *Map flip*.
  At a map exchange the runner gets another map, at a map flip the runner turns the map over;
  either ends a part of the course, and the items behind it are the next part.
  *Team variation...* and *Leg variation...* are for relays.
- **Remove variation** and **Diagram** are for relays as well; see [Relays](course_relays.md).

Courses can also be composed by clicks in the map, and an object can be put into or taken out of many
courses at once; see [Drawing a course](course_drawing.md).


### Classes

The table at the bottom lists the classes which run the chosen course, with the number of **Runners**
(for a relay, of teams), and the **First number** and **Last number** of their start numbers.
**Add class...** asks for the name of a new class of the course; **Delete class** removes the current row.
The cells are edited in place. An empty cell is a number which is not given; a text which is no whole
number is not taken. A name of a class is not empty and is not the name of another class.

A relay or a one-man relay can have one class only.

The classes appear in the head of the control descriptions, in the statistics and reports
(see [Course statistics, check and report](course_reports.md)) and in the exchange of course data with other
programs (see [Importing and exporting courses](course_interchange.md)).


### Undo and saving

Every change which is made in the dock is one step of **Edit > Undo**: a code, a course, an item, a class,
a climb, a cell of a description.
Drawing an object of a course symbol and getting its course object are one step,
and so are deleting such an object and its leaving the courses: one undo brings back the object,
the course object and its places in the courses.

The course data are saved in the map file; see [Map file formats](file_formats.md).
