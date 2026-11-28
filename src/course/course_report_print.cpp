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


#include "course_report_print.h"

#include <cstddef>
#include <vector>

#include <QtGlobal>
#include <QCoreApplication>
#include <QAbstractTextDocumentLayout>
#include <QFileInfo>
#include <QFont>
#include <QImage>
#include <QLatin1Char>
#include <QLatin1String>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPagedPaintDevice>
#include <QPaintDevice>
#include <QPainter>
#include <QPalette>
#include <QPdfWriter>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QTextDocument>

#include "check/issue.h"
#include "course/course_data.h"
#include "course/course_render.h"
#include "course/course_report.h"

namespace OpenOrienteering {

namespace {

QString tr(const char* text)
{
	return QCoreApplication::translate("OpenOrienteering::CourseReportPrint", text);
}

QString metres(double value)
{
	return QString::number(qRound(value)) + QLatin1String(" m");
}

QString escaped(const QString& text)
{
	return text.toHtmlEscaped();
}

/// The rules of the parts of the check, in the order of courseCheckSections().
const std::vector<std::vector<const char*>>& sectionRules()
{
	static const std::vector<std::vector<const char*>> rules = {
	    { rule::course_start_missing, rule::course_finish_missing, rule::course_climb_zero },
	    { rule::control_unused },
	    { rule::description_d_empty, rule::description_de_missing, rule::description_fg_missing },
	    { rule::punch_consecutive, rule::punch_repeated },
	    { rule::course_identical },
	    { rule::leg_opposite },
	    { rule::control_too_close },
	    { rule::relay_structure, rule::course_part, rule::course_not_checked },
	};
	return rules;
}

QString severityText(Issue::Severity severity)
{
	switch (severity)
	{
	case Issue::Error:
		return tr("Error");
	case Issue::Warning:
		return tr("Warning");
	case Issue::Info:
		break;
	}
	return tr("Note");
}

/// A table with a row of headings and rows of cells; the cells are escaped here.
QString table(const QStringList& headings, const std::vector<QStringList>& rows)
{
	QString html = QStringLiteral("<table border=\"1\" cellspacing=\"0\" cellpadding=\"3\">\n<tr>");
	for (auto const& heading : headings)
		html += QLatin1String("<th>") + escaped(heading) + QLatin1String("</th>");
	html += QLatin1String("</tr>\n");
	for (auto const& row : rows)
	{
		html += QLatin1String("<tr>");
		for (auto const& cell : row)
			html += QLatin1String("<td>") + escaped(cell) + QLatin1String("</td>");
		html += QLatin1String("</tr>\n");
	}
	return html + QLatin1String("</table>\n");
}

QString none()
{
	return QLatin1String("<p>") + escaped(tr("None.")) + QLatin1String("</p>\n");
}

QString heading(int level, const QString& text)
{
	auto const tag = QString::number(level);
	return QLatin1String("<h") + tag + QLatin1Char('>') + escaped(text) + QLatin1String("</h") + tag + QLatin1String(">\n");
}

QString checkHtml(const std::vector<Issue>& issues)
{
	int counts[3] = {};
	for (auto const& issue : issues)
		++counts[issue.severity];
	
	QString html = heading(2, tr("Consistency check"));
	html += QLatin1String("<p>") + escaped(tr("Errors: %1, warnings: %2, notes: %3.")
	                                       .arg(counts[Issue::Error]).arg(counts[Issue::Warning]).arg(counts[Issue::Info]))
	        + QLatin1String("</p>\n");
	
	auto const titles = courseCheckSections();
	for (int s = 0; s < titles.size(); ++s)
	{
		html += heading(3, titles[s]);
		std::vector<QStringList> rows;
		for (auto const& issue : issues)
		{
			if (courseCheckSection(issue.rule) == s)
				rows.push_back({ severityText(issue.severity), issue.message });
		}
		html += rows.empty() ? none() : table({ tr("Kind"), tr("What") }, rows);
	}
	return html;
}

QString statisticsHtml(const CourseStatistics& statistics, bool hide_single_legs)
{
	QString html = heading(2, tr("Statistics"));
	
	html += heading(3, tr("Event"));
	html += table({ tr("Controls"), tr("Courses"), tr("Classes") },
	              { { QString::number(statistics.control_count), QString::number(statistics.course_count), QString::number(statistics.class_count) } });
	
	html += heading(3, tr("Courses"));
	std::vector<QStringList> rows;
	for (auto const& course : statistics.courses)
	{
		rows.push_back({ course.name, course.classes.join(QLatin1String(", ")), QString::number(course.runners),
		                 course.measured ? formatCourseLength(course.length_m) : QStringLiteral("-"),
		                 metres(course.climb_m), QString::number(course.controls) });
	}
	html += rows.empty() ? none() : table({ tr("Course"), tr("Classes"), tr("Runners"), tr("Length"), tr("Climb"), tr("Controls") }, rows);
	
	html += heading(3, tr("Course objects"));
	rows.clear();
	for (auto const& object : statistics.objects)
		rows.push_back({ object.code, QString::number(object.courses.size()), QString::number(object.runners), object.courses.join(QLatin1String(", ")) });
	html += rows.empty() ? none() : table({ tr("Code"), tr("Courses"), tr("Runners"), tr("In the courses") }, rows);
	
	html += heading(3, tr("Legs"));
	rows.clear();
	auto single_legs = 0;
	for (auto const& leg : statistics.legs)
	{
		if (hide_single_legs && leg.courses.size() < 2)
		{
			++single_legs;
			continue;
		}
		rows.push_back({ leg.from, leg.to, leg.length_m < 0.0 ? QStringLiteral("-") : metres(leg.length_m),
		                 QString::number(leg.courses.size()), QString::number(leg.runners), leg.courses.join(QLatin1String(", ")) });
	}
	html += rows.empty() ? none() : table({ tr("From"), tr("To"), tr("Length"), tr("Courses"), tr("Runners"), tr("In the courses") }, rows);
	if (hide_single_legs)
		html += QLatin1String("<p>") + escaped(tr("Legs of one course only, which are left out: %1.").arg(single_legs)) + QLatin1String("</p>\n");
	
	html += heading(3, tr("Controls and courses"));
	rows.clear();
	for (int i = 0; i < statistics.matrix_controls.size(); ++i)
		rows.push_back(QStringList(statistics.matrix_controls[i]) + statistics.matrix[std::size_t(i)]);
	html += rows.empty() ? none() : table(QStringList(tr("Control")) + statistics.matrix_courses, rows);
	
	html += heading(3, tr("Controls which are closer to each other than %1").arg(metres(statistics.close_limit_m)));
	rows.clear();
	for (auto const& pair : statistics.close_pairs)
		rows.push_back({ pair.first, pair.second, metres(pair.distance_m) });
	html += rows.empty() ? none() : table({ tr("Control"), tr("Control"), tr("Distance") }, rows);
	
	html += heading(3, tr("Legs between two controls in both directions"));
	rows.clear();
	for (auto const& opposite : statistics.opposite)
		rows.push_back({ opposite.first, opposite.second, opposite.forward.join(QLatin1String(", ")), opposite.backward.join(QLatin1String(", ")) });
	html += rows.empty() ? none() : table({ tr("Control"), tr("Control"), tr("One way"), tr("The other way") }, rows);
	
	html += heading(3, tr("Identical courses"));
	rows.clear();
	for (auto const& group : statistics.identical)
		rows.push_back({ group.join(QLatin1String(", ")) });
	html += rows.empty() ? none() : table({ tr("Courses") }, rows);
	
	html += heading(3, tr("Courses without start or finish"));
	html += statistics.without_start_or_finish.isEmpty() ? none()
	        : QLatin1String("<p>") + escaped(statistics.without_start_or_finish.join(QLatin1String(", "))) + QLatin1String("</p>\n");
	
	if (!statistics.not_verified.isEmpty())
	{
		html += heading(3, tr("Courses with variations, whose legs are not looked at for their directions"));
		html += QLatin1String("<p>") + escaped(statistics.not_verified.join(QLatin1String(", "))) + QLatin1String("</p>\n");
	}
	return html;
}

}  // namespace



QStringList courseCheckSections()
{
	return {
		tr("Missing course items"),
		tr("Unused controls"),
		tr("Control description shortcomings"),
		tr("Errors and warnings in the punching unit IDs"),
		tr("Identical courses"),
		tr("Legs in opposite directions"),
		tr("Controls too close to each other"),
		tr("Relays and parts of courses"),
	};
}


int courseCheckSection(const QByteArray& rule)
{
	auto const& rules = sectionRules();
	for (std::size_t s = 0; s < rules.size(); ++s)
	{
		for (auto const* name : rules[s])
		{
			if (rule == name)
				return int(s);
		}
	}
	return -1;
}


QString courseReportHtml(const Map& map, const CourseData& data, const CourseReportOptions& options)
{
	auto const title = options.title.isEmpty() ? tr("Courses") : options.title;
	QString html = QStringLiteral("<!DOCTYPE html>\n<html>\n<head>\n<meta charset=\"utf-8\">\n<title>")
	               + escaped(title) + QLatin1String("</title>\n</head>\n<body>\n");
	html += heading(1, title);
	if (options.date.isValid())
		html += QLatin1String("<p>") + escaped(options.date.toString(Qt::ISODate)) + QLatin1String("</p>\n");
	if (options.check)
		html += checkHtml(checkCourses(map, data));
	if (options.statistics)
		html += statisticsHtml(courseStatistics(map, data), options.hide_single_legs);
	return html + QLatin1String("</body>\n</html>\n");
}


namespace {

/// The margins of an A4 page of the report, in mm.
const double report_margin_mm = 15.0;
/// The heights which the head line and the foot line take of a page, in mm.
const double head_height_mm = 9.0;
const double foot_height_mm = 8.0;

/// A report which is laid out on pages of a size, in the units of a device.
class ReportPages
{
public:
	ReportPages(const QString& html, const CourseReportOptions& options, QPaintDevice* device, const QSizeF& page)
	: options(options)
	, device(device)
	, page(page)
	, unit(device->logicalDpiY() / 25.4)
	, head(options.page_header ? head_height_mm * unit : 0.0)
	, foot(options.page_header ? foot_height_mm * unit : 0.0)
	{
		document.setHtml(html);
		document.documentLayout()->setPaintDevice(device);
		document.setDocumentMargin(0.0);
		document.setPageSize(QSizeF(page.width(), page.height() - head - foot));
	}
	
