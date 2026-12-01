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
#include <memory>
#include <vector>

#include <QtGlobal>
#include <QtTest>
#include <QBuffer>
#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QImage>
#include <QIODevice>
#include <QLatin1String>
#include <QObject>
#include <QPainter>
#include <QRectF>
#include <QString>
#include <QStringList>

#include "global.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/map_coord.h"
#include "core/map_part.h"
#include "core/map_printer.h"
#include "core/objects/object.h"
#include "core/objects/text_object.h"
#include "core/renderables/renderable.h"
#include "core/symbols/path_text_layout.h"
#include "core/symbols/point_symbol.h"
#include "core/symbols/symbol.h"
#include "core/symbols/text_symbol.h"
#include "fileformats/file_format.h"
#include "fileformats/file_format_registry.h"
#include "fileformats/file_import_export.h"
#include "fileformats/ocd_file_format.h"
#include "fileformats/xml_file_format.h"

using namespace OpenOrienteering;


/**
 * Tests the text symbol properties which symbols of OCD files need.
 *
 * See the design notes, "Text symbol properties".
 */
class TextSymbolTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase();
	void wordSpacingTest();
	void defaultTabsTest();
	void spaceRunsTest();
	void fontWeightTest();
	void indentTest();
	void justifyTest();
	void boxFramingTest();
	void frameSymbolTest();
	void xmlRoundTripTest();
	void ocdRoundTripTest();

private:
	static MapColor* addColor(Map& map, const QString& name, const MapColorCmyk& cmyk);
	static TextSymbol* makeSymbol(Map& map, const MapColor* color);
	static TextObject* makeBoxText(Map& map, const TextSymbol* symbol, const QString& text, double width, TextObject::HorizontalAlignment h_align);
	static QImage render(Map& map, double width_mm, double height_mm);
	static QRgb pixelAt(const QImage& image, double x_mm, double y_mm);
	static bool noPropertyWarning(const std::vector<QString>& warnings);

	static constexpr double tolerance = 0.01;  // mm, coordinate resolution
};


void TextSymbolTest::initTestCase()
{
	// Qt's main function of a test sets AA_Use96Dpi when the application's font is
	// made already. With it, a font has no character spacing at all where the
	// screen has 72 dpi (macOS, Qt 5.15): Qt scales the spacing by the font's
	// resolution over the application's, in whole numbers. The program does not
	// set the attribute.
	QCoreApplication::setAttribute(Qt::AA_Use96Dpi, false);
	doStaticInitializations();
}

MapColor* TextSymbolTest::addColor(Map& map, const QString& name, const MapColorCmyk& cmyk)
{
	auto* color = new MapColor(name, map.getNumColors());
	color->setCmyk(cmyk);
	map.addColor(color, map.getNumColors());
	return color;
}

TextSymbol* TextSymbolTest::makeSymbol(Map& map, const MapColor* color)
{
	auto* symbol = new TextSymbol();
	symbol->setColor(color);
	symbol->setFontFamily(QStringLiteral("Arial"));
	symbol->setFontSize(qRound(12.0 / 72.0 * 25.4 * 1000.0));  // 12 pt in 1/1000 mm
	symbol->setNumberComponent(0, 701 + map.getNumSymbols());  // OCD needs a non-zero number
	map.addSymbol(symbol, map.getNumSymbols());
	return symbol;
}

TextObject* TextSymbolTest::makeBoxText(Map& map, const TextSymbol* symbol, const QString& text, double width, TextObject::HorizontalAlignment h_align)
{
	auto* object = new TextObject(symbol);
	object->setText(text);
	object->setBox(MapCoord(20.0, 20.0).nativeX(), MapCoord(20.0, 20.0).nativeY(), width, 40.0);
	object->setHorizontalAlignment(h_align);
	object->setVerticalAlignment(TextObject::AlignTop);
	map.addObject(object);
	return object;
}

QImage TextSymbolTest::render(Map& map, double width_mm, double height_mm)
{
	MapPrinter printer(map, nullptr);
	printer.setTarget(MapPrinter::imageTarget());
	printer.setResolution(300);
	printer.setPrintArea(QRectF(0.0, 0.0, width_mm, height_mm));
	auto const pixel_per_mm = 300 / 25.4;
	QImage image(qRound(width_mm * pixel_per_mm), qRound(height_mm * pixel_per_mm), QImage::Format_ARGB32_Premultiplied);
	image.fill(QColor(Qt::white));
	{
		QPainter painter(&image);
		printer.drawPage(&painter, printer.getPrintArea(), &image, RenderConfig::NoOptions);
	}
	return image;
}

