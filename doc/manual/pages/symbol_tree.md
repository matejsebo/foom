---
title: Symbol Groups and Favourites
keywords: Symbols, Symbol groups, Symbol tree, Favourites, Select symbols, Objects without symbol
parent: Colors and Symbols
last_modified_date: 28 November 2026
nav_order: 0.4
---

FOOM adds several ways of finding symbols to the [symbol pane](symbol_dock_widget.md):
groups of symbols which are shown as a tree, favourites, and the selection of symbols by a property.
**Symbols > Symbol groups** shows the tree; the other commands are in the context menu of the symbol pane.
**Symbols > Show objects without symbol** marks the objects which have lost their symbol.

Groups and favourites hold the numbers of their symbols, so symbols which share a number are in a group
together. They are saved with the map in FOOM's own map files.
Making and changing groups and favourites are not steps of **Edit > Undo**.


### Symbol groups

**Symbols > Symbol groups** shows or hides the window **Symbol groups**, which is docked at the right of
the main window at first. It holds a tree with **All symbols** at its root and the map's groups below it.

Choosing a group in the tree makes the symbol pane show only the symbols of that group and of the groups
below it. Choosing **All symbols** shows every symbol again.

| Button | What it does |
| --- | --- |
| **New group...** | Asks for a name and adds a group below **All symbols**. |
| **New subgroup...** | Asks for a name and adds a group below the chosen group. |
| **Rename...** | Gives the chosen group another name. |
| **Delete** | Deletes the chosen group and the groups below it. The symbols stay in the map. |
| **Add selected symbols** | Puts the symbols which are selected in the symbol pane into the chosen group. |
| **Remove selected symbols** | Takes the selected symbols out of the chosen group. |

A new group is chosen at once, and it is empty, so the symbol pane shows nothing. The order of work is
therefore:

1. With **All symbols** chosen, select the symbols in the symbol pane.
2. Press **New group...** or **New subgroup...** and type the name.
3. Press **Add selected symbols**.

A symbol can be in several groups. Symbols of a subgroup are shown with the group above it, without being
members of that group. Whether a group is shown open or closed in the tree is remembered in the map.

When symbols are renumbered with **Symbols > Renumber symbols...**
(see [Comparing and updating symbols](symbol_compare.md)), the groups, the favourites and the
[status sets](status_sets.md) follow the new numbers.


### Favourites

The context menu of the symbol pane has three commands for favourites:

- **Add to favourites** makes the selected symbols favourites.
- **Remove from favourites** takes the selected symbols out of the favourites.
- **Show favourites only** makes the pane show the favourite symbols alone, in their usual order and
  without gaps. Choosing it again shows all symbols.

When a group is chosen in the **Symbol groups** window as well, the pane shows the favourites of that
group. The favourites are saved with the map; whether only they are shown is not.

While the pane shows favourites only, or the symbols of a group, the symbols cannot be put into another
order by dragging (**Sort symbols > Enable drag and drop**).


### Selecting symbols by a property

**Select symbols > Select by property...** in the context menu of the symbol pane opens the dialog
**Select symbols**. **Select by:** names the property, **Value:** what it must be:

| Select by | Value | Symbols found |
| --- | --- | --- |
| *Colour* | A colour of the map | The symbols which draw in the colour, with any of their parts. |
| *Font* | A font used by the map's text symbols | The text symbols of that font. |
| *Type* | *Point*, *Line*, *Area*, *Text* or *Combined* | The symbols of the type. |
| *Status* | *Normal*, *Protected* or *Hidden* | *Normal* finds the symbols which are neither hidden nor protected. |
| *Number pattern* | A pattern such as `1*` | The symbols whose whole number fits the pattern. |

In a number pattern `*` stands for any characters and `?` for one. The number is taken as it is written,
so `5??` finds 501 and 526 but not 501.1, and `5*` finds all three.

**OK** selects the symbols found in the symbol pane, in place of the selection before.
The commands of the **Symbols** menu which have the option **Only the selected symbols** then work on them.


### Symbols of single objects

The symbol pane shows the symbols of the symbol set. A symbol which belongs to one object alone, as made
by **Edit > Convert to graphic**, is not shown in the pane, cannot be the active symbol and is not
offered in the lists of symbols in the symbol editor.


### Objects without symbol

An object is without symbol when the file it came from names a symbol for it which the file does not have,
or when an import cannot give it one. Such objects carry a placeholder in place of a symbol.

**Symbols > Show objects without symbol** marks them on the map in a translucent magenta: a circle around
a point object, the line of a path, and a box around a text. The status bar says how many there are, or
that there are none. The marks are on screen only; print and export do not show them.
Choose the command again to switch the marks off.
