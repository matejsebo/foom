---
title: Job Steps for Elevation
keywords: Job runner, foom-cli, Step, Elevation, Point cloud, Contours, Hill shading
parent: Reference
last_modified_date: 28 November 2026
nav_order: 0.712
---

These steps of a job file of the [job runner](job_runner.md) work with elevation grids and point clouds.
The other steps, and how the tables are read, are in [Job Steps](job_steps.md).

All three steps need an open map. The grids and images which they make are written beside the file of
the map, named after it, as the commands of the editor do
(see [the import of elevation data](elevation_import.md)).


### elevation-wizard

Does what the [elevation wizard](elevation_wizard.md) does when it is finished: it takes grids or point
clouds as the elevation of the map and makes the chosen products from them.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `source` | `grid`, `point-cloud` | required | What the files are |
| `files` | a list of paths | required | The grids, which are merged when there are several, or the point clouds |
| `products` | a list of texts | see below | What is made |
| `attach` | true, false | true | Whether the images are attached to the map as templates |
| `units` | object | | For grids: how the heights are read, see below |
| `cell` | number, 0.1 to 100 | 1 | For point clouds: the cell size of the grids in metres |
| `dtm`, `dsm` | true, false | true | For point clouds: whether the terrain model and the surface model are made |
| `dtm_classes`, `dsm_classes` | a list | terrain: ground and water; surface: all but noise | For point clouds: the classes of the points which go into the model, as numbers from 0 to 255 or as the names `unclassified`, `ground`, `low-vegetation`, `medium-vegetation`, `high-vegetation`, `building`, `low-point`, `water`, `overlap`, `other` |
| `dtm_returns`, `dsm_returns` | `first`, `last`, `all` | terrain: `last`; surface: `first` | For point clouds: the returns which go into the model |
| `fill_cells` | whole number, 0 to 1000 | 50 | For point clouds: how far voids inside the data are filled, in cells |
| `edge_cells` | whole number, 0 to 1000 | 10 | For point clouds: how far the grid is filled past the edge of the data, in cells |
| `memory_limit_mb` | number, 1 or more | FOOM's own limit | For point clouds: the memory which the gridding may use, in megabytes |
| `contour_sets` | a list of objects | one set with the defaults | The sets of contours, see below |
| `hill_shading`, `slope_gradient`, `hypsometric_map`, `feature_extraction`, `vegetation_height`, `vegetation_map`, `feature_map` | object | | The settings of a product, see below |

#### products

| Name | Product | Made unless `products` says otherwise |
| --- | --- | --- |
| `contours` | Contour lines, by `contour_sets` | yes |
| `hill-shading` | The hill shading image | yes |
| `slope` | The slope gradient image, and with `cliffs` the cliffs | yes |
| `hypsometric` | The hypsometric map | no |
| `features` | Knolls, depressions and trees as point objects | no |
| `vegetation-height` | Point clouds only: the image of the vegetation height | for point clouds |
| `vegetation-map` | Point clouds only: the vegetation base map | for point clouds |
| `intensity` | Point clouds only: the intensity image | for point clouds |
| `feature-map` | Point clouds only: the feature map | no |
| `classification` | Point clouds only: the image of the point classes | no |

A list in `products` replaces the defaults as a whole.

#### units

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `feet` | true, false | false | The heights of the grid are feet and are converted to metres |
| `millimetres` | true, false | false | The heights are millimetres and are converted to metres |
| `shift` | true, false | false | A grid with heights below zero is raised so that its lowest height is 0 |

#### contour_sets

Each object of the list is one set of contours (see [contours from a grid](elevation_contours.md)).

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `interval` | number, 0.01 to 1000 | 1; 2.5 for a smoothed set | The smallest interval in metres |
| `main_interval` | number, 0.01 to 10000 | 5 | Levels which are multiples of it are main contours |
| `index_interval` | number, 0.01 to 10000 | 25 | Levels which are multiples of it are index contours |
| `smoothed` | true, false | false | The smoothed set: the grid is filtered and the lines are smoothed |
| `curves` | true, false | false; true for a smoothed set | The smoothed lines are converted to curves |
| `depressions` | true, false | false | Depressions get symbols of their own |
| `symbols` | object | FOOM's contour symbols | The line symbols of the set: `smallest`, `main` and `index`, each a symbol number |
| `depression_symbols` | object | FOOM's contour symbols | The same for depressions |

A symbol number which no line symbol of the map has fails the step before a file is read.

#### hill_shading

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `method` | `oblique`, `slope`, `combined` | `oblique` | Light from one side, shading by steepness, or both multiplied |
| `multi_directional` | true, false | true | Four lights in place of one |
| `azimuth` | number, 0 to 360 | 315 | The direction of the light in degrees, clockwise from north |
| `elevation` | number, 1 to 90 | 45 | The height of the light above the horizon in degrees |
| `exaggeration` | number, 1 to 10 | 4 | The factor by which the relief is exaggerated |
| `cell` | number, 0 to 1000 | 0 | The cell size of the image in metres; 0 takes that of the grid |

#### slope_gradient

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `binary` | true, false | false | True: white below the threshold and black above. False: grey, growing darker up to the threshold |
| `threshold` | number, 1 to 89 | 45 | The threshold of the slope in degrees |
| `darkest` | number, 0 to 1 | 0.2 | The grey at and above the threshold, from 0 (black) to 1 (white) |
| `cell` | number, 0 to 1000 | 0 | The cell size of the image in metres; 0 takes that of the grid |
| `cliffs` | true, false | false | Cliffs are drawn as objects where the slope is above the threshold |
| `min_area` | whole number, 1 to 1000 | 3 | The smallest cliff drawn as an area, in pixels |
| `min_length` | whole number, 1 to 1000 | 3 | The shortest cliff drawn as a line, in pixels |
| `line_width` | number, 0 to 100 | 3 | Narrower cliffs, in pixels, are drawn as lines; 0 draws areas only |

