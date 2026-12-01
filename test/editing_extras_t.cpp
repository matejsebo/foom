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


#include <algorithm>
#include <cmath>
#include <vector>

#include <QtGlobal>
#include <QtMath>
#include <QtTest>
#include <QAction>
#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QIODevice>
#include <QImage>
#include <QKeyEvent>
#include <QLineEdit>
#include <QList>
#include <QLocale>
#include <QMetaObject>
#include <QPixmap>
#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QString>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QUuid>
#include <QVariant>

#include "global.h"
#include "check/map_check.h"
#include "core/georeferencing.h"
#include "core/guides.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/map_coord.h"
#include "core/map_part.h"
#include "core/map_view.h"
#include "core/selection_queries.h"
#include "core/symbol_tools.h"
#include "core/symbol_tree.h"
#include "core/objects/object.h"
#include "core/ops/op.h"
#include "core/ops/topology.h"
#include "core/symbols/area_symbol.h"
#include "core/symbols/line_symbol.h"
#include "core/symbols/point_symbol.h"
#include "core/symbols/symbol.h"
#include "core/symbols/text_symbol.h"
#include "elevation/raster_products.h"
#include "fileformats/file_format.h"
#include "fileformats/file_format_registry.h"
#include "fileformats/file_import_export.h"
#include "gui/main_window.h"
#include "gui/map/elevation_dialogs.h"
#include "gui/map/map_editor.h"
#include "gui/map/map_widget.h"
#include "gui/map/numeric_entry_bar.h"
#include "gui/map/selection_dialogs.h"
#include "gui/map/view_aids.h"
#include "gui/widgets/symbol_render_widget.h"
#include "gui/widgets/symbol_widget.h"
#include "tools/draw_circle_tool.h"
#include "tools/draw_path_tool.h"
#include "tools/draw_rectangle_tool.h"
#include "tools/drawing_settings.h"
#include "templates/template_image.h"
#include "tools/tool.h"
#include "undo/undo_manager.h"

#ifdef MAPPER_TEST_GDAL
#  include "gdal/gdal_settings_page.h"
#endif

using namespace OpenOrienteering;


namespace {

/** A map editor in a window which is never on the screen. */
struct Editor
{
	MainWindow* window;
	MapEditorController* editor;
	MapWidget* map_widget;

	explicit Editor(Map* map)
	{
		window = new MainWindow();
		editor = new MapEditorController(MapEditorController::MapEditor, map);
		window->setController(editor);
		map_widget = editor->getMainWidget();
		window->setAttribute(Qt::WA_DontShowOnScreen);
		window->resize(900, 700);
		window->show();
		QCoreApplication::processEvents();
		map_widget->getMapView()->setCenter(MapCoord(0, 0));
		map_widget->getMapView()->setZoom(2.0);
	}

	~Editor()
	{
		window->deleteLater();
	}
};

/** A map with a black colour and a line, an area and a point symbol. */
struct BasicMap
{
	Map* map = new Map();  // owned by an editor, or deleted by the test
	MapColor* black = nullptr;
	LineSymbol* line = nullptr;
	AreaSymbol* area = nullptr;
	PointSymbol* point = nullptr;

	BasicMap()
	{
		black = new MapColor(QStringLiteral("black"), 0);
		black->setCmyk(MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
		map->addColor(black, 0);
		line = new LineSymbol();
		line->setColor(black);
		line->setLineWidth(0.5);
		line->setNumberComponent(0, 101);
		line->setName(QStringLiteral("Line"));
		map->addSymbol(line, 0);
		area = new AreaSymbol();
		area->setColor(black);
		area->setNumberComponent(0, 301);
		area->setName(QStringLiteral("Area"));
		map->addSymbol(area, 1);
		point = new PointSymbol();
		point->setInnerColor(black);
		point->setInnerRadius(500);
		point->setNumberComponent(0, 201);
		point->setName(QStringLiteral("Point"));
		map->addSymbol(point, 2);
	}
};

bool nearTo(const MapCoord& coord, double x, double y, double tolerance = 0.0011)
{
	return std::abs(coord.x() - x) <= tolerance && std::abs(coord.y() - y) <= tolerance;
}

/** The first number components of the map's public symbols, in the table's order. */
std::vector<int> symbolNumbers(const Map& map)
{
	std::vector<int> numbers;
	for (int i = 0; i < map.getNumPublicSymbols(); ++i)
		numbers.push_back(map.getSymbol(i)->getNumberComponent(0));
	return numbers;
}

/** Puts the symbols in the order of the numbers given. */
void orderSymbols(Map& map, const std::vector<int>& numbers)
{
	auto const rank = [numbers](const Symbol* symbol) {
		return std::find(numbers.begin(), numbers.end(), symbol->getNumberComponent(0)) - numbers.begin();
	};
	map.sortSymbols([rank](const Symbol* a, const Symbol* b) { return rank(a) < rank(b); });
}

PathObject* straightLine(const Symbol* symbol, double y)
{
	auto* path = new PathObject(symbol);
	path->addCoordinate(MapCoord(0.0, y));
	path->addCoordinate(MapCoord(10.0, y));
	return path;
}

PathObject* triangle(const Symbol* symbol, double y)
{
	auto* path = new PathObject(symbol);
	path->addCoordinate(MapCoord(0.0, y));
	path->addCoordinate(MapCoord(10.0, y));
	path->addCoordinate(MapCoord(10.0, y + 5.0));
	path->parts().front().setClosed(true);
	return path;
}

}  // namespace


/**
 * Tests of smaller additions to editing and to the symbol pane.
 */
class EditingExtrasTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase()
	{
		QCoreApplication::setOrganizationName(QString::fromLatin1("OpenOrienteering.org"));
		QCoreApplication::setApplicationName(QString::fromLatin1("EditingExtrasTest"));
		doStaticInitializations();
	}

