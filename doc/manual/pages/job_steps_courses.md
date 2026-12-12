---
title: Job Steps for Courses and Layout
keywords: Job runner, foom-cli, Step, Courses, Course maps, Routes, Generators, Scale bar, Legend
parent: Reference
last_modified_date: 28 November 2026
nav_order: 0.714
---

These steps of a job file of the [job runner](job_runner.md) make the generated layout objects of a map,
and read and write course data and the maps of the courses. The other steps, and how the tables are read,
are in [Job Steps](job_steps.md). All of them need an open map.


### Generated layout objects

#### generate

Runs one of the generators of **Map > Generate** (see [Generators](generators.md)) and adds its objects
as one group.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `generator` | text | required | The generator: `gen-scale-bar`, `gen-north-lines`, `gen-legend`, `gen-north-arrow`, `gen-grid`, `gen-graticule`, `gen-name-index`, `gen-trim-marks` or `gen-qr-code` |
| `at` | [x, y] | required for some | The anchor in mm on the map, for the generators which the editor places with a click: scale bar, north arrow, legend, name index and QR code. The others take their place from their outline or extent and refuse the key |
| `outline` | a list of points [x, y] | | For north lines, grid and graticule: the outline to which they are clipped, at least three points in mm on the map. It stands for the selected closed path of the editor |

The other keys are the settings of the generator's dialog. Each is optional and has the default of the
dialog. A symbol is given by its symbol number; an empty text lets the generator choose or make its symbol.
A symbol number which no symbol of the right kind has fails the step.

| Generator | Key | Type | Default | Meaning |
| --- | --- | --- | --- | --- |
| `gen-scale-bar` | `style` | `blocks`, `ticks` | `blocks` | Alternating blocks, or a line with ticks |
| | `length_m` | number, 0 to 1000000 | 0 | The length in metres on the ground; 0 chooses it |
| | `divisions` | whole number, 1 to 50 | 5 | The number of divisions |
| | `show_ratio` | true, false | true | The scale is written as a ratio |
| | `contour_interval_m` | number, 0 to 1000 | 0 | The contour interval which is written; 0 writes none |
| | `line_symbol`, `area_symbol`, `text_symbol` | symbol number | automatic | The symbols |
| `gen-north-lines` | `spacing_m` | number, 0 to 100000 | 0 | The spacing in metres on the ground; 0 takes the default |
| | `angle` | number, -180 to 180 | 0 | The angle in degrees, clockwise from up |
| | `clip` | `extent`, `selection` | `extent` | The extent of the map objects, or the `outline` |
| | `line_symbol` | symbol number | automatic | The symbol |
| `gen-legend` | `points`, `lines`, `areas`, `texts` | true, false | true | The kinds of symbols which are listed |
| | `only_used` | true, false | false | Only the symbols which are used |
| | `include_hidden` | true, false | true | Hidden symbols too |
| | `show_number` | true, false | false | The symbol number is written |
| | `group_headings` | true, false | true when the map has symbol groups | Headings from the symbol groups |
| | `icon_width`, `icon_height` | number, 1 to 200 | 10, 5 | The size of a sample in mm |
| | `line_spacing` | number, 0 to 100 | 1 | The space between the rows in mm |
| | `label_width` | number, 5 to 500 | 45 | The width of the labels in mm |
| | `max_column_height` | number, 0 to 5000 | 0 | The height of a column in mm; 0 makes one column |
| | `text_symbol` | symbol number | automatic | The symbol |
| `gen-north-arrow` | `design` | `arrow`, `needle`, `barb` | `arrow` | An arrow, a compass needle, or a line with a barb |
| | `size` | number, 2 to 500 | 15 | The height in mm |
| | `reference` | `magnetic`, `true`, `grid` | `magnetic` | The north to which it points |
| | `letter` | true, false | true | The letter N above the tip |
| `gen-grid` | `spacing_e` | number, 0 to 10000000 | 0 | The spacing of the eastings in metres; 0 chooses it |
| | `spacing_n` | number, 0 to 10000000 | 0 | The spacing of the northings; 0 takes that of the eastings |
| | `offset_e`, `offset_n` | number | 0 | The offsets of the lines in metres |
| | `vertical`, `horizontal` | true, false | true | The lines of constant easting, of constant northing |
| | `junction_vertices` | true, false | false | Vertices where the lines cross |
| | `labels` | true, false | true | Labels at the frame |
| | `clip` | `extent`, `selection` | `extent` | As for north lines |
| | `line_symbol`, `text_symbol` | symbol number | automatic | The symbols |
| `gen-graticule` | `interval_min` | number, 0 to 600 | 0 | The interval in minutes of arc; 0 chooses it |
| | `lat_min`, `lat_max`, `lon_min`, `lon_max` | number | 0 | The bounds in degrees; all 0 takes them from the map |
| | `lines`, `labels` | true, false | true | The lines, and the labels at the frame |
| | `clip` | `extent`, `selection` | `extent` | As for north lines |
| | `line_symbol`, `text_symbol` | symbol number | automatic | The symbols |
| `gen-name-index` | `symbols` | text | all | The numbers of the text symbols whose texts are listed |
| | `cells` | `grid`, `graticule` | `grid` | Cells of letters and numbers, or of latitude and longitude |
| | `origin_x`, `origin_y` | number | the top left of the map objects | The left edge of column A and the top edge of row 1, in mm on the map |
| | `cell_width`, `cell_height` | number, 1 to 10000 | 50 | The size of a cell in mm |
| | `cell_minutes` | number, 0.01 to 600 | 1 | The size of a cell of latitude and longitude, in minutes of arc |
| | `rows_per_column` | whole number, 1 to 10000 | 40 | The names in a column |
| | `column_width` | number, 25 to 1000 | 60 | The width of a column in mm |
| | `text_symbol` | symbol number | automatic | The symbol |
| `gen-trim-marks` | `extent` | text | the print area | The name of the [extent](extents.md) whose rectangle is trimmed |
| | `bleed` | number, 0 to 100 | 3 | The bleed in mm |
| | `mark_length` | number, 1 to 100 | 5 | The length of the marks in mm |
| | `bleed_rectangle` | true, false | true | The rectangle of the bleed is drawn |
| | `line_symbol` | symbol number | automatic | The symbol |
| `gen-qr-code` | `text` | text | empty | The text or address of the code. An empty text fails the step |
| | `module` | number, 0.1 to 20 | 0.5 | The size of a module in mm |
| | `quiet_zone` | whole number, 0 to 20 | 4 | The quiet zone in modules |
| | `ec_level` | `L`, `M`, `Q`, `H` | `M` | The error correction |
| | `background` | true, false | true | A white ground behind the code |
| | `area_symbol` | symbol number | automatic | The symbol |

