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


#include "route_search.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

namespace OpenOrienteering {

namespace {

/// The steps from a pixel: the 16 headings.
struct Step
{
	int dx;
	int dy;
	/** The pixels between the two ends which the step touches, as offsets; unused ones are (0, 0). */
	int mx[2];
	int my[2];
	int between;
	double length;
};

const Step steps[] = {
    { 1, 0, { 0, 0 }, { 0, 0 }, 0, 1.0 },   { -1, 0, { 0, 0 }, { 0, 0 }, 0, 1.0 },
    { 0, 1, { 0, 0 }, { 0, 0 }, 0, 1.0 },   { 0, -1, { 0, 0 }, { 0, 0 }, 0, 1.0 },
    { 1, 1, { 1, 0 }, { 0, 1 }, 2, 1.41421356 },    { -1, 1, { -1, 0 }, { 0, 1 }, 2, 1.41421356 },
    { 1, -1, { 1, 0 }, { 0, -1 }, 2, 1.41421356 },  { -1, -1, { -1, 0 }, { 0, -1 }, 2, 1.41421356 },
    { 2, 1, { 1, 1 }, { 0, 1 }, 2, 2.23606798 },    { -2, 1, { -1, -1 }, { 0, 1 }, 2, 2.23606798 },
    { 2, -1, { 1, 1 }, { 0, -1 }, 2, 2.23606798 },  { -2, -1, { -1, -1 }, { 0, -1 }, 2, 2.23606798 },
    { 1, 2, { 0, 1 }, { 1, 1 }, 2, 2.23606798 },    { -1, 2, { 0, -1 }, { 1, 1 }, 2, 2.23606798 },
    { 1, -2, { 0, 1 }, { -1, -1 }, 2, 2.23606798 }, { -1, -2, { 0, -1 }, { -1, -1 }, 2, 2.23606798 },
};

/// The smallest factor of a gradient: the heuristic of the search must not be larger than the truth.
constexpr double least_slope_factor = 0.85;

/// How far, in pixels, a place on an impassable pixel is taken to a passable one.
constexpr int snap_radius = 8;

/// Half the distance in m over which the slope of the terrain is taken.
constexpr double slope_half_distance_m = 5.0;

/// From this runnability on, as on roads, tracks and footpaths, running across a slope costs nothing extra.
constexpr int path_runnability = 93;

// the design notes, "Route analysis: route choices" (Proposed).
/** An alternative takes at most this times the time of the fastest route. */
constexpr double choice_slowest = 1.25;
/** What lies between two ways is slower than both by this share of the time of the fastest route... */
constexpr double choice_margin_share = 0.02;
/** ...and by at least this many s. */
constexpr double choice_margin_s = 2.0;
/** It is at least this wide in m, across between the two ways, and the two ways are this far apart somewhere. */
constexpr double choice_width_m = 15.0;
/** What lies between two ways is this wide across in m, where it is slower than the alternative by the margin; impassable ground always counts. */
constexpr double choice_across_m = 0.0;
/** Within this share of the straight length of the leg of an end, and at least this many m, a route goes the fastest way to it, within the margin. */
constexpr double choice_end_share = 0.15;
constexpr double choice_end_m = 50.0;
/** An alternative goes at least this far from the fastest route somewhere, in m: lines up the same open slope keep nearer. */
constexpr double choice_swing_m = 45.0;
/** Over its own stretch an alternative takes at most this times the time of the fastest route over the same stretch. */
constexpr double choice_local_slowest = 2.0;
/** A route keeps to another where it is nearer than this in m. */
constexpr double choice_near_m = 5.0;
/** When the options share less than this share of the leg, the whole route is the choice. */
constexpr double choice_whole_share = 0.2;

}  // namespace



double slopeFactor(double m)
{
	if (std::isnan(m))
		return 1.0;
	if (m > 0.0163)
		return 11.45 * m + (m < 0.31 ? std::pow(1.0 - m / 0.31, 2.55) : 0.0);
	if (m >= -0.0198)
		return 1.0;
	auto const a = -m;
	if (m >= -0.1598)
		return 0.998 - 3.225 * a + 18.07 * a * a;
	if (m >= -0.1976)
		return 1.0;
	if (m >= -0.2618)
		return 4.409 * a + 0.177;
	return 4.30 * a;
}


double sideSlopeFactor(double ux, double uy, double gx, double gy)
{
	// The nearest of the eight directions, counted from 0 to 7.
	auto const eighth = std::atan(1.0);
	auto const direction = [eighth](double x, double y) {
		return int(std::lround(std::atan2(y, x) / eighth)) & 7;
	};
	// Up and down are one, and so are left and right: 0, 45 or 90 degrees between the two.
	switch ((direction(ux, uy) - direction(gx, gy)) & 3)
	{
	case 0:
		return 0.0;
	case 2:
		return 1.0;
	default:
		return 0.35355339059327373;  // the cube of the sine of 45 degrees
	}
}

double sideSlopeExtra(double ux, double uy, double gx, double gy)
{
	auto const slope = std::hypot(gx, gy);
	if (!(slope > 0.0) || (ux == 0.0 && uy == 0.0))
		return 0.0;
	return 5.0 * slope * slope * slope * sideSlopeFactor(ux, uy, gx, gy);
}

double edgeSlopeFactor(double gx, double gy, double ux, double uy, double edge_m, double cell_m)
{
	if (!(cell_m > 0.0) || !(edge_m > 0.0))
		return slopeFactor(gx * ux + gy * uy);
	// The lines between columns and between rows which the edge crosses: the whole number or one more.
	auto const columns = edge_m * std::abs(ux) / cell_m;
	auto const rows = edge_m * std::abs(uy) / cell_m;
	auto const column_count = std::floor(columns);
	auto const row_count = std::floor(rows);
	auto const column_more = columns - column_count;
	auto const row_more = rows - row_count;
	// A crossing changes the height of the edge by a cell's step of the slope.
	auto const column_step = cell_m * gx * (ux < 0.0 ? -1.0 : 1.0);
	auto const row_step = cell_m * gy * (uy < 0.0 ? -1.0 : 1.0);
	auto factor = 0.0;
	for (int c = 0; c < 2; ++c)
	{
		auto const column_weight = c == 0 ? 1.0 - column_more : column_more;
		if (column_weight <= 0.0)
			continue;
		for (int r = 0; r < 2; ++r)
		{
			auto const row_weight = r == 0 ? 1.0 - row_more : row_more;
			if (row_weight <= 0.0)
				continue;
			auto const rise = (column_count + c) * column_step + (row_count + r) * row_step;
			factor += column_weight * row_weight * slopeFactor(rise / edge_m);
		}
	}
	return factor;
}



struct RouteSearch::Data
{
	const RouteTerrain& terrain;
	RouteSettings settings;
	/** The size of a pixel in m of the terrain. */
	double pixel_m;
	/** The pace in s per m. */
	double pace;
	RouteHeights heights;
	bool use_heights = false;
	/** The size of the cells of the grid of the heights in m; 0 for none. */
	double cell_m = 0.0;
	
	std::vector<float> cost;
	std::vector<qint32> parent;
	std::vector<float> height;
	std::vector<quint8> height_known;  ///< 0 not asked, 1 known, 2 not known
	std::vector<float> gradient_x;     ///< the slope of the terrain, per m to the east
	std::vector<float> gradient_y;     ///< per m to the south
	std::vector<quint8> gradient_known;  ///< 0 not asked, 1 known, 2 not known
	std::vector<std::size_t> touched;
	
	Data(const RouteTerrain& terrain, const RouteSettings& settings, unsigned int scale_denominator)
	: terrain(terrain)
	, settings(settings)
	, pixel_m(terrain.pixel * scale_denominator / 1000.0)
	, pace(settings.base_pace / 1000.0)
	{}
	
