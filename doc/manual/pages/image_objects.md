---
title: Images and Gradients
keywords: Image, Logo, PNG, JPEG, Clipping, Gradient, Spot colour
parent: Layout and Output
last_modified_date: 28 November 2026
nav_order: 0.3
---

An *image object* is a picture which is part of the map, such as a logo or a photo on the sheet.
Unlike a [template](templates.md), it is an object: it belongs to a map part, is selected, moved, rotated,
scaled, copied and deleted as other objects are, and is printed and exported with the map.
Images mostly belong in the [layout part](layout_part.md). The commands are in the **Map** menu:
**Add image...**, **Embed image**, **Image properties...**, **Clip image**, **Remove image clipping** and
**Gradient fill...**, which makes an image with a colour gradient from an area.


### Adding an image

**Map > Add image...** asks for a PNG or JPEG file and then whether to embed or to link it.

- **Embed**, the default, stores the file in the map file, byte for byte. The map then does not need the
  image file any more.
- **Link** stores only where the file is, relative to the map file once the map is saved. A linked image
  whose file is not found is drawn as a grey frame with a diagonal.

The image is put into the current part, in the middle of the map window, at the size which its resolution
gives (96 dots per inch when the file names none), made smaller when it would fill more than half the
window. It is selected, and adding it is one step of **Edit > Undo**.

**Map > Embed image** turns the selected linked images into embedded ones, as one undo step.


### Editing an image

A click inside an image selects it. With the **Edit objects** tool a selected image has a handle at each
corner. Dragging a handle resizes the image: the opposite corner stays in place, the sides keep their
directions, and the proportions are kept. With **Shift** held during the drag, width and height follow
the pointer separately. A handle cannot be dragged past the opposite corner, so an image is never
mirrored this way. The drag is one undo step.

Rotating, scaling and moving the map or the selection takes images along like other objects.


### Image properties

**Map > Image properties...** is enabled when an image is selected. The dialog shows, for the first
selected image, **File** (its name), **Stored** (*Embedded in the map file*, or *Linked* with the path),
**Pixels** and **Size** in millimetres. Three settings are applied to all selected images, as one
undo step:

| Field | Meaning |
| --- | --- |
| **Opacity** | From 0 to 100 %. Below 100 % the map shows through the image. |
| **Position** | *Above the map*: the image is drawn after all objects of the map. *Below the map*: it is drawn first, and the map's objects cover it. |
| **Spot colour** | *None*, or one of the spot colours of the map. |

An image has no colour of the map, so its place in the drawing order is given by **Position** and not by
the colour table. Images of the same position are drawn in the order of the parts and of their objects.

With a **Spot colour**, the image is printed in that colour alone: the darker a pixel, the more ink,
and white stays clear. On the screen it is drawn in shades of the colour. In colour separations and
in the spot colour plates it is on the plate of its colour and on no other.
An image without a spot colour is on no spot colour plate; in the CMYK output it is converted to the four
process colours (see [Printing and export](print_output.md)).
When the map has no spot colour of the name any more, the image is drawn as an ordinary image.


### Clipping

**Map > Clip image** shows an image only inside an outline. Select the image together with one or more
closed paths, such as a circle drawn over it. Each selected image is then drawn only inside the closed
parts of the selected paths, the paths are deleted, and the status bar says how many images were clipped.
A hole of an area stays open. A new clipping replaces an earlier one. It is one undo step.

The clipping belongs to the image and is moved, turned and scaled with it.
A click on the part which is cut off does not select the image.

**Map > Remove image clipping** shows the selected images whole again, as one undo step.


### Gradient fill

**Map > Gradient fill...** fills the selected areas with a gradient between two colours.
It needs a selection with at least one area object.

| Field | Meaning |
| --- | --- |
| **From colour**, **To colour** | Two colours of the map. |
| **Angle** | The direction in degrees: 0 runs from left to right, 90 from bottom to top. |
| **Use the selected line for the direction** | Enabled when an open line is selected with the areas: the gradient runs from the first point of the line to its last. **Angle** is not used then. |
| **Keep the areas** | Off: the areas are replaced by the gradient. On: they stay, under the gradient. |

For every selected area FOOM makes an embedded image named `gradient.png` over the bounding box of the
area. It has the first colour where the area begins along the direction and the second where it ends;
with a line, at the ends of the line, and unchanged beyond them. Outside the outline of the area the image
is transparent, and a hole stays open. The image has 300 dots per inch; an area longer than about 340 mm
gets a lower resolution, so that the image is 4000 pixels long at most.

The whole command is one undo step. A selection without an area gives a message and changes nothing.

The gradient is an image and no longer an area: it is drawn above the map, in the colours as the screen
shows them, it does not follow a later change of the two colours, and it is on no spot colour plate.
Use **Image properties...** to put it below the map.


### Files

Image objects are saved in FOOM's map files. An OCD file of version 2018 holds embedded images;
a linked image is left out there, a rotated image is written upright, and clipping and spot colour are
not kept. When the map is saved as an OCD file of another version, a warning says how many images are
not saved.
