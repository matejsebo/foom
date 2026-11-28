---
title: Template Additions
keywords: Templates, Favourite, Block out, Dim, Colour infrared, Embed, Spot colour plate, Relink
parent: Templates and Data
last_modified_date: 28 November 2026
nav_order: 0.59
---

This page describes what FOOM adds to templates; [Introduction to Templates](templates.md) describes
templates themselves and the template setup window.

Most of the additions are in the menu of the **Edit** button of the template setup window and act on the
template which is chosen in the list: **Favourite**, **Embed in map file**, **Spot colour plate...**,
**Block out**, **Dim...** and **Colour infrared**. The button is enabled for a template which is visible.
The others are **View > Favourite templates only** and **Templates > Relink by folder...**.
[Map services](map_services.md) and the [online map](online_map.md) have pages of their own.

These settings are saved with the map. As other changes of templates, they are not steps of
**Edit > Undo**; switch them back in the same menu.


### Favourite templates

**Favourite** marks the chosen template as a favourite.

**View > Favourite templates only** shows only the favourites on screen. The other templates are left out
as long as it is on; their own visibility in the template setup window is not changed and counts again when
the switch is off. Printing and export do not look at the switch: they take the visibility which each
template has by itself. The switch is saved with the view of the map, and a key can be given to it
(see [Shortcuts](shortcuts.md)).

A use is a map with many templates, a hill shading, a slope map, aerial photographs, old maps,
of which two are needed most of the time: one command takes the rest away and brings it back.


### Block out

**Block out** draws the chosen template over the objects of the map, wherever it stands in the list of
the templates, on screen, in print and in the export of images and PDF files.

An image template is drawn without its white: what is white in the image lets the map through,
what is dark covers it, and a pale tone covers it in part. A scan of a field sketch or of a line drawing
can so stay below the map in the list and still be read over the map's areas.
A template which is not an image, such as a map file, is drawn as it is, above the map.


### Dim

**Dim...** asks *Dim the template by (percent)* and takes a value from 0 to 100.
The colours of the template are moved towards white by that share: at 0 it is unchanged, at 100 it is white.
The template stays as opaque as it was, so dimming is not the same as the opacity of the template window:
a dimmed template still hides what lies below it, and both can be used together.

Only raster templates can be dimmed.


### Colour infrared

An image with four bands, red, green, blue and near infrared, can be shown as colour infrared:
near infrared, red and green are shown as red, green and blue. Living vegetation is bright in near infrared
and stands out in red tones.

- When such an image is opened as a template, FOOM asks whether to load it as colour infrared.
- **Colour infrared** in the menu switches between colour infrared and true colour later.
  It is enabled for an image with these four bands which is read with [GDAL](gdal.md), such as a GeoTIFF.
  An image whose fourth band is transparency is not offered.


### Embed in map file

**Embed in map file** keeps the image of the chosen template inside the map file, so that the map can be
passed on as one file. An embedded template is drawn from the map file whether or not its image file is
there, at the place it had when it was embedded.

- The template must be loaded, its file must be at most 2 MB, and its format one of the common image
  formats such as PNG or JPEG. Otherwise a message says why it is not embedded.
- An embedded template cannot be drawn on.
- Unchecking the command gives the image up again. When the image file is no longer at its place,
  it is first written back there, together with a world file when the template was placed by one.


### Spot colour plate

**Spot colour plate...** puts a raster template on the plate of one of the map's spot colours when
separations are made: the template is printed there in grey, under the map's objects of that colour,
and on no other plate. The dialog lists *None* and the spot colours of the map; *None* takes the template
off the plates. The command is enabled for a raster template in a map which has spot colours.

The template is on its plate only when the output shows templates. Output in colour is not changed
by this setting. See [Printing and export](print_output.md) for the separations.


### Relink by folder

When the folder of a map's templates was moved or renamed, or the map came from another computer,
the templates are missing: their names are red in the template setup window.
**Templates > Relink by folder...** finds all of them in a new folder at once.

1. FOOM asks for **The folder in which the templates were**. It proposes the deepest folder which holds
   all the missing templates.
2. It asks for **The folder in which they are now**.
3. Every template whose file lay in the old folder, or in a folder below it, is looked for at the same
   place below the new folder. When the file is there, the template takes the new path and is loaded.

A message then says how many templates were relinked and names the files which are not in the new folder
and those which were found but could not be loaded; these templates keep their old paths.
Templates outside the old folder are not touched.

When a map is opened and two or more of its templates are missing, the warning about the missing templates
points to this command. A single template is found as before, with a click on its red name in the
template setup window.


### Warning sign in the list

A template which is loaded but does not work fully has a warning sign before its name in the template setup
window, and the tool tip of the name says what is wrong. This is used by [map services](map_services.md)
when the server does not answer.
