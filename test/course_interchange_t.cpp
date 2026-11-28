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
#include <initializer_list>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include <Qt>
#include <QtGlobal>
#include <QtTest>
#include <QBuffer>
#include <QByteArray>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QIODevice>
#include <QObject>
#include <QPointF>
#include <QProcess>
#include <QSize>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QXmlStreamReader>

#include "global.h"
#include "test_config.h"
#include "core/georeferencing.h"
#include "core/latlon.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/map_coord.h"
#include "core/map_view.h"
#include "core/map_part.h"
#include "core/objects/object.h"
#include "core/symbols/area_symbol.h"
#include "core/symbols/line_symbol.h"
#include "core/symbols/point_symbol.h"
#include "core/symbols/symbol.h"
#include "course/course_data.h"
#include "course/course_edit.h"
#include "course/course_interchange.h"
#include "course/course_render.h"
#include "course/course_storage.h"
#include "fileformats/file_format.h"
#include "fileformats/file_format_registry.h"
#include "fileformats/file_import_export.h"
#include "gui/main_window.h"
#include "gui/map/map_editor.h"
#include "templates/template.h"
#include "templates/template_image.h"
#include "undo/object_undo.h"
#include "undo/undo.h"
#include "undo/undo_manager.h"

using namespace OpenOrienteering;


namespace {

const QString iof_namespace = QStringLiteral("http://www.orienteering.org/datastandard/3.0");

/// The starts, controls and finishes of a forest course.
constexpr int SAMPLE_CONTROLS = 48;

/// An element of an XML file, for looking at what was written.
struct Node
{
	QString name;
	QString name_space;
	std::map<QString, QString> attributes;
	QString text;
	std::vector<Node> children;
	
	std::vector<const Node*> all(const char* child_name) const
	{
		std::vector<const Node*> result;
		for (auto const& child : children)
		{
			if (child.name == QLatin1String(child_name))
				result.push_back(&child);
		}
		return result;
	}
	
	const Node* first(const char* child_name) const
	{
		auto const found = all(child_name);
		return found.empty() ? nullptr : found.front();
	}
	
	QString textOf(const char* child_name) const
	{
		auto const* child = first(child_name);
		return child ? child->text : QString{};
	}
	
	bool has(const char* attribute) const
	{
		return attributes.count(QString::fromLatin1(attribute)) > 0;
	}
	
	QString attribute(const char* attribute) const
	{
		auto const found = attributes.find(QString::fromLatin1(attribute));
		return found == attributes.end() ? QString{} : found->second;
	}
};

Node readNode(QXmlStreamReader& xml)
{
	Node node;
	node.name = xml.name().toString();
	node.name_space = xml.namespaceUri().toString();
	for (auto const& attribute : xml.attributes())
		node.attributes[attribute.name().toString()] = attribute.value().toString();
	while (!xml.atEnd())
	{
		auto const token = xml.readNext();
		if (token == QXmlStreamReader::StartElement)
			node.children.push_back(readNode(xml));
		else if (token == QXmlStreamReader::Characters && !xml.isWhitespace())
			node.text += xml.text();
		else if (token == QXmlStreamReader::EndElement)
			break;
	}
	return node;
}

/// The root element of a file; its name is empty when the file is no XML.
Node parse(const QByteArray& bytes)
{
	QXmlStreamReader xml(bytes);
	Node root;
	if (xml.readNextStartElement())
		root = readNode(xml);
	if (xml.hasError())
		root.name.clear();
	return root;
}

/// The children which the schema of the IOF allows, in its order.
QStringList allowedChildren(const QString& parent, const QString& name)
{
	auto const list = [](std::initializer_list<const char*> names) {
		QStringList result;
		for (auto const* entry : names)
			result.push_back(QString::fromLatin1(entry));
		return result;
	};
	if (name == QLatin1String("CourseData"))
		return list({ "Event", "RaceCourseData", "Extensions" });
	if (name == QLatin1String("Event"))
		return list({ "Id", "Name", "StartTime", "EndTime" });
	if (name == QLatin1String("RaceCourseData"))
		return list({ "Map", "Control", "Course", "ClassCourseAssignment", "PersonCourseAssignment", "TeamCourseAssignment", "Extensions" });
	if (name == QLatin1String("Map"))
		return list({ "Id", "Image", "Scale", "MapPositionTopLeft", "MapPositionBottomRight", "Extensions" });
	if (name == QLatin1String("Control") && parent == QLatin1String("RaceCourseData"))
		return list({ "Id", "PunchingUnitId", "Name", "Position", "MapPosition", "Extensions" });
	if (name == QLatin1String("Course"))
		return list({ "Id", "Name", "CourseFamily", "Length", "Climb", "CourseControl", "MapId", "Extensions" });
	if (name == QLatin1String("CourseControl"))
		return list({ "Control", "MapText", "MapTextPosition", "LegLength", "Score", "Extensions" });
	if (name == QLatin1String("ClassCourseAssignment"))
		return list({ "ClassId", "ClassName", "AllowedOnLeg", "CourseName", "CourseFamily", "Extensions" });
	if (name == QLatin1String("PersonCourseAssignment"))
		return list({ "EntryId", "BibNumber", "PersonName", "ClassName", "CourseName", "CourseFamily", "Extensions" });
	if (name == QLatin1String("TeamCourseAssignment"))
		return list({ "BibNumber", "TeamName", "ClassName", "TeamMemberCourseAssignment", "Extensions" });
	if (name == QLatin1String("TeamMemberCourseAssignment"))
		return list({ "EntryId", "BibNumber", "Leg", "LegOrder", "TeamMemberName", "CourseName", "CourseFamily", "Extensions" });
	return {};
}

/// Says what in a tree is not as the schema has it; empty when all is.
QString schemaFault(const Node& node, const QString& parent = {})
{
	if (node.name_space != iof_namespace)
		return QStringLiteral("namespace of ") + node.name;
	auto const allowed = allowedChildren(parent, node.name);
	auto last = 0;
	for (auto const& child : node.children)
	{
		auto const index = allowed.indexOf(child.name);
		if (index < 0)
			return child.name + QStringLiteral(" in ") + node.name;
		if (index < last)
			return child.name + QStringLiteral(" out of order in ") + node.name;
		last = index;
		auto const fault = schemaFault(child, node.name);
		if (!fault.isEmpty())
			return fault;
	}
	return {};
}

Georeferencing utm32Georeferencing()
{
	Georeferencing georef;
	georef.setScaleDenominator(10000);
	georef.setProjectedCRS(QStringLiteral("UTM 13"), QStringLiteral("+proj=utm +zone=13 +datum=WGS84"));
	georef.setProjectedRefPoint(QPointF(500000.0, 5000000.0), false, false);
	georef.setMapRefPoint(MapCoord(0, 0));
	georef.setGrivation(0.0);
	georef.setCombinedScaleFactor(1.0);
	return georef;
}

struct Symbols
{
	PointSymbol* start = nullptr;
	PointSymbol* control = nullptr;
	PointSymbol* finish = nullptr;
	LineSymbol* route = nullptr;
};

template <class SymbolType>
SymbolType* addSymbol(Map& map, int number, Symbol::CourseRole role)
{
	auto* symbol = new SymbolType();
	symbol->setNumberComponent(0, number);
	symbol->setCourseRole(role);
	map.addSymbol(symbol, map.getNumSymbols());
	return symbol;
}

/// Gives a map the scale and the symbols of the cases; a map of the
/// scale 0 keeps its own.
Symbols fillSymbols(Map& map, bool with_start = true)
{
	map.setScaleDenominator(10000);
	Symbols symbols;
	if (with_start)
		symbols.start = addSymbol<PointSymbol>(map, 701, Symbol::CourseStart);
	symbols.control = addSymbol<PointSymbol>(map, 703, Symbol::CourseControl);
	symbols.finish = addSymbol<PointSymbol>(map, 706, Symbol::CourseFinish);
	symbols.route = addSymbol<LineSymbol>(map, 707, Symbol::CourseMarkedRoute);
	return symbols;
}

/// Adds an object as the drawing tools do.
void push(Map& map, Object* object)
{
	auto const index = map.addObject(object);
	auto* step = new DeleteObjectsUndoStep(&map);
	step->addObject(index);
	map.push(step);
}

void drawPoint(Map& map, const Symbol* symbol, double x, double y)
{
	auto* object = new PointObject(symbol);
	object->setPosition(MapCoordF(x, y));
	push(map, object);
}

CourseItem item(CourseItem::Type type, const QString& code = {}, int count = 0)
{
	CourseItem result;
	result.type = type;
	result.code = code;
	result.count = count;
	return result;
}

void addCourseOf(CourseData& data, const QString& name, const QString& codes)
{
	QVERIFY(addCourse(data, name));
	auto index = 0;
	for (auto const& code : codes.split(QLatin1Char(' '), QString::SkipEmptyParts))
		QVERIFY(insertCourseItem(data, name, index++, code));
}

void addClass(CourseData& data, const QString& name, const QString& course, int runners)
{
	CourseClass course_class;
	course_class.name = name;
	course_class.course = course;
	course_class.runners = runners;
	data.classes.push_back(course_class);
}

/// The map of the acceptance criteria.
void fillInterchangeMap(Map& map, bool georeferenced = true)
{
	auto const symbols = fillSymbols(map);
	if (georeferenced)
		map.setGeoreferencing(utm32Georeferencing());
	drawPoint(map, symbols.start, 0.0, 0.0);
	drawPoint(map, symbols.control, 10.0, 0.0);
	drawPoint(map, symbols.control, 20.0, 0.0);
	drawPoint(map, symbols.control, 20.0, 10.0);
	drawPoint(map, symbols.finish, 30.0, 0.0);
	push(map, new PathObject(symbols.route, { MapCoord(20.0, 10.0), MapCoord(25.0, 8.0), MapCoord(29.0, 1.0) }));
	
	auto data = map.courseData();
	data.options.setValue(QLatin1Char('e'), QStringLiteral("Test event"));
	for (auto& object : data.objects)
	{
		if (object.code == QLatin1String("31"))
			object.punch_ids = QStringList{ QStringLiteral("131") };
	}
	addCourseOf(data, QStringLiteral("A"), QStringLiteral("S1 31 32 33 M1 F1"));
	data.courses.back().climb_m = 50;
	data.courses.back().climb_manual = true;
	data.courses.back().extra_km = 0.25;
	data.courses.back().extra_set = true;
	Course second;
	second.name = QStringLiteral("B");
	second.items = {
	    item(CourseItem::Start, QStringLiteral("S1")),
	    item(CourseItem::CrossingPoint),
	    item(CourseItem::Control, QStringLiteral("32")),
	    item(CourseItem::Finish, QStringLiteral("F1")),
	};
	data.courses.push_back(second);
	Course relay;
	relay.name = QStringLiteral("R");
	relay.type = Course::Relay;
	relay.legs = 2;
	relay.items = {
	    item(CourseItem::Start, QStringLiteral("S1")),
	    item(CourseItem::TeamForkBegin, {}, 2),
	    item(CourseItem::ForkBranch),
	    item(CourseItem::Control, QStringLiteral("31")),
	    item(CourseItem::ForkBranch),
	    item(CourseItem::Control, QStringLiteral("32")),
	    item(CourseItem::TeamForkEnd),
	    item(CourseItem::Finish, QStringLiteral("F1")),
	};
	data.courses.push_back(relay);
	addCourseOf(data, QStringLiteral("Short"), QStringLiteral("31"));
	Course broken = relay;
	broken.name = QStringLiteral("Broken");
	broken.items.erase(broken.items.begin() + 6);  // the end of its variation
	data.courses.push_back(broken);
	addClass(data, QStringLiteral("H21"), QStringLiteral("A"), 40);
	addClass(data, QStringLiteral("H20"), QStringLiteral("A"), -1);
	addClass(data, QStringLiteral("Teams"), QStringLiteral("R"), 12);
	changeCourseData(map, data);
}

QByteArray iofOf(const Map& map, CourseExportReport* report = nullptr)
{
	QBuffer buffer;
	buffer.open(QIODevice::WriteOnly);
	auto const result = writeIofCourseData(map, buffer);
	if (report)
		*report = result;
	return buffer.data();
}

IofImportReport importBytes(Map& map, QByteArray bytes, const IofImportOptions& options = {})
{
	QBuffer buffer(&bytes);
	buffer.open(QIODevice::ReadOnly);
	return importIofCourseData(map, buffer, options);
}

/// A CourseData file with the given content of RaceCourseData.
QByteArray courseDataFile(const char* content)
{
	return QByteArray("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	                  "<CourseData xmlns=\"http://www.orienteering.org/datastandard/3.0\" iofVersion=\"3.0\">\n"
	                  "<Event><Name>E</Name></Event>\n<RaceCourseData>\n")
	       + content + "\n</RaceCourseData>\n</CourseData>\n";
}

QString itemsOf(const CourseData& data, const QString& name)
{
	auto const* found = data.findCourse(name);
	if (!found)
		return QStringLiteral("?");
	QStringList codes;
	for (auto const& entry : found->items)
		codes.push_back(entry.namesObject() ? entry.code : entry.type == CourseItem::CrossingPoint ? QStringLiteral("+") : QStringLiteral("-"));
	return codes.join(QLatin1Char(' '));
}

QString objectsOf(const CourseData& data)
{
	QStringList codes;
	for (auto const& object : data.objects)
		codes.push_back(object.code);
	return codes.join(QLatin1Char(' '));
}

/// The place of a course object in mm; far away when it has none.
MapCoordF placeOf(const Map& map, const QString& code)
{
	auto const* object = map.courseData().findObject(code);
	auto const* map_object = object ? map.findObject(object->object) : nullptr;
	if (!map_object || map_object->getType() != Object::Point)
		return MapCoordF(-9999.0, -9999.0);
	return map_object->asPoint()->getCoordF();
}

bool near(const MapCoordF& place, double x, double y, double tolerance = 0.011)
{
	return std::abs(place.x() - x) < tolerance && std::abs(place.y() - y) < tolerance;
}

}  // namespace



