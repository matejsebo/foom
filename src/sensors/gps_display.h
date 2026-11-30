/*
 *    Copyright 2013 Thomas Schöps
 *    Copyright 2016, 2018 Kai Pastor
 *
 *    This file is part of OpenOrienteering.
 *
 *    OpenOrienteering is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    OpenOrienteering is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with OpenOrienteering.  If not, see <http://www.gnu.org/licenses/>.
 */


#ifndef OPENORIENTEERING_GPS_DISPLAY_H
#define OPENORIENTEERING_GPS_DISPLAY_H

#include <QtGlobal>
#include <QBasicTimer>  // foom
#include <QObject>
#include <QString>

#include "core/map_coord.h"
#include "sensors/fix_gate.h"  // foom
#include "sensors/gps_tail.h"  // foom
#include "sensors/nmea_fix.h"  // foom
#include "sensors/position_source_status.h"  // foom

class QEvent;
class QGeoPositionInfo;
class QGeoPositionInfoSource;
class QPainter;
class QTimerEvent;

namespace OpenOrienteering {

class Georeferencing;
class MapWidget;


/**
 * Retrieves the GPS position and displays a marker at this position on a MapWidget.
 * 
 * \todo Use qreal instead of float (in all sensor code) for consistency with Qt.
 */
class GPSDisplay : public QObject
{
Q_OBJECT
public:
	/// Creates a GPS display for the given map widget and georeferencing.
	GPSDisplay(MapWidget* widget, const Georeferencing& georeferencing, QObject* parent = nullptr);
	/// Destructor, removes the GPS display from the map widget.
	~GPSDisplay() override;
	
	/**
	 * Checks if GPS is enabled, and may guide the user to the device settings.
	 * 
	 * If GPS is not enabled in the device settings, it asks the user whether he
	 * wishes to open the device's location settings dialog.
	 * (At the moment, this is implemented for Android only.)
	 * 
	 * Returns true if GPS is enabled, but also when the settings dialog remains
	 * open when returning from this function and the final setting is unknown.
	 */
	bool checkGPSEnabled();
	
	/// Starts regular position updates. This will issue redraws of the map widget.
	void startUpdates();
	/// Stops regular position updates.
	void stopUpdates();
	
	/// Sets GPS marker visibility (true by default)
	void setVisible(bool visible);
	/// Returns GPS marker visibility
	bool isVisible() const { return visible; }
	
	/// Sets whether distance rings are drawn
	void enableDistanceRings(bool enable);
	/// Sets whether the current heading from the Compass is used to draw a heading indicator.
	void enableHeadingIndicator(bool enable);
	
	/// This is called from the MapWidget drawing code to draw the GPS position marker.
	void paint(QPainter* painter);
	
	/// Returns if a valid position was received since the last call to startUpdates().
	/// foom: False while the latest fix did not pass the quality gate.
	bool hasValidPosition() const { return has_valid_position && !fix_rejected; }
	/// Returns the latest received GPS coord. Check hasValidPosition() beforehand!
	const MapCoordF& getLatestGPSCoord() const { return latest_gps_coord; }
	/// Returns the accuracy of the latest received GPS coord, or -1 if unknown. Check hasValidPosition() beforehand!
	float getLatestGPSCoordAccuracy() const { return latest_gps_coord_accuracy; }
	
	/// Starts quick blinking for one or more seconds.
	void startBlinking(int seconds);
	
	/// Stops blinking.
	void stopBlinking();
	
	/// Returns true while blinking is active.
	bool isBlinking() const { return blink_count > 0; }
	
	/// foom: The quality gate which a fix has to pass before it is passed on.
	/// See the design notes, "GNSS sources: detail".
	const FixGateSettings& fixGate() const { return fix_gate; }
	/// foom: Sets the quality gate. It is read from the settings initially and when they change.
	void setFixGate(const FixGateSettings& settings);
	/// foom: The quality data of the latest fix, whether it passed the gate or not.
	const FixInfo& latestFix() const { return latest_fix; }
	
	/// foom: The height of the antenna above the ground, in metres.
	/// It is subtracted from the altitude which latLonUpdated() passes on.
	/// See the design notes, "Antenna height, averaged vertex and tail".
	double antennaHeight() const { return antenna_height; }
	/// foom: Sets the height of the antenna. It is read from the settings initially and when they change.
	void setAntennaHeight(double metres);
	/// foom: The tail of positions which passed the quality gate, drawn behind the marker.
	const GpsTail& tail() const { return gps_tail; }
	/// foom: Sets the length of the tail on the ground, in metres; 0 for no tail.
	/// It is read from the settings initially and when they change.
	void setTailLength(double metres);
	
