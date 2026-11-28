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


#include "course_description_sheet.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>

#include <Qt>
#include <QtGlobal>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QLatin1Char>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPagedPaintDevice>
#include <QPainter>
#include <QPdfWriter>
#include <QPointF>

#include "core/map.h"
#include "core/symbols/symbol.h"
#include "course/course_data.h"
#include "course/course_map.h"

namespace OpenOrienteering {

namespace {

/// Around a description on a page of its own, and between the copies on a page, in mm.
const double gap_mm = 5.0;
/// The margins of an A4 page, in mm.
const double paper_margin_mm = 10.0;
const double box_minimum_mm = 3.0;
const double box_maximum_mm = 20.0;

QString tr(const char* text)
{
	return QCoreApplication::translate("OpenOrienteering::CourseDescriptionSheet", text);
}

/// Paints a description with the upper left corner of its box at a place of the page, which is in mm.
void paintDescription(QPainter& painter, Map& map, const CourseDescriptionSheetDrawing& drawing, const QPointF& top_left_mm, double pixel_per_mm, double factor)
{
	painter.save();
	painter.scale(pixel_per_mm, pixel_per_mm);
	painter.translate(top_left_mm);
	painter.scale(factor, factor);
	painter.translate(-drawing.box.topLeft());
	paintCourseDescriptions(&painter, &map, drawing.description, drawing.box.adjusted(-1.0, -1.0, 1.0, 1.0), pixel_per_mm * factor);
	painter.restore();
}

/// Paints a description on a page of paper: once at the upper left corner, or as often as the page holds it.
void paintPaperPage(QPainter& painter, Map& map, const CourseDescriptionSheetDrawing& drawing, const QSizeF& page_mm, double pixel_per_mm, bool fill)
{
	// A description which is larger than the page is made smaller.
	auto const factor = std::min({ 1.0, page_mm.width() / drawing.box.width(), page_mm.height() / drawing.box.height() });
	auto const size = drawing.box.size() * factor;
	auto const copies = fill ? courseDescriptionCopies(page_mm, size) : QSize(1, 1);
	for (int row = 0; row < copies.height(); ++row)
	{
		for (int column = 0; column < copies.width(); ++column)
		{
			QPointF const place(column * (size.width() + gap_mm), row * (size.height() + gap_mm));
			paintDescription(painter, map, drawing, place, pixel_per_mm, factor);
		}
	}
}

QPageLayout fitLayout(const QRectF& box)
{
	QSizeF const size(box.width() + 2 * gap_mm, box.height() + 2 * gap_mm);
	return QPageLayout(QPageSize(size, QPageSize::Millimeter, {}, QPageSize::ExactMatch), QPageLayout::Portrait, QMarginsF(0.0, 0.0, 0.0, 0.0), QPageLayout::Millimeter);
}

/// The descriptions which the options ask for, drawn; those which have none are named as skipped.
std::vector<CourseDescriptionSheetDrawing> drawSheets(const Map& map, const CourseDescriptionSheetOptions& options, CourseDescriptionSheetReport& report)
{
	std::vector<CourseDescriptionSheetDrawing> drawings;
	report.error = courseDescriptionSheetOptionsError(options);
	if (!report.error.isEmpty())
		return drawings;
	auto const& data = map.courseData();
	for (auto const& sheet : courseDescriptionSheets(data, options.courses, &report.skipped))
	{
		auto drawing = drawCourseDescriptionSheet(map, data, sheet, options);
		if (!drawing.drawn)
		{
			report.skipped.push_back(sheet.name);
			continue;
		}
		drawings.push_back(std::move(drawing));
		report.sheets.push_back(sheet.name);
	}
	if (drawings.empty())
		report.error = tr("There is no control description to print.");
	return drawings;
}

}  // namespace



QString courseDescriptionSheetOptionsError(const CourseDescriptionSheetOptions& options)
{
	if (options.box_size != 0.0 && !(options.box_size >= box_minimum_mm && options.box_size <= box_maximum_mm))
		return tr("The box size must be between %1 and %2 mm.").arg(box_minimum_mm).arg(box_maximum_mm);
	return {};
}


std::vector<CourseDescriptionSheet> courseDescriptionSheets(const CourseData& data, const QStringList& courses, QStringList* skipped)
{
	std::vector<CourseDescriptionSheet> sheets;
	auto names = courses;
	if (names.isEmpty())
	{
		for (auto const& course : data.courses)
			names.push_back(course.name);
	}
	for (auto const& name : qAsConst(names))
	{
		auto const* course = data.findCourse(name);
		// The sheets of the course maps say whether the course can be drawn, and name the variants of a relay.
		auto const map_sheets = courseMapSheets(data, name);
		if (!course || map_sheets.empty())
		{
			if (skipped)
				skipped->push_back(name);
			continue;
		}
		if (course->type == Course::Normal)
		{
			sheets.push_back({ name, name, {} });
			continue;
		}
		for (auto const& map_sheet : map_sheets)
			sheets.push_back({ map_sheet.name, name, map_sheet.sides.front().variant });
	}
	return sheets;
}


CourseDescriptionSheetDrawing drawCourseDescriptionSheet(const Map& map, const CourseData& data, const CourseDescriptionSheet& sheet, const CourseDescriptionSheetOptions& options)
{
	CourseDescriptionSheetDrawing result;
	if (!data.findCourse(sheet.course))
		return result;
	auto sheet_data = sheet.variant.leg > 0 ? withRelayVariant(data, sheet.course, sheet.variant) : data;
	if (options.box_size > 0.0)
		sheet_data.options.setValue(QLatin1Char('s'), QString::number(options.box_size, 'f', 2));
	auto title = options.own_title ? options.title : sheet_data.options.eventTitle();
	if (sheet.variant.leg > 0)
	{
		// The variant is said behind the title, as nothing else of a description names it.
		auto const code = courseVariantText(data, { sheet.course, -1, sheet.variant, {} });
		title = title.isEmpty() ? code : QString(title + QLatin1Char(' ') + code);
	}
	sheet_data.options.setValue(QLatin1Char('e'), title);
	
	result.description = drawCourseDescriptionAt(map, sheet_data, sheet.course, -1, QPointF(0.0, 0.0), options.in_text);
	for (auto& symbol : result.description.symbols)
		symbol->setHidden(false);
	for (auto const& layout : result.description.layouts)
	{
		for (auto const& block : layout.blocks)
			result.box = result.box.isValid() ? result.box.united(block) : block;
	}
	result.drawn = result.description.drawn && result.box.isValid() && result.box.width() > 0.0 && result.box.height() > 0.0;
	return result;
}


QSize courseDescriptionCopies(const QSizeF& page_mm, const QSizeF& description_mm)
{
	auto const count = [](double page, double size) {
		if (size <= 0.0)
			return 1;
		return std::max(1, int(std::floor((page + gap_mm) / (size + gap_mm) + 1e-9)));
	};
	return { count(page_mm.width(), description_mm.width()), count(page_mm.height(), description_mm.height()) };
}


QImage courseDescriptionSheetImage(Map& map, const CourseDescriptionSheet& sheet, const CourseDescriptionSheetOptions& options, double pixel_per_mm)
{
	if (!courseDescriptionSheetOptionsError(options).isEmpty() || pixel_per_mm <= 0.0)
		return {};
	auto const drawing = drawCourseDescriptionSheet(map, map.courseData(), sheet, options);
	if (!drawing.drawn)
		return {};
	QImage image(qRound((drawing.box.width() + 2 * gap_mm) * pixel_per_mm), qRound((drawing.box.height() + 2 * gap_mm) * pixel_per_mm), QImage::Format_ARGB32_Premultiplied);
	if (image.isNull())
		return {};
	image.fill(Qt::white);
	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing);
	paintDescription(painter, map, drawing, QPointF(gap_mm, gap_mm), pixel_per_mm, 1.0);
	return image;
}