/**
 * @test Tests the interchange of courses: IOF XML 3.0 out and in, GPX and KML.
 *
 * See the design notes, "Interchange: IOF XML, GPX and KML".
 */
class CourseInterchangeTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase();
	void iofExportTest();
	void localExportTest();
	void roundTripTest();
	void importIntoExistingTest();
	void positionTest();
	void refusedTest();
	void iof2ImportTest();
	void iof2ExportTest();
	void gpxTest();
	void kmlTest();
	void filesTest();
	void editorTest();
	void schemaTest();
	void gpxImportTest();
	void kmlImportTest();
	void geodataIntoExistingTest();
	void trackTest();
	void waypointTest();
	void geodataRefusedTest();
	void kmzTest();
	void kmzFilesTest();
	void kmzImportTest();
	void kmzTemplatesTest();
	void ocdKmlImportTest();
};


void CourseInterchangeTest::initTestCase()
{
	Q_INIT_RESOURCE(resources);
	doStaticInitializations();
}


/// Accept (1)
void CourseInterchangeTest::iofExportTest()
{
	Map map;
	fillInterchangeMap(map);
	CourseExportReport report;
	auto const bytes = iofOf(map, &report);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.controls, 5);
	QCOMPARE(report.courses, 6);
	QCOMPARE(report.classes, 2);
	QCOMPARE(report.teams, 12);
	QCOMPARE(report.skipped_courses, (QStringList{ QStringLiteral("Short"), QStringLiteral("Broken") }));
	
	auto const root = parse(bytes);
	QCOMPARE(root.name, QStringLiteral("CourseData"));
	QCOMPARE(root.name_space, iof_namespace);
	QCOMPARE(root.attribute("iofVersion"), QStringLiteral("3.0"));
	QVERIFY(root.attribute("creator").startsWith(QStringLiteral("FOOM")));
	QVERIFY(root.has("createTime"));
	QCOMPARE(schemaFault(root), QString{});
	QVERIFY(root.first("Event"));
	QCOMPARE(root.first("Event")->textOf("Name"), QStringLiteral("Test event"));
	
	auto const* race = root.first("RaceCourseData");
	QVERIFY(race);
	QCOMPARE(int(race->all("Map").size()), 1);
	QCOMPARE(race->first("Map")->textOf("Scale"), QStringLiteral("10000"));
	QVERIFY(race->first("Map")->first("MapPositionTopLeft"));
	QVERIFY(race->first("Map")->first("MapPositionBottomRight"));
	// y grows upwards, as in such files: the top has the greater number. The places of the objects are inside.
	QVERIFY(race->first("Map")->first("MapPositionTopLeft")->attribute("y").toDouble() >= 0.0);
	QVERIFY(race->first("Map")->first("MapPositionBottomRight")->attribute("y").toDouble() <= -10.0);
	QVERIFY(race->first("Map")->first("MapPositionTopLeft")->attribute("x").toDouble() <= 0.0);
	QVERIFY(race->first("Map")->first("MapPositionBottomRight")->attribute("x").toDouble() >= 30.0);
	
	auto const controls = race->all("Control");
	QCOMPARE(int(controls.size()), 5);
	QStringList ids;
	QStringList types;
	for (auto const* control : controls)
	{
		ids.push_back(control->textOf("Id"));
		types.push_back(control->attribute("type"));
	}
	QCOMPARE(ids, (QStringList{ QStringLiteral("S1"), QStringLiteral("31"), QStringLiteral("32"), QStringLiteral("33"), QStringLiteral("F1") }));
	QCOMPARE(types, (QStringList{ QStringLiteral("Start"), QStringLiteral("Control"), QStringLiteral("Control"), QStringLiteral("Control"), QStringLiteral("Finish") }));
	
	auto const* control_31 = controls[1];
	QCOMPARE(control_31->textOf("PunchingUnitId"), QStringLiteral("131"));
	QVERIFY(control_31->first("Position"));
	auto const expected = map.getGeoreferencing().toGeographicCoords(MapCoordF(10.0, 0.0));
	QVERIFY(std::abs(control_31->first("Position")->attribute("lng").toDouble() - expected.longitude()) < 1e-6);
	QVERIFY(std::abs(control_31->first("Position")->attribute("lat").toDouble() - expected.latitude()) < 1e-6);
	QVERIFY(control_31->first("MapPosition"));
	QCOMPARE(control_31->first("MapPosition")->attribute("x"), QStringLiteral("10.00"));
	QCOMPARE(control_31->first("MapPosition")->attribute("y"), QStringLiteral("0.00"));
	QCOMPARE(control_31->first("MapPosition")->attribute("unit"), QStringLiteral("mm"));
	QVERIFY(!controls[0]->first("PunchingUnitId"));
	QCOMPARE(controls[3]->first("MapPosition")->attribute("x"), QStringLiteral("20.00"));
	QCOMPARE(controls[3]->first("MapPosition")->attribute("y"), QStringLiteral("-10.00"));
	
	auto const courses = race->all("Course");
	QCOMPARE(int(courses.size()), 6);
	// The variants of the relay R, as the exports have those of relays.
	QCOMPARE(courses[2]->textOf("Name"), QStringLiteral("R_1A"));
	QCOMPARE(courses[2]->textOf("CourseFamily"), QStringLiteral("R"));
	QCOMPARE(int(courses[2]->all("CourseControl").size()), 3);
	QCOMPARE(courses[2]->all("CourseControl")[1]->textOf("Control"), QStringLiteral("31"));
	QCOMPARE(courses[3]->textOf("Name"), QStringLiteral("R_1B"));
	QCOMPARE(courses[3]->all("CourseControl")[1]->textOf("Control"), QStringLiteral("32"));
	QCOMPARE(courses[5]->textOf("Name"), QStringLiteral("R_2B"));
	QVERIFY(!courses[0]->first("CourseFamily"));
	auto const teams = race->all("TeamCourseAssignment");
	QCOMPARE(int(teams.size()), 12);
	QCOMPARE(teams[0]->textOf("BibNumber"), QStringLiteral("1"));
	QCOMPARE(teams[0]->textOf("ClassName"), QStringLiteral("Teams"));
	auto const members = teams[0]->all("TeamMemberCourseAssignment");
	QCOMPARE(int(members.size()), 2);
	QCOMPARE(members[0]->textOf("Leg"), QStringLiteral("1"));
	QCOMPARE(members[0]->textOf("CourseName"), QStringLiteral("R_1A"));
	QCOMPARE(members[0]->textOf("CourseFamily"), QStringLiteral("R"));
	QCOMPARE(members[1]->textOf("Leg"), QStringLiteral("2"));
	QCOMPARE(members[1]->textOf("CourseName"), QStringLiteral("R_2B"));
	QCOMPARE(teams[11]->textOf("BibNumber"), QStringLiteral("12"));
	QVERIFY(race->all("PersonCourseAssignment").empty());
	auto const* course_a = courses[0];
	QCOMPARE(course_a->textOf("Name"), QStringLiteral("A"));
	auto const length = measureCourse(map, map.courseData(), *map.courseData().findCourse(QStringLiteral("A")));
	QVERIFY(length.known);
	QCOMPARE(course_a->textOf("Length"), QString::number(qRound(length.total_m)));
	QCOMPARE(course_a->textOf("Climb"), QStringLiteral("50"));
	auto const course_controls = course_a->all("CourseControl");
	QCOMPARE(int(course_controls.size()), 5);
	QCOMPARE(course_controls[0]->attribute("type"), QStringLiteral("Start"));
	QCOMPARE(course_controls[0]->textOf("Control"), QStringLiteral("S1"));
	QVERIFY(!course_controls[0]->first("LegLength"));
	QCOMPARE(course_controls[1]->attribute("type"), QStringLiteral("Control"));
	QCOMPARE(course_controls[1]->textOf("Control"), QStringLiteral("31"));
	QCOMPARE(course_controls[1]->textOf("LegLength"), QStringLiteral("100"));
	QVERIFY(!course_controls[1]->has("specialInstruction"));
	
	// The marked route: its path of 5.385 and 8.062 mm, and 1.414 mm to the finish.
	auto const* to_finish = course_controls[4];
	QCOMPARE(to_finish->attribute("type"), QStringLiteral("Finish"));
	QCOMPARE(to_finish->textOf("Control"), QStringLiteral("F1"));
	QCOMPARE(to_finish->attribute("specialInstruction"), QStringLiteral("TapedRoute"));
	QCOMPARE(to_finish->attribute("tapedRouteLength"), QStringLiteral("134"));
	QCOMPARE(to_finish->textOf("LegLength"), QStringLiteral("149"));
	
	auto const* course_b = courses[1];
	QCOMPARE(course_b->textOf("Name"), QStringLiteral("B"));
	QVERIFY(!course_b->first("Climb"));
	auto const b_controls = course_b->all("CourseControl");
	QCOMPARE(int(b_controls.size()), 3);
	QCOMPARE(b_controls[1]->textOf("Control"), QStringLiteral("32"));
	QCOMPARE(b_controls[1]->attribute("specialInstruction"), QStringLiteral("MandatoryCrossingPoint"));
	QCOMPARE(b_controls[1]->textOf("LegLength"), QStringLiteral("200"));
	
	auto const classes = race->all("ClassCourseAssignment");
	QCOMPARE(int(classes.size()), 2);
	QCOMPARE(classes[0]->textOf("ClassName"), QStringLiteral("H21"));
	QCOMPARE(classes[0]->textOf("CourseName"), QStringLiteral("A"));
	QCOMPARE(classes[0]->attribute("numberOfCompetitors"), QStringLiteral("40"));
	QCOMPARE(classes[1]->textOf("ClassName"), QStringLiteral("H20"));
	QVERIFY(!classes[1]->has("numberOfCompetitors"));
	
	// A funnel.
	auto data = map.courseData();
	for (auto& object : data.objects)
	{
		if (object.code == QLatin1String("M1"))
			object.other.push_back({ QLatin1Char('m'), QStringLiteral("f") });
	}
	changeCourseData(map, data);
	auto const funnel = parse(iofOf(map));
	QCOMPARE(funnel.first("RaceCourseData")->all("Course")[0]->all("CourseControl")[4]->attribute("specialInstruction"), QStringLiteral("FunnelTapedRoute"));
}


/// Accept (2)
void CourseInterchangeTest::localExportTest()
{
	Map map;
	fillInterchangeMap(map, false);
	CourseExportReport report;
	auto const root = parse(iofOf(map, &report));
	QVERIFY(report.ok);
	QCOMPARE(schemaFault(root), QString{});
	auto const controls = root.first("RaceCourseData")->all("Control");
	QCOMPARE(int(controls.size()), 5);
	for (auto const* control : controls)
		QVERIFY(!control->first("Position"));
	QCOMPARE(controls[3]->first("MapPosition")->attribute("x"), QStringLiteral("20.00"));
	QCOMPARE(controls[3]->first("MapPosition")->attribute("y"), QStringLiteral("-10.00"));
}


