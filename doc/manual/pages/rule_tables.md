---
title: Rule Tables for Known Datasets
keywords: Import, CRT, Rule table, OpenStreetMap, The National Map, USGS, Symbols
parent: Templates and Data
last_modified_date: 28 November 2026
nav_order: 0.57
---

A rule table is a [CRT file](crt_files.md) which gives the objects of imported data the symbols of the map,
by the attributes which the data carry. FOOM ships rule tables for two datasets, OpenStreetMap and
The National Map of the U.S. Geological Survey, and chooses the fitting table itself when such data are
imported with **File > Import geodata...** (see [Importing Data](import_geodata.md)) or by the
[new map wizard](new_map_wizard.md).

The data come in with attributes as [object tags](object_tags.md): a road of OpenStreetMap has the tag
`highway`, a stream of The National Map the tags `FType` and `FCode`. A rule names a symbol number and a
condition on the tags; the objects which fulfil the condition get the symbol.


### The tables which ship

| Dataset | ISOM 2017-2 | ISSprOM 2019 | ISSkiOM 2019 |
| --- | --- | --- | --- |
| OpenStreetMap | `OSM-ISOM 2017-2.crt` | `OSM-ISSprOM 2019.crt` | `OSM-ISSkiOM 2019.crt` |
| The National Map | `TNM-ISOM 2017-2.crt` | `TNM-ISSprOM 2019.crt` | none |

The tables are in the folder `symbol sets` of the program's data, beside the symbol sets.
A table is named after the dataset (`OSM` or `TNM`) and the symbol set ID of the map for which it is made.
The ID of a map is shown and changed with **Symbols > Symbol set ID...**; a map which was started from one of
the shipped symbol sets has the ID of that set.


### How the data are recognised

FOOM looks into the files which are to be imported:

| Dataset | The files are recognised by |
| --- | --- |
| OpenStreetMap | their format: `.osm` and `.pbf` files |
| The National Map | their attributes: a whole-number attribute `TNMFRC` (roads), an attribute `TrailType` (trails) or `ContourElevation` (contours), whole-number attributes `FType` and `FCode` (hydrography, structures), or a whole-number attribute `FCode` in a layer whose name contains `Trans_` (railways, runways) |

Capital and small letters make no difference here. When several files are imported at once, each of them
must be recognised, and all as the same dataset; otherwise none is.


### How a table is chosen

When the files are recognised and there is a table for the dataset and the symbol set ID of the map,
the *Import geodata* dialog opens with

- **Symbols** set to *CRT file*,
- the table in the field **CRT file**,
- for The National Map, **Layer name tag** set to *Layer name*, which its rules need,

whatever was used in the import before. Under the field stands *Rule table for ... chosen from the data.*
with the name of the dataset. OpenStreetMap files are also set to the coordinate system choice **As detected**.

There is no table, and the dialog opens with the options of the last import, when the data are not recognised,
when the map has no symbol set ID, or when no table exists for that symbol set.
The new map wizard uses the OpenStreetMap table of the chosen symbol set in the same way.

Objects which no rule fits keep the default symbols of the import. They can be found afterwards by their
symbol and their tags (see [Find objects](find_objects.md)) and given a symbol by hand.


### What the tables assign

#### OpenStreetMap

The rules read the usual tags of OpenStreetMap, among them `natural`, `landuse`, `waterway`, `highway`,
`railway`, `building`, `man_made`, `barrier`, `amenity`, `leisure`, `tourism`, `historic` and `power`.
Roads and paths are told apart by `highway` and then by `surface` and `smoothness`; woods by their density;
walls and fences by `ruins`; areas by `area`. Tags which have no symbol in the symbol set are not listed,
and their objects keep the default symbols.

```
506    highway = path
505    highway = path AND (smoothness = good OR smoothness = intermediate)
507    highway = path AND (smoothness = horrible OR smoothness = very_horrible)
```

#### The National Map

The rules cover the vector data of The National Map: the hydrography, the transportation data, the structures
and the contours.

| Layer | Attribute | What gets a symbol |
| --- | --- | --- |
| `NHDFlowline` | `FType`, `FCode` | streams, rivers, canals and ditches as watercourses; intermittent and ephemeral ones as minor water channels |
| `NHDWaterbody` | `FType` | lakes, ponds and reservoirs as water; swamps and marshes as marsh |
| `NHDArea` | `FType` | wide rivers, canals, bays and the sea as water; areas which are flooded at times; washes and foreshores as sand |
| `NHDPoint` | `FType` | springs, wells, waterfalls and rocks |
| `NHDLine` | `FType` | levees and walls |
| `Trans_RoadSegment` | `TNMFRC` | roads by their class, from highways to tracks for four-wheel drive |
| `Trans_TrailSegment` | `TrailType` | trails as paths; trails open to wide vehicles as tracks |
| `Trans_RailFeature` | `FCode` | railways |
| `Trans_AirportRunway` | `FCode` | runways, taxiways and aprons as paved areas |
| `Elev_Contour` | `FCode` | contours, index contours and supplemental contours |

The head of both tables lists, as comment lines beginning with `# not mapped:`, the classes of the data which
get no symbol and why: lines of the network which are no features on the ground, features under ground or
under water, pipelines, dams, zones, ferry routes, roads in tunnels, trails on snow and on water,
and the points of the structures, whose buildings are not in the data.

Points to know about these data:

- A class of the hydrography is a line in one layer and an area or a point in another. The rules therefore
  test the name of the layer in the tag `layer_name`, and the import must run with **Layer name tag** set
  to *Layer name*. The layer names are expected as in the list above, or in small letters.
- The attribute names are accepted in mixed case, in small letters and in capitals. A Shapefile cuts
  attribute names to ten letters; the rule for trails open to wide vehicles, which reads `OHVOver50Inches`,
  does not work on such a file.
- The contours of The National Map are in feet, at intervals of 10 to 80 feet. They give a first look at
  the ground. Contours in metres are made from an elevation model, see [Contours](elevation_contours.md).
- The data are compiled at 1:24,000 or smaller. Use them as a base for field work, not as a finished map.


### Using one's own table

A rule table is a text file and can be changed with any text editor (see [CRT files](crt_files.md)).

1. Copy a shipped table to a folder of your own and change the copy. Save it as UTF-8.
2. In the *Import geodata* dialog, choose it with **Browse...** beside **CRT file**.
   Typing in the field or choosing a file replaces the table which was chosen from the data,
   and the line under the field goes.
3. The dialog remembers the table with the other options of the import, so that the next import of data
   which are not recognised starts with it.

A table of your own for a dataset which FOOM does not know works in the same way: set **Symbols** to
*CRT file* and choose the file. When its rules test the layer, set **Layer name tag** as well.


### The syntax of the rules

FOOM has not changed the syntax of CRT files: a line holds a symbol number and, after white space,
the number of another symbol or a condition in the query language of [Find objects](find_objects.md).
What the shipped tables use of it:

| Written | Meaning |
| --- | --- |
| `key = value` | the object has the tag with exactly this value |
| `key != value` | the tag has another value |
| `key ~= value` | the value of the tag contains the text; `key ~= ""` is true for every object which has the tag |
| `AND`, `OR`, parentheses | combine conditions |
| `"Terra Trail"` | double quotes around a value with a blank |
| `# ...` | a comment line |

Of the rules which fit an object, the last one in the file decides:
a general rule comes first and the rules for its special cases after it.

The tag `layer_name` is not part of the data: the import writes it when **Layer name tag** is set,
either the name of the layer or the value of a chosen attribute.
