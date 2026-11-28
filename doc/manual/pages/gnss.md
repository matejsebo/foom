---
title: GNSS Positions
keywords: GNSS, GPS, NMEA, Position, Sensors, Receiver, Track
parent: Field Work
last_modified_date: 28 November 2026
nav_order: 0.1
---

FOOM shows the position of a GNSS receiver on the map, draws paths from the positions and loads
recorded files. The commands are in **Tools > GPS**, in the desktop interface as well as in the
[mobile interface](touch-mode.md). The receiver, the limits for the quality of a position and the options
of display and recording are set on the **Sensors** page of **File > Settings...**.

All of this needs a georeferenced map (see [Georeferencing](georeferencing.md)).
**Enable GPS display** is grey for a map which is not georeferenced.


### The GPS display

**Tools > GPS > Enable GPS display** switches the display on and off. A red marker shows the position.
While the display is on, the track is recorded into a GPX file beside the map, as the page on the
[mobile interface](touch-mode.md) describes it.

The commands for recording and for the offset are grey until the display is on. In the mobile interface
they have buttons of their own in the bottom bar and stand in the menu of the button for the temporary
trace as well.


### Position sources

On the **Sensors** page, **Source:** chooses where the positions come from.

- *NMEA (OpenOrienteering)* reads the NMEA sentences of a receiver. It reads them from the serial port
  chosen in **Serial port (NMEA):**, or from a receiver in the network when **Network receiver (NMEA):**
  is filled in. FOOM offers this source on Windows as well.
- *Windows* is the location service of Windows. It gives a position with its accuracy and no sentences.
- *Default* leaves the choice to the system.

**Network receiver (NMEA):** takes the address in the form `host:port`, such as `192.168.1.5:2947`;
an IPv6 address stands in square brackets. It takes precedence over the serial port.
When the receiver cannot be reached or the connection drops, the marker turns grey and FOOM tries again
every five seconds.

**Baud rate:** is the speed of the serial port, from 4800 (the default) to 115200. The port is opened with
8 data bits, no parity and one stop bit. A port which cannot be opened, or which was unplugged, is tried
again every five seconds. On Linux and macOS the device is read as the system has set it up, and the baud
rate is not applied.

The source, the serial port, the network receiver and the baud rate are taken when a map is opened:
after a change, open the map again.


### Position quality

A receiver which sends NMEA sentences reports how good a position is. Under **Position quality:** the
**Sensors** page has the limits which a position must meet to be used.

| Field | Meaning | At first |
| --- | --- | --- |
| **Minimum fix:** | The least kind of fix: *Autonomous*, *Differential*, *RTK float* or *RTK fixed*, from worst to best; *No minimum* accepts every position | *Autonomous* |
| **Minimum satellites:** | The least number of satellites in use | 4 |
| **Maximum HDOP:** | The largest horizontal dilution of precision | *No limit* |
| **Maximum horizontal error:** | The largest error estimate, in metres | *No limit* |
| **Positions which fail:** | *Show in grey, do not use* draws the marker in grey at the failing position; *Hide, do not use* draws no marker | *Show in grey, do not use* |

The checks run in this order, and the status bar names the first which fails, for example
*Position not used: satellites in use 3, the minimum is 4.*
A value which the source does not report never fails a position.
The horizontal error of a position from sentences is the estimate of the receiver (the `GST` sentence);
without that sentence it is unknown. For the location service of a system it is the accuracy of the position,
which is the only value such a source reports.

A position which fails is not used for anything: it adds no vertex and no point to the recorded track,
sets no temporary marker, and **Move to my location** and **Keep my location on screen** of the mobile
interface do not follow it. A change of the limits takes effect at once.


### Tail and antenna height

Under **Position display and recording:** the **Sensors** page has two options of the display.

**Tail behind the GPS position:** draws the way of the last metres as a thin red line which fades towards
its old end. The length is in metres on the ground, 30 m at first; *None* draws no tail.
The tail holds only positions which were used. After a position which failed, or after an interruption,
it starts anew, so that it never shows a way which was not measured.

**Antenna height above the ground:** (0 to 10 m) is taken off the altitude which goes into the recorded
track.


### Recording positions into a path

A path can be drawn from the positions instead of by hand.

1. Switch the GPS display on, choose a line or area symbol and **Tools > Draw paths**.
2. Switch on **Record GPS positions into the path**. The first position starts the path. Every later
   position adds a vertex when it lies farther from the last vertex than the minimum distance.
3. Finish the path as a path drawn by hand. This ends the recording.

**Recording into a path, minimum distance:** on the **Sensors** page is that distance, in metres on the
ground, 2 m at first; *Every position* takes all of them.

**Pause recording** holds the recording while you leave the feature; afterwards the path goes on with one
straight piece to the next position.

**Add vertex at GPS position** adds the current position as a vertex at once, whatever its distance from
the last one, with or without a recording.

**Average GPS positions for a vertex** is for a vertex which needs more care. While it is switched on,
the positions are averaged, the better ones weighing more, and none is recorded; the status bar counts them.
Switching it off adds the mean as a vertex. Without a position it adds nothing and says so.

A click on the map adds a vertex by hand as always, and the recording goes on from it.
The recording and the averaging also end when another tool is chosen and when the GPS display is
switched off. The finished object is undone by **Edit > Undo** like any drawn object.


### Position offset

When the marker stands beside the place where you are, the positions can be shifted.
**Set GPS position offset** is a tool: click the place on the map where the receiver is. The difference
is added to every position which follows, and the status bar gives its size on the ground, such as
*GPS position offset: 22.4 m*. Using the tool again replaces the offset; the offsets do not add up.
While no position can be used, the click sets nothing and the status bar says so.

**Remove GPS position offset** takes the offset away. The offset is not stored: it holds as long as the map
is open, also when the GPS display is switched off and on again, and the status bar gives its size when the
display is switched on.


### Log of received sentences

**Log of received sentences:** on the **Sensors** page names a folder. Every line which the receiver sends
is added, as it came, to the file `gnss-YYYY-MM-DD.nmea` in that folder, one file for every day.
An empty field writes no log. The status bar says when the writing starts and when the file cannot be
written; FOOM then goes on without the log and tries again.
Only a source which reads sentences writes a log; the location service of a system delivers none.
FOOM deletes no log file.


### Importing a GNSS file

**Tools > GPS > Import GNSS file...** loads a file of NMEA sentences as objects. Positions are read from the
`GGA` and `RMC` sentences and waypoints from `WPL` sentences. A sentence with a wrong checksum is left out,
and a position which the receiver marked as not valid is counted and skipped.
FRWD files are not read: convert them to GPX or NMEA first. GPX files are opened as
[templates](templates.md) or imported with **File > Import...**.

The dialog shows how many positions and waypoints the file has.

**Load as:**

- *Track*: one line object through the positions in their order. It needs at least two positions.
- *Waypoints*: a point object for every waypoint, with its name as the tag `name`.
- *Positions*: a point object for every position, with the tags `time` (UTC), `ele` (the altitude in metres),
  `fix` (the quality number of the receiver), `satellites` and `hdop`, as far as the file has them.

**Symbol:** lists the line symbols for a track and the point symbols otherwise, the active symbol first
when it fits. Hidden symbols are not listed.

The objects are added to the current map part and selected. The import is one step of **Edit > Undo**.
The step `import-gnss` of the [job runner](job_steps.md) does the same without the editor.