/// Accept (3)
void CourseInterchangeTest::roundTripTest()
{
	Map source;
	fillInterchangeMap(source);
	auto const bytes = iofOf(source);
	
	Map map;
	fillSymbols(map);
	auto const steps = map.undoManager().undoStepCount();
	auto const report = importBytes(map, bytes);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.objects_added, 5);
	QCOMPARE(report.objects_found, 0);
	// A, B and the four variants of R, which are courses in the file.
	QCOMPARE(report.courses_added, 6);
	QCOMPARE(report.relay_variants, 0);
	QCOMPARE(report.classes_added, 2);
	QCOMPARE(report.taped_routes, 1);
	QVERIFY(report.objects_not_made.isEmpty());
	QVERIFY(report.codes_missing.isEmpty());
	
	auto const& data = map.courseData();
	QCOMPARE(objectsOf(data), QStringLiteral("S1 31 32 33 F1"));
	QCOMPARE(data.findObject(QStringLiteral("S1"))->kind, CourseObject::Start);
	QCOMPARE(data.findObject(QStringLiteral("31"))->kind, CourseObject::Control);
	QCOMPARE(data.findObject(QStringLiteral("F1"))->kind, CourseObject::Finish);
	QCOMPARE(data.findObject(QStringLiteral("31"))->punch_ids, QStringList{ QStringLiteral("131") });
	QCOMPARE(map.getNumObjects(), 5);
	QVERIFY(near(placeOf(map, QStringLiteral("S1")), 0.0, 0.0));
	QVERIFY(near(placeOf(map, QStringLiteral("31")), 10.0, 0.0));
	QVERIFY(near(placeOf(map, QStringLiteral("33")), 20.0, 10.0));
	QVERIFY(near(placeOf(map, QStringLiteral("F1")), 30.0, 0.0));
	auto const* start_object = map.findObject(data.findObject(QStringLiteral("S1"))->object);
	QCOMPARE(start_object->getSymbol()->courseRole(), Symbol::CourseStart);
	
	QCOMPARE(int(data.courses.size()), 6);
	QCOMPARE(itemsOf(data, QStringLiteral("R_2B")), QStringLiteral("S1 32 F1"));
	QCOMPARE(data.findCourse(QStringLiteral("R_2B"))->type, Course::Normal);
	QCOMPARE(itemsOf(data, QStringLiteral("A")), QStringLiteral("S1 31 32 33 F1"));
	QCOMPARE(data.findCourse(QStringLiteral("A"))->climb_m, 50);
	// The length of the course is that of the file: the extra length makes up for what the course
	// measures less, here the extra 0.25 km and the marked route, which the file has not as an object.
	auto const source_length = measureCourse(source, source.courseData(), *source.courseData().findCourse(QStringLiteral("A")));
	auto const imported_length = measureCourse(map, data, *data.findCourse(QStringLiteral("A")));
	QVERIFY(source_length.known && imported_length.known);
	QVERIFY(std::abs(imported_length.total_m - source_length.total_m) <= 5.0);
	QVERIFY(data.findCourse(QStringLiteral("A"))->extra_set);
	QVERIFY(std::abs(data.findCourse(QStringLiteral("A"))->extra_km - 0.26) < 0.001);
	QCOMPARE(data.findCourse(QStringLiteral("B"))->extra_km, 0.0);
	QCOMPARE(itemsOf(data, QStringLiteral("B")), QStringLiteral("S1 + 32 F1"));
	QCOMPARE(data.findCourse(QStringLiteral("B"))->items[0].type, CourseItem::Start);
	QCOMPARE(data.findCourse(QStringLiteral("B"))->items[3].type, CourseItem::Finish);
	
	QCOMPARE(int(data.classes.size()), 2);
	QCOMPARE(data.classes[0].name, QStringLiteral("H21"));
	QCOMPARE(data.classes[0].course, QStringLiteral("A"));
	QCOMPARE(data.classes[0].runners, 40);
	QCOMPARE(data.classes[1].name, QStringLiteral("H20"));
	QCOMPARE(data.classes[1].runners, -1);
	
	// One undo step.
	QCOMPARE(map.undoManager().undoStepCount(), steps + 1);
	QVERIFY(map.undoManager().undo());
	QCOMPARE(map.getNumObjects(), 0);
	QVERIFY(map.courseData().isEmpty());
	QVERIFY(map.undoManager().redo());
	QCOMPARE(map.getNumObjects(), 5);
	QCOMPARE(itemsOf(map.courseData(), QStringLiteral("A")), QStringLiteral("S1 31 32 33 F1"));
	
	// What was imported is written as it was read.
	auto const again = parse(iofOf(map));
	QCOMPARE(int(again.first("RaceCourseData")->all("Control").size()), 5);
	QCOMPARE(again.first("RaceCourseData")->all("Course")[1]->all("CourseControl")[1]->attribute("specialInstruction"), QStringLiteral("MandatoryCrossingPoint"));
}


/// Accept (4)
void CourseInterchangeTest::importIntoExistingTest()
{
	Map map;
	fillInterchangeMap(map);
	auto const bytes = iofOf(map);
	auto const before = map.courseData();
	auto const steps = map.undoManager().undoStepCount();
	auto const objects = map.getNumObjects();
	
	auto report = importBytes(map, bytes);
	QVERIFY(report.ok);
	QCOMPARE(report.objects_added, 0);
	QCOMPARE(report.objects_found, 5);
	QCOMPARE(report.courses_added, 0);
	QCOMPARE(report.courses_existing, (QStringList{ QStringLiteral("A"), QStringLiteral("B") }));
	// The variants of R are not imported beside R.
	QCOMPARE(report.relay_variants, 4);
	QCOMPARE(report.classes_added, 0);
	QVERIFY(map.courseData() == before);
	QCOMPARE(map.getNumObjects(), objects);
	QCOMPARE(map.undoManager().undoStepCount(), steps);
	
	// The course objects alone.
	Map empty;
	fillSymbols(empty);
	IofImportOptions options;
	options.courses = false;
	options.classes = false;
	report = importBytes(empty, bytes, options);
	QVERIFY(report.ok);
	QCOMPARE(report.objects_added, 5);
	QCOMPARE(report.courses_added, 0);
	QCOMPARE(report.classes_added, 0);
	QCOMPARE(objectsOf(empty.courseData()), QStringLiteral("S1 31 32 33 F1"));
	QVERIFY(empty.courseData().courses.empty());
	QVERIFY(empty.courseData().classes.empty());
	
	// The courses and classes alone, into a map which has the objects.
	options.objects = false;
	options.courses = true;
	options.classes = true;
	report = importBytes(empty, bytes, options);
	QVERIFY(report.ok);
	QCOMPARE(report.objects_added, 0);
	QCOMPARE(report.courses_added, 6);
	QCOMPARE(report.classes_added, 2);
	QCOMPARE(empty.getNumObjects(), 5);
	
	// Without the objects, the courses have nothing to name.
	Map bare;
	fillSymbols(bare);
	report = importBytes(bare, bytes, options);
	QVERIFY(report.ok);
	QCOMPARE(report.objects_added, 0);
	QCOMPARE(bare.getNumObjects(), 0);
	QVERIFY(report.codes_missing.contains(QStringLiteral("31")));
	QCOMPARE(itemsOf(bare.courseData(), QStringLiteral("A")), QString{});
}


/// Accept (5)
void CourseInterchangeTest::positionTest()
{
	{
		// y upwards, as the Map element shows.
		Map map;
		fillSymbols(map);
		auto const report = importBytes(map, courseDataFile(
		    "<Map><Scale>10000</Scale><MapPositionTopLeft x=\"-50\" y=\"80\"/><MapPositionBottomRight x=\"50\" y=\"-80\"/></Map>"
		    "<Control><Id>41</Id><MapPosition x=\"5\" y=\"10\" unit=\"mm\"/></Control>"));
		QVERIFY2(report.ok, qPrintable(report.error));
		QCOMPARE(report.objects_added, 1);
		QVERIFY(near(placeOf(map, QStringLiteral("41")), 5.0, -10.0));
		QCOMPARE(map.courseData().findObject(QStringLiteral("41"))->kind, CourseObject::Control);
	}
	{
		// Another scale.
		Map map;
		fillSymbols(map);
		auto const report = importBytes(map, courseDataFile(
		    "<Map><Scale>5000</Scale><MapPositionTopLeft x=\"-50\" y=\"-80\"/><MapPositionBottomRight x=\"50\" y=\"80\"/></Map>"
		    "<Control><Id>41</Id><MapPosition x=\"20\" y=\"6\"/></Control>"));
		QVERIFY(report.ok);
		QVERIFY(near(placeOf(map, QStringLiteral("41")), 10.0, 3.0));
	}
	{
		// The geographic position goes before the position in the map.
		Map map;
		fillSymbols(map);
		map.setGeoreferencing(utm32Georeferencing());
		auto const place = map.getGeoreferencing().toGeographicCoords(MapCoordF(12.0, 7.0));
		auto const content = QStringLiteral("<Control><Id>41</Id><Position lng=\"%1\" lat=\"%2\"/><MapPosition x=\"99\" y=\"99\"/></Control>")
		                     .arg(place.longitude(), 0, 'f', 8).arg(place.latitude(), 0, 'f', 8);
		auto const report = importBytes(map, courseDataFile(content.toUtf8().constData()));
		QVERIFY(report.ok);
		QVERIFY(near(placeOf(map, QStringLiteral("41")), 12.0, 7.0));
		
		// Without georeferencing it is the position in the map.
		Map local;
		fillSymbols(local);
		QVERIFY(importBytes(local, courseDataFile(content.toUtf8().constData())).ok);
		QVERIFY(near(placeOf(local, QStringLiteral("41")), 99.0, 99.0));
	}
	{
		// No place, no symbol, and the kind which a course gives.
		Map map;
		fillSymbols(map, false);
		auto const report = importBytes(map, courseDataFile(
		    "<Control><Id>41</Id><MapPosition x=\"5\" y=\"5\"/></Control>"
		    "<Control><Id>42</Id></Control>"
		    "<Control><Id>43</Id><MapPosition x=\"7\" y=\"7\" unit=\"px\"/></Control>"
		    "<Control type=\"Start\"><Id>S9</Id><MapPosition x=\"1\" y=\"1\"/></Control>"
		    "<Control><Id>F5</Id><MapPosition x=\"9\" y=\"9\"/></Control>"
		    "<Control type=\"CrossingPoint\"><Id>X1</Id><MapPosition x=\"3\" y=\"3\"/></Control>"
		    "<Course><Name>X</Name>"
		    "<CourseControl type=\"Start\"><Control>S9</Control></CourseControl>"
		    "<CourseControl type=\"Control\"><Control>41</Control></CourseControl>"
		    "<CourseControl type=\"Control\" specialInstruction=\"MandatoryOutOfBoundsAreaPassage\"><Control>42</Control></CourseControl>"
		    "<CourseControl type=\"Finish\" specialInstruction=\"FunnelTapedRoute\" tapedRouteLength=\"80\"><Control>F5</Control></CourseControl>"
		    "</Course>"
		    "<ClassCourseAssignment numberOfCompetitors=\"7\"><ClassName>K</ClassName><CourseName>X</CourseName></ClassCourseAssignment>"
		    "<ClassCourseAssignment><ClassName>L</ClassName><CourseName>Nowhere</CourseName></ClassCourseAssignment>"));
		QVERIFY2(report.ok, qPrintable(report.error));
		QCOMPARE(report.objects_added, 2);
		QCOMPARE(objectsOf(map.courseData()), QStringLiteral("41 F5"));
		QCOMPARE(map.courseData().findObject(QStringLiteral("F5"))->kind, CourseObject::Finish);
		QVERIFY(near(placeOf(map, QStringLiteral("F5")), 9.0, 9.0));
		QCOMPARE(report.objects_not_made, (QStringList{ QStringLiteral("42"), QStringLiteral("43"), QStringLiteral("S9"), QStringLiteral("X1") }));
		QCOMPARE(report.codes_missing, (QStringList{ QStringLiteral("S9"), QStringLiteral("42") }));
		QCOMPARE(report.taped_routes, 1);
		QCOMPARE(report.courses_added, 1);
		QCOMPARE(int(map.courseData().findCourse(QStringLiteral("X"))->items.size()), 2);
		QCOMPARE(itemsOf(map.courseData(), QStringLiteral("X")), QStringLiteral("41 F5"));
		QCOMPARE(report.classes_added, 1);
		QCOMPARE(map.courseData().classes[0].name, QStringLiteral("K"));
		QCOMPARE(map.courseData().classes[0].runners, 7);
		QCOMPARE(report.classes_skipped, QStringList{ QStringLiteral("L") });
	}
}


/// Accept (6)
void CourseInterchangeTest::refusedTest()
{
	Map map;
	fillInterchangeMap(map);
	auto const before = map.courseData();
	auto const steps = map.undoManager().undoStepCount();
	
	auto report = importBytes(map, QByteArray("This is no XML."));
	QVERIFY(!report.ok);
	QVERIFY(!report.error.isEmpty());
	report = importBytes(map, QByteArray("<?xml version=\"1.0\"?><gpx xmlns=\"http://www.topografix.com/GPX/1/1\"/>"));
	QVERIFY(!report.ok);
	QVERIFY(!report.error.isEmpty());
	// Cut off in the middle.
	auto bytes = iofOf(map);
	bytes.truncate(bytes.size() / 2);
	Map empty;
	fillSymbols(empty);
	report = importBytes(empty, bytes);
	QVERIFY(!report.ok);
	QCOMPARE(empty.getNumObjects(), 0);
	QVERIFY(empty.courseData().isEmpty());
	
	QVERIFY(map.courseData() == before);
	QCOMPARE(map.undoManager().undoStepCount(), steps);
}


namespace {

/// A CourseData file of the standard 2.0.3 with the given content.
QByteArray courseDataFile2(const QByteArray& content)
{
	return QByteArray("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	                  "<!DOCTYPE CourseData SYSTEM \"IOFdata.dtd\">\n"
	                  "<CourseData>\n<IOFVersion version=\"2.0.3\"/>\n")
	       + content + "\n</CourseData>\n";
}

/// The file of the acceptance criteria: a start, three controls, a finish and four courses.
QByteArray iof2File()
{
	return courseDataFile2(
	    "<Map><Scale>10000</Scale><MapPosition x=\"-50\" y=\"80\" unit=\"mm\"/></Map>\n"
	    "<StartPoint><StartPointCode>S1</StartPointCode><MapPosition x=\"0\" y=\"0\" unit=\"mm\"/></StartPoint>\n"
	    "<Control><ControlCode>31</ControlCode><PunchingUnit><UnitCode>131</UnitCode><PunchingUnitType value=\"SI\"/></PunchingUnit>"
	    "<MapPosition x=\"10\" y=\"0\" unit=\"mm\"/></Control>\n"
	    "<Control><ControlCode>32</ControlCode><MapPosition x=\"20\" y=\"-4\"/></Control>\n"
	    "<Control><ControlCode>33</ControlCode><MapPosition x=\"20\" y=\"10\" unit=\"mm\"/></Control>\n"
	    "<FinishPoint><FinishPointCode>F1</FinishPointCode><MapPosition x=\"30\" y=\"0\" unit=\"mm\"/></FinishPoint>\n"
	    "<Course><CourseName>A</CourseName><CourseId>1</CourseId><ClassShortName>H21</ClassShortName>\n"
	    " <CourseVariation numberOfRunners=\"40\"><CourseVariationId>0</CourseVariationId>"
	    "<CourseLength unit=\"km\">0.9</CourseLength><CourseClimb>50</CourseClimb>\n"
	    "  <StartPointCode>S1</StartPointCode>\n"
	    "  <CourseControl><Sequence>2</Sequence><ControlCode>32</ControlCode><LegLength>108</LegLength></CourseControl>\n"
	    "  <CourseControl><Sequence>1</Sequence><ControlCode>31</ControlCode><LegLength>100</LegLength></CourseControl>\n"
	    "  <CourseControl markedRoute=\"Y\"><Sequence>3</Sequence><ControlCode>33</ControlCode></CourseControl>\n"
	    "  <FinishPointCode>F1</FinishPointCode><DistanceToFinish>141</DistanceToFinish>\n"
	    " </CourseVariation></Course>\n"
	    "<Course><CourseName>B</CourseName><ClassShortName>D21</ClassShortName><ClassShortName>D20</ClassShortName>\n"
	    " <CourseVariation><CourseVariationId>0</CourseVariationId><CourseLength>300</CourseLength><StartPointCode>S1</StartPointCode>\n"
	    "  <CourseControl><Sequence>1</Sequence><ControlCode>32</ControlCode></CourseControl>\n"
	    "  <CourseControl><Sequence>2</Sequence><ControlCode>77</ControlCode></CourseControl>\n"
	    "  <FinishPointCode>F1</FinishPointCode></CourseVariation></Course>\n"
	    "<Course><CourseName>R</CourseName><ClassShortName>Teams</ClassShortName>\n"
	    " <CourseVariation><CourseVariationId>1</CourseVariationId><Name>1A</Name><CourseLength>200</CourseLength><StartPointCode>S1</StartPointCode>"
	    "<CourseControl><Sequence>1</Sequence><ControlCode>31</ControlCode></CourseControl><FinishPointCode>F1</FinishPointCode></CourseVariation>\n"
	    " <CourseVariation><CourseVariationId>2</CourseVariationId><CourseLength>200</CourseLength><StartPointCode>S1</StartPointCode>"
	    "<CourseControl><Sequence>1</Sequence><ControlCode>32</ControlCode></CourseControl><FinishPointCode>F1</FinishPointCode></CourseVariation>\n"
	    "</Course>\n"
	    "<Course><CourseName>Sections</CourseName><CourseSectionList><CourseSection><CourseSectionId>1</CourseSectionId>"
	    "<CourseBranch><CourseBranchId>1</CourseBranchId></CourseBranch></CourseSection></CourseSectionList></Course>\n");
}

}  // namespace