#### hypsometric_map

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `ramp` | text | `brown-yellow-green` | The colours from high to low: `greyscale`, `red-green-blue`, `red-yellow-green`, `red-yellow-blue`, `brown-yellow-green`, `brown-yellow`, `red-yellow`, `greyscale-interval` or `viridis` |
| `interval` | number, 1 to 10000 | 100 | For `greyscale-interval`: the height in metres which one grey covers |
| `white_at_zero` | true, false | false | Cells of the height 0 are white |

#### feature_extraction

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `knolls` | true, false | true | Knolls are made |
| `min_height` | number, 0.1 to 100 | 1 | The least height of a knoll in metres |
| `depressions` | true, false | true | Depressions are made |
| `min_depth` | number, 0.1 to 100 | 1 | The least depth of a depression in metres |
| `max_area` | number, 10 to 1000000 | 2000 | The largest area, in square metres, within which a knoll or depression must reach its height or depth |
| `trees` | true, false | false | Trees are made from the vegetation height |
| `tree_min_height` | number, 1 to 100 | 4 | The least height of a tree in metres |

These settings count only with the product `features`
(see [features from elevation data](elevation_features.md)).

#### vegetation_height, vegetation_map and feature_map

For point clouds (see [vegetation from point clouds](elevation_vegetation.md)).

| Object | Key | Type | Default | Meaning |
| --- | --- | --- | --- | --- |
| `vegetation_height` | `greyscale` | true, false | false | Grey in place of the colour classes |
| | `mapping` | `linear`, `quadratic-negative`, `quadratic-positive` | `linear` | How the height becomes a grey |
| | `max_height` | number, 0.1 to 1000 | 30 | The height in metres which is black |
| `vegetation_map` | `undergrowth_from`, `undergrowth_to` | number, 0 to 100 | 0.3, 1.3 | The height band of the undergrowth, in metres above the ground |
| | `undergrowth_kernel` | whole number, 1 to 51 | 7 | The side of the neighbourhood for the undergrowth, in cells |
| | `undergrowth_thresholds` | a list of 2 numbers, -1 to 1 | [-0.8, -0.6] | The thresholds of the two classes of undergrowth |
| | `vegetation_from`, `vegetation_to` | number, 0 to 100 | 0.3, 3 | The height band of the vegetation, in metres above the ground |
| | `vegetation_kernel` | whole number, 1 to 51 | 5 | The side of the neighbourhood for the vegetation, in cells |
| | `vegetation_thresholds` | a list of 3 numbers, -1 to 1 | [-0.6, -0.3, -0.1] | The thresholds of the three classes of vegetation |
| | `no_data_red` | true, false | true | Cells without data are red; false leaves them white |
| `feature_map` | `from`, `to` | number, 0 to 100 | 0, 2 | The height band of the feature map, in metres above the ground |
| | `legacy` | true, false | false | The legacy mode of the feature map |

Reports `contours` and `features` (the numbers of objects added), `grids` (the grid files which became
the grids of the map) and `files` (the images written).


### point-cloud

Grids point clouds and makes the images of the cloud, as **Elevation > Import point cloud...** does.
The grids become the terrain and surface grids of the map. The tiles of `files` are gridded together,
so their edges match.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `files` | a list of paths | required | The `.las` or `.laz` files |
| `box` | [E min, N min, E max, N max] | all points | Only the points inside this box, in the projected coordinates of the map |
| `products` | a list of texts | `vegetation-height`, `vegetation-map`, `intensity` | From `vegetation-height`, `vegetation-map`, `feature-map`, `intensity` and `classification`; an empty list makes the grids alone |
| `cell`, `dtm`, `dsm`, `dtm_classes`, `dsm_classes`, `dtm_returns`, `dsm_returns`, `fill_cells`, `edge_cells`, `attach` | | | As for `elevation-wizard` |
| `vegetation_height`, `vegetation_map`, `feature_map` | object | | As for `elevation-wizard` |

Reports `grids` and `files`. The step fails when the box holds no point of the clouds, and in a FOOM
which was built without LASzip.


### hill-shade

Shades the terrain grid of the map and writes the image as a GeoTIFF file
(see [relief images](elevation_relief.md)). It fails when the map has no terrain grid.

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `out` | path | `<map name>_hillshade.tif` beside the map | The file to write |
| `method` | `oblique`, `slope`, `combined` | `oblique` | As for `hill_shading` above |
| `multi_directional` | true, false | true | Four lights in place of one |
| `azimuth` | number | 315 | The direction of the light in degrees, clockwise from north |
| `elevation` | number above 0, up to 90 | 45 | The height of the light above the horizon in degrees |
| `exaggeration` | number above 0 | 4 | The factor by which the relief is exaggerated |
| `cell_size` | number above 0 | that of the grid | The cell size of the image in metres |
| `resampling` | `bicubic`, `bilinear` | `bicubic` | How the grid is brought to another cell size |
| `gradient` | `corners`, `horn` | `corners` | Where the slope is taken: at the corners between four cells, or at the cell centres from the eight neighbours |
| `attach` | true, false | false | True: the image is attached to the map as a template |

Reports `path`, `width` and `height` (in pixels).