QRgb TextSymbolTest::pixelAt(const QImage& image, double x_mm, double y_mm)
{
	auto const pixel_per_mm = 300 / 25.4;
	return image.pixel(qRound(x_mm * pixel_per_mm), qRound(y_mm * pixel_per_mm));
}

bool TextSymbolTest::noPropertyWarning(const std::vector<QString>& warnings)
{
	static char const* const phrases[] = { "weight", "Justified", "word spacing", "indents", "framing (mode", "point symbol" };
	auto ok = true;
	for (auto const& warning : warnings)
	{
		for (auto const* phrase : phrases)
		{
			if (warning.contains(QLatin1String(phrase)))
			{
				qWarning("property warning: %s", qPrintable(warning));
				ok = false;
			}
		}
	}
	return ok;
}


void TextSymbolTest::wordSpacingTest()
{
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* normal = makeSymbol(map, black);
	auto* wide = makeSymbol(map, black);
	QCOMPARE(normal->getWordSpacing(), 1.0);
	wide->setWordSpacing(2.0);

	auto const scaling = normal->calculateInternalScaling();
	auto const space = normal->getFontMetrics().horizontalAdvance(QStringLiteral(" ")) / scaling;
	QVERIFY(space > 0.5);

	auto width = [](const TextSymbol* symbol, const QString& text) {
		TextObject object(symbol);
		object.setText(text);
		object.setAnchorPosition(MapCoord(0.0, 0.0));
		object.prepareLineInfos();
		return object.getLineInfo(0)->width / symbol->calculateInternalScaling();
	};
	auto const a_b = QStringLiteral("a b");
	QVERIFY(std::abs(width(wide, a_b) - width(normal, a_b) - space) < tolerance);
	QVERIFY(std::abs(width(wide, QStringLiteral("ab")) - width(normal, QStringLiteral("ab"))) < tolerance);
}

void TextSymbolTest::defaultTabsTest()
{
	// the design notes: tabs
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* symbol = makeSymbol(map, black);
	QVERIFY(symbol->usesDefaultTabs());
	QVERIFY(symbol->getNextTab(0.0) > 0.0);
	auto* other = makeSymbol(map, black);
	other->setDefaultTabs(false);
	QVERIFY(!other->usesDefaultTabs());
	QCOMPARE(other->getNextTab(0.0), 0.0);
	QCOMPARE(other->getNextTab(123.0), 123.0);
	QVERIFY(!symbol->equals(other));
	// Tab stops of the symbol's own count as before.
	other->setCustomTabs({ 5000 });
	QVERIFY(other->getNextTab(0.0) > 0.0);
	other->setCustomTabs({});
	
	// A line which begins with a tab begins where a line without one begins.
	auto const left_of = [&map](TextSymbol* s, const QString& text) {
		auto* object = new TextObject(s);
		object->setText(text);
		object->setAnchorPosition(MapCoord(10.0, 10.0));
		object->setHorizontalAlignment(TextObject::AlignLeft);
		map.addObject(object);
		object->update();
		auto const left = object->getExtent().left();
		map.deleteObject(object);
		return left;
	};
	QVERIFY(std::abs(left_of(other, QStringLiteral("\tH")) - left_of(other, QStringLiteral("H"))) < 0.01);
	QVERIFY(left_of(symbol, QStringLiteral("\tH")) - left_of(symbol, QStringLiteral("H")) > 2.0);
	
	XMLFileFormat format;
	QBuffer buffer;
	QVERIFY(buffer.open(QIODevice::ReadWrite));
	auto exporter = format.makeExporter({}, &map, nullptr);
	exporter->setDevice(&buffer);
	QVERIFY(exporter->doExport());
	QCOMPARE(QString::fromUtf8(buffer.data()).count(QLatin1String("default_tabs=\"false\"")), 1);
	QVERIFY(buffer.seek(0));
	Map reloaded;
	auto importer = format.makeImporter({}, &reloaded, nullptr);
	importer->setDevice(&buffer);
	QVERIFY(importer->doImport());
	QVERIFY(reloaded.getSymbol(0)->asText()->usesDefaultTabs());
	QVERIFY(!reloaded.getSymbol(1)->asText()->usesDefaultTabs());
}