	std::size_t indexOf(int x, int y) const { return std::size_t(y) * std::size_t(terrain.width) + std::size_t(x); }
	bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < terrain.width && y < terrain.height; }
	bool passable(int x, int y) const
	{
		auto const i = indexOf(x, y);
		return !terrain.impassable[i] && terrain.runnability[i] > 0;
	}
	MapCoordF centre(int x, int y) const
	{
		return MapCoordF(terrain.area.left() + (x + 0.5) * terrain.pixel, terrain.area.top() + (y + 0.5) * terrain.pixel);
	}
	
	/// The height of a pixel; false where it is not known.
	bool heightOf(int x, int y, double& result)
	{
		auto const i = indexOf(x, y);
		if (height_known.empty())
		{
			height.assign(terrain.runnability.size(), 0.0f);
			height_known.assign(terrain.runnability.size(), 0);
		}
		if (height_known[i] == 0)
		{
			auto const value = heights(centre(x, y));
			height_known[i] = std::isnan(value) ? 2 : 1;
			height[i] = float(value);
		}
		result = height[i];
		return height_known[i] == 1;
	}
	
	/// The gradient of the heights at a pixel, over the slope distance; false where it is not known.
	bool gradientOf(int x, int y, double& gx, double& gy)
	{
		auto const i = indexOf(x, y);
		if (gradient_known.empty())
		{
			gradient_x.assign(terrain.runnability.size(), 0.0f);
			gradient_y.assign(terrain.runnability.size(), 0.0f);
			gradient_known.assign(terrain.runnability.size(), 0);
		}
		if (gradient_known[i] == 0)
		{
			auto const c = centre(x, y);
			auto const d = slope_half_distance_m / pixel_m * terrain.pixel;  // in mm of the map
			auto const east = heights(MapCoordF(c.x() + d, c.y()));
			auto const west = heights(MapCoordF(c.x() - d, c.y()));
			auto const south = heights(MapCoordF(c.x(), c.y() + d));
			auto const north = heights(MapCoordF(c.x(), c.y() - d));
			auto const known = !std::isnan(east) && !std::isnan(west) && !std::isnan(south) && !std::isnan(north);
			gradient_known[i] = known ? 1 : 2;
			if (known)
			{
				gradient_x[i] = float((east - west) / (2 * slope_half_distance_m));
				gradient_y[i] = float((south - north) / (2 * slope_half_distance_m));
			}
		}
		gx = gradient_x[i];
		gy = gradient_y[i];
		return gradient_known[i] == 1;
	}
	
	/// The extra time across the slope of a step, in s; the design notes, "Route analysis: the extra time across a slope".
	double sideSlopeTime(int x, int y, int nx, int ny, const Step& step)
	{
		auto const off_path = (terrain.runnability[indexOf(x, y)] < path_runnability ? 1 : 0)
		                      + (terrain.runnability[indexOf(nx, ny)] < path_runnability ? 1 : 0);
		if (off_path == 0)
			return 0.0;
		double ax, ay, bx, by;
		if (!gradientOf(x, y, ax, ay) || !gradientOf(nx, ny, bx, by))
			return 0.0;
		auto const gx = (ax + bx) / 2;
		auto const gy = (ay + by) / 2;
		return step.length * pixel_m * pace * sideSlopeExtra(step.dx, step.dy, gx, gy) * off_path / 2;
	}
	
	/// The time of a step from a pixel, in s; negative when the step cannot be made.
	double stepTime(int x, int y, const Step& step)
	{
		auto const nx = x + step.dx;
		auto const ny = y + step.dy;
		if (!inside(nx, ny) || !passable(nx, ny))
			return -1.0;
		auto slowness = 100.0 / terrain.runnability[indexOf(x, y)] + 100.0 / terrain.runnability[indexOf(nx, ny)];
		auto count = 2;
		for (int b = 0; b < step.between; ++b)
		{
			auto const bx = x + step.mx[b];
			auto const by = y + step.my[b];
			if (!passable(bx, by))
				return -1.0;
			// A diagonal step touches the two pixels beside it only at their corners: they bar it, and do not slow it.
			if (step.length > 2.0)
			{
				slowness += 100.0 / terrain.runnability[indexOf(bx, by)];
				++count;
			}
		}
		auto time = step.length * pixel_m * pace * slowness / count;
		if (use_heights)
		{
			double here;
			double there;
			double ax, ay, bx, by;
			if (cell_m > 0.0 && gradientOf(x, y, ax, ay) && gradientOf(nx, ny, bx, by))
			{
				// the design notes.
				auto const norm = std::hypot(double(step.dx), double(step.dy));
				time *= edgeSlopeFactor((ax + bx) / 2, (ay + by) / 2, step.dx / norm, step.dy / norm, 4 * step.length * pixel_m, cell_m);
			}
			else if (heightOf(x, y, here) && heightOf(nx, ny, there))
			{
				time *= slopeFactor((there - here) / (step.length * pixel_m));
			}
			time += sideSlopeTime(x, y, nx, ny, step);
		}
		return time;
	}

	/**
	 * The times over a window of the terrain from a pixel, or to it when
	 * backward, up to a bound in s; link is the next pixel towards it, as an
	 * index of the window, -1 for none.
	 */
	struct Field
	{
		int left = 0;
		int top = 0;
		int width = 0;
		int height = 0;
		std::vector<float> time;
		std::vector<qint32> link;

		std::size_t size() const { return std::size_t(width) * std::size_t(height); }
		bool contains(int x, int y) const { return x >= left && y >= top && x < left + width && y < top + height; }
		qint32 local(int x, int y) const { return qint32((y - top) * width + (x - left)); }
		int xOf(qint32 i) const { return left + i % width; }
		int yOf(qint32 i) const { return top + i / width; }
	};

	void timeField(Field& field, int sx, int sy, double bound, bool backward)
	{
		field.time.assign(field.size(), std::numeric_limits<float>::infinity());
		field.link.assign(field.size(), -1);
		using Entry = std::pair<float, qint32>;
		std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
		auto const start = field.local(sx, sy);
		field.time[std::size_t(start)] = 0.0f;
		open.push({ 0.0f, start });
		while (!open.empty())
		{
			auto const entry = open.top();
			open.pop();
			auto const i = entry.second;
			if (entry.first > field.time[std::size_t(i)])
				continue;
			if (entry.first > bound)
				break;
			auto const x = field.xOf(i);
			auto const y = field.yOf(i);
			for (auto const& step : steps)
			{
				// Backward, the step is made from the neighbour to this pixel.
				auto const nx = backward ? x - step.dx : x + step.dx;
				auto const ny = backward ? y - step.dy : y + step.dy;
				if (!field.contains(nx, ny))
					continue;
				if (backward && !passable(nx, ny))
					continue;
				auto const time = backward ? stepTime(nx, ny, step) : stepTime(x, y, step);
				if (time < 0.0)
					continue;
				auto const next = field.local(nx, ny);
				auto const cost = entry.first + float(time);
				if (cost < field.time[std::size_t(next)])
				{
					field.time[std::size_t(next)] = cost;
					field.link[std::size_t(next)] = i;
					open.push({ cost, next });
				}
			}
		}
	}

	/// The time of the step from one pixel of a chain to the next; 0 when it is no step.
	double chainStepTime(std::size_t from, std::size_t to)
	{
		auto const x = int(from % std::size_t(terrain.width));
		auto const y = int(from / std::size_t(terrain.width));
		auto const dx = int(to % std::size_t(terrain.width)) - x;
		auto const dy = int(to / std::size_t(terrain.width)) - y;
		auto const found = std::find_if(std::begin(steps), std::end(steps), [dx, dy](const Step& step) { return step.dx == dx && step.dy == dy; });
		return found != std::end(steps) ? std::max(0.0, stepTime(x, y, *found)) : 0.0;
	}
	
