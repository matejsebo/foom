---
title: Job Steps
keywords: Job runner, foom-cli, Step, Job file, Export, Import, Check, Template
parent: Reference
last_modified_date: 28 November 2026
nav_order: 0.71
---

These are the steps of a job file of the [job runner](job_runner.md) for map files, changes to the whole
map, imports, templates, the checks, the export and field copies. The steps for elevation data are in
[Job Steps for Elevation](job_steps_elevation.md), those for generated layout objects and for courses in
[Job Steps for Courses and Layout](job_steps_courses.md).

In the tables, a key without a default is optional and changes nothing when it is left out;
*required* marks the keys which a step must have. A key which the table of a step does not name rejects
the job. *Reports* names what the step adds to its line of the log.

- A *path* is a text, relative to the folder of the job file.
- *mm on the map* are map coordinates: millimetres on paper from the origin of the map, x to the right
  and y downwards.
- A *symbol number* is written as the symbol window shows it, as a text such as `"101.1"` or as a number.
- Every step but `open` and `new-map` needs an open map.


### Map files

#### open

Opens a map file of any format which FOOM reads and makes it the open map.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The map file |

Reports `path`, `objects` (the number of objects), `scale` and `warnings`.

#### new-map

Makes a map of an area as [the new map wizard](new_map_wizard.md) does: the symbols of a symbol set,
a georeferencing, the OpenStreetMap data of the area, a map service as a template and the terrain.
The map is saved and becomes the open map.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `box` | [south, west, north, east] | required | The area, in degrees of latitude and longitude |
| `symbol_set` | path | required | A map file whose symbols and colours the new map gets |
| `path` | path | required | Where the map is saved. Downloaded data and the terrain grid are written beside it |
| `scale` | whole number | the scale of the symbol set | The scale denominator. The symbols are scaled when it differs |
| `crs` | text | the UTM zone of the middle of the box | `EPSG:<code>`, or a PROJ specification |
| `declination` | number | 0 | The magnetic declination in degrees |
| `rotate_to_magnetic` | true, false | true | True: the map is turned to magnetic north by the declination. False: grid north is up |
| `osm` | path | downloaded | An OpenStreetMap file to import in place of the download |
| `osm_config` | path | as GDAL is set up | The configuration file of GDAL's OpenStreetMap driver |
| `endpoint` | text | the one of FOOM's settings | The address of the Overpass API service for the download |
| `crt` | path | the table shipped for the symbol set | The CRT file which assigns the symbols |
| `tile_service` | text | none | The name of a [map service](map_services.md) to add as a template |
| `elevation` | path, or `usgs` | none | A grid or a point cloud (`.las`, `.laz`) for the terrain; `usgs` downloads the terrain from the 3D Elevation Program of the U.S. Geological Survey |
| `elevation_cell` | number | 1 | The cell size in metres, for a point cloud and for the download |
| `elevation_url` | text | the one of FOOM's settings | With `usgs`: the address of the service |

Reports `path`, `osm` (the OpenStreetMap file), `elevation` (the terrain grid), `objects` and `warnings`.
The step needs a FOOM which was built with GDAL. For the steps which need the file of the map
(`backup`, the field copies), follow it with an `open` of the saved map.

#### save-as

Writes the map to a map file.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The file to write |
| `format` | text | the extension of `path` | A map file format by its extension: `foom`, `omap`, `xmap` or `ocd` |
| `version` | whole number | the default of the export | For OCD files: the version of the format, 8 to 12 or 2018 |
| `current` | true, false | false | True: the written file becomes the file of the map, as after **File > Save as...**, so that the steps which write beside the map write beside this file |

Reports `path`, `format` and `warnings`.

#### backup

Writes the map, as the steps before left it, into the folder `backup` beside the file it was opened from,
under the name of that file with the date and time, as **File > Backup now** does. The file itself is not
written. The step makes the folder and removes the oldest backups beyond `keep`.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `keep` | whole number, 1 or more | 10 | The number of backups kept for the file |
| `compress` | true, false | false | True: the backup is compressed |

Reports `path` and `warnings`. It fails for a map which was not opened from a file.


### Changes to the whole map

