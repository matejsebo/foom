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


#include <cmath>
#include <cstddef>
#include <vector>

#include <Qt>
#include <QtGlobal>
#include <QtTest>
#include <QByteArray>
#include <QCheckBox>
#include <QColor>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLatin1Char>
#include <QLatin1String>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMarginsF>
#include <QObject>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QPixmap>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>

#include "global.h"
#include "test_config.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/map_coord.h"
#include "core/objects/object.h"
#include "core/objects/text_object.h"
#include "core/symbols/point_symbol.h"
#include "core/symbols/symbol.h"
#include "course/course_data.h"
#include "course/course_description.h"
#include "course/course_description_sheet.h"
#include "course/course_storage.h"
#include "course/course_symbols.h"
#include "fileformats/file_import_export.h"
#include "fileformats/xml_file_format.h"
#include "gui/main_window.h"
#include "gui/map/course_descriptions_dialog.h"
#include "gui/map/map_editor.h"
#include "undo/object_undo.h"

using namespace OpenOrienteering;


namespace {

/// A course of items which are written as the OCD records have them.
Course courseOf(const char* name, const char* items, Course::Type type = Course::Normal, int legs = 0)
{
	Course course;
	course.name = QString::fromLatin1(name);
	course.type = type;
	course.legs = legs;
	for (auto const& word : QString::fromLatin1(items).split(QLatin1Char(' '), QString::SkipEmptyParts))
	{
		CourseItem item;
		auto const first = word.at(0);
		if (word == QLatin1String("g"))
			item.type = CourseItem::MapExchange;
		else if (word == QLatin1String("v"))
			item.type = CourseItem::ForkBranch;
		else if (word == QLatin1String("q"))
			item.type = CourseItem::TeamForkEnd;
		else if (first == QLatin1Char('r'))
		{
			item.type = CourseItem::TeamForkBegin;
			item.count = word.mid(1).toInt();
		}
		else
		{
			item.type = first == QLatin1Char('S') ? CourseItem::Start
			            : first == QLatin1Char('F') ? CourseItem::Finish : CourseItem::Control;
			item.code = word;
		}
		course.items.push_back(item);
	}
	return course;
}

PointSymbol* addSymbol(Map& map, int number, Symbol::CourseRole role, const MapColor* colour)
{
	auto* symbol = new PointSymbol();
	symbol->setNumberComponent(0, number);
	symbol->setCourseRole(role);
	symbol->setInnerColor(colour);
	symbol->setInnerRadius(1000);
	map.addSymbol(symbol, map.getNumSymbols());
	return symbol;
}

void drawPoint(Map& map, const Symbol* symbol, double x, double y)
{
	auto* object = new PointObject(symbol);
	object->setPosition(MapCoordF(x, y));
	auto const index = map.addObject(object);
	auto* step = new DeleteObjectsUndoStep(&map);
	step->addObject(index);
	map.push(step);
}

/// A map with the starts S1 and S2, the controls 31 and 32 and the finish F1, without a
/// description object and without description symbols, and with the courses A, X, R and Broken.
void fillMap(Map& map)
{
	map.setScaleDenominator(10000);
	auto* purple = new MapColor(QStringLiteral("Purple"), 0);
	purple->setRgb(QColor(160, 51, 240));
	purple->setCmykFromRgb();
	map.addColor(purple, 0);
	
	auto* start = addSymbol(map, 701, Symbol::CourseStart, purple);
	auto* control = addSymbol(map, 703, Symbol::CourseControl, purple);
	auto* finish = addSymbol(map, 706, Symbol::CourseFinish, purple);
	drawPoint(map, start, 0.0, 0.0);
	drawPoint(map, control, 10.0, 0.0);
	drawPoint(map, control, 20.0, 0.0);
	drawPoint(map, start, 20.0, 10.0);
	drawPoint(map, finish, 30.0, 0.0);
	
	auto data = map.courseData();
	data.options.setValue(QLatin1Char('e'), QStringLiteral("Spring Cup"));
	data.courses.push_back(courseOf("A", "S1 31 32 F1"));
	data.courses.push_back(courseOf("X", "S1 31 g S2 32 F1"));
	data.courses.push_back(courseOf("R", "S1 r2 v 31 v 32 q F1", Course::Relay, 2));
	data.courses.push_back(courseOf("Broken", "S1 r2 v 31 v 32 F1", Course::Relay, 2));
	CourseClass entry;
	entry.name = QStringLiteral("H21");
	entry.course = QStringLiteral("A");
	data.classes.push_back(entry);
	changeCourseData(map, data);
}

/// Upstream's symbol set in the source folder.
QString setPath()
{
	return QDir(QString::fromUtf8(MAPPER_TEST_SOURCE_DIR)).absoluteFilePath(QStringLiteral("../symbol sets/10000/Course_Design_10000.omap"));
}

QStringList namesOf(const std::vector<CourseDescriptionSheet>& sheets)
{
	QStringList names;
	for (auto const& sheet : sheets)
		names.push_back(sheet.name);
	return names;
}

QStringList names(std::initializer_list<const char*> list)
{
	QStringList result;
	for (auto const* name : list)
		result.push_back(QString::fromLatin1(name));
	return result;
}

/// The sizes of the pages of a PDF file, in points.
std::vector<QSize> pagesOf(const QString& path)
{
	std::vector<QSize> pages;
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return pages;
	auto const pdf = file.readAll();
	if (!pdf.startsWith("%PDF"))
		return pages;
	QRegularExpression box(QStringLiteral("/MediaBox \\[0 0 ([0-9.]+) ([0-9.]+)\\]"));
	auto matches = box.globalMatch(QString::fromLatin1(pdf.constData(), pdf.size()));
	while (matches.hasNext())
	{
		auto const match = matches.next();
		pages.emplace_back(qRound(match.captured(1).toDouble()), qRound(match.captured(2).toDouble()));
	}
	return pages;
}

/// A size in mm as the points of a page.
QSize points(double width_mm, double height_mm)
{
	return { qRound(width_mm / 25.4 * 72.0), qRound(height_mm / 25.4 * 72.0) };
}

bool nearly(const QSize& a, const QSize& b)
{
	return std::abs(a.width() - b.width()) <= 1 && std::abs(a.height() - b.height()) <= 1;
}

bool isDark(const QImage& image, int x, int y)
{
	return qGray(image.pixel(x, y)) < 128;
}

bool isWhite(const QImage& image, int x, int y)
{
	return qGray(image.pixel(x, y)) > 250;
}

int runJob(const QString& folder, const QJsonArray& steps, QByteArray& output)
{
	auto const job_path = QDir(folder).absoluteFilePath(QStringLiteral("job.json"));
	{
		QFile job_file(job_path);
		if (!job_file.open(QIODevice::WriteOnly | QIODevice::Truncate))
			return -1;
		job_file.write(QJsonDocument(QJsonObject{ { QStringLiteral("steps"), steps } }).toJson());
	}
	QProcess process;
	auto env = QProcessEnvironment::systemEnvironment();
	env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
	process.setProcessEnvironment(env);
	process.start(QString::fromUtf8(FOOM_CLI_EXECUTABLE), { QStringLiteral("--run"), job_path });
	if (!process.waitForFinished(120000))
		return -1;
	output = process.readAllStandardOutput() + process.readAllStandardError();
	return process.exitCode();
}

}  // namespace