/// IOF XML 2.0.3 in, Accept (1) to (5)
void CourseInterchangeTest::iof2ImportTest()
{
	{
		// (1) The file of the criteria into a map with the symbols and nothing else.
		Map map;
		fillSymbols(map);
		auto const steps = map.undoManager().undoStepCount();
		auto const report = importBytes(map, iof2File());
		QVERIFY2(report.ok, qPrintable(report.error));
		QCOMPARE(report.version, QStringLiteral("2.0.3"));
		QCOMPARE(report.objects_added, 5);
		QCOMPARE(report.objects_found, 0);
		auto const& data = map.courseData();
		QCOMPARE(objectsOf(data), QStringLiteral("S1 31 32 33 F1"));
		QCOMPARE(data.findObject(QStringLiteral("S1"))->kind, CourseObject::Start);
		QCOMPARE(data.findObject(QStringLiteral("32"))->kind, CourseObject::Control);
		QCOMPARE(data.findObject(QStringLiteral("F1"))->kind, CourseObject::Finish);
		QCOMPARE(data.findObject(QStringLiteral("31"))->punch_ids, QStringList{ QStringLiteral("131") });
		// y runs upwards in the file.
		QVERIFY(near(placeOf(map, QStringLiteral("S1")), 0.0, 0.0));
		QVERIFY(near(placeOf(map, QStringLiteral("31")), 10.0, 0.0));
		QVERIFY(near(placeOf(map, QStringLiteral("32")), 20.0, 4.0));
		QVERIFY(near(placeOf(map, QStringLiteral("33")), 20.0, -10.0));
		QVERIFY(near(placeOf(map, QStringLiteral("F1")), 30.0, 0.0));
		// The controls of a course in the order of their sequence, between its start and its finish.
		QCOMPARE(report.courses_added, 4);
		QCOMPARE(itemsOf(data, QStringLiteral("A")), QStringLiteral("S1 31 32 33 F1"));
		QCOMPARE(data.findCourse(QStringLiteral("A"))->climb_m, 50);
		// 900 m in the file, 489 m measured.
		QVERIFY2(std::abs(data.findCourse(QStringLiteral("A"))->extra_km - 0.41) < 0.0101, qPrintable(QString::number(data.findCourse(QStringLiteral("A"))->extra_km)));
		QCOMPARE(report.taped_routes, 1);
		QCOMPARE(itemsOf(data, QStringLiteral("B")), QStringLiteral("S1 32 F1"));
		QCOMPARE(report.codes_missing, QStringList{ QStringLiteral("77") });
		// Several variations are courses of their own.
		QCOMPARE(itemsOf(data, QStringLiteral("R_1A")), QStringLiteral("S1 31 F1"));
		QCOMPARE(itemsOf(data, QStringLiteral("R_2")), QStringLiteral("S1 32 F1"));
		QVERIFY(!data.findCourse(QStringLiteral("R")));
		QCOMPARE(report.relay_variants, 0);
		QCOMPARE(report.courses_empty, QStringList{ QStringLiteral("Sections") });
		// The classes of the courses with one variation.
		QCOMPARE(report.classes_added, 3);
		QCOMPARE(report.classes_skipped, QStringList{ QStringLiteral("Teams") });
		QCOMPARE(data.classes[0].name, QStringLiteral("H21"));
		QCOMPARE(data.classes[0].course, QStringLiteral("A"));
		QCOMPARE(data.classes[0].runners, 40);
		QCOMPARE(data.classes[1].name, QStringLiteral("D21"));
		QCOMPARE(data.classes[1].course, QStringLiteral("B"));
		QCOMPARE(data.classes[1].runners, -1);
		QCOMPARE(data.classes[2].name, QStringLiteral("D20"));
		// One undo step.
		QCOMPARE(map.undoManager().undoStepCount(), steps + 1);
		map.undoManager().undo();
		QCOMPARE(map.getNumObjects(), 0);
		QVERIFY(map.courseData().isEmpty());
	}
	{
		// (2) y downwards when it is asked for, and a file of another scale.
		Map map;
		fillSymbols(map);
		IofImportOptions options;
		options.y_axis = IofImportOptions::Down;
		QVERIFY(importBytes(map, iof2File(), options).ok);
		QVERIFY(near(placeOf(map, QStringLiteral("32")), 20.0, -4.0));
		QVERIFY(near(placeOf(map, QStringLiteral("33")), 20.0, 10.0));
		Map half;
		fillSymbols(half);
		QVERIFY(importBytes(half, courseDataFile2("<Map><Scale>5000</Scale><MapPosition x=\"0\" y=\"0\"/></Map>"
		                                          "<Control><ControlCode>41</ControlCode><MapPosition x=\"20\" y=\"-6\"/></Control>")).ok);
		QVERIFY(near(placeOf(half, QStringLiteral("41")), 10.0, 3.0));
		// A file of the standard 3.0 without the corners of its map still has y downwards, and upwards when asked.
		Map third;
		fillSymbols(third);
		QVERIFY(importBytes(third, courseDataFile("<Control><Id>41</Id><MapPosition x=\"5\" y=\"10\" unit=\"mm\"/></Control>")).ok);
		QVERIFY(near(placeOf(third, QStringLiteral("41")), 5.0, 10.0));
		Map fourth;
		fillSymbols(fourth);
		options.y_axis = IofImportOptions::Up;
		auto const report = importBytes(fourth, courseDataFile("<Control><Id>41</Id><MapPosition x=\"5\" y=\"10\" unit=\"mm\"/></Control>"), options);
		QCOMPARE(report.version, QStringLiteral("3.0"));
		QVERIFY(near(placeOf(fourth, QStringLiteral("41")), 5.0, -10.0));
	}
	{
		// (3) In a georeferenced map the place in the terrain goes before the place on the map.
		Map map;
		fillSymbols(map);
		map.setGeoreferencing(utm32Georeferencing());
		auto const projected = map.getGeoreferencing().toProjectedCoords(MapCoordF(12.0, 7.0));
		auto const geographic = map.getGeoreferencing().toGeographicCoords(MapCoordF(-8.0, 3.0));
		auto const content = QStringLiteral("<Control><ControlCode>41</ControlCode><ControlPosition x=\"%1\" y=\"%2\"/><MapPosition x=\"99\" y=\"99\"/></Control>"
		                                    "<Control><ControlCode>42</ControlCode><ControlPosition x=\"%3\" y=\"%4\" unit=\"km\"/><MapPosition x=\"98\" y=\"98\"/></Control>"
		                                    "<Control><ControlCode>43</ControlCode><ControlPosition x=\"%5\" y=\"%6\" unit=\"WGS-84\"/><MapPosition x=\"97\" y=\"97\"/></Control>"
		                                    "<Control><ControlCode>44</ControlCode><ControlPosition x=\"1\" y=\"2\" unit=\"other\"/><MapPosition x=\"96\" y=\"-96\"/></Control>")
		                     .arg(projected.x(), 0, 'f', 3).arg(projected.y(), 0, 'f', 3)
		                     .arg(projected.x() / 1000.0, 0, 'f', 6).arg(projected.y() / 1000.0, 0, 'f', 6)
		                     .arg(geographic.longitude(), 0, 'f', 8).arg(geographic.latitude(), 0, 'f', 8).toUtf8();
		auto const report = importBytes(map, courseDataFile2(content));
		QVERIFY2(report.ok, qPrintable(report.error));
		QCOMPARE(report.objects_added, 4);
		QVERIFY(near(placeOf(map, QStringLiteral("41")), 12.0, 7.0));
		QVERIFY(near(placeOf(map, QStringLiteral("42")), 12.0, 7.0));
		QVERIFY(near(placeOf(map, QStringLiteral("43")), -8.0, 3.0));
		QVERIFY(near(placeOf(map, QStringLiteral("44")), 96.0, 96.0));
		// Without georeferencing it is the place on the map.
		Map local;
		fillSymbols(local);
		QVERIFY(importBytes(local, courseDataFile2(content)).ok);
		QVERIFY(near(placeOf(local, QStringLiteral("41")), 99.0, -99.0));
		QVERIFY(near(placeOf(local, QStringLiteral("43")), 97.0, -97.0));
	}
	{
		// (4) Into what is there: nothing is made twice, and the variations of a relay of the map are no courses.
		Map map;
		fillInterchangeMap(map);
		auto const before = map.courseData();
		auto const report = importBytes(map, iof2File());
		QVERIFY2(report.ok, qPrintable(report.error));
		QCOMPARE(report.objects_added, 0);
		QCOMPARE(report.objects_found, 5);
		QCOMPARE(report.courses_added, 0);
		QCOMPARE(report.courses_existing, (QStringList{ QStringLiteral("A"), QStringLiteral("B") }));
		QCOMPARE(report.relay_variants, 2);
		QCOMPARE(report.classes_added, 2);
		QCOMPARE(int(map.courseData().courses.size()), int(before.courses.size()));
		// A start which a variation states in full is a course object too, and no control is left out for it.
		Map inline_map;
		fillSymbols(inline_map);
		auto const inline_report = importBytes(inline_map, courseDataFile2(
		    "<Control><ControlCode>31</ControlCode><MapPosition x=\"10\" y=\"0\"/></Control>"
		    "<FinishPoint><FinishPointCode>F1</FinishPointCode><MapPosition x=\"30\" y=\"0\"/></FinishPoint>"
		    "<Course><CourseName>C</CourseName><CourseVariation><CourseVariationId>0</CourseVariationId><CourseLength>300</CourseLength>"
		    "<StartPoint><StartPointCode>S7</StartPointCode><MapPosition x=\"1\" y=\"-1\"/></StartPoint>"
		    "<CourseControl><Sequence>1</Sequence><ControlCode>31</ControlCode></CourseControl>"
		    "<FinishPointCode>F1</FinishPointCode></CourseVariation></Course>"));
		QVERIFY2(inline_report.ok, qPrintable(inline_report.error));
		QCOMPARE(inline_report.objects_added, 3);
		QVERIFY(near(placeOf(inline_map, QStringLiteral("S7")), 1.0, 1.0));
		QCOMPARE(itemsOf(inline_map.courseData(), QStringLiteral("C")), QStringLiteral("S7 31 F1"));
	}
	{
		// (5) Refused, and nothing changed: course data of another namespace, and a file which ends in its middle.
		Map map;
		fillSymbols(map);
		auto report = importBytes(map, QByteArray("<?xml version=\"1.0\"?><CourseData xmlns=\"http://example.org/other\"><Control/></CourseData>"));
		QVERIFY(!report.ok && !report.error.isEmpty());
		auto bytes = iof2File();
		bytes.truncate(bytes.size() / 2);
		report = importBytes(map, bytes);
		QVERIFY(!report.ok && !report.error.isEmpty());
		QCOMPARE(map.getNumObjects(), 0);
		QVERIFY(map.courseData().isEmpty());
	}
}


