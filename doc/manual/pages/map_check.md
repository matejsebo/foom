---
title: Map Check and the Issues Window
keywords: Check, Issues, Duplicates, Repair, Unused symbols, Missing templates
parent: Checking the Map
last_modified_date: 28 November 2026
nav_order: 0.1
---

**Map > Check map** looks through the map for objects, symbols, colours and templates which are faulty or
of no use: empty texts, lines of one vertex, objects without a symbol, equal objects lying on one another,
repeated vertices, open areas, unused symbols and colours, and templates whose file is missing.
The command has no dialog. It runs at once and lists what it finds in the issues window.

The issues window (**View > Issues window**) is a list of findings with buttons to mend them.
The [legibility check](legibility_check.md) and the consistency check of the
[course setting](course_reports.md) list their findings in the same window.


### What is checked

The check goes through the objects of every map part except the layout part and the part which holds
the markers of the legibility check. It then goes through the symbols, the colours and the templates
of the map. Every finding has a rule, which names the kind of fault, and a severity.

| Rule | Severity | Finding |
| --- | --- | --- |
| `symbol-undefined` | error | *The object has no defined symbol.* The object has lost its symbol, for example in an import. |
| `symbol-wrong-type` | error | *The symbol ... does not fit the object's type.* For example a line object with a point symbol. |
| `path-degenerate` | error | *The line has fewer than two vertices.* or *The area has fewer than three vertices.* Curve handles do not count, and the closing point of a closed outline does not count as a vertex of its own. |
| `text-empty` | warning | *The text object is empty.* The text is empty or holds only spaces. |
| `text-path-overflow` | warning | *The text is longer than its path.* A text which follows a line does not fit on its line. |
| `vertex-duplicate` | warning | *The path repeats a vertex.* Two vertices which follow one another lie on the same place. |
| `area-open` | warning | *The area outline is not closed.* The object has an area symbol and its outline is open. |
| `object-duplicate` | warning | *... equal objects of symbol ...* Objects of one symbol with the same geometry lie on one another. One finding names the whole group. |
| `symbol-unused` | info | *The symbol ... is not used.* No object has the symbol. |
| `color-unused` | info | *The color ... is not used by any symbol.* |
| `template-missing` | error | *The template file ... cannot be loaded.* |

An object without a symbol, or with a symbol of the wrong type, is reported under that rule only;
its geometry is not examined further.


### The issues window

The window opens when a check has run, at the bottom of the main window unless it was moved.
Its table has the columns
**Rule**, **Severity**, **Message**, **Measured** and **Limit**. The last two hold the numbers of a
finding which has them: for a group of equal objects **Measured** is their number, and the legibility
check gives a length, an area or a gap with its minimum.

The list above the table shows *All rules* or the findings of one rule.

To go to an issue, double-click its row, or select the row and press the Enter key.
The objects of the issue are selected and the map view moves to show them.
When the objects are gone, the view moves to the place of the issue.
An unused symbol or colour and a missing template have no place on the map.

**Check again** repeats the check which ran last, with the same options: the map check, the legibility
check or the consistency check of the courses. After a fix the check is repeated by the program.

The list is the result of the last check. It is not stored in the map file, and it does not follow
the editing of the map: a finding stays in the list until the check runs again.
There is no command which marks a finding as accepted; a finding which is no fault is reported again
by the next check.


### Fixing

**Fix** mends the issue of the selected row:

| Rule | What **Fix** does |
| --- | --- |
| `symbol-undefined`, `symbol-wrong-type` | Deletes the object. Use **Assign symbol** to keep it. |
| `path-degenerate`, `text-empty` | Deletes the object. |
| `vertex-duplicate` | Removes the repeated vertices. A dash point or another mark of the removed vertex is kept on the vertex which stays. |
| `area-open` | Closes the outline. |
| `object-duplicate` | Deletes all objects of the group but the first. |
| `symbol-unused` | Deletes the symbol. |
| `color-unused` | Deletes the colour. |
| `template-missing` | Asks for the file and loads the template from it. A file which cannot be loaded leaves the template as it was, and so does **Cancel**. |
| `text-path-overflow` | Nothing. Lengthen the line of the text with **Map > Topology > Lengthen line text...**, see [Topology](topology.md). |

The findings of the legibility check and of the course check have no fix here. For an issue without a fix,
and when the objects of the issue are gone, the program says
*This issue has no automatic fix, or nothing was left to fix.*

**Assign symbol** is for the rules `symbol-undefined` and `symbol-wrong-type`. Select a symbol which fits
the objects in the symbol pane, a line or area symbol for a path, a point symbol for a point, a text symbol
for a text; select the row and press the button. The objects get the symbol and keep their geometry.

**Fix all shown** applies the fix to every row which the table shows, one after the other.
Choose a rule in the list above the table first, so that only the findings of that rule are mended.
With *All rules* the button also deletes every object without a fitting symbol and every unused symbol
and colour. Missing templates are left out, as each of them needs a file.

A fix which changes objects is one step of **Edit > Undo**, and **Fix all shown** makes one step for every
issue. Deleting an unused symbol or colour cannot be undone.


### Exporting the list

**Export CSV...** writes all findings, whatever the list above the table shows, as a text file of
comma-separated values with the header

```
rule,severity,objects,x,y,measured,limit,message
```

`objects` holds the identifiers of the objects, separated by spaces. `x` and `y` are the place of the
finding in millimetres on the map.

The same check runs without the program's window as the step `check` of the [job runner](job_runner.md).