/**
 * @test Tests the sheets of control descriptions: which descriptions there
 * are, what is drawn, the pages and the dialog.
 *
 * See the design notes, "A sheet of control descriptions".
 */
class CourseDescriptionSheetTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase();
	void sheetsTest();
	void headFitsTest();
	void drawingTest();
	void imageTest();
	void pdfTest();
	void runnerTest();
	void dialogTest();
};


void CourseDescriptionSheetTest::initTestCase()
{
	Q_INIT_RESOURCE(resources);
	doStaticInitializations();
}


/// Accept (1)
void CourseDescriptionSheetTest::sheetsTest()
{
	Map map;
	fillMap(map);
	auto const& data = map.courseData();
	QVERIFY(data.findObject(QStringLiteral("S2")) && data.findObject(QStringLiteral("32")) && data.findObject(QStringLiteral("F1")));
	
	QStringList skipped;
	auto sheets = courseDescriptionSheets(data, {}, &skipped);
	QCOMPARE(namesOf(sheets), names({ "A", "X", "R.1A", "R.1B", "R.2A", "R.2B" }));
	QCOMPARE(skipped, names({ "Broken" }));
	QCOMPARE(sheets[0].variant.leg, 0);
	QCOMPARE(sheets[2].course, QStringLiteral("R"));
	QCOMPARE(sheets[2].variant.leg, 1);
	QCOMPARE(sheets[5].variant.leg, 2);
	
	skipped.clear();
	sheets = courseDescriptionSheets(data, names({ "X", "Nowhere", "A" }), &skipped);
	QCOMPARE(namesOf(sheets), names({ "X", "A" }));
	QCOMPARE(skipped, names({ "Nowhere" }));
	
	QVERIFY(courseDescriptionSheetOptionsError({}).isEmpty());
	CourseDescriptionSheetOptions options;
	for (auto size : { 3.0, 7.0, 20.0 })
	{
		options.box_size = size;
		QVERIFY(courseDescriptionSheetOptionsError(options).isEmpty());
	}
	for (auto size : { 2.0, 25.0, -6.0 })
	{
		options.box_size = size;
		QVERIFY(!courseDescriptionSheetOptionsError(options).isEmpty());
	}
	
	QCOMPARE(courseDescriptionCopies(QSizeF(190.0, 277.0), QSizeF(51.0, 36.0)), QSize(3, 6));
	QCOMPARE(courseDescriptionCopies(QSizeF(190.0, 277.0), QSizeF(92.5, 277.0)), QSize(2, 1));
	QCOMPARE(courseDescriptionCopies(QSizeF(190.0, 277.0), QSizeF(200.0, 300.0)), QSize(1, 1));
}


