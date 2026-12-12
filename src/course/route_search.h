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


#ifndef FOOM_ROUTE_SEARCH_H
#define FOOM_ROUTE_SEARCH_H

#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

#include <QtGlobal>

#include "core/map_coord.h"
#include "course/route_terrain.h"

namespace OpenOrienteering {


/**
 * The fastest route between two places of the map, over the rasters of
 * the terrain.
 *
 * See the design notes, "Route analysis: the search".
 */

/**
 * By what the time of a stretch is multiplied for its gradient, the
 * climb over the horizontal length;
 * see "Route timing: measured slope model".
 */
double slopeFactor(double gradient);

/**
 * Which part of the full extra time across a slope a step has, by its
 * direction (ux, uy) and the gradient of the ground (gx, gy), neither of
 * which needs to have the length 1. Each of the two is taken to the
 * nearest of the eight directions which are 45 degrees apart, and the
 * part is the cube of the sine of the angle between these: 0 straight up
 * or down, 0.354 obliquely, 1 along the contour.
 * See "The extra time across a slope: the eight directions".
 */
double sideSlopeFactor(double ux, double uy, double gx, double gy);

/**
 * The extra time across a slope per m of horizontal length, in units of
 * the pace: 5.0 times the cube of the slope of the terrain, which is the
 * length of the gradient, times sideSlopeFactor().
 */
double sideSlopeExtra(double ux, double uy, double gx, double gy);

/**
 * The slope factor which an edge has on the average over
 * its places: its heading (ux, uy), a unit vector to the east and to the
 * south, its horizontal length in m, the gradient (gx to the east, gy to
 * the south) and the size of the cells of the grid in m, whose nearest
 * cell gives the height of a node. Without a cell size, slopeFactor() of
 * the gradient along the heading.
 */
double edgeSlopeFactor(double gx, double gy, double ux, double uy, double edge_m, double cell_m);

/** The height of a place of the map in m, or NaN where it is not known. */
using RouteHeights = std::function<double(const MapCoordF&)>;

struct RouteResult
{
	bool found = false;
	/** The route from the one place to the other, in mm of the map. */
	std::vector<MapCoordF> points;
	/** Its horizontal length in m. */
	double length_m = 0.0;
	/** The time in s. */
	double time_s = 0.0;
	/** The sum of the ascents along it in m; 0 without heights. */
	double climb_m = 0.0;
};

/**
 * A place of a leg where the routes part: from where they leave the
 * fastest route to where they meet it again, and the options between.
 * See the design notes, "Route analysis: route choices".
 */
struct RouteSplit
{
	/** Where the first option leaves the fastest route, in m along it. */
	double from_m = 0.0;
	/** Where the options are past what lies between them, in m along it: from there on they lead the same way. */
	double to_m = 0.0;
	/** The options share less than a fifth of the leg: the whole route is the choice. */
	bool whole = false;
	/** The alternatives which part from the fastest route here, as indexes of RouteChoices::alternatives; the fastest route is the first option of every split. */
	std::vector<int> options;
	/**
	 * The route straight across what lies between the options: over the
	 * slowest place of the straight line from where they part to where they
	 * are past it. Not found when that line crosses something impassable.
	 */
	RouteResult through;
	/** The straight line crosses something impassable: what lies between cannot be run through. */
	bool through_blocked = false;
};

/** The route choices of a leg: the alternatives to its fastest route, and where they part from it. */
struct RouteChoices
{
	/** The best route of every other way, by time, the fastest first. */
	std::vector<RouteResult> alternatives;
	/** For every alternative, by how much what lies between it and the other way is slower than it, in s; infinite for what cannot be run. */
	std::vector<double> prominence;
	/** For every alternative, how wide what lies between it and the fastest route is across, in m; infinite where it is impassable. */
	std::vector<double> across_m;
	/** For every alternative, its time over its own stretch over that of the fastest route; NaN where it is not known. */
	std::vector<double> local_ratio;
	/** The places where the routes part, along the fastest route. */
	std::vector<RouteSplit> splits;
	/**
	 * Where the fastest route keeps away from the straight line of the leg
	 * and no split is: a feature which it goes around, with no other way
	 * beside it. Without options; through is the route straight across.
	 */
	std::vector<RouteSplit> detours;
};

/**
 * Searches routes on a terrain. Every passable pixel is a place; from a
 * pixel a runner goes to its 16 neighbours of the 16 headings.
 * The time of a step is its length times the base pace,
 * times 100 over the runnability of the pixels it touches, times the
 * factor of its gradient.
 */
class RouteSearch
{
public:
	/** The terrain must outlive the search. */
	RouteSearch(const RouteTerrain& terrain, const RouteSettings& settings, unsigned int scale_denominator);
	~RouteSearch();
	RouteSearch(const RouteSearch&) = delete;
	RouteSearch& operator=(const RouteSearch&) = delete;
	
