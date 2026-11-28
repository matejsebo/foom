---
title: XML Scripts
keywords: XML script, Script, Job runner, foom-cli, Batch, Point cloud, Contours
parent: Reference
last_modified_date: 28 November 2026
nav_order: 0.72
---

An XML script is a file of commands in XML: open a file, import, export, grid point clouds, make contours.
The [job runner](job_runner.md) reads such a script as a job. Every command becomes one or several
[steps](job_steps.md), which then run as the steps of a job file do. Commands which FOOM does not know are
left out and named in the log.


### Running a script

```
foom-cli --run script.xml
```

The runner takes a file for an XML script when its root element is `OcadScript`; white space, an XML
declaration and comments may stand before it. The text is read as UTF-8, or else as Windows-1252.

With `--strict` a script which has a command that is not supported is refused as a whole: nothing runs,
and the exit code is 2. Without it, the supported commands run and the others are listed.
The exit codes are those of a job.


### The form of a script

The commands are the elements inside the root element, in the order in which they run. The parameters of
a command are elements inside it, with the value as their text; some parameters hold elements of their own.
Paths are relative to the folder of the script.

These are the commands of a small script, which stand inside the root element:

```
<FileOpen>
  <FileName>alder-bank.foom</FileName>
</FileOpen>
<MapChangeScale>
  <Scale>10000</Scale>
</MapChangeScale>
<ExportPng>
  <FileName>out/alder-bank.png</FileName>
  <Resolution>300</Resolution>
</ExportPng>
<FileSaveAs>
  <FileName>out/alder-bank-10000.foom</FileName>
</FileSaveAs>
```


### Commands

| Command | Parameters | Step |
| --- | --- | --- |
| `FileOpen` | `FileName` | `open` |
| `FileSave` | none | `save-as` to the file which was opened last |
| `FileSaveAs` | `FileName`; `Version`: 8 to 12 is the version of an OCD file, 2018 leaves the version to the export | `save-as` |
| `FileClose`, `FileExit` | none | none |
| `MapChangeScale` | `Scale` | `change-scale` |
| `Import` | `FileName`; `CrtFile` | `import` with `crt` |
| `BackgroundMapOpen` | `FileName` | `add-template` |
| `BackgroundMapRemove` | `FileName` | `remove-template` |
| `ExportPdf` | `FileName`; `Scale` | `export` as PDF with `scale` |
| `ExportPng`, `ExportBmp`, `ExportJpg`, `ExportTiff` | `FileName`; `Resolution` in dpi; `Scale` | `export` as that image with `dpi` and `scale` |
| `ExportRaster` | as above | `export` as the image which the extension of `FileName` names |
| `LidarImport` | `FileName`, once for every point cloud; `CellSize` in metres | `point-cloud` with `files` and `cell` |
| `CsCanvas` | the canvases, as a canvas XML file has them | `load-canvases` |

A command of this table with a parameter which the table does not name is not supported, and neither is
`ExportGif`. `FileSave` before any file was opened rejects the script.


### Commands of files and of elevation

A second family of commands has names of two parts, a group and a command. Each of them may have the
parameter `Enabled`; with `false` the command is left out, and a note in the log says so.

| Command | Parameters | Step |
| --- | --- | --- |
| `File.Open` | `File`. `IgnoreMissingBackgroundMaps` and `IgnoreMissingDatasets` are read and change nothing | `open` |
| `File.SaveAs` | `File` | `save-as` with `current` |
| `File.Save` | none | `save-as` to the current file |
| `File.Close` | none | none; afterwards no file is open |
| `File.Exit` | none | none |
| `File.Import.Ocd` | `File`, or `Directory` for every `.ocd` file of a folder | `import`, a step for every file |
| `Dem.DemImport` | see below | `point-cloud` |
| `Dem.MatchTiles`, `Dem.MergeTiles`, `Dem.CropTiles` | `InputFolder`, `OutputFolder`, `TileSize` | none |
| `Dem.MergeRasterMapTiles` | `InputFolder`, `OutputFolder`, `TileSizeMeter` | none |
| `Dem.CreateContourLines` | see below | `open`, `elevation-wizard`, `save-as` |
| `Dem.CreateVegetationBaseMap` | see below | `point-cloud` |