/// A text of the head which is wider than its cells is made smaller, also when the map's symbols draw it.
void CourseDescriptionSheetTest::headFitsTest()
{
	Map map;
	fillMap(map);
	QVERIFY(addCourseSymbols(map, setPath()).loaded);
	auto const long_name = QStringLiteral("Thorn Yard Relay");
	auto data = map.courseData();
	data.courses.push_back(courseOf("Thorn Yard Relay", "S1 31 32 F1"));
	changeCourseData(map, data);
	data = map.courseData();

	// The text object of a text of the head, and the width of its cells.
	struct Head
	{
		TextObject* object = nullptr;
		double width = 0.0;
	};
	auto const headOf = [](CourseDescriptionSheetDrawing& drawing, const QString& text) {
		Head head;
		for (auto const& layout_text : drawing.description.layouts.front().texts)
		{
			if (layout_text.text == text)
				head.width = layout_text.width;
		}
		for (auto const& object : drawing.description.objects)
		{
			if (object->getType() == Object::Text && object->asText()->getText() == text)
				head.object = object->asText();
		}
		if (head.object)
			head.object->update();
		return head;
	};

	// The course X has no class, so its own name stands in the head.
	auto sheets = courseDescriptionSheets(data, { QStringLiteral("X") });
	QCOMPARE(int(sheets.size()), 1);
	auto short_drawing = drawCourseDescriptionSheet(map, data, sheets[0], {});
	QVERIFY(short_drawing.drawn);
	QVERIFY(!short_drawing.description.plain.front());
	auto const short_head = headOf(short_drawing, QStringLiteral("X"));
	QVERIFY(short_head.object && short_head.width > 0.0);

	sheets = courseDescriptionSheets(data, { long_name });
	QCOMPARE(int(sheets.size()), 1);
	auto long_drawing = drawCourseDescriptionSheet(map, data, sheets[0], {});
	QVERIFY(long_drawing.drawn);
	auto const long_head = headOf(long_drawing, long_name);
	QVERIFY(long_head.object && long_head.width > 0.0);
	QCOMPARE(long_head.width, short_head.width);

	// The name as the symbol of the short name would draw it is wider than the cells.
	TextObject natural(short_head.object->getSymbol());
	natural.setAnchorPosition(MapCoordF(0.0, 0.0));
	natural.setHorizontalAlignment(TextObject::AlignHCenter);
	natural.setVerticalAlignment(TextObject::AlignBaseline);
	natural.setText(long_name);
	natural.update();
	if (natural.getExtent().width() <= long_head.width)
		QSKIP("The font of this platform gives the text no width.");

	QVERIFY2(long_head.object->getExtent().width() <= long_head.width,
	         qPrintable(QStringLiteral("%1 mm in %2 mm").arg(long_head.object->getExtent().width()).arg(long_head.width)));
	// Not smaller than it has to be: it fills more than half of its cells.
	QVERIFY(long_head.object->getExtent().width() > long_head.width / 2);
	// A name which fits is drawn as large as ever.
	QVERIFY(short_head.object->getExtent().width() < short_head.width);
	QVERIFY(long_head.object->getSymbol() != short_head.object->getSymbol());
}


