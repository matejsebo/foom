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

#include <cstddef>
#include <vector>

#include <QtGlobal>
#include <QtEndian>
#include <QtTest>
#include <QBuffer>
#include <QByteArray>
#include <QHash>
#include <QIODevice>
#include <QLatin1String>
#include <QObject>
#include <QString>
#include <QStringList>

#include "global.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/symbol_tree.h"
#include "core/symbols/line_symbol.h"
#include "core/symbols/symbol.h"
#include "fileformats/file_format.h"
#include "fileformats/file_format_registry.h"
#include "fileformats/file_import_export.h"
#include "fileformats/ocd_symbol_tree.h"

using namespace OpenOrienteering;


/**
 * @test The symbol tree in OCD files.
 *
 * See the design notes, "The symbol tree and the base colours in OCD files".
 */
class OcdSymbolTreeTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase()
	{
		doStaticInitializations();
	}

	/// The string of one group.
	void groupString()
	{
		auto group = parseOcdSymbolGroup(QStringLiteral("Alder bank\tg17\te1\tf1\tl0\ti2"));
		QCOMPARE(group.name, QStringLiteral("Alder bank"));
		QCOMPARE(group.id, 17);
		QVERIFY(group.expanded);
		QVERIFY(group.first);
		QVERIFY(!group.last);
		QCOMPARE(group.depth, 2);
		QCOMPARE(formatOcdSymbolGroup(group), QStringLiteral("Alder bank\tg17\te1\tf1\tl0\ti2"));

		// The root, and a string of an older file which has no f.
		group = parseOcdSymbolGroup(QStringLiteral("All symbols\tg-1\te0\tf1\tl1\ti0"));
		QCOMPARE(group.id, -1);
		QCOMPARE(group.depth, 0);
		QVERIFY(group.first && group.last && !group.expanded);
		group = parseOcdSymbolGroup(QStringLiteral("Thorn\tg4\te0\tl0\ti1"));
		QCOMPARE(group.name, QStringLiteral("Thorn"));
		QCOMPARE(group.id, 4);
		QVERIFY(!group.first);
		QCOMPARE(group.depth, 1);
		// What is no number is left out.
		group = parseOcdSymbolGroup(QStringLiteral("Yard\tgx\ti\t\tq7"));
		QCOMPARE(group.name, QStringLiteral("Yard"));
		QCOMPARE(group.id, 0);
		QCOMPARE(group.depth, 1);
	}

	/// The order of the strings is the tree, and the depth says the parent.
	void treeFromStrings()
	{
		auto const string = [](const char* name, int id, int depth, bool expanded = false) {
			OcdSymbolGroup group;
			group.name = QString::fromLatin1(name);
			group.id = id;
			group.depth = depth;
			group.expanded = expanded;
			return group;
		};
		std::vector<OcdSymbolGroup> const strings = {
			string("All symbols", -1, 0, true),
			string("Rock", 1, 1),
			string("Water", 10, 1),
			string("Land", 2, 1, true),
			string("First below", 17, 2),
			string("Second below", 18, 2),
			string("Moved in", 11, 3),
			string("Old set", 3, 1),
			string("Astray", 20, 3),  // no group of depth 2 stands before it under the last group of depth 1
		};
		QHash<int, QStringList> numbers;
		numbers[1] = QStringList { QStringLiteral("201"), QStringLiteral("202") };
		numbers[2] = QStringList { QStringLiteral("101") };
		numbers[17] = QStringList { QStringLiteral("101") };
		numbers[99] = QStringList { QStringLiteral("999") };  // no group has this id
		auto const tree = symbolTreeFromOcd(strings, numbers);
		QCOMPARE(int(tree.size()), 8);
		auto const check = [&tree](int index, const char* name, int parent, bool expanded, const QStringList& group_numbers) {
			auto const& group = tree[std::size_t(index)];
			return group.name == QLatin1String(name) && group.parent == parent && group.expanded == expanded && group.numbers == group_numbers;
		};
		QVERIFY(check(0, "Rock", -1, false, { QStringLiteral("201"), QStringLiteral("202") }));
		QVERIFY(check(1, "Water", -1, false, {}));
		QVERIFY(check(2, "Land", -1, true, { QStringLiteral("101") }));
		QVERIFY(check(3, "First below", 2, false, { QStringLiteral("101") }));
		QVERIFY(check(4, "Second below", 2, false, {}));
		QVERIFY(check(5, "Moved in", 4, false, {}));
		QVERIFY(check(6, "Old set", -1, false, {}));
		QVERIFY(check(7, "Astray", -1, false, {}));

		// The root alone is no tree.
		QVERIFY(symbolTreeFromOcd({ strings.front() }, numbers).empty());
		QVERIFY(symbolTreeFromOcd({}, numbers).empty());
	}

	/// The strings for a tree: the root, then every group with the groups below it behind it.
	void stringsFromTree()
	{
		QVERIFY(symbolTreeToOcd({}).empty());

		auto const group = [](const char* name, int parent, bool expanded, QStringList numbers) {
			SymbolGroup g;
			g.name = QString::fromLatin1(name);
			g.parent = parent;
			g.expanded = expanded;
			g.numbers = std::move(numbers);
			return g;
		};
		// The groups below Land do not stand behind it in the list.
		std::vector<SymbolGroup> const tree = {
			group("Land", -1, true, { QStringLiteral("101"), QStringLiteral("102") }),   // 0
			group("Water", -1, false, { QStringLiteral("301") }),                         // 1
			group("Sub", 0, true, { QStringLiteral("101") }),                             // 2: open, with nothing below it
			group("Second sub", 0, true, {}),                                             // 3
			group("Deep", 3, false, { QStringLiteral("101"), QStringLiteral("301") }),    // 4
			group("Rock", -1, false, {}),                                                 // 5
		};
		QHash<QString, std::vector<int>> ids;
		auto const strings = symbolTreeToOcd(tree, &ids);
		QStringList written;
		for (auto const& string : strings)
			written.push_back(formatOcdSymbolGroup(string));
		QCOMPARE(written, QStringList({
			QStringLiteral("All symbols\tg-1\te0\tf1\tl1\ti0"),
			QStringLiteral("Land\tg1\te1\tf1\tl0\ti1"),
			QStringLiteral("Sub\tg2\te0\tf1\tl0\ti2"),
			QStringLiteral("Second sub\tg3\te1\tf0\tl1\ti2"),
			QStringLiteral("Deep\tg4\te0\tf1\tl1\ti3"),
			QStringLiteral("Water\tg5\te0\tf0\tl0\ti1"),
			QStringLiteral("Rock\tg6\te0\tf0\tl0\ti1"),
		}));
		QCOMPARE(ids.value(QStringLiteral("101")), std::vector<int>({ 1, 2, 4 }));
		QCOMPARE(ids.value(QStringLiteral("102")), std::vector<int>({ 1 }));
		QCOMPARE(ids.value(QStringLiteral("301")), std::vector<int>({ 4, 5 }));
		QCOMPARE(ids.size(), 3);

		// The root is written closed, as a file has it which was never looked into, and so is
		// a group without groups below it, whatever the map says of it.
		QVERIFY(!strings[0].expanded);
		QVERIFY(!strings[2].expanded);

		// And back: the same groups, in the order of the strings.
		QHash<int, QStringList> numbers;
		for (auto it = ids.constBegin(); it != ids.constEnd(); ++it)
		{
			for (auto id : it.value())
				numbers[id].push_back(it.key());
		}
		auto const back = symbolTreeFromOcd(strings, numbers);
		QCOMPARE(int(back.size()), 6);
		QCOMPARE(back[0].name, QStringLiteral("Land"));
		QCOMPARE(back[1].name, QStringLiteral("Sub"));
		QCOMPARE(back[1].parent, 0);
		QCOMPARE(back[2].name, QStringLiteral("Second sub"));
		QCOMPARE(back[2].parent, 0);
		QVERIFY(back[2].expanded);
		QCOMPARE(back[3].name, QStringLiteral("Deep"));
		QCOMPARE(back[3].parent, 2);
		QCOMPARE(back[4].name, QStringLiteral("Water"));
		QCOMPARE(back[4].parent, -1);
		QCOMPARE(back[5].name, QStringLiteral("Rock"));

		// A parent which is no group of the tree: the group stands at the top.
		auto const astray = symbolTreeToOcd({ group("Lost", 7, false, {}), group("Own", 1, false, {}) });
		QCOMPARE(int(astray.size()), 3);
		QCOMPARE(astray[1].depth, 1);
		QCOMPARE(astray[2].depth, 1);
	}

	/// Written to a file and read again.
	void fileRoundTrip()
	{
		auto const* format = FileFormats.findFormat("OCD2018");
		QVERIFY(format);
		Map map;
		map.setScaleDenominator(10000);
		auto* black = new MapColor(QStringLiteral("Black"), 0);
		black->setCmyk({ 0.0f, 0.0f, 0.0f, 1.0f });
		map.addColor(black, 0);
		for (int number : { 101, 102, 301, 401 })
		{
			auto* symbol = new LineSymbol();
			symbol->setNumberComponent(0, number);
			symbol->setColor(black);
			symbol->setLineWidth(0.14);
			map.addSymbol(symbol, map.getNumSymbols());
		}
		auto const land = addSymbolGroup(map, QStringLiteral("Land"));
		auto const sub = addSymbolGroup(map, QStringLiteral("Sub"), land);
		auto const water = addSymbolGroup(map, QStringLiteral("Water"));
		addToSymbolGroup(map, land, { map.getSymbol(0), map.getSymbol(1) });
		addToSymbolGroup(map, sub, { map.getSymbol(0) });
		addToSymbolGroup(map, water, { map.getSymbol(2) });
		auto tree = map.symbolTree();
		tree[std::size_t(water)].expanded = false;
		map.setSymbolTree(tree);
		QCOMPARE(int(map.symbolTree().size()), 3);

		QBuffer buffer;
		QVERIFY(buffer.open(QIODevice::ReadWrite));
		{
			auto exporter = format->makeExporter({}, &map, nullptr);
			exporter->setDevice(&buffer);
			QVERIFY(exporter->doExport());
			QVERIFY(exporter->warnings().empty());
		}
		auto const bytes = buffer.data();
		auto const* d = reinterpret_cast<const uchar*>(bytes.constData());

		// The strings of the tree in the order of the file's index.
		QStringList strings;
		for (auto block = qFromLittleEndian<quint32>(d + 32); block; block = qFromLittleEndian<quint32>(d + block))
		{
			for (int i = 0; i < 256; ++i)
			{
				auto const entry = block + 4 + 16 * quint32(i);
				auto const pos = qFromLittleEndian<quint32>(d + entry);
				if (pos && qFromLittleEndian<qint32>(d + entry + 8) == ocd_symbol_tree_string_type)
					strings.push_back(QString::fromUtf8(bytes.constData() + pos));
			}
		}
		QCOMPARE(strings, QStringList({
			QStringLiteral("All symbols\tg-1\te0\tf1\tl1\ti0"),
			QStringLiteral("Land\tg1\te1\tf1\tl0\ti1"),
			QStringLiteral("Sub\tg2\te0\tf1\tl1\ti2"),
			QStringLiteral("Water\tg3\te0\tf0\tl0\ti1"),
		}));

		// The symbols name their groups: 64 numbers of two bytes behind the icon.
		QHash<quint32, std::vector<int>> groups_of;
		for (auto block = qFromLittleEndian<quint32>(d + 8); block; block = qFromLittleEndian<quint32>(d + block))
		{
			for (int i = 0; i < 256; ++i)
			{
				auto const pos = qFromLittleEndian<quint32>(d + block + 4 + 4 * quint32(i));
				if (!pos)
					continue;
				auto& ids = groups_of[qFromLittleEndian<quint32>(d + pos + 4)];
				for (int place = 0; place < ocd_symbol_group_places; ++place)
				{
					auto const id = qFromLittleEndian<quint16>(d + pos + 668 + 2 * quint32(place));
					if (id)
						ids.push_back(int(id));
				}
			}
		}
		QCOMPARE(groups_of.value(101000), std::vector<int>({ 1, 2 }));
		QCOMPARE(groups_of.value(102000), std::vector<int>({ 1 }));
		QCOMPARE(groups_of.value(301000), std::vector<int>({ 3 }));
		QVERIFY(groups_of.contains(401000));
		QVERIFY(groups_of.value(401000).empty());

		// Read again: the same three groups with their parents, their symbols and their states.
		auto const read = [format](const QByteArray& file, Map& loaded) {
			QBuffer written;
			written.setData(file);
			if (!written.open(QIODevice::ReadOnly))
				return false;
			auto importer = format->makeImporter({}, &loaded, nullptr);
			importer->setDevice(&written);
			return importer->doImport();
		};
		auto const numberOf = [](const Map& of, int number) {
			for (int i = 0; i < of.getNumSymbols(); ++i)
			{
				if (of.getSymbol(i)->getNumberComponent(0) == number)
					return of.getSymbol(i)->getNumberAsString();
			}
			return QString();
		};
		Map loaded;
		QVERIFY(read(bytes, loaded));
		auto const& read_tree = loaded.symbolTree();
		QCOMPARE(int(read_tree.size()), 3);
		QCOMPARE(read_tree[0].name, QStringLiteral("Land"));
		QCOMPARE(read_tree[0].parent, -1);
		QVERIFY(read_tree[0].expanded);
		QCOMPARE(read_tree[0].numbers, QStringList({ numberOf(loaded, 101), numberOf(loaded, 102) }));
		QCOMPARE(read_tree[1].name, QStringLiteral("Sub"));
		QCOMPARE(read_tree[1].parent, 0);
		QCOMPARE(read_tree[1].numbers, QStringList({ numberOf(loaded, 101) }));
		QCOMPARE(read_tree[2].name, QStringLiteral("Water"));
		QCOMPARE(read_tree[2].parent, -1);
		QVERIFY(!read_tree[2].expanded);
		QCOMPARE(read_tree[2].numbers, QStringList({ numberOf(loaded, 301) }));
		// The strings became the tree and are not kept a second time.
		for (auto const& string : loaded.foreignData().strings)
			QVERIFY(string.type != ocd_symbol_tree_string_type);

		// Written again, the file has the same strings once.
		QBuffer second;
		QVERIFY(second.open(QIODevice::ReadWrite));
		{
			auto exporter = format->makeExporter({}, &loaded, nullptr);
			exporter->setDevice(&second);
			QVERIFY(exporter->doExport());
		}
		Map again;
		QVERIFY(read(second.data(), again));
		QCOMPARE(int(again.symbolTree().size()), 3);
		QCOMPARE(again.symbolTree()[1].parent, 0);
		QCOMPARE(second.data().count("\tg2\te0\tf1\tl1\ti2"), 1);

		// A map without a tree writes no string of the tree, and reads as a map without one.
		map.setSymbolTree({});
		QBuffer plain;
		QVERIFY(plain.open(QIODevice::ReadWrite));
		{
			auto exporter = format->makeExporter({}, &map, nullptr);
			exporter->setDevice(&plain);
			QVERIFY(exporter->doExport());
		}
		QVERIFY(!plain.data().contains("All symbols"));
		Map without;
		QVERIFY(read(plain.data(), without));
		QVERIFY(without.symbolTree().empty());
	}
};


QTEST_MAIN(OcdSymbolTreeTest)
#include "ocd_symbol_tree_t.moc"  // IWYU pragma: keep