void TextSymbolTest::spaceRunsTest()
{
	// the design notes, "Runs of spaces"
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* plain = makeSymbol(map, black);
	auto* own = makeSymbol(map, black);
	auto* legacy = makeSymbol(map, black);
	QVERIFY(!own->hasLegacySpaceRuns());
	legacy->setLegacySpaceRuns(true);
	QVERIFY(legacy->hasLegacySpaceRuns());
	QVERIFY(!own->equals(legacy));

	auto const scaling = plain->calculateInternalScaling();
	auto const space = plain->getFontMetrics().horizontalAdvance(QStringLiteral(" ")) / scaling;
	QVERIFY(space > 0.5);

	auto const width = [scaling](const TextSymbol* symbol, const QString& text) {
		TextObject object(symbol);
		object.setText(text);
		object.setAnchorPosition(MapCoord(0.0, 0.0));
		object.prepareLineInfos();
		return object.getLineInfo(0)->width / scaling;
	};
	auto const one_space = QStringLiteral("n n");
	auto const three_spaces = QStringLiteral("n   n");

	struct Spacing
	{
		double character;  // as the symbol has it: after every character, of a space
		double word;       // as the symbol has it: the space itself, of a space
		double further;    // what a space after the first of a row adds in legacy mode, of a space
	};
	// The format has the character spacing between letters only, so its word
	// spacing is the sum of the two of the symbol, and that is the width of
	// every space of a row. In its terms the rows are 0 and 100 percent,
	// 30 and 100, 70 and 100, 30 and 130, 0 and 150, and 0 and 30.
	for (auto const& spacing : { Spacing{0.0, 1.0, 1.0}, Spacing{0.3, 0.7, 1.0}, Spacing{0.7, 0.3, 1.0}, Spacing{0.3, 1.0, 1.3}, Spacing{0.0, 1.5, 1.5}, Spacing{0.0, 0.3, 0.3} })
	{
		for (auto* symbol : { own, legacy })
		{
			symbol->setCharacterSpacing(spacing.character);
			symbol->setWordSpacing(spacing.word);
		}
		QByteArray const row = QByteArray::number(spacing.character) + ' ' + QByteArray::number(spacing.word);

		// A symbol of the program is set as before: the line is one part, as wide as the font has it.
		QVERIFY2(std::abs(width(own, three_spaces) - own->getFontMetrics().horizontalAdvance(three_spaces) / scaling) < 0.001, row);
		QVERIFY2(std::abs(legacy->legacySpaceRunAdvance() / scaling - spacing.further * space) < 0.001, row);

		// One space is the same in both.
		QVERIFY2(std::abs(width(legacy, one_space) - width(own, one_space)) < 0.001, row);
		// The one space between two words has that width too.
		QVERIFY2(std::abs(width(legacy, one_space) - width(legacy, QStringLiteral("nn")) - spacing.further * space) < 0.001, row);
		// Every further space of the row adds its share.
		QVERIFY2(std::abs(width(legacy, three_spaces) - width(legacy, one_space) - 2 * spacing.further * space) < 0.001, row);
		QVERIFY2(std::abs(width(legacy, QStringLiteral("n  n")) - width(legacy, one_space) - spacing.further * space) < 0.001, row);
		// Two rows in a line, and a row at the start of the line.
		QVERIFY2(std::abs(width(legacy, QStringLiteral("n  n   n")) - width(legacy, QStringLiteral("n n n")) - 3 * spacing.further * space) < 0.001, row);
		QVERIFY2(std::abs(width(legacy, QStringLiteral("   n")) - width(legacy, QStringLiteral(" n")) - 2 * spacing.further * space) < 0.001, row);
	}

	// From the right edge of the first letter, three spaces are 3.3 spaces wide
	// with 30 and 100 percent in the file, and 4.5 with 0 and 150. The font
	// alone, which gives the word spacing once to a row, makes them 3.9 and 3.5.
	auto const gap = [&width, space](TextSymbol* symbol, const QString& text) {
		return (width(symbol, text) - width(symbol, QStringLiteral("nn"))) / space + symbol->characterSpacingFactor();
	};
	legacy->setCharacterSpacing(0.3);
	legacy->setWordSpacing(0.7);
	own->setCharacterSpacing(0.3);
	own->setWordSpacing(0.7);
	QVERIFY2(std::abs(gap(legacy, three_spaces) - 3.3) < 0.001, QByteArray::number(gap(legacy, three_spaces)));
	QVERIFY2(std::abs(gap(legacy, one_space) - 1.3) < 0.001, QByteArray::number(gap(legacy, one_space)));
	QVERIFY2(std::abs(gap(own, three_spaces) - 3.9) < 0.001, QByteArray::number(gap(own, three_spaces)));
	legacy->setCharacterSpacing(0.0);
	legacy->setWordSpacing(1.5);
	own->setCharacterSpacing(0.0);
	own->setWordSpacing(1.5);
	QVERIFY2(std::abs(gap(legacy, three_spaces) - 4.5) < 0.001, QByteArray::number(gap(legacy, three_spaces)));
	QVERIFY2(std::abs(gap(own, three_spaces) - 3.5) < 0.001, QByteArray::number(gap(own, three_spaces)));

	// The cursor follows: before and after every space of the row.
	{
		auto const further = 1.5 * space * scaling;
		TextObject object(legacy);
		object.setText(three_spaces);
		object.setAnchorPosition(MapCoord(0.0, 0.0));
		object.prepareLineInfos();
		auto const* line = object.getLineInfo(0);
		auto const x0 = line->getX(0);
		auto const n = legacy->getFontMetrics().horizontalAdvance(QStringLiteral("n"));
		QVERIFY(std::abs(line->getX(1) - x0 - n) < 0.01);
		QVERIFY(std::abs(line->getX(2) - line->getX(1) - 1.5 * space * scaling) < 0.01);
		QVERIFY(std::abs(line->getX(3) - line->getX(2) - further) < 0.01);
		QVERIFY(std::abs(line->getX(4) - line->getX(3) - further) < 0.01);
		QVERIFY(std::abs(line->getX(5) - line->getX(4) - n) < 0.01);
		QVERIFY(std::abs(line->getX(5) - x0 - line->width) < 0.01);
		for (int index = 0; index <= 5; ++index)
			QCOMPARE(line->getIndex(line->getX(index) + 0.01), index);
	}

	// The letters are drawn where the layout has them.
	auto const right_of = [&map](TextSymbol* s, const QString& text) {
		auto* object = new TextObject(s);
		object->setText(text);
		object->setAnchorPosition(MapCoord(10.0, 10.0));
		object->setHorizontalAlignment(TextObject::AlignLeft);
		map.addObject(object);
		object->update();
		auto const right = object->getExtent().right();
		map.deleteObject(object);
		return right;
	};
	QVERIFY(std::abs(right_of(legacy, three_spaces) - right_of(legacy, one_space) - 3.0 * space) < 0.01);
	QVERIFY(std::abs(right_of(legacy, three_spaces) - right_of(own, three_spaces) - 1.0 * space) < 0.01);

	// Text with a tab: the part behind the tab is as wide as its rows of spaces make it.
	legacy->setCustomTabs({ 20000, 40000 });
	QVERIFY(std::abs(right_of(legacy, QStringLiteral("n\tn   n")) - right_of(legacy, QStringLiteral("n\tn n")) - 3.0 * space) < 0.01);
	legacy->setCustomTabs({});

	// Text on a path: the letters stand along the path as they stand in a line.
	{
		auto const caret = [&map](TextSymbol* s, const QString& text) {
			s->setFollowsPath(true);
			auto* object = new TextObject(s);
			object->setText(text);
			object->setAnchorPath({ MapCoord(10.0, 50.0), MapCoord(90.0, 50.0) });
			map.addObject(object);
			auto const offsets = s->layoutPathText(object).caret_offsets;
			map.deleteObject(object);
			s->setFollowsPath(false);
			return offsets;
		};
		auto const legacy_one = caret(legacy, one_space);
		auto const legacy_three = caret(legacy, three_spaces);
		auto const own_three = caret(own, three_spaces);
		QCOMPARE(int(legacy_three.size()), 6);
		QVERIFY(std::abs(legacy_three[2] - legacy_one[2]) < 0.001);
		QVERIFY(std::abs(legacy_three[3] - legacy_three[2] - 1.5 * space) < 0.001);
		QVERIFY(std::abs(legacy_three[4] - legacy_three[3] - 1.5 * space) < 0.001);
		QVERIFY(std::abs(legacy_three[5] - legacy_one[3] - 3.0 * space) < 0.001);
		QVERIFY(std::abs(legacy_three[5] - own_three[5] - 1.0 * space) < 0.001);
	}

	// In a box, a line is broken by the width which it has with its rows of spaces:
	// here the line is wider in legacy mode, and a box which holds the one does not hold the other.
	// (With the word spacing 1.5 the font sets five spaces 5.5 spaces wide, legacy mode 7.5.)
	{
		auto const text = QStringLiteral("nn     nn");
		auto const lines = [&map](TextSymbol* s, const QString& text, double box_width) {
			auto* object = makeBoxText(map, s, text, box_width, TextObject::AlignLeft);
			object->prepareLineInfos();
			auto const count = object->getNumLines();
			map.deleteObject(object);
			return count;
		};
		auto const legacy_width = width(legacy, text);
		auto const own_width = width(own, text);
		QVERIFY(legacy_width > own_width + space);
		QCOMPARE(lines(legacy, text, legacy_width + 0.5), 1);
		QCOMPARE(lines(own, text, own_width + 0.5), 1);
		QVERIFY(lines(legacy, text, own_width + 0.5) > 1);
		QCOMPARE(lines(own, text, legacy_width + 0.5), 1);
	}

	// The file keeps the mode for the one symbol which has it.
	XMLFileFormat format;
	QBuffer buffer;
	QVERIFY(buffer.open(QIODevice::ReadWrite));
	auto exporter = format.makeExporter({}, &map, nullptr);
	exporter->setDevice(&buffer);
	QVERIFY(exporter->doExport());
	QCOMPARE(QString::fromUtf8(buffer.data()).count(QLatin1String("space_runs=\"legacy\"")), 1);
	QVERIFY(buffer.seek(0));
	Map reloaded;
	auto importer = format.makeImporter({}, &reloaded, nullptr);
	importer->setDevice(&buffer);
	QVERIFY(importer->doImport());
	QVERIFY(!reloaded.getSymbol(0)->asText()->hasLegacySpaceRuns());
	QVERIFY(!reloaded.getSymbol(1)->asText()->hasLegacySpaceRuns());
	QVERIFY(reloaded.getSymbol(2)->asText()->hasLegacySpaceRuns());
	QVERIFY(reloaded.getSymbol(2)->equals(legacy));
}