A `File` command with a parameter which the table does not name is not supported. A `Dem` command with
such a parameter runs, and a warning names the parameter.

#### The current file and the folders

The *current file* is the file of the last `File.Open` or `File.SaveAs`; after `File.Close` there is none.
`File.Save` writes the current file, and the commands of elevation write their grids and images beside it.
A script so opens a prepared map, saves it under another name into a folder, runs a command there, saves
and closes. `File.SaveAs`, `File.Save`, `File.Import.Ocd`, `Dem.DemImport` and
`Dem.CreateVegetationBaseMap` reject the script when no file is open.

FOOM grids all point clouds of an import together, so their edges match and nothing is left to match,
merge or crop. The four commands for tiles make no step: they only tell the reader that their
`OutputFolder` holds what their `InputFolder` held, so that a later command which names that folder finds
the grid of the import.

A folder which a command names is looked into when the script is read, before the first step runs.
`File.Import.Ocd` with `Directory` imports the `.ocd` files which are in the folder then and those which
the script itself writes there before, in the order of their names and without the current file.
Its parameters `SymbolOption` and `ColorOption` have no effect and give a warning.

#### Dem.DemImport

Grids the point clouds of a folder beside the current file. The terrain grid is named
`<name of the current file>_DTM.tif`.

| Parameter | Meaning |
| --- | --- |
| `LasImport/Directory` | The folder: every `.las` and `.laz` file in it becomes one of the `files`. Without such a file the command is not supported |
| `CreateOcdDem/Enabled` | `false`: no grids are made |
| `CreateOcdDem/Cellsize100` | The cell size in hundredths of a metre, for `cell`. A cell outside 0.1 to 100 m is not supported |
| `CreateOcdDem/CreateVegetationBaseMap` | `true`: the product `vegetation-map` |
| `CreateOcdDem/LasDtm/Enabled`, `CreateOcdDem/LasDsm/Enabled` | `dtm`, `dsm` |
| `LasDtm/Classification`, `LasDsm/Classification` | `dtm_classes`, `dsm_classes`: the rows which are `true`, of `Unclassified`, `Ground`, `LowVegetation`, `MeanVegetation`, `HighVegetation`, `Building`, `LowPoint`, `Water`, `OverlapPoints` and `Other` |
| `LasDtm/ReturnType`, `LasDsm/ReturnType` | `dtm_returns`, `dsm_returns`: 1 is the last returns, 2 all returns and 0 the first returns. Another number gives a warning and FOOM's own choice |
| `CreateIntensityMap`, `CreateClassificationMap` in either model | `true`: the products `intensity`, `classification` |
| `CreateOcdLas` | Read; FOOM needs no point files of its own |

Only the products which the script asks for are made. A command which asks for no grid and no product
makes no step.

#### Dem.CreateContourLines

Makes contours from a terrain grid in a copy of a prepared map: the step `open` of `TemplateFile`, the step
`elevation-wizard` with the product `contours`, and `save-as` to the file `Contours` with the extension of
`TemplateFile` in `OutputFolder`. The command runs while no file is open; otherwise it is not supported.

The grid is that of the `Dem.DemImport` whose folder `InputFolder` names. For a folder which the script did
not fill, it is the files of the folder which end in `_DTM.tif` or `_DTM.ocdDem`, or else its other
`.ocdDem` files but those ending in `_DSM` and `_Diff`. Without a grid the command is not supported.

