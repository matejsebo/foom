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


#ifndef FOOM_COURSE_DESCRIPTION_SHEET_H
#define FOOM_COURSE_DESCRIPTION_SHEET_H

#include <vector>

#include <QImage>
#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QStringList>

#include "course/course_description.h"
#include "course/course_relay.h"

class QPagedPaintDevice;

namespace OpenOrienteering {

class Map;
struct CourseData;


/**
 * The control descriptions alone, on sheets of their own: a description
 * for every course and for every variant of a relay, in symbols or in
 * text, with a title and a box size of their own, whatever description
 * objects the map has.
 *
 * See the design notes, "A sheet of control descriptions".
 */

/** One description: that of a course, or of a variant of a relay. */
struct CourseDescriptionSheet
{
	/** What names it: "A", "R.1A". */
	QString name;
	QString course;
	/** For a relay the variant; the leg 0 for a course which is none. */
	RelayVariant variant;
};

struct CourseDescriptionSheetOptions
{
	enum Page
	{
		/** A page as large as the description, with 5 mm around it. */
		Fit,
		/** A4 upright, with margins of 10 mm. */
		A4
	};
	
	/** The courses; all courses of the map when empty. */
	QStringList courses;
	/** In text; else in symbols. */
	bool in_text = false;
	/** The title stands in place of the event title of the course options. */
	bool own_title = false;
	QString title;
	/** The size of a box in mm, 3 to 20; 0 for that of the course options. */
	double box_size = 0.0;
	/** The pages of a PDF file; a printer has its own paper. */
	Page page = Fit;
	/** On paper: as many copies of a description as the page holds; else one. */
	bool fill_page = false;
};

struct CourseDescriptionSheetReport
{
	bool ok = false;
	QString error;
	/** The names of the descriptions which were written or printed, a page each. */
	QStringList sheets;
	/** The courses which have no description: not there, or relays with a fault. */
	QStringList skipped;
};

/** Why the options cannot be used; empty when they can. */
QString courseDescriptionSheetOptionsError(const CourseDescriptionSheetOptions& options);

/**
 * The descriptions of the courses, all courses when the list is empty: one
 * for a course, of all its parts, and one for every variant of a relay.
 * The courses which have none are named in skipped.
 */
std::vector<CourseDescriptionSheet> courseDescriptionSheets(const CourseData& data, const QStringList& courses, QStringList* skipped = nullptr);

/** A description, drawn with the upper left corner of its first block at the origin. */
struct CourseDescriptionSheetDrawing
{
	/** False for a course or a variant which is not there. */
	bool drawn = false;
	/** The box of its blocks, in mm. */
	QRectF box;
	CourseDescriptionDrawing description;
};

CourseDescriptionSheetDrawing drawCourseDescriptionSheet(const Map& map, const CourseData& data, const CourseDescriptionSheet& sheet, const CourseDescriptionSheetOptions& options);

/**
 * How many copies of a description a page holds, columns by rows, with
 * 5 mm between them; one at least.
 */
QSize courseDescriptionCopies(const QSizeF& page_mm, const QSizeF& description_mm);

/**
 * A description as an image with the given pixels per mm, with 5 mm
 * around it; a null image when there is none.
 */
QImage courseDescriptionSheetImage(Map& map, const CourseDescriptionSheet& sheet, const CourseDescriptionSheetOptions& options, double pixel_per_mm);

/** Writes the descriptions into one PDF file, a page each. Without a description nothing is written. */
CourseDescriptionSheetReport writeCourseDescriptionSheets(Map& map, const CourseDescriptionSheetOptions& options, const QString& path);

/** Prints the descriptions on the paper of a printer, or of another device with pages, a page each. */
CourseDescriptionSheetReport printCourseDescriptionSheets(Map& map, const CourseDescriptionSheetOptions& options, QPagedPaintDevice* printer);


}  // namespace OpenOrienteering

#endif