	/// foom: The shift, in map coordinates, which is added to every position.
	/// See the design notes, "Position offset and sentence log".
	const MapCoordF& positionOffset() const { return position_offset; }
	/// foom: Returns true when there is an offset.
	bool hasPositionOffset() const { return has_position_offset; }
	/// foom: Sets the offset. The latest position moves at once, the tail starts anew, and nothing is passed on.
	void setPositionOffset(const MapCoordF& offset);
	/// foom: Removes the offset.
	void clearPositionOffset();
	/// foom: Sets the offset so that the latest position falls on the given place.
	/// Returns false, and changes nothing, when no position is there which passed the quality gate.
	bool setTruePosition(const MapCoordF& true_position);
	
	/// foom: Why no position comes, as a sentence for the user. Empty while updates are off,
	/// while positions come, and while nothing is known to be wrong.
	/// See the design notes, "The reason why no position comes".
	const QString& unavailableReason() const { return unavailable_reason; }
	/// foom: The message, followed by the reason why no position comes when there is one.
	QString withUnavailableReason(const QString& message) const;
	/// foom: The sentence for what a position source reports of itself; empty for PositionSourceStatus::None.
	static QString statusText(const PositionSourceStatus& status);
	
protected:
	/// Handles blinking.
	void timerEvent(QTimerEvent* e) override;
	
	/// foom: Hears when the position source changes what it reports of itself.
	bool eventFilter(QObject* watched, QEvent* event) override;
	
signals:
	/// Is emitted whenever a new position update happens.
	/// If the accuracy is unknown, -1 will be given.
	void mapPositionUpdated(const OpenOrienteering::MapCoordF& coord, float accuracy);
	
	/// Like mapPositionUpdated(), but gives the values as
	/// latitude / longitude in degrees and also gives altitude
	/// (meters above sea level; -9999 is unknown)
	void latLonUpdated(double latitude, double longitude, double altitude, float accuracy);
	
	/// Is emitted when updates are interrupted after previously being active,
	/// due to loss of satellite reception or another error such as the user
	/// turning off the GPS receiver.
	void positionUpdatesInterrupted();
	
	/// foom: Is emitted for every fix, before it is passed on or held back.
	/// The verdict is a FixGate::Verdict.
	void fixChecked(const OpenOrienteering::FixInfo& fix, int verdict);
	
	/// foom: Is emitted when the offset was set, changed or removed.
	void positionOffsetChanged();
	
	/// foom: Is emitted when the source begins to write the sentences it receives to a file
	/// (writing is true), and when it finds that it cannot write that file (writing is false).
	void sentenceLogChanged(const QString& file, bool writing);
	
	/// foom: Is emitted when the reason why no position comes changes; it is empty when there is none.
	void unavailableReasonChanged(const QString& reason);
	
private slots:
    void positionUpdated(const QGeoPositionInfo& info);
	void error();
	void updateTimeout();
	
private:
	MapCoordF calcLatestGPSCoord(bool& ok);
	void updateMapWidget();
	void paintTail(QPainter* painter);  // foom
	void checkSentenceLog();  // foom
	void updateUnavailableReason();  // foom
	
	/**
	 * A lightweight utility for sinusoidal pulsating opacity.
	 * 
	 * This class depends on another object's QObject::timerEvent() override
	 * to advance the pulsation state and eventually stop the activity.
	 * 
	 * \see QBasicTimer
	 */
	class PulsatingOpacity
	{
	public:
		/// Returns true when the pulsation is active.
		bool isActive() const { return bool(timer_id); }
		/// Starts a timer on the given object.
		void start(QObject& object);
		/// Stops the timer on the given object.
		void stop(QObject& object);
		/// Returns the ID of the active timer.
		int timerId() const { return timer_id; }
		
		/// Advances the pulsation state.
		bool advance();
		/// Returns the current opacity.
		qreal current() const;
		
	private:
		int timer_id = 0;
		quint8 index = 0;
	};
	
	MapWidget* widget;
	const Georeferencing& georeferencing;
	QGeoPositionInfoSource* source = nullptr;
	MapCoordF latest_gps_coord;
	float latest_gps_coord_accuracy = 0;
	PulsatingOpacity pulsating_opacity;
	int blink_count = 0;
	bool tracking_lost             = false;
	bool has_valid_position        = false;
	bool gps_updated               = false;
	bool visible                   = false;
	bool distance_rings_enabled    = false;
	bool heading_indicator_enabled = false;
	bool fix_rejected              = false;  // foom
	FixGateSettings fix_gate;                // foom
	FixInfo latest_fix;                      // foom
	GpsTail gps_tail;                        // foom
	double antenna_height = 0;               // foom
	bool tail_gap = false;                   // foom
	MapCoordF raw_gps_coord;                 // foom: the latest position without the offset
	MapCoordF position_offset;               // foom
	bool has_raw_gps_coord = false;          // foom
	bool has_position_offset = false;        // foom
	QString sentence_log_file;               // foom
	QString sentence_log_error;              // foom
	QString unavailable_reason;              // foom
	int source_error = -1;                   // foom: the error which the source reported last, or -1
	bool updates_started = false;            // foom
	bool update_timed_out = false;           // foom
	QBasicTimer silence_timer;               // foom: runs from the start of the updates until a position or a timeout comes
};


}  // namespace OpenOrienteering

#endif
