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

#include <memory>
#include <vector>

#include <QtGlobal>
#include <QtEndian>
#include <QtTest>
#include <QBuffer>
#include <QByteArray>
#include <QIODevice>
#include <QLatin1Char>
#include <QLatin1String>
#include <QObject>
#include <QString>
#include <QStringList>

#include "global.h"
#include "core/foreign_data.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/symbols/line_symbol.h"
#include "core/symbols/symbol.h"
#include "fileformats/file_format.h"
#include "fileformats/file_format_registry.h"
#include "fileformats/file_import_export.h"
#include "fileformats/ocd_file_format.h"
#include "fileformats/xml_file_format.h"

using namespace OpenOrienteering;


namespace {

MapColor* addColor(Map& map, const char* name, const MapColorCmyk& cmyk, int number = -1)
{
	auto* color = new MapColor(QString::fromLatin1(name), map.getNumColors());
	color->setCmyk(cmyk);
	color->setNumber(number);
	map.addColor(color, map.getNumColors());
	return color;
}

LineSymbol* addLine(Map& map, int number, const MapColor* color)
{
	auto* symbol = new LineSymbol();
	symbol->setNumberComponent(0, number);
	symbol->setColor(color);
	symbol->setLineWidth(0.14);
	map.addSymbol(symbol, map.getNumSymbols());
	return symbol;
}

QByteArray writeOcd(const Map& map)
{
	auto const* format = FileFormats.findFormat("OCD2018");
	QBuffer buffer;
	if (!format || !buffer.open(QIODevice::ReadWrite))
		return {};
	auto exporter = format->makeExporter({}, &map, nullptr);
	exporter->setDevice(&buffer);
	if (!exporter->doExport())
		return {};
	return buffer.data();
}

bool readOcd(const QByteArray& bytes, Map& map)
{
	auto const* format = FileFormats.findFormat("OCD2018");
	QBuffer buffer;
	buffer.setData(bytes);
	if (!format || !buffer.open(QIODevice::ReadOnly))
		return false;
	auto importer = format->makeImporter({}, &map, nullptr);
	importer->setDevice(&buffer);
	return importer->doImport();
}

/** The strings of the colours in the order of the file's index. */
QStringList colourStrings(const QByteArray& bytes)
{
	QStringList strings;
	auto const* d = reinterpret_cast<const uchar*>(bytes.constData());
	for (auto block = qFromLittleEndian<quint32>(d + 32); block; block = qFromLittleEndian<quint32>(d + block))
	{
		for (int i = 0; i < 256; ++i)
		{
			auto const entry = block + 4 + 16 * quint32(i);
			auto const pos = qFromLittleEndian<quint32>(d + entry);
			if (pos && qFromLittleEndian<qint32>(d + entry + 8) == 9)
				strings.push_back(QString::fromUtf8(bytes.constData() + pos));
		}
	}
	return strings;
}

/** The name of a colour's string with one of its fields: "Alder n54". */
QString nameAnd(const QString& string, char key)
{
	auto const fields = string.split(QLatin1Char('\t'));
	for (int i = 1; i < fields.size(); ++i)
	{
		if (fields[i].startsWith(QLatin1Char(key)))
			return fields.front() + QLatin1Char(' ') + fields[i];
	}
	return fields.front();
}

QStringList namesAnd(const QByteArray& bytes, char key)
{
	QStringList list;
	for (auto const& string : colourStrings(bytes))
		list.push_back(nameAnd(string, key));
	return list;
}

const MapColor* colorOf(const Map& map, int symbol_number)
{
	for (int i = 0; i < map.getNumSymbols(); ++i)
	{
		auto const* symbol = map.getSymbol(i);
		if (symbol->getNumberComponent(0) == symbol_number && symbol->getType() == Symbol::Line)
			return symbol->asLine()->getColor();
	}
	return nullptr;
}

}  // namespace


/**
 * @test The colour table which is written to OCD files, and the version of
 * an OCD file which "Save as" proposes.
 *
 * See the design notes, "The colour table written to OCD files".
 */
class OcdColourTableTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase()
	{
		doStaticInitializations();
	}

	/// A colour which came with a number is written with it.
	void numbersTest()
	{
		Map map;
		map.setScaleDenominator(10000);
		addLine(map, 101, addColor(map, "Alder", { 0.0f, 0.0f, 0.0f, 1.0f }, 1292));
		addLine(map, 102, addColor(map, "Birch", { 0.0f, 0.56f, 1.0f, 0.18f }, 54));
		addLine(map, 103, addColor(map, "Thorn", { 1.0f, 0.0f, 0.0f, 0.0f }));        // made here: no number
		addLine(map, 104, addColor(map, "Yard", { 0.0f, 0.27f, 0.79f, 0.0f }, 54));   // a number which is taken
		auto const bytes = writeOcd(map);
		QVERIFY(!bytes.isEmpty());
		// The colours without a number of their own get those behind the highest.
		QCOMPARE(namesAnd(bytes, 'n'), QStringList({ QStringLiteral("Alder n1292"), QStringLiteral("Birch n54"),
		                                             QStringLiteral("Thorn n1293"), QStringLiteral("Yard n1294") }));
		Map loaded;
		QVERIFY(readOcd(bytes, loaded));
		QCOMPARE(loaded.getNumColors(), 4);
		QCOMPARE(loaded.getColor(0)->getNumber(), 1292);
		QCOMPARE(loaded.getColor(1)->getNumber(), 54);
		QCOMPARE(loaded.getColor(2)->getNumber(), 1293);
		QCOMPARE(loaded.getColor(3)->getNumber(), 1294);
		// The symbols name their colours by these numbers.
		for (int i = 0; i < 4; ++i)
		{
			QVERIFY(colorOf(loaded, 101 + i));
			QCOMPARE(colorOf(loaded, 101 + i)->getName(), map.getColor(i)->getName());
		}
		// Written again, the same table.
		QCOMPARE(namesAnd(writeOcd(loaded), 'n'), namesAnd(bytes, 'n'));

		// A map none of whose colours has a number: counted from 0 in the order of the table.
		Map plain;
		plain.setScaleDenominator(10000);
		addLine(plain, 101, addColor(plain, "Alder", { 0.0f, 0.0f, 0.0f, 1.0f }));
		addLine(plain, 102, addColor(plain, "Birch", { 0.0f, 0.56f, 1.0f, 0.18f }));
		QCOMPARE(namesAnd(writeOcd(plain), 'n'), QStringList({ QStringLiteral("Alder n0"), QStringLiteral("Birch n1") }));
	}

	/// Whether a colour which is not made of spot colours overprints.
	void plainOverprintTest()
	{
		Map map;
		map.setScaleDenominator(10000);
		auto* alder = addColor(map, "Alder", { 0.0f, 0.0f, 0.0f, 1.0f });
		auto* birch = addColor(map, "Birch", { 0.0f, 0.56f, 1.0f, 0.18f });
		addLine(map, 101, alder);
		addLine(map, 102, birch);
		QVERIFY(!alder->getPlainOverprint());
		birch->setPlainOverprint(true);
		std::unique_ptr<MapColor> copy(birch->duplicate());
		QVERIFY(copy->getPlainOverprint());

		auto const bytes = writeOcd(map);
		QCOMPARE(namesAnd(bytes, 'o'), QStringList({ QStringLiteral("Alder o0"), QStringLiteral("Birch o1") }));
		Map loaded;
		QVERIFY(readOcd(bytes, loaded));
		QVERIFY(!loaded.getColor(0)->getPlainOverprint());
		QVERIFY(loaded.getColor(1)->getPlainOverprint());
		QCOMPARE(namesAnd(writeOcd(loaded), 'o'), namesAnd(bytes, 'o'));

		// The map file keeps it.
		XMLFileFormat format;
		QBuffer buffer;
		QVERIFY(buffer.open(QIODevice::ReadWrite));
		{
			auto exporter = format.makeExporter({}, &map, nullptr);
			exporter->setDevice(&buffer);
			QVERIFY(exporter->doExport());
		}
		QCOMPARE(buffer.data().count(" overprint=\"true\""), 1);
		QVERIFY(buffer.seek(0));
		Map reloaded;
		auto importer = format.makeImporter({}, &reloaded, nullptr);
		importer->setDevice(&buffer);
		QVERIFY(importer->doImport());
		QVERIFY(!reloaded.getColor(0)->getPlainOverprint());
		QVERIFY(reloaded.getColor(1)->getPlainOverprint());
	}

	/// The colour of all printing colours keeps its place in the table, its name and its number.
	void registrationTest()
	{
		auto const fill = [](Map& map) {
			map.setScaleDenominator(10000);
			addLine(map, 101, addColor(map, "Alder", { 0.0f, 0.0f, 0.0f, 1.0f }, 54));
			addLine(map, 102, addColor(map, "Birch", { 0.0f, 0.56f, 1.0f, 0.18f }, 55));
			addLine(map, 103, addColor(map, "Thorn", { 1.0f, 0.0f, 0.0f, 0.0f }, 9));
			for (auto const* name : { "Ink one", "Ink two" })
			{
				auto* spot = addColor(map, name, { 0.0f, 0.0f, 0.0f, 1.0f });
				spot->setSpotColorName(QString::fromLatin1(name));
			}
			addLine(map, 104, Map::getRegistrationColor());
		};
		auto const registration_string = [](int number, char overprint) -> QByteArray {
			return QByteArray("All printing colors\tn") + QByteArray::number(number)
			       + QByteArray("\tc100\tm100\ty100\tk100\to") + overprint
			       + QByteArray("\tt100\tsInk one\tp100\tsInk two\tp100") + '\0';
		};
		auto const keep = [&registration_string](Map& map, int number, quint32 place, char overprint = '0') {
			ForeignData foreign;
			foreign.format = QStringLiteral("OCD");
			foreign.version = 2018;
			ForeignString string;
			string.type = 9;
			string.object_index = place;
			string.data = registration_string(number, overprint);
			foreign.strings.push_back(string);
			map.setForeignData(std::move(foreign));
		};

		// As a file had it: behind two colours, with the number 1.
		Map map;
		fill(map);
		keep(map, 1, 2);
		auto const bytes = writeOcd(map);
		QVERIFY(!bytes.isEmpty());
		QCOMPARE(namesAnd(bytes, 'n'), QStringList({ QStringLiteral("Alder n54"), QStringLiteral("Birch n55"),
		                                             QStringLiteral("All printing colors n1"), QStringLiteral("Thorn n9") }));
		// It overprints as the file said, here not.
		QCOMPARE(namesAnd(bytes, 'o').value(2), QStringLiteral("All printing colors o0"));
		Map loaded;
		QVERIFY(readOcd(bytes, loaded));
		QVERIFY(colorOf(loaded, 104) == Map::getRegistrationColor());
		QCOMPARE(colorOf(loaded, 103)->getName(), QStringLiteral("Thorn"));
		QCOMPARE(colorOf(loaded, 103)->getNumber(), 9);
		// The reader keeps the string of that colour with its place among the colours.
		auto kept = 0;
		for (auto const& string : loaded.foreignData().strings)
		{
			if (string.type != 9)
				continue;
			++kept;
			QCOMPARE(string.object_index, quint32(2));
			QVERIFY2(string.data.startsWith("All printing colors\tn1\t"), string.data.constData());
		}
		QCOMPARE(kept, 1);
		QCOMPARE(namesAnd(writeOcd(loaded), 'n'), namesAnd(bytes, 'n'));
		QCOMPARE(namesAnd(writeOcd(loaded), 'o'), namesAnd(bytes, 'o'));

		// A file which had it overprinting.
		Map over;
		fill(over);
		keep(over, 1, 2, '1');
		QCOMPARE(namesAnd(writeOcd(over), 'o').value(2), QStringLiteral("All printing colors o1"));

		// A map which never was such a file: the colour stands first, with the lowest number which is free,
		// and overprints.
		Map fresh;
		fill(fresh);
		auto const fresh_bytes = writeOcd(fresh);
		auto const fresh_table = namesAnd(fresh_bytes, 'n');
		QCOMPARE(fresh_table.size(), 4);
		QVERIFY2(fresh_table[0].endsWith(QLatin1String(" n0")), qPrintable(fresh_table[0]));
		QVERIFY2(namesAnd(fresh_bytes, 'o').value(0).endsWith(QLatin1String(" o1")), qPrintable(namesAnd(fresh_bytes, 'o').value(0)));
		QCOMPARE(fresh_table.mid(1), QStringList({ QStringLiteral("Alder n54"), QStringLiteral("Birch n55"), QStringLiteral("Thorn n9") }));

		// A kept number which a colour of the map has: the lowest number which is free.
		// A kept place behind the last colour: behind the last colour.
		Map clash;
		fill(clash);
		keep(clash, 55, 40);
		QCOMPARE(namesAnd(writeOcd(clash), 'n'), QStringList({ QStringLiteral("Alder n54"), QStringLiteral("Birch n55"),
		                                                        QStringLiteral("Thorn n9"), QStringLiteral("All printing colors n0") }));
	}

	/// "Save as" proposes the version which the file of the map had.
	void saveAsFormat()
	{
		Map map;
		map.setScaleDenominator(10000);
		addLine(map, 101, addColor(map, "Alder", { 0.0f, 0.0f, 0.0f, 1.0f }));
		// A map which never was an OCD file has none.
		QVERIFY(!OcdFileFormat::saveAsFormatFor(&map));
		QVERIFY(!OcdFileFormat::saveAsFormatFor(nullptr));
		for (auto const* id : { "OCD2018", "OCD12", "OCD9" })
		{
			auto const* format = FileFormats.findFormat(id);
			QVERIFY2(format, id);
			QVERIFY2(format->supportsFileSaveAs(), id);
			QBuffer buffer;
			QVERIFY(buffer.open(QIODevice::ReadWrite));
			{
				auto exporter = format->makeExporter({}, &map, nullptr);
				exporter->setDevice(&buffer);
				QVERIFY2(exporter->doExport(), id);
			}
			// Read by the format which reads every version, as a file is opened.
			auto const* reader = FileFormats.findFormat("OCD");
			QVERIFY(reader);
			QVERIFY(!reader->supportsFileSaveAs());
			Map loaded;
			QBuffer written;
			written.setData(buffer.data());
			QVERIFY(written.open(QIODevice::ReadOnly));
			auto importer = reader->makeImporter({}, &loaded, nullptr);
			importer->setDevice(&written);
			QVERIFY2(importer->doImport(), id);
			QVERIFY2(OcdFileFormat::saveAsFormatFor(&loaded) == format, id);
		}
	}
};


QTEST_MAIN(OcdColourTableTest)
#include "ocd_colour_table_t.moc"  // IWYU pragma: keep
