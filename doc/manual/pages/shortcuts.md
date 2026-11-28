---
title: Shortcuts and Settings Additions
keywords: Settings, Shortcuts, Keyboard, Backup, Export settings, Rectangle selection, Curves
parent: Editing and View Additions
last_modified_date: 28 November 2026
nav_order: 0.5
---

The settings dialog opens with **File > Settings...**. FOOM adds two pages to it, **Shortcuts** and
**Backup**, and some choices to the **Editor** page. The older choices are described in
[Settings](settings.md).


### The Shortcuts page

The page lists every command of the map window with its **Id**, its name (**Command**) and its
**Shortcut**, and lets each be given another key. Many of the commands which FOOM adds have no shortcut
at first; this is the place to give them one.
The page needs an open map. Opened from the home screen, it says *Open a map to edit the shortcuts.*

To change a shortcut:

1. Select the command in the list.
2. Click into **New shortcut:** and press the key or the combination of keys.
3. The shortcut is set when the keys are entered; **Assign** sets it too.

When another command has the shortcut already, nothing is changed and the page says which command uses it.
**Reassign** then takes the shortcut away from that command and gives it to the selected one.

| Button | Effect |
| --- | --- |
| **Clear** | The selected command has no shortcut any more |
| **Reset to default** | The selected command gets back the shortcut with which the program comes |
| **Reset all** | All commands get back their shortcuts |
| **Export...** | Writes the shortcuts of all commands to a JSON file |
| **Import...** | Reads such a file and sets the shortcuts it names |

Changes on this page take effect at once and are kept by the program; they do not wait for **OK**,
and **Cancel** does not take them back. Shortcuts belong to the program on this computer, not to a map.

The exported file names every command by its id, with the shortcut as text; an empty text means no shortcut:

```
{
    "shortcuts": {
        "drawpath": "P",
        "move-parallel": "Ctrl+Shift+P",
        "reshape": ""
    }
}
```

An import sets the commands which the file names and leaves the others as they are.
It does not check whether a shortcut is then used twice; look through the list afterwards.


### The Backup page

#### Backup on open

**Copy a file to the folder "backup" beside it when it is opened** is off at first. While it is checked,
every map file which is opened is copied, as it is on the disk, into a folder `backup` beside it.
The copy has the date and time in its name: a file `alder_bank.foom` opened on 28 November 2026
at 19:30:00 gives `backup/alder_bank_20261128-193000.foom`.

- **Backups kept per file:** how many copies of one file stay (1 to 1000, at first 10).
  When there are more, the oldest are removed.
- **Compress the backups (gzip)** writes the copies compressed, with `.gz` after the name.
  Such a copy must be unpacked before it can be opened.

When a copy cannot be written, the file is opened all the same and the status bar says why no backup
was made.

**File > Backup now** writes a backup at any time. It writes the map as it is in the window, with the
changes which are not yet saved, into the same folder under the same kind of name, and follows the two
choices above. It works whether or not the backup on open is checked. A map which was never saved has no
folder yet: save it first.

To go back to a backup, copy the file out of the `backup` folder and open the copy.

#### Settings transfer

**Export settings...** writes all settings as one `.ini` file, for another computer or for safekeeping.
The file holds everything the program remembers between runs, the shortcuts among them, not only the
choices of this dialog. What the pages of the dialog show at that moment is applied first and exported.

**Import settings...** reads such a file after a question. Every setting in the file replaces the
current one; settings which the file does not have stay. Only files which were written by
**Export settings...** are taken. Some settings take effect when the program is started again.


### Additions to the Editor page

**Rectangle selection:** says which objects a selection box takes, drawn with the **Edit objects** or the
**Edit lines** tool, and which an outline of **Tools > Lasso selection** takes
(see [Drawing and editing additions](editing_tools.md)):

- *Objects partly inside* (the choice at first): every object which the box touches.
- *Only objects entirely inside*: only objects which lie in the box with all of their line, their outline,
  or their text box. The width of the symbol does not count, nor do the handles of curves.

A click on an object selects it with either choice.

**Bézier curves:** says how a drag at a vertex shapes the curve while drawing with the
[Draw paths](toolbars.md) tool:

- *Legacy mode* (the choice at first): the drag gives the direction of the curve at the vertex.
  How far the curve bulges follows from the distance to the neighbouring vertex.
- *Illustrator mode*: the drag gives the handle of the curve itself. The handle ends where the drag ends,
  and the handle on the other side of the vertex is as long and points the opposite way, so a long drag
  makes a wide curve and a short one a tight curve.
  A vertex which is set by a click without a drag is treated as in *Legacy mode*.

Under **Legibility:**, the choices **Drawing tools: show length or area against the symbol minimum**,
**Drawing tools: show the clearance halo around the preview** and **Halo distance:** belong to the
checks while drawing, which [Legibility check](legibility_check.md) describes.
