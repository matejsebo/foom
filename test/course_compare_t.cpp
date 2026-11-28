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


#include <vector>

#include <Qt>
#include <QtGlobal>
#include <QtTest>
#include <QByteArray>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLatin1Char>
#include <QLatin1String>
#include <QObject>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>

#include "global.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/map_coord.h"
#include "core/objects/object.h"
#include "core/objects/text_object.h"
#include "core/symbols/point_symbol.h"
#include "core/symbols/symbol.h"
#include "core/symbols/text_symbol.h"
#include "course/course_compare.h"
#include "course/course_data.h"
#include "course/course_storage.h"
#include "fileformats/file_import_export.h"
#include "fileformats/xml_file_format.h"
#include "gui/main_window.h"
#include "gui/map/course_compare_dialog.h"
#include "gui/map/map_editor.h"
#include "undo/object_undo.h"

using namespace OpenOrienteering;


namespace {

Course courseOf(const char* name, const char* codes, int climb = 0)
{
	Course course;
	course.name = QString::fromLatin1(name);
	course.climb_m = climb;
	// A climb which was entered is kept in a file.
	course.climb_manual = climb != 0;
	for (auto const& word : QString::fromLatin1(codes).split(QLatin1Char(' '), QString::SkipEmptyParts))
	{
		CourseItem item;
		auto const first = word.at(0);
		if (word == QLatin1String("k"))
			item.type = CourseItem::CrossingPoint;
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

CourseClass classOf(const char* name, const char* course, int runners)
{
	CourseClass entry;
	entry.name = QString::fromLatin1(name);
	entry.course = QString::fromLatin1(course);
	entry.runners = runners;
	return entry;
}

Object* drawPoint(Map& map, const Symbol* symbol, double x, double y)
{
	auto* object = new PointObject(symbol);
	object->setPosition(MapCoordF(x, y));
	auto const index = map.addObject(object);
	auto* step = new DeleteObjectsUndoStep(&map);
	step->addObject(index);
	map.push(step);
	return object;
}

const Symbol* symbolOf(const Map& map, int number)
{
	for (int i = 0; i < map.getNumSymbols(); ++i)
	{
		if (map.getSymbol(i)->getNumberComponent(0) == number)
			return map.getSymbol(i);
	}
	return nullptr;
}

/// A map with S1 at (0, 0), 31 at (10, 0), 32 at (20, 0) and F1 at (30, 0), the courses A, B and C,
/// the class H21 of A, and the event title Spring Cup.
void fillMap(Map& map)
{
	map.setScaleDenominator(10000);
	auto* purple = new MapColor(QStringLiteral("Purple"), 0);
	purple->setRgb(QColor(160, 51, 240));
	map.addColor(purple, 0);
	auto const add = [&map, purple](int number, Symbol::CourseRole role) {
		auto* symbol = new PointSymbol();
		symbol->setNumberComponent(0, number);
		symbol->setCourseRole(role);
		symbol->setInnerColor(purple);
		symbol->setInnerRadius(1000);
		map.addSymbol(symbol, map.getNumSymbols());
		return symbol;
	};
	auto* start = add(701, Symbol::CourseStart);
	auto* control = add(703, Symbol::CourseControl);
	auto* finish = add(706, Symbol::CourseFinish);
	auto* number = new TextSymbol();
	number->setNumberComponent(0, 704);
	number->setFontFamily(QStringLiteral("Arial"));
	number->setFontSize(4000);
	number->setColor(purple);
	map.addSymbol(number, map.getNumSymbols());
	
	drawPoint(map, start, 0.0, 0.0);
	drawPoint(map, control, 10.0, 0.0);
	drawPoint(map, control, 20.0, 0.0);
	drawPoint(map, finish, 30.0, 0.0);
	
	auto data = map.courseData();
	data.options.setValue(QLatin1Char('e'), QStringLiteral("Spring Cup"));
	data.courses.push_back(courseOf("A", "S1 31 32 F1", 40));
	data.courses.push_back(courseOf("B", "S1 k 32 F1"));
	data.courses.push_back(courseOf("C", "S1 31 F1"));
	data.classes.push_back(classOf("H21", "A", 40));
	changeCourseData(map, data);
}

/// Makes of the map the second file of the criteria.
void changeMap(Map& map)
{
	auto data = map.courseData();
	// 31 moved by half a mm, 32 with a description and a punching unit, a new control 33.
	map.findObject(data.findObject(QStringLiteral("31"))->object)->asPoint()->setPosition(MapCoordF(10.5, 0.0));
	drawPoint(map, symbolOf(map, 703), 20.0, 10.0);
	data = map.courseData();
	for (auto& object : data.objects)
	{
		if (object.code == QLatin1String("32"))
		{
			object.cell[CourseObject::ColumnD] = 1010;
			object.punch_ids = QStringList{ QStringLiteral("132") };
			object.text = QStringLiteral("Knoll");
		}
	}
	// A in another order with another climb, B without its crossing point, C gone, a new course D.
	data.courses.clear();
	data.courses.push_back(courseOf("A", "S1 32 31 F1", 55));
	data.courses.push_back(courseOf("B", "S1 32 F1"));
	data.courses.push_back(courseOf("D", "S1 33 F1"));
	data.courses[0].extra_km = 0.2;
	data.courses[0].extra_set = true;
	// H21 with other runners, a new class.
	data.classes[0].runners = 45;
	data.classes.push_back(classOf("D21", "D", -1));
	// The number of 31 has a place of its own in A.
	auto* text = new TextObject(symbolOf(map, 704));
	text->setAnchorPosition(MapCoordF(12.0, 2.0));
	text->setText(QStringLiteral("1"));
	map.addObject(text);
	CourseOverride number;
	number.course = QStringLiteral("A");
	number.what = CourseOverride::Number;
	number.code_from = QStringLiteral("31");
	number.object = text->uuid();
	data.overrides.push_back(number);
	data.options.setValue(QLatin1Char('e'), QStringLiteral("Autumn Cup"));
	data.options.setValue(QLatin1Char('s'), QStringLiteral("7.00"));
	changeCourseData(map, data);
}

QStringList textsOf(const CourseComparison& comparison, CourseDifference::Section section)
{
	QStringList texts;
	for (auto const& difference : comparison.differences)
	{
		if (difference.section == section)
			texts.push_back(difference.text);
	}
	return texts;
}

bool saveMap(Map& map, const QString& path)
{
	XMLFileFormat format;
	auto exporter = format.makeExporter(path, &map, nullptr);
	return exporter && exporter->doExport();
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
 * @test Tests the comparison of the courses of two files.
 *
 * See the design notes, "Compare files".
 */
class CourseCompareTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase();
	void equalTest();
	void differencesTest();
	void textTest();
	void runnerTest();
	void dialogTest();
};


void CourseCompareTest::initTestCase()
{
	Q_INIT_RESOURCE(resources);
	doStaticInitializations();
}


/// Accept (1)
void CourseCompareTest::equalTest()
{
	Map first;
	Map second;
	fillMap(first);
	fillMap(second);
	auto comparison = compareCourses(first, second);
	QVERIFY(comparison.isEqual());
	QVERIFY(comparison.differences.empty());
	auto const text = courseComparisonText(comparison);
	QCOMPARE(text.count(QStringLiteral("None.\n")), 5);
	QVERIFY(text.endsWith(QStringLiteral("Differences: 0\n")));
	for (auto const& section : courseComparisonSections())
		QVERIFY2(text.contains(QLatin1Char('\n') + section + QLatin1Char('\n')), qPrintable(section));
	
	// Another scale is said, and is no difference of the courses.
	second.setScaleDenominator(15000);
	comparison = compareCourses(first, second);
	QVERIFY(comparison.scales_differ && !comparison.isEqual());
	QVERIFY(comparison.differences.empty());
	QVERIFY(courseComparisonText(comparison).contains(QStringLiteral("The scales of the two maps differ")));
	
	// Two maps without courses are equal.
	Map empty_first;
	Map empty_second;
	QVERIFY(compareCourses(empty_first, empty_second).isEqual());
}


/// Accept (2)
void CourseCompareTest::differencesTest()
{
	Map first;
	Map second;
	fillMap(first);
	fillMap(second);
	changeMap(second);
	CourseComparisonOptions options;
	options.first_name = QStringLiteral("old.foom");
	options.second_name = QStringLiteral("new.foom");
	auto const comparison = compareCourses(first, second, options);
	QVERIFY(!comparison.isEqual());
	
	// The course objects.
	QCOMPARE(textsOf(comparison, CourseDifference::Objects), (QStringList{
	    QStringLiteral("31 lies 0.50 mm (5.0 m) apart."),
	    QStringLiteral("32: column D of the description differs: (nothing) | 1.010."),
	    QStringLiteral("32: the text differs: (nothing) | Knoll."),
	    QStringLiteral("32: the punching unit differs: (nothing) | 132."),
	    QStringLiteral("33 is in new.foom only."),
	}));
	// The courses.
	QCOMPARE(textsOf(comparison, CourseDifference::Courses), (QStringList{
	    QStringLiteral("A: the course differs: S1 31 32 F1 | S1 32 31 F1."),
	    QStringLiteral("A: the extra length differs: 0.000 km | 0.200 km."),
	    QStringLiteral("A: the climb differs: 40 m | 55 m."),
	    QStringLiteral("B: the course differs: S1 [crossing point] 32 F1 | S1 32 F1."),
	    QStringLiteral("C is in old.foom only."),
	    QStringLiteral("D is in new.foom only."),
	}));
	// The classes.
	QCOMPARE(textsOf(comparison, CourseDifference::Classes), (QStringList{
	    QStringLiteral("H21: the number of runners differs: 40 | 45."),
	    QStringLiteral("D21 is in new.foom only."),
	}));
	// The numbers and lines of single courses.
	QCOMPARE(textsOf(comparison, CourseDifference::Overrides), (QStringList{
	    QStringLiteral("The number of 31 in A has a place of its own in new.foom only."),
	}));
	// The options.
	QCOMPARE(textsOf(comparison, CourseDifference::Options), (QStringList{
	    QStringLiteral("The event title differs: Spring Cup | Autumn Cup."),
	    QStringLiteral("The box size of the control descriptions differs: (nothing) | 7.00."),
	}));
	QCOMPARE(comparison.count(CourseDifference::Objects), 5);
	QCOMPARE(comparison.count(CourseDifference::Courses), 6);
	QCOMPARE(int(comparison.differences.size()), 16);
	QCOMPARE(comparison.differences[0].subject, QStringLiteral("31"));
	
	// The other way round the names change places.
	auto const back = compareCourses(second, first, options);
	QCOMPARE(int(back.differences.size()), 16);
	QVERIFY(textsOf(back, CourseDifference::Objects).contains(QStringLiteral("33 is in old.foom only.")));
	QVERIFY(textsOf(back, CourseDifference::Courses).contains(QStringLiteral("A: the climb differs: 55 m | 40 m.")));
	
	// Within the tolerance a place is the same.
	options.tolerance_mm = 1.0;
	QCOMPARE(compareCourses(first, second, options).count(CourseDifference::Objects), 4);
	
	// A number which both files have at different places, and an object of a course object which is gone.
	Map third;
	fillMap(third);
	changeMap(third);
	auto data = third.courseData();
	third.findObject(data.overrides[0].object)->asText()->setAnchorPosition(MapCoordF(12.0, 5.0));
	third.deleteObject(third.findObject(data.findObject(QStringLiteral("33"))->object));
	options.tolerance_mm = 0.01;
	options.first_name = QStringLiteral("new.foom");
	options.second_name = QStringLiteral("third.foom");
	auto const moved = compareCourses(second, third, options);
	QCOMPARE(textsOf(moved, CourseDifference::Overrides), QStringList{ QStringLiteral("The number of 31 in A lies 3.00 mm (30.0 m) apart.") });
}


/// Accept (3)
void CourseCompareTest::textTest()
{
	Map first;
	Map second;
	fillMap(first);
	fillMap(second);
	changeMap(second);
	CourseComparisonOptions options;
	options.first_name = QStringLiteral("old.foom");
	options.second_name = QStringLiteral("new.foom");
	auto const text = courseComparisonText(compareCourses(first, second, options), options);
	auto const lines = text.split(QLatin1Char('\n'));
	QCOMPARE(lines[0], QStringLiteral("Comparison of the courses"));
	QCOMPARE(lines[1], QStringLiteral("old.foom | new.foom"));
	QCOMPARE(lines[2], QString());
	QCOMPARE(lines[3], QStringLiteral("Course objects"));
	QCOMPARE(lines[4], QStringLiteral("31 lies 0.50 mm (5.0 m) apart."));
	QVERIFY(lines.contains(QStringLiteral("Numbers and lines of single courses")));
	QVERIFY(!lines.contains(QStringLiteral("None.")));
	QVERIFY(text.endsWith(QStringLiteral("\nDifferences: 16\n")));
	// Without names the files are the first and the second.
	QVERIFY(courseComparisonText(compareCourses(first, second)).contains(QStringLiteral("33 is in the second file only.")));
}


/// Accept (4)
void CourseCompareTest::runnerTest()
{
	QVERIFY2(QFileInfo::exists(QString::fromUtf8(FOOM_CLI_EXECUTABLE)), FOOM_CLI_EXECUTABLE);
	QTemporaryDir dir;
	QVERIFY(dir.isValid());
	auto const folder = QDir(dir.path());
	{
		Map first;
		Map second;
		fillMap(first);
		fillMap(second);
		changeMap(second);
		QVERIFY(saveMap(first, folder.absoluteFilePath(QStringLiteral("old.foom"))));
		QVERIFY(saveMap(second, folder.absoluteFilePath(QStringLiteral("new.foom"))));
	}
	QJsonObject const open{ { QStringLiteral("step"), QStringLiteral("open") }, { QStringLiteral("path"), QStringLiteral("old.foom") } };
	auto const step = QStringLiteral("compare-courses");
	
	QByteArray output;
	QJsonArray steps{ open, QJsonObject{ { QStringLiteral("step"), step }, { QStringLiteral("path"), QStringLiteral("new.foom") }, { QStringLiteral("out"), QStringLiteral("diff.txt") } } };
	QVERIFY2(runJob(dir.path(), steps, output) == 0, output.constData());
	QVERIFY2(output.contains("\"differences\":16"), output.constData());
	QVERIFY2(output.contains("\"objects\":5"), output.constData());
	QVERIFY2(output.contains("\"courses\":6"), output.constData());
	QFile file(folder.absoluteFilePath(QStringLiteral("diff.txt")));
	QVERIFY(file.open(QIODevice::ReadOnly));
	auto const text = QString::fromUtf8(file.readAll());
	QVERIFY(text.contains(QStringLiteral("old.foom | new.foom")));
	QVERIFY(text.contains(QStringLiteral("C is in old.foom only.")));
	QVERIFY(text.contains(QStringLiteral("31 lies 0.50 mm (5.0 m) apart.")));
	
	// A file with itself, and with a tolerance; no text is written without `out`.
	steps = { open, QJsonObject{ { QStringLiteral("step"), step }, { QStringLiteral("path"), QStringLiteral("old.foom") } },
	          QJsonObject{ { QStringLiteral("step"), step }, { QStringLiteral("path"), QStringLiteral("new.foom") }, { QStringLiteral("tolerance"), 1 } } };
	QVERIFY2(runJob(dir.path(), steps, output) == 0, output.constData());
	QVERIFY2(output.contains("\"differences\":0"), output.constData());
	QVERIFY2(output.contains("\"differences\":15"), output.constData());
	
	// What is wrong in a job is found before anything runs; a file which is not there fails the step.
	steps = { open, QJsonObject{ { QStringLiteral("step"), step }, { QStringLiteral("path"), QStringLiteral("new.foom") }, { QStringLiteral("tolerance"), -1 } } };
	QVERIFY2(runJob(dir.path(), steps, output) == 2, output.constData());
	steps = { open, QJsonObject{ { QStringLiteral("step"), step } } };
	QVERIFY2(runJob(dir.path(), steps, output) == 2, output.constData());
	steps = { open, QJsonObject{ { QStringLiteral("step"), step }, { QStringLiteral("path"), QStringLiteral("nowhere.foom") } } };
	QVERIFY2(runJob(dir.path(), steps, output) == 1, output.constData());
}


/// Accept (5)
void CourseCompareTest::dialogTest()
{
	auto* map = new Map();
	fillMap(*map);
	auto* window = new MainWindow();
	auto* editor = new MapEditorController(MapEditorController::MapEditor, map);
	window->setController(editor);
	QVERIFY(editor->getAction("course-compare"));
	
	Map second;
	fillMap(second);
	changeMap(second);
	auto const text = courseComparisonText(compareCourses(*map, second));
	CourseCompareDialog dialog(text);
	auto* view = dialog.findChild<QPlainTextEdit*>(QStringLiteral("course-compare-text"));
	QVERIFY(view);
	QVERIFY(view->isReadOnly());
	QCOMPARE(view->toPlainText().trimmed(), text.trimmed());
	QVERIFY(dialog.findChild<QPushButton*>(QStringLiteral("course-compare-save")));
	
	QTemporaryDir folder;
	QVERIFY(folder.isValid());
	auto const path = QDir(folder.path()).absoluteFilePath(QStringLiteral("comparison.txt"));
	QVERIFY(dialog.save(path));
	QFile file(path);
	QVERIFY(file.open(QIODevice::ReadOnly));
	QCOMPARE(QString::fromUtf8(file.readAll()), text);
	QVERIFY(!dialog.save(QDir(folder.path()).absoluteFilePath(QStringLiteral("nowhere/comparison.txt"))));
	
	window->deleteLater();
}


/*
 * We don't need a real GUI window.
 */
namespace {
	auto Q_DECL_UNUSED qpa_selected = qputenv("QT_QPA_PLATFORM", "offscreen");  // clazy:exclude=non-pod-global-static
}


QTEST_MAIN(CourseCompareTest)
#include "course_compare_t.moc"  // IWYU pragma: keep