	/** The design notes, "Numeric entry bar": the rectangle and the circle tool. */
	void numericEntryShapes()
	{
		BasicMap map;
		Editor editor(map.map);
		auto* bar = editor.editor->numericEntryBar();
		QVERIFY(bar);
		QCOMPARE(map.map->getGeoreferencing().getState(), Georeferencing::Local);
		auto* part = map.map->getCurrentPart();
		editor.editor->getSymbolWidget()->selectSingleSymbol(map.line);
		QCOMPARE(editor.editor->activeSymbol(), static_cast<Symbol*>(map.line));

		// The rectangle tool: three corners, then Return.
		editor.editor->setTool(new DrawRectangleTool(editor.editor, nullptr, false));
		auto* tool = editor.editor->getTool();
		QVERIFY(tool && tool->acceptsNumericVertices());
		MapCoordF reference;
		QVERIFY(!tool->numericReferenceVertex(reference));
		bar->setMode(NumericEntryBar::Position);
		bar->setValues(QStringLiteral("0"), QStringLiteral("0"));
		QVERIFY(bar->accept());
		QVERIFY(tool->editingInProgress());
		QVERIFY(tool->numericReferenceVertex(reference));
		QVERIFY(std::abs(reference.x()) < 1e-6 && std::abs(reference.y()) < 1e-6);
		bar->setMode(NumericEntryBar::LengthAndAngle);
		bar->setValues(QStringLiteral("20"), QStringLiteral("90"));
		QVERIFY(bar->accept());
		QVERIFY(tool->numericReferenceVertex(reference));
		QVERIFY2(std::abs(reference.x() - 20.0) < 0.0011 && std::abs(reference.y()) < 0.0011,
		         qPrintable(QString::fromLatin1("%1 %2").arg(reference.x()).arg(reference.y())));
		bar->setMode(NumericEntryBar::Position);
		bar->setValues(QStringLiteral("20"), QStringLiteral("10"));  // y up
		QVERIFY(bar->accept());
		QCOMPARE(part->getNumObjects(), 0);
		QTest::keyClick(editor.map_widget, Qt::Key_Return);
		QVERIFY(!tool->editingInProgress());
		QCOMPARE(part->getNumObjects(), 1);
		{
			auto const* drawn = part->getObject(0);
			QCOMPARE(drawn->getType(), Object::Path);
			QCOMPARE(drawn->getSymbol(), static_cast<const Symbol*>(map.line));
			QVERIFY(drawn->asPath()->parts().front().isClosed());
			auto const& coords = drawn->getRawCoordinateVector();
			QCOMPARE(int(coords.size()), 5);
			QVERIFY(nearTo(coords[0], 0.0, 0.0));
			QVERIFY(nearTo(coords[1], 20.0, 0.0));
			QVERIFY2(nearTo(coords[2], 20.0, -10.0), qPrintable(QString::fromLatin1("%1 %2").arg(coords[2].x()).arg(coords[2].y())));
			QVERIFY(nearTo(coords[3], 0.0, -10.0));
		}
		editor.editor->setTool(nullptr);

		// The circle tool: the two ends of a diameter.
		editor.editor->setTool(new DrawCircleTool(editor.editor, nullptr, false));
		tool = editor.editor->getTool();
		QVERIFY(tool && tool->acceptsNumericVertices());
		QVERIFY(!tool->numericReferenceVertex(reference));
		bar->setMode(NumericEntryBar::LengthAndAngle);
		bar->setValues(QStringLiteral("10"), QStringLiteral("90"));
		QVERIFY(!bar->accept());  // no first point to measure from
		bar->setMode(NumericEntryBar::Position);
		bar->setValues(QStringLiteral("0"), QStringLiteral("0"));
		QVERIFY(bar->accept());
		QVERIFY(tool->editingInProgress());
		QCOMPARE(part->getNumObjects(), 1);
		QTest::keyClick(editor.map_widget, Qt::Key_Escape);
		QVERIFY(!tool->editingInProgress());
		QCOMPARE(part->getNumObjects(), 1);

		QVERIFY(bar->accept());
		QVERIFY(tool->numericReferenceVertex(reference));
		bar->setMode(NumericEntryBar::LengthAndAngle);
		bar->setValues(QStringLiteral("10"), QStringLiteral("90"));
		QVERIFY(bar->accept());
		QCOMPARE(part->getNumObjects(), 2);
		{
			auto const* drawn = part->getObject(1);
			QCOMPARE(drawn->getType(), Object::Path);
			QVERIFY(drawn->asPath()->parts().front().isClosed());
			auto const& coords = drawn->getRawCoordinateVector();
			QCOMPARE(int(coords.size()), 13);
			QVERIFY(nearTo(coords[0], 0.0, 0.0));
			QVERIFY(nearTo(coords[6], 10.0, 0.0));
			QVERIFY(nearTo(coords[3], 5.0, 5.0) || nearTo(coords[3], 5.0, -5.0));
			QVERIFY(nearTo(coords[9], 5.0, -coords[3].y()));
			QVERIFY(coords[0].isCurveStart() && coords[3].isCurveStart() && coords[6].isCurveStart() && coords[9].isCurveStart());
		}
		editor.editor->setTool(nullptr);
	}

