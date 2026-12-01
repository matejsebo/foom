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
#include <QtTest>
#include <QByteArray>
#include <QCoreApplication>
#include <QFile>
#include <QIODevice>
#include <QLatin1String>
#include <QObject>
#include <QString>
#include <QTranslator>
#include <QXmlStreamReader>


/**
 * @test Tests the English forms of the texts which count something:
 *       the design notes, "English singular and plural".
 *
 * A text with a count is written once in the sources, as "%n object(s)". The English file of
 * the translations has its singular and its plural. A text is in that file only when the tool
 * which collects the texts sees the count where the text stands.
 */
class EnglishPluralsTest : public QObject
{
Q_OBJECT
private:
	QTranslator translator;

private slots:
	void initTestCase()
	{
		QVERIFY2(translator.load(QStringLiteral(FOOM_ENGLISH_QM)), FOOM_ENGLISH_QM);
		QVERIFY(QCoreApplication::installTranslator(&translator));
	}

	/// Every text of the file has its two forms, and none is left to be done.
	void fileTest()
	{
		QFile file(QStringLiteral(FOOM_ENGLISH_TS));
		QVERIFY2(file.open(QIODevice::ReadOnly), FOOM_ENGLISH_TS);
		QXmlStreamReader xml(&file);
		QString source;
		auto messages = 0;
		auto forms = -1;  // -1: not within a translation which counts
		while (!xml.atEnd())
		{
			xml.readNext();
			if (xml.isEndElement() && xml.name() == QLatin1String("translation") && forms >= 0)
			{
				QVERIFY2(forms == 2, qPrintable(source));
				++messages;
				forms = -1;
			}
			if (!xml.isStartElement())
				continue;
			if (xml.name() == QLatin1String("source"))
			{
				source = xml.readElementText();
			}
			else if (xml.name() == QLatin1String("translation"))
			{
				auto const type = xml.attributes().value(QLatin1String("type")).toString();
				if (type == QLatin1String("vanished") || type == QLatin1String("obsolete"))
					continue;
				QVERIFY2(type.isEmpty(), qPrintable(source));
				forms = 0;
			}
			else if (xml.name() == QLatin1String("numerusform") && forms >= 0)
			{
				QVERIFY2(!xml.readElementText().isEmpty(), qPrintable(source));
				++forms;
			}
		}
		QVERIFY2(!xml.hasError(), qPrintable(xml.errorString()));
		QVERIFY2(messages >= 118, qPrintable(QString::number(messages)));
	}

