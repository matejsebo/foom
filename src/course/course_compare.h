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


#ifndef FOOM_COURSE_COMPARE_H
#define FOOM_COURSE_COMPARE_H

#include <vector>

#include <QString>
#include <QStringList>

namespace OpenOrienteering {

class Map;


/**
 * The comparison of the course data of two maps: what one course file
 * has and the other has not, and what they have differently.
 *
 * See the design notes, "Compare files".
 */

/** One difference between the two maps. */
struct CourseDifference
{
	enum Section
	{
		Objects,    ///< course objects: there or not, kind, place, description, punching units
		Courses,    ///< courses: there or not, type, legs, items, extra length, climb
		Classes,    ///< classes: there or not, course, runners, start numbers, comment
		Overrides,  ///< the places of numbers and the shapes of lines of single courses
		Options     ///< the options of the course project
	};
	
	Section section = Objects;
	/** The code of the course object, the name of the course or the class, or the letter of the option. */
	QString subject;
	/** The difference in words. */
	QString text;
};

struct CourseComparisonOptions
{
	/** How the two maps are called in the texts. */
	QString first_name;
	QString second_name;
	/** How far apart two places may be to count as the same, in mm on the map. */
	double tolerance_mm = 0.01;
};

struct CourseComparison
{
	std::vector<CourseDifference> differences;
	/** The scales of the two maps differ; the places are compared in mm on the map all the same. */
	bool scales_differ = false;
	
	bool isEqual() const { return differences.empty() && !scales_differ; }
	/** The number of differences of a section. */
	int count(CourseDifference::Section section) const;
};

/** Compares the course data of two maps. */
CourseComparison compareCourses(const Map& first, const Map& second, const CourseComparisonOptions& options = {});

/** The headings of the sections, in the order of CourseDifference::Section. */
QStringList courseComparisonSections();

/**
 * The comparison as a text: a heading with the two names, then every
 * section with its differences, or "None.", and the number of differences
 * at the end. Lines end with a line feed.
 */
QString courseComparisonText(const CourseComparison& comparison, const CourseComparisonOptions& options = {});


}  // namespace OpenOrienteering

#endif