	/**
	 * The design notes, "Numeric entry bar": Return in a field adds the vertex
	 * and goes no further, so the tool does not take it as its own key.
	 */
	void numericEntryReturnKey()
	{
		BasicMap map;
		Editor editor(map.map);
		auto* bar = editor.editor->numericEntryBar();
		QVERIFY(bar);
		auto const edits = bar->findChildren<QLineEdit*>();
		QCOMPARE(edits.size(), 2);
		auto* part = map.map->getCurrentPart();
		editor.editor->getSymbolWidget()->selectSingleSymbol(map.line);
		bar->setMode(NumericEntryBar::Position);
		auto const enter = [bar, &edits](const char* first, const char* second) {
			bar->setValues(QString::fromLatin1(first), QString::fromLatin1(second));
			QKeyEvent press(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
			QCoreApplication::sendEvent(edits.back(), &press);
			QKeyEvent release(QEvent::KeyRelease, Qt::Key_Return, Qt::NoModifier);
			QCoreApplication::sendEvent(edits.back(), &release);
		};
		MapCoordF reference;

		// The rectangle tool, to which Return says that the shape is finished.
		editor.editor->setTool(new DrawRectangleTool(editor.editor, nullptr, false));
		auto* tool = editor.editor->getTool();
		QVERIFY(tool && tool->acceptsNumericVertices());
		enter("40", "40");
		QVERIFY(tool->editingInProgress());
		enter("60", "40");
		QVERIFY(tool->editingInProgress());
		QCOMPARE(part->getNumObjects(), 0);
		QVERIFY(tool->numericReferenceVertex(reference));
		QVERIFY2(std::abs(reference.x() - 60.0) < 0.0011 && std::abs(reference.y() + 40.0) < 0.0011,
		         qPrintable(QString::fromLatin1("%1 %2").arg(reference.x()).arg(reference.y())));
		enter("60", "30");
		QVERIFY(tool->editingInProgress());
		QCOMPARE(part->getNumObjects(), 0);
		QTest::keyClick(editor.map_widget, Qt::Key_Return);
		QVERIFY(!tool->editingInProgress());
		QCOMPARE(part->getNumObjects(), 1);
		QCOMPARE(int(part->getObject(0)->getRawCoordinateVector().size()), 5);
		editor.editor->setTool(nullptr);

		// The path tool, to which Return says the same.
		editor.editor->setTool(new DrawPathTool(editor.editor, nullptr, false, true));
		tool = editor.editor->getTool();
		QVERIFY(tool && tool->acceptsNumericVertices());
		enter("0", "0");
		QVERIFY(tool->editingInProgress());
		enter("30", "0");
		QVERIFY(tool->editingInProgress());
		enter("30", "30");
		QVERIFY(tool->editingInProgress());
		QCOMPARE(part->getNumObjects(), 1);
		QVERIFY(tool->numericReferenceVertex(reference));
		QVERIFY2(std::abs(reference.x() - 30.0) < 0.0011 && std::abs(reference.y() + 30.0) < 0.0011,
		         qPrintable(QString::fromLatin1("%1 %2").arg(reference.x()).arg(reference.y())));
		QTest::keyClick(editor.map_widget, Qt::Key_Return, Qt::ControlModifier);
		QVERIFY(!tool->editingInProgress());
		QCOMPARE(part->getNumObjects(), 2);
		{
			auto const& coords = part->getObject(1)->getRawCoordinateVector();
			QCOMPARE(int(coords.size()), 3);
			QVERIFY(nearTo(coords[0], 0.0, 0.0));
			QVERIFY(nearTo(coords[1], 30.0, 0.0));
			QVERIFY(nearTo(coords[2], 30.0, -30.0));
		}
		editor.editor->setTool(nullptr);
	}

	/** The design notes, "Sorting by type, status and usage, and deleting by symbol". */
	void symbolSortAndDelete()
	{
		using Numbers = std::vector<int>;
		// The map of the criterion: line, area, point, text; a second part.
		auto const fill = [](BasicMap& map) {
			auto* text = new TextSymbol();
			text->setColor(map.black);
			text->setNumberComponent(0, 401);
			map.map->addSymbol(text, 3);
			map.line->setProtected(true);
			map.area->setHidden(true);
			auto* second = new MapPart(QStringLiteral("second"), map.map);
			map.map->addPart(second, 1);
			auto* first = map.map->getPart(0);
			first->addObject(triangle(map.area, 0.0));
			first->addObject(straightLine(map.line, 10.0));
			first->addObject(triangle(map.area, 20.0));
			auto* point = new PointObject(map.point);
			point->setPosition(MapCoord(30.0, 30.0));
			first->addObject(point);
			second->addObject(triangle(map.area, 40.0));
			return text;
		};

		{
			BasicMap map;
			auto const* text = fill(map);
			QCOMPARE(symbolNumbers(*map.map), (Numbers{ 101, 301, 201, 401 }));

			// (1) Usage counts.
			auto const counts = symbolUsageCounts(*map.map);
			QCOMPARE(counts.value(map.area), 3);
			QCOMPARE(counts.value(map.line), 1);
			QCOMPARE(counts.value(map.point), 1);
			QVERIFY(!counts.contains(text));

			// (2) The three orders, each from the first order.
			sortSymbols(*map.map, SymbolSortKey::Type);
			QCOMPARE(symbolNumbers(*map.map), (Numbers{ 201, 101, 301, 401 }));
			orderSymbols(*map.map, { 101, 301, 201, 401 });
			QCOMPARE(symbolNumbers(*map.map), (Numbers{ 101, 301, 201, 401 }));
			sortSymbols(*map.map, SymbolSortKey::Status);
			QCOMPARE(symbolNumbers(*map.map), (Numbers{ 201, 401, 101, 301 }));
			orderSymbols(*map.map, { 101, 301, 201, 401 });
			sortSymbols(*map.map, SymbolSortKey::Usage);
			QCOMPARE(symbolNumbers(*map.map), (Numbers{ 301, 101, 201, 401 }));

			// (3) Deleting by symbol, over the parts, as one undo step.
			auto const steps = map.map->undoManager().undoStepCount();
			QCOMPARE(deleteObjectsOfSymbols(*map.map, { text }), 0);
			QCOMPARE(map.map->undoManager().undoStepCount(), steps);
			QCOMPARE(deleteObjectsOfSymbols(*map.map, { map.line, map.area }), 4);
			QCOMPARE(map.map->undoManager().undoStepCount(), steps + 1);
			QCOMPARE(map.map->getPart(0)->getNumObjects(), 1);
			QCOMPARE(map.map->getPart(0)->getObject(0)->getSymbol(), static_cast<const Symbol*>(map.point));
			QCOMPARE(map.map->getPart(1)->getNumObjects(), 0);
			QVERIFY(map.map->undoManager().undo());
			QCOMPARE(map.map->getPart(0)->getNumObjects(), 4);
			QCOMPARE(map.map->getPart(1)->getNumObjects(), 1);
			QCOMPARE(map.map->getPart(1)->getObject(0)->getSymbol(), static_cast<const Symbol*>(map.area));
			QCOMPARE(symbolUsageCounts(*map.map).value(map.area), 3);
			delete map.map;
		}

		// (4) In the editor.
		BasicMap map;
		fill(map);
		Editor editor(map.map);
		auto* pane = editor.editor->getSymbolWidget()->findChild<SymbolRenderWidget*>();
		QVERIFY(pane);
		editor.editor->getSymbolWidget()->selectSingleSymbol(map.area);
		QVERIFY(QMetaObject::invokeMethod(pane, "sortByType"));  // the pane's slots are not public
		QCOMPARE(symbolNumbers(*map.map), (Numbers{ 201, 101, 301, 401 }));
		QCOMPARE(editor.editor->getSymbolWidget()->getSingleSelectedSymbol(), static_cast<Symbol*>(map.area));
		QVERIFY(QMetaObject::invokeMethod(pane, "sortByUsage"));
		QCOMPARE(symbolNumbers(*map.map).front(), 301);
		QVERIFY(QMetaObject::invokeMethod(pane, "sortByStatus"));
		QCOMPARE(symbolNumbers(*map.map).back(), 301);
		auto deleted = 0;
		QVERIFY(QMetaObject::invokeMethod(pane, "deleteObjectsOfSelectedSymbols", Q_RETURN_ARG(int, deleted), Q_ARG(bool, false)));
		QCOMPARE(deleted, 3);
		QCOMPARE(map.map->getPart(0)->getNumObjects(), 2);
		QCOMPARE(map.map->getPart(1)->getNumObjects(), 0);
		QVERIFY(pane->findChild<QAction*>(QStringLiteral("delete_objects_action")));
	}

	/** The design notes, "Joining across a symbol group". */
	void joinAcrossGroups()
	{
		setAutoJoinEnabled(false);
		setAutoJoinAcrossGroups(false);
		BasicMap map;
		auto const lineSymbol = [&map](int number) {
			auto* symbol = new LineSymbol();
			symbol->setColor(map.black);
			symbol->setLineWidth(0.3);
			symbol->setNumberComponent(0, number);
			map.map->addSymbol(symbol, map.map->getNumSymbols());
			return symbol;
		};
		auto* s101 = map.line;
		auto* s102 = lineSymbol(102);
		auto* s103 = lineSymbol(103);

		// (1) Sharing a group.
		QVERIFY(!symbolsShareGroup(*map.map, s101, s102));
		auto const paths = addSymbolGroup(*map.map, QStringLiteral("Paths"));
		auto const tracks = addSymbolGroup(*map.map, QStringLiteral("Tracks"), paths);
		addToSymbolGroup(*map.map, paths, { s101, s102 });
		addToSymbolGroup(*map.map, tracks, { s103 });
		QVERIFY(symbolsShareGroup(*map.map, s101, s102));
		QVERIFY(symbolsShareGroup(*map.map, s102, s101));
		QVERIFY(!symbolsShareGroup(*map.map, s101, s103));
		QVERIFY(symbolsShareGroup(*map.map, s101, s101));
		QVERIFY(symbolsShareGroup(*map.map, s103, s103));

		// (2) The operation.
		auto const line = [&map](const Symbol* symbol, const MapCoord& from, const MapCoord& to) {
			auto* path = new PathObject(symbol);
			path->addCoordinate(from);
			path->addCoordinate(to);
			map.map->addObject(path);
			return path;
		};
		auto* a = line(s101, MapCoord(0.0, 0.0), MapCoord(10.0, 0.0));
		auto* b = line(s102, MapCoord(10.1, 0.0), MapCoord(20.0, 0.0));
		auto* c = line(s103, MapCoord(20.1, 0.0), MapCoord(30.0, 0.0));
		ops::JoinParams params;
		auto const nothing = ops::joinLines(*map.map, { a, b, c }, params);
		QVERIFY(nothing.error.isEmpty() && nothing.out.empty() && nothing.consumed.empty());
		params.across_groups = true;
		auto const joined = ops::joinLines(*map.map, { a, b, c }, params);
		QVERIFY2(joined.error.isEmpty(), qPrintable(joined.error));
		QCOMPARE(int(joined.out.size()), 1);
		QCOMPARE(int(joined.consumed.size()), 2);
		QVERIFY(std::find(joined.consumed.begin(), joined.consumed.end(), a) != joined.consumed.end());
		QVERIFY(std::find(joined.consumed.begin(), joined.consumed.end(), b) != joined.consumed.end());
		QCOMPARE(joined.out.front()->uuid(), a->uuid());
		QCOMPARE(joined.out.front()->getSymbol(), static_cast<const Symbol*>(s101));
		{
			auto const& coords = joined.out.front()->getRawCoordinateVector();
			QCOMPARE(int(coords.size()), 3);
			QVERIFY(nearTo(coords[0], 0.0, 0.0));
			QVERIFY(nearTo(coords[1], 10.05, 0.0));
			QVERIFY(nearTo(coords[2], 20.0, 0.0));
		}

		// (3) The editor's command.
		Editor editor(map.map);
		auto* part = map.map->getCurrentPart();
		auto* groups_action = editor.editor->getAction("auto-join-groups");
		auto* join_action = editor.editor->getAction("auto-join");
		QVERIFY(groups_action && join_action);
		QVERIFY(groups_action->isCheckable() && !groups_action->isChecked());
		map.map->deleteObject(c);
		QCOMPARE(part->getNumObjects(), 2);
		map.map->clearObjectSelection(false);
		map.map->addObjectToSelection(a, false);
		map.map->addObjectToSelection(b, true);
		editor.editor->joinLines(0.25, true);
		QCOMPARE(part->getNumObjects(), 1);
		QCOMPARE(part->getObject(0)->getSymbol(), static_cast<const Symbol*>(s101));
		QVERIFY(map.map->undoManager().undo());
		QCOMPARE(part->getNumObjects(), 2);

		// (4) While drawing: the line of 102 is entered by numbers.
		auto const onlyA = [&]() {
			map.map->clearObjectSelection(true);  // the tools let go of the objects
			while (part->getNumObjects() > 0)
				map.map->deleteObject(part->getObject(0));
			auto* path = new PathObject(s101);
			path->addCoordinate(MapCoord(0.0, 0.0));
			path->addCoordinate(MapCoord(10.0, 0.0));
			map.map->addObject(path);
			return path;
		};
		auto* bar = editor.editor->numericEntryBar();
		auto const draw = [&]() {
			editor.editor->getSymbolWidget()->selectSingleSymbol(s102);
			editor.editor->setTool(new DrawPathTool(editor.editor, nullptr, false, true));
			bar->setMode(NumericEntryBar::Position);
			bar->setValues(QStringLiteral("10.1"), QStringLiteral("0"));
			QVERIFY(bar->accept());
			bar->setValues(QStringLiteral("20"), QStringLiteral("0"));
			QVERIFY(bar->accept());
			QTest::keyClick(editor.map_widget, Qt::Key_Return, Qt::ControlModifier);
			editor.editor->setTool(nullptr);
		};
		join_action->trigger();
		groups_action->trigger();
		QVERIFY(autoJoinEnabled() && autoJoinAcrossGroups());
		onlyA();
		// The map as it is drawn before the line is entered.
		auto const darkAt = [&editor](double x_mm) {
			QCoreApplication::processEvents();
			auto const image = editor.map_widget->grab().toImage();
			// The picture has the pixels of the screen: two for a unit of the widget on a screen of high resolution.
			auto const at = (editor.map_widget->mapToViewport(MapCoord(x_mm, 0.0)) * image.devicePixelRatio()).toPoint();
			auto const reach = qCeil(4 * image.devicePixelRatio());
			for (int dy = -reach; dy <= reach; ++dy)
			{
				if (image.valid(at.x(), at.y() + dy) && qGray(image.pixel(at.x(), at.y() + dy)) < 128)
					return true;
			}
			return false;
		};
		QVERIFY(darkAt(5.0));
		QVERIFY(!darkAt(15.0));
		draw();
		QCOMPARE(part->getNumObjects(), 1);
		QCOMPARE(part->getObject(0)->getSymbol(), static_cast<const Symbol*>(s101));
		QCOMPARE(map.map->getNumSelectedObjects(), 0);  // or its symbol would become the active one
		QCOMPARE(editor.editor->activeSymbol(), static_cast<Symbol*>(s102));
		// The joined line is on the screen at once, though it is not selected.
		QVERIFY(darkAt(5.0));
		QVERIFY(darkAt(15.0));
		{
			auto const& coords = part->getObject(0)->getRawCoordinateVector();
			QVERIFY(nearTo(coords.front(), 0.0, 0.0) || nearTo(coords.front(), 20.0, 0.0));
			QVERIFY(nearTo(coords.back(), 20.0, 0.0) || nearTo(coords.back(), 0.0, 0.0));
			QCOMPARE(int(coords.size()), 3);
		}
		QVERIFY(map.map->undoManager().undo());
		QCOMPARE(part->getNumObjects(), 1);
		QCOMPARE(int(part->getObject(0)->getRawCoordinateVector().size()), 2);

		groups_action->trigger();
		QVERIFY(!autoJoinAcrossGroups());
		onlyA();
		draw();
		QCOMPARE(part->getNumObjects(), 2);
		QCOMPARE(part->getObject(1)->getSymbol(), static_cast<const Symbol*>(s102));

		groups_action->trigger();
		auto* only = onlyA();
		auto* e = new PathObject(s102);
		e->addCoordinate(MapCoord(10.0, 0.2));
		e->addCoordinate(MapCoord(10.0, 10.0));
		map.map->addObject(e);
		draw();
		QCOMPARE(part->getNumObjects(), 2);
		QCOMPARE(int(only->getRawCoordinateVector().size()), 2);
		QCOMPARE(int(e->getRawCoordinateVector().size()), 3);
		QCOMPARE(e->getSymbol(), static_cast<const Symbol*>(s102));

		join_action->trigger();
		groups_action->trigger();
		QVERIFY(!autoJoinEnabled() && !autoJoinAcrossGroups());
	}

	/** The design notes, "Since last save". */
	void selectSinceLastSave()
	{
		BasicMap map;
		auto* part = map.map->getCurrentPart();
		std::vector<Object*> objects;
		for (auto y : { 0.0, 10.0, 20.0 })
		{
			objects.push_back(straightLine(map.line, y));
			map.map->addObject(objects.back());
		}
		auto const setTimes = [&objects](std::size_t i, qint64 created, qint64 modified) {
			objects[i]->setIdentity(objects[i]->uuid(), created, modified);
		};

		// (1) The query.
		setTimes(0, 1000, 5000);
		setTimes(1, 2000, 4000);
		setTimes(2, 3000, 6000);
		QCOMPARE(findChangedSince(*part, 4500), (std::vector<Object*>{ objects[0], objects[2] }));
		QVERIFY(findChangedSince(*part, 7000).empty());
		QCOMPARE(int(findChangedSince(*part, 0).size()), 3);

		// (2) The editor: a new map, then saved, then loaded.
		QTemporaryDir dir;
		QVERIFY(dir.isValid());
		auto const path = QDir(dir.path()).filePath(QStringLiteral("saved.omap"));
		auto const* format = FileFormats.findFormat("XML");
		QVERIFY(format);
		QUuid second_uuid;
		{
			Editor editor(map.map);
			QVERIFY(editor.editor->getAction("select-since-save"));
			QCOMPARE(editor.editor->lastSavedTime(), qint64(0));
			QCOMPARE(editor.editor->selectSinceLastSave(), 3);
			auto const now = QDateTime::currentSecsSinceEpoch();
			setTimes(0, now - 2000, now - 1000);
			setTimes(1, now - 2000, now + 1000);
			setTimes(2, now - 2000, now - 1000);
			second_uuid = objects[1]->uuid();
			QVERIFY(editor.editor->saveTo(path, *format));
			QVERIFY(editor.editor->lastSavedTime() >= now);
			QVERIFY(editor.editor->lastSavedTime() <= QDateTime::currentSecsSinceEpoch());
			QCOMPARE(editor.editor->selectSinceLastSave(), 1);
			QCOMPARE(map.map->getFirstSelectedObject(), objects[1]);
		}
		{
			auto* window = new MainWindow();
			auto* controller = new MapEditorController(MapEditorController::MapEditor);
			auto const before = QDateTime::currentSecsSinceEpoch();
			QVERIFY(controller->loadFrom(path, *format, window));
			window->setController(controller);
			QVERIFY(controller->lastSavedTime() >= before);
			QCOMPARE(controller->getMap()->getCurrentPart()->getNumObjects(), 3);
			QCOMPARE(controller->selectSinceLastSave(), 1);
			QCOMPARE(controller->getMap()->getFirstSelectedObject()->uuid(), second_uuid);
			window->deleteLater();
		}

		// (3) The dialog's button.
		{
			SelectByDateDialog dialog(nullptr, 86400 * 365);
			auto* button = dialog.findChild<QPushButton*>(QStringLiteral("since_save_button"));
			QVERIFY(button);
			button->click();
			QCOMPARE(dialog.from(), qint64(86400 * 365));
			QCOMPARE(dialog.kind(), DateKind::Modified);
			QVERIFY(dialog.to() >= QDateTime::currentSecsSinceEpoch());
			SelectByDateDialog plain(nullptr);
			QVERIFY(!plain.findChild<QPushButton*>(QStringLiteral("since_save_button")));
		}
	}

	/** The design notes, "GPX: lines as tracks or as routes". */
	void gpxLines()
	{
		auto const* format = FileFormats.findFormat("OGR-export-GPX");
		if (!format || !format->supportsFileExport())
			QSKIP("GDAL has no GPX driver which writes.");
		BasicMap map;
		Georeferencing georef;
		georef.setScaleDenominator(10000);
		georef.setProjectedRefPoint(QPointF(500000.0, 5200000.0));
		if (!georef.setProjectedCRS(QStringLiteral("UTM"), QStringLiteral("+proj=utm +zone=13 +datum=WGS84 +units=m +no_defs"))
		    || georef.getState() != Georeferencing::Geospatial)
			QSKIP("UTM georeferencing is not available.");
		map.map->setGeoreferencing(georef);
		auto* path_object = new PathObject(map.line);
		path_object->addCoordinate(MapCoord(0.0, 0.0));
		path_object->addCoordinate(MapCoord(10.0, 0.0));
		path_object->addCoordinate(MapCoord(10.0, 10.0));
		map.map->addObject(path_object);
		auto* point = new PointObject(map.point);
		point->setPosition(MapCoord(20.0, 20.0));
		map.map->addObject(point);

		QTemporaryDir dir;
		QVERIFY(dir.isValid());
		auto const written = [&](const char* name, const char* lines) {
			auto const path = QDir(dir.path()).filePath(QString::fromLatin1(name));
			auto exporter = format->makeExporter(path, map.map, nullptr);
			if (!exporter)
				return QByteArray();
			if (lines)
				exporter->setOption(QStringLiteral("foom gpx lines"), QString::fromLatin1(lines));
			if (!exporter->doExport())
				return QByteArray();
			exporter.reset();
			QFile file(path);
			return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
		};
		for (auto const* lines : { static_cast<const char*>(nullptr), "routes" })
		{
			auto const text = written(lines ? "routes.gpx" : "default.gpx", lines);
			QVERIFY(!text.isEmpty());
			QCOMPARE(text.count("<rte>"), 1);
			QCOMPARE(text.count("<rtept "), 3);
			QCOMPARE(text.count("<trk>"), 0);
			QCOMPARE(text.count("<wpt "), 1);
		}
		auto const text = written("tracks.gpx", "tracks");
		QVERIFY(!text.isEmpty());
		QCOMPARE(text.count("<trk>"), 1);
		QCOMPARE(text.count("<trkseg>"), 1);
		QCOMPARE(text.count("<trkpt "), 3);
		QCOMPARE(text.count("<rte>"), 0);
		QCOMPARE(text.count("<wpt "), 1);
		delete map.map;
	}

	/** The design notes, "Guides from another file". */
	void guidesFromFile()
	{
		auto const guide = [](Qt::Orientation orientation, qint32 position) {
			Guide g;
			g.orientation = orientation;
			g.position = position;
			return g;
		};
		Guides mine;
		mine.list = { guide(Qt::Vertical, 5000) };
		Guides theirs;
		theirs.list = { guide(Qt::Vertical, 5000), guide(Qt::Horizontal, -12500), guide(Qt::Vertical, 20000) };
		theirs.visible = false;
		theirs.locked = true;
		{
			auto merged = mine;
			QCOMPARE(mergeGuides(merged, theirs), 2);
			QCOMPARE(int(merged.list.size()), 3);
			QVERIFY(merged.list[0] == theirs.list[0] && merged.list[1] == theirs.list[1] && merged.list[2] == theirs.list[2]);
			QVERIFY(merged.visible && !merged.locked);
			QCOMPARE(mergeGuides(merged, theirs), 0);
			QCOMPARE(int(merged.list.size()), 3);
		}

		QTemporaryDir dir;
		QVERIFY(dir.isValid());
		auto const path = QDir(dir.path()).filePath(QStringLiteral("guides.omap"));
		{
			BasicMap other;
			other.map->setGuides(theirs);
			auto const* format = FileFormats.findFormat("XML");
			QVERIFY(format);
			auto exporter = format->makeExporter(path, other.map, nullptr);
			QVERIFY(exporter && exporter->doExport());
			delete other.map;
		}
		auto const not_a_map = QDir(dir.path()).filePath(QStringLiteral("other.omap"));
		{
			QFile file(not_a_map);
			QVERIFY(file.open(QIODevice::WriteOnly));
			file.write("no map");
		}

		BasicMap map;
		map.map->setGuides(mine);
		Editor editor(map.map);
		auto* aids = editor.editor->viewAids();
		QVERIFY(aids);
		auto* action = editor.editor->getAction("guides-load");
		QVERIFY(action);
		QVERIFY(action->isEnabled());
		auto const steps = map.map->undoManager().undoStepCount();
		QString error;
		QCOMPARE(aids->loadGuidesFrom(not_a_map, &error), -1);
		QVERIFY(!error.isEmpty());
		QCOMPARE(int(map.map->guides().list.size()), 1);
		QCOMPARE(map.map->undoManager().undoStepCount(), steps);

		QCOMPARE(aids->loadGuidesFrom(path), 2);
		QCOMPARE(int(map.map->guides().list.size()), 3);
		QVERIFY(map.map->guides().list[1] == theirs.list[1]);
		QVERIFY(map.map->guides().list[2] == theirs.list[2]);
		QVERIFY(map.map->guides().visible && !map.map->guides().locked);
		QCOMPARE(map.map->undoManager().undoStepCount(), steps + 1);
		QCOMPARE(aids->loadGuidesFrom(path), 0);
		QCOMPARE(map.map->undoManager().undoStepCount(), steps + 1);
		QVERIFY(map.map->undoManager().undo());
		QCOMPARE(int(map.map->guides().list.size()), 1);
		QVERIFY(map.map->guides().list[0] == mine.list[0]);

		aids->setGuidesLocked(true);
		QVERIFY(!action->isEnabled());
		error.clear();
		QCOMPARE(aids->loadGuidesFrom(path, &error), -1);
		QVERIFY(!error.isEmpty());
		QCOMPARE(int(map.map->guides().list.size()), 1);
	}

	/** The design notes, "Split class". */
	void splitHeightClass()
	{
		std::vector<HeightClass> classes = {
			{ 0.0, 2.0, qRgb(1, 2, 3), qRgb(4, 5, 6) },
			{ 2.0, 12.0, qRgb(0, 0, 0), qRgb(255, 128, 64) },
			{ 12.0, 30.0, qRgb(7, 8, 9), qRgb(10, 11, 12) },
		};
		auto const before = classes;
		QVERIFY(!OpenOrienteering::splitHeightClass(classes, 3));
		QCOMPARE(int(classes.size()), 3);
		QVERIFY(OpenOrienteering::splitHeightClass(classes, 1));
		QCOMPARE(int(classes.size()), 4);
		QCOMPARE(classes[1].from, 2.0);
		QCOMPARE(classes[1].to, 7.0);
		QCOMPARE(classes[1].from_color, qRgb(0, 0, 0));
		QCOMPARE(classes[1].to_color, qRgb(128, 64, 32));
		QCOMPARE(classes[2].from, 7.0);
		QCOMPARE(classes[2].to, 12.0);
		QCOMPARE(classes[2].from_color, qRgb(128, 64, 32));
		QCOMPARE(classes[2].to_color, qRgb(255, 128, 64));
		QCOMPARE(classes[0].to, before[0].to);
		QCOMPARE(classes[0].to_color, before[0].to_color);
		QCOMPARE(classes[3].from, before[2].from);
		QCOMPARE(classes[3].from_color, before[2].from_color);

		VegetationHeightDialog dialog(nullptr);
		auto* table = dialog.findChild<QTableWidget*>();
		auto* button = dialog.findChild<QPushButton*>(QStringLiteral("split_class_button"));
		QVERIFY(table && button);
		QCOMPARE(int(dialog.options().classes.size()), 4);
		table->setCurrentCell(2, 0);
		button->click();
		auto const split = dialog.options().classes;
		QCOMPARE(int(split.size()), 5);
		QCOMPARE(split[2].from, 2.0);
		QCOMPARE(split[2].to, 7.0);
		QCOMPARE(split[3].from, 7.0);
		QCOMPARE(split[3].to, 12.0);
		QCOMPARE(split[4].from, 12.0);
		QCOMPARE(table->currentRow(), 2);
	}

	/** The design notes, "Embedded raster templates": the field of the settings dialog. */
	void embedLimitSetting()
	{
#ifdef MAPPER_TEST_GDAL
		auto const key = QStringLiteral("Templates/embed_limit_mb");
		QSettings().remove(key);
		{
			GdalSettingsPage page;
			auto* field = page.findChild<QDoubleSpinBox*>(QStringLiteral("embed_limit_mb"));
			QVERIFY(field);
			QCOMPARE(field->value(), 2.0);
			QCOMPARE(TemplateImage::embedLimitBytes(), qint64(2) * 1024 * 1024);
			field->setValue(7.5);
			page.apply();
		}
		QCOMPARE(QSettings().value(key).toDouble(), 7.5);
		QCOMPARE(TemplateImage::embedLimitBytes(), qint64(7.5 * 1024 * 1024));
		{
			GdalSettingsPage page;
			auto* field = page.findChild<QDoubleSpinBox*>(QStringLiteral("embed_limit_mb"));
			QVERIFY(field);
			QCOMPARE(field->value(), 7.5);
		}
		QSettings().remove(key);
#else
		QSKIP("The field is on the page of the GDAL settings.");
#endif
	}

	/** The design notes, "The size report". */
	void mapSizeReport()
	{
		BasicMap map;
		auto* second = new MapPart(QStringLiteral("second"), map.map);
		map.map->addPart(second, 1);
		map.map->getPart(0)->addObject(straightLine(map.line, 0.0));
		map.map->getPart(0)->addObject(triangle(map.area, 10.0));
		second->addObject(straightLine(map.line, 20.0));

		auto const unsaved = OpenOrienteering::mapSizeReport(*map.map, QString{});
		QCOMPARE(unsaved.file_bytes, qint64(-1));
		QCOMPARE(unsaved.objects, 3);
		QCOMPARE(unsaved.symbols, 3);
		QCOMPARE(unsaved.colors, 1);
		QCOMPARE(unsaved.templates, 0);
		QVERIFY2(unsaved.text().startsWith(QLatin1String("The map has no file yet.")), qPrintable(unsaved.text()));
		QVERIFY(unsaved.text().contains(QLatin1String("3 objects")));

		QTemporaryDir dir;
		QVERIFY(dir.isValid());
		auto const path = QDir(dir.path()).filePath(QStringLiteral("size.omap"));
		auto const* format = FileFormats.findFormat("XML");
		QVERIFY(format);
		{
			auto exporter = format->makeExporter(path, map.map, nullptr);
			QVERIFY(exporter && exporter->doExport());
		}
		auto const saved = OpenOrienteering::mapSizeReport(*map.map, path);
		QVERIFY(saved.file_bytes > 0);
		QCOMPARE(saved.file_bytes, QFileInfo(path).size());
		QVERIFY2(saved.text().contains(QLocale().toString(saved.file_bytes)), qPrintable(saved.text()));
		QVERIFY(saved.text().startsWith(QLatin1String("File: ")));

		Editor editor(map.map);
		QVERIFY(editor.editor->mapSizeText().startsWith(QLatin1String("The map has no file yet.")));
		QVERIFY(editor.editor->runMapCheck() >= 0);
	}
};


QTEST_MAIN(EditingExtrasTest)
#include "editing_extras_t.moc"