void TextSymbolTest::fontWeightTest()
{
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* symbol = makeSymbol(map, black);
	QCOMPARE(symbol->getFontWeight(), 400);
	QVERIFY(!symbol->getQFont().bold());

	symbol->setFontWeight(700);
	QVERIFY(symbol->getQFont().bold());

	symbol->setFontWeight(300);
	QCOMPARE(symbol->getFontWeight(), 300);
	QVERIFY(symbol->getQFont().weight() < QFont::Normal);
	QVERIFY(!symbol->isBold());

	symbol->setFontWeight(0);
	symbol->setBold(true);
	QCOMPARE(symbol->getFontWeight(), 700);
	QVERIFY(symbol->getQFont().bold());
}

void TextSymbolTest::indentTest()
{
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* symbol = makeSymbol(map, black);
	symbol->setIndents(5000, 2000);
	auto const scaling = symbol->calculateInternalScaling();
	auto* object = makeBoxText(map, symbol, QStringLiteral("aaaa bbbb cccc dddd eeee ffff gggg\nhh"), 30.0, TextObject::AlignLeft);
	object->prepareLineInfos();
	QVERIFY(object->getNumLines() >= 3);
	auto const left_edge = -15.0;  // text coordinates in mm, box centred on the anchor
	auto start = [object, scaling, left_edge](int line) {
		return object->getLineInfo(line)->part_infos.front().part_x / scaling - left_edge;
	};
	QVERIFY2(std::abs(start(0) - 5.0) < tolerance, qPrintable(QString::number(start(0))));
	QVERIFY2(std::abs(start(1) - 2.0) < tolerance, qPrintable(QString::number(start(1))));
	auto const last = object->getNumLines() - 1;
	QCOMPARE(object->getLineInfo(last)->part_infos.front().part_text, QStringLiteral("hh"));
	QVERIFY2(std::abs(start(last) - 5.0) < tolerance, qPrintable(QString::number(start(last))));

	// Centred text ignores the indents.
	object->setHorizontalAlignment(TextObject::AlignHCenter);
	object->prepareLineInfos();
	auto const& centred = *object->getLineInfo(0);
	QVERIFY(std::abs(centred.line_x + centred.width / 2) < tolerance * scaling);
}