The runner has no selection: `"clip": "selection"` needs `outline`, and `outline` alone means it.
Reports `generator`, `group` (the number of the group), `objects` and `part` (`layout` or `map`).

#### regenerate

Builds generated groups anew from the settings which they keep, as **Map > Regenerate** does, for example
after `change-scale` or `set-georeferencing`.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `generators` | a list of generator ids | all | Only the groups of these generators |

Reports `groups`, the number which were built anew.


### Course data

#### import-courses

Reads course data from a file (see [Importing and Exporting Courses](course_interchange.md)).

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The file |
| `format` | `iof`, `gpx`, `kml`, `kmz` | by the extension of `path`; else `iof` | IOF XML, GPX, KML or KMZ |
| `objects` | true, false | true | Whether the course objects are made |
| `courses` | true, false | true | Whether the courses are made |
| `classes` | true, false | true | For IOF XML: whether the classes are made |

Reports `path`, the numbers `objects_added`, `objects_found`, `courses_added` and `relay_variants`, for
IOF XML also `classes_added` and `taped_routes`, and lists of what was left out: `objects_not_made`,
`courses_existing`, `codes_missing`, `classes_skipped`, `tracks_not_courses`.

#### export-courses

Writes the course data to a file.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The file |
| `format` | `iof`, `gpx`, `kml`, `kmz` | by the extension of `path`; `.xml` is `iof` | The format |
| `course` | text | all courses | For GPX, KML and KMZ: the name of one course, which alone is written |
| `per_course` | true, false | false | For GPX, KML and KMZ: a file for every course, `<name>.<course>.<extension>` beside `path` |
| `dpi` | whole number | 300 | For KMZ: the resolution of the picture of the map |
| `tiles` | true, false | true | For KMZ: the picture in tiles in place of one image |
| `templates` | true, false | true | For KMZ: the templates are in the picture |

`course` and `per_course` do not go together. Reports `files` and `skipped` (the courses left out).

#### course-statistics

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `out` | path | required | The text file of the statistics of the courses, as **Courses > Statistics...** exports it |

Reports `path`, `courses`, `controls` and `classes` (numbers).
See [Course Statistics, Check and Report](course_reports.md).

#### load-canvases

Replaces the canvases of the course data by those of a canvas XML file
(see [Canvases](course_canvases.md)). The rectangles of the canvases become extents of the map.

