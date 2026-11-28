---
title: Importing Points
keywords: Import, Points, CSV, Text file, Coordinates, Survey
parent: Templates and Data
last_modified_date: 28 November 2026
nav_order: 0.56
---

**File > Import points...** makes point objects from a text file which has one point in a row and its
values in columns: a list of surveyed points, of control sites, of boulders taken from another source.
A column can hold the number of the symbol, a height and a text which is set beside the point.

The file is plain text in UTF-8, such as a `.csv`, `.txt`, `.tsv` or `.xyz` file.
After the file is chosen, the *Import points* dialog shows its first rows and asks how to read them.
The objects are added to the current map part and are selected afterwards.
The whole import is one step of **Edit > Undo**.


### Rows and columns

**Delimiter** is what separates the columns: *Comma*, *Semicolon*, *Tab* or *Blanks* (one or more spaces
or tabs). FOOM proposes the first of tab, semicolon and comma which occurs equally often in each of the
first five rows, and *Blanks* when none does. A value in double quotes may contain the delimiter.

**The first row holds the column names** leaves the first row out of the points and uses it to name the
columns. FOOM proposes it when the first row has text where the second has a number.

The table under it shows the first eight rows as they are read with these two choices.
Empty rows are ignored.

Numbers are written with a decimal point. A decimal comma is read as well, in a value which has a comma
and no point.


### Columns

| Field | Meaning |
| --- | --- |
| **X, easting or longitude** | The column of the first coordinate. |
| **Y, northing or latitude** | The column of the second coordinate. It must be another column. |
| **Elevation** | Optional. The value is written, as it stands in the file, to the tag `ele` of the point (see [Object Tags](object_tags.md)). |
| **Text** | Optional. A row with a value here gets a text object besides its point. |
| **Symbol number** | Optional. A row whose value is the number of a point symbol of the map, such as `204` or `204.1`, gets that symbol. |

The optional columns start at *None*. With column names in the first row, FOOM chooses the columns by name:

| Field | Names which are recognised |
| --- | --- |
| X | `x`, `e`, `east`, `easting`, `lon`, `long`, `longitude` |
| Y | `y`, `n`, `north`, `northing`, `lat`, `latitude` |
| Elevation | `z`, `ele`, `elevation`, `height`, `alt`, `altitude` |
| Text | `name`, `text`, `label` |
| Symbol number | `code`, `symbol`, `number` |

Capital letters do not matter. Without such names the first column is X and the second Y.


### Coordinates

**System** says what the two coordinates are:

- *Map coordinates*: easting and northing in the map's own projected coordinates
  (for a map without a coordinate reference system, metres on the ground from its reference point).
- *WGS 84, longitude and latitude*: degrees with decimals, the longitude in the X column.
  FOOM chooses this when the column names are those of longitude and latitude.
- *Other coordinate reference system*: easting and northing in the system of **Specification**,
  an EPSG code such as `EPSG:32613` or a PROJ specification.
- *Paper millimetres*: millimetres on the map from the map's origin, x to the right and y upwards.

The two choices in the middle are offered only for a map with a coordinate reference system
(see [Georeferencing](georeferencing.md)).


### Symbols

**Default point symbol** is the symbol of every point whose row names no symbol, or a number which is not
that of a point symbol of the map. It starts at the symbol which is active in the symbol window,
when that is a point symbol.

**Text symbol** is the symbol of the texts. It is needed when a **Text** column is chosen.
Each text is placed with its middle on its point; move the texts afterwards where they cover the points.

**OK** is enabled when a point symbol is chosen, X and Y are different columns, the specification of
another coordinate reference system is filled in, and a text symbol is chosen for a text column.


### What is reported

- A row in which X or Y is no number is skipped. After the import, FOOM lists the line numbers of such rows.
- With a **Symbol number** column, FOOM says how many points got the default symbol.
- When no row has numbers in the two columns, nothing is imported and a message says so.

For points in a geospatial format such as GeoPackage, Shapefile or GPX use
[Import geodata](import_geodata.md) instead.