	void formsTest_data()
	{
		QTest::addColumn<QByteArray>("context");
		QTest::addColumn<QByteArray>("source");
		QTest::addColumn<int>("count");
		QTest::addColumn<QString>("expected");

		auto const row = [](const char* tag, const char* context, const char* source, int count, const char* expected) {
			QTest::newRow(tag) << QByteArray(context) << QByteArray(source) << count << QString::fromLatin1(expected);
		};
		row("legs out, one", "OpenOrienteering::MapEditorController",
		    "%n leg(s) lie out of the perimeter. They count with their straight length.", 1,
		    "1 leg lies out of the perimeter. It counts with its straight length.");
		row("legs out, many", "OpenOrienteering::MapEditorController",
		    "%n leg(s) lie out of the perimeter. They count with their straight length.", 89,
		    "89 legs lie out of the perimeter. They count with their straight length.");
		row("legs without route, one", "OpenOrienteering::MapEditorController",
		    "%n leg(s) have no route: something impassable lies between their ends. They count with their straight length.", 1,
		    "1 leg has no route: something impassable lies between its ends. It counts with its straight length.");
		row("table lines, one", "OpenOrienteering::ColourLoad",
		    "%n line(s) of the cross-reference table are not two colour numbers and were skipped.", 1,
		    "1 line of the cross-reference table is not two colour numbers and was skipped.");
		row("table lines, many", "OpenOrienteering::ColourLoad",
		    "%n line(s) of the cross-reference table are not two colour numbers and were skipped.", 3,
		    "3 lines of the cross-reference table are not two colour numbers and were skipped.");
		row("usage symbols, one", "OpenOrienteering::ColourUsage", "%n symbol(s)", 1, "1 symbol");
		row("usage objects, many", "OpenOrienteering::ColourUsage", "%n object(s)", 39, "39 objects");
		row("usage templates, one", "OpenOrienteering::ColourUsage", "plate of %n template(s)", 1, "plate of 1 template");
		row("objects left out, one", "OpenOrienteering::MapImportPolicy",
		    "%n object(s) left out: the map has no symbol of their number.", 1,
		    "1 object left out: the map has no symbol of its number.");
		row("symbols renumbered, many", "OpenOrienteering::MapImportPolicy",
		    "%n symbol(s) renumbered: their number was taken by a different symbol.", 2,
		    "2 symbols renumbered: their number was taken by a different symbol.");
		row("default symbol, one", "OpenOrienteering::ImportPoints", "%n point(s) got the default symbol.", 1,
		    "1 point got the default symbol.");
		row("skipped lines, one", "OpenOrienteering::ImportPoints", "Skipped line(s) without coordinates: %1.", 1,
		    "Skipped line without coordinates: %1.");
		row("skipped lines, many", "OpenOrienteering::ImportPoints", "Skipped line(s) without coordinates: %1.", 4,
		    "Skipped lines without coordinates: %1.");
		row("hidden symbol, one", "OpenOrienteering::PrintOutput", "Hidden symbol %1: %n object(s)", 1,
		    "Hidden symbol %1: 1 object");
		row("hidden part, many", "OpenOrienteering::PrintOutput", "Hidden part %1: %n object(s)", 12,
		    "Hidden part %1: 12 objects");
		row("pages, one", "OpenOrienteering::PdfImport", "The file has no page %1; it has %n page(s).", 1,
		    "The file has no page %1; it has 1 page.");
		row("images, many", "OpenOrienteering::PdfImport", "%n embedded image(s) skipped.", 5, "5 embedded images skipped.");
		row("shadings, one", "OpenOrienteering::PdfImport", "%n shading(s) skipped.", 1, "1 shading skipped.");
		row("pattern fills, many", "OpenOrienteering::PdfImport", "%n pattern fill(s) skipped.", 2, "2 pattern fills skipped.");
		row("invisible runs, one", "OpenOrienteering::PdfImport", "%n invisible text run(s) skipped.", 1,
		    "1 invisible text run skipped.");
		row("dash patterns, many", "OpenOrienteering::PdfImport",
		    "%n dash pattern(s) with more than one dash and gap: the first dash and gap were taken.", 2,
		    "2 dash patterns with more than one dash and gap: the first dash and gap were taken.");
		row("glyphs, one", "OpenOrienteering::PdfImport",
		    "%n glyph(s) without a Unicode mapping were left out of the text.", 1,
		    "1 glyph without a Unicode mapping was left out of the text.");
		row("glyphs, many", "OpenOrienteering::PdfImport",
		    "%n glyph(s) without a Unicode mapping were left out of the text.", 7,
		    "7 glyphs without a Unicode mapping were left out of the text.");
		// Texts which had their number as an argument of the text, and no forms.
		auto const editor = "OpenOrienteering::MapEditorController";
		// As the same text reads where upstream has it.
		row("selected, one", editor, "%n object(s) selected", 1, "One object selected");
		row("selected, many", editor, "%n object(s) selected", 39, "39 objects selected");
		row("in other parts, one", editor, "%n object(s) of the saved selection lie in other parts", 1,
		    "1 object of the saved selection lies in other parts");
		row("in other parts, many", editor, "%n object(s) of the saved selection lie in other parts", 2,
		    "2 objects of the saved selection lie in other parts");
		row("descriptions changed, one", editor, "%n symbol(s) changed.", 1, "1 symbol changed.");
		row("no such number, one", editor, "No symbol has the number(s): %1", 1, "No symbol has the number: %1");
		row("no such number, many", editor, "No symbol has the number(s): %1", 2, "No symbol has the numbers: %1");
		row("rows skipped, one", editor, "%n row(s) without three fields were skipped.", 1,
		    "1 row without three fields was skipped.");
		row("rows skipped, many", editor, "%n row(s) without three fields were skipped.", 3,
		    "3 rows without three fields were skipped.");
		row("unchanged, one", editor, "Changed: %1\nAdded: %2\nUnchanged: %n symbol(s)", 1,
		    "Changed: %1\nAdded: %2\nUnchanged: 1 symbol");
		row("unchanged, many", editor, "Changed: %1\nAdded: %2\nUnchanged: %n symbol(s)", 160,
		    "Changed: %1\nAdded: %2\nUnchanged: 160 symbols");
		row("symbols changed, many", editor, "%n symbol(s) changed", 2, "2 symbols changed");
		row("symbols renumbered, one", editor, "%n symbol(s) renumbered", 1, "1 symbol renumbered");
		row("files written, one", editor, "%n file(s) written", 1, "1 file written");
		row("contour lines, many", editor, "%n contour line(s)", 12, "12 contour lines");
		row("features, one", editor, "%n feature(s)", 1, "1 feature");
		row("knolls, one", editor, "%n knoll(s)", 1, "1 knoll");
		row("depressions, many", editor, "%n small depression(s)", 4, "4 small depressions");
		row("cliffs, one", editor, "%n cliff(s)", 1, "1 cliff");
		row("trees, many", editor, "%n tree(s)", 250, "250 trees");
		row("joins, one", editor, "%n join(s) of contour lines", 1, "1 join of contour lines");
		auto const colours = "OpenOrienteering::ColourTools";
		row("colours in the file, one", colours, "%n colour(s) in the file.", 1, "1 colour in the file.");
		row("colours used, many", colours, "%n colour(s), %1 of them not used.", 49, "49 colours, %1 of them not used.");
		row("colours used, one", colours, "%n colour(s), %1 of them not used.", 1, "1 colour, %1 of them not used.");
		row("colours deleted, one", colours, "Delete %n colour(s)?\n\n%1", 1, "Delete 1 colour?\n\n%1");
		row("colours deleted, many", colours, "Delete %n colour(s)?\n\n%1", 5, "Delete 5 colours?\n\n%1");
		row("relay legs, one", "OpenOrienteering::CourseRelay",
		    "A team variation of %1 branches cannot be run on %n leg(s): the number of branches must be the number of legs, or divide it.", 1,
		    "A team variation of %1 branches cannot be run on 1 leg: the number of branches must be the number of legs, or divide it.");
		row("relay legs, many", "OpenOrienteering::CourseRelay",
		    "A team variation of %1 branches cannot be run on %n leg(s): the number of branches must be the number of legs, or divide it.", 5,
		    "A team variation of %1 branches cannot be run on 5 legs: the number of branches must be the number of legs, or divide it.");
	}

	void formsTest()
	{
		QFETCH(QByteArray, context);
		QFETCH(QByteArray, source);
		QFETCH(int, count);
		QFETCH(QString, expected);
		QCOMPARE(QCoreApplication::translate(context.constData(), source.constData(), nullptr, count), expected);
	}
};


QTEST_GUILESS_MAIN(EnglishPluralsTest)
#include "english_plurals_t.moc"  // IWYU pragma: keep
