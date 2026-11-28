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


#include "course_compare.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include <QtGlobal>
#include <QChar>
#include <QCoreApplication>
#include <QLatin1Char>
#include <QLatin1String>
#include <QPointF>

#include "core/map.h"
#include "core/map_coord.h"
#include "core/objects/object.h"
#include "core/objects/text_object.h"
#include "course/course_data.h"

namespace OpenOrienteering {

namespace {

QString tr(const char* text)
{
	return QCoreApplication::translate("OpenOrienteering::CourseCompare", text);
}

/// Collects the differences, with the names of the two maps for their texts.
class Differences
{
public:
	Differences(CourseComparison& comparison, const CourseComparisonOptions& options)
	: comparison(comparison)
	, first(options.first_name.isEmpty() ? tr("the first file") : options.first_name)
	, second(options.second_name.isEmpty() ? tr("the second file") : options.second_name)
	{}
	
	void add(CourseDifference::Section section, const QString& subject, const QString& text)
	{
		comparison.differences.push_back({ section, subject, text });
	}
	
	/// "... is in <the one> only."
	void onlyIn(CourseDifference::Section section, const QString& subject, bool in_first)
	{
		add(section, subject, tr("%1 is in %2 only.").arg(subject, in_first ? first : second));
	}
	
	/// "<subject>: <what> differs: <a> | <b>."
	void differs(CourseDifference::Section section, const QString& subject, const QString& what, const QString& a, const QString& b)
	{
		add(section, subject, tr("%1: %2 differs: %3 | %4.").arg(subject, what, shown(a), shown(b)));
	}
	
	/// "<what> differs: <a> | <b>."
	void optionDiffers(const QString& subject, const QString& what, const QString& a, const QString& b)
	{
		add(CourseDifference::Options, subject, tr("%1 differs: %2 | %3.").arg(what, shown(a), shown(b)));
	}

	const QString& firstName() const { return first; }
	const QString& secondName() const { return second; }
	
private:
	static QString shown(const QString& value)
	{
		return value.isEmpty() ? tr("(nothing)") : value;
	}
	
