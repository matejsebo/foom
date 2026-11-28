---
title: Importing and Exporting Courses
keywords: Courses, IOF XML, GPX, KML, KMZ, Export, Import, Relay variations, OCD
parent: Course Setting
last_modified_date: 28 November 2026
nav_order: 0.8
---

The course objects, the courses and the classes of a map can be written for event software,
for GPS devices and for map viewers, and read from such files.
The commands are in the **Courses** menu:

| Command | File |
|---|---|
| **Export courses (IOF XML 3.0)...** | Course data of the IOF Data Standard 3.0, `.xml` |
| **Export courses (GPX)...** | Waypoints and tracks, `.gpx` |
| **Export courses (KML)...** | Placemarks and lines, `.kml` |
| **Export courses (KMZ)...** | The placemarks and lines with a picture of the map, `.kmz` |
| **Export relay variations...** | Which team runs which variant, `.txt` |
| **Import IOF XML...** | Course data of the IOF Data Standard 3.0 |
| **Import GPX or KML...** | `.gpx`, `.kml` or `.kmz` |

The exports change nothing in the map. Each import is one step of **Edit > Undo**.
The job runner has the steps `export-courses` and `import-courses` for the same files,
see [Job Runner](job_runner.md).


### What the map needs

GPX, KML and KMZ files hold geographic coordinates. The map must be georeferenced for them, both ways:
it needs real-world coordinates and a coordinate reference system (see [Georeferencing](georeferencing.md)).
Otherwise FOOM says that the map is not georeferenced, and writes or reads nothing.

IOF XML files work with every map. They hold the place of every control on the map in millimetres,
and its geographic position too when the map is georeferenced.

An import makes course objects with the map's symbols for the start, the control and the finish.
A map without these symbols gets them with **Courses > Add course symbols**
(see [The Course Dock](course_dock.md)). The new objects go into the current map part.


### Export courses (IOF XML 3.0)

One file holds all courses:

- the event title of the course options, the scale of the map and the extent of its objects;
- every start, control and finish with its code, its punching unit IDs and its position;
- every course with its name, its length in metres, its climb when it is not 0, and its start, controls
  and finish in their order, each with the length of the leg which leads to it;
- a marked route before a control as a taped route with its length, and a mandatory crossing point or
  passage as the special instruction of the control which follows it;
- every class with its course and its number of runners.

A relay is written variant by variant: every variant is a course named by the relay, an underscore and
the code of the variant, such as `Relay_1AA`, in the course family of the relay.
The teams follow with their start numbers and the course of every leg.
A one-man relay has a course for every order of loops which a runner runs, and the runners with theirs.

Left out, and named in the message at the end, are relays whose variations have a fault and courses with
fewer than two of start, controls and finish.


### Export courses (GPX) and (KML)

A GPX file (version 1.1) has a waypoint for every start, control and finish: its code as the name,
its control description in words as the description, and *Start*, *Control* or *Finish* as the type.
Every course is a track from its start over its controls to its finish; a marked route is followed
along its line. Every variant of a relay is a track of its own, named as in the IOF XML file.

A KML file (version 2.2) has the same in two folders: *Course objects* with a placemark for every object,
and *Courses* with a line for every course. The document is named by the event title.

When the map has more than one course, FOOM asks **Write one file for every course?**
*Yes* writes, beside the chosen file, a file for every course with that course and its objects alone:
for the chosen name `event.gpx` and a course *Long* the file `event.Long.gpx`.
*No* writes all courses into the one file.

Course objects without a place in the map are not written.
A map without any course object which can be written gives no file.


### Export courses (KMZ)

A KMZ file is the KML file of the courses together with a picture of the map, which a viewer lays on the
ground under the placemarks and lines. The picture has 300 dots per inch and is cut into tiles.
It shows the print area of the map, or, when the map has no print settings, everything which is drawn
with 5 mm around it. The background maps are in the picture as the map window shows them.

With one file for every course, the picture of a course without variations is its course map:
the map with that course alone (see [Course Maps](course_maps.md)).

Making the pictures takes a while for a large map. KMZ files need a FOOM which was built with
[GDAL](gdal.md).


### Export relay variations

**Courses > Export relay variations...** writes a text file which says which team runs which variant.
Every relay has a block: a line with the name of the relay and its class, separated by a semicolon,
and then a line for every runner with the start number, the leg and the code of the variant.

```
Relay;Women
101.1: 1AA
101.2: 2BB
101.3: 3C
102.1: 1BB
```

For a one-man relay every runner has one line with the letters of his loops in their order.
The number of teams and the first start number are those of the class of the relay
(see [Relays](course_relays.md)).
A relay whose variations have a fault is left out and named; the consistency check says what the fault is
(see [Course Statistics, Check and Report](course_reports.md)).


### Import IOF XML

**Courses > Import IOF XML...** asks for the file and then for what is taken from it:
**Course objects (start, controls, finish)**, **Courses** and **Classes**.
A file which is not course data of the IOF Data Standard 3.0 is refused.

- *Course objects.* Every control of the file whose code the map does not have becomes a point object.
  It is placed by its geographic position when the file has one and the map is georeferenced, else by its
  position on the map, brought from the scale of the file to the scale of the map.
  The punching unit IDs come with it. An object whose code the map has stays where it is.
- *Courses.* A course whose name the map does not have is added with its start, controls and finish,
  its climb, and its mandatory crossing points and passages. What the length of the file has more than
  the course measures in the map becomes the extra length of the course.
  A course whose name the map has is not touched.
- *Classes.* A class is added with its course and its number of runners,
  unless the map has a class of that name or does not have the course.

The message at the end counts what was made and names what was not:
controls without a place, without a symbol in the map or with a blank in their code;
codes which a course uses and the map lacks; classes which were not added.
Two things of a file are never read: its taped routes, which have no objects,
and the variants of a relay which the map has.


### Import GPX or KML

**Courses > Import GPX or KML...** reads a GPX file, a KML file or the KML document of a KMZ file,
and asks what is taken: **Course objects (start, controls, finish)** and **Courses**.

- *Course objects.* Every waypoint, or placemark with a point, becomes a course object with the name of
  the waypoint as its code, unless the map has that code already.
  The type of the waypoint says what it is, as FOOM writes it; without a type the name does:
  `S` and digits is a start, `F` and digits a finish, everything else a control.
- *Courses.* A track, a route or a line becomes a course when it begins and ends at a start, a control
  or a finish of the map, within 1 m on the ground. The course gets the objects at which the points of
  the track lie, in the order of the track, and the name of the track.
  A track without a name is named *Track 1*, by its place in the file.

A track whose name the map has as a course is not touched, a track which is a variant of a relay of the
map is not read, and a track which does not begin and end at course objects is named in the message
at the end.

To take courses from a file whose waypoints are new to the map, leave both boxes checked:
the objects are made first, and the tracks then find them.


### Course data in OCD files

OCD files of the versions 12 and 2018 hold course data, and FOOM reads and writes them with the map:
the course objects, the courses, the classes, the course options, the canvases,
the base pace and the two switches of the route settings, and the routes of the route analysis with
their captions. A file of version 2018 also holds the grid which is embedded for course setting.

Not in an OCD file are the runnability of single symbols, the route perimeter and the via points of
the routes (see [Route Analysis](route_analysis.md)); save the map as a FOOM file to keep them.
Saving as an older OCD version writes the map without the course data, and says so in a warning.
The file formats as a whole are described in [Map File Formats](file_formats.md).