/// Accept (2)
void CourseDescriptionSheetTest::drawingTest()
{
	Map map;
	fillMap(map);
	auto const before = map.courseData();
	auto const sheets = courseDescriptionSheets(before, {});
	QCOMPARE(int(sheets.size()), 6);
	
	// In symbols, with the box and the title of the course options.
	CourseDescriptionSheetOptions options;
	auto drawing = drawCourseDescriptionSheet(map, before, sheets[0], options);
	QVERIFY(drawing.drawn);
	QCOMPARE(int(drawing.description.layouts.size()), 1);
	QVERIFY(!drawing.description.layouts[0].in_text);
	QVERIFY(std::abs(drawing.box.left()) < 1e-6 && std::abs(drawing.box.top()) < 1e-6);
	QVERIFY2(std::abs(drawing.box.width() - 51.0) < 1e-6, qPrintable(QString::number(drawing.box.width())));
	QVERIFY2(std::abs(drawing.box.height() - 36.0) < 1e-6, qPrintable(QString::number(drawing.box.height())));
	QCOMPARE(drawing.description.layouts[0].texts.front().text, QStringLiteral("Spring Cup"));
	
	// A box and a title of its own.
	options.box_size = 7.0;
	options.own_title = true;
	options.title = QStringLiteral("Night race");
	drawing = drawCourseDescriptionSheet(map, before, sheets[0], options);
	QVERIFY(drawing.drawn);
	QVERIFY(std::abs(drawing.box.width() - 59.5) < 1e-6);
	QVERIFY(std::abs(drawing.box.height() - 42.0) < 1e-6);
	QCOMPARE(drawing.description.layouts[0].texts.front().text, QStringLiteral("Night race"));
	
	// The whole of a course with a map exchange is one description.
	options = {};
	drawing = drawCourseDescriptionSheet(map, before, sheets[1], options);
	QVERIFY(drawing.drawn);
	auto const rows_of_x = int(describeCourse(map, before, QStringLiteral("X")).rows.size());
	QCOMPARE(rows_of_x, 6);
	QVERIFY(std::abs(drawing.box.height() - 6.0 * (2 + rows_of_x)) < 1e-6);
	
	// In text.
	options.in_text = true;
	drawing = drawCourseDescriptionSheet(map, before, sheets[0], options);
	QVERIFY(drawing.drawn);
	QVERIFY(drawing.description.layouts[0].in_text);
	QCOMPARE(int(drawing.description.layouts[0].texts.size()), 3 + 4);
	QCOMPARE(drawing.description.layouts[0].texts.front().text, QStringLiteral("Spring Cup"));
	QVERIFY(drawing.box.width() > 10.0 && drawing.box.height() > 6.0 * 6);
	
	// A variant of a relay: its controls, and its code behind the title.
	options = {};
	drawing = drawCourseDescriptionSheet(map, before, sheets[2], options);
	QVERIFY(drawing.drawn);
	QVERIFY(std::abs(drawing.box.height() - 6.0 * (2 + 3)) < 1e-6);
	QStringList texts;
	for (auto const& text : drawing.description.layouts[0].texts)
		texts.push_back(text.text);
	QCOMPARE(texts.front(), QStringLiteral("Spring Cup 1A"));
	QVERIFY(texts.contains(QStringLiteral("31")) && !texts.contains(QStringLiteral("32")));
	drawing = drawCourseDescriptionSheet(map, before, sheets[3], options);
	texts.clear();
	for (auto const& text : drawing.description.layouts[0].texts)
		texts.push_back(text.text);
	QCOMPARE(texts.front(), QStringLiteral("Spring Cup 1B"));
	QVERIFY(texts.contains(QStringLiteral("32")) && !texts.contains(QStringLiteral("31")));
	
	// What is not there is not drawn, and the map is as it was.
	QVERIFY(!drawCourseDescriptionSheet(map, before, { QStringLiteral("Nowhere"), QStringLiteral("Nowhere"), {} }, options).drawn);
	QVERIFY(map.courseData() == before);
}


