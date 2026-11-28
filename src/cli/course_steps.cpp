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

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QLatin1String>
#include <QStringList>

#include "job.h"
#include "core/map.h"
#include "course/course_description_sheet.h"


namespace OpenOrienteering {

namespace Cli {

namespace {

const QLatin1String descriptions_step("export-course-descriptions");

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

}  // namespace



bool isCourseStep(const QString& name)
{
	return name == descriptions_step;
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
}


StepResult runCourseStep(Map& map, const QString& map_path, const Job& job, const Step& step)
{
	Q_UNUSED(map_path)
	if (step.name == descriptions_step)
		return exportDescriptions(map, job, step);
	return failure(QString::fromLatin1("unknown step \"%1\"").arg(step.name));
}


}  // namespace Cli

}  // namespace OpenOrienteering