| Key | Type | Meaning |
| --- | --- | --- |
| `path` | path | The canvas XML file |
| `xml` | text | The same content as a text. Exactly one of the two keys is needed |

Reports `canvases` and `extents` (numbers).


### Maps of the courses

#### export-course-maps

Writes the maps of the courses, as **Courses > Export course maps...** does
(see [Course Maps](course_maps.md)). The step makes the folder. The files are named
`<name of the map file>.<sheet>.<extension>`.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `folder` | path | required | The folder for the files |
| `courses` | a list of names | all courses | The courses |
| `relay` | `variants`, `runners` | `variants` | For relays: a map for every variant, or for every runner |
| `extent` | text | the print area | The name of an [extent](extents.md) of the map |
| `scale` | whole number | that of the extent or the map | The scale denominator of the print |
| `canvases` | true, false | false | True: the maps are those of the canvases, each with its extent, scale and description box; `extent` and `scale` are not used |
| `routes` | true, false | false | True: the routes which the map keeps are drawn over the courses |
| `format` | text | `pdf` | `pdf`, or a map file format (`foom`, `omap`, `xmap`, `ocd`) for map files in place of PDF files |
| `placing` | `separate`, `pages`, `beside`, `below`, `original` | `separate` | A file for every map; or all maps in one file `<name of the map file>.Courses.<extension>`: as pages of a PDF file, beside or below each other in a map file, or over each other at their place |
| `content` | `map`, `course-only`, `descriptions` | `map` | For PDF files: the map with the course, the course alone for printing onto maps which are printed already, or the control descriptions alone |
| `intensity` | number, 10 to 100 | 100 | For PDF files: the opacity of the course in percent |
| `line_width` | number, 50 to 200 | 100 | For PDF files: the line widths of the course in percent |
| `stretch_x`, `stretch_y` | number, 90 to 110 | 100 | For the course alone: the stretch in percent |
| `mirror` | true, false | false | For the course alone: left and right are swapped |
| `offset_x`, `offset_y` | number, -25 to 25 | 0 | For the course alone: the shift to the right and upwards in mm |

With a map file format, `extent`, `scale`, `canvases` and `routes` are not used.
Reports `folder`, `files` (their number) and `skipped`.


### Route analysis

#### analyse-routes

Searches the fastest routes of the legs of all courses (see [Route Analysis](route_analysis.md)) and keeps
them in the map, so that a `save-as` after this step writes them.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `out` | path | no file | A text file of the routes |
| `alternatives` | whole number, 0 to 5 | 0 | The number of alternative routes which are searched for every leg |
| `cache` | true, false | false | True: the terrain which the search prepares is read from, and written to, the file `<map file>.~route` beside the map |
| `choices` | path | no file | With `alternatives`: a JSON file of the route choices of every leg |

Reports `tables`, `routes`, `missing` (legs without a route), `outside` (legs outside the route perimeter),
`alternatives`, `splits` and `whole` (with `alternatives`: the places where the routes of a leg part, and how many
of them are a choice of the whole route), `terrain` (with `cache`: `made`, `file` or `memory`) and `skipped`.

The file of `choices` is a list with an object for every leg which was searched once: `from`, `to`, `fastest`,
`alternatives`, `splits` and `detours`. A route has `length_m`, `time_s`, `climb_m` and `path`, its places with
the time at each, `[x, y, s]` with x and y in mm of the map; an alternative also has `extra_pct`, how much longer
it takes than the fastest route, and `prominence_s`, by how much the ground between it and the other way is slower
than it (`prominence_beyond` true when that ground lies beyond the search, which reaches a quarter beyond the time
of the fastest route: the number is then the least it is), `across_m`, how wide the slower ground between it and
the fastest route is across (`impassable` where it cannot be run), and `local_ratio`, its time over its own stretch
over that of the fastest route over the same stretch. A split has `from_m` and `to_m`, where the routes leave
the fastest route and where they are past what lies between, in m along it; `whole`; `options`, the numbers of the
alternatives from 1 on; and `through`, the route straight across, or `blocked` where the straight line crosses
something impassable. A detour is a place where the fastest route goes around something with no alternative beside
it, with `through` as a split has it.

#### export-routes-map

Writes a PDF file with a page for every course of which routes are kept: the map with the routes.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `out` | path | required | The PDF file |
| `courses` | a list of names | all courses with routes | The courses which get a page |
| `extent` | text | | The name of an [extent](extents.md) of the map |
| `captions` | true, false | true | Whether the captions of the routes are drawn |

Reports `path` and `pages`. It fails when no course has routes.