/// IOF XML 2.0.3 out, Accept (1) to (3)
void CourseInterchangeTest::iof2ExportTest()
{
	Map source;
	fillInterchangeMap(source);
	QBuffer buffer;
	buffer.open(QIODevice::WriteOnly);
	auto const written = writeIofCourseData2(source, buffer);
	auto const bytes = buffer.data();
	QVERIFY2(written.ok, qPrintable(written.error));
	
	// (1) The file: the elements of the standard in its order.
	QVERIFY(bytes.startsWith("<?xml"));
	QVERIFY(bytes.contains("<!DOCTYPE CourseData SYSTEM \"IOFdata.dtd\">"));
	QVERIFY(!bytes.contains("xmlns"));
	QCOMPARE(written.controls, 5);
	// A, B, the four variants of R, and Short, which has a control.
	QCOMPARE(written.courses, 7);
	QCOMPARE(written.classes, 3);
	QCOMPARE(written.skipped_courses, QStringList{ QStringLiteral("Broken") });
	auto const file = parse(bytes);
	QCOMPARE(file.name, QStringLiteral("CourseData"));
	QCOMPARE(file.first("IOFVersion")->attribute("version"), QStringLiteral("2.0.3"));
	QCOMPARE(file.first("Map")->first("Scale")->text, QStringLiteral("10000"));
	QVERIFY(file.first("Map")->first("MapPosition"));
	QCOMPARE(int(file.all("StartPoint").size()), 1);
	QCOMPARE(int(file.all("Control").size()), 3);
	QCOMPARE(int(file.all("FinishPoint").size()), 1);
	QCOMPARE(int(file.all("Course").size()), 4);
	QVERIFY(bytes.indexOf("<StartPoint>") < bytes.indexOf("<Control>"));
	QVERIFY(bytes.indexOf("<Control>") < bytes.indexOf("<FinishPoint>"));
	QVERIFY(bytes.indexOf("<FinishPoint>") < bytes.indexOf("<Course>"));
	auto const* control = file.all("Control")[0];
	QCOMPARE(control->first("ControlCode")->text, QStringLiteral("31"));
	QCOMPARE(control->first("ControlPosition")->attribute("unit"), QStringLiteral("WGS-84"));
	QCOMPARE(control->first("PunchingUnit")->first("UnitCode")->text, QStringLiteral("131"));
	QCOMPARE(control->first("PunchingUnit")->first("PunchingUnitType")->attribute("value"), QStringLiteral("other"));
	QCOMPARE(control->first("MapPosition")->attribute("x"), QStringLiteral("10.00"));
	QCOMPARE(control->first("MapPosition")->attribute("unit"), QStringLiteral("mm"));
	// y runs upwards: 33 lies at (20, 10) in the map.
	QCOMPARE(file.all("Control")[2]->first("MapPosition")->attribute("y"), QStringLiteral("-10.00"));
	
	auto const* a = file.all("Course")[0];
	QCOMPARE(a->first("CourseName")->text, QStringLiteral("A"));
	QCOMPARE(a->first("CourseId")->text, QStringLiteral("1"));
	QCOMPARE(int(a->all("ClassShortName").size()), 2);
	QCOMPARE(int(a->all("CourseVariation").size()), 1);
	auto const* variation = a->first("CourseVariation");
	QCOMPARE(variation->attribute("numberOfRunners"), QStringLiteral("40"));
	QCOMPARE(variation->first("CourseVariationId")->text, QStringLiteral("0"));
	QVERIFY(!variation->first("Name"));
	auto const source_length = measureCourse(source, source.courseData(), *source.courseData().findCourse(QStringLiteral("A")));
	QCOMPARE(variation->first("CourseLength")->text, QString::number(qRound(source_length.total_m)));
	QCOMPARE(variation->first("CourseClimb")->text, QStringLiteral("50"));
	QCOMPARE(variation->first("StartPointCode")->text, QStringLiteral("S1"));
	QCOMPARE(int(variation->all("CourseControl").size()), 3);
	QCOMPARE(variation->all("CourseControl")[0]->first("Sequence")->text, QStringLiteral("1"));
	QCOMPARE(variation->all("CourseControl")[0]->first("ControlCode")->text, QStringLiteral("31"));
	QCOMPARE(variation->all("CourseControl")[0]->first("LegLength")->text, QStringLiteral("100"));
	QCOMPARE(variation->all("CourseControl")[2]->first("Sequence")->text, QStringLiteral("3"));
	QCOMPARE(variation->first("FinishPointCode")->text, QStringLiteral("F1"));
	QVERIFY(variation->first("DistanceToFinish"));
	// The relay is one course with a variation for every variant.
	auto const* relay = file.all("Course")[2];
	QCOMPARE(relay->first("CourseName")->text, QStringLiteral("R"));
	QCOMPARE(relay->first("ClassShortName")->text, QStringLiteral("Teams"));
	QCOMPARE(int(relay->all("CourseVariation").size()), 4);
	QCOMPARE(relay->all("CourseVariation")[1]->first("Name")->text, QStringLiteral("1B"));
	QCOMPARE(relay->all("CourseVariation")[1]->first("CourseVariationId")->text, QStringLiteral("1"));
	QCOMPARE(relay->all("CourseVariation")[1]->first("CourseControl")->first("ControlCode")->text, QStringLiteral("32"));
	QVERIFY(relay->all("CourseVariation")[1]->attribute("numberOfRunners").isEmpty());
	// A course of one control has neither start nor finish.
	auto const* short_course = file.all("Course")[3];
	QCOMPARE(short_course->first("CourseName")->text, QStringLiteral("Short"));
	QVERIFY(!short_course->first("CourseVariation")->first("StartPointCode"));
	QVERIFY(!short_course->first("CourseVariation")->first("FinishPointCode"));
	
	// (2) Read again into a map with the symbols and nothing else.
	{
		Map map;
		fillSymbols(map);
		auto const report = importBytes(map, bytes);
		QVERIFY2(report.ok, qPrintable(report.error));
		QCOMPARE(report.version, QStringLiteral("2.0.3"));
		QCOMPARE(report.objects_added, 5);
		QCOMPARE(report.courses_added, 7);
		QCOMPARE(report.classes_added, 2);
		QCOMPARE(report.classes_skipped, QStringList{ QStringLiteral("Teams") });
		auto const& data = map.courseData();
		QCOMPARE(objectsOf(data), QStringLiteral("S1 31 32 33 F1"));
		QCOMPARE(data.findObject(QStringLiteral("31"))->punch_ids, QStringList{ QStringLiteral("131") });
		QVERIFY(near(placeOf(map, QStringLiteral("S1")), 0.0, 0.0));
		QVERIFY(near(placeOf(map, QStringLiteral("33")), 20.0, 10.0));
		QVERIFY(near(placeOf(map, QStringLiteral("F1")), 30.0, 0.0));
		QCOMPARE(itemsOf(data, QStringLiteral("A")), QStringLiteral("S1 31 32 33 F1"));
		QCOMPARE(data.findCourse(QStringLiteral("A"))->climb_m, 50);
		auto const imported_length = measureCourse(map, data, *data.findCourse(QStringLiteral("A")));
		QVERIFY(imported_length.known && std::abs(imported_length.total_m - source_length.total_m) <= 5.0);
		// The crossing point has no place in the standard 2.0.3.
		QCOMPARE(itemsOf(data, QStringLiteral("B")), QStringLiteral("S1 32 F1"));
		QCOMPARE(itemsOf(data, QStringLiteral("R_1A")), QStringLiteral("S1 31 F1"));
		QCOMPARE(itemsOf(data, QStringLiteral("R_2B")), QStringLiteral("S1 32 F1"));
		QCOMPARE(itemsOf(data, QStringLiteral("Short")), QStringLiteral("31"));
		QCOMPARE(data.classes[0].name, QStringLiteral("H21"));
		QCOMPARE(data.classes[1].name, QStringLiteral("H20"));
		// In a georeferenced map the places come by the geographic positions of the file.
		Map geo;
		fillSymbols(geo);
		geo.setGeoreferencing(utm32Georeferencing());
		QVERIFY(importBytes(geo, bytes).ok);
		QVERIFY(near(placeOf(geo, QStringLiteral("33")), 20.0, 10.0, 0.02));
	}
	
	// (3) Without georeferencing the file has no place in the terrain, and its places on the map are the same.
	{
		Map local;
		fillInterchangeMap(local, false);
		QBuffer local_buffer;
		local_buffer.open(QIODevice::WriteOnly);
		QVERIFY(writeIofCourseData2(local, local_buffer).ok);
		QVERIFY(!local_buffer.data().contains("ControlPosition"));
		QCOMPARE(parse(local_buffer.data()).all("Control")[0]->first("MapPosition")->attribute("x"), QStringLiteral("10.00"));
		// A map without course data gives a file without points and courses.
		Map empty;
		fillSymbols(empty);
		QBuffer empty_buffer;
		empty_buffer.open(QIODevice::WriteOnly);
		auto const nothing = writeIofCourseData2(empty, empty_buffer);
		QVERIFY(nothing.ok);
		QCOMPARE(nothing.controls, 0);
		QCOMPARE(nothing.courses, 0);
		QVERIFY(parse(empty_buffer.data()).all("Course").empty());
	}
	// A file is written whole or not at all.
	QTemporaryDir dir;
	QVERIFY(dir.isValid());
	auto const path = QDir(dir.path()).absoluteFilePath(QStringLiteral("old.xml"));
	auto const files = writeIofCourseFile2(source, path);
	QVERIFY2(files.ok, qPrintable(files.error));
	QCOMPARE(files.files, QStringList{ path });
	QCOMPARE(files.skipped_courses, QStringList{ QStringLiteral("Broken") });
	QVERIFY(!writeIofCourseFile2(source, QDir(dir.path()).absoluteFilePath(QStringLiteral("nowhere/old.xml"))).ok);
}
/// Accept (7)
void CourseInterchangeTest::gpxTest()
{
	Map map;
	fillInterchangeMap(map);
	QBuffer buffer;
	buffer.open(QIODevice::WriteOnly);
	auto report = writeCoursesGpx(map, buffer);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.controls, 5);
	QCOMPARE(report.courses, 7);
	QCOMPARE(report.skipped_courses, QStringList{ QStringLiteral("Broken") });
	
	auto const root = parse(buffer.data());
	QCOMPARE(root.name, QStringLiteral("gpx"));
	QCOMPARE(root.name_space, QStringLiteral("http://www.topografix.com/GPX/1/1"));
	QCOMPARE(root.attribute("version"), QStringLiteral("1.1"));
	QVERIFY(root.attribute("creator").startsWith(QStringLiteral("FOOM")));
	auto const waypoints = root.all("wpt");
	QCOMPARE(int(waypoints.size()), 5);
	QCOMPARE(waypoints[1]->textOf("name"), QStringLiteral("31"));
	auto const expected = map.getGeoreferencing().toGeographicCoords(MapCoordF(10.0, 0.0));
	QVERIFY(std::abs(waypoints[1]->attribute("lat").toDouble() - expected.latitude()) < 1e-6);
	QVERIFY(std::abs(waypoints[1]->attribute("lon").toDouble() - expected.longitude()) < 1e-6);
	
	auto const tracks = root.all("trk");
	QCOMPARE(int(tracks.size()), 7);
	QCOMPARE(tracks[0]->textOf("name"), QStringLiteral("A"));
	QCOMPARE(tracks[1]->textOf("name"), QStringLiteral("B"));
	QCOMPARE(tracks[2]->textOf("name"), QStringLiteral("R_1A"));
	QCOMPARE(int(tracks[2]->first("trkseg")->all("trkpt").size()), 3);
	QCOMPARE(tracks[5]->textOf("name"), QStringLiteral("R_2B"));
	QCOMPARE(tracks[6]->textOf("name"), QStringLiteral("Short"));
	QVERIFY(tracks[0]->first("trkseg"));
	auto const points = tracks[0]->first("trkseg")->all("trkpt");
	QCOMPARE(int(points.size()), 8);
	auto const last = map.getGeoreferencing().toGeographicCoords(MapCoordF(30.0, 0.0));
	QVERIFY(std::abs(points[7]->attribute("lat").toDouble() - last.latitude()) < 1e-6);
	QVERIFY(std::abs(points[7]->attribute("lon").toDouble() - last.longitude()) < 1e-6);
	QCOMPARE(int(tracks[1]->first("trkseg")->all("trkpt").size()), 3);
	
	// One course.
	QBuffer second;
	second.open(QIODevice::WriteOnly);
	report = writeCoursesGpx(map, second, QStringLiteral("B"));
	QVERIFY(report.ok);
	auto const one = parse(second.data());
	QCOMPARE(int(one.all("wpt").size()), 3);
	QCOMPARE(one.all("wpt")[1]->textOf("name"), QStringLiteral("32"));
	QCOMPARE(int(one.all("trk").size()), 1);
	
	// A relay: its variants and its objects.
	QBuffer of_relay;
	of_relay.open(QIODevice::WriteOnly);
	report = writeCoursesGpx(map, of_relay, QStringLiteral("R"));
	QVERIFY2(report.ok, qPrintable(report.error));
	auto const relay_root = parse(of_relay.data());
	QCOMPARE(int(relay_root.all("wpt").size()), 4);
	QCOMPARE(int(relay_root.all("trk").size()), 4);
	QCOMPARE(relay_root.all("trk")[1]->textOf("name"), QStringLiteral("R_1B"));
	
	// A relay with a fault, a course which is not there, and a map without georeferencing.
	QBuffer third;
	third.open(QIODevice::WriteOnly);
	QVERIFY(!writeCoursesGpx(map, third, QStringLiteral("Broken")).ok);
	QVERIFY(!writeCoursesGpx(map, third, QStringLiteral("Nowhere")).ok);
	Map local;
	fillInterchangeMap(local, false);
	report = writeCoursesGpx(local, third);
	QVERIFY(!report.ok);
	QVERIFY(!report.error.isEmpty());
	QVERIFY(third.data().isEmpty());
}