	/**
	 * The pixels of a route which search() made: between its ends, the
	 * centres of the pixels where it turns, and between them rows of one
	 * step. Empty when the points are not such a route.
	 */
	std::vector<std::size_t> chainOf(const std::vector<MapCoordF>& points) const
	{
		std::vector<std::size_t> chain;
		if (points.size() < 3)
			return chain;
		int px = 0;
		int py = 0;
		for (std::size_t p = 1; p + 1 < points.size(); ++p)
		{
			int x;
			int y;
			if (!pixelOf(points[p], x, y))
				return {};
			if (p == 1)
			{
				chain.push_back(indexOf(x, y));
			}
			else if (x != px || y != py)
			{
				auto const dx = x - px;
				auto const dy = y - py;
				auto const found = std::find_if(std::begin(steps), std::end(steps), [dx, dy](const Step& step) {
					return dx * step.dy == dy * step.dx && (dx == 0 || (dx > 0) == (step.dx > 0)) && (dy == 0 || (dy > 0) == (step.dy > 0))
					       && (step.dx != 0 ? dx % step.dx == 0 : dy % step.dy == 0);
				});
				if (found == std::end(steps))
					return {};
				auto const k = found->dx != 0 ? dx / found->dx : dy / found->dy;
				for (int i = 1; i <= k; ++i)
					chain.push_back(indexOf(px + i * found->dx, py + i * found->dy));
			}
			px = x;
			py = y;
		}
		return chain;
	}
	
	bool pixelOf(const MapCoordF& place, int& x, int& y) const
	{
		x = int(std::floor((place.x() - terrain.area.left()) / terrain.pixel));
		y = int(std::floor((place.y() - terrain.area.top()) / terrain.pixel));
		return inside(x, y);
	}
	
	/// Takes a pixel to the nearest passable one within the snap radius.
	bool snap(int& x, int& y) const
	{
		if (passable(x, y))
			return true;
		auto best = std::numeric_limits<int>::max();
		auto bx = x;
		auto by = y;
		for (int dy = -snap_radius; dy <= snap_radius; ++dy)
		{
			for (int dx = -snap_radius; dx <= snap_radius; ++dx)
			{
				auto const distance = dx * dx + dy * dy;
				if (distance < best && inside(x + dx, y + dy) && passable(x + dx, y + dy))
				{
					best = distance;
					bx = x + dx;
					by = y + dy;
				}
			}
		}
		if (best == std::numeric_limits<int>::max())
			return false;
		x = bx;
		y = by;
		return true;
	}
};



RouteSearch::RouteSearch(const RouteTerrain& terrain, const RouteSettings& settings, unsigned int scale_denominator)
: d(new Data(terrain, settings, scale_denominator))
{}

RouteSearch::~RouteSearch()
{
	delete d;
}


void RouteSearch::setHeights(RouteHeights heights)
{
	d->heights = std::move(heights);
	d->use_heights = d->settings.use_elevation && bool(d->heights);
	d->height.clear();
	d->height_known.clear();
	d->gradient_x.clear();
	d->gradient_y.clear();
	d->gradient_known.clear();
}


bool RouteSearch::usesHeights() const
{
	return d->use_heights;
}


RouteResult RouteSearch::followLine(const MapCoordF& from, const MapCoordF& to) const
{
	RouteResult result;
	result.found = true;
	result.points = { from, to };
	result.length_m = std::hypot(to.x() - from.x(), to.y() - from.y()) * d->pixel_m / d->terrain.pixel;
	auto const flat = straightTime(from, to);
	result.time_s = flat;
	if (!d->use_heights || result.length_m <= 0.0)
		return result;
	// the design notes.
	auto const pieces = std::max(1, int(std::ceil(result.length_m / d->pixel_m)));
	auto const piece_m = result.length_m / pieces;
	auto const ux = (to.x() - from.x()) / std::hypot(to.x() - from.x(), to.y() - from.y());
	auto const uy = (to.y() - from.y()) / std::hypot(to.x() - from.x(), to.y() - from.y());
	auto sloped = 0.0;
	auto climb = 0.0;
	for (int i = 0; i < pieces; ++i)
	{
		auto const a = MapCoordF(from.x() + (to.x() - from.x()) * i / pieces, from.y() + (to.y() - from.y()) * i / pieces);
		auto const b = MapCoordF(from.x() + (to.x() - from.x()) * (i + 1) / pieces, from.y() + (to.y() - from.y()) * (i + 1) / pieces);
		auto const piece_time = straightTime(a, b);
		auto const rise = d->heights(b) - d->heights(a);
		if (std::isnan(rise))
		{
			sloped += piece_time;
			continue;
		}
		if (rise > 0.0)
			climb += rise;
		auto const gradient = rise / piece_m;
		sloped += piece_time * edgeSlopeFactor(gradient * ux, gradient * uy, ux, uy, 4 * d->pixel_m, d->cell_m);
	}
	auto const correction = std::max(0.0, std::min(1.0, d->settings.climb_factor));
	result.time_s = flat + correction * (sloped - flat);
	result.climb_m = climb;
	return result;
}


void RouteSearch::setGridCell(double cell_m)
{
	d->cell_m = cell_m > 0.0 ? cell_m : 0.0;
}


double RouteSearch::straightTime(const MapCoordF& from, const MapCoordF& to) const
{
	auto const length_mm = std::hypot(to.x() - from.x(), to.y() - from.y());
	auto const steps_count = std::max(1, int(std::ceil(length_mm / d->terrain.pixel)));
	auto slowness = 0.0;
	for (int i = 0; i < steps_count; ++i)
	{
		auto const t = (i + 0.5) / steps_count;
		auto const runnability = d->terrain.runnabilityAt(MapCoordF(from.x() + (to.x() - from.x()) * t, from.y() + (to.y() - from.y()) * t));
		slowness += 100.0 / std::max(runnability, 1);
	}
	return length_mm * d->pixel_m / d->terrain.pixel * d->pace * slowness / steps_count;
}


RouteResult RouteSearch::fastest(const MapCoordF& from, const MapCoordF& to)
{
	return search(from, to, nullptr);
}


RouteResult RouteSearch::search(const MapCoordF& from, const MapCoordF& to, std::vector<std::size_t>* chain)
{
	RouteResult result;
	auto const& terrain = d->terrain;
	if (terrain.isEmpty())
		return result;
	auto sx = 0;
	auto sy = 0;
	auto gx = 0;
	auto gy = 0;
	if (!d->pixelOf(from, sx, sy) || !d->pixelOf(to, gx, gy) || !d->snap(sx, sy) || !d->snap(gx, gy))
		return result;
	
	auto const count = terrain.runnability.size();
	if (d->cost.size() != count)
	{
		d->cost.assign(count, std::numeric_limits<float>::infinity());
		d->parent.assign(count, -1);
	}
	for (auto const i : d->touched)
	{
		d->cost[i] = std::numeric_limits<float>::infinity();
		d->parent[i] = -1;
	}
	d->touched.clear();
	
	// The least time which is left from a pixel: the straight way at the full speed, downhill all along.
	auto const least = d->pixel_m * d->pace * (d->use_heights ? least_slope_factor : 1.0);
	auto const estimate = [gx, gy, least](int x, int y) { return float(std::hypot(double(gx - x), double(gy - y)) * least); };
	
	using Entry = std::pair<float, std::size_t>;
	std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
	auto const start = d->indexOf(sx, sy);
	auto const goal = d->indexOf(gx, gy);
	d->cost[start] = 0.0f;
	d->touched.push_back(start);
	open.push({ estimate(sx, sy), start });
	auto reached = false;
	while (!open.empty())
	{
		auto const entry = open.top();
		open.pop();
		auto const i = entry.second;
		auto const x = int(i % std::size_t(terrain.width));
		auto const y = int(i / std::size_t(terrain.width));
		// An entry which was overtaken by a faster way to its pixel.
		if (entry.first > d->cost[i] + estimate(x, y) + 1e-3f)
			continue;
		if (i == goal)
		{
			reached = true;
			break;
		}
		for (auto const& step : steps)
		{
			auto const time = d->stepTime(x, y, step);
			if (time < 0.0)
				continue;
			auto const next = d->indexOf(x + step.dx, y + step.dy);
			auto const cost = d->cost[i] + float(time);
			if (cost < d->cost[next])
			{
				if (d->parent[next] < 0 && next != start)
					d->touched.push_back(next);
				d->cost[next] = cost;
				d->parent[next] = qint32(i);
				open.push({ cost + estimate(x + step.dx, y + step.dy), next });
			}
		}
	}
	if (!reached)
		return result;
	
	// The route, from the goal back; pixels in a straight row are left out.
	std::vector<std::size_t> pixels;
	for (auto i = goal; ; i = std::size_t(d->parent[i]))
	{
		pixels.push_back(i);
		if (i == start)
			break;
	}
	std::reverse(begin(pixels), end(pixels));
	if (chain)
		*chain = pixels;
	return routeOf(pixels, from, to, d->cost[goal]);
}


