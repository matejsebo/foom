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


#ifndef FOOM_COURSE_MAP_H
#define FOOM_COURSE_MAP_H

#include <memory>
#include <utility>
#include <vector>

#include <QtGlobal>
#include <QRectF>
#include <QString>
#include <QStringList>

#include "core/map_coord.h"
#include "course/course_data.h"
#include "course/course_description.h"
#include "course/course_relay.h"

class QImage;
class QPainter;
class QPrinter;

namespace OpenOrienteering {

struct CourseCanvas;
struct CourseRoutes;
class Map;
class MapView;
class Object;
class Symbol;


/**
 * The maps of the courses: what a sheet shows of a course, and the PDF
 * files of the sheets.
 *
 * See the design notes, "The maps of the courses as PDF files".
 */

/** What one side of a sheet shows of a course. */
struct CourseMapSide
{
	QString course;
	/** The part of the course, counted from 0; -1 for the whole course. */
	int part = -1;
	/** For a relay the variant; the leg 0 for a course which is none. */
	RelayVariant variant;
	/** The start number of the runner whose map it is, "101.1"; empty for a map of all runners of the variant. */
	QString start_number;
};

/** A sheet is one file; its sides are its pages. */
struct CourseMapSheet
{
	/** What names the sheet in the name of its file: "Map Exchange_1", "Relay Women.1AA". */
	QString name;
	std::vector<CourseMapSide> sides;
};

/** A relay has a map for every variant, or one for every runner. */
enum class RelayMaps { Variants, Runners };

/** The sheets of a course. None for a course which is not there and for a relay with a fault. */
std::vector<CourseMapSheet> courseMapSheets(const CourseData& data, const QString& course, RelayMaps relay_maps = RelayMaps::Variants);

/** The text of the course title on a side: the name and the classes, by the option of the course project. */
QString courseTitleText(const CourseData& data, const CourseMapSide& side);

/** The text of the variant code on a side; empty for a course which is no relay. */
QString courseVariantText(const CourseData& data, const CourseMapSide& side);


/** What a side draws in place of the course objects of the map. */
struct CourseMapDrawing
{
	CourseMapDrawing();
	CourseMapDrawing(CourseMapDrawing&&) noexcept;
	CourseMapDrawing& operator=(CourseMapDrawing&&) noexcept;
	~CourseMapDrawing();
	
	/** False for a side whose course or part is not there. */
	bool drawn = false;
	/** The codes of the items whose objects were copied, in their order. */
	QStringList items;
	/** The texts of the title, the variant code and the start number which were made, in this order. */
	QStringList texts;
	int legs = 0;
	int numbers = 0;
	bool has_description = false;
	/** The description of the side at the description objects of the map. */
	CourseDescriptionDrawing description;
	/** Copies of symbols of the map, which are never hidden; the objects refer to them. */
	std::vector<std::unique_ptr<Symbol>> symbols;
	/** For every copy in symbols the symbol of the map of which it is a copy. */
	std::vector<const Symbol*> symbol_sources;
	std::vector<std::unique_ptr<Object>> objects;
};

/**
 * Draws a side. Objects of the symbols with the given numbers, written as
 * the canvases write them ("704.000"), are left out: what a canvas hides.
 */
CourseMapDrawing drawCourseMap(const Map& map, const CourseData& data, const CourseMapSide& side, const QStringList& hidden_numbers = {});

/**
 * Paints a side with a painter which is set up for map coordinates.
 *
 * @param bounding_box  the part of the map which is painted, in mm
 * @param scaling       pixels per mm
 * @param opacity       of everything painted: the intensity of the print
 */
void paintCourseMap(QPainter* painter, Map* map, const CourseMapDrawing& drawing, const QRectF& bounding_box, qreal scaling, qreal opacity = 1.0);

/**
 * Scales the line widths of the symbols which a side draws: the width of a
 * line symbol and of its borders, the outer width of a point symbol and of
 * the elements of a point symbol; not texts, not the description.
 *
 * See the design notes, "Course only, intensity, line width and the control descriptions".
 */
void scaleCourseLineWidths(CourseMapDrawing& drawing, double factor);

/**
 * Paints the routes of a course with a painter which is set up for map
 * coordinates: the fastest route of every leg and the path of a marked
 * route as a red line, the routes over via points dashed in blue.
 *
 * See the design notes, "Route analysis: the routes on the
 * maps of the courses".
 */
void paintCourseRoutes(QPainter* painter, const CourseRoutes& routes, double min_pixels = 0.0);

/**
 * Paints the perimeter of the route analysis as a dashed grey line; the design notes, "Route analysis: the perimeter".
 *
 * With min_pixels the line is at least so many pixels of the painter's
 * device wide, here and for the routes: a line of the map's width cannot be
 * made out on a screen which shows the whole map. Prints leave it at 0.
 */
void paintRoutePerimeter(QPainter* painter, const std::vector<MapCoordF>& perimeter, double min_pixels = 0.0);


/** The symbol has a course role whose objects a course map draws itself: start, control, finish, marked route, description, title, start number, variant code. */
bool isDrawnByCourseMap(const Symbol& symbol);


/**
 * Hides, as long as it lives, the symbols whose objects a course map
 * draws itself: start, control, finish, marked route, description, title,
 * start number and variant code. The map is not told and not marked as changed.
 */
class CourseSymbolsHider
{
public:
	/** Hides the symbols of course objects, and those with the given numbers, written as the canvases write them ("704.000"). */
	explicit CourseSymbolsHider(Map& map, const QStringList& numbers = {});
	~CourseSymbolsHider();
	CourseSymbolsHider(const CourseSymbolsHider&) = delete;
	CourseSymbolsHider& operator=(const CourseSymbolsHider&) = delete;
	