/// Accept (3)
void CourseDescriptionSheetTest::imageTest()
{
	Map map;
	fillMap(map);
	auto const sheets = courseDescriptionSheets(map.courseData(), {});
	CourseDescriptionSheetOptions options;
	auto image = courseDescriptionSheetImage(map, sheets[0], options, 10.0);
	QCOMPARE(image.size(), QSize(610, 460));
	// The frame begins 5 mm from the edges; outside it the page is white.
	QVERIFY(isWhite(image, 20, 20));
	QVERIFY(isWhite(image, 590, 440));
	QVERIFY(isDark(image, 50, 230));
	QVERIFY(isDark(image, 560, 230));
	QVERIFY(isDark(image, 300, 50));
	QVERIFY(isDark(image, 300, 410));
	
	options.box_size = 7.0;
	image = courseDescriptionSheetImage(map, sheets[0], options, 10.0);
	QCOMPARE(image.size(), QSize(695, 520));
	
	options.box_size = 2.0;
	QVERIFY(courseDescriptionSheetImage(map, sheets[0], options, 10.0).isNull());
	options = {};
	QVERIFY(courseDescriptionSheetImage(map, { QStringLiteral("Nowhere"), QStringLiteral("Nowhere"), {} }, options, 10.0).isNull());
}


/// Accept (4)
void CourseDescriptionSheetTest::pdfTest()
{
	Map map;
	fillMap(map);
	QTemporaryDir dir;
	QVERIFY(dir.isValid());
	auto const folder = QDir(dir.path());
	
	// A page for every description, as large as the description with 5 mm around it.
	CourseDescriptionSheetOptions options;
	options.courses = names({ "A", "X", "Broken" });
	auto path = folder.absoluteFilePath(QStringLiteral("fit.pdf"));
	auto report = writeCourseDescriptionSheets(map, options, path);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.sheets, names({ "A", "X" }));
	QCOMPARE(report.skipped, names({ "Broken" }));
	auto pages = pagesOf(path);
	QCOMPARE(int(pages.size()), 2);
	QVERIFY2(nearly(pages[0], points(61.0, 46.0)), qPrintable(QStringLiteral("%1 x %2").arg(pages[0].width()).arg(pages[0].height())));
	QVERIFY2(nearly(pages[1], points(61.0, 58.0)), qPrintable(QStringLiteral("%1 x %2").arg(pages[1].width()).arg(pages[1].height())));
	
	// On A4, also with as many copies as the page holds.
	options.page = CourseDescriptionSheetOptions::A4;
	options.fill_page = true;
	path = folder.absoluteFilePath(QStringLiteral("a4.pdf"));
	report = writeCourseDescriptionSheets(map, options, path);
	QVERIFY2(report.ok, qPrintable(report.error));
	pages = pagesOf(path);
	QCOMPARE(int(pages.size()), 2);
	QVERIFY(nearly(pages[0], QSize(595, 842)) && nearly(pages[1], QSize(595, 842)));
	auto const one_copy = [&] {
		options.fill_page = false;
		auto const single = folder.absoluteFilePath(QStringLiteral("a4-one.pdf"));
		return writeCourseDescriptionSheets(map, options, single).ok ? QFileInfo(single).size() : qint64(-1);
	}();
	QVERIFY(one_copy > 0);
	// Eighteen copies are more to write than one.
	QVERIFY(QFileInfo(path).size() > one_copy);
	
	// All courses, the variants of the relay among them, in text.
	options = {};
	options.in_text = true;
	path = folder.absoluteFilePath(QStringLiteral("text.pdf"));
	report = writeCourseDescriptionSheets(map, options, path);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.sheets, names({ "A", "X", "R.1A", "R.1B", "R.2A", "R.2B" }));
	QCOMPARE(int(pagesOf(path).size()), 6);
	
	// On the paper of a device with pages.
	path = folder.absoluteFilePath(QStringLiteral("printed.pdf"));
	{
		QPdfWriter writer(path);
		writer.setPageLayout(QPageLayout(QPageSize(QPageSize::A5), QPageLayout::Portrait, QMarginsF(10.0, 10.0, 10.0, 10.0), QPageLayout::Millimeter));
		options = {};
		options.courses = names({ "A", "X" });
		report = printCourseDescriptionSheets(map, options, &writer);
		QVERIFY2(report.ok, qPrintable(report.error));
		QCOMPARE(report.sheets, names({ "A", "X" }));
	}
	pages = pagesOf(path);
	QCOMPARE(int(pages.size()), 2);
	QVERIFY(nearly(pages[0], QSize(420, 595)));
	
	// Refused, and nothing written.
	options = {};
	options.courses = names({ "Broken", "Nowhere" });
	path = folder.absoluteFilePath(QStringLiteral("none.pdf"));
	report = writeCourseDescriptionSheets(map, options, path);
	QVERIFY(!report.ok && !report.error.isEmpty());
	QCOMPARE(report.skipped, names({ "Broken", "Nowhere" }));
	QVERIFY(!QFileInfo::exists(path));
	
	options = {};
	options.box_size = 30.0;
	report = writeCourseDescriptionSheets(map, options, path);
	QVERIFY(!report.ok && !report.error.isEmpty());
	QVERIFY(!QFileInfo::exists(path));
	
	options = {};
	path = folder.absoluteFilePath(QStringLiteral("no-such-folder/x.pdf"));
	report = writeCourseDescriptionSheets(map, options, path);
	QVERIFY(!report.ok && !report.error.isEmpty());
	QVERIFY(!QFileInfo::exists(path));
}


