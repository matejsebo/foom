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

#include <QtGlobal>
#include <QtMath>
#include <QtTest>
#include <QApplication>
#include <QByteArray>
#include <QColor>
#include <QCoreApplication>
#include <QImage>
#include <QObject>
#include <QPixmap>
#include <QPointF>
#include <QString>

#include "global.h"
#include "settings.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/map_coord.h"
#include "core/map_view.h"
#include "core/objects/object.h"
#include "core/symbols/line_symbol.h"
#include "gui/main_window.h"
#include "gui/map/map_editor.h"
#include "gui/map/map_widget.h"

using namespace OpenOrienteering;


/**
 * @test Tests that the map and the icons of the symbols are drawn in the pixels
 *       of the screen where a screen has several pixels for a unit of a window.
 *
 * Such a screen draws a picture which has one pixel for a unit with each pixel
 * as a block of several. The test runs with two pixels for a unit: by the
 * screen itself where it has them, and by the scale factor of Qt elsewhere.
 */
class ScreenPixelsTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase()
	{
		QCoreApplication::setOrganizationName(QStringLiteral("OpenOrienteering.org"));
		QCoreApplication::setApplicationName(QString::fromLatin1(metaObject()->className()));
		doStaticInitializations();
	}

	/// A sloping line of the map has pixels of its own in the picture of the map widget.
	void mapPictureTest()
	{
		auto* map = new Map();  // owned by the editor
		map->setScaleDenominator(10000);
		auto* black = new MapColor(QStringLiteral("black"), 0);
		black->setCmyk(MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
		map->addColor(black, 0);
		auto* line = new LineSymbol();
		line->setNumberComponent(0, 101);
		line->setLineWidth(0.5);
		line->setColor(black);
		map->addSymbol(line, 0);
		auto* path = new PathObject(line);
		path->addCoordinate(MapCoord(-20.0, -7.0));
		path->addCoordinate(MapCoord(20.0, 7.0));
		map->addObject(path);

		auto* window = new MainWindow();
		auto* editor = new MapEditorController(MapEditorController::MapEditor, map);
		window->setController(editor);
		auto* map_widget = editor->getMainWidget();
		window->setAttribute(Qt::WA_DontShowOnScreen);
		window->resize(900, 700);
		window->show();
		QCoreApplication::processEvents();
		map_widget->getMapView()->setCenter(MapCoord(0, 0));
		map_widget->getMapView()->setZoom(2.0);
		QCoreApplication::processEvents();

		auto const image = map_widget->grab().toImage();
		auto const ratio = image.devicePixelRatio();
		if (ratio < 1.5)
		{
			window->deleteLater();
			QSKIP("The screen has one pixel for a unit.");
		}
		// Along the line, the blocks of pixels which stand for one unit of the widget: on its edge a
		// block has pixels of different colours when the line is drawn in the pixels of the screen.
		auto const block = qRound(ratio);
		auto uniform = 0;
		auto mixed = 0;
		for (int step = 5; step <= 95; ++step)
		{
			auto const at = map_widget->mapToViewport(MapCoord(-20.0 + 0.4 * step, -7.0 + 0.14 * step));
			for (int dy = -6; dy <= 6; ++dy)
			{
				auto const x = int(at.x()) * block;
				auto const y = (int(at.y()) + dy) * block;
				if (!image.valid(x, y) || !image.valid(x + block - 1, y + block - 1))
					continue;
				auto same = true;
				for (int by = 0; by < block; ++by)
				{
					for (int bx = 0; bx < block; ++bx)
						same = same && image.pixel(x + bx, y + by) == image.pixel(x, y);
				}
				++(same ? uniform : mixed);
			}
		}
		window->deleteLater();
		QVERIFY2(uniform > 200, QByteArray::number(uniform).constData());
		QVERIFY2(mixed >= 60, QByteArray(QByteArray::number(mixed) + " blocks along the line have pixels of their own").constData());
	}

	/// The icon of a symbol has the pixels of the screen, and the size in units which the settings give.
	void symbolIconTest()
	{
		auto const ratio = qApp->devicePixelRatio();
		if (ratio < 1.5)
			QSKIP("The screen has one pixel for a unit.");
		Map map;
		auto* black = new MapColor(QStringLiteral("black"), 0);
		black->setCmyk(MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
		map.addColor(black, 0);
		auto* line = new LineSymbol();
		line->setNumberComponent(0, 101);
		line->setLineWidth(0.5);
		line->setColor(black);
		map.addSymbol(line, 0);
		auto const size = Settings::getInstance().getSymbolWidgetIconSizePx();
		auto const icon = line->getIcon(&map);
		QVERIFY(!icon.isNull());
		QCOMPARE(icon.devicePixelRatio(), ratio);
		QCOMPARE(icon.width(), qRound(size * ratio));
		QCOMPARE(icon.height(), qRound(size * ratio));
		// A pixmap of it keeps the pixels, and is as large as the icon is in units.
		auto const pixmap = QPixmap::fromImage(icon);
		QCOMPARE(pixmap.devicePixelRatio(), ratio);
		QCOMPARE(qRound(pixmap.width() / pixmap.devicePixelRatio()), size);
	}
};


int main(int argc, char** argv)
{
#ifndef Q_OS_MACOS
	// Two pixels for a unit, where the screen does not say so itself.
	if (qEnvironmentVariableIsEmpty("QT_SCALE_FACTOR"))
		qputenv("QT_SCALE_FACTOR", "2");
#endif
	QApplication app(argc, argv);
	app.setAttribute(Qt::AA_Use96Dpi, true);
	QTEST_SET_MAIN_SOURCE_PATH
	ScreenPixelsTest test;
	return QTest::qExec(&test, argc, argv);
}

#include "screen_pixels_t.moc"  // IWYU pragma: keep