/// Accept (8)
void CourseInterchangeTest::kmlTest()
{
	Map map;
	fillInterchangeMap(map);
	QBuffer buffer;
	buffer.open(QIODevice::WriteOnly);
	auto const report = writeCoursesKml(map, buffer);
	QVERIFY2(report.ok, qPrintable(report.error));
	
	auto const root = parse(buffer.data());
	QCOMPARE(root.name, QStringLiteral("kml"));
	QCOMPARE(root.name_space, QStringLiteral("http://www.opengis.net/kml/2.2"));
	auto const* document = root.first("Document");
	QVERIFY(document);
	QCOMPARE(document->textOf("name"), QStringLiteral("Test event"));
	auto const folders = document->all("Folder");
	QCOMPARE(int(folders.size()), 2);
	
	auto const objects = folders[0]->all("Placemark");
	QCOMPARE(int(objects.size()), 5);
	QCOMPARE(objects[1]->textOf("name"), QStringLiteral("31"));
	QVERIFY(objects[1]->first("Point"));
	auto const expected = map.getGeoreferencing().toGeographicCoords(MapCoordF(10.0, 0.0));
	auto const tuple = objects[1]->first("Point")->textOf("coordinates").split(QLatin1Char(','));
	QCOMPARE(tuple.size(), 3);
	QVERIFY(std::abs(tuple[0].toDouble() - expected.longitude()) < 1e-6);
	QVERIFY(std::abs(tuple[1].toDouble() - expected.latitude()) < 1e-6);
	
	auto const courses = folders[1]->all("Placemark");
	QCOMPARE(int(courses.size()), 7);
	QCOMPARE(courses[2]->textOf("name"), QStringLiteral("R_1A"));
	QCOMPARE(courses[0]->textOf("name"), QStringLiteral("A"));
	QVERIFY(courses[0]->first("LineString"));
	QCOMPARE(courses[0]->first("LineString")->textOf("coordinates").split(QLatin1Char(' '), QString::SkipEmptyParts).size(), 8);
	QCOMPARE(courses[1]->first("LineString")->textOf("coordinates").split(QLatin1Char(' '), QString::SkipEmptyParts).size(), 3);
	
	Map local;
	fillInterchangeMap(local, false);
	QBuffer second;
	second.open(QIODevice::WriteOnly);
	QVERIFY(!writeCoursesKml(local, second).ok);
}


/// Accept (9)
void CourseInterchangeTest::filesTest()
{
	Map map;
	fillInterchangeMap(map);
	QTemporaryDir folder;
	QVERIFY(folder.isValid());
	auto const dir = QDir(folder.path());
	
	auto report = writeCourseFiles(map, dir.filePath(QStringLiteral("event.kml")), CourseFileKind::Kml, true);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.files.size(), 4);
	QVERIFY(dir.exists(QStringLiteral("event.A.kml")));
	QVERIFY(dir.exists(QStringLiteral("event.B.kml")));
	QVERIFY(dir.exists(QStringLiteral("event.Short.kml")));
	QVERIFY(!dir.exists(QStringLiteral("event.kml")));
	QVERIFY(dir.exists(QStringLiteral("event.R.kml")));
	QVERIFY(!dir.exists(QStringLiteral("event.Broken.kml")));
	QCOMPARE(report.skipped_courses, QStringList{ QStringLiteral("Broken") });
	{
		QFile relay_file(dir.filePath(QStringLiteral("event.R.kml")));
		QVERIFY(relay_file.open(QIODevice::ReadOnly));
		auto const relay_root = parse(relay_file.readAll());
		QCOMPARE(int(relay_root.first("Document")->all("Folder")[1]->all("Placemark").size()), 4);
	}
	QFile file(dir.filePath(QStringLiteral("event.B.kml")));
	QVERIFY(file.open(QIODevice::ReadOnly));
	auto const root = parse(file.readAll());
	QCOMPARE(int(root.first("Document")->all("Folder")[0]->all("Placemark").size()), 3);
	QCOMPARE(int(root.first("Document")->all("Folder")[1]->all("Placemark").size()), 1);
	
	report = writeCourseFiles(map, dir.filePath(QStringLiteral("all.kml")), CourseFileKind::Kml, false);
	QVERIFY(report.ok);
	QCOMPARE(report.files, QStringList{ dir.filePath(QStringLiteral("all.kml")) });
	QVERIFY(dir.exists(QStringLiteral("all.kml")));
	
	report = writeCourseFiles(map, dir.filePath(QStringLiteral("all.gpx")), CourseFileKind::Gpx, false);
	QVERIFY(report.ok);
	QVERIFY(dir.exists(QStringLiteral("all.gpx")));
	
	report = writeCourseFiles(map, dir.filePath(QStringLiteral("courses.xml")), CourseFileKind::IofXml, false);
	QVERIFY(report.ok);
	QFile xml_file(dir.filePath(QStringLiteral("courses.xml")));
	QVERIFY(xml_file.open(QIODevice::ReadOnly));
	QCOMPARE(parse(xml_file.readAll()).name, QStringLiteral("CourseData"));
	
	// What cannot be written leaves no file.
	Map local;
	fillInterchangeMap(local, false);
	report = writeCourseFiles(local, dir.filePath(QStringLiteral("local.gpx")), CourseFileKind::Gpx, false);
	QVERIFY(!report.ok);
	QVERIFY(!dir.exists(QStringLiteral("local.gpx")));
	report = writeCourseFiles(map, dir.filePath(QStringLiteral("nowhere/x.gpx")), CourseFileKind::Gpx, false);
	QVERIFY(!report.ok);
}


/// Accept (10)
void CourseInterchangeTest::editorTest()
{
	auto* map = new Map();
	fillInterchangeMap(*map);
	auto* window = new MainWindow();
	auto* editor = new MapEditorController(MapEditorController::MapEditor, map);
	window->setController(editor);
	for (auto const* id : { "course-export-iof", "course-export-iof2", "course-export-gpx", "course-export-kml", "course-import-iof", "course-export-kmz", "course-import-gpx-kml" })
		QVERIFY2(editor->getAction(id), id);
	window->deleteLater();
}



/// With the schema of the IOF at hand, xmllint validates what is written.
void CourseInterchangeTest::schemaTest()
{
	auto const schema = qEnvironmentVariable("FOOM_IOF_XSD");
	if (schema.isEmpty() || !QFileInfo::exists(schema))
		QSKIP("FOOM_IOF_XSD does not name the schema of the IOF.");
	auto const xmllint = QStandardPaths::findExecutable(QStringLiteral("xmllint"));
	if (xmllint.isEmpty())
		QSKIP("xmllint is not installed.");
	
	QTemporaryDir folder;
	QVERIFY(folder.isValid());
	for (auto const georeferenced : { true, false })
	{
		Map map;
		fillInterchangeMap(map, georeferenced);
		auto const path = QDir(folder.path()).filePath(georeferenced ? QStringLiteral("geo.xml") : QStringLiteral("local.xml"));
		QVERIFY(writeCourseFiles(map, path, CourseFileKind::IofXml, false).ok);
		QProcess process;
		process.start(xmllint, { QStringLiteral("--noout"), QStringLiteral("--schema"), schema, path });
		QVERIFY(process.waitForFinished(60000));
		QVERIFY2(process.exitCode() == 0, process.readAllStandardError().constData());
	}
}


/*
 * We don't need a real GUI window.
 *
 * But we discovered QTBUG-58768 macOS: Crash when using QPrinter
 * while running with "minimal" platform plugin.
 */
#ifndef Q_OS_MACOS
namespace {
	auto Q_DECL_UNUSED qpa_selected = qputenv("QT_QPA_PLATFORM", "minimal");  // clazy:exclude=non-pod-global-static
}
#endif




// foom: the design notes, "Interchange: GPX and KML in, and a KMZ with the map".

namespace {

QByteArray geodataOf(const Map& map, CourseFileKind kind, const QString& course = {})
{
	QBuffer buffer;
	buffer.open(QIODevice::WriteOnly);
	auto const report = kind == CourseFileKind::Gpx ? writeCoursesGpx(map, buffer, course) : writeCoursesKml(map, buffer, course);
	return report.ok ? buffer.data() : QByteArray();
}

CourseGeodataImportReport importGeodata(Map& map, QByteArray bytes, CourseFileKind kind, const CourseGeodataImportOptions& options = {})
{
	QBuffer buffer(&bytes);
	buffer.open(QIODevice::ReadOnly);
	return kind == CourseFileKind::Gpx ? importCoursesGpx(map, buffer, options) : importCoursesKml(map, buffer, options);
}

/// A map with the symbols and the georeferencing of the cases, and nothing else.
void fillGeoreferencedSymbols(Map& map, bool with_start = true)
{
	fillSymbols(map, with_start);
	map.setGeoreferencing(utm32Georeferencing());
}

/// The map of the cases with its objects and no courses.
void fillObjectsOnly(Map& map)
{
	fillInterchangeMap(map);
	auto data = map.courseData();
	data.courses.clear();
	data.classes.clear();
	changeCourseData(map, data);
}

/// A GPX file of the given waypoints and tracks.
QByteArray gpxFile(const char* content)
{
	return QByteArray("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	                  "<gpx xmlns=\"http://www.topografix.com/GPX/1/1\" version=\"1.1\" creator=\"test\">\n")
	       + content + "\n</gpx>\n";
}

/// A GPX point at a place of the map, moved east by the given metres on the ground.
QByteArray gpxPoint(const Map& map, const char* element, double x, double y, double east_m = 0.0, const char* inner = "")
{
	auto const place = map.getGeoreferencing().toGeographicCoords(MapCoordF(x + east_m * 1000.0 / map.getScaleDenominator(), y));
	return QByteArray("<") + element + " lat=\"" + QByteArray::number(place.latitude(), 'f', 8)
	       + "\" lon=\"" + QByteArray::number(place.longitude(), 'f', 8) + "\">" + inner + "</" + element + ">\n";
}

/// Gives the control symbol a magenta dot of 1 mm and adds an area of red from (0, -5) to (35, 15) mm.
void addPictureSymbols(Map& map)
{
	auto* magenta = new MapColor(QStringLiteral("Magenta"), 0);
	magenta->setRgb(MapColorRgb(1.0f, 0.0f, 1.0f));
	magenta->setCmykFromRgb();
	map.addColor(magenta, 0);
	auto* red = new MapColor(QStringLiteral("Red"), 1);
	red->setRgb(MapColorRgb(1.0f, 0.0f, 0.0f));
	red->setCmykFromRgb();
	map.addColor(red, 1);
	for (int i = 0; i < map.getNumSymbols(); ++i)
	{
		auto* symbol = map.getSymbol(i);
		if (symbol->getType() == Symbol::Point && symbol->courseRole() == Symbol::CourseControl)
		{
			symbol->asPoint()->setInnerRadius(1000);
			symbol->asPoint()->setInnerColor(magenta);
		}
	}
	auto* area = new AreaSymbol();
	area->setNumberComponent(0, 401);
	area->setColor(red);
	map.addSymbol(area, map.getNumSymbols());
	auto* path = new PathObject(area, { MapCoord(0.0, -5.0), MapCoord(35.0, -5.0), MapCoord(35.0, 15.0), MapCoord(0.0, 15.0) });
	path->closeAllParts();
	map.addObject(path);
	map.updateAllObjects();
}

/// What the KMZ has: the document, and the picture of a single overlay with its box.
struct KmzContent
{
	bool zip = false;
	Node root;
	QImage picture;
	double north = 0.0, south = 0.0, east = 0.0, west = 0.0;

	const Node* document() const { return root.first("Document"); }

	std::vector<const Node*> folder(const char* name) const
	{
		std::vector<const Node*> result;
		if (!document())
			return result;
		for (auto const* folder : document()->all("Folder"))
		{
			if (folder->textOf("name") == QLatin1String(name))
				result.push_back(folder);
		}
		return result;
	}

	/// The colour of the picture at a place of the map.
	QColor at(const Map& map, double x, double y) const
	{
		auto const place = map.getGeoreferencing().toGeographicCoords(MapCoordF(x, y));
		auto const px = int((place.longitude() - west) / (east - west) * picture.width());
		auto const py = int((north - place.latitude()) / (north - south) * picture.height());
		if (px < 0 || py < 0 || px >= picture.width() || py >= picture.height())
			return {};
		return picture.pixelColor(px, py);
	}
};

KmzContent readKmz(const QString& path)
{
	KmzContent content;
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return content;
	content.zip = file.read(2) == "PK";
	content.root = parse(readKmzEntry(path, QStringLiteral("doc.kml")));
	auto const maps = content.folder("Map");
	if (maps.size() == 1 && maps[0]->all("GroundOverlay").size() == 1)
	{
		auto const* overlay = maps[0]->first("GroundOverlay");
		auto const* box = overlay->first("LatLonBox");
		content.north = box->textOf("north").toDouble();
		content.south = box->textOf("south").toDouble();
		content.east = box->textOf("east").toDouble();
		content.west = box->textOf("west").toDouble();
		content.picture = QImage::fromData(readKmzEntry(path, overlay->first("Icon")->textOf("href")));
	}
	return content;
}

bool isRed(const QColor& color)
{
	return color.isValid() && color.red() > 200 && color.green() < 80 && color.blue() < 80;
}

bool isMagenta(const QColor& color)
{
	return color.isValid() && color.red() > 200 && color.green() < 80 && color.blue() > 200;
}

bool isGreen(const QColor& color)
{
	return color.isValid() && color.red() < 80 && color.green() > 150 && color.blue() < 80;
}

/**
 * KML in the form of a KMZ of courses with control codes,
 * written for the test: every course a folder in the folder of its map,
 * with a folder Coordinates of placemarks named by number and code, whose
 * code is also in ExtendedData; no lines.
 */
QByteArray ocdCourseKml(const Map& map, const std::vector<std::pair<QString, QStringList>>& courses)
{
	QByteArray kml = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\n"
	                 "<kml xmlns=\"http://www.opengis.net/kml/2.2\" xmlns:cs=\"http://www.orienteering.org/schemas/course-setting\">\n"
	                 "<Folder><name>Test event</name>\n";
	for (auto const& course : courses)
	{
		kml += "<Folder><name>Map (" + course.first.toUtf8() + ")</name>\n"
		       "<Folder><name>" + course.first.toUtf8() + "</name>\n<Folder><name>Coordinates</name>\n";
		auto number = 0;
		for (auto const& code : course.second)
		{
			auto const place = map.getGeoreferencing().toGeographicCoords(placeOf(map, code));
			auto const numbered = !code.startsWith(QLatin1Char('S')) && !code.startsWith(QLatin1Char('F'));
			QString const label = (numbered ? QString::number(++number) : QString()) + QLatin1Char('(') + code + QLatin1Char(')');
			kml += "<Placemark id=\"" + code.toUtf8() + "\"><name>" + label.toUtf8() + "</name>"
			       "<ExtendedData><Data name=\"cs:object-type\"><value>Control</value></Data>"
			       "<Data name=\"cs:control-code\"><value>" + code.toUtf8() + "</value></Data></ExtendedData>"
			       "<Point><coordinates>" + QByteArray::number(place.longitude(), 'f', 10) + ',' + QByteArray::number(place.latitude(), 'f', 10) + "</coordinates></Point>"
			       "</Placemark>\n";
		}
		kml += "</Folder>\n</Folder>\n</Folder>\n";
	}
	kml += "</Folder>\n</kml>\n";
	return kml;
}

}  // namespace


