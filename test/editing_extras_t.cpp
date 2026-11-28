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
#include <vector>

#include <QtGlobal>
#include <QtTest>
#include <QAction>
#include <QCoreApplication>
#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QString>

#include "global.h"
#include "core/georeferencing.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/map_coord.h"
#include "core/map_part.h"
#include "core/map_view.h"
#include "core/objects/object.h"
#include "core/symbols/area_symbol.h"
#include "core/symbols/line_symbol.h"
#include "core/symbols/point_symbol.h"
#include "core/symbols/symbol.h"
#include "gui/main_window.h"
#include "gui/map/map_editor.h"
#include "gui/map/map_widget.h"
#include "gui/map/numeric_entry_bar.h"
#include "gui/widgets/symbol_widget.h"
#include "tools/draw_circle_tool.h"
#include "tools/draw_rectangle_tool.h"
#include "tools/tool.h"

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
};


QTEST_MAIN(EditingExtrasTest)
#include "editing_extras_t.moc"