#### change-scale

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `scale` | whole number | required | The new scale denominator |
| `scale_symbols` | true, false | true | Whether the symbols are scaled with the map |

Objects, georeferencing and templates follow the change, about the origin of the map.
Reports `from` and `scale`.

#### set-georeferencing

At least one of the three keys is needed. See [Georeferencing](georeferencing.md).

| Key | Type | Meaning |
| --- | --- | --- |
| `crs` | text | `local`; `EPSG:<code>`; `UTM:<zone>` such as `UTM:13 N`; another system of the georeferencing dialog by its id, a colon and its parameters separated by commas; or a PROJ specification, which starts with `+` |
| `ref_point` | object | The reference point: `map` as [x, y] in mm on the map, and at most one of `projected` as [easting, northing] and `geographic` as [latitude, longitude] |
| `declination` | number | The magnetic declination in degrees |

After a change of `crs` without `projected` or `geographic`, the reference point keeps its geographic
position. Reports `crs`, `declination` and `grivation`.

#### replace-symbols

Replaces the symbol set of the map by that of another file, as **Symbols > Replace symbol set...** with
its options as the dialog opens: the whole new set is imported, symbols and colours which are then unused
are removed, and hidden and protected symbols stay so.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | A map file or symbol set file |
| `match` | `number`, `name` | `number` | How the symbols in use are matched to the new set |

Reports `path`, `replaced` (the number of symbols replaced), `unmatched` (the numbers of the symbols in use
for which the new set has none) and `warnings`.

#### apply-crt

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | A [CRT file](crt_files.md) whose rules give the objects of the map new symbols of the map |

Reports `path` and `rules` (the number of rules).


### Import

#### import

Imports a map file or a file of geodata into the open map. Data of another scale are brought to the scale
of the map, and georeferenced data are placed by the georeferencing.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The file to import |
| `crt` | path, or false | for geodata, the rule table which FOOM ships for the dataset and the symbol set | A [CRT file](crt_files.md) which assigns the map's symbols to the imported objects. `false`: default symbols |
| `layer` | text, or a list of texts | all layers | For geodata: the layers to import |
| `clip` | [E min, N min, E max, N max] | none | For geodata: only what lies inside this box, in the projected coordinates of the map |

`layer` and `clip` are the options of the [import of geodata](import_geodata.md); with a map file they make
the step fail. Reports `path`, `objects` (the number added), `rules`, `rescaled_from` (the scale of the
imported data when it differed), `dataset` and `crt` (when FOOM chose the table), and `warnings`.

#### import-pdf

Adds the vector content of a page of a PDF file as objects.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The PDF file |
| `page` | whole number | 1 | The page, counted from 1 |
| `scale` | whole number | the scale of the map | The scale at which the page was drawn |
| `centre` | [x, y] | [0, 0] | Where the middle of the page goes, in mm on the map |
| `text` | true, false | true | Whether text objects are made |

Reports `path`, `objects`, `areas`, `lines`, `texts`, the numbers `images`, `shadings` and `patterns` of
what was left out, and `warnings`. The step needs a FOOM which was built with Poppler.

#### import-gnss

Loads a file of NMEA sentences as objects, as **Tools > GPS > Import GNSS file...** does
(see [GNSS Positions](gnss.md)). The map must be georeferenced.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The NMEA file |
| `as` | `track`, `waypoints`, `positions` | `track` | One line through the positions, a point for every waypoint, or a point for every position |
| `symbol` | symbol number | required | A line symbol for a track, a point symbol otherwise |

Reports `path`, `objects`, `fixes`, `waypoints`, `skipped` (positions which were not valid) and
`bad_checksums`.


### Templates

The runner has no view, so there is no step to show or hide a template: the export draws every template
when its key `templates` is true. A template is named by its file name (the case of the letters does not
matter), by its path, or by its place in the template list, counted from 1 at the top.

#### add-template