	CourseComparison& comparison;
	QString first;
	QString second;
};

QString kindName(CourseObject::Kind kind)
{
	switch (kind)
	{
	case CourseObject::Start:        return tr("start");
	case CourseObject::Control:      return tr("control");
	case CourseObject::MarkedRoute:  return tr("marked route");
	case CourseObject::Finish:       return tr("finish");
	case CourseObject::Description:  return tr("control description");
	case CourseObject::CourseTitle:  return tr("course title");
	case CourseObject::VariantCode:  return tr("variant code");
	case CourseObject::StartNumber:  return tr("start number");
	case CourseObject::TextBlock:    return tr("text block");
	}
	return {};
}

/// An item of a course in a line of items: the code of its object, or what it is in brackets.
QString itemName(const CourseItem& item)
{
	switch (item.type)
	{
	case CourseItem::Start:
	case CourseItem::Control:
	case CourseItem::MarkedRoute:
	case CourseItem::Finish:
	case CourseItem::TextBlock:
		return item.code;
	case CourseItem::CrossingPoint:  return tr("[crossing point]");
	case CourseItem::Passage:        return tr("[passage]");
	case CourseItem::MapExchange:    return tr("[map exchange]");
	case CourseItem::MapFlip:        return tr("[map flip]");
	case CourseItem::TeamForkBegin:  return tr("[team variation, %1]").arg(item.count);
	case CourseItem::ForkBranch:     return tr("[branch]");
	case CourseItem::TeamForkEnd:    return tr("[end]");
	case CourseItem::LegForkBegin:   return tr("[leg variation]");
	case CourseItem::LegBranch:      return tr("[branch %1]").arg(item.legs);
	case CourseItem::LegForkEnd:     return tr("[end]");
	}
	return {};
}

QString itemsLine(const Course& course)
{
	QStringList names;
	for (auto const& item : course.items)
		names.push_back(itemName(item));
	return names.join(QLatin1Char(' '));
}

QString typeName(const Course& course)
{
	switch (course.type)
	{
	case Course::Normal:       return tr("normal course");
	case Course::Relay:        return tr("relay of %1 legs").arg(course.legs);
	case Course::OneManRelay:  return tr("one-man relay of %1 legs").arg(course.legs);
	}
	return {};
}

/// A number of a cell as the description symbols have it: 1010 is "1.010"; nothing for an empty cell.
QString cellName(int cell)
{
	if (cell == 0)
		return {};
	return QString::number(cell / 1000) + QLatin1Char('.') + QString::number(cell % 1000).rightJustified(3, QLatin1Char('0'));
}

QString fieldsLine(const std::vector<CourseField>& fields)
{
	QStringList list;
	for (auto const& field : fields)
		list.push_back(QString(field.letter) + field.value);
	list.sort();
	return list.join(QLatin1Char(' '));
}

QString number(int value)
{
	return value < 0 ? QString() : QString::number(value);
}

/// The places of an object: the anchor of a text, else its coordinates.
std::vector<QPointF> placesOf(const Object* object)
{
	std::vector<QPointF> places;
	if (!object)
		return places;
	if (object->getType() == Object::Text)
	{
		places.push_back(object->asText()->getAnchorCoordF());
		return places;
	}
	for (auto const& coord : object->getRawCoordinateVector())
		places.push_back(MapCoordF(coord));
	return places;
}

double distance(const QPointF& a, const QPointF& b)
{
	return std::hypot(a.x() - b.x(), a.y() - b.y());
}

/// The farthest which two rows of places are apart; negative when they have not the same number of places.
double apart(const std::vector<QPointF>& a, const std::vector<QPointF>& b)
{
	if (a.size() != b.size())
		return -1.0;
	auto farthest = 0.0;
	for (std::size_t i = 0; i < a.size(); ++i)
		farthest = std::max(farthest, distance(a[i], b[i]));
	return farthest;
}

/// Compares the map objects of two course objects or overrides.
void comparePlaces(Differences& differences, CourseDifference::Section section, const QString& subject,
                   const Map& first, const QUuid& first_object, const Map& second, const QUuid& second_object, double tolerance_mm)
{
	auto const* a = first_object.isNull() ? nullptr : first.findObject(first_object);
	auto const* b = second_object.isNull() ? nullptr : second.findObject(second_object);
	if (!a && !b)
		return;
	if (!a || !b)
	{
		differences.add(section, subject, tr("%1 has no object in %2.").arg(subject, a ? differences.secondName() : differences.firstName()));
		return;
	}
	auto const places_a = placesOf(a);
	auto const places_b = placesOf(b);
	auto const farthest = apart(places_a, places_b);
	if (farthest < 0.0)
	{
		differences.add(section, subject, tr("%1 has another shape: %2 points | %3 points.").arg(subject).arg(int(places_a.size())).arg(int(places_b.size())));
	}
	else if (farthest > tolerance_mm)
	{
		auto const metres = farthest * first.getScaleDenominator() / 1000.0;
		differences.add(section, subject, places_a.size() == 1
		                ? tr("%1 lies %2 mm (%3 m) apart.").arg(subject, QString::number(farthest, 'f', 2), QString::number(metres, 'f', 1))
		                : tr("%1 has another shape: its points lie up to %2 mm apart.").arg(subject, QString::number(farthest, 'f', 2)));
	}
}

void compareObjects(Differences& differences, const Map& first, const Map& second, double tolerance_mm)
{
	auto const section = CourseDifference::Objects;
	auto const& data_a = first.courseData();
	auto const& data_b = second.courseData();
	static const char column_letters[] = "CDEFGH";
	for (auto const& a : data_a.objects)
	{
		auto const* b = data_b.findObject(a.code);
		if (!b)
		{
			differences.onlyIn(section, a.code, true);
			continue;
		}
		if (a.kind != b->kind)
			differences.differs(section, a.code, tr("the kind"), kindName(a.kind), kindName(b->kind));
		comparePlaces(differences, section, a.code, first, a.object, second, b->object, tolerance_mm);
		for (std::size_t column = 0; column < a.cell.size(); ++column)
		{
			if (a.cell[column] != b->cell[column])
				differences.differs(section, a.code, tr("column %1 of the description").arg(QLatin1Char(column_letters[column])), cellName(a.cell[column]), cellName(b->cell[column]));
		}
		if (a.text != b->text)
			differences.differs(section, a.code, tr("the text"), a.text, b->text);
		if (a.punch_ids != b->punch_ids)
			differences.differs(section, a.code, tr("the punching unit"), a.punch_ids.join(QLatin1Char(';')), b->punch_ids.join(QLatin1Char(';')));
		if (a.locked != b->locked)
			differences.differs(section, a.code, tr("the lock"), a.locked ? tr("locked") : tr("free"), b->locked ? tr("locked") : tr("free"));
		// What the record has besides: the size of column F, the kind of a description, a funnel.
		if (fieldsLine(a.other) != fieldsLine(b->other))
			differences.differs(section, a.code, tr("another field of the record"), fieldsLine(a.other), fieldsLine(b->other));
	}
	for (auto const& b : data_b.objects)
	{
		if (!data_a.findObject(b.code))
			differences.onlyIn(section, b.code, false);
	}
}

void compareCourseLists(Differences& differences, const CourseData& data_a, const CourseData& data_b)
{
	auto const section = CourseDifference::Courses;
	for (auto const& a : data_a.courses)
	{
		auto const* b = data_b.findCourse(a.name);
		if (!b)
		{
			differences.onlyIn(section, a.name, true);
			continue;
		}
		if (a.type != b->type || a.legs != b->legs)
			differences.differs(section, a.name, tr("the type"), typeName(a), typeName(*b));
		if (a.items != b->items)
			differences.differs(section, a.name, tr("the course"), itemsLine(a), itemsLine(*b));
		if (qAbs(a.extra_km - b->extra_km) > 1e-9)
			differences.differs(section, a.name, tr("the extra length"), tr("%1 km").arg(a.extra_km, 0, 'f', 3), tr("%1 km").arg(b->extra_km, 0, 'f', 3));
		if (a.climb_m != b->climb_m)
			differences.differs(section, a.name, tr("the climb"), tr("%1 m").arg(a.climb_m), tr("%1 m").arg(b->climb_m));
	}
	for (auto const& b : data_b.courses)
	{
		if (!data_a.findCourse(b.name))
			differences.onlyIn(section, b.name, false);
	}
}

const CourseClass* findClass(const CourseData& data, const QString& name)
{
	auto const found = std::find_if(begin(data.classes), end(data.classes), [&name](const CourseClass& entry) { return entry.name == name; });
	return found == end(data.classes) ? nullptr : &*found;
}

void compareClasses(Differences& differences, const CourseData& data_a, const CourseData& data_b)
{
	auto const section = CourseDifference::Classes;
	for (auto const& a : data_a.classes)
	{
		auto const* b = findClass(data_b, a.name);
		if (!b)
		{
			differences.onlyIn(section, a.name, true);
			continue;
		}
		if (a.course != b->course)
			differences.differs(section, a.name, tr("the course"), a.course, b->course);
		if (a.runners != b->runners)
			differences.differs(section, a.name, tr("the number of runners"), number(a.runners), number(b->runners));
		if (a.first_no != b->first_no || a.last_no != b->last_no)
			differences.differs(section, a.name, tr("the start numbers"), number(a.first_no) + QLatin1Char('-') + number(a.last_no), number(b->first_no) + QLatin1Char('-') + number(b->last_no));
		if (a.comment != b->comment)
			differences.differs(section, a.name, tr("the comment"), a.comment, b->comment);
	}
	for (auto const& b : data_b.classes)
	{
		if (!findClass(data_a, b.name))
			differences.onlyIn(section, b.name, false);
	}
}

QString overrideName(const CourseOverride& entry)
{
	return entry.what == CourseOverride::Number
	       ? tr("The number of %1 in %2").arg(entry.code_from, entry.course)
	       : tr("The line from %1 to %2 in %3").arg(entry.code_from, entry.code_to, entry.course);
}

bool sameOverride(const CourseOverride& a, const CourseOverride& b)
{
	return a.course == b.course && a.what == b.what && a.code_from == b.code_from && a.code_to == b.code_to;
}

void compareOverrides(Differences& differences, const Map& first, const Map& second, double tolerance_mm)
{
	auto const section = CourseDifference::Overrides;
	auto const& list_a = first.courseData().overrides;
	auto const& list_b = second.courseData().overrides;
	std::vector<bool> matched(list_b.size(), false);
	for (auto const& a : list_a)
	{
		// A line may have two objects, which are compared in their order.
		auto found = list_b.size();
		for (std::size_t i = 0; i < list_b.size() && found == list_b.size(); ++i)
		{
			if (!matched[i] && sameOverride(a, list_b[i]))
				found = i;
		}
		if (found == list_b.size())
		{
			differences.add(section, a.course, tr("%1 has a place of its own in %2 only.").arg(overrideName(a), differences.firstName()));
			continue;
		}
		matched[found] = true;
		comparePlaces(differences, section, overrideName(a), first, a.object, second, list_b[found].object, tolerance_mm);
	}
	for (std::size_t i = 0; i < list_b.size(); ++i)
	{
		if (!matched[i])
			differences.add(section, list_b[i].course, tr("%1 has a place of its own in %2 only.").arg(overrideName(list_b[i]), differences.secondName()));
	}
}

QString optionName(QChar letter)
{
	switch (letter.unicode())
	{
	case 'e':  return tr("The event title");
	case 's':  return tr("The box size of the control descriptions");
	case 'i':  return tr("The maximum of rows of a control description");
	case 't':  return tr("The course title");
	case 'h':  return tr("The thicker rule of the control descriptions");
	case 'n':  return tr("The distance from the circle to the number");
	case 'l':  return tr("The distance from the circle to the line");
	case 'p':  return tr("The full stop after the number");
	case 'b':  return tr("The white background of the control descriptions");
	default:   break;
	}
	return tr("The option %1").arg(letter);
}

void compareOptions(Differences& differences, const CourseOptions& a, const CourseOptions& b)
{
	QString letters;
	for (auto const* options : { &a, &b })
	{
		for (auto const& field : options->fields)
		{
			if (!letters.contains(field.letter))
				letters.push_back(field.letter);
		}
	}
	for (auto const letter : qAsConst(letters))
	{
		if (a.value(letter) != b.value(letter))
			differences.optionDiffers(QString(letter), optionName(letter), a.value(letter), b.value(letter));
	}
}

}  // namespace



int CourseComparison::count(CourseDifference::Section section) const
{
	return int(std::count_if(begin(differences), end(differences), [section](const CourseDifference& difference) { return difference.section == section; }));
}


CourseComparison compareCourses(const Map& first, const Map& second, const CourseComparisonOptions& options)
{
	CourseComparison comparison;
	comparison.scales_differ = first.getScaleDenominator() != second.getScaleDenominator();
	Differences differences(comparison, options);
	compareObjects(differences, first, second, options.tolerance_mm);
	compareCourseLists(differences, first.courseData(), second.courseData());
	compareClasses(differences, first.courseData(), second.courseData());
	compareOverrides(differences, first, second, options.tolerance_mm);
	compareOptions(differences, first.courseData().options, second.courseData().options);
	return comparison;
}


QStringList courseComparisonSections()
{
	return {
		tr("Course objects"),
		tr("Courses"),
		tr("Classes"),
		tr("Numbers and lines of single courses"),
		tr("Options"),
	};
}


QString courseComparisonText(const CourseComparison& comparison, const CourseComparisonOptions& options)
{
	auto const first = options.first_name.isEmpty() ? tr("the first file") : options.first_name;
	auto const second = options.second_name.isEmpty() ? tr("the second file") : options.second_name;
	QStringList lines;
	lines << tr("Comparison of the courses") << tr("%1 | %2").arg(first, second);
	if (comparison.scales_differ)
		lines << tr("The scales of the two maps differ; the places are compared in mm on the map.");
	auto const sections = courseComparisonSections();
	for (int s = 0; s < sections.size(); ++s)
	{
		lines << QString() << sections[s];
		auto any = false;
		for (auto const& difference : comparison.differences)
		{
			if (int(difference.section) != s)
				continue;
			lines << difference.text;
			any = true;
		}
		if (!any)
			lines << tr("None.");
	}
	lines << QString() << tr("Differences: %1").arg(int(comparison.differences.size()));
	return lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
}


}  // namespace OpenOrienteering
