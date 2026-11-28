---
title: Selection Queries
keywords: Selection, Select, Duplicate, Property, Date, Saved selection, Find, Replace, Text
parent: Editing and View Additions
last_modified_date: 28 November 2026
nav_order: 0.3
---

Besides **Select all**, **Select nothing** and **Invert selection**, the **Edit** menu has commands which
select objects by what they are: by their place in the map part, by a measure such as length or area,
by the time they were drawn or changed, or by a fault of their geometry. A selection can be saved under
a name and called up again. **Edit > Find and replace text...** finds and changes the text of text objects.

Objects are selected by hand with the edit tools and with the lasso, see [Editing tools](editing_tools.md).
The [Find objects](find_objects.md) dialog (**Edit > Find...**) selects by tags, symbol names and text.


### What the queries have in common

A query looks at the objects of the current map part (see [Map parts](map_parts.md)).
Objects of hidden symbols are not found.
What it finds replaces the selection, and the status bar says how many objects are selected.
A query changes nothing in the map and is no step of **Edit > Undo**.

To keep the result of a query for later, save it under a name (*Saved selections* below).


### One object after another

**Select next object** selects the object which follows the selected one in the order of the map part,
and after the last object the first. With several objects selected it goes on from the last of them;
with none it starts at the first. The map view moves so that the object is seen. Called again and again,
the command leads through all objects of the part.

**Select object by index...** asks for the **Object number:**, counted from 1 in the order of the map part,
and selects that object and shows it. The largest number which the field takes is the number of objects
in the part.


### By property

**Select objects by property...** compares a measure of every object with a value.

| Field | Meaning |
| --- | --- |
| **Property:** | The measure, see below. |
| **Operator:** | `=`, `<`, `>`, `<=`, `>=` or `<>` (not equal). `<` at first. |
| **Value:** | The number to compare with, with up to three decimals. 1 at first. |
| **Only the selected symbols** | Looks only at the objects of the symbols which are selected in the symbol pane. With no symbol selected there, nothing is found. |

| Property | Objects | Measure |
| --- | --- | --- |
| *Length (mm)* | lines and areas | The length of the line or of the whole outline, in millimetres on the map. |
| *Area (mm²)* | objects of a symbol with an area | The area inside the outline less the holes, in square millimetres on the map. |
| *Number of vertices* | all | The number of coordinates of the object. The two handles of a curve count too. |
| *Rotation (°)* | point and text objects | The rotation in degrees. |
| *Text length* | text objects | The number of characters. |

An object which does not have the property is never found, whatever the operator.
For length, area and rotation, `=` and `<>` take values which differ by at most 0.005 as equal.

For example, *Length (mm)* `<` 1 finds the lines which are shorter than a millimetre,
and *Text length* `=` 0 the empty texts.


### By date

FOOM records for every object when it was created and when it was last changed.
**Select objects by date...** selects the objects whose time lies in a span.

| Field | Meaning |
| --- | --- |
| **Created** | Compares the time at which the object was created. |
| **Last modified** | Compares the time of its last change. Chosen at first. |
| **From:**, **To:** | The span, date and time. Both ends belong to it. At first it is the whole of today. |

With the fields as they open, the command selects what was drawn or changed today.


### By faults

Four commands have no dialog and select at once.

**Select duplicate objects** finds objects which lie on another object of the same symbol with the same
geometry: a point on the same place, a line or area with the same vertices in the same or in the opposite
order, a text with the same wording on the same place.
Positions which differ by at most 0.001 mm count as the same.
Of several equal objects the first stays unselected, so that **Edit > Delete** removes the surplus and
keeps one.

**Select self-intersecting objects** finds lines and areas whose outline crosses or touches itself,
also where the outline of a hole meets the outer outline.

**Select objects with invalid geometry** finds

- lines with fewer than two different vertices and areas with fewer than three,
- paths whose vertices all lie on one place,
- paths with a curve which lacks its handles or its end,
- text objects without text.

**Select line text objects with too short a line** finds the texts which follow a line and are longer than
their line. **Map > Topology > Lengthen line text...** mends them, see [Topology](topology.md).

The [map check](map_check.md) reports such faults for all map parts at once and can mend most of them.


### Saved selections

**Save selection...** stores the selected objects under a **Name:**; the program proposes *Selection 1*
and so on. A selection saved under a name which exists replaces the older one. With no object selected
the program says *Select the objects first.*

**Reload selection...** shows the names in the list **Selection:** and selects the objects of the chosen one.
Only objects of the current map part are selected; when some of the saved objects lie in other parts,
the status bar says how many. Objects which have been deleted since are left out. A saved selection
remembers the objects and not their places: an object which was moved since is selected where it lies now.

**Delete saved selection...** removes a name from the list. The objects are not touched.

When the map has no saved selection, the last two commands say so.

The saved selections belong to the map and are written to its file in FOOM's own format
(see [File formats](file_formats.md)). Saving, replacing and deleting one marks the map as changed
but is no step of **Edit > Undo**.

The [legibility check](legibility_check.md) saves what it finds as the selections
*Legibility: short lines*, *Legibility: small areas* and *Legibility: gaps*.


### Find and replace text

**Edit > Find and replace text...** opens a window which stays open beside the map, so that finding,
looking and replacing can alternate. It works on the text objects of the current map part.

| Field | Meaning |
| --- | --- |
| **Find:** | The text to look for, anywhere in the text of an object. It is taken letter by letter; there are no wildcards. |
| **Replace with:** | The text which takes its place. Leave it empty to remove the found text. |
| **Case sensitive** | Capital and small letters must agree. Off at first. |
| **Whole word** | The found text must stand as a word of its own: *hill* is then not found in *hillside*. Off at first. |
| **Scope:** | *All text objects*, or *Text objects of the selected symbols*: those of the text symbols which are selected in the symbol pane. |

| Button | What it does |
| --- | --- |
| **Find next** | Selects the next text object which holds the text, after the selected one, and moves the map view to it. After the last it starts again at the first. |
| **Replace** | Replaces every occurrence in the selected text objects, then finds the next. |
| **Replace all** | Replaces every occurrence in all text objects of the scope. |
| **Delete object** | Deletes the selected text objects which hold the text. |
| **Close** | Closes the window. |

The usual order of work is **Find next**, a look at the map, then **Replace** or **Find next** again.
**Replace**, **Replace all** and **Delete object** are one step of **Edit > Undo** each.
With an empty **Find:** field they do nothing but say *Enter the text to find.*