/// Accept (1) of "Interchange: GPX and KML in, and a KMZ with the map"
void CourseInterchangeTest::gpxImportTest()
{
	Map source;
	fillInterchangeMap(source);
	auto const bytes = geodataOf(source, CourseFileKind::Gpx);
	QVERIFY(!bytes.isEmpty());

	Map map;
	fillGeoreferencedSymbols(map);
	auto const steps = map.undoManager().undoStepCount();
	auto const report = importGeodata(map, bytes, CourseFileKind::Gpx);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.objects_added, 5);
	QCOMPARE(report.objects_found, 0);
	QCOMPARE(report.courses_added, 7);
	QCOMPARE(report.relay_variants, 0);
	QVERIFY(report.objects_not_made.isEmpty());
	QVERIFY(report.tracks_not_courses.isEmpty());

	auto const& data = map.courseData();
	QCOMPARE(objectsOf(data), QStringLiteral("S1 31 32 33 F1"));
	QCOMPARE(data.findObject(QStringLiteral("S1"))->kind, CourseObject::Start);
	QCOMPARE(data.findObject(QStringLiteral("33"))->kind, CourseObject::Control);
	QCOMPARE(data.findObject(QStringLiteral("F1"))->kind, CourseObject::Finish);
	QVERIFY(near(placeOf(map, QStringLiteral("S1")), 0.0, 0.0));
	QVERIFY(near(placeOf(map, QStringLiteral("31")), 10.0, 0.0));
	QVERIFY(near(placeOf(map, QStringLiteral("33")), 20.0, 10.0));
	QVERIFY(near(placeOf(map, QStringLiteral("F1")), 30.0, 0.0));
	QCOMPARE(map.getNumObjects(), 5);

	QCOMPARE(int(data.courses.size()), 7);
	QCOMPARE(itemsOf(data, QStringLiteral("A")), QStringLiteral("S1 31 32 33 F1"));
	QCOMPARE(itemsOf(data, QStringLiteral("B")), QStringLiteral("S1 32 F1"));
	QCOMPARE(itemsOf(data, QStringLiteral("Short")), QStringLiteral("31"));
	QCOMPARE(itemsOf(data, QStringLiteral("R_1A")), QStringLiteral("S1 31 F1"));
	QCOMPARE(itemsOf(data, QStringLiteral("R_2B")), QStringLiteral("S1 32 F1"));
	QCOMPARE(data.findCourse(QStringLiteral("A"))->items.front().type, CourseItem::Start);
	QCOMPARE(data.findCourse(QStringLiteral("A"))->items.back().type, CourseItem::Finish);
	QCOMPARE(data.findCourse(QStringLiteral("R_1A"))->type, Course::Normal);

	QCOMPARE(map.undoManager().undoStepCount(), steps + 1);
	QVERIFY(map.undoManager().undo());
	QCOMPARE(map.getNumObjects(), 0);
	QVERIFY(map.courseData().isEmpty());
	QVERIFY(map.undoManager().redo());
	QCOMPARE(itemsOf(map.courseData(), QStringLiteral("A")), QStringLiteral("S1 31 32 33 F1"));
}


/// Accept (2)
void CourseInterchangeTest::kmlImportTest()
{
	Map source;
	fillInterchangeMap(source);
	auto const bytes = geodataOf(source, CourseFileKind::Kml);
	QVERIFY(!bytes.isEmpty());
	QVERIFY(!bytes.contains("<type>"));

	Map map;
	fillGeoreferencedSymbols(map);
	auto const report = importGeodata(map, bytes, CourseFileKind::Kml);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.objects_added, 5);
	QCOMPARE(report.courses_added, 7);
	auto const& data = map.courseData();
	QCOMPARE(objectsOf(data), QStringLiteral("S1 31 32 33 F1"));
	QCOMPARE(data.findObject(QStringLiteral("S1"))->kind, CourseObject::Start);
	QCOMPARE(data.findObject(QStringLiteral("31"))->kind, CourseObject::Control);
	QCOMPARE(data.findObject(QStringLiteral("F1"))->kind, CourseObject::Finish);
	QVERIFY(near(placeOf(map, QStringLiteral("33")), 20.0, 10.0));
	QCOMPARE(itemsOf(data, QStringLiteral("A")), QStringLiteral("S1 31 32 33 F1"));
	QCOMPARE(itemsOf(data, QStringLiteral("B")), QStringLiteral("S1 32 F1"));
	QCOMPARE(itemsOf(data, QStringLiteral("Short")), QStringLiteral("31"));
}


/// Accept (3)
void CourseInterchangeTest::geodataIntoExistingTest()
{
	Map map;
	fillInterchangeMap(map);
	auto const bytes = geodataOf(map, CourseFileKind::Gpx);
	auto const before_objects = map.getNumObjects();
	auto const before = map.courseData();
	auto report = importGeodata(map, bytes, CourseFileKind::Gpx);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.objects_added, 0);
	QCOMPARE(report.objects_found, 5);
	QCOMPARE(report.courses_added, 0);
	QCOMPARE(report.courses_existing, (QStringList{ QStringLiteral("A"), QStringLiteral("B"), QStringLiteral("Short") }));
	QCOMPARE(report.relay_variants, 4);
	QCOMPARE(map.getNumObjects(), before_objects);
	QCOMPARE(int(map.courseData().courses.size()), int(before.courses.size()));

	// The course objects alone.
	Map objects_only;
	fillGeoreferencedSymbols(objects_only);
	CourseGeodataImportOptions options;
	options.courses = false;
	report = importGeodata(objects_only, bytes, CourseFileKind::Gpx, options);
	QVERIFY(report.ok);
	QCOMPARE(report.objects_added, 5);
	QVERIFY(objects_only.courseData().courses.empty());

	// The courses alone, of the objects which the map has.
	Map courses_only;
	fillObjectsOnly(courses_only);
	auto const objects = courses_only.getNumObjects();
	options = {};
	options.objects = false;
	report = importGeodata(courses_only, bytes, CourseFileKind::Gpx, options);
	QVERIFY(report.ok);
	QCOMPARE(report.objects_added, 0);
	QCOMPARE(courses_only.getNumObjects(), objects);
	QCOMPARE(report.courses_added, 7);
	QCOMPARE(itemsOf(courses_only.courseData(), QStringLiteral("B")), QStringLiteral("S1 32 F1"));

	// Without the objects, a course has nothing to start at.
	Map nothing;
	fillGeoreferencedSymbols(nothing);
	report = importGeodata(nothing, bytes, CourseFileKind::Gpx, options);
	QVERIFY(report.ok);
	QCOMPARE(report.courses_added, 0);
	QCOMPARE(report.tracks_not_courses.size(), 7);
	QVERIFY(nothing.courseData().isEmpty());
}


/// Accept (4)
void CourseInterchangeTest::trackTest()
{
	Map map;
	fillObjectsOnly(map);
	QByteArray tracks;
	tracks += "<trk><name>Near</name><trkseg>\n";
	tracks += gpxPoint(map, "trkpt", 0.0, 0.0);
	tracks += gpxPoint(map, "trkpt", 5.0, 6.0);
	tracks += gpxPoint(map, "trkpt", 20.0, 0.0, 0.5);
	tracks += gpxPoint(map, "trkpt", 25.0, -6.0);
	tracks += gpxPoint(map, "trkpt", 30.0, 0.0);
	tracks += "</trkseg></trk>\n";
	tracks += "<trk><name>Off</name><trkseg>\n";
	tracks += gpxPoint(map, "trkpt", 0.0, 0.0);
	tracks += gpxPoint(map, "trkpt", 10.0, 0.0);
	tracks += gpxPoint(map, "trkpt", 30.0, 0.0, 2.0);
	tracks += "</trkseg></trk>\n";
	tracks += "<trk><trkseg>\n";
	tracks += gpxPoint(map, "trkpt", 0.0, 0.0);
	tracks += gpxPoint(map, "trkpt", 20.0, 10.0);
	tracks += "</trkseg><trkseg>\n";
	tracks += gpxPoint(map, "trkpt", 30.0, 0.0);
	tracks += "</trkseg></trk>\n";
	tracks += "<trk><name>Log</name><trkseg>\n";
	tracks += gpxPoint(map, "trkpt", 3.0, 3.0);
	tracks += gpxPoint(map, "trkpt", 4.0, 4.0);
	tracks += gpxPoint(map, "trkpt", 5.0, 3.0);
	tracks += "</trkseg></trk>\n";
	tracks += "<rte><name>Planned</name>\n";
	tracks += gpxPoint(map, "rtept", 0.0, 0.0);
	tracks += gpxPoint(map, "rtept", 10.0, 0.0);
	tracks += gpxPoint(map, "rtept", 30.0, 0.0);
	tracks += "</rte>\n";

	auto const report = importGeodata(map, gpxFile(tracks.constData()), CourseFileKind::Gpx);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.courses_added, 3);
	QCOMPARE(report.tracks_not_courses, (QStringList{ QStringLiteral("Off"), QStringLiteral("Log") }));
	auto const& data = map.courseData();
	QCOMPARE(itemsOf(data, QStringLiteral("Near")), QStringLiteral("S1 32 F1"));
	QCOMPARE(itemsOf(data, QStringLiteral("Track 3")), QStringLiteral("S1 33 F1"));
	QCOMPARE(itemsOf(data, QStringLiteral("Planned")), QStringLiteral("S1 31 F1"));
}


/// Accept (5)
void CourseInterchangeTest::waypointTest()
{
	Map map;
	fillGeoreferencedSymbols(map, false);
	QByteArray content;
	content += gpxPoint(map, "wpt", 0.0, 0.0, 0.0, "<name>S2</name>");
	content += gpxPoint(map, "wpt", 5.0, 5.0, 0.0, "<name>Water point</name>");
	content += gpxPoint(map, "wpt", 10.0, 0.0, 0.0, "<name>45</name>");
	content += gpxPoint(map, "wpt", 30.0, 0.0, 0.0, "<name>99</name><type>Finish</type>");
	content += gpxPoint(map, "wpt", 40.0, 0.0, 0.0, "");
	content += "<trk><name>From S2</name><trkseg>\n";
	content += gpxPoint(map, "trkpt", 0.0, 0.0);
	content += gpxPoint(map, "trkpt", 10.0, 0.0);
	content += gpxPoint(map, "trkpt", 30.0, 0.0);
	content += "</trkseg></trk>\n";
	auto const report = importGeodata(map, gpxFile(content.constData()), CourseFileKind::Gpx);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.objects_added, 2);
	QCOMPARE(report.objects_not_made, (QStringList{ QStringLiteral("S2"), QStringLiteral("Water point") }));
	QCOMPARE(objectsOf(map.courseData()), QStringLiteral("45 99"));
	QCOMPARE(map.courseData().findObject(QStringLiteral("99"))->kind, CourseObject::Finish);
	QCOMPARE(map.courseData().findObject(QStringLiteral("45"))->kind, CourseObject::Control);
	QCOMPARE(report.courses_added, 0);
	QCOMPARE(report.tracks_not_courses, QStringList{ QStringLiteral("From S2") });
}


/// Accept (6)
void CourseInterchangeTest::geodataRefusedTest()
{
	Map source;
	fillInterchangeMap(source);
	auto const gpx = geodataOf(source, CourseFileKind::Gpx);

	Map local;
	fillSymbols(local);
	auto report = importGeodata(local, gpx, CourseFileKind::Gpx);
	QVERIFY(!report.ok);
	QVERIFY(!report.error.isEmpty());
	QVERIFY(local.courseData().isEmpty());
	QCOMPARE(local.getNumObjects(), 0);

	Map map;
	fillGeoreferencedSymbols(map);
	auto const steps = map.undoManager().undoStepCount();
	for (auto const kind : { CourseFileKind::Gpx, CourseFileKind::Kml })
	{
		QVERIFY(!importGeodata(map, "no xml at all", kind).ok);
		QVERIFY(!importGeodata(map, courseDataFile(""), kind).ok);
	}
	QVERIFY(!importGeodata(map, geodataOf(source, CourseFileKind::Kml), CourseFileKind::Gpx).ok);
	QVERIFY(!importGeodata(map, gpx, CourseFileKind::Kml).ok);
	QVERIFY(map.courseData().isEmpty());
	QCOMPARE(map.undoManager().undoStepCount(), steps);
}


