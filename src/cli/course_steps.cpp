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


#include "course_steps.h"

#include <initializer_list>
#include <memory>

#include <Qt>
#include <QByteArray>
#include <QDate>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QLatin1String>
#include <QSaveFile>
#include <QStringList>

#include "job.h"
#include "core/map.h"
#include "course/course_compare.h"
#include "course/course_data.h"
#include "course/course_description_sheet.h"
#include "course/course_report_print.h"
#include "fileformats/file_format_registry.h"
#include "fileformats/file_import_export.h"


namespace OpenOrienteering {

namespace Cli {

namespace {

const QLatin1String descriptions_step("export-course-descriptions");
const QLatin1String report_step("course-report");
const QLatin1String compare_step("compare-courses");

/// The parameters of a step, read with the messages of the runner.
class Args
{
public:
	explicit Args(const Step& step) : step(step) {}
	
	Q_NORETURN void fail(const QString& what) const
	{
		throw JobError(step.prefix() + what);
	}
	
	bool has(const char* name) const { return step.params.contains(QLatin1String(name)); }
	QJsonValue value(const char* name) const { return step.params.value(QLatin1String(name)); }
	
	void checkKnown(std::initializer_list<const char*> names) const
	{
		for (auto const& key : step.params.keys())
		{
			auto known = false;
			for (auto name : names)
				known = known || key == QLatin1String(name);
			if (!known)
				fail(QString::fromLatin1("unknown parameter \"%1\"").arg(key));
		}
	}
	
	void requireMap(bool map_open) const
	{
		if (!map_open)
			fail(QLatin1String("needs an open map: add an \"open\" step first"));
	}
	
	QString requireString(const char* name) const
	{
		auto const v = value(name);
		if (!v.isString() || v.toString().isEmpty())
			fail(QString::fromLatin1("parameter \"%1\" must be a non-empty string").arg(QLatin1String(name)));
		return v.toString();
	}
	
	/// A text which may be empty.
	QString text(const char* name) const
	{
		auto const v = value(name);
		if (!v.isString())
			fail(QString::fromLatin1("parameter \"%1\" must be a string").arg(QLatin1String(name)));
		return v.toString();
	}
	
	bool optionalBool(const char* name, bool default_value) const
	{
		if (!has(name))
			return default_value;
		auto const v = value(name);
		if (!v.isBool())
			fail(QString::fromLatin1("parameter \"%1\" must be true or false").arg(QLatin1String(name)));
		return v.toBool();
	}
	
	double number(const char* name) const
	{
		auto const v = value(name);
		if (!v.isDouble())
			fail(QString::fromLatin1("parameter \"%1\" must be a number").arg(QLatin1String(name)));
		return v.toDouble();
	}
	
