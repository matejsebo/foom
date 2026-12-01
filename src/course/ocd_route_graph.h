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

#ifndef FOOM_OCD_ROUTE_GRAPH_H
#define FOOM_OCD_ROUTE_GRAPH_H

#include <vector>

#include <QString>

#include "core/map_coord.h"

class QIODevice;

namespace OpenOrienteering {


/**
 * The perimeter of the route analysis of an OCD course file.
 *
 * The course file does not hold it. The parameter string 1088 of the course
 * file names a file of the routing graph, and that file ends with the points
 * of the perimeter: its header has their number and their place in the
 * file, and they stand there as pairs of 32-bit numbers in the coordinates
 * of OCD files, the point drawn last first. An analysis of the whole sheet
 * has the five points of a closed rectangle there.
 *
 * See the design notes, "Route analysis: the perimeter".
 */

/** The file of the graph which a parameter string 1088 names, its first field; empty when it names none. */
QString ocdRouteGraphFileName(const QString& record);

/**
 * Looks for the file of the graph: at the path as it is named, and else,
 * since the files may have been moved together, under its name in the
 * folder of the course file. Returns an empty string when it is at neither.
 */
QString findOcdRouteGraphFile(const QString& named, const QString& course_file);

/**
 * Reads the perimeter from the end of a file of the graph.
 *
 * Returns true when the device is such a file. The perimeter is then the
 * polygon in mm of the map, in the order in which it was drawn, or empty
 * for the closed rectangle which stands for the whole sheet. Returns false,
 * with the problem when one is asked for, when the file is not such a file
 * or its points do not lie in it.
 */
bool readOcdRouteGraphPerimeter(QIODevice& device, std::vector<MapCoordF>& perimeter, QString* problem = nullptr);


}  // namespace OpenOrienteering

#endif