| Parameter | Meaning |
| --- | --- |
| `TemplateFile`, `InputFolder`, `OutputFolder` | Required, as above |
| `CreateNotSmoothedContours`, `CreateSmoothedContoursUsingTpi` | `true`: a set of contours each, the second a smoothed set. With neither, the command makes no step |
| `EquidistanceLevel1` to `3`, and `EquidistanceTpiLevel1` to `3` for the smoothed set | The intervals in centimetres; 0 is a level which is not used. Three intervals are `interval`, `main_interval` and `index_interval` in the order of their size. Of two, the smaller is `interval` and `main_interval` and the larger `index_interval`. With one alone, `index_interval` is 10000 m |
| `SymbolNumberLevel1` to `3`, `SymbolNumberTpiLevel1` to `3` | The symbol of a level, as the symbol number times 1000: 101000 is the symbol 101.0. They become `symbols` of the set, each with the interval of its level. With 0, FOOM draws the level with its own contour symbol and gives a warning |
| `UseDifferentSymbolsForDepressions` | `depressions` |
| `SymbolNumberLevel1Depr` to `3Depr`, `SymbolNumberTpiLevel1Depr` to `3Depr` | With the parameter before `true`: `depression_symbols` |
| `ConvertTpiContoursToBezier` | `curves` of the smoothed set |
| `EquidistanceOriginal`, `EquidistanceTpiOriginal` | Read; a warning when it is not the smallest interval of the set |
| `TileSizeCropping`, `Merging`, `DeleteCombinedDemFile` | FOOM writes one map with the lines joined; a warning when the script asks for tiles or for lines which are not joined |
| `MinimumContourValue`, `MaximumContourValue`, `IsMaxContourLength`, `MaxContourLength` | No counterpart; a warning when one is set |

The map of `TemplateFile` must have the symbols which the script names: otherwise the step fails.

#### Dem.CreateVegetationBaseMap

Makes the vegetation base map beside the current file: the step `point-cloud` with the point clouds, and
the classes and returns of the terrain model, of the `Dem.DemImport` whose folder `InputFolder` names,
without a surface model, and with the product `vegetation-map`. For a folder which no `Dem.DemImport` of the
script filled, the command is not supported.

| Parameter | Key of `vegetation_map` |
| --- | --- |
| `CellSize` | `cell` of the step, in metres |
| `NeighborhoodKernelUndergrowth`, `NeighborhoodKernelVegetation` | `undergrowth_kernel`, `vegetation_kernel` |
| `ThresholdUndergrowthLow`, `ThresholdUndergrowthHigh` | `undergrowth_from`, `undergrowth_to` |
| `ThresholdVegetationLow`, `ThresholdVegetationHigh` | `vegetation_from`, `vegetation_to` |
| `ThresholdUndergrowthSlow`, `ThresholdUndergrowthDifficult` | `undergrowth_thresholds` |
| `ThresholdVegetationSlow`, `ThresholdVegetationDifficult`, `ThresholdVegetationVeryDifficult` | `vegetation_thresholds` |
| `ShowAreaWithNoData` | `no_data_red` |
| `UseFilter`, `ThresholdOverlapPointsLow`, `LasClassification` | No counterpart; a warning |
| `OutputFolder` | FOOM writes the image beside the current file; a warning when this is another folder |

A number which the step would not take, such as a kernel above 51, gives a warning, and FOOM keeps its own
value. The keys are described in [Job Steps for Elevation](job_steps_elevation.md).


### What the log says

Before the lines of the steps, the log of a script has one line about the script itself.

| Member | Content |
| --- | --- |
| `script` | The path of the script |
| `commands` | The number of commands in it |
| `steps` | The number of steps which they became |
| `unsupported` | A list of the commands which are not run, each with `command`, `line` (its line in the script) and `reason` |
| `notes` | A list of the commands which were read and need no step, each with `command`, `line` and `note` |

A command is *not supported* when FOOM does not know it, when it has a parameter which FOOM does not know
(the reason is the name of the parameter), or when it lacks what it needs. Only these make `--strict`
refuse the script; notes do not.

What a command asks for and its step does not do is a *warning*. The warnings stand in the log line of the
step of the command, in the list `warnings`, or in `script_warnings` for a step whose `warnings` is a number.
The warnings of a command which makes no step stand in its note.

A script which is not well formed is rejected with the line of the fault, and so is a script whose steps
do not pass the check of a job, for example an export before any file was opened.