/// Accept (7)
void CourseInterchangeTest::kmzTest()
{
	Map map;
	fillInterchangeMap(map);
	addPictureSymbols(map);
	QTemporaryDir folder;
	QVERIFY(folder.isValid());
	auto const dir = QDir(folder.path());

	auto const tiled_path = dir.filePath(QStringLiteral("tiled.kmz"));
	auto report = writeCoursesKmz(map, tiled_path);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.controls, 5);
	QCOMPARE(report.courses, 7);
	auto const tiled = readKmz(tiled_path);
	QVERIFY(tiled.zip);
	QCOMPARE(tiled.root.name, QStringLiteral("kml"));
	QVERIFY(tiled.document());
	QCOMPARE(tiled.document()->textOf("name"), QStringLiteral("Test event"));
	auto const folders = tiled.document()->all("Folder");
	QCOMPARE(int(folders.size()), 3);
	QCOMPARE(folders[0]->textOf("name"), QStringLiteral("Map"));
	QCOMPARE(folders[1]->textOf("name"), QStringLiteral("Course objects"));
	QCOMPARE(folders[2]->textOf("name"), QStringLiteral("Courses"));
	QCOMPARE(int(folders[1]->all("Placemark").size()), 5);
	QCOMPARE(int(folders[2]->all("Placemark").size()), 7);
	auto const overlays = folders[0]->all("GroundOverlay");
	QVERIFY(!overlays.empty());
	auto north = -90.0, south = 90.0, east = -180.0, west = 180.0;
	for (auto const* overlay : overlays)
	{
		auto const href = overlay->first("Icon")->textOf("href");
		auto const picture = QImage::fromData(readKmzEntry(tiled_path, href));
		QVERIFY2(!picture.isNull(), qPrintable(href));
		QCOMPARE(picture.size(), QSize(512, 512));
		auto const* box = overlay->first("LatLonBox");
		north = std::max(north, box->textOf("north").toDouble());
		south = std::min(south, box->textOf("south").toDouble());
		east = std::max(east, box->textOf("east").toDouble());
		west = std::min(west, box->textOf("west").toDouble());
	}
	for (auto const* placemark : folders[1]->all("Placemark"))
	{
		auto const tuple = placemark->first("Point")->textOf("coordinates").split(QLatin1Char(','));
		auto const lon = tuple[0].toDouble();
		auto const lat = tuple[1].toDouble();
		QVERIFY2(lon > west && lon < east && lat > south && lat < north, qPrintable(placemark->textOf("name")));
	}

	// One picture: the map with the course objects as it draws them.
	CourseKmzOptions options;
	options.tiles = false;
	auto const single_path = dir.filePath(QStringLiteral("single.kmz"));
	report = writeCoursesKmz(map, single_path, options);
	QVERIFY2(report.ok, qPrintable(report.error));
	auto const single = readKmz(single_path);
	QVERIFY(!single.picture.isNull());
	QVERIFY(isRed(single.at(map, 5.0, 10.0)));
	QVERIFY(isMagenta(single.at(map, 10.0, 0.0)));
	QVERIFY(isMagenta(single.at(map, 20.0, 0.0)));

	// The map of the course B.
	options.course = QStringLiteral("B");
	auto const b_path = dir.filePath(QStringLiteral("b.kmz"));
	report = writeCoursesKmz(map, b_path, options);
	QVERIFY2(report.ok, qPrintable(report.error));
	auto const of_b = readKmz(b_path);
	QVERIFY(!of_b.picture.isNull());
	QVERIFY(isRed(of_b.at(map, 10.0, 0.0)));
	QVERIFY(isMagenta(of_b.at(map, 20.0, 0.0)));
	QCOMPARE(int(of_b.folder("Course objects")[0]->all("Placemark").size()), 3);
	QCOMPARE(int(of_b.folder("Courses")[0]->all("Placemark").size()), 1);
	// The course symbols are shown again.
	QVERIFY(!map.getSymbol(1)->isHidden());

	// Without georeferencing.
	Map local;
	fillInterchangeMap(local, false);
	auto const local_path = dir.filePath(QStringLiteral("local.kmz"));
	report = writeCoursesKmz(local, local_path);
	QVERIFY(!report.ok);
	QVERIFY(!report.error.isEmpty());
	QVERIFY(!QFileInfo::exists(local_path));
	QCOMPARE(dir.entryList(QDir::Files | QDir::Hidden).size(), 3);
}


/// Accept (8)
void CourseInterchangeTest::kmzFilesTest()
{
	Map map;
	fillInterchangeMap(map);
	QTemporaryDir folder;
	QVERIFY(folder.isValid());
	auto const dir = QDir(folder.path());
	CourseKmzOptions options;
	options.dpi = 100;
	auto const report = writeCourseFiles(map, dir.filePath(QStringLiteral("event.kmz")), CourseFileKind::Kmz, true, options);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.files.size(), 4);
	for (auto const* name : { "event.A.kmz", "event.B.kmz", "event.R.kmz", "event.Short.kmz" })
		QVERIFY2(dir.exists(QString::fromLatin1(name)), name);
	QVERIFY(!dir.exists(QStringLiteral("event.kmz")));
	QCOMPARE(report.skipped_courses, QStringList{ QStringLiteral("Broken") });
	auto const of_a = readKmz(dir.filePath(QStringLiteral("event.A.kmz")));
	QCOMPARE(int(of_a.folder("Courses")[0]->all("Placemark").size()), 1);

	auto const all = writeCourseFiles(map, dir.filePath(QStringLiteral("all.kmz")), CourseFileKind::Kmz, false, options);
	QVERIFY2(all.ok, qPrintable(all.error));
	QCOMPARE(all.files, QStringList{ dir.filePath(QStringLiteral("all.kmz")) });
}


/// Accept (9)
void CourseInterchangeTest::kmzImportTest()
{
	Map source;
	fillInterchangeMap(source);
	QTemporaryDir folder;
	QVERIFY(folder.isValid());
	auto const path = QDir(folder.path()).filePath(QStringLiteral("event.kmz"));
	CourseKmzOptions options;
	options.dpi = 100;
	QVERIFY(writeCoursesKmz(source, path, options).ok);

	Map map;
	fillGeoreferencedSymbols(map);
	auto report = importCourseFile(map, path);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.objects_added, 5);
	QCOMPARE(report.courses_added, 7);
	QCOMPARE(objectsOf(map.courseData()), QStringLiteral("S1 31 32 33 F1"));
	QCOMPARE(map.courseData().findObject(QStringLiteral("F1"))->kind, CourseObject::Finish);
	QCOMPARE(itemsOf(map.courseData(), QStringLiteral("A")), QStringLiteral("S1 31 32 33 F1"));

	// By the extension: GPX and KML files, and what is none of them.
	auto const gpx_path = QDir(folder.path()).filePath(QStringLiteral("event.gpx"));
	QVERIFY(writeCourseFiles(source, gpx_path, CourseFileKind::Gpx, false).ok);
	Map second;
	fillGeoreferencedSymbols(second);
	report = importCourseFile(second, gpx_path);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.courses_added, 7);
	report = importCourseFile(second, QDir(folder.path()).filePath(QStringLiteral("nothing.kmz")));
	QVERIFY(!report.ok);
	QVERIFY(!report.error.isEmpty());
}


/// Accept (11): the templates, as the maps of the courses have them.
void CourseInterchangeTest::kmzTemplatesTest()
{
	Map map;
	fillInterchangeMap(map);
	addPictureSymbols(map);
	QTemporaryDir folder;
	QVERIFY(folder.isValid());
	auto const dir = QDir(folder.path());

	// A green picture of 10 by 10 mm whose middle is at (60, 30) mm, beyond the map and its course objects.
	auto const picture_path = dir.filePath(QStringLiteral("green.png"));
	QImage green(10, 10, QImage::Format_RGB32);
	green.fill(QColor(0, 200, 0));
	QVERIFY(green.save(picture_path));
	auto image = std::make_unique<TemplateImage>(picture_path, &map);
	QVERIFY(image->loadTemplateFile());
	image->setTemplateState(Template::Loaded);  // As Template::setupAndLoad() leaves it.
	image->setTemplateScaleX(1.0);
	image->setTemplateScaleY(1.0);
	image->setTemplateX(60000);
	image->setTemplateY(30000);
	auto* temp = image.get();
	map.addTemplate(0, std::move(image));

	// By default the picture has the templates, and their extent.
	map.setHasUnsavedChanges(false);
	CourseKmzOptions options;
	QVERIFY(options.templates);
	options.tiles = false;
	options.dpi = 100;
	auto const with_path = dir.filePath(QStringLiteral("with.kmz"));
	auto report = writeCoursesKmz(map, with_path, options);
	QVERIFY2(report.ok, qPrintable(report.error));
	auto const with = readKmz(with_path);
	QVERIFY(!with.picture.isNull());
	QVERIFY(isGreen(with.at(map, 60.0, 30.0)));
	QVERIFY(isRed(with.at(map, 5.0, 10.0)));
	// The map is not given print settings, which the next file would take, and is not changed.
	QVERIFY(!map.hasPrinterConfig());
	QVERIFY(!map.hasUnsavedChanges());

	// And so has the map of a course.
	options.course = QStringLiteral("B");
	auto const b_path = dir.filePath(QStringLiteral("b.kmz"));
	report = writeCoursesKmz(map, b_path, options);
	QVERIFY2(report.ok, qPrintable(report.error));
	auto const of_b = readKmz(b_path);
	QVERIFY(isGreen(of_b.at(map, 60.0, 30.0)));
	QVERIFY(isMagenta(of_b.at(map, 20.0, 0.0)));
	options.course.clear();

	// Without the templates.
	options.templates = false;
	auto const without_path = dir.filePath(QStringLiteral("without.kmz"));
	report = writeCoursesKmz(map, without_path, options);
	QVERIFY2(report.ok, qPrintable(report.error));
	auto const without = readKmz(without_path);
	QVERIFY(!without.picture.isNull());
	QVERIFY(!isGreen(without.at(map, 60.0, 30.0)));
	QVERIFY(isRed(without.at(map, 5.0, 10.0)));

	// With a view, the templates which it shows.
	options.templates = true;
	MapView view(&map);
	auto visibility = view.getTemplateVisibility(temp);
	visibility.visible = false;
	view.setTemplateVisibility(temp, visibility);
	options.view = &view;
	auto const hidden_path = dir.filePath(QStringLiteral("hidden.kmz"));
	report = writeCoursesKmz(map, hidden_path, options);
	QVERIFY2(report.ok, qPrintable(report.error));
	auto const hidden = readKmz(hidden_path);
	QVERIFY(!hidden.picture.isNull());
	QVERIFY(!isGreen(hidden.at(map, 60.0, 30.0)));
	QVERIFY(isRed(hidden.at(map, 5.0, 10.0)));
}


/// Accept (12): the KML of a KMZ of courses with control codes.
void CourseInterchangeTest::ocdKmlImportTest()
{
	Map source;
	fillInterchangeMap(source);
	auto const kml = ocdCourseKml(source, {
	    { QStringLiteral("A2"), { QStringLiteral("S1"), QStringLiteral("31"), QStringLiteral("33"), QStringLiteral("F1") } },
	    { QStringLiteral("B2"), { QStringLiteral("S1"), QStringLiteral("32"), QStringLiteral("F1") } },
	});

	// Into a map with the symbols alone: the codes are those of ExtendedData, the courses the folders of the placemarks.
	Map map;
	fillGeoreferencedSymbols(map);
	auto report = importGeodata(map, kml, CourseFileKind::Kml);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.objects_added, 5);
	QCOMPARE(report.objects_found, 0);
	QCOMPARE(report.objects_not_made, QStringList{});
	QCOMPARE(report.courses_added, 2);
	QCOMPARE(report.tracks_not_courses, QStringList{});
	auto const& data = map.courseData();
	QCOMPARE(objectsOf(data), QStringLiteral("S1 31 33 F1 32"));
	QCOMPARE(data.findObject(QStringLiteral("S1"))->kind, CourseObject::Start);
	QCOMPARE(data.findObject(QStringLiteral("33"))->kind, CourseObject::Control);
	QCOMPARE(data.findObject(QStringLiteral("F1"))->kind, CourseObject::Finish);
	QVERIFY(near(placeOf(map, QStringLiteral("33")), 20.0, 10.0));
	QCOMPARE(itemsOf(data, QStringLiteral("A2")), QStringLiteral("S1 31 33 F1"));
	QCOMPARE(itemsOf(data, QStringLiteral("B2")), QStringLiteral("S1 32 F1"));

	// Into the map of the cases: every object found once, the two courses added.
	Map cases;
	fillInterchangeMap(cases);
	report = importGeodata(cases, kml, CourseFileKind::Kml);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.objects_added, 0);
	QCOMPARE(report.objects_found, 5);
	QCOMPARE(report.courses_added, 2);
	QCOMPARE(itemsOf(cases.courseData(), QStringLiteral("B2")), QStringLiteral("S1 32 F1"));

	// A placemark without the code of ExtendedData keeps its name; a folder Coordinates without codes is no course.
	auto plain = kml;
	plain.replace("<Data name=\"cs:control-code\">", "<Data name=\"other\">");
	Map third;
	fillGeoreferencedSymbols(third);
	report = importGeodata(third, plain, CourseFileKind::Kml);
	QVERIFY2(report.ok, qPrintable(report.error));
	QCOMPARE(report.courses_added, 0);
	QVERIFY(third.courseData().findObject(QStringLiteral("1(31)")));
}


QTEST_MAIN(CourseInterchangeTest)
#include "course_interchange_t.moc"  // IWYU pragma: keep