RouteResult RouteSearch::routeOf(const std::vector<std::size_t>& pixels, const MapCoordF& from, const MapCoordF& to, double time_s)
{
	RouteResult result;
	auto const& terrain = d->terrain;
	auto const xOf = [&terrain](std::size_t i) { return int(i % std::size_t(terrain.width)); };
	auto const yOf = [&terrain](std::size_t i) { return int(i / std::size_t(terrain.width)); };
	result.found = true;
	result.time_s = time_s;
	result.points.push_back(from);
	for (std::size_t p = 0; p < pixels.size(); ++p)
	{
		auto const x = xOf(pixels[p]);
		auto const y = yOf(pixels[p]);
		if (p > 0)
		{
			auto const px = xOf(pixels[p - 1]);
			auto const py = yOf(pixels[p - 1]);
			result.length_m += std::hypot(double(x - px), double(y - py)) * d->pixel_m;
			if (d->use_heights)
			{
				double here;
				double before;
				if (d->heightOf(x, y, here) && d->heightOf(px, py, before) && here > before)
					result.climb_m += here - before;
			}
			if (p + 1 < pixels.size())
			{
				auto const nx = xOf(pixels[p + 1]);
				auto const ny = yOf(pixels[p + 1]);
				if ((x - px) * (ny - y) == (y - py) * (nx - x))
					continue;
			}
		}
		result.points.push_back(d->centre(x, y));
	}
	result.points.push_back(to);
	return result;
}


namespace {

/// The nearest place of a line of points to a place: its distance and how far along the line it lies, both in mm.
struct Nearest
{
	double distance = std::numeric_limits<double>::max();
	double along = 0.0;
	MapCoordF place;
};

Nearest nearestOnLine(const std::vector<MapCoordF>& points, const MapCoordF& place)
{
	Nearest best;
	auto along = 0.0;
	for (std::size_t i = 1; i < points.size(); ++i)
	{
		auto const ax = points[i - 1].x();
		auto const ay = points[i - 1].y();
		auto const dx = points[i].x() - ax;
		auto const dy = points[i].y() - ay;
		auto const length2 = dx * dx + dy * dy;
		auto t = length2 > 0.0 ? ((place.x() - ax) * dx + (place.y() - ay) * dy) / length2 : 0.0;
		t = std::max(0.0, std::min(1.0, t));
		auto const distance = std::hypot(place.x() - ax - t * dx, place.y() - ay - t * dy);
		auto const length = std::sqrt(length2);
		if (distance < best.distance)
		{
			best.distance = distance;
			best.along = along + t * length;
			best.place = MapCoordF(ax + t * dx, ay + t * dy);
		}
		along += length;
	}
	return best;
}

double lineLength(const std::vector<MapCoordF>& points)
{
	auto length = 0.0;
	for (std::size_t i = 1; i < points.size(); ++i)
		length += std::hypot(points[i].x() - points[i - 1].x(), points[i].y() - points[i - 1].y());
	return length;
}

/// The place at a length along a line of points, in mm.
MapCoordF placeAlong(const std::vector<MapCoordF>& points, double along)
{
	for (std::size_t i = 1; i < points.size(); ++i)
	{
		auto const length = std::hypot(points[i].x() - points[i - 1].x(), points[i].y() - points[i - 1].y());
		if (along <= length && length > 0.0)
		{
			auto const t = along / length;
			return MapCoordF(points[i - 1].x() + t * (points[i].x() - points[i - 1].x()), points[i - 1].y() + t * (points[i].y() - points[i - 1].y()));
		}
		along -= length;
	}
	return points.back();
}

/// The places of a line of points, every step mm.
std::vector<MapCoordF> samplesOf(const std::vector<MapCoordF>& points, double step)
{
	std::vector<MapCoordF> samples;
	if (points.empty())
		return samples;
	samples.push_back(points.front());
	for (std::size_t i = 1; i < points.size(); ++i)
	{
		auto const length = std::hypot(points[i].x() - points[i - 1].x(), points[i].y() - points[i - 1].y());
		auto const pieces = std::max(1, int(std::ceil(length / step)));
		for (int p = 1; p <= pieces; ++p)
		{
			auto const t = double(p) / pieces;
			samples.emplace_back(points[i - 1].x() + t * (points[i].x() - points[i - 1].x()), points[i - 1].y() + t * (points[i].y() - points[i - 1].y()));
		}
	}
	return samples;
}

/// How far a line of points goes from another at most, in mm.
double farthestFrom(const std::vector<MapCoordF>& samples, const std::vector<MapCoordF>& other)
{
	auto farthest = 0.0;
	for (auto const& place : samples)
		farthest = std::max(farthest, nearestOnLine(other, place).distance);
	return farthest;
}

/// Where a route goes its own way beside another.
struct Run
{
	/** Where it leaves the other, in mm along the other. */
	double from;
	/** Where it is past what lies between them, in mm along the other. */
	double to;
	/** Where something lies between them, in mm along the other. */
	double core_from;
	double core_to;
	int option;
	/** From where it leaves the other to where it is past what lies between them, along itself, in mm. */
	double own_from;
	double own_to;
	/** Its place farthest from the other. */
	MapCoordF farthest;
	/** The most which lies between them across, Separated, in mm. */
	double across;
	/** From where it leaves the other to where it meets it again, or comes nearest before the next stretch, in mm along the other. */
	double whole_from;
	double whole_to;
};

/**
 * How much lies between two places which keeps two routes apart there:
 * the length of the slower ground on the straight line between them, in mm
 * of the map; infinite where it crosses something impassable, 0 for nothing.
 */
using Separated = std::function<double(const MapCoordF&, const MapCoordF&)>;

/**
 * The stretches over which a route keeps away from another by more than
 * near, somewhere by wide, with something between them, which is somewhere
 * wide across too (or impassable). Where nothing lies
 * between them, between two places where something does, the two are
 * stretches of their own, cut where the routes come nearest.
 */
std::vector<Run> runsBeside(const std::vector<MapCoordF>& samples, const std::vector<MapCoordF>& other, double near, double wide, double across_least, int option, const Separated& separated)
{
	std::vector<Run> runs;
	std::vector<Nearest> nearest;
	std::vector<double> own;
	nearest.reserve(samples.size());
	own.reserve(samples.size());
	for (std::size_t k = 0; k < samples.size(); ++k)
	{
		nearest.push_back(nearestOnLine(other, samples[k]));
		own.push_back(k == 0 ? 0.0 : own.back() + std::hypot(samples[k].x() - samples[k - 1].x(), samples[k].y() - samples[k - 1].y()));
	}
	std::size_t i = 0;
	while (i < nearest.size())
	{
		if (nearest[i].distance <= near)
		{
			++i;
			continue;
		}
		auto const first = i;
		while (i < nearest.size() && nearest[i].distance > near)
			++i;
		auto const parting = first > 0 ? first - 1 : first;
		auto const meeting = i < nearest.size() ? i : nearest.size() - 1;
		// The stretches with something between, and the places where the routes come nearest between two of them.
		struct Lobe { std::size_t first; std::size_t last; double across; };
		std::vector<Lobe> lobes;
		for (auto k = first; k < i; ++k)
		{
			auto const across = separated(samples[k], nearest[k].place);
			if (!(across > 0.0))
				continue;
			if (!lobes.empty() && lobes.back().last + 1 == k)
			{
				lobes.back().last = k;
				lobes.back().across = std::max(lobes.back().across, across);
			}
			else
			{
				lobes.push_back({ k, k, across });
			}
		}
		auto begin = parting;
		for (std::size_t l = 0; l < lobes.size(); ++l)
		{
			auto end = lobes[l].last + 1 < i ? lobes[l].last + 1 : meeting;
			auto whole_end = meeting;
			auto next_begin = end;
			if (l + 1 < lobes.size())
			{
				auto pinch = lobes[l].last + 1;
				for (auto k = pinch; k < lobes[l + 1].first; ++k)
				{
					if (nearest[k].distance < nearest[pinch].distance)
						pinch = k;
				}
				end = std::min(end, pinch);
				whole_end = pinch;
				next_begin = pinch;
			}
			auto far_k = lobes[l].first;
			for (auto k = lobes[l].first; k <= lobes[l].last; ++k)
			{
				if (nearest[k].distance > nearest[far_k].distance)
					far_k = k;
			}
			// A stretch which leaves the other and comes back to the same place of it is no split: a loop at a turn.
			if (nearest[far_k].distance >= wide && lobes[l].across >= across_least && std::abs(nearest[end].along - nearest[begin].along) >= near)
			{
				Run run;
				run.from = nearest[begin].along;
				run.to = nearest[end].along;
				run.core_from = nearest[lobes[l].first].along;
				run.core_to = nearest[lobes[l].last].along;
				if (run.from > run.to)
					std::swap(run.from, run.to);
				if (run.core_from > run.core_to)
					std::swap(run.core_from, run.core_to);
				run.option = option;
				run.own_from = own[begin];
				run.own_to = own[end];
				run.farthest = samples[far_k];
				run.across = lobes[l].across;
				run.whole_from = std::min(nearest[begin].along, nearest[whole_end].along);
				run.whole_to = std::max(nearest[begin].along, nearest[whole_end].along);
				runs.push_back(run);
			}
			begin = next_begin;
		}
	}
	return runs;
}

/// The parts of the plane over the time of the routes; the design notes, "Route analysis: route choices".
struct Components
{
	std::vector<qint32> parent;
	std::vector<float> peak;
	std::vector<qint32> size;
	std::vector<qint32> left, top, right, bottom;
	std::vector<quint8> hard;