Opens a file as a template behind the map: an image, a map file, or a file of vector data.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The file |
| `georeferenced` | true, false | true when the map is georeferenced and the file brings a georeferencing | Whether the template is placed by its georeferencing |
| `crs` | text | the system of the map | The coordinate reference system of a file which names none, written as for `set-georeferencing` |
| `center` | [x, y] | [0, 0] | For a template which is not georeferenced: its position, in mm on the map |
| `meters_per_pixel` | number above 0 | | For an image: the size of a pixel on the ground |
| `dpi` | number above 0 | | For an image: the resolution of a scan at the scale of the map |
| `rotation` | number | 0 | The rotation in degrees, counter-clockwise |

An image which is not georeferenced needs `meters_per_pixel` or `dpi`, not both. The step fails for a file
which does not load, for a georeferenced template or a vector file on a map which is not georeferenced
(run `set-georeferencing` first), and for a track file, which is loaded with `import-gnss` or as vector data.
Reports `path`, `type`, `georeferenced` and `templates` (their number).

#### remove-template

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `template` | a name, a number, or a list of these | required | The templates to remove |

A template which the map does not have fails the step, and none is removed.
Reports `removed` and `templates`.

#### georeference-template

Places one template anew. Besides `template`, the step takes exactly one of three ways.

| Key | Type | Meaning |
| --- | --- | --- |
| `template` | a name or a number | Required: the template |
| `georeferenced` | true, false | True: the template is placed by the georeferencing of its file, with `crs` as for `add-template`. False: it stays where it is and is no longer georeferenced |
| `pass_points` | a list of objects `{"from": [x, y], "to": [x, y]}` | Pairs of positions in mm on the map: where a point of the template is, and where it belongs. One pair moves the template; two and more also turn and scale it |
| `center`, `meters_per_pixel`, `dpi`, `rotation` | as for `add-template` | The place of a template which is not georeferenced |

Reports `georeferenced` and, for pass points, `error`: the largest distance in mm which remains between
where a point goes and where it belongs.


### Checking the map

#### check

Runs the checks of the map and writes the issues to a file.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `rules` | a list of texts | `["map"]` | The checks to run: `map` ([the map check](map_check.md)), `legibility` ([the legibility check](legibility_check.md)), `courses` (the consistency check of the [courses](course_reports.md)), or the id of a single rule such as `area-open`, which runs its check and keeps only the named rules |
| `out` | path | no file | The file of the issues; it must end in `.csv` or `.json` |
| `gap` | number above 0 | by the scale of the map | For `legibility`: the smallest gap between objects, in mm |
| `between_contours` | true, false | false | For `legibility`: test the gap between two contours too |
| `standard_minimums` | true, false | true | For `legibility`: take the minimum length and area of the standard for a symbol which has none of its own |
| `fail_on` | `error`, `warning`, `info` | never | The step fails when an issue of this severity or a higher one is found. The file is written all the same |

The CSV file has the columns `rule`, `severity`, `objects`, `x`, `y`, `measured`, `limit` and `message`.
The JSON file is an object with the list `issues`, whose members have the same and `subject`.
`x` and `y` are in mm on the map.

Reports `path`, `issues`, `errors`, `warnings` and `infos` (numbers; here `warnings` is a number, not a
list) and `rules`, an object with the number of issues of each rule. The templates of the map are loaded
before the map check, so that a missing file is found.


### Export

#### export

Writes the map as an image, as a PDF file, or in another export format. The format follows from `format`
or from the extension of `path`. A map file is written with `save-as`.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The file to write |
| `format` | text | the extension of `path` | `png`, `bmp`, `tif`, `tiff`, `jpg`, `jpeg`, `gif`, `pdf`, or another export format by its extension, such as `dxf` or `gpx` |

For images and PDF files, the keys of the print dialog (see [print and export options](print_output.md)):

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `extent` | text, or [x, y, width, height] | `print-area` | `print-area`: the print area which is saved in the map. `map`: the extent of what is drawn. Another text: the [extent](extents.md) of that name, with its scale and page. A list: a box in mm on the map |
| `scale` | whole number | as saved in the map | The scale denominator of the output |
| `dpi` | whole number | as saved in the map | The resolution |
| `mode` | `vector`, `raster`, `separations` | `vector` for PDF | How a PDF file is made. An image is always `raster` |
| `templates` | true, false | as saved in the map | Whether the templates are drawn |
| `grid` | true, false | as saved in the map | Whether the grid is drawn |
| `overprinting` | true, false | as saved in the map | Whether overprinting is simulated |