void TextSymbolTest::justifyTest()
{
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* symbol = makeSymbol(map, black);
	auto const scaling = symbol->calculateInternalScaling();
	auto* object = makeBoxText(map, symbol, QStringLiteral("aaaa bbbb cccc dddd eeee ffff gggg\nhh"), 30.0, TextObject::AlignJustify);
	object->prepareLineInfos();
	QVERIFY(object->getNumLines() >= 3);
	auto const left_edge = -15.0 * scaling;
	auto const right_edge = 15.0 * scaling;
	auto justified_lines = 0;
	for (int i = 0; i < object->getNumLines(); ++i)
	{
		auto const& line = *object->getLineInfo(i);
		QVERIFY(!line.part_infos.empty());
		QVERIFY(std::abs(line.part_infos.front().part_x - left_edge) < tolerance * scaling);
		if (line.paragraph_end)
			continue;
		++justified_lines;
		auto const words = object->getText().mid(line.start_index, line.end_index - line.start_index).split(QLatin1Char(' '));
		QCOMPARE(int(line.part_infos.size()), words.size());
		auto const& last = line.part_infos.back();
		QVERIFY2(std::abs(last.part_x + last.width - right_edge) < tolerance * scaling,
		         qPrintable(QString::number((last.part_x + last.width - right_edge) / scaling)));
		for (std::size_t j = 0; j < line.part_infos.size(); ++j)
			QCOMPARE(line.part_infos[j].part_text, words.at(int(j)));
	}
	QVERIFY(justified_lines >= 2);
	QVERIFY(object->getLineInfo(object->getNumLines() - 1)->paragraph_end);
}