	int count() const { return document.pageCount(); }
	
	void paint(QPainter& painter, int index) const
	{
		auto const body = document.pageSize();
		if (options.page_header)
		{
			painter.save();
			QFont font(document.defaultFont(), device);
			font.setPointSizeF(8.0);
			painter.setFont(font);
			painter.setPen(QPen(Qt::black, 0.2 * unit));
			auto const title = options.title.isEmpty() ? tr("Courses") : options.title;
			QRectF const head_line(0.0, 0.0, page.width(), head - 3.0 * unit);
			painter.drawText(head_line, Qt::AlignLeft | Qt::AlignBottom | Qt::TextSingleLine, title);
			if (options.date.isValid())
				painter.drawText(head_line, Qt::AlignRight | Qt::AlignBottom | Qt::TextSingleLine, options.date.toString(Qt::ISODate));
			auto const rule = head - 2.0 * unit;
			painter.drawLine(QPointF(0.0, rule), QPointF(page.width(), rule));
			QRectF const foot_line(0.0, page.height() - foot + 3.0 * unit, page.width(), foot - 3.0 * unit);
			painter.drawText(foot_line, Qt::AlignHCenter | Qt::AlignBottom | Qt::TextSingleLine, courseReportPageNumber(index + 1, count()));
			painter.restore();
		}
		
		painter.save();
		painter.translate(0.0, head - index * body.height());
		QRectF const view(0.0, index * body.height(), body.width(), body.height());
		painter.setClipRect(view);
		QAbstractTextDocumentLayout::PaintContext context;
		context.clip = view;
		context.palette.setColor(QPalette::Text, Qt::black);
		document.documentLayout()->draw(&painter, context);
		painter.restore();
	}
	
private:
	const CourseReportOptions& options;
	QPaintDevice* device;
	QSizeF page;
	/// A mm in the units of the device.
	double unit;
	double head;
	double foot;
	QTextDocument document;
};

}  // namespace


int paintCourseReport(const QString& html, QPagedPaintDevice* device, const CourseReportOptions& options)
{
	QPainter painter;
	if (!painter.begin(device))
		return 0;
	const ReportPages pages(html, options, device, QSizeF(device->width(), device->height()));
	for (int index = 0; index < pages.count(); ++index)
	{
		if (index > 0)
			device->newPage();
		pages.paint(painter, index);
	}
	painter.end();
	return pages.count();
}


bool writeCourseReportPdf(const QString& html, const QString& path, const CourseReportOptions& options)
{
	{
		QPdfWriter writer(path);
		if (!writer.setPageLayout(QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Portrait, QMarginsF(report_margin_mm, report_margin_mm, report_margin_mm, report_margin_mm), QPageLayout::Millimeter)))
			return false;
		writer.setResolution(300);
		writer.setCreator(QCoreApplication::applicationName());
		paintCourseReport(html, &writer, options);
	}
	// QPdfWriter says nothing about a file which it could not open; there is then none.
	return QFileInfo(path).size() > 0;
}


QString courseReportPageNumber(int page, int count)
{
	return tr("Page %1 of %2").arg(page).arg(count);
}


QImage courseReportPageImage(const QString& html, const CourseReportOptions& options, int page, double dpi, int* page_count)
{
	if (page_count)
		*page_count = 0;
	if (dpi <= 0.0)
		return {};
	auto const pixels = [dpi](double mm) { return qRound(mm / 25.4 * dpi); };
	auto const margin = pixels(report_margin_mm);
	QImage image(pixels(210.0), pixels(297.0), QImage::Format_ARGB32_Premultiplied);
	if (image.isNull())
		return {};
	image.setDotsPerMeterX(qRound(dpi / 0.0254));
	image.setDotsPerMeterY(qRound(dpi / 0.0254));
	image.fill(Qt::white);
	const ReportPages pages(html, options, &image, QSizeF(image.width() - 2 * margin, image.height() - 2 * margin));
	if (page_count)
		*page_count = pages.count();
	if (page < 0 || page >= pages.count())
		return {};
	QPainter painter(&image);
	painter.translate(margin, margin);
	pages.paint(painter, page);
	return image;
}


}  // namespace OpenOrienteering
