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
#include <utility>
#include <vector>

#include <QtGlobal>
#include <QtTest>
#include <QByteArray>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLatin1String>
#include <QLineEdit>
#include <QListWidget>
#include <QLineF>
#include <QObject>
#include <QPointF>
#include <QPolygonF>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRadioButton>
#include <QRectF>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>

#include <gdal.h>
#include <ogr_api.h>
#include <ogr_srs_api.h>

#include "test_config.h"

#include "global.h"
#include "core/georeferencing.h"
#include "core/map.h"
#include "core/map_coord.h"
#include "core/objects/object.h"
#include "core/objects/text_object.h"
#include "core/symbols/line_symbol.h"
#include "core/symbols/symbol.h"
#include "fileformats/file_format.h"
#include "fileformats/file_format_registry.h"
#include "fileformats/file_import_export.h"
#include "gdal/geodata_import.h"
#include "gdal/geodata_import_dialog.h"
#include "gdal/import_rule_choice.h"
#include "undo/undo_manager.h"

using namespace OpenOrienteering;


namespace {

constexpr double ref_e = 500000.0;
constexpr double ref_n = 5000000.0;

using Points = std::vector<QPointF>;
using Fields = std::vector<std::pair<const char*, const char*>>;

void addFeature(OGRLayerH layer, OGRwkbGeometryType type, const Points& points, const Fields& fields = {})
{
	auto* feature = OGR_F_Create(OGR_L_GetLayerDefn(layer));
	for (auto const& field : fields)
	{
		auto const index = OGR_F_GetFieldIndex(feature, field.first);
		if (index >= 0)
			OGR_F_SetFieldString(feature, index, field.second);
	}
	OGRGeometryH geometry = nullptr;
	if (type == wkbPolygon)
	{
		auto* ring = OGR_G_CreateGeometry(wkbLinearRing);
		for (auto const& p : points)
			OGR_G_AddPoint_2D(ring, p.x(), p.y());
		OGR_G_CloseRings(ring);
		geometry = OGR_G_CreateGeometry(wkbPolygon);
		OGR_G_AddGeometryDirectly(geometry, ring);
	}
	else if (type == wkbPoint)
	{
		geometry = OGR_G_CreateGeometry(wkbPoint);
		OGR_G_SetPoint_2D(geometry, 0, points.front().x(), points.front().y());
	}
	else
	{
		geometry = OGR_G_CreateGeometry(wkbLineString);
		for (auto const& p : points)
			OGR_G_AddPoint_2D(geometry, p.x(), p.y());
	}
	OGR_F_SetGeometryDirectly(feature, geometry);
	OGR_L_CreateFeature(layer, feature);
	OGR_F_Destroy(feature);
}

void addStringField(OGRLayerH layer, const char* name)
{
	auto* field = OGR_Fld_Create(name, OFTString);
	OGR_L_CreateField(layer, field, TRUE);
	OGR_Fld_Destroy(field);
}

/// Road C: 200 vertices, wiggling by 0.3 m, so simplification at 0.5 mm (5 m) removes most.
Points roadC()
{
	Points points;
	for (int i = 0; i < 200; ++i)
		points.emplace_back(499000.0 + 2.0 * i, 4999000.0 + 0.3 * std::sin(i * 0.5));
	return points;
}

void setupMap(Map& map)
{
	map.setScaleDenominator(10000);
	Georeferencing georef;
	georef.setScaleDenominator(10000);
	georef.setProjectedCRS(QStringLiteral("UTM 13"), QStringLiteral("+proj=utm +zone=13 +datum=WGS84"));
	georef.setProjectedRefPoint(QPointF(ref_e, ref_n), false, false);
	map.setGeoreferencing(georef);
	auto* road = new LineSymbol();
	road->setName(QStringLiteral("Road"));
	road->setNumberComponent(0, 501);
	road->setLineWidth(0.35);
	map.addSymbol(road, 0);
}

std::vector<Object*> allObjects(Map& map)
{
	std::vector<Object*> result;
	map.applyOnAllObjects([&result](Object* object) { result.push_back(object); });
	return result;
}

Object* findByTag(Map& map, const QString& key, const QString& value)
{
	for (auto* object : allObjects(map))
	{
		if (object->getTag(key) == value)
			return object;
	}
	return nullptr;
}

/// The distance from p to the nearest first vertex of any object.
double nearestFirstVertex(Map& map, const QPointF& p)
{
	auto best = 1e9;
	for (auto* object : allObjects(map))
		best = std::min(best, QLineF(QPointF(MapCoordF(object->getRawCoordinateVector().front())), p).length());
	return best;
}

int countType(Map& map, Object::Type type)
{
	auto const objects = allObjects(map);
	return int(std::count_if(begin(objects), end(objects), [type](const Object* o) { return o->getType() == type; }));
}

MapCoordF expected(const Map& map, double e, double n)
{
	return map.getGeoreferencing().toMapCoordF(QPointF(e, n));
}

double distance(const MapCoordF& a, const MapCoordF& b)
{
	return QLineF(QPointF(a), QPointF(b)).length();
}

double distanceToPolyline(const QPointF& p, const MapCoordVector& coords)
{
	auto best = 1e9;
	for (std::size_t i = 0; i + 1 < coords.size(); ++i)
	{
		auto const a = QPointF(MapCoordF(coords[i]));
		auto const b = QPointF(MapCoordF(coords[i + 1]));
		auto const ab = b - a;
		auto const len2 = QPointF::dotProduct(ab, ab);
		auto t = len2 > 0 ? QPointF::dotProduct(p - a, ab) / len2 : 0.0;
		t = qBound(0.0, t, 1.0);
		best = std::min(best, QLineF(p, a + t * ab).length());
	}
	return best;
}

}  // namespace



template <class T>
T* child(QObject& parent, const char* name)
{
	auto* found = parent.findChild<T*>(QString::fromLatin1(name));
	if (!found)
		qFatal("No child %s", name);
	return found;
}

void selectData(QComboBox* combo, int data)
{
	combo->setCurrentIndex(combo->findData(data));
}

void selectText(QComboBox* combo, const QString& text)
{
	combo->setCurrentIndex(combo->findText(text));
}

/**
 * Tests the import options for geodata.
 *
 * See the design notes, "Import options", Accept.
 */
class GeodataImportTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase()
	{
		doStaticInitializations();
		GDALAllRegister();
		QVERIFY(dir.isValid());
		writeGeoPackage();
		writeShapefile(plainShp(), { { { 500010, 5000020 }, { 500030, 5000040 } }, { { 500060, 5000060 }, { 500070, 5000090 } } });
		writeShapefile(smallShp(), { { { 10, 20 }, { 30, 40 } }, { { 50, 60 }, { 70, 90 } } });
		writeDxf();
	}

	/// Accept (1)
	void layersTest()
	{
		QString error;
		auto const layers = geodataLayers(gpkg(), &error);
		QVERIFY2(error.isEmpty(), qPrintable(error));
		QCOMPARE(int(layers.size()), 2);
		QCOMPARE(layers[0].name, QStringLiteral("roads"));
		QCOMPARE(layers[0].geometry, GeodataLayer::Line);
		QCOMPARE(layers[0].features, qint64(3));
		QCOMPARE(layers[1].name, QStringLiteral("buildings"));
		QCOMPARE(layers[1].geometry, GeodataLayer::Polygon);
		QCOMPARE(layers[1].features, qint64(2));
		QVERIFY(geodataAttributes(gpkg()).contains(QStringLiteral("kind")));
	}

	/// Accept (2)
	void layerFilterTest()
	{
		Map map;
		setupMap(map);
		GeodataImportOptions options;
		options.layers = QStringList{ QStringLiteral("buildings") };
		auto const result = importGeodata(map, { gpkg() }, options);
		QVERIFY2(result.ok, qPrintable(result.error));
		QCOMPARE(map.getNumObjects(), 2);
		for (auto* object : allObjects(map))
		{
			QCOMPARE(object->getType(), Object::Path);
			QVERIFY(object->getSymbol()->getContainedTypes() & Symbol::Area);
		}
	}

	/// Accept (3)
	void detectedTest()
	{
		Map map;
		setupMap(map);
		auto const result = importGeodata(map, { gpkg() }, {});
		QVERIFY2(result.ok, qPrintable(result.error));
		QCOMPARE(map.getNumObjects(), 5);
		auto* road_b = findByTag(map, QStringLiteral("name"), QStringLiteral("B"));
		QVERIFY(road_b);
		auto const& coords = road_b->getRawCoordinateVector();
		QCOMPARE(int(coords.size()), 2);
		QVERIFY(distance(MapCoordF(coords[0]), expected(map, 500020, 5000020)) < 0.01);
		QVERIFY(distance(MapCoordF(coords[1]), expected(map, 500080, 5000020)) < 0.01);
	}

	/// Accept (4)
	void overrideTest()
	{
		Map map;
		setupMap(map);
		GeodataImportOptions options;
		options.crs_mode = GeodataImportOptions::CrsOverride;
		options.crs_spec = QStringLiteral("EPSG:32613");
		auto const result = importGeodata(map, { plainShp() }, options);
		QVERIFY2(result.ok, qPrintable(result.error));
		QCOMPARE(map.getNumObjects(), 2);
		QVERIFY(nearestFirstVertex(map, QPointF(expected(map, 500010, 5000020))) < 0.01);
		QVERIFY(nearestFirstVertex(map, QPointF(expected(map, 500060, 5000060))) < 0.01);
	}

	/// Accept (5)
	void unreferencedTest_data()
	{
		QTest::addColumn<int>("units");
		QTest::addColumn<double>("custom");
		QTest::addColumn<double>("rotation");
		QTest::addColumn<QPointF>("offset");
		QTest::addColumn<QPointF>("first");

		QTest::newRow("1 mm per unit") << int(GeodataImportOptions::MillimetresOnPaper) << 1.0 << 0.0 << QPointF() << QPointF(10, -20);
		QTest::newRow("1 m per unit") << int(GeodataImportOptions::MetresOnGround) << 1.0 << 0.0 << QPointF() << QPointF(1, -2);
		QTest::newRow("custom 2.5") << int(GeodataImportOptions::CustomMillimetres) << 2.5 << 0.0 << QPointF() << QPointF(25, -50);
		QTest::newRow("rotated, offset") << int(GeodataImportOptions::MillimetresOnPaper) << 1.0 << 90.0 << QPointF(10, 20) << QPointF(-10, -30);
	}

	void unreferencedTest()
	{
		QFETCH(int, units);
		QFETCH(double, custom);
		QFETCH(double, rotation);
		QFETCH(QPointF, offset);
		QFETCH(QPointF, first);

		Map map;
		setupMap(map);
		GeodataImportOptions options;
		options.crs_mode = GeodataImportOptions::CrsUnreferenced;
		options.units = GeodataImportOptions::Units(units);
		options.custom_mm_per_unit = custom;
		options.rotation_deg = rotation;
		options.offset_mm = offset;
		auto const result = importGeodata(map, { smallShp() }, options);
		QVERIFY2(result.ok, qPrintable(result.error));
		QCOMPARE(map.getNumObjects(), 2);
		auto const nearest = nearestFirstVertex(map, first);
		QVERIFY2(nearest < 0.001, qPrintable(QString::number(nearest)));
	}

	/// Accept (6)
	void clipTest()
	{
		Map map;
		setupMap(map);
		GeodataImportOptions options;
		options.clip = geodataClipBox(map, QRectF(QPointF(500000, 4999990), QPointF(500100, 5000100)));
		QCOMPARE(options.clip.size(), 4);
		auto const result = importGeodata(map, { gpkg() }, options);
		QVERIFY2(result.ok, qPrintable(result.error));
		QCOMPARE(map.getNumObjects(), 3);  // roads A (cut) and B, building P1

		auto const box = options.clip.boundingRect().adjusted(-0.001, -0.001, 0.001, 0.001);
		for (auto* object : allObjects(map))
		{
			for (auto const& coord : object->getRawCoordinateVector())
				QVERIFY(box.contains(QPointF(MapCoordF(coord))));
		}

		auto* road_a = findByTag(map, QStringLiteral("name"), QStringLiteral("A"));
		QVERIFY(road_a);
		auto const& coords = road_a->getRawCoordinateVector();
		auto const min_x = std::min_element(begin(coords), end(coords), [](auto const& a, auto const& b) { return a.x() < b.x(); })->x();
		QVERIFY(std::abs(min_x - expected(map, 500000, 5000000).x()) < 0.01);
		QVERIFY(!findByTag(map, QStringLiteral("name"), QStringLiteral("C")));
	}

	/// Accept (7)
	void layerTagTest()
	{
		{
			Map map;
			setupMap(map);
			GeodataImportOptions options;
			options.layer_tag = GeodataImportOptions::LayerNameTag;
			QVERIFY(importGeodata(map, { gpkg() }, options).ok);
			for (auto* object : allObjects(map))
			{
				auto const expected_layer = object->getSymbol()->getContainedTypes() & Symbol::Area ? QStringLiteral("buildings") : QStringLiteral("roads");
				QCOMPARE(object->getTag(QStringLiteral("layer_name")), expected_layer);
			}
		}
		{
			Map map;
			setupMap(map);
			GeodataImportOptions options;
			options.layer_tag = GeodataImportOptions::AttributeTag;
			options.layer_tag_attribute = QStringLiteral("kind");
			QVERIFY(importGeodata(map, { gpkg() }, options).ok);
			QCOMPARE(findByTag(map, QStringLiteral("name"), QStringLiteral("A"))->getTag(QStringLiteral("layer_name")), QStringLiteral("track"));
			QCOMPARE(findByTag(map, QStringLiteral("name"), QStringLiteral("B"))->getTag(QStringLiteral("layer_name")), QStringLiteral("path"));
		}
	}

	/// Accept (8)
	void textTest()
	{
		Map map;
		setupMap(map);
		GeodataImportOptions options;
		options.crs_mode = GeodataImportOptions::CrsUnreferenced;
		options.units = GeodataImportOptions::MillimetresOnPaper;
		options.blocks_as_points = true;
		options.text_attribute = QStringLiteral("BlockName");
		auto const result = importGeodata(map, { dxf() }, options);
		QVERIFY2(result.ok, qPrintable(result.error));
		QCOMPARE(countType(map, Object::Point), 3);
		QCOMPARE(countType(map, Object::Text), 3);
		auto const objects = allObjects(map);
		for (auto* object : objects)
		{
			if (object->getType() != Object::Text)
				continue;
			auto* text = static_cast<TextObject*>(object);
			QCOMPARE(text->getText(), QStringLiteral("TREE"));
			auto const anchor = MapCoordF(text->getAnchorCoordF());
			auto const at_point = std::any_of(begin(objects), end(objects), [&anchor](const Object* o) {
				return o->getType() == Object::Point && distance(MapCoordF(o->getRawCoordinateVector().front()), anchor) < 0.001;
			});
			QVERIFY(at_point);
		}
	}

	/// Accept (9)
	void blocksTest()
	{
		{
			Map map;
			setupMap(map);
			GeodataImportOptions options;
			options.crs_mode = GeodataImportOptions::CrsUnreferenced;
			options.units = GeodataImportOptions::MillimetresOnPaper;
			options.blocks_as_points = true;
			QVERIFY(importGeodata(map, { dxf() }, options).ok);
			QCOMPARE(map.getNumObjects(), 3);
			for (auto* object : allObjects(map))
			{
				QCOMPARE(object->getType(), Object::Point);
				QCOMPARE(object->getTag(QStringLiteral("BlockName")), QStringLiteral("TREE"));
			}
		}
		{
			Map map;
			setupMap(map);
			GeodataImportOptions options;
			options.crs_mode = GeodataImportOptions::CrsUnreferenced;
			options.units = GeodataImportOptions::MillimetresOnPaper;
			QVERIFY(importGeodata(map, { dxf() }, options).ok);
			QCOMPARE(countType(map, Object::Point), 0);
			QCOMPARE(countType(map, Object::Path), 3);
		}
	}

	/// Accept (10)
	void simplifyTest()
	{
		Map map;
		setupMap(map);
		GeodataImportOptions options;
		options.layers = QStringList{ QStringLiteral("roads") };
		options.simplify_mm = 0.5;
		QVERIFY(importGeodata(map, { gpkg() }, options).ok);
		auto* road_c = findByTag(map, QStringLiteral("name"), QStringLiteral("C"));
		QVERIFY(road_c);
		auto const& coords = road_c->getRawCoordinateVector();
		QVERIFY(coords.size() < 200);
		for (auto const& p : roadC())
			QVERIFY(distanceToPolyline(QPointF(expected(map, p.x(), p.y())), coords) <= 0.5 + 0.001);
	}

	/// Accept (11)
	void crtTest()
	{
		auto const crt = dir.filePath(QStringLiteral("roads.crt"));
		{
			QFile file(crt);
			QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
			file.write("501 layer_name = roads\n");
		}
		{
			Map map;
			setupMap(map);
			GeodataImportOptions options;
			options.layers = QStringList{ QStringLiteral("roads") };
			options.layer_tag = GeodataImportOptions::LayerNameTag;
			options.crt_file = crt;
			auto const result = importGeodata(map, { gpkg() }, options);
			QVERIFY2(result.ok, qPrintable(result.error));
			QCOMPARE(map.getNumObjects(), 3);
			for (auto* object : allObjects(map))
				QCOMPARE(object->getSymbol(), map.getSymbol(0));
		}
		{
			Map map;
			setupMap(map);
			GeodataImportOptions options;
			options.layers = QStringList{ QStringLiteral("roads") };
			QVERIFY(importGeodata(map, { gpkg() }, options).ok);
			for (auto* object : allObjects(map))
			{
				QVERIFY(object->getSymbol() != map.getSymbol(0));
				QCOMPARE(object->getSymbol()->getType(), Symbol::Line);
			}
		}
	}

	/// Accept (12)
	void severalFilesTest()
	{
		Map map;
		setupMap(map);
		auto const symbols_before = map.getNumSymbols();
		auto const result = importGeodata(map, { gpkg(), plainShp() }, {});
		QVERIFY2(result.ok, qPrintable(result.error));
		QCOMPARE(map.getNumObjects(), 7);
		QCOMPARE(result.objects, 7);
		// Default line and area symbols, once each.
		QCOMPARE(map.getNumSymbols(), symbols_before + 2);
		QVERIFY(map.undoManager().undo());
		QCOMPARE(map.getNumObjects(), 0);
	}

	/// Accept (13)
	/// Remembering the options between imports (the design notes, "Remembered options")
	void rememberOptionsTest()
	{
		QCoreApplication::setOrganizationName(QStringLiteral("OpenOrienteering.org"));
		QCoreApplication::setApplicationName(QStringLiteral("GeodataImportTest"));
		QSettings().remove(QStringLiteral("GeodataImport"));
		Map map;
		setupMap(map);
		QRectF const view(-10.0, -10.0, 20.0, 20.0);
		auto const box = QRectF(QPointF(500000, 4999990), QPointF(500100, 5000100));

		// (1) Without anything remembered: the defaults
		{
			GeodataImportDialog dialog({ gpkg() }, map, view);
			auto const options = dialog.options();
			QCOMPARE(options.crs_mode, GeodataImportOptions::CrsDetected);
			QVERIFY(options.clip.isEmpty());
			QCOMPARE(options.layer_tag, GeodataImportOptions::NoLayerTag);
			QVERIFY(options.text_attribute.isEmpty());
			QCOMPARE(options.simplify_mm, 0.0);
			QVERIFY(options.crt_file.isEmpty());

			// Chosen and accepted
			child<QRadioButton>(dialog, "override_radio")->setChecked(true);
			child<QLineEdit>(dialog, "crs_edit")->setText(QStringLiteral("EPSG:32613"));
			selectData(child<QComboBox>(dialog, "clip_combo"), 3);  // box
			double const values[4] = { box.left(), box.top(), box.right(), box.bottom() };
			for (int i = 0; i < 4; ++i)
				child<QDoubleSpinBox>(dialog, QByteArray(QByteArray("box_spin_") + QByteArray::number(i)).constData())->setValue(values[i]);
			selectText(child<QComboBox>(dialog, "layer_tag_combo"), QStringLiteral("kind"));
			selectText(child<QComboBox>(dialog, "text_combo"), QStringLiteral("name"));
			child<QDoubleSpinBox>(dialog, "simplify_spin")->setValue(0.5);
			selectData(child<QComboBox>(dialog, "symbols_combo"), 1);  // CRT file
			child<QLineEdit>(dialog, "crt_edit")->setText(dir.filePath(QStringLiteral("rules.crt")));
			dialog.accept();
		}

		// (2) The next dialog starts with what was accepted
		{
			GeodataImportDialog dialog({ gpkg() }, map, view);
			auto const options = dialog.options();
			QCOMPARE(options.crs_mode, GeodataImportOptions::CrsOverride);
			QCOMPARE(options.crs_spec, QStringLiteral("EPSG:32613"));
			QCOMPARE(options.clip, geodataClipBox(map, box));
			QCOMPARE(options.layer_tag, GeodataImportOptions::AttributeTag);
			QCOMPARE(options.layer_tag_attribute, QStringLiteral("kind"));
			QCOMPARE(options.text_attribute, QStringLiteral("name"));
			QCOMPARE(options.simplify_mm, 0.5);
			QCOMPARE(options.crt_file, dir.filePath(QStringLiteral("rules.crt")));
			QVERIFY(options.layers.isEmpty());  // the layers are not remembered: all checked

			// (3) A rejected dialog stores nothing
			child<QDoubleSpinBox>(dialog, "simplify_spin")->setValue(2.0);
			dialog.reject();
		}
		{
			GeodataImportDialog dialog({ gpkg() }, map, view);
			QCOMPARE(dialog.options().simplify_mm, 0.5);

			// Unreferenced with its units
			child<QRadioButton>(dialog, "unreferenced_radio")->setChecked(true);
			selectData(child<QComboBox>(dialog, "units_combo"), int(GeodataImportOptions::CustomMillimetres));
			child<QDoubleSpinBox>(dialog, "custom_spin")->setValue(2.5);
			child<QDoubleSpinBox>(dialog, "offset_x_spin")->setValue(10.0);
			child<QDoubleSpinBox>(dialog, "offset_y_spin")->setValue(20.0);
			child<QDoubleSpinBox>(dialog, "rotation_spin")->setValue(90.0);
			selectData(child<QComboBox>(dialog, "clip_combo"), 2);  // current view
			dialog.accept();
		}
		{
			GeodataImportDialog dialog({ gpkg() }, map, view);
			auto const options = dialog.options();
			QCOMPARE(options.crs_mode, GeodataImportOptions::CrsUnreferenced);
			QCOMPARE(options.units, GeodataImportOptions::CustomMillimetres);
			QCOMPARE(options.custom_mm_per_unit, 2.5);
			QCOMPARE(options.offset_mm, QPointF(10.0, 20.0));
			QCOMPARE(options.rotation_deg, 90.0);
			QCOMPARE(options.clip.boundingRect(), view);
		}

		// (4) Attributes which the files lack are not chosen
		{
			GeodataImportDialog dialog({ smallShp() }, map, view);
			auto const options = dialog.options();
			QCOMPARE(options.layer_tag, GeodataImportOptions::NoLayerTag);
			QVERIFY(options.text_attribute.isEmpty());
			QCOMPARE(options.simplify_mm, 0.5);
		}

		// (5) A map without georeferencing gets unreferenced coordinates whatever was remembered
		QSettings().setValue(QStringLiteral("GeodataImport/crs_mode"), QStringLiteral("override"));
		{
			Map local;
			GeodataImportDialog dialog({ gpkg() }, local, view);
			QCOMPARE(dialog.options().crs_mode, GeodataImportOptions::CrsUnreferenced);
		}
		QSettings().remove(QStringLiteral("GeodataImport"));
	}

	/// The help page (the design notes, "Help page")
	void helpPageTest()
	{
		Map map;
		setupMap(map);
		GeodataImportDialog dialog({ gpkg() }, map, QRectF(-10.0, -10.0, 20.0, 20.0));
		auto* buttons = dialog.findChild<QDialogButtonBox*>();
		QVERIFY(buttons);
		QVERIFY(buttons->button(QDialogButtonBox::Help));

		auto const pages = QDir(QString::fromUtf8(MAPPER_TEST_SOURCE_DIR)).absoluteFilePath(QStringLiteral("../doc/manual/pages"));
		QFile page(pages + QStringLiteral("/import_geodata.md"));
		QVERIFY(page.open(QIODevice::ReadOnly));
		auto const text = QString::fromUtf8(page.readAll());
		QVERIFY(text.startsWith(QLatin1String("---")));
		QVERIFY(text.contains(QLatin1String("title: Importing Data")));
		for (auto const* heading : { "### Layers", "### Coordinate system", "### Options", "### The options of the last import" })
			QVERIFY2(text.contains(QLatin1String(heading)), heading);
		for (auto const* option : { "**As detected**", "**Override**", "**Unreferenced**", "**Clip**", "**Layer name tag**",
		                            "**Text from attribute**", "**Import block references as point objects**",
		                            "**Simplify**", "**Symbols**" })
			QVERIFY2(text.contains(QLatin1String(option)), option);

		QFile file_menu(pages + QStringLiteral("/file_menu.md"));
		QVERIFY(file_menu.open(QIODevice::ReadOnly));
		QVERIFY(file_menu.readAll().contains("(import_geodata.md)"));
	}

	void runnerTest()
	{
		auto const executable = QString::fromUtf8(FOOM_CLI_EXECUTABLE);
		QVERIFY2(QFileInfo::exists(executable), qPrintable(executable));

		Map map;
		setupMap(map);
		auto const map_path = dir.filePath(QStringLiteral("target.omap"));
		auto const* format = FileFormats.findFormat("XML");
		QVERIFY(format);
		QVERIFY(format->makeExporter(map_path, &map, nullptr)->doExport());

		auto run = [&](const QString& name, const QJsonObject& import_step) -> int {
			auto const out = dir.filePath(name + QStringLiteral(".foom"));
			auto const job = QJsonObject{ { QStringLiteral("steps"), QJsonArray{
			    QJsonObject{ { QStringLiteral("step"), QStringLiteral("open") }, { QStringLiteral("path"), map_path } },
			    import_step,
			    QJsonObject{ { QStringLiteral("step"), QStringLiteral("save-as") }, { QStringLiteral("path"), out } },
			} } };
			auto const job_path = dir.filePath(name + QStringLiteral(".json"));
			QFile file(job_path);
			if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
				return -1;
			file.write(QJsonDocument(job).toJson());
			file.close();

			QProcess process;
			auto env = QProcessEnvironment::systemEnvironment();
			env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
			process.setProcessEnvironment(env);
			process.start(executable, { QStringLiteral("--run"), job_path });
			if (!process.waitForFinished(120000) || process.exitCode() != 0)
			{
				qWarning("%s", process.readAllStandardError().constData());
				return -1;
			}
			Map result;
			if (!result.loadFrom(out))
				return -1;
			return result.getNumObjects();
		};

		QCOMPARE(run(QStringLiteral("layer"), QJsonObject{
		    { QStringLiteral("step"), QStringLiteral("import") },
		    { QStringLiteral("path"), gpkg() },
		    { QStringLiteral("layer"), QJsonArray{ QStringLiteral("buildings") } },
		}), 2);
		QCOMPARE(run(QStringLiteral("clip"), QJsonObject{
		    { QStringLiteral("step"), QStringLiteral("import") },
		    { QStringLiteral("path"), gpkg() },
		    { QStringLiteral("clip"), QJsonArray{ 500000, 4999990, 500100, 5000100 } },
		}), 3);
	}

	// the design notes, "Choosing the table from the dataset"

	/// Accept (1) and (2)
	void recogniseTest()
	{
		auto const osm = QDir(QString::fromUtf8(MAPPER_TEST_SOURCE_DIR)).absoluteFilePath(QStringLiteral("data/osm/new-map.osm"));
		QVERIFY(QFileInfo::exists(osm));
		auto const plain = geoJson(QStringLiteral("plain"), QStringLiteral("roads"), "{\"kind\": \"track\"}");

		QCOMPARE(recogniseGeodataDataset({ osm }), QStringLiteral("OSM"));
		QCOMPARE(recogniseGeodataDataset({ osm, osm }), QStringLiteral("OSM"));
		QCOMPARE(geodataDatasetTitle(QStringLiteral("OSM")), QStringLiteral("OpenStreetMap"));
		// The National Map of the USGS: every layer of its hydrography, transportation, structures and contours.
		auto const flowline = geoJson(QStringLiteral("tnm_flowline"), QStringLiteral("NHDFlowline"), "{\"FType\": 460, \"FCode\": 46006}");
		auto const roads = geoJson(QStringLiteral("tnm_roads"), QStringLiteral("Trans_RoadSegment"), "{\"TNMFRC\": 4}");
		auto const trails = geoJson(QStringLiteral("tnm_trails"), QStringLiteral("Trans_TrailSegment"), "{\"trailtype\": \"Terra Trail\"}");
		auto const rail = geoJson(QStringLiteral("tnm_rail"), QStringLiteral("Trans_RailFeature"), "{\"fcode\": 20200}");
		auto const contours = geoJson(QStringLiteral("tnm_contours"), QStringLiteral("Elev_Contour"), "{\"FCode\": 10101, \"ContourElevation\": 480.0}");
		auto const structures = geoJson(QStringLiteral("tnm_structures"), QStringLiteral("Struct_Point"), "{\"FTYPE\": 730, \"FCODE\": 73002}");
		for (auto const& file : { flowline, roads, trails, rail, contours, structures })
			QCOMPARE(recogniseGeodataDataset({ file }), QStringLiteral("TNM"));
		QCOMPARE(recogniseGeodataDataset({ flowline, roads, trails }), QStringLiteral("TNM"));
		QCOMPARE(recogniseGeodataDataset({ flowline, osm }), QString());
		// A number named fcode alone, in a layer of another name, is nobody's, and so is a road class which is no number.
		QCOMPARE(recogniseGeodataDataset({ geoJson(QStringLiteral("not_tnm"), QStringLiteral("parcels"), "{\"fcode\": 20200}") }), QString());
		QCOMPARE(recogniseGeodataDataset({ geoJson(QStringLiteral("tnm_text"), QStringLiteral("Trans_RoadSegment"), "{\"TNMFRC\": \"four\"}") }), QString());
		QCOMPARE(geodataDatasetTitle(QStringLiteral("TNM")), QStringLiteral("USGS The National Map"));

		// None
		QCOMPARE(recogniseGeodataDataset({ gpkg() }), QString());
		QCOMPARE(recogniseGeodataDataset({ plain }), QString());
		QCOMPARE(recogniseGeodataDataset({ osm, gpkg() }), QString());
		QCOMPARE(recogniseGeodataDataset({ osm, plain }), QString());
		QCOMPARE(recogniseGeodataDataset({ dir.filePath(QStringLiteral("missing.gpkg")) }), QString());
		QCOMPARE(recogniseGeodataDataset({}), QString());
	}

	/// Accept (3)
	void chooseRulesTest()
	{
		addSourceDataPath();
		auto const osm = QDir(QString::fromUtf8(MAPPER_TEST_SOURCE_DIR)).absoluteFilePath(QStringLiteral("data/osm/new-map.osm"));
		auto const roads = geoJson(QStringLiteral("tnm_roads"), QStringLiteral("Trans_RoadSegment"), "{\"TNMFRC\": 4}");

		Map map;
		map.setSymbolSetId(QStringLiteral("ISOM 2017-2"));
		auto choice = chooseImportRules({ osm }, map);
		QCOMPARE(choice.dataset, QStringLiteral("OSM"));
		QVERIFY2(choice.crt_file.endsWith(QLatin1String("/symbol sets/OSM-ISOM 2017-2.crt")), qPrintable(choice.crt_file));
		QVERIFY(QFileInfo(choice.crt_file).isAbsolute());
		QVERIFY(QFileInfo::exists(choice.crt_file));
		QCOMPARE(choice.layer_tag, GeodataImportOptions::NoLayerTag);

		// The tables of The National Map tell its layers apart by their names.
		choice = chooseImportRules({ roads }, map);
		QCOMPARE(choice.dataset, QStringLiteral("TNM"));
		QVERIFY2(choice.crt_file.endsWith(QLatin1String("/symbol sets/TNM-ISOM 2017-2.crt")), qPrintable(choice.crt_file));
		QVERIFY(QFileInfo::exists(choice.crt_file));
		QCOMPARE(choice.layer_tag, GeodataImportOptions::LayerNameTag);

		map.setSymbolSetId(QStringLiteral("ISSprOM 2019"));
		choice = chooseImportRules({ osm }, map);
		QVERIFY(choice.crt_file.endsWith(QLatin1String("/symbol sets/OSM-ISSprOM 2019.crt")));
		QVERIFY(QFileInfo::exists(choice.crt_file));
		choice = chooseImportRules({ roads }, map);
		QVERIFY(choice.crt_file.endsWith(QLatin1String("/symbol sets/TNM-ISSprOM 2019.crt")));
		QVERIFY(QFileInfo::exists(choice.crt_file));

		// No table, the dataset still named
		map.setSymbolSetId(QStringLiteral("ISSkiOM 2019"));
		choice = chooseImportRules({ roads }, map);
		QCOMPARE(choice.dataset, QStringLiteral("TNM"));
		QVERIFY(choice.crt_file.isEmpty());
		map.setSymbolSetId(QString());
		choice = chooseImportRules({ osm }, map);
		QCOMPARE(choice.dataset, QStringLiteral("OSM"));
		QVERIFY(choice.crt_file.isEmpty());

		// Nothing recognised
		map.setSymbolSetId(QStringLiteral("ISOM 2017-2"));
		choice = chooseImportRules({ gpkg() }, map);
		QVERIFY(choice.dataset.isEmpty());
		QVERIFY(choice.crt_file.isEmpty());
	}

	/// Accept (4)
	void dialogChoiceTest()
	{
		addSourceDataPath();
		QCoreApplication::setOrganizationName(QStringLiteral("OpenOrienteering.org"));
		QCoreApplication::setApplicationName(QStringLiteral("GeodataImportTest"));
		QSettings settings;
		settings.remove(QStringLiteral("GeodataImport"));
		settings.setValue(QStringLiteral("GeodataImport/symbols"), QStringLiteral("crt"));
		settings.setValue(QStringLiteral("GeodataImport/crt_file"), dir.filePath(QStringLiteral("remembered.crt")));
		settings.setValue(QStringLiteral("GeodataImport/layer_tag"), QStringLiteral("none"));

		Map map;
		setupMap(map);
		map.setSymbolSetId(QStringLiteral("ISOM 2017-2"));
		QRectF const view(-10.0, -10.0, 20.0, 20.0);
		auto const roads = geoJson(QStringLiteral("tnm_roads"), QStringLiteral("Trans_RoadSegment"), "{\"TNMFRC\": 4}");
		{
			GeodataImportDialog dialog({ roads }, map, view);
			auto const options = dialog.options();
			QCOMPARE(options.crt_file, chooseImportRules({ roads }, map).crt_file);
			QVERIFY(options.crt_file.endsWith(QLatin1String("TNM-ISOM 2017-2.crt")));
			QCOMPARE(options.layer_tag, GeodataImportOptions::LayerNameTag);
			auto* label = child<QLabel>(dialog, "rule_choice_label");
			QVERIFY(!label->isHidden());
			QVERIFY2(label->text().contains(QLatin1String("USGS The National Map")), qPrintable(label->text()));

			// Editing the field removes the line
			child<QLineEdit>(dialog, "crt_edit")->setText(dir.filePath(QStringLiteral("other.crt")));
			QVERIFY(label->isHidden());
		}
		{
			GeodataImportDialog dialog({ gpkg() }, map, view);
			auto const options = dialog.options();
			QCOMPARE(options.crt_file, dir.filePath(QStringLiteral("remembered.crt")));
			QCOMPARE(options.layer_tag, GeodataImportOptions::NoLayerTag);
			QVERIFY(child<QLabel>(dialog, "rule_choice_label")->isHidden());
		}
		// An OpenStreetMap file is read as detected whatever coordinate choice was remembered, and its
		// layers, whose numbers of features GDAL does not count, are listed without a placeholder.
		settings.setValue(QStringLiteral("GeodataImport/crs_mode"), QStringLiteral("unreferenced"));
		{
			GeodataImportDialog remembered({ gpkg() }, map, view);
			QCOMPARE(remembered.options().crs_mode, GeodataImportOptions::CrsUnreferenced);
			auto const osm = QDir(QString::fromUtf8(MAPPER_TEST_SOURCE_DIR)).absoluteFilePath(QStringLiteral("data/osm/new-map.osm"));
			GeodataImportDialog dialog({ osm }, map, view);
			QCOMPARE(dialog.options().crs_mode, GeodataImportOptions::CrsDetected);
			QVERIFY(dialog.options().crt_file.endsWith(QLatin1String("OSM-ISOM 2017-2.crt")));
			QVERIFY2(child<QLabel>(dialog, "rule_choice_label")->text().contains(QLatin1String("OpenStreetMap")), qPrintable(child<QLabel>(dialog, "rule_choice_label")->text()));
			auto* list = dialog.findChild<QListWidget*>();
			QVERIFY(list && list->count() > 0);
			for (int i = 0; i < list->count(); ++i)
				QVERIFY2(!list->item(i)->text().contains(QLatin1Char('%')), qPrintable(list->item(i)->text()));
		}
		settings.remove(QStringLiteral("GeodataImport"));
	}

	/// Accept (5)
	void runnerChoiceTest()
	{
		auto const executable = QString::fromUtf8(FOOM_CLI_EXECUTABLE);
		QVERIFY2(QFileInfo::exists(executable), qPrintable(executable));

		// foom-cli finds the tables in data:/symbol sets, beside itself in a build tree;
		// on macOS the data is in the folder Resources beside the program's folder,
		// as in an application bundle.
		auto const table = QStringLiteral("TNM-ISOM 2017-2.crt");
#ifdef Q_OS_MACOS
		QDir const cli_dir = QFileInfo(executable).dir().absoluteFilePath(QStringLiteral("../Resources"));
#else
		QDir const cli_dir = QFileInfo(executable).dir();
#endif
		auto const installed = cli_dir.filePath(QStringLiteral("symbol sets/") + table);
		auto const copied = !QFileInfo::exists(installed);
		if (copied)
		{
			QVERIFY(cli_dir.mkpath(QStringLiteral("symbol sets")));
			QVERIFY(QFile::copy(QDir(QString::fromUtf8(MAPPER_TEST_SOURCE_DIR)).absoluteFilePath(QStringLiteral("../symbol sets/") + table), installed));
		}
		struct Cleanup
		{
			bool copied;
			QString path;
			~Cleanup() { if (copied) QFile::remove(path); }
		} const cleanup { copied, installed };

		// The road layer of The National Map with two of its road classes.
		auto const data = dir.filePath(QStringLiteral("tnm.gpkg"));
		{
			auto* driver = GDALGetDriverByName("GPKG");
			QVERIFY(driver);
			auto* dataset = GDALCreate(driver, data.toUtf8().constData(), 0, 0, 0, GDT_Unknown, nullptr);
			QVERIFY(dataset);
			auto* srs = OSRNewSpatialReference(nullptr);
			QCOMPARE(OSRImportFromEPSG(srs, 32613), OGRERR_NONE);
			auto* layer = GDALDatasetCreateLayer(dataset, "Trans_RoadSegment", srs, wkbLineString, nullptr);
			QVERIFY(layer);
			auto* field = OGR_Fld_Create("TNMFRC", OFTInteger);
			OGR_L_CreateField(layer, field, TRUE);
			OGR_Fld_Destroy(field);
			addFeature(layer, wkbLineString, { { 500000, 5000000 }, { 500050, 5000000 } }, { { "TNMFRC", "1" } });  // controlled-access highway
			addFeature(layer, wkbLineString, { { 500000, 5000020 }, { 500050, 5000020 } }, { { "TNMFRC", "6" } });  // 4WD
			OSRDestroySpatialReference(srs);
			GDALClose(dataset);
		}

		Map map;
		QVERIFY(map.loadFrom(QDir(QString::fromUtf8(MAPPER_TEST_SOURCE_DIR)).absoluteFilePath(QStringLiteral("../symbol sets/10000/ISOM 2017-2_10000.omap"))));
		QCOMPARE(map.symbolSetId(), QStringLiteral("ISOM 2017-2"));
		Georeferencing georef;
		georef.setScaleDenominator(10000);
		georef.setProjectedCRS(QStringLiteral("UTM 13"), QStringLiteral("+proj=utm +zone=13 +datum=WGS84"));
		georef.setProjectedRefPoint(QPointF(ref_e, ref_n), false, false);
		map.setGeoreferencing(georef);
		auto const map_path = dir.filePath(QStringLiteral("isom.omap"));
		QVERIFY(FileFormats.findFormat("XML")->makeExporter(map_path, &map, nullptr)->doExport());

		auto run = [&](const QString& name, QJsonObject import_step, QStringList& symbols, QJsonObject& details) -> bool {
			import_step.insert(QStringLiteral("step"), QStringLiteral("import"));
			import_step.insert(QStringLiteral("path"), data);
			auto const out = dir.filePath(name + QStringLiteral(".foom"));
			auto const job = QJsonObject{ { QStringLiteral("steps"), QJsonArray{
			    QJsonObject{ { QStringLiteral("step"), QStringLiteral("open") }, { QStringLiteral("path"), map_path } },
			    import_step,
			    QJsonObject{ { QStringLiteral("step"), QStringLiteral("save-as") }, { QStringLiteral("path"), out } },
			} } };
			auto const job_path = dir.filePath(name + QStringLiteral(".json"));
			QFile file(job_path);
			if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
				return false;
			file.write(QJsonDocument(job).toJson());
			file.close();

			QProcess process;
			auto env = QProcessEnvironment::systemEnvironment();
			env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
			process.setProcessEnvironment(env);
			process.start(executable, { QStringLiteral("--run"), job_path });
			if (!process.waitForFinished(120000) || process.exitCode() != 0)
			{
				qWarning("%s", process.readAllStandardError().constData());
				return false;
			}
			for (auto const& line : process.readAllStandardOutput().split('\n'))
			{
				auto const object = QJsonDocument::fromJson(line).object();
				if (object.value(QStringLiteral("step")).toString() == QLatin1String("import"))
					details = object;
			}
			Map result;
			if (!result.loadFrom(out))
				return false;
			result.applyOnAllObjects([&](const Object* object) {
				symbols.push_back(object->getSymbol()->getNumberAsString());
			});
			// The symbol set file has objects of its own.
			Map before;
			if (!before.loadFrom(map_path))
				return false;
			before.applyOnAllObjects([&](const Object* object) {
				symbols.removeOne(object->getSymbol()->getNumberAsString());
			});
			symbols.sort();
			return true;
		};

		QStringList symbols;
		QJsonObject details;
		QVERIFY(run(QStringLiteral("chosen"), {}, symbols, details));
		QCOMPARE(symbols, (QStringList{ QStringLiteral("502"), QStringLiteral("504") }));
		QCOMPARE(details.value(QStringLiteral("dataset")).toString(), QStringLiteral("TNM"));
		QVERIFY2(details.value(QStringLiteral("crt")).toString().endsWith(table), QJsonDocument(details).toJson().constData());

		symbols.clear();
		details = {};
		QVERIFY(run(QStringLiteral("none"), { { QStringLiteral("crt"), false } }, symbols, details));
		// The default symbols may share numbers with the symbol set's objects; the step reports the count.
		// (OOM's plain import, taken here, adds one object for the two lines; that is not this test's matter.)
		QVERIFY2(details.value(QStringLiteral("objects")).toInt() > 0, QJsonDocument(details).toJson().constData());
		QVERIFY2(!symbols.contains(QStringLiteral("502")) && !symbols.contains(QStringLiteral("504")), qPrintable(symbols.join(QLatin1Char(' '))));
		QVERIFY(!details.contains(QStringLiteral("dataset")));
	}