	explicit Components(std::size_t count)
	: parent(count, -1), peak(count, 0.0f), size(count, 0)
	, left(count, 0), top(count, 0), right(count, 0), bottom(count, 0), hard(count, 0)
	{}

	qint32 root(qint32 i)
	{
		auto r = i;
		while (parent[std::size_t(r)] != r)
			r = parent[std::size_t(r)];
		while (parent[std::size_t(i)] != r)
		{
			auto const next = parent[std::size_t(i)];
			parent[std::size_t(i)] = r;
			i = next;
		}
		return r;
	}

	void make(qint32 i, float level, int x, int y, bool is_hard)
	{
		auto const k = std::size_t(i);
		parent[k] = i;
		peak[k] = level;
		size[k] = 1;
		left[k] = right[k] = x;
		top[k] = bottom[k] = y;
		hard[k] = is_hard ? 1 : 0;
	}

	/// The elder of two roots: the outside, the higher peak, the larger part.
	bool elder(qint32 a, qint32 b, qint32 outside) const
	{
		if (a == outside || b == outside)
			return a == outside;
		auto const pa = peak[std::size_t(a)];
		auto const pb = peak[std::size_t(b)];
		if (pa != pb)
			return pa > pb;
		return size[std::size_t(a)] >= size[std::size_t(b)];
	}

	/// Joins the younger root into the elder one.
	void join(qint32 elder_root, qint32 younger)
	{
		auto const e = std::size_t(elder_root);
		auto const y = std::size_t(younger);
		parent[y] = elder_root;
		size[e] += size[y];
		left[e] = std::min(left[e], left[y]);
		top[e] = std::min(top[e], top[y]);
		right[e] = std::max(right[e], right[y]);
		bottom[e] = std::max(bottom[e], bottom[y]);
		hard[e] = hard[e] | hard[y];
	}
};

/// A place where two parts of the slow ground meet: the best route over it goes between them.
struct Saddle
{
	qint32 pixel;      ///< in the window
	float level;       ///< the extra time of the route over it, in s
	float prominence;  ///< by how much what it goes around is slower, in s; infinite for what cannot be run
};

}  // namespace