void TextSymbolTest::boxFramingTest()
{
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* blue = addColor(map, QStringLiteral("Blue"), MapColorCmyk(1.0f, 1.0f, 0.0f, 0.0f));
	auto* symbol = makeSymbol(map, black);
	symbol->setFraming(true);
	symbol->setFramingColor(blue);
	symbol->setFramingMode(TextSymbol::BoxFraming);
	symbol->setFramingBox(2000, 1000, 1500, 500);
	auto* object = new TextObject(symbol);
	object->setText(QStringLiteral("Box"));
	object->setAnchorPosition(MapCoord(20.0, 20.0));
	object->setHorizontalAlignment(TextObject::AlignLeft);
	object->setVerticalAlignment(TextObject::AlignBaseline);
	map.addObject(object);
	auto const ascent = symbol->getFontMetrics().ascent() / symbol->calculateInternalScaling();
	QVERIFY(ascent > 2.0 && ascent < 4.0);

	auto const image = render(map, 60.0, 40.0);
	auto const blue_rgb = QRgb(*blue);
	QVERIFY(blue_rgb != qRgb(255, 255, 255));
	QCOMPARE(pixelAt(image, 19.0, 20.0 - ascent / 2), blue_rgb);
	QCOMPARE(pixelAt(image, 20.0 - 3.0, 20.0 - ascent / 2), qRgb(255, 255, 255));
	QCOMPARE(pixelAt(image, 20.0 + 1.0, 20.0 - ascent - 0.5), blue_rgb);
	QCOMPARE(pixelAt(image, 20.0 + 1.0, 20.0 - ascent - 2.0), qRgb(255, 255, 255));
}

void TextSymbolTest::frameSymbolTest()
{
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* red = addColor(map, QStringLiteral("Red"), MapColorCmyk(0.0f, 1.0f, 1.0f, 0.0f));
	auto* dot = new PointSymbol();
	dot->setInnerColor(red);
	dot->setInnerRadius(4000);
	dot->setNumberComponent(0, 101);
	map.addSymbol(dot, 0);
	auto* symbol = makeSymbol(map, black);
	symbol->setFrameSymbol(dot);
	QVERIFY(symbol->containsSymbol(dot));
	auto* object = new TextObject(symbol);
	object->setText(QStringLiteral("I"));
	object->setAnchorPosition(MapCoord(20.0, 20.0));
	object->setHorizontalAlignment(TextObject::AlignHCenter);
	object->setVerticalAlignment(TextObject::AlignVCenter);
	map.addObject(object);

	auto const image = render(map, 60.0, 40.0);
	auto const red_rgb = QRgb(*red);
	QCOMPARE(pixelAt(image, 22.5, 20.0), red_rgb);
	QCOMPARE(pixelAt(image, 25.0, 20.0), qRgb(255, 255, 255));

	map.deleteSymbol(map.findSymbolIndex(dot));
	QVERIFY(!symbol->getFrameSymbol());
	QVERIFY(!symbol->containsSymbol(dot));
}

