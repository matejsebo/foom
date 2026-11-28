---
title: Field Copies
keywords: Field copy, Merge, Conflict, Review, Synchronise, Base snapshot
parent: Field Work
last_modified_date: 28 November 2026
nav_order: 0.4
---

A field copy is a copy of the map which goes into the field, on another device or with another mapper,
while the map itself may be worked on as well. When the copy comes back, its changes are merged into the map.
FOOM keeps the state which both had when the copy was made, so it knows which side changed an object and
asks only about the objects which both sides changed.

The commands are in **File > Field copy**. They need a map which is saved as a `.foom`, `.omap` or `.xmap`
file.


### The order of work

1. **Create field copy...** writes the copy. Beside the map, FOOM writes a *base snapshot*,
   `<map name>.base-<id>.xmap`, and saves the map with its record of the copy.
2. The copy is edited as any map file. The map may be edited meanwhile.
3. **Merge changes...** reads the returned copy and shows what differs. After **Apply** the map is saved
   and the returned copy becomes the new base.
4. The copy can go out again and be merged again; each merge brings only what changed since the last one.
5. **Close field copy...** ends it when the copy is no longer used.

A map can have several open field copies at a time. Keep the base snapshot beside the map: without it,
a merge can no longer tell the sides apart (see *Without the base snapshot* below).


### Creating a field copy

**Create field copy...** first asks what the copy holds.

**Objects in:** *The whole map*, *The visible area*, or *The area of the selected objects*.
With an area, the copy holds the objects which touch it. What lies outside is no matter of the later merge:
neither the objects which were left out nor what is done to them in the map meanwhile.

**Templates:** with **Include the templates as images**, every template is drawn into a PNG image at the
given resolution (50 to 1200 dpi, 200 at first), within the chosen area, and the copy refers to these images
in place of the template files. They are written to the folder `<copy name>.templates` beside the copy,
which has to travel with it. A template which cannot be loaded stays a reference to its file, and a template
which would need more than 400 million pixels is refused. Without the option the copy refers to the same
template files as the map.

**Review copy: only what is drawn in its sketch part comes back** makes a copy for someone who checks the
map. The copy gets a [sketch](sketch.md) part, which is its current part. Whatever is changed in the other
parts of the copy is not merged.

Then FOOM asks for the file of the copy and proposes `<map name>-field.foom` beside the map.


### Merging the changes

**Merge changes...** asks for the returned copy. A file which is not a field copy of this map is refused.
When nothing differs, FOOM says so and brings the base up to date.

When scale or georeferencing were changed in the copy, FOOM asks **Transform the objects of the copy?**
and then places the copy's objects by the georeferencing of both maps; the map keeps its own scale and
georeferencing. A copy with another scale can be merged only when both maps are georeferenced.

The dialog lists every object which differs between the map and the copy.

| Column | Content |
| --- | --- |
| **Object** | The kind of object: *Point*, *Path*, *Text* or *Image* |
| **Symbol** | Its symbol; both when the sides differ |
| **Mine** | What happened to it in the map (*unchanged*, *changed*, *added*, *deleted*, *absent*) and when it was last modified |
| **Theirs** | The same for the copy |
| **Status** | *Incoming*, *Outgoing* or *Conflict* |
| **Action** | What **Apply** will do: *Keep mine*, *Keep theirs* or *Keep both* |

- *Incoming*: only the copy changed, added or deleted the object. The action is *Keep theirs*.
- *Outgoing*: only the map did. The action is *Keep mine*; nothing is done to the map.
- *Conflict*: both sides changed it, in different ways, or one changed it and the other deleted it.
  The row is red until it is decided.

An object counts as changed when its coordinates, symbol, rotation, text, tags or map part differ.
An object which both sides changed in the same way is not listed.

**Show:** limits the list to *All changes*, *Only conflicts* or *Only undecided*.
Selecting a row moves the map to the object and draws the copy's version over the map in magenta.

**Selected rows:** **Keep mine**, **Keep theirs** and **Keep both** decide the selected rows.
*Keep both* leaves the map's object and adds the copy's as a new object.
**Accept all non-conflicting** gives every incoming row *Keep theirs*, and **Reject all incoming** gives
every incoming row *Keep mine*; neither touches a conflict.

**Apply** is grey while a conflict is undecided. **Pause** closes the dialog and keeps the decisions;
merging the same copy again goes on with them.


### Symbols and colours

Below the objects, a second list names the symbols and colours of the copy which are new or differ.

- A new symbol is imported when an incoming object needs it, with the colours it needs; a new colour is
  appended below the colours of the map.
- For a symbol or colour which *Differs*, tick **Use theirs** to give the map's symbol or colour the
  definition of the copy. Without the tick the map keeps its own, and incoming objects use it.

Symbols are matched by their number and colours by their name. Templates, extents, bookmarks, guides,
course data and groups are not merged.


### After the merge

The changes to the objects are one step of **Edit > Undo**. Imported symbols and colours, and definitions
taken from the copy, stay after an undo.

FOOM saves the map at once and then makes the returned copy the new base. When the map cannot be saved,
the base is left as it is: save the map and merge the same copy again, which finds nothing new and brings
the base up to date.

Objects which were added to a sketch part of the copy are merged like other objects; from a review copy
they are all that comes back.


### Without the base snapshot

When the base snapshot is missing, the dialog says so. FOOM can then only compare the map with the copy:
every difference is a conflict, filled in with the side which was modified later, and each has to be looked at.


### Closing a field copy

**Close field copy...** asks which copy when several are open, naming them by the time they were made, and
asks for confirmation. It removes the record of the copy from the map, deletes the base snapshot and saves
the map. The copy's file is not touched, but it can no longer be merged into this map.


### Without the editor

The steps `field-copy-create`, `merge-from-file` and `field-copy-close` of the
[job runner](job_steps.md) do the same from a job file.