	/** The number of symbols which it hid. */
	int count() const { return int(hidden.size()); }
	
private:
	Map& map;  ///< foom: told of the symbols again shown, for the symbol pane
	std::vector<Symbol*> hidden;
};


/**
 * Where the maps go: a file for every map, or all maps in one file.
 *
 * See the design notes, "Several courses in one file".
 */
enum class CourseMapPlacing
{
	/** A file for every map. */
	Separate,
	/** PDF files and printing: one file, a page for every map. */
	Pages,
	/** Map files: one file, the map repeated for every map, each copy to the right of the one before. */
	Beside,
	/** Map files: the same, each copy below the one before. */
	Below,
	/** One file with all maps at their place, one over the other: one page, or the map once. */
	Original,
};

/**
 * What a page of a course map shows.
 *
 * See the design notes, "Course only, intensity, line width and the control descriptions".
 */
enum class CourseMapContent
{
	/** The map with the course over it. */
	Map,
	/** The course alone, for printing on a map which was printed before. */
	CourseOnly,
	/** The control descriptions alone, a page for every side. */
	Descriptions,
};

struct CourseMapExportOptions
{
	/** The folder into which the files are written. */
	QString folder;
	/** The first part of the names of the files; that of the map file. */
	QString base_name;
	/** The courses; all courses of the map when empty. */
	QStringList courses;
	RelayMaps relay_maps = RelayMaps::Variants;
	/** The name of an extent of the map; empty for the print area, or without one the drawn map. */
	QString extent;
	/** The scale of the print; 0 for that of the extent or of the map. */
	unsigned int scale = 0;
	/**
	 * The maps are those of the canvases of the course data: each sheet with the extent, the scale,
	 * the description box and the hidden symbols of its canvas, named by it; extent and scale above are not used.
	 */
	bool use_canvases = false;
	/** Every side has the routes which the map keeps for its course painted over the course. */
	bool with_routes = false;
	/** The view whose templates are printed as it shows them; without one every template which is loaded. */
	const MapView* view = nullptr;
	/**
	 * Map files in place of PDF files: the id of a file format which can be saved ("XML", "OCD2018").
	 * Every side is a file of its own; extent, scale, canvases and routes are not used.
	 * See the design notes, "Course maps as map files".
	 */
	QString map_format;
	/** A file for every map, or all maps in one file named by courseMapsOneFileName(). */
	CourseMapPlacing placing = CourseMapPlacing::Separate;
	