void TextSymbolTest::xmlRoundTripTest()
{
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* dot = new PointSymbol();
	dot->setInnerColor(black);
	dot->setInnerRadius(1000);
	dot->setNumberComponent(0, 101);
	map.addSymbol(dot, 0);
	auto* symbol = makeSymbol(map, black);
	symbol->setFontWeight(300);
	symbol->setWordSpacing(1.5);
	symbol->setIndents(5000, 2000);
	symbol->setFraming(true);
	symbol->setFramingColor(black);
	symbol->setFramingMode(TextSymbol::BoxFraming);
	symbol->setFramingBox(2000, 1000, 1500, 500);
	symbol->setFrameSymbol(dot);
	makeBoxText(map, symbol, QStringLiteral("Justified text"), 30.0, TextObject::AlignJustify);

	QBuffer buffer;
	QVERIFY(buffer.open(QIODevice::ReadWrite));
	auto const* format = FileFormats.findFormat("XML");
	QVERIFY(format);
	auto exporter = format->makeExporter({}, &map, nullptr);
	exporter->setDevice(&buffer);
	QVERIFY(exporter->doExport());
	QVERIFY(buffer.seek(0));
	Map reloaded;
	auto importer = format->makeImporter({}, &reloaded, nullptr);
	importer->setDevice(&buffer);
	QVERIFY(importer->doImport());

	QCOMPARE(reloaded.getNumSymbols(), 2);
	auto const* loaded = reloaded.getSymbol(1)->asText();
	QVERIFY(loaded);
	QCOMPARE(loaded->getFontWeight(), 300);
	QCOMPARE(loaded->getWordSpacing(), 1.5);
	QCOMPARE(loaded->getIndentFirst(), 5000);
	QCOMPARE(loaded->getIndentOther(), 2000);
	QVERIFY(loaded->usesFraming());
	QCOMPARE(loaded->getFramingMode(), int(TextSymbol::BoxFraming));
	QCOMPARE(loaded->getFramingBoxLeft(), 2000);
	QCOMPARE(loaded->getFramingBoxRight(), 1000);
	QCOMPARE(loaded->getFramingBoxTop(), 1500);
	QCOMPARE(loaded->getFramingBoxBottom(), 500);
	QCOMPARE(loaded->getFrameSymbol(), reloaded.getSymbol(0));
	QVERIFY(loaded->equals(symbol));
	QCOMPARE(reloaded.getNumObjects(), 1);
	QCOMPARE(reloaded.getPart(0)->getObject(0)->asText()->getHorizontalAlignment(), TextObject::AlignJustify);

	// Without the properties the attributes are absent, as in upstream files.
	Map plain_map;
	auto* plain_black = addColor(plain_map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	makeSymbol(plain_map, plain_black);
	QBuffer plain_buffer;
	QVERIFY(plain_buffer.open(QIODevice::ReadWrite));
	auto plain_exporter = format->makeExporter({}, &plain_map, nullptr);
	plain_exporter->setDevice(&plain_buffer);
	QVERIFY(plain_exporter->doExport());
	auto const xml = QString::fromUtf8(plain_buffer.data());
	for (auto const* attribute : { "weight", "word_spacing", "indent_first", "indent_other", "box_left", "frame_symbol" })
		QVERIFY2(!xml.contains(QLatin1String(attribute)), attribute);
}

void TextSymbolTest::ocdRoundTripTest()
{
	Map map;
	auto* black = addColor(map, QStringLiteral("Black"), MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	auto* dot = new PointSymbol();
	dot->setInnerColor(black);
	dot->setInnerRadius(1000);
	dot->setNumberComponent(0, 101);
	map.addSymbol(dot, 0);
	auto* symbol = makeSymbol(map, black);
	symbol->setFontWeight(300);
	symbol->setWordSpacing(1.5);
	symbol->setIndents(5000, 2000);
	symbol->setFraming(true);
	symbol->setFramingColor(black);
	symbol->setFramingMode(TextSymbol::BoxFraming);
	symbol->setFramingBox(2000, 1000, 1500, 500);
	symbol->setFrameSymbol(dot);
	makeBoxText(map, symbol, QStringLiteral("Justified text"), 30.0, TextObject::AlignJustify);
	symbol->setCharacterSpacing(0.3);
	auto* top = new TextObject(symbol);
	top->setText(QStringLiteral("Top"));
	top->setAnchorPosition(MapCoord(10.0, 10.0));
	top->setHorizontalAlignment(TextObject::AlignLeft);
	top->setVerticalAlignment(TextObject::AlignTop);
	map.addObject(top);
	auto* middle = new TextObject(symbol);
	middle->setText(QStringLiteral("Middle"));
	middle->setAnchorPosition(MapCoord(10.0, 30.0));
	middle->setHorizontalAlignment(TextObject::AlignRight);
	middle->setVerticalAlignment(TextObject::AlignVCenter);
	map.addObject(middle);

	auto const* format = FileFormats.findFormat(OcdFileFormat::idForVersion(12));
	QVERIFY(format);
	QBuffer buffer;
	QVERIFY(buffer.open(QIODevice::ReadWrite));
	auto exporter = format->makeExporter({}, &map, nullptr);
	exporter->setDevice(&buffer);
	QVERIFY(exporter->doExport());
	for (auto const& warning : exporter->warnings())
		qInfo("export warning: %s", qPrintable(warning));
	QVERIFY(noPropertyWarning(exporter->warnings()));
	QVERIFY(buffer.seek(0));
	Map reloaded;
	auto importer = format->makeImporter({}, &reloaded, nullptr);
	importer->setDevice(&buffer);
	QVERIFY(importer->doImport());
	for (auto const& warning : importer->warnings())
		qInfo("import warning: %s", qPrintable(warning));
	QVERIFY(noPropertyWarning(importer->warnings()));

	const TextSymbol* loaded = nullptr;
	const PointSymbol* loaded_dot = nullptr;
	for (int i = 0; i < reloaded.getNumSymbols(); ++i)
	{
		auto const* s = reloaded.getSymbol(i);
		if (s->getType() == Symbol::Point)
			loaded_dot = s->asPoint();
		else if (s->getType() == Symbol::Text && s->getNumberComponent(0) == symbol->getNumberComponent(0) && s->getNumberComponent(1) <= 0)
			loaded = s->asText();
	}
	QVERIFY(loaded);
	QVERIFY(loaded_dot);
	QCOMPARE(loaded->getFontWeight(), 300);
	QVERIFY(std::abs(loaded->getWordSpacing() - 1.5) < 0.001);
	// The character spacing is written in percent of a space. The file has it between letters only and FOOM
	// after a space too, so the file's word spacing is the sum of the two: 30 and 180.
	QVERIFY(std::abs(loaded->characterSpacingFactor() - 0.3) < 0.001);
	QVERIFY(loaded->usesKerning());
	// A symbol read from an OCD file sets rows of spaces the legacy way.
	QVERIFY(!symbol->hasLegacySpaceRuns());
	QVERIFY(loaded->hasLegacySpaceRuns());
	{
		auto const& bytes = buffer.data();
		auto const u16 = [&bytes](int at) { return quint16(quint8(bytes[at])) | quint16(quint8(bytes[at + 1])) << 8; };
		auto const u32 = [&u16](int at) { return quint32(u16(at)) | quint32(u16(at + 2)) << 16; };
		auto found = 0;
		for (auto block = int(u32(8)); block != 0; block = int(u32(block)))
		{
			for (int k = 0; k < 256; ++k)
			{
				auto const pos = int(u32(block + 4 + 4 * k));
				if (pos == 0 || quint8(bytes[pos + 8]) != 4)
					continue;
				// behind the 796 bytes of the symbol's head and the 32 of the font's name: colour, size,
				// weight, italic, character set, character spacing, word spacing
				QCOMPARE(int(u16(pos + 836)), 30);
				QCOMPARE(int(u16(pos + 838)), 180);
				++found;
			}
		}
		QVERIFY(found >= 1);
	}
	QCOMPARE(loaded->getIndentFirst(), 5000);
	QCOMPARE(loaded->getIndentOther(), 2000);
	QVERIFY(loaded->usesFraming());
	QCOMPARE(loaded->getFramingMode(), int(TextSymbol::BoxFraming));
	QCOMPARE(loaded->getFramingBoxLeft(), 2000);
	QCOMPARE(loaded->getFramingBoxRight(), 1000);
	QCOMPARE(loaded->getFramingBoxTop(), 1500);
	QCOMPARE(loaded->getFramingBoxBottom(), 500);
	QCOMPARE(loaded->getFrameSymbol(), loaded_dot);

	QCOMPARE(reloaded.getNumObjects(), 3);
	auto found_justified = 0;
	auto found_top = 0;
	auto found_middle = 0;
	for (int i = 0; i < reloaded.getPart(0)->getNumObjects(); ++i)
	{
		auto const* object = reloaded.getPart(0)->getObject(i)->asText();
		QVERIFY(object);
		auto const* object_symbol = object->getSymbol()->asText();
		QCOMPARE(object_symbol->getFontWeight(), 300);
		if (object->getText() == QLatin1String("Justified text"))
		{
			QCOMPARE(object->getHorizontalAlignment(), TextObject::AlignJustify);
			++found_justified;
		}
		else if (object->getText() == QLatin1String("Top"))
		{
			QCOMPARE(object->getHorizontalAlignment(), TextObject::AlignLeft);
			QCOMPARE(object->getVerticalAlignment(), TextObject::AlignTop);
			++found_top;
		}
		else if (object->getText() == QLatin1String("Middle"))
		{
			QCOMPARE(object->getHorizontalAlignment(), TextObject::AlignRight);
			QCOMPARE(object->getVerticalAlignment(), TextObject::AlignVCenter);
			++found_middle;
		}
	}
	QCOMPARE(found_justified, 1);
	QCOMPARE(found_top, 1);
	QCOMPARE(found_middle, 1);
}


QTEST_MAIN(TextSymbolTest)
#include "text_symbol_t.moc"  // IWYU pragma: keep