/// Accept (5)
void CourseDescriptionSheetTest::runnerTest()
{
	QVERIFY2(QFileInfo::exists(QString::fromUtf8(FOOM_CLI_EXECUTABLE)), FOOM_CLI_EXECUTABLE);
	QTemporaryDir dir;
	QVERIFY(dir.isValid());
	auto const folder = QDir(dir.path());
	auto const map_path = folder.absoluteFilePath(QStringLiteral("event.foom"));
	{
		Map map;
		fillMap(map);
		XMLFileFormat format;
		auto exporter = format.makeExporter(map_path, &map, nullptr);
		QVERIFY(exporter && exporter->doExport());
	}
	QJsonObject const open{ { QStringLiteral("step"), QStringLiteral("open") }, { QStringLiteral("path"), map_path } };
	auto const step = QStringLiteral("export-course-descriptions");
	
	QByteArray output;
	QJsonArray steps{ open };
	steps.push_back(QJsonObject{ { QStringLiteral("step"), step },
	                             { QStringLiteral("path"), QStringLiteral("descriptions.pdf") },
	                             { QStringLiteral("courses"), QJsonArray{ QStringLiteral("A"), QStringLiteral("X") } },
	                             { QStringLiteral("text"), true },
	                             { QStringLiteral("title"), QStringLiteral("Night race") },
	                             { QStringLiteral("box_size"), 7 } });
	steps.push_back(QJsonObject{ { QStringLiteral("step"), step },
	                             { QStringLiteral("path"), QStringLiteral("all.pdf") },
	                             { QStringLiteral("page"), QStringLiteral("a4") },
	                             { QStringLiteral("fill"), true } });
	QVERIFY2(runJob(dir.path(), steps, output) == 0, output.constData());
	QVERIFY2(output.contains("\"pages\":2"), output.constData());
	QVERIFY2(output.contains("\"pages\":6"), output.constData());
	QVERIFY2(output.contains("Broken"), output.constData());
	QCOMPARE(int(pagesOf(folder.absoluteFilePath(QStringLiteral("descriptions.pdf"))).size()), 2);
	auto const pages = pagesOf(folder.absoluteFilePath(QStringLiteral("all.pdf")));
	QCOMPARE(int(pages.size()), 6);
	QVERIFY(nearly(pages[0], QSize(595, 842)));
	
	// What is wrong in a job is found before anything runs.
	steps = { open, QJsonObject{ { QStringLiteral("step"), step }, { QStringLiteral("path"), QStringLiteral("bad.pdf") }, { QStringLiteral("box_size"), 30 } } };
	QVERIFY2(runJob(dir.path(), steps, output) == 2, output.constData());
	QVERIFY2(output.contains("box size"), output.constData());
	steps = { open, QJsonObject{ { QStringLiteral("step"), step }, { QStringLiteral("path"), QStringLiteral("bad.pdf") }, { QStringLiteral("fill"), true } } };
	QVERIFY2(runJob(dir.path(), steps, output) == 2, output.constData());
	QVERIFY2(output.contains("fill"), output.constData());
	steps = { open, QJsonObject{ { QStringLiteral("step"), step }, { QStringLiteral("path"), QStringLiteral("bad.pdf") }, { QStringLiteral("paper"), QStringLiteral("a4") } } };
	QVERIFY2(runJob(dir.path(), steps, output) == 2, output.constData());
	QVERIFY(!folder.exists(QStringLiteral("bad.pdf")));
	
	// A course which is not there leaves the step without a description: it fails.
	steps = { open, QJsonObject{ { QStringLiteral("step"), step }, { QStringLiteral("path"), QStringLiteral("bad.pdf") }, { QStringLiteral("courses"), QJsonArray{ QStringLiteral("Nowhere") } } } };
	QVERIFY2(runJob(dir.path(), steps, output) == 1, output.constData());
}