RouteChoices RouteSearch::choices(const MapCoordF& from, const MapCoordF& to, const RouteResult& fastest, int count)
{
	RouteChoices result;
	auto const& terrain = d->terrain;
	if (!fastest.found || fastest.points.size() < 2 || count <= 0 || terrain.isEmpty() || !(fastest.time_s > 0.0))
		return result;
	auto sx = 0;
	auto sy = 0;
	auto gx = 0;
	auto gy = 0;
	if (!d->pixelOf(from, sx, sy) || !d->pixelOf(to, gx, gy) || !d->snap(sx, sy) || !d->snap(gx, gy))
		return result;

	// The window: every place whose route can take at most choice_slowest times the fastest one, and the margin more, so that what lies just beyond the alternatives has its time.
	auto const bound = (choice_slowest * fastest.time_s + std::max(choice_margin_s, choice_margin_share * fastest.time_s)) * 1.001;
	auto const least = d->pixel_m * d->pace * (d->use_heights ? least_slope_factor : 1.0);  // s per pixel
	auto const straight = std::hypot(double(gx - sx), double(gy - sy));
	auto const reach = int(std::ceil(std::max(0.0, bound / least - straight) / 2.0)) + 2;
	Data::Field forward;
	forward.left = std::max(0, std::min(sx, gx) - reach);
	forward.top = std::max(0, std::min(sy, gy) - reach);
	forward.width = std::min(terrain.width, std::max(sx, gx) + reach + 1) - forward.left;
	forward.height = std::min(terrain.height, std::max(sy, gy) + reach + 1) - forward.top;
	auto backward = forward;
	d->timeField(forward, sx, sy, bound, false);
	d->timeField(backward, gx, gy, bound, true);
	auto const goal = forward.local(gx, gy);
	auto const best = double(forward.time[std::size_t(goal)]);
	if (!std::isfinite(best))
		return result;
	auto const slack = (choice_slowest - 1.0) * best;
	auto const margin = std::max(choice_margin_s, choice_margin_share * best);
	auto const width_px = choice_width_m / d->pixel_m;

	// The extra time of the best route over every place, where it is within the slack and the margin; the low ground is within the slack.
	auto const n = forward.size();
	auto const outside = qint32(n);
	std::vector<float> extra(n, std::numeric_limits<float>::infinity());
	std::vector<quint8> is_low(n, 0);
	std::vector<qint32> low;
	for (std::size_t i = 0; i < n; ++i)
	{
		auto const total = double(forward.time[i]) + double(backward.time[i]);
		if (total - best <= slack + margin)
			extra[i] = float(std::max(0.0, total - best));
		if (total - best <= slack)
		{
			is_low[i] = 1;
			low.push_back(qint32(i));
		}
	}

	// The fastest route lies lowest, without gaps: every feature beside it ends at the way around its other side.
	auto const below = -1.0f;
	for (std::size_t p = 1; p < fastest.points.size(); ++p)
	{
		auto const& a = fastest.points[p - 1];
		auto const& b = fastest.points[p];
		auto const pieces = std::max(1, int(std::ceil(std::hypot(b.x() - a.x(), b.y() - a.y()) / terrain.pixel * 4)));
		auto last = qint32(-1);
		for (int k = 0; k <= pieces; ++k)
		{
			auto const t = double(k) / pieces;
			int x;
			int y;
			if (!d->pixelOf(MapCoordF(a.x() + t * (b.x() - a.x()), a.y() + t * (b.y() - a.y())), x, y) || !forward.contains(x, y))
				continue;
			auto const i = forward.local(x, y);
			// Corner to corner, the pixel beside closes the gap.
			if (last >= 0 && forward.xOf(last) != x && forward.yOf(last) != y)
			{
				auto const j = std::size_t(forward.local(x, forward.yOf(last)));
				if (is_low[j])
					extra[j] = below;
			}
			if (is_low[std::size_t(i)])
				extra[std::size_t(i)] = below;
			last = i;
		}
	}
	
	// The slow ground: what is not within the slack, the parts of which are joined first, with the outside of the window.
	Components parts(n + 1);
	parts.make(outside, std::numeric_limits<float>::infinity(), 0, 0, true);
	auto const border = [&forward](int x, int y) {
		return x == forward.left || y == forward.top || x == forward.left + forward.width - 1 || y == forward.top + forward.height - 1;
	};
	auto const hardAt = [this](int x, int y) { return !d->passable(x, y); };
	for (std::size_t i = 0; i < n; ++i)
	{
		if (is_low[i])
			continue;
		auto const x = forward.xOf(qint32(i));
		auto const y = forward.yOf(qint32(i));
		parts.make(qint32(i), extra[i], x, y, hardAt(x, y));
	}
	auto const unite = [&parts, outside](qint32 a, qint32 b) {
		auto ra = parts.root(a);
		auto rb = parts.root(b);
		if (ra == rb)
			return;
		if (!parts.elder(ra, rb, outside))
			std::swap(ra, rb);
		parts.join(ra, rb);
	};
	for (std::size_t i = 0; i < n; ++i)
	{
		if (is_low[i])
			continue;
		auto const x = forward.xOf(qint32(i));
		auto const y = forward.yOf(qint32(i));
		if (border(x, y))
			unite(outside, qint32(i));
		// Side by side always; corner to corner where both are impassable, as no step passes between such two.
		static const int neighbours[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { -1, 1 } };
		for (auto const& o : neighbours)
		{
			auto const nx = x + o[0];
			auto const ny = y + o[1];
			if (!forward.contains(nx, ny))
				continue;
			auto const j = std::size_t(forward.local(nx, ny));
			if (is_low[j])
				continue;
			if (o[0] != 0 && o[1] != 0 && !(hardAt(x, y) && hardAt(nx, ny)))
				continue;
			unite(qint32(i), qint32(j));
		}
	}

	// The places within the slack from the slowest to the fastest: where one joins parts, the younger part ends there.
	std::sort(low.begin(), low.end(), [&extra](qint32 a, qint32 b) {
		return extra[std::size_t(a)] > extra[std::size_t(b)] || (extra[std::size_t(a)] == extra[std::size_t(b)] && a < b);
	});
	std::vector<Saddle> saddles;
	std::vector<quint8> active(n, 0);
	for (std::size_t i = 0; i < n; ++i)
		active[i] = is_low[i] ? 0 : 1;
	for (auto const i : low)
	{
		auto const x = forward.xOf(i);
		auto const y = forward.yOf(i);
		auto const level = extra[std::size_t(i)];
		qint32 roots[5];
		int count_roots = 0;
		auto const add = [&roots, &count_roots](qint32 r) {
			if (std::find(roots, roots + count_roots, r) == roots + count_roots)
				roots[count_roots++] = r;
		};
		if (border(x, y))
			add(outside);
		static const int sides[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
		for (auto const& o : sides)
		{
			auto const nx = x + o[0];
			auto const ny = y + o[1];
			if (forward.contains(nx, ny) && active[std::size_t(forward.local(nx, ny))])
				add(parts.root(forward.local(nx, ny)));
		}
		parts.make(i, level, x, y, false);
		active[std::size_t(i)] = 1;
		if (count_roots == 0)
			continue;
		// The eldest first.
		for (int r = 1; r < count_roots; ++r)
		{
			if (parts.elder(roots[r], roots[0], outside))
				std::swap(roots[0], roots[r]);
		}
		auto const eldest = roots[0];
		for (int r = 1; r < count_roots; ++r)
		{
			auto const younger = roots[r];
			auto const k = std::size_t(younger);
			auto const wide = std::hypot(double(parts.right[k] - parts.left[k] + 1), double(parts.bottom[k] - parts.top[k] + 1));
			if (level >= 0.0f && double(parts.peak[k]) - level >= margin && wide >= width_px)
				saddles.push_back({ i, level, parts.peak[k] - level });
			parts.join(eldest, younger);
		}
		parts.join(eldest, i);
	}

	// The best route over every saddle, the fastest first; one which keeps to a route which is kept already is the same way.
	std::sort(saddles.begin(), saddles.end(), [](const Saddle& a, const Saddle& b) { return a.level < b.level || (a.level == b.level && a.pixel < b.pixel); });
	auto const width_mm = choice_width_m / d->pixel_m * terrain.pixel;
	auto const near_mm = choice_near_m / d->pixel_m * terrain.pixel;
	auto const across_mm = choice_across_m / d->pixel_m * terrain.pixel;
	auto const step_mm = terrain.pixel;
	auto const global = [&forward, &terrain](qint32 i) {
		return std::size_t(forward.yOf(i)) * std::size_t(terrain.width) + std::size_t(forward.xOf(i));
	};
	// Something lies between two places where a pixel on the line between them is slower than a level by the margin, or impassable.
	auto const slowerBetween = [this, &forward, &extra, margin](const MapCoordF& a, const MapCoordF& b, double level) {
		auto const length = std::hypot(b.x() - a.x(), b.y() - a.y());
		auto const pieces = std::max(1, int(std::ceil(length / d->terrain.pixel * 2)));
		auto slower = 0.0;
		for (int k = 1; k < pieces; ++k)
		{
			auto const t = double(k) / pieces;
			int x;
			int y;
			if (!d->pixelOf(MapCoordF(a.x() + t * (b.x() - a.x()), a.y() + t * (b.y() - a.y())), x, y) || !forward.contains(x, y) || !d->passable(x, y))
				return std::numeric_limits<double>::infinity();
			if (!(double(extra[std::size_t(forward.local(x, y))]) <= level + margin))
				slower += length / pieces;
		}
		return slower;
	};
	
	// The pixels of the fastest route, and the time to each of them along it.
	auto const fastest_chain = d->chainOf(fastest.points);
	std::vector<double> fastest_time(fastest_chain.size(), 0.0);
	std::vector<double> fastest_along(fastest_chain.size(), 0.0);
	for (std::size_t k = 1; k < fastest_chain.size(); ++k)
	{
		fastest_time[k] = fastest_time[k - 1] + d->chainStepTime(fastest_chain[k - 1], fastest_chain[k]);
		auto const a = d->centre(int(fastest_chain[k - 1] % std::size_t(terrain.width)), int(fastest_chain[k - 1] / std::size_t(terrain.width)));
		auto const b = d->centre(int(fastest_chain[k] % std::size_t(terrain.width)), int(fastest_chain[k] / std::size_t(terrain.width)));
		fastest_along[k] = fastest_along[k - 1] + std::hypot(b.x() - a.x(), b.y() - a.y());
	}
	auto const fastest_offset = fastest_chain.empty() ? 0.0 : std::hypot(fastest.points[1].x() - from.x(), fastest.points[1].y() - from.y());
	/// The pixel of the fastest route at a length along it, in mm.
	auto const chainIndexAt = [&fastest_along, fastest_offset](double along) {
		auto const it = std::lower_bound(fastest_along.begin(), fastest_along.end(), along - fastest_offset);
		return std::size_t(std::min<std::ptrdiff_t>(it - fastest_along.begin(), std::ptrdiff_t(fastest_along.size()) - 1));
	};
	
	std::vector<std::vector<MapCoordF>> kept_samples = { samplesOf(fastest.points, step_mm) };
	std::vector<const std::vector<MapCoordF>*> kept_points = { &fastest.points };
	// The pointers stay valid: no more alternatives than count are kept.
	result.alternatives.reserve(std::size_t(count));
	for (auto const& saddle : saddles)
	{
		if (int(result.alternatives.size()) >= count)
			break;
		// The best route over the saddle.
		std::vector<std::size_t> pixels;
		for (auto i = saddle.pixel; i >= 0; i = forward.link[std::size_t(i)])
			pixels.push_back(global(i));
		std::reverse(pixels.begin(), pixels.end());
		for (auto i = backward.link[std::size_t(saddle.pixel)]; i >= 0; i = backward.link[std::size_t(i)])
			pixels.push_back(global(i));
		auto const time = double(forward.time[std::size_t(saddle.pixel)]) + double(backward.time[std::size_t(saddle.pixel)]);
		auto route = routeOf(pixels, from, to, time);
		// It goes its own way around the feature of the saddle; elsewhere it may go its own way where the fastest route is as good.
		auto const level = time - best;
		auto const separated = [&slowerBetween, level](const MapCoordF& p, const MapCoordF& q) { return slowerBetween(p, q, level); };
		auto const saddle_place = d->centre(forward.xOf(saddle.pixel), forward.yOf(saddle.pixel));
		auto const samples = samplesOf(route.points, step_mm);
		auto saddle_own = 0.0;
		{
			auto own = 0.0;
			auto nearest_saddle = std::numeric_limits<double>::max();
			for (std::size_t k = 0; k < samples.size(); ++k)
			{
				if (k > 0)
					own += std::hypot(samples[k].x() - samples[k - 1].x(), samples[k].y() - samples[k - 1].y());
				auto const distance = std::hypot(samples[k].x() - saddle_place.x(), samples[k].y() - saddle_place.y());
				if (distance < nearest_saddle)
				{
					nearest_saddle = distance;
					saddle_own = own;
				}
			}
		}
		auto const runs = runsBeside(samples, fastest.points, near_mm, width_mm, across_mm, 0, separated);
		if (std::none_of(runs.begin(), runs.end(), [saddle_own](const Run& r) { return r.own_from <= saddle_own && saddle_own <= r.own_to; }))
			continue;
		// Where it goes its own way in more than one stretch, every stretch is a way of its own, along the fastest route elsewhere.
		struct Candidate { RouteResult route; double across; double local; };
		std::vector<Candidate> candidates;
		if (fastest_chain.empty())
		{
			auto across = 0.0;
			for (auto const& run : runs)
				across = std::max(across, run.across);
			candidates.push_back({ std::move(route), across, std::numeric_limits<double>::quiet_NaN() });
		}
		if (candidates.empty())
		{
			for (auto const& run : runs)
			{
				auto const over_saddle = run.own_from <= saddle_own && saddle_own <= run.own_to;
				auto const via = over_saddle ? d->centre(forward.xOf(saddle.pixel), forward.yOf(saddle.pixel)) : run.farthest;
				auto const a = chainIndexAt(run.whole_from);
				auto const b = chainIndexAt(run.whole_to);
				if (a >= b)
					continue;
				auto const pa = d->centre(int(fastest_chain[a] % std::size_t(terrain.width)), int(fastest_chain[a] / std::size_t(terrain.width)));
				auto const pb = d->centre(int(fastest_chain[b] % std::size_t(terrain.width)), int(fastest_chain[b] / std::size_t(terrain.width)));
				std::vector<std::size_t> first;
				std::vector<std::size_t> second;
				auto const one = search(pa, via, &first);
				auto const two = search(via, pb, &second);
				if (!one.found || !two.found || first.empty() || second.empty())
					continue;
				// Along the fastest route to where the stretch begins, over its place, and along it again from where the stretch ends.
				std::vector<std::size_t> spliced(fastest_chain.begin(), fastest_chain.begin() + std::ptrdiff_t(a));
				spliced.insert(spliced.end(), first.begin(), first.end());
				spliced.insert(spliced.end(), second.begin() + 1, second.end());
				spliced.insert(spliced.end(), fastest_chain.begin() + std::ptrdiff_t(b) + 1, fastest_chain.end());
				// Over its own stretch it is a way a runner would weigh: not a loop around a bush beside a road.
				if (one.time_s + two.time_s > choice_local_slowest * (fastest_time[b] - fastest_time[a]))
					continue;
				auto const spliced_time = fastest_time[a] + one.time_s + two.time_s + (fastest_time.back() - fastest_time[b]);
				candidates.push_back({ routeOf(spliced, from, to, spliced_time), run.across, (one.time_s + two.time_s) / std::max(1e-3, fastest_time[b] - fastest_time[a]) });
			}
		}
		for (auto& entry : candidates)
		{
			auto& candidate = entry.route;
			if (int(result.alternatives.size()) >= count)
				break;
			if (candidate.time_s > choice_slowest * best)
				continue;
			// Near its ends a route goes the fastest way: it does not run past the control and come back to it from behind, or circle back by the start.
			{
				// Near: within a share of the straight length of the leg of an end, and at least so many m.
				auto const end_mm = std::max(choice_end_m / d->pixel_m * terrain.pixel, choice_end_share * std::hypot(to.x() - from.x(), to.y() - from.y()));
				auto wasteful = false;
				for (auto const& entry : timesAlong(candidate))
				{
					int px;
					int py;
					if (!d->pixelOf(entry.first, px, py) || !forward.contains(px, py))
						continue;
					auto const k = std::size_t(forward.local(px, py));
					auto const to_end = double(backward.time[k]);
					auto const from_start = double(forward.time[k]);
					auto const near_end = std::hypot(entry.first.x() - to.x(), entry.first.y() - to.y()) <= end_mm;
					auto const near_start = std::hypot(entry.first.x() - from.x(), entry.first.y() - from.y()) <= end_mm;
					if ((near_end && candidate.time_s - entry.second > to_end + margin)
					    || (near_start && entry.second > from_start + margin))
					{
						wasteful = true;
						break;
					}
				}
				if (wasteful)
					continue;
			}
			// A route which goes out at least the width from a place and comes back to it is an out-and-back, as to a pocket by a fence: no route.
			{
				auto const along = timesAlong(candidate);
				auto back = false;
				for (std::size_t x = 0; x < along.size() && !back; ++x)
				{
					auto farthest = 0.0;
					for (std::size_t y = x + 1; y < along.size(); ++y)
					{
						auto const distance = std::hypot(along[y].first.x() - along[x].first.x(), along[y].first.y() - along[x].first.y());
						farthest = std::max(farthest, distance);
						if (farthest >= width_mm && distance < near_mm)
						{
							back = true;
							break;
						}
					}
				}
				if (back)
					continue;
			}
			auto const candidate_samples = samplesOf(candidate.points, step_mm);
			if (farthestFrom(candidate_samples, fastest.points) < choice_swing_m / d->pixel_m * terrain.pixel)
				continue;
			auto other_way = true;
			for (std::size_t k = 0; k < kept_points.size() && other_way; ++k)
				other_way = std::max(farthestFrom(candidate_samples, *kept_points[k]), farthestFrom(kept_samples[k], candidate.points)) >= width_mm;
			if (!other_way)
				continue;
			result.alternatives.push_back(std::move(candidate));
			result.prominence.push_back(double(saddle.prominence));
			result.across_m.push_back(std::isfinite(entry.across) ? entry.across * d->pixel_m / terrain.pixel : entry.across);
			result.local_ratio.push_back(entry.local);
			kept_samples.push_back(candidate_samples);
			kept_points.push_back(&result.alternatives.back().points);
		}
	}
	{
		std::vector<std::size_t> order(result.alternatives.size());
		for (std::size_t k = 0; k < order.size(); ++k)
			order[k] = k;
		std::stable_sort(order.begin(), order.end(), [&result](std::size_t a, std::size_t b) { return result.alternatives[a].time_s < result.alternatives[b].time_s; });
		std::vector<RouteResult> alternatives;
		std::vector<double> prominence;
		std::vector<double> across;
		std::vector<double> local;
		for (auto const k : order)
		{
			alternatives.push_back(std::move(result.alternatives[k]));
			prominence.push_back(result.prominence[k]);
			across.push_back(result.across_m[k]);
			local.push_back(result.local_ratio[k]);
		}
		result.alternatives = std::move(alternatives);
		result.prominence = std::move(prominence);
		result.across_m = std::move(across);
		result.local_ratio = std::move(local);
	}

	// Straight across: over the slowest place of the straight line from one place to another, unless it is impassable.
	auto const straightAcross = [this, &forward, &extra, &from, &to](RouteSplit& split, const MapCoordF& a, const MapCoordF& b) {
		auto const pieces = std::max(1, int(std::ceil(std::hypot(b.x() - a.x(), b.y() - a.y()) / d->terrain.pixel * 2)));
		// Where the line is slowest over a stretch, the middle of the stretch.
		std::vector<std::pair<MapCoordF, double>> line;
		for (int k = 1; k < pieces; ++k)
		{
			auto const t = double(k) / pieces;
			auto const here = MapCoordF(a.x() + t * (b.x() - a.x()), a.y() + t * (b.y() - a.y()));
			int x;
			int y;
			if (!d->pixelOf(here, x, y))
				continue;
			if (!d->passable(x, y))
			{
				split.through_blocked = true;
				return;
			}
			line.emplace_back(here, forward.contains(x, y) ? double(extra[std::size_t(forward.local(x, y))]) : std::numeric_limits<double>::infinity());
		}
		auto place = MapCoordF((a.x() + b.x()) / 2, (a.y() + b.y()) / 2);
		if (!line.empty())
		{
			auto const slowest = std::max_element(line.begin(), line.end(), [](const auto& p, const auto& q) { return p.second < q.second; })->second;
			auto const first = std::find_if(line.begin(), line.end(), [slowest](const auto& p) { return p.second == slowest; });
			auto const last = std::find_if(first, line.end(), [slowest](const auto& p) { return p.second != slowest; });
			place = (first + (last - first) / 2)->first;
		}
		split.through = fastestVia(from, { place }, to);
	};
	
	// The splits: the stretches beside the fastest route, joined where they overlap.
	std::vector<Run> runs;
	for (std::size_t a = 0; a < result.alternatives.size(); ++a)
	{
		auto const level = result.alternatives[a].time_s - best;
		auto const separated = [&slowerBetween, level](const MapCoordF& p, const MapCoordF& q) { return slowerBetween(p, q, level); };
		auto const these = runsBeside(samplesOf(result.alternatives[a].points, step_mm), fastest.points, near_mm, width_mm, across_mm, int(a), separated);
		runs.insert(runs.end(), these.begin(), these.end());
	}
	std::sort(runs.begin(), runs.end(), [](const Run& a, const Run& b) { return a.core_from < b.core_from; });
	auto const length_mm = lineLength(fastest.points);
	auto const to_m = d->pixel_m / terrain.pixel;
	// The stretches of the splits along the fastest route, and the cores, which do not overlap.
	std::vector<std::pair<double, double>> spans;
	std::vector<double> core_ends;
	for (auto const& run : runs)
	{
		if (core_ends.empty() || run.core_from > core_ends.back())
		{
			spans.emplace_back(run.from, run.to);
			core_ends.push_back(run.core_to);
			result.splits.emplace_back();
		}
		else
		{
			spans.back().first = std::min(spans.back().first, run.from);
			spans.back().second = std::max(spans.back().second, run.to);
			core_ends.back() = std::max(core_ends.back(), run.core_to);
		}
		auto& options = result.splits.back().options;
		if (std::find(options.begin(), options.end(), run.option) == options.end())
			options.push_back(run.option);
	}
	for (std::size_t s = 0; s < result.splits.size(); ++s)
	{
		auto& split = result.splits[s];
		std::sort(split.options.begin(), split.options.end());
		split.from_m = spans[s].first * to_m;
		split.to_m = spans[s].second * to_m;
		split.whole = spans[s].first + (length_mm - spans[s].second) < choice_whole_share * length_mm;
		straightAcross(split, placeAlong(fastest.points, spans[s].first), placeAlong(fastest.points, spans[s].second));
	}
	
	// The detours: where the fastest route keeps away from the straight line of the leg, and no split is, straight across.
	auto const line = std::vector<MapCoordF>{ from, to };
	auto const always = [](const MapCoordF&, const MapCoordF&) { return std::numeric_limits<double>::infinity(); };
	for (auto const& run : runsBeside(kept_samples.front(), line, near_mm, width_mm, 0.0, -1, always))
	{
		auto const overlaps = std::any_of(spans.begin(), spans.end(), [&run](const std::pair<double, double>& span) {
			return run.own_from < span.second && span.first < run.own_to;
		});
		if (overlaps)
			continue;
		RouteSplit detour;
		detour.from_m = run.own_from * to_m;
		detour.to_m = run.own_to * to_m;
		detour.whole = run.own_from + (length_mm - run.own_to) < choice_whole_share * length_mm;
		straightAcross(detour, placeAlong(line, run.from), placeAlong(line, run.to));
		result.detours.push_back(std::move(detour));
	}
	return result;
}


std::vector<RouteResult> RouteSearch::alternatives(const MapCoordF& from, const MapCoordF& to, const RouteResult& fastest, int count)
{
	return choices(from, to, fastest, count).alternatives;
}


std::vector<std::pair<MapCoordF, double>> RouteSearch::timesAlong(const RouteResult& route)
{
	std::vector<std::pair<MapCoordF, double>> times;
	if (!route.found || route.points.size() < 2)
		return times;
	auto const& terrain = d->terrain;
	auto const chain = d->chainOf(route.points);
	if (!chain.empty())
	{
		auto t = 0.0;
		times.emplace_back(route.points.front(), 0.0);
		for (std::size_t k = 0; k < chain.size(); ++k)
		{
			if (k > 0)
				t += d->chainStepTime(chain[k - 1], chain[k]);
			times.emplace_back(d->centre(int(chain[k] % std::size_t(terrain.width)), int(chain[k] / std::size_t(terrain.width))), t);
		}
		times.emplace_back(route.points.back(), t);
	}
	else
	{
		// Not a chain of pixels, as a route over via points: by the time of the straight pieces.
		auto t = 0.0;
		times.emplace_back(route.points.front(), 0.0);
		for (std::size_t p = 1; p < route.points.size(); ++p)
		{
			t += straightTime(route.points[p - 1], route.points[p]);
			times.emplace_back(route.points[p], t);
		}
	}
	// In the time of the route.
	auto const total = times.back().second;
	if (total > 0.0)
	{
		for (auto& entry : times)
			entry.second *= route.time_s / total;
	}
	return times;
}


RouteResult RouteSearch::fastestVia(const MapCoordF& from, const std::vector<MapCoordF>& via, const MapCoordF& to)
{
	RouteResult result;
	auto here = from;
	for (std::size_t i = 0; i <= via.size(); ++i)
	{
		auto const there = i < via.size() ? via[i] : to;
		auto const piece = fastest(here, there);
		if (!piece.found)
			return {};
		// The place at which two pieces meet is in the route once.
		result.points.insert(result.points.end(), piece.points.begin() + (result.points.empty() ? 0 : 1), piece.points.end());
		result.length_m += piece.length_m;
		result.time_s += piece.time_s;
		result.climb_m += piece.climb_m;
		here = there;
	}
	result.found = true;
	return result;
}


}  // namespace OpenOrienteering