private:
	/// A GeoJSON file of one point feature in a layer of the given name.
	QString geoJson(const QString& file, const QString& layer, const char* properties)
	{
		auto const path = dir.filePath(file + QStringLiteral(".geojson"));
		QFile out(path);
		if (out.open(QIODevice::WriteOnly | QIODevice::Truncate))
		{
			out.write(QByteArray("{\"type\": \"FeatureCollection\", \"name\": \"") + layer.toUtf8()
			          + "\", \"features\": [{\"type\": \"Feature\", \"properties\": " + properties
			          + ", \"geometry\": {\"type\": \"Point\", \"coordinates\": [1.0, 2.0]}}]}");
		}
		return path;
	}

	/// The repository as a data search path, for the shipped tables.
	void addSourceDataPath()
	{
		auto const source = QDir(QString::fromUtf8(MAPPER_TEST_SOURCE_DIR)).absoluteFilePath(QStringLiteral(".."));
		if (!QDir::searchPaths(QStringLiteral("data")).contains(source))
			QDir::addSearchPath(QStringLiteral("data"), source);
	}

	QString gpkg() const { return dir.filePath(QStringLiteral("data.gpkg")); }
	QString plainShp() const { return dir.filePath(QStringLiteral("plain.shp")); }
	QString smallShp() const { return dir.filePath(QStringLiteral("small.shp")); }
	QString dxf() const { return dir.filePath(QStringLiteral("blocks.dxf")); }

	void writeGeoPackage()
	{
		auto* driver = GDALGetDriverByName("GPKG");
		QVERIFY(driver);
		auto* dataset = GDALCreate(driver, gpkg().toUtf8().constData(), 0, 0, 0, GDT_Unknown, nullptr);
		QVERIFY(dataset);
		auto* srs = OSRNewSpatialReference(nullptr);
		QCOMPARE(OSRImportFromEPSG(srs, 32613), OGRERR_NONE);

		auto* roads = GDALDatasetCreateLayer(dataset, "roads", srs, wkbLineString, nullptr);
		QVERIFY(roads);
		addStringField(roads, "kind");
		addStringField(roads, "name");
		addFeature(roads, wkbLineString, { { 499900, 5000000 }, { 500100, 5000000 } }, { { "kind", "track" }, { "name", "A" } });
		addFeature(roads, wkbLineString, { { 500020, 5000020 }, { 500080, 5000020 } }, { { "kind", "path" }, { "name", "B" } });
		addFeature(roads, wkbLineString, roadC(), { { "kind", "track" }, { "name", "C" } });

		auto* buildings = GDALDatasetCreateLayer(dataset, "buildings", srs, wkbPolygon, nullptr);
		QVERIFY(buildings);
		addFeature(buildings, wkbPolygon, { { 500030, 5000030 }, { 500050, 5000030 }, { 500050, 5000050 }, { 500030, 5000050 } });
		addFeature(buildings, wkbPolygon, { { 499500, 5000500 }, { 499520, 5000500 }, { 499520, 5000520 }, { 499500, 5000520 } });

		OSRDestroySpatialReference(srs);
		GDALClose(dataset);
	}

	void writeShapefile(const QString& path, const std::vector<Points>& lines)
	{
		auto* driver = GDALGetDriverByName("ESRI Shapefile");
		QVERIFY(driver);
		auto* dataset = GDALCreate(driver, path.toUtf8().constData(), 0, 0, 0, GDT_Unknown, nullptr);
		QVERIFY(dataset);
		auto* layer = GDALDatasetCreateLayer(dataset, QFileInfo(path).baseName().toUtf8().constData(), nullptr, wkbLineString, nullptr);
		QVERIFY(layer);
		for (auto const& line : lines)
			addFeature(layer, wkbLineString, line);
		GDALClose(dataset);
		QVERIFY(!QFileInfo::exists(QFileInfo(path).path() + QLatin1Char('/') + QFileInfo(path).baseName() + QStringLiteral(".prj")));
	}

	void writeDxf()
	{
		auto* driver = GDALGetDriverByName("DXF");
		QVERIFY(driver);
		auto* dataset = GDALCreate(driver, dxf().toUtf8().constData(), 0, 0, 0, GDT_Unknown, nullptr);
		QVERIFY(dataset);
		auto* blocks = GDALDatasetCreateLayer(dataset, "blocks", nullptr, wkbUnknown, nullptr);
		QVERIFY(blocks);
		// The block's name: "Block" when GDAL reads it, "BlockName" in older writers.
		addFeature(blocks, wkbLineString, { { -1, 0 }, { 1, 0 } }, { { "Block", "TREE" }, { "BlockName", "TREE" } });
		auto* entities = GDALDatasetCreateLayer(dataset, "entities", nullptr, wkbUnknown, nullptr);
		QVERIFY(entities);
		for (auto x : { 10.0, 20.0, 30.0 })
			addFeature(entities, wkbPoint, { { x, 10 } }, { { "BlockName", "TREE" } });
		GDALClose(dataset);
	}

	QTemporaryDir dir;
};


/*
 * We don't need a real GUI window.
 */
namespace  {
	auto Q_DECL_UNUSED qpa_selected = qputenv("QT_QPA_PLATFORM", "offscreen");  // clazy:exclude=non-pod-global-static
}


QTEST_MAIN(GeodataImportTest)
#include "geodata_import_t.moc"  // IWYU pragma: keep