For PDF files only:

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `paper` | text, or [width, height] | as saved in the map | The key of a page size, such as `A4`, or a size in mm |
| `orientation` | `portrait`, `landscape` | as saved in the map | Needs `paper` with the key of a page size |
| `overlap` | [horizontal, vertical] | as saved in the map | The overlap of the pages in mm |

An extent given as `map` or as a box goes onto a single page of its size, unless `paper` is given: then it
is laid out on pages of that paper.

For images only:

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `colours` | `rgb`, `256`, `grey` | `rgb`; `256` for GIF | Full colour, a palette of 256 colours, or grey. A GIF has no `rgb`, a JPEG no `256` |
| `tiles` | whole number, or [width, height] | one image | The image is cut into tiles of this size in pixels, a file for each |
| `world_file` | true, false | false | True: a world file is written beside every image. The map needs a projected georeferencing |
| `plates` | `spot`, `cmyk` | none | Plates in place of one image: `spot` writes a file for every spot colour, `cmyk` one TIFF file of four channels |
| `depth` | 8, 1 | 8 | With `spot`: grey plates of 8 bits, or plates of 1 bit |
| `halftone` | true, false | false | With `depth` 1: screened plates in place of line art |
| `compression` | `lzw`, `fax` | `lzw` | With `depth` 1 and TIFF: `fax` writes fax group 4 compression |

Plates are written as TIFF or PNG, and `colours`, `tiles` and `world_file` do not go with them.
GIF files and CMYK plates need a FOOM which was built with GDAL. An image has a white ground.

For DXF files only:

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `crt` | path | none | A cross-reference table which gives the symbols their layers |
| `crt_only` | true, false | false | With `crt`: only the objects of the symbols which the table names are written |
| `write_crt` | path | none | Writes the table of the export, the symbols with their layers, to this file |

Reports `path` and `format`; for an image also `colours`, `width` and `height` in pixels, `dpi` and
`files` (the tiles or plates); for a PDF file `pages`. `warnings` names what is not in the output because it
is hidden, and the colours whose blend mode a vector PDF does not show.

The key `course` is refused: course data are written by `export-courses` and the maps of the courses by
`export-course-maps`.


### Field copies

These three steps do what the commands of **File > Field copy** do (see [Field Copies](field_copies.md)).
They need a map which was opened from a `.foom`, `.omap` or `.xmap` file, and they save that file in place.

#### field-copy-create

Writes a field copy and its base snapshot, and records the copy in the map.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The file of the copy |
| `extent` | [x, y, width, height] | the whole map | Only the objects which touch this box, in mm on the map |
| `templates_dpi` | whole number | not made | The templates as images of this resolution, in the folder `<copy name>.templates`, which the step makes |
| `review` | true, false | false | True: a review copy, of which only the sketch part comes back |

Reports `path`, `id` (the id of the copy) and `base` (the base snapshot).

#### merge-from-file

Merges a returned field copy, saves the map and makes the copy the new base.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `path` | path | required | The returned copy |
| `conflicts` | `fail`, `mine`, `theirs`, `both`, `prefilled` | `fail` | What is done with conflicts: the step fails and nothing is written; the map's object is kept; the copy's is taken; both are kept; or the action which the comparison filled in is taken |
| `definitions` | `mine`, `theirs` | `mine` | Which definition a symbol or colour gets which differs between the two |
| `transform` | true, false | false | True: a copy with another georeferencing is transformed into that of the map |

Reports `path`, `id`, `two_way` (true when the base snapshot was missing), `transformed`, the numbers
`incoming`, `outgoing` and `conflicts` of the comparison, the numbers `added`, `replaced` and `deleted` of
objects, `symbols`, `colors` and `parts` which were added, `definitions` which were taken, and `warnings`
for every definition which differs and was kept.

#### field-copy-close

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `id` | text | the only open copy | The id of the copy to close; needed when several are open |

Removes the record of the copy and deletes its base snapshot. Reports `open_copies`, the number which remain.
