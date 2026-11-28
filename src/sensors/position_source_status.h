/*
 *    Copyright 2026 Matej Šebo
 *
 *    This file is part of FOOM.
 *
 *    FOOM is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    FOOM is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with FOOM.  If not, see <http://www.gnu.org/licenses/>.
 */


#ifndef FOOM_POSITION_SOURCE_STATUS_H
#define FOOM_POSITION_SOURCE_STATUS_H

#include <QMetaType>
#include <QObject>
#include <QString>
#include <QVariant>

namespace OpenOrienteering {


/**
 * Why a position source gives no position, as far as the source knows.
 *
 * The error of a position source has three values, which do not say whether
 * the location service is turned off, the program may not use it, or a
 * receiver is not connected. A source which knows sets this status on itself
 * as the dynamic property named by propertyName(), and sets it to None when
 * nothing stands in the way of a position. GPSDisplay reads the property
 * and makes the sentence which the user sees.
 *
 * This header has no source file, so that the position plugins can use it
 * without another library.
 *
 * See the design notes, "The reason why no position comes".
 */
struct PositionSourceStatus
{
	enum Reason
	{
		None,           ///< Nothing is known to stand in the way of a position.
		Starting,       ///< The source was started and has not heard from the location service yet.
		NoPositionYet,  ///< The location service runs and has no position yet.
		ServiceOff,     ///< The location service of the system is turned off.
		AccessDenied,   ///< The system does not allow the program to use the location.
		SourceFailed,   ///< The source cannot work; the detail says why.
		NotConnected,   ///< There is no connection to the network receiver; the detail names it.
		PortNotOpened,  ///< The serial port cannot be opened or was lost; the detail names it.
		NoFix,          ///< The receiver sends sentences which say that it has no fix.
	};

	Reason reason = None;
	/** What a sentence about the reason names: a receiver, a port, an error text. */
	QString detail;

	/** The name of the dynamic property which a source sets on itself. */
	static const char* propertyName() { return "foomSourceStatus"; }

	/** The status which the source reports of itself; None for a source which reports none. */
	static PositionSourceStatus of(const QObject* source);

	/** Sets this status on the source, if it is not the one which the source has. */
	void publish(QObject* source) const;
};

inline bool operator==(const PositionSourceStatus& lhs, const PositionSourceStatus& rhs)
{
	return lhs.reason == rhs.reason && lhs.detail == rhs.detail;
}

inline bool operator!=(const PositionSourceStatus& lhs, const PositionSourceStatus& rhs)
{
	return !(lhs == rhs);
}


}  // namespace OpenOrienteering

Q_DECLARE_METATYPE(OpenOrienteering::PositionSourceStatus)

namespace OpenOrienteering {


inline PositionSourceStatus PositionSourceStatus::of(const QObject* source)
{
	auto const property = source ? source->property(propertyName()) : QVariant{};
	return property.canConvert<PositionSourceStatus>() ? property.value<PositionSourceStatus>() : PositionSourceStatus{};
}

inline void PositionSourceStatus::publish(QObject* source) const
{
	if (of(source) != *this)
		source->setProperty(propertyName(), QVariant::fromValue(*this));
}


}  // namespace OpenOrienteering

#endif