	/// The names of courses; none when the parameter is absent.
	QStringList courses() const
	{
		QStringList names;
		if (!has("courses"))
			return names;
		auto const v = value("courses");
		if (!v.isArray())
			fail(QLatin1String("\"courses\" must be an array of course names"));
		for (auto const item : v.toArray())
		{
			if (!item.isString() || item.toString().isEmpty())
				fail(QLatin1String("\"courses\" must be an array of course names"));
			names.push_back(item.toString());
		}
		return names;
	}
	
private:
	const Step& step;
};

StepResult failure(const QString& message)
{
	StepResult result;
	result.ok = false;
	result.message = message;
	return result;
}

// The design notes, "A sheet of control descriptions"
CourseDescriptionSheetOptions descriptionOptions(const Args& a)
{
	CourseDescriptionSheetOptions options;
	options.courses = a.courses();
	options.in_text = a.optionalBool("text", false);
	if (a.has("title"))
	{
		options.own_title = true;
		options.title = a.text("title");
	}
	if (a.has("box_size"))
		options.box_size = a.number("box_size");
	if (a.has("page"))
	{
		auto const page = a.requireString("page");
		if (page == QLatin1String("a4"))
			options.page = CourseDescriptionSheetOptions::A4;
		else if (page != QLatin1String("fit"))
			a.fail(QLatin1String("\"page\" must be \"fit\" or \"a4\""));
	}
	options.fill_page = a.optionalBool("fill", false);
	if (options.fill_page && options.page != CourseDescriptionSheetOptions::A4)
		a.fail(QLatin1String("\"fill\" needs \"page\": \"a4\""));
	if (a.has("box_size") && options.box_size == 0.0)
		a.fail(QLatin1String("parameter \"box_size\" must be a size in mm"));
	auto const error = courseDescriptionSheetOptionsError(options);
	if (!error.isEmpty())
		a.fail(error);
	return options;
}

StepResult exportDescriptions(Map& map, const Job& job, const Step& step)
{
	Args a(step);
	auto const path = job.resolvePath(a.requireString("path"));
	auto const report = writeCourseDescriptionSheets(map, descriptionOptions(a), path);
	if (!report.ok)
		return failure(report.error);
	StepResult result;
	result.details.insert(QLatin1String("path"), path);
	result.details.insert(QLatin1String("pages"), report.sheets.size());
	if (!report.skipped.isEmpty())
		result.details.insert(QLatin1String("skipped"), QJsonArray::fromStringList(report.skipped));
	return result;
}

// The design notes, "The printed report: head line, page numbers and the legs of one course"
bool isHtmlPath(const QString& path)
{
	return path.endsWith(QLatin1String(".html"), Qt::CaseInsensitive) || path.endsWith(QLatin1String(".htm"), Qt::CaseInsensitive);
}

CourseReportOptions reportOptions(const Args& a)
{
	auto const out = a.requireString("out");
	if (!isHtmlPath(out) && !out.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive))
		a.fail(QLatin1String("\"out\" must be a .pdf, .html or .htm file"));
	CourseReportOptions options;
	options.check = a.optionalBool("check", true);
	options.statistics = a.optionalBool("statistics", true);
	if (!options.check && !options.statistics)
		a.fail(QLatin1String("the report needs \"check\" or \"statistics\""));
	if (a.has("title"))
		options.title = a.text("title");
	if (a.has("date"))
	{
		options.date = QDate::fromString(a.requireString("date"), Qt::ISODate);
		if (!options.date.isValid())
			a.fail(QLatin1String("parameter \"date\" must be a date as YYYY-MM-DD"));
	}
	options.hide_single_legs = a.optionalBool("hide_single_legs", false);
	options.page_header = a.optionalBool("header", true);
	return options;
}

StepResult courseReport(Map& map, const QString& map_path, const Job& job, const Step& step)
{
	Args a(step);
	auto options = reportOptions(a);
	auto const path = job.resolvePath(a.requireString("out"));
	// The title as the program gives it: that of the event, else the name of the file.
	if (!a.has("title"))
	{
		options.title = map.courseData().options.eventTitle();
		if (options.title.isEmpty())
			options.title = QFileInfo(map_path).completeBaseName();
	}
	auto const html = courseReportHtml(map, map.courseData(), options);
	StepResult result;
	result.details.insert(QLatin1String("out"), path);
	if (isHtmlPath(path))
	{
		QSaveFile file(path);
		auto const bytes = html.toUtf8();
		if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
			return failure(QString::fromLatin1("cannot write \"%1\"").arg(path));
		return result;
	}
	if (!writeCourseReportPdf(html, path, options))
		return failure(QString::fromLatin1("cannot write \"%1\"").arg(path));
	int pages = 0;
	courseReportPageImage(html, options, 0, 300.0, &pages);
	result.details.insert(QLatin1String("pages"), pages);
	return result;
}

// The design notes, "Compare files"
double compareTolerance(const Args& a)
{
	if (!a.has("tolerance"))
		return CourseComparisonOptions().tolerance_mm;
	auto const tolerance = a.number("tolerance");
	if (tolerance < 0.0)
		a.fail(QLatin1String("parameter \"tolerance\" must not be negative"));
	return tolerance;
}

StepResult compareCoursesStep(Map& map, const QString& map_path, const Job& job, const Step& step)
{
	Args a(step);
	auto const path = job.resolvePath(a.requireString("path"));
	Map other;
	auto importer = FileFormats.makeImporter(path, other, nullptr);
	if (!importer || !importer->doImport())
		return failure(QString::fromLatin1("cannot open \"%1\"").arg(path));
	
	CourseComparisonOptions options;
	options.first_name = map_path.isEmpty() ? QStringLiteral("map") : QFileInfo(map_path).fileName();
	options.second_name = QFileInfo(path).fileName();
	if (options.first_name == options.second_name)
	{
		options.first_name = map_path;
		options.second_name = path;
	}
	options.tolerance_mm = compareTolerance(a);
	auto const comparison = compareCourses(map, other, options);
	StepResult result;
	if (a.has("out"))
	{
		auto const out = job.resolvePath(a.requireString("out"));
		QSaveFile file(out);
		auto const bytes = courseComparisonText(comparison, options).toUtf8();
		if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
			return failure(QString::fromLatin1("cannot write \"%1\"").arg(out));
		result.details.insert(QLatin1String("out"), out);
	}
	result.details.insert(QLatin1String("differences"), int(comparison.differences.size()));
	result.details.insert(QLatin1String("objects"), comparison.count(CourseDifference::Objects));
	result.details.insert(QLatin1String("courses"), comparison.count(CourseDifference::Courses));
	result.details.insert(QLatin1String("classes"), comparison.count(CourseDifference::Classes));
	result.details.insert(QLatin1String("overrides"), comparison.count(CourseDifference::Overrides));
	result.details.insert(QLatin1String("options"), comparison.count(CourseDifference::Options));
	return result;
}

}  // namespace



bool isCourseStep(const QString& name)
{
	return name == descriptions_step || name == report_step || name == compare_step;
}


void validateCourseStep(const Step& step, bool map_open)
{
	Args a(step);
	a.requireMap(map_open);
	if (step.name == descriptions_step)
	{
		a.checkKnown({ "path", "courses", "text", "title", "box_size", "page", "fill" });
		a.requireString("path");
		descriptionOptions(a);
	}
	else if (step.name == report_step)
	{
		a.checkKnown({ "out", "check", "statistics", "title", "date", "hide_single_legs", "header" });
		reportOptions(a);
	}
	else if (step.name == compare_step)
	{
		a.checkKnown({ "path", "out", "tolerance" });
		a.requireString("path");
		if (a.has("out"))
			a.requireString("out");
		compareTolerance(a);
	}
}


StepResult runCourseStep(Map& map, const QString& map_path, const Job& job, const Step& step)
{
	if (step.name == descriptions_step)
		return exportDescriptions(map, job, step);
	if (step.name == report_step)
		return courseReport(map, map_path, job, step);
	if (step.name == compare_step)
		return compareCoursesStep(map, map_path, job, step);
	return failure(QString::fromLatin1("unknown step \"%1\"").arg(step.name));
}


}  // namespace Cli

}  // namespace OpenOrienteering