	/** Gives the heights; they count when the settings use the elevation. */
	void setHeights(RouteHeights heights);
	/** Heights were given and the settings use them. */
	bool usesHeights() const;
	
	/**
	 * The size of the cells of the grid of the heights in m; 0 for none.
	 * With a size the slope factor of a step is the expected one of an
	 * edge of its heading, edgeSlopeFactor().
	 */
	void setGridCell(double cell_m);
	
	/**
	 * The fastest route. A place on an impassable pixel is taken to the
	 * nearest passable one within a few pixels. Not found when a place lies
	 * outside the terrain or no way leads from the one to the other.
	 */
	RouteResult fastest(const MapCoordF& from, const MapCoordF& to);
	
	/**
	 * The route which is led over via points: the fastest routes from the
	 * beginning over every via point, in their order, to the end, joined.
	 * Found when all of them are.
	 */
	RouteResult fastestVia(const MapCoordF& from, const std::vector<MapCoordF>& via, const MapCoordF& to);
	
	/**
	 * The route choices between two places. Every place within the reach of
	 * the leg has the time of the best route over it, from the times from
	 * the beginning and to the end. The routes are alike where they can be
	 * bent into each other over places which are no slower than they are;
	 * they are other ways where something lies between them which is
	 * slower by a margin than both and wide enough: an impassable feature,
	 * slow ground, a hill. Every such feature gives the best route around
	 * its other side, which takes at most a quarter longer than the fastest
	 * route, goes at least 45 m from it, takes at most twice as long over its
	 * own stretch, goes the fastest way near both ends and does not go out
	 * and back. Two lines across open ground are one way. At most count of
	 * them, by their time; the splits say where they part from the fastest
	 * route, and what the route straight across the feature takes.
	 * See the design notes, "Route analysis: route choices".
	 */
	RouteChoices choices(const MapCoordF& from, const MapCoordF& to, const RouteResult& fastest, int count);

	/** The alternatives of choices(). */
	std::vector<RouteResult> alternatives(const MapCoordF& from, const MapCoordF& to, const RouteResult& fastest, int count);
	
	/**
	 * The places of a route with the time at each from its beginning, in s:
	 * every pixel of a route which the search made, else its points by the
	 * time of the straight pieces between them; in both cases scaled to
	 * the time of the route.
	 */
	std::vector<std::pair<MapCoordF, double>> timesAlong(const RouteResult& route);
	
	/** The time of the straight line between two places as if nothing were impassable, in s: what a course costs without routes. */
	double straightTime(const MapCoordF& from, const MapCoordF& to) const;
	
	/**
	 * Along a straight piece of a marked route: its length, its time, which
	 * with heights is the flat time plus the correction of the climb times
	 * what the slope adds, and its climb.
	 */
	RouteResult followLine(const MapCoordF& from, const MapCoordF& to) const;
	
private:
	/** The search; with chain, the pixels of the route from the beginning. */
	RouteResult search(const MapCoordF& from, const MapCoordF& to, std::vector<std::size_t>* chain);
	/** The route along a chain of pixels from one place to another, with the time given. */
	RouteResult routeOf(const std::vector<std::size_t>& pixels, const MapCoordF& from, const MapCoordF& to, double time_s);

	struct Data;
	Data* d;
};


}  // namespace OpenOrienteering

#endif