CourseDescriptionSheetReport writeCourseDescriptionSheets(Map& map, const CourseDescriptionSheetOptions& options, const QString& path)
{
	CourseDescriptionSheetReport report;
	auto const drawings = drawSheets(map, options, report);
	if (drawings.empty())
		return report;
	
	auto const fit = options.page == CourseDescriptionSheetOptions::Fit;
	QPageLayout const paper(QPageSize(QPageSize::A4), QPageLayout::Portrait, QMarginsF(paper_margin_mm, paper_margin_mm, paper_margin_mm, paper_margin_mm), QPageLayout::Millimeter);
	{
		QPdfWriter writer(path);
		writer.setResolution(1200);
		writer.setCreator(QCoreApplication::applicationName());
		writer.setTitle(QFileInfo(path).completeBaseName());
		writer.setPageLayout(fit ? fitLayout(drawings.front().box) : paper);
		QPainter painter;
		if (!painter.begin(&writer))
		{
			report.error = tr("Cannot write the file \"%1\".").arg(path);
			QFile::remove(path);
			return report;
		}
		auto const pixel_per_mm = writer.logicalDpiX() / 25.4;
		for (std::size_t i = 0; i < drawings.size(); ++i)
		{
			if (i > 0)
			{
				if (fit)
					writer.setPageLayout(fitLayout(drawings[i].box));
				writer.newPage();
			}
			if (fit)
				paintDescription(painter, map, drawings[i], QPointF(gap_mm, gap_mm), pixel_per_mm, 1.0);
			else
				paintPaperPage(painter, map, drawings[i], QSizeF(writer.width(), writer.height()) / pixel_per_mm, pixel_per_mm, options.fill_page);
		}
		painter.end();
	}
	// QPdfWriter says nothing about a file which it could not open; there is then none.
	if (QFileInfo(path).size() <= 0)
	{
		report.error = tr("Cannot write the file \"%1\".").arg(path);
		return report;
	}
	report.ok = true;
	return report;
}


CourseDescriptionSheetReport printCourseDescriptionSheets(Map& map, const CourseDescriptionSheetOptions& options, QPagedPaintDevice* printer)
{
	CourseDescriptionSheetReport report;
	if (!printer)
	{
		report.error = tr("No printer.");
		return report;
	}
	auto const drawings = drawSheets(map, options, report);
	if (drawings.empty())
		return report;
	
	QPainter painter;
	if (!painter.begin(printer))
	{
		report.error = tr("Cannot print the control descriptions.");
		return report;
	}
	auto const pixel_per_mm = printer->logicalDpiX() / 25.4;
	for (std::size_t i = 0; i < drawings.size(); ++i)
	{
		if (i > 0 && !printer->newPage())
		{
			report.error = tr("Cannot print the control descriptions.");
			return report;
		}
		paintPaperPage(painter, map, drawings[i], QSizeF(printer->width(), printer->height()) / pixel_per_mm, pixel_per_mm, options.fill_page);
	}
	painter.end();
	report.ok = true;
	return report;
}


}  // namespace OpenOrienteering
