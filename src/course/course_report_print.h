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


#ifndef FOOM_COURSE_REPORT_PRINT_H
#define FOOM_COURSE_REPORT_PRINT_H

#include <QByteArray>
#include <QDate>
#include <QImage>
#include <QString>
#include <QStringList>

class QPagedPaintDevice;

namespace OpenOrienteering {

class Map;
struct CourseData;


/**
 * The printed report of the courses: the consistency check under its
 * headings, and the statistics of the courses and of the
 * event, as a page which can be printed and saved.
 *
 * See the design notes, "Statistics and the consistency
 * check", and "The printed report".
 */
struct CourseReportOptions
{
	/** The consistency check. */
	bool check = true;
	/** The statistics. */
	bool statistics = true;
	/** The heading of the report; when empty, "Courses". */
	QString title;
	/** Said under the heading when it is valid. */
	QDate date;
	/** The table of the legs is without the legs which one course alone has. */
	bool hide_single_legs = false;
	/** On paper every page has a head line with the title and the date, and its number at its foot. */
	bool page_header = true;
};

/** The headings of the parts of the consistency check, in their order. */
QStringList courseCheckSections();

/**
 * The part of the consistency check in which the issues of a rule stand,
 * as the index into courseCheckSections(); -1 for a rule which is not one
 * of the check of the courses.
 */
int courseCheckSection(const QByteArray& rule);

/** The report as a HTML document. */
QString courseReportHtml(const Map& map, const CourseData& data, const CourseReportOptions& options);

/**
 * Lays the HTML out on the pages of the device and paints it there: with
 * the head line and the page numbers of the options, or without them.
 * Returns the number of the pages.
 */
int paintCourseReport(const QString& html, QPagedPaintDevice* device, const CourseReportOptions& options = {});

/** Writes the HTML as a PDF file of A4 pages. Returns false when the file cannot be written. */
bool writeCourseReportPdf(const QString& html, const QString& path, const CourseReportOptions& options = {});

/** What stands at the foot of a page: "Page 2 of 6". */
QString courseReportPageNumber(int page, int count);

/**
 * A page of the report, counted from 0, as an image of an A4 page with
 * margins of 15 mm at the given resolution; a null image for a page which
 * the report has not. Says the number of the pages when asked.
 */
QImage courseReportPageImage(const QString& html, const CourseReportOptions& options, int page, double dpi, int* page_count = nullptr);


}  // namespace OpenOrienteering

#endif
