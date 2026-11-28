---
title: Rangefinder
keywords: Rangefinder, Laser, Distance, Azimuth, Traverse, Field work
parent: Field Work
last_modified_date: 28 November 2026
nav_order: 0.2
---

The rangefinder window draws from a reference point with a distance and an azimuth: a point object at the
place which was measured, or the next vertex of a path. The values are typed in, or they come from a laser
rangefinder which is connected through a serial port or the network.

**Tools > Rangefinder** shows and hides the window. In the desktop interface it is a floating window; in the
[mobile interface](touch-mode.md) it is a sheet at the bottom of the map with a **Close** button.
The choices made in it are remembered.


### The reference point

**Reference:** shows the reference point in millimetres on the map, or *Not set*. Three buttons set it:

- **Click on map** starts the command **Set rangefinder reference**: click the reference point on the map.
  Esc gives the tool up.
- **GPS position** takes the latest position of the [GPS display](gnss.md) which can be used, with its offset.
- **Previous target** takes the target of the reading before.

While the window is shown, the map marks the reference with a ring and a cross, and a line runs from it to
a small cross at the target of the values which stand in the fields.


### A reading

| Field | Meaning |
| --- | --- |
| **Distance:** | The distance in metres, *horizontal* or *slope*. A slope distance is brought to the horizontal with the inclination |
| **Inclination:** | The angle of the line of sight in degrees, positive upwards, from -89.9 to 89.9 |
| **Azimuth:** | The direction in degrees, clockwise from north, from 0 to 360 |
| **Azimuth is magnetic** | On: the azimuth is counted from the map's north, which is up on the sheet. Off: it is counted from true north, and the declination of the map is taken off |
| **Sight:** | *Forward (from the reference to the target)*, or *Rear (from the target back to the reference)* for a reading which was taken at the target, looking back |
| **Traverse:** | *Linear (the target is the next reference)*, or *Radial (the reference stays)* |

**Target:** shows where the target lies, as metres east and north of the reference on the sheet, and
**Height difference:** the height of the target above or below the reference. With a rear sight the target
lies against the azimuth, and the height difference changes its sign.

A distance on the ground becomes a distance on the map by the scale of the map alone.
In a map without georeferencing the declination is 0, and both kinds of azimuth are the same.


### Drawing the reading

**Add** draws the target; Return in one of the fields does the same.

- While **Tools > Draw paths** is the active tool, the target becomes the next vertex of the path.
- Otherwise, with a point symbol active, a point object is placed at the target. This is one step of
  **Edit > Undo**.
- Otherwise, with a line or area symbol active, the path tool is chosen and the target is its first vertex.
- With another symbol, or none, nothing is drawn and the status bar says so.

**Finish path** ends the path which is drawn at its last vertex, without closing it.

**Add** is grey without a reference point and without a distance.
After a reading is drawn, a linear traverse goes on from the target, and a radial traverse stays at its
reference, so that several features can be measured from one place.


### A connected rangefinder

The row **Device:** connects a rangefinder which sends a line of text for every shot.

1. Choose the serial port from the list, or type it. A text of the form `host:port` connects to a network
   port instead, as device servers and bridges for wireless devices offer it.
2. Choose the speed of the serial port, from 4800 (the default) to 115200. The port is opened with
   8 data bits, no parity and one stop bit.
3. Press **Connect**. The button reads **Disconnect** while the port is open, and the text beside it gives
   the state: *Not connected*, *Connecting...*, *Connected*, or the reason why the port could not be opened.

FOOM reads the horizontal vector sentence

```
$PLTIT,HV,<horizontal distance>,<unit>,<azimuth>,D,<inclination>,D,<slope distance>,<unit>
```

with or without a checksum. The unit of a distance is `M` (metres), `F` (feet) or `Y` (yards); feet and yards
are converted to metres.

A reading from the device is put into the fields: the horizontal distance when it has one, or else the slope
distance; the inclination and the azimuth when it has them. A field for which the reading has nothing keeps
what was typed, so a rangefinder without a compass uses the typed azimuth.

**Draw automatically** decides what happens then. On: the reading is drawn at once, as **Add** does.
Off: it waits in the fields for **Add**.

The line below counts the lines which gave a reading and the other lines. Many other lines and no readings
mean that the device sends another kind of sentence.

When the device is switched off or the connection is lost, the state says so. FOOM does not connect again
by itself: press **Connect**.