/// Accept (6)
void CourseDescriptionSheetTest::dialogTest()
{
	auto* map = new Map();
	fillMap(*map);
	auto* window = new MainWindow();
	auto* editor = new MapEditorController(MapEditorController::MapEditor, map);
	window->setController(editor);
	QVERIFY(editor->getAction("course-descriptions"));
	
	CourseDescriptionsDialog dialog(map);
	auto* courses = dialog.findChild<QListWidget*>(QStringLiteral("course-descriptions-courses"));
	auto* symbols = dialog.findChild<QRadioButton*>(QStringLiteral("course-descriptions-symbols"));
	auto* text = dialog.findChild<QRadioButton*>(QStringLiteral("course-descriptions-text"));
	auto* title = dialog.findChild<QLineEdit*>(QStringLiteral("course-descriptions-title"));
	auto* box = dialog.findChild<QDoubleSpinBox*>(QStringLiteral("course-descriptions-box"));
	auto* fill = dialog.findChild<QCheckBox*>(QStringLiteral("course-descriptions-fill"));
	auto* preview = dialog.findChild<QLabel*>(QStringLiteral("course-descriptions-preview"));
	QVERIFY(courses && symbols && text && title && box && fill && preview);
	QVERIFY(dialog.findChild<QPushButton*>(QStringLiteral("course-descriptions-print")));
	QVERIFY(dialog.findChild<QPushButton*>(QStringLiteral("course-descriptions-pdf")));
	
	// As the dialog opens.
	QCOMPARE(courses->count(), 4);
	for (int row = 0; row < courses->count(); ++row)
		QCOMPARE(courses->item(row)->checkState(), Qt::Checked);
	QVERIFY(symbols->isChecked() && !text->isChecked() && !fill->isChecked());
	QCOMPARE(title->text(), QStringLiteral("Spring Cup"));
	QCOMPARE(box->value(), 6.0);
	auto options = dialog.options();
	QCOMPARE(options.courses, names({ "A", "X", "R", "Broken" }));
	QVERIFY(!options.in_text && options.own_title && !options.fill_page);
	QCOMPARE(options.title, QStringLiteral("Spring Cup"));
	QCOMPARE(options.box_size, 6.0);
	QCOMPARE(options.page, CourseDescriptionSheetOptions::Fit);
	
	// The preview is the description of the current course, as the options have it.
	QCOMPARE(dialog.previewedSheet(), QStringLiteral("A"));
	QVERIFY(preview->pixmap() && !preview->pixmap()->isNull());
	QCOMPARE(preview->pixmap()->size(), QSize(305, 230));
	box->setValue(7.0);
	QVERIFY(preview->pixmap()->width() > 305);
	box->setValue(6.0);
	courses->setCurrentRow(2);
	QCOMPARE(dialog.previewedSheet(), QStringLiteral("R.1A"));
	courses->setCurrentRow(3);
	QVERIFY(dialog.previewedSheet().isEmpty());
	QVERIFY(!preview->text().isEmpty());
	
	text->setChecked(true);
	title->setText(QStringLiteral("Night race"));
	fill->setChecked(true);
	options = dialog.options();
	QVERIFY(options.in_text && options.fill_page);
	QCOMPARE(options.title, QStringLiteral("Night race"));
	QCOMPARE(options.page, CourseDescriptionSheetOptions::A4);
	fill->setChecked(false);
	
	// The file has the descriptions of the checked courses.
	QTemporaryDir folder;
	QVERIFY(folder.isValid());
	auto const path = QDir(folder.path()).absoluteFilePath(QStringLiteral("d.pdf"));
	courses->item(2)->setCheckState(Qt::Unchecked);
	auto report = dialog.savePdf(path);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.sheets, names({ "A", "X" }));
	QCOMPARE(report.skipped, names({ "Broken" }));
	QCOMPARE(int(pagesOf(path).size()), 2);
	
	for (int row = 0; row < courses->count(); ++row)
		courses->item(row)->setCheckState(Qt::Unchecked);
	report = dialog.savePdf(QDir(folder.path()).absoluteFilePath(QStringLiteral("e.pdf")));
	QVERIFY(!report.ok && !report.error.isEmpty());
	QVERIFY(!QFileInfo::exists(QDir(folder.path()).absoluteFilePath(QStringLiteral("e.pdf"))));
	
	window->deleteLater();
}


/*
 * We don't need a real GUI window.
 */
namespace {
	auto Q_DECL_UNUSED qpa_selected = qputenv("QT_QPA_PLATFORM", "offscreen");  // clazy:exclude=non-pod-global-static
}


QTEST_MAIN(CourseDescriptionSheetTest)
#include "course_description_sheet_t.moc"  // IWYU pragma: keep
