---
title: Course Statistics, Check and Report
keywords: Courses, Statistics, Consistency check, Report, Legs, Controls, Punching units
parent: Course Setting
last_modified_date: 28 November 2026
nav_order: 0.6
---

Three commands of the **Courses** menu look at all courses of the map together.
**Courses > Statistics...** shows tables of the courses, the course objects and the legs.
**Courses > Consistency check** searches the courses, the controls and their descriptions for faults and
lists what it finds in the issues window.
**Courses > Print report...** shows the findings of the check and the statistics as one report,
which can be printed and saved.

None of the three changes the map. The statistics and the report need course objects or courses;
without them FOOM says that the map has none.
The courses, their classes and the numbers of runners are entered in the
[course dock](course_dock.md).


### Statistics

**Courses > Statistics...** opens the dialog *Course and event statistics* with five tabs.

**Courses** has a row for every course:

| Column | Meaning |
|---|---|
| **Course** | The name of the course. |
| **Classes** | The classes which run it. |
| **Runners** | The sum of the runners of these classes. |
| **Length** | The length of the course in kilometres, rounded to 10 m; `-` when an object of the course has no place in the map. |
| **Climb** | The climb of the course in metres. |
| **Controls** | The number of controls of the course. |

**Course objects** has a row for every start, control, marked route and finish:
its **Code**, its **Kind**, the number of **Courses** which use it, the **Runners** of these courses,
and their names under **In the courses**.

**Legs** has a row for every leg, **From** one object **To** the next: its straight **Length** in metres,
the number of **Courses** which run it, their **Runners** and their names.
The legs which most courses share come first.
**Hide legs used in one course only** leaves the shared legs alone in the table.
Courses with variations (relays) are not counted here.

**Controls and courses** is a table with a row for every control and a column for every course.
A cell says at which place of the course the control stands, such as `3`,
or `2/7` for a control which the course visits twice. In a course with variations the cell is `x`.

**Event** gives the numbers of controls, courses and classes, and four lists:

- the controls which lie closer to each other than 60 m (30 m in a map of 1:5000 or a larger scale),
  with their distance; a start beside a control is listed too, two starts are not;
- the legs between two controls which courses run in both directions, with the courses of each direction;
- the courses which are identical, item by item;
- the courses without a start or without a finish.

When the map has courses with variations, a fifth list names them, as their legs and directions
are not looked at.

**Export...** writes all five tabs into one text file, the columns separated by tabulators.


### Consistency check

**Courses > Consistency check** runs at once, without a dialog, and opens the issues window with what it
found (see [Map Check and the Issues Window](map_check.md) for the window itself).
An issue about controls leads to their objects in the map.
**Check again** in the issues window repeats the check after the faults are mended.

The check looks for the following.

| Finding | Severity |
|---|---|
| A course has no start, or no finish. | error |
| The variations of a relay have a fault, for instance a variation without an end, a team variation whose number of branches does not fit the number of legs, or a leg which is in no branch. | error |
| A punching unit is at two controls which follow each other in a course. | error |
| A punching unit is at more than one control of a course. | warning |
| The climb of a course without variations is 0 m. | warning |
| A part of a course with a map exchange or a map flip has no control, or a part after the first does not begin with a start. | warning |
| Two or more courses are identical. | warning |
| A control is in no course. | warning |
| Two controls, or a start and a control, are closer to each other than 30 m (25 m in a map of 1:5000 or a larger scale). | warning |
| Courses run between two controls in both directions. | warning |
| A control description has no symbol in column D. | warning |
| Column F says crossing or junction, or column G says between, and columns D and E do not both have a feature. | warning |
| Columns D and E both have a feature, and neither column F says crossing or junction nor column G says between. | warning |
| A course has variations, so that its legs and their directions are not checked. | info |

In a relay the punching units are checked variant by variant, and the issue names the variants.
The distance between controls is measured in a straight line on the ground.
The limit of the check is smaller than that of the **Event** tab of the statistics,
which lists the pairs up to 60 m (30 m).

The control descriptions are edited as described in [Control Descriptions](course_descriptions.md),
relays and their variations in [Relays](course_relays.md).


### Report

**Courses > Print report...** opens the dialog *Course report*. The report is headed by the event title of
the course options, or by the name of the map file when there is none, and by the date of the day.

**Consistency check** and **Statistics** at the top say which of the two halves the report has.

The half of the check counts the errors, warnings and notes and then lists the findings under eight
headings, each with a table of the kind of the finding and what was found, or *None.*:
*Missing course items*, *Unused controls*, *Control description shortcomings*,
*Errors and warnings in the punching unit IDs*, *Identical courses*, *Legs in opposite directions*,
*Controls too close to each other*, *Relays and parts of courses*.

The half of the statistics has the tables of the statistics dialog: the event, the courses,
the course objects, the legs, the controls and courses, and the four lists of the **Event** tab.

| Button | What it does |
|---|---|
| **Print...** | Prints the report on a printer chosen in the print dialog of the system. |
| **Save as PDF...** | Writes the report as a PDF file on A4 paper in portrait, with margins of 15 mm. |
| **Save as HTML...** | Writes the report as an HTML file, which a browser or a word processor opens. |

The job runner writes the statistics with its step `course-statistics`, see [Job Runner](job_runner.md).
