---
title: Job Runner
keywords: Job runner, foom-cli, Command line, Batch, JSON, Job file, Automation
parent: Reference
last_modified_date: 28 November 2026
nav_order: 0.7
---

The job runner `foom-cli` is a console program which is installed beside FOOM. It carries out the steps of
a *job file* without the editor window: it opens a map, changes it, checks it, and writes map files,
images, PDF files and reports. A job does the same every time it runs, which suits work that is repeated:
the exports after every change of a map, a check before a map goes to print, a new map made from data.

The steps and their keys are listed in [Job Steps](job_steps.md),
[Job Steps for Elevation](job_steps_elevation.md) and
[Job Steps for Courses and Layout](job_steps_courses.md).
The runner also reads [XML scripts](xml_scripts.md).


### Starting a job

```
foom-cli --run job.json
```

| Option | Meaning |
| --- | --- |
| `--run <file>` | The job file, or an XML script. Without it the runner prints its help and ends with exit code 2 |
| `--strict` | For an XML script: refuse the script when one of its commands is not supported |
| `--platform <name>` | The platform plugin of Qt which draws the output. The default is `windows` on Windows and `offscreen` elsewhere |
| `--help`, `-h` | Prints the options and ends |
| `--version`, `-v` | Prints the version and ends |

The runner opens no window on either platform. It needs the fonts of the system, because texts of the map
are drawn with them. With `--platform offscreen` on Windows the runner tells the platform where the fonts
of Windows are. Without the option, the environment variable `QT_QPA_PLATFORM` chooses the platform.

The runner shares the settings of FOOM, such as the language in which the messages of imports and exports
are written.


### The job file

A job file is a JSON file: an object with the member `steps`, a list of steps. A bare list of steps is
read as well. Every step is an object. Its member `step` names the step, and its other members are the
keys of that step.

```
{
  "steps": [
    { "step": "open", "path": "alder-bank.foom" },
    { "step": "check", "rules": ["map", "legibility"], "out": "out/issues.csv" },
    { "step": "export", "path": "out/alder-bank.pdf", "extent": "A4 sheet" },
    { "step": "export", "path": "out/alder-bank.png", "dpi": 300, "world_file": true },
    { "step": "change-scale", "scale": 10000 },
    { "step": "save-as", "path": "out/alder-bank-10000.foom" }
  ]
}
```

- Paths are relative to the folder of the job file. An absolute path is taken as it is.
  A folder into which a step writes a file has to exist, unless the description of the step says that
  the step makes it.
- One map is open at a time. `open` and `new-map` make a map the open map; the steps after them work on
  it in their order, each on what the step before left.
- Nothing is saved by itself. The file which was opened is written only by a step which says so:
  `save-as` to its path, and the three steps of field copies, which save the map in place.
- The whole job is checked before the first step runs. An unknown step, an unknown key, a key which is
  missing or of the wrong type, and a step which needs a map before any `open` reject the job, and nothing
  is written. A misspelt key so never passes unnoticed.


### The log

For every step which ran, the runner writes one line of JSON to the standard output.

| Member | Content |
| --- | --- |
| `step` | The name of the step |
| `index` | Its place in the job, counted from 1 |
| `ok` | `true`, or `false` when the step failed |
| `ms` | The time it took, in milliseconds |
| `message` | For a failed step: why it failed |
| `warnings` | For most steps: a list of what an import or export had to say |

Each step adds members of its own, such as `path` for a file which was written or `objects` for a number
of objects; the pages of the steps name them under *Reports*.

```
{"index":1,"ms":212,"objects":1840,"ok":true,"path":"C:/maps/alder-bank.foom","scale":15000,"step":"open"}
{"index":2,"ms":95,"message":"cannot write \"C:/maps/out/issues.csv\"","ok":false,"step":"check"}
```

The runner stops at the first step which fails; the steps after it do not run, and what the steps before
it wrote stays. A job which is rejected writes no log: the reason goes to the standard error, with the
name of the job file and the step.

For an XML script the log starts with one more line, which says how the script was read.


### Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Every step ran |
| 1 | A step failed; the log says which, and why |
| 2 | The job file could not be read or was rejected by the check; nothing ran |

The step `check` can be told to fail when the map has issues (`fail_on`), so that a script which runs the
job stops before a faulty map is exported.


### The steps

| Step | What it does |
| --- | --- |
| `open` | Opens a map file |
| `new-map` | Makes a map of an area from OpenStreetMap data and saves it |
| `save-as` | Writes the map to a map file |
| `backup` | Writes a backup of the map |
| `change-scale` | Changes the scale of the map |
| `set-georeferencing` | Sets the coordinate reference system, the reference point or the declination |
| `replace-symbols` | Replaces the symbol set |
| `apply-crt` | Assigns symbols by a CRT file |
| `import` | Imports a map file or geodata |
| `import-pdf` | Imports the vector content of a PDF page |
| `import-gnss` | Loads an NMEA file as objects |
| `add-template`, `remove-template`, `georeference-template` | Open, remove and place templates |
| `check` | Checks the map, its legibility and its courses |
| `export` | Writes an image, a PDF file or a file of another export format |
| `field-copy-create`, `merge-from-file`, `field-copy-close` | Make, merge and close field copies |
| `elevation-wizard`, `point-cloud`, `hill-shade` | Elevation grids, point clouds and what is made from them |
| `generate`, `regenerate` | Scale bars, legends, grids and the other generated layout objects |
| `import-courses`, `export-courses`, `export-course-maps`, `course-statistics`, `load-canvases` | Course data and the maps of the courses |
| `analyse-routes`, `export-routes-map` | The route analysis |
