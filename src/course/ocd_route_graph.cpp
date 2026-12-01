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

#include "ocd_route_graph.h"

#include <algorithm>
#include <cstddef>

#include <QtEndian>
#include <QtGlobal>
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QIODevice>
#include <QLatin1Char>

namespace OpenOrienteering {

namespace {

QString graphTr(const char* text)
{
	return QCoreApplication::translate("OpenOrienteering::OcdCourse", text);
}

}  // namespace


QString ocdRouteGraphFileName(const QString& record)
{
	return record.section(QLatin1Char('\t'), 0, 0).trimmed();
}


QString findOcdRouteGraphFile(const QString& named, const QString& course_file)
{
	if (named.isEmpty())
		return {};
	if (QFileInfo(named).isFile())
		return named;
	// The name is a path of the system on which the file was written.
	auto const name = named.mid(std::max(named.lastIndexOf(QLatin1Char('/')), named.lastIndexOf(QLatin1Char('\\'))) + 1);
	if (name.isEmpty() || course_file.isEmpty())
		return {};
	auto const beside = QFileInfo(course_file).absoluteDir().filePath(name);
	return QFileInfo(beside).isFile() ? beside : QString{};
}


bool readOcdRouteGraphPerimeter(QIODevice& device, std::vector<MapCoordF>& perimeter, QString* problem)
{
	// the design notes, "Route analysis: the perimeter".
	auto const fail = [problem](const char* text) {
		if (problem)
			*problem = graphTr(text);
		return false;
	};
	perimeter.clear();
	constexpr qint64 header_size = 76;
	auto const size = device.size();
	if (!device.seek(0))
		return fail(QT_TRANSLATE_NOOP("OpenOrienteering::OcdCourse", "The file of the routing graph cannot be read."));
	auto const header = device.read(header_size);
	// The header begins with the length of its name, eight characters.
	if (header.size() != header_size || header.at(0) != 8)
		return fail(QT_TRANSLATE_NOOP("OpenOrienteering::OcdCourse", "The file is not a file of the routing graph."));
	auto const* h = reinterpret_cast<const uchar*>(header.constData());
	auto const count = qint64(h[23]);
	auto const place = qFromLittleEndian<qint64>(h + 24);
	if (place < header_size || place > size || place + 8 * count != size)
		return fail(QT_TRANSLATE_NOOP("OpenOrienteering::OcdCourse", "The perimeter of the route analysis does not lie in the file of the routing graph."));
	if (count < 3)
		return true;  // no polygon: the whole sheet
	if (!device.seek(place))
		return fail(QT_TRANSLATE_NOOP("OpenOrienteering::OcdCourse", "The file of the routing graph cannot be read."));
	auto const data = device.read(8 * count);
	if (data.size() != 8 * count)
		return fail(QT_TRANSLATE_NOOP("OpenOrienteering::OcdCourse", "The file of the routing graph cannot be read."));
	auto const* d = reinterpret_cast<const uchar*>(data.constData());
	std::vector<MapCoordF> points;
	points.reserve(std::size_t(count));
	for (qint64 i = 0; i < count; ++i)
	{
		// Hundredths of a millimetre in the upper 24 bits, y upwards.
		auto const x = qFromLittleEndian<qint32>(d + 8 * i) >> 8;
		auto const y = qFromLittleEndian<qint32>(d + 8 * i + 4) >> 8;
		points.emplace_back(x / 100.0, -y / 100.0);
	}
	// The whole sheet: a rectangle along the axes, its first point again at the end.
	if (count == 5 && points.front() == points.back())
	{
		auto along_axes = true;
		for (std::size_t i = 0; i < 4; ++i)
			along_axes = along_axes && (points[i].x() == points[i + 1].x()) != (points[i].y() == points[i + 1].y());
		if (along_axes)
			return true;
	}
	// The point drawn last stands first.
	std::reverse(points.begin(), points.end());
	perimeter = std::move(points);
	return true;
}


}  // namespace OpenOrienteering