	// the design notes, "Course only, intensity, line width and the control descriptions"
	/** What a page shows; another than Map for PDF files and printing only. */
	CourseMapContent content = CourseMapContent::Map;
	/** The opacity of the course in percent, 10 to 100. */
	int intensity = 100;
	/** The line widths of the course in percent, 50 to 200. */
	int line_width = 100;
	/** Course only: the stretch in percent, 90 to 110, about the bottom left corner of the print area. */
	double stretch_x = 100.0;
	double stretch_y = 100.0;
	/** Course only: left and right swapped about the middle of the print area. */
	bool mirror = false;
	/** Course only: every colour but white is printed black. */
	bool black = false;
	/** Course only: the adjustment to the right and upwards, in mm, -25 to 25. */
	double offset_x = 0.0;
	double offset_y = 0.0;
};

struct CourseMapExportReport
{
	bool ok = false;
	QString error;
	/** The files which were written, with their folders. */
	QStringList files;
	/** The courses which have no map: not there, or relays with a fault; with canvases also the sheets which no canvas has. */
	QStringList skipped;
};

/**
 * The view with which a sheet of a canvas is printed: the templates as the
 * view shows them, or without a view every template, and not those whose file
 * names the canvas hides. nullptr when the canvas hides no template of the map,
 * so that the given view is used as it is.
 *
 * See the design notes, "Canvases: the background maps".
 */
std::unique_ptr<MapView> canvasPrintView(Map& map, const MapView* view, const CourseCanvas& canvas);

/** Why the options cannot be printed or written; empty when they can. */
QString courseMapOptionsError(const CourseMapExportOptions& options);

/** What names the one file of all maps in place of a sheet: "Courses". */
QString courseMapsOneFileName();

/** A name of a sheet as a part of a file name. */
QString courseMapFileName(const QString& base_name, const QString& sheet);

/** The same with another extension than "pdf". */
QString courseMapFileName(const QString& base_name, const QString& sheet, const QString& extension);

/**
 * The name of the map file of a side:
 * the course, the course and the number of its part ("Map Exchange.1"),
 * or for a relay the name of its sheet ("Relay Women.1AA").
 */
QString courseMapFileSide(const CourseMapSheet& sheet, const CourseMapSide& side);

/**
 * Makes a map into the map file of a side: draws the side, removes the
 * objects of the symbols which a course map draws itself, puts in what the
 * side draws, and removes the course data. False for a side which is not there.
 */
bool makeCourseMapFile(Map& map, const CourseMapSide& side);

/**
 * Makes a map into the one map file of several sides, placed as given
 * (Beside, Below or Original); see the design notes,
 * "Several courses in one file". Returns for every side whether it was drawn.
 */
std::vector<bool> makeCourseMapsFile(Map& map, const std::vector<CourseMapSide>& sides, CourseMapPlacing placing);

/** Writes the maps of the courses as PDF files, or as map files when the options have a map format. */
CourseMapExportReport exportCourseMaps(Map& map, const CourseMapExportOptions& options);

/**
 * Prints the maps of the courses on a printer: every sheet is a print job,
 * its sides the pages, on the paper of the printer. The folder, the base name
 * and the map format of the options are not used; the report names the sheets
 * which were printed in place of files.
 *
 * See the design notes, "Printing the course maps".
 */
CourseMapExportReport printCourseMaps(Map& map, const CourseMapExportOptions& options, QPrinter* printer);

/**
 * The first side of every sheet as an image with the given pixels per mm,
 * the page as the PDF export has it; empty, with the error in the report,
 * when the options cannot be printed.
 */
std::vector<QImage> courseMapImages(Map& map, const CourseMapExportOptions& options, double pixel_per_mm, CourseMapExportReport* report = nullptr);

/** Writes the maps of the courses as map files; exportCourseMaps() calls it for options with a map format. */
CourseMapExportReport exportCourseMapFiles(Map& map, const CourseMapExportOptions& options);


}  // namespace OpenOrienteering

#endif
