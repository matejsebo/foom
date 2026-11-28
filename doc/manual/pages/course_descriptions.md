---
title: Control Descriptions
keywords: Courses, Control descriptions, Description sheet, Pictograms, Text description
parent: Course Setting
last_modified_date: 28 November 2026
nav_order: 0.3
---

Every start and every control has a control description: a symbol or nothing in each of the columns C to H,
a size, and a text which says the same in words.
The description of a course is put together from the descriptions of its items, and is drawn in the map
as a description sheet at every *description object*.

A control description is edited in the [course dock](course_dock.md) (**Courses > Course setting**),
in the fields below the list of course objects. They show the one course object which is selected in the
list; with no row or several rows selected they are empty and switched off.
Every change is one step of **Edit > Undo**, and the sheet in the map follows it at once.


### The columns

| Column | Content |
| --- | --- |
| A | The number of the control in the course. It is counted by FOOM. |
| B | The code of the control. |
| C | Which of several similar features. |
| D | The feature. |
| E | Its appearance, or a second feature. |
| F | How the two features meet, or the size of the feature. |
| G | Where the flag is. |
| H | Other information. |

The symbols which can stand in a column are the *description symbols* of the map.
**Courses > Add course symbols** gives a map these symbols, each with the columns in which it may stand;
the symbols of features serve the columns D and E alike.


### Editing a control description

Select the start or the control in the list of course objects, or select its object in the map.

- The six lists **C** to **H** each offer the description symbols of the map for their column, in the order
  of their numbers, with picture, number and name, such as *1.010 Knoll*. The first entry, *(empty)*,
  clears the cell. A closed list shows the picture alone; the mouse wheel does not change it.
  A cell whose symbol the map does not have is shown by its number until another entry is chosen.
- **Size:** is the size of the feature in metres, for column F: `1.5`, or `5/10`, or `8x4`.
  It is a text without blanks; an `m` at its end is left out.
  Column F shows either a symbol or a size: choosing a symbol there removes the size, and entering a size
  empties the cell.
- **Text:** is the description in words. While the field is empty the description says the names of the
  symbols in the order of the columns, with the size in the place of F, and the field shows this text in
  grey: the cells *Knoll* and *Refreshment point* with the size `1.5` read *Knoll, 1.5m, Refreshment point*.
  A text which is typed here replaces it and stays when the cells are changed later.
  The text is one line.

What a kind of course object has:

| Kind | Cells and size | Text | Funnel only |
| --- | --- | --- | --- |
| Start, control | yes | yes | no |
| Marked route | no | yes | yes |
| Text block | no | yes, the text of the block | no |
| Finish and the other kinds | no | no | no |

**Funnel only** says that a marked route is not taped all the way but is the funnel before the finish.
The row of the finish then shows the funnel instead of the tapes.

The text of a marked route replaces the sentence of its row in a text description (see below).
A semicolon in it stands for the distance in metres.

The text of a start or a control is also written with the waypoints of the GPX and KML export;
see [Importing and exporting courses](course_interchange.md).


### The description of a course

The description of a course has a head and one row for each item, in the order of the course.

The head has the title of the event, the classes of the course, the name of the course,
its length rounded to 100 m, such as *1.5 km*, and its climb, such as *10 m*.
A climb of 0 is not shown, and a course which cannot be measured has no length.

| Item | Row |
| --- | --- |
| Start | The start symbol and the cells of the start. |
| Control | Its number, its code, its cells and its size. A control which is visited twice has two rows. |
| Text block | Its text across the row. |
| Mandatory crossing point, mandatory passage | The symbol of the crossing point or of the passage between two control circles. |
| Marked route before the start | The tapes and the distance to the start: the path of the route and the straight from its end to the start. |
| Marked route between controls | The tapes and the distance from the item before to the end of the route. |
| Map exchange | The tapes and the distance along the marked route which leads to it; *0 m* without a marked route. |
| Map flip | The symbol of the map flip. |
| Finish | The distance from the last control to the finish, and how the way is marked: taped all the way, the funnel only, or no tapes. |

A marked route which stands directly before the finish or a map exchange has no row of its own;
it makes that row a taped one, and its path counts in the distance.
Distances are in metres, rounded to 10 m.

A course with variations has no description of its own. For a relay the description of the variant which
is chosen in the dock is shown; see [Relays](course_relays.md).


### The description sheet in the map

A description object is a point object of the symbol 720 *Control descriptions*.
Draw it where the upper left corner of the sheet is to be; it becomes a course object with a code such as
`D1`. While the course dock is shown and a course is chosen there, the sheet of that course is drawn at
every description object of the map. With a part of a course chosen, the sheet has the rows of that part,
under the same head.
Moving the description object moves the sheet.

The sheet is measured in *boxes*. A row is one box high, and the columns A to H are 1, 1.2, 1, 1, 1, 1.3, 1
and 1 boxes wide, 8.5 boxes in all. With the box of 6 mm the sheet is 51 mm wide.
The rules beside the sheet, behind column C and behind column F are thick.

The sheet is drawn with the description symbols of the map, scaled to the size of the box.
A cell whose symbol the map does not have stays empty.
When the map lacks the symbols of the rules and the texts, these are drawn plainly in black.

On the printed maps of the courses the sheet stands at the same place;
see [Course maps](course_maps.md), which can also print the sheets alone.


### Sizes and options

The sheet follows the options of the course data:

| Option | Effect | Without the option |
| --- | --- | --- |
| Event title | The first row of the head. | The row is empty. |
| Box size | The size of a box in millimetres. | 6 mm |
| Maximum rows | When the next row would make the sheet higher than this number of boxes, the rows go on in a second block beside the first, a third of a box to its right and without a head. | One block of any height. |
| Head | Classes and course: the classes fill the first cell of the row with length and climb, one below the other, or have a row of their own above the name of the course, or are left out. | The classes in the first cell; the name of the course when it has no class. |
| Thicker rule | The rule above every third or every fourth control row is thick. | The rules between control rows are thin. |
| White background | A white area under the sheet, a third of a box wider on every side. | No background. |

FOOM has no dialog for these options. They are read with the course data of an OCD file and are kept in the
map file. The box size and the maximum rows can be set for the maps of a course in
**Courses > Canvases...** (**Description box:** and **Rows of the description:**);
see [Canvases](course_canvases.md).


### Text descriptions

A description object can show the description in words instead of symbols.
This is a property of the description object in an OCD file; FOOM shows such an object as the file has it
and has no command which switches an object between the two forms.

A text description has three lines of the head: the title of the event, *Class* with the classes
(the name of the course when it has none), and *Course* with the name, the *Length* and the *Climb*.
Then follows one line for every row:

- *Start* and the text of the start;
- the number, the code and the text of a control;
- the text of a text block;
- a sentence for each of the other rows, with the distance, such as
  *Follow taped route 130 m to start*, *Mandatory crossing point or points*, *Map exchange* or
  *210 m from last control to finish. Navigate to finish, no tapes*.

The lines are one box apart and begin at the description object.
They are drawn with the text symbols 19.6 and 19.7 of the course symbols, or plainly without them.
