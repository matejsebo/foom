---
title: Status Sets
keywords: Symbols, Status sets, Hidden symbols, Protected symbols
parent: Colors and Symbols
last_modified_date: 28 November 2026
nav_order: 0.5
---

A status set is a named record of which symbols are hidden and which are protected.
Applying it brings the whole symbol set back into that state with one command, for example to change
between a view for drawing contours, with the vegetation hidden, and the view of the whole map.
The commands are in **Symbols > Status sets**.

Hiding and protecting single symbols is done in the context menu of the
[symbol pane](symbol_dock_widget.md) (**Hide objects with this symbol**,
**Protect objects with this symbol**); a status set stores the result.


### What a status set holds

A status set holds its name, the numbers of the hidden symbols and the numbers of the protected symbols.
Every symbol which is in neither list is normal: shown and not protected. A symbol can be in both lists.

The symbols are recorded by their numbers, such as 101 or 101.1:

- Symbols which share a number share their status.
- A symbol which is added to the map later is in no list of the sets made before, so applying one of them
  makes it normal.
- **Symbols > Renumber symbols...** changes the numbers in the status sets with those of the symbols
  (see [Comparing and updating symbols](symbol_compare.md)).

The status sets are saved with the map in FOOM's own map files.


### Save status set...

**Symbols > Status sets > Save status set...** asks for a **Name:** and proposes *Status set 1*,
*Status set 2* and so on. The set records the status which the symbols have at that moment.
A set which is saved under the name of an existing one takes its place.


### Apply status set...

**Symbols > Status sets > Apply status set...** offers the map's sets in the list **Status set:**.
After **OK** every symbol takes the status of the set: the symbols of its hidden list are hidden,
those of its protected list are protected, and all others are shown and no longer protected.

Objects whose symbol becomes hidden or protected leave the selection.
The status bar says how many symbols changed.


### Delete status set...

**Symbols > Status sets > Delete status set...** offers the same list and removes the chosen set.
The status of the symbols does not change.


### Limits

- Saving, applying and deleting a status set are not steps of **Edit > Undo**. To go back after applying
  a set, save the state before as a set of its own and apply that.
- When the map has no status set, **Apply status set...** and **Delete status set...** say so.
- A status set holds nothing but the two lists; favourites and [symbol groups](symbol_tree.md) are
  separate.
