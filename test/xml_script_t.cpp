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

#include <Qt>
#include <QtGlobal>
#include <QtTest>
#include <QByteArray>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QProcess>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>

#include "global.h"
#include "cli/job.h"
#include "cli/xml_script.h"
#include "core/georeferencing.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/map_coord.h"
#include "core/map_part.h"
#include "core/objects/object.h"
#include "core/symbols/line_symbol.h"
#include "core/symbols/point_symbol.h"
#include "core/symbols/symbol.h"

using namespace OpenOrienteering;


namespace {

struct JobResult
{
	int exit_code = -1;
	QByteArray out;
	QByteArray err;

	QList<QJsonObject> lines() const
	{
		QList<QJsonObject> result;
		for (auto const& line : out.split('\n'))
		{
			if (!line.trimmed().isEmpty())
				result.push_back(QJsonDocument::fromJson(line).object());
		}
		return result;
	}

	QJsonObject logOf(const char* step) const
	{
		for (auto const& line : lines())
		{
			if (line.value(QLatin1String("step")).toString() == QLatin1String(step))
				return line;
		}
		return {};
	}
};

QJsonObject stepOf(const char* name, QJsonObject params = {})
{
	params.insert(QStringLiteral("step"), QString::fromLatin1(name));
	return params;
}

/// A step as one line of JSON, its members in the order of their names.
QString compact(const QJsonValue& step)
{
	return QString::fromUtf8(QJsonDocument(step.toObject()).toJson(QJsonDocument::Compact));
}

/// Whether one of the warnings begins with the name of the field.
bool names(const QStringList& warnings, const char* field)
{
	for (auto const& warning : warnings)
	{
		if (warning.startsWith(QLatin1String(field)))
			return true;
	}
	return false;
}

bool touch(const QString& path)
{
	QFile file(path);
	return file.open(QIODevice::WriteOnly);
}

bool saveMap(const Map& map, const QString& path)
{
	QFile file(path);
	return file.open(QIODevice::WriteOnly) && map.exportToIODevice(file);
}

int darkPixels(const QImage& image)
{
	auto count = 0;
	for (int y = 0; y < image.height(); ++y)
	{
		for (int x = 0; x < image.width(); ++x)
			count += qGray(image.pixel(x, y)) < 128 ? 1 : 0;
	}
	return count;
}

int objectsOf(const Map& map, const Symbol* symbol)
{
	auto count = 0;
	for (int p = 0; p < map.getNumParts(); ++p)
	{
		auto const* part = map.getPart(std::size_t(p));
		for (int i = 0; i < part->getNumObjects(); ++i)
			count += part->getObject(i)->getSymbol() == symbol ? 1 : 0;
	}
	return count;
}

const Symbol* symbolOf(const Map& map, const char* number)
{
	for (int i = 0; i < map.getNumSymbols(); ++i)
	{
		if (map.getSymbol(i)->getNumberAsString() == QLatin1String(number))
			return map.getSymbol(i);
	}
	return nullptr;
}

}  // namespace


/**
 * @test Tests the reading of the commands of an XML script by the names
 * the format has, and the steps which they need.
 *
 * See the design notes, "XML scripts" and "The other commands of XML scripts".
 */
class XmlScriptTest : public QObject
{
Q_OBJECT
	QTemporaryDir dir;

	QString file(const char* name) const { return dir.filePath(QString::fromLatin1(name)); }

	QString absolute(const char* name) const { return QDir::cleanPath(QDir(dir.path()).absoluteFilePath(QString::fromLatin1(name))); }

	/// The commands as a script which opens map.foom first.
	Cli::XmlScript read(const QByteArray& commands) const
	{
		return Cli::readXmlScript("<?xml version=\"1.0\"?>\n<OcadScript>\n<File.Open><File>map.foom</File></File.Open>\n" + commands + "\n</OcadScript>\n", QDir(dir.path()));
	}

	JobResult runFile(const QString& job_path, const QStringList& extra = {}) const
	{
		QProcess process;
		auto env = QProcessEnvironment::systemEnvironment();
		env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
		process.setProcessEnvironment(env);
		process.start(QString::fromUtf8(FOOM_CLI_EXECUTABLE), QStringList{ QStringLiteral("--run"), job_path } + extra);
		if (!process.waitForFinished(120000))
			return {};
		return { process.exitCode(), process.readAllStandardOutput(), process.readAllStandardError() };
	}

	JobResult runScript(const char* name, const QByteArray& text, const QStringList& extra = {}) const
	{
		QFile script(file(name));
		if (!script.open(QIODevice::WriteOnly | QIODevice::Truncate))
			return {};
		script.write(text);
		script.close();
		return runFile(file(name), extra);
	}

	/// Opens map.foom, runs the steps and saves to out.foom.
	JobResult runJob(const char* name, QList<QJsonObject> steps) const
	{
		steps.prepend(stepOf("open", { { QStringLiteral("path"), QStringLiteral("map.foom") } }));
		steps.append(stepOf("save-as", { { QStringLiteral("path"), QStringLiteral("out.foom") } }));
		QJsonArray array;
		for (auto const& step : steps)
			array.append(step);
		QFile job_file(file(name));
		if (!job_file.open(QIODevice::WriteOnly | QIODevice::Truncate))
			return {};
		job_file.write(QJsonDocument(QJsonObject{ { QStringLiteral("steps"), array } }).toJson());
		job_file.close();
		QFile::remove(file("out.foom"));
		return runFile(file(name));
	}

	std::unique_ptr<Map> load(const char* name) const
	{
		auto map = std::make_unique<Map>();
		if (!map->loadFrom(file(name)))
			return {};
		return map;
	}

private slots:
	void initTestCase();
	void exports();
	void otherCommands();
	void guessedNames();
	void run();
	void newSteps();
};


void XmlScriptTest::initTestCase()
{
	Q_INIT_RESOURCE(resources);
	doStaticInitializations();
	QVERIFY(dir.isValid());
	QVERIFY2(QFileInfo::exists(QString::fromUtf8(FOOM_CLI_EXECUTABLE)), FOOM_CLI_EXECUTABLE);

	// The map: line symbols 1 and 2, a point symbol 3, two lines of 1, one of 2, a point of 3.
	Map map;
	map.setScaleDenominator(10000);
	Georeferencing georef;
	georef.setScaleDenominator(10000);
	georef.setProjectedCRS(QStringLiteral("UTM 13"), QStringLiteral("+proj=utm +zone=13 +datum=WGS84"));
	georef.setProjectedRefPoint(QPointF(500000.0, 5000000.0), false, false);
	georef.setMapRefPoint(MapCoord(0, 0));
	georef.setGrivation(0.0);
	georef.setCombinedScaleFactor(1.0);
	map.setGeoreferencing(georef);
	auto* black = new MapColor(QStringLiteral("Black"), 0);
	black->setCmyk(MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	black->setRgbFromCmyk();
	map.addColor(black, 0);
	LineSymbol* lines[2];
	for (int i = 0; i < 2; ++i)
	{
		lines[i] = new LineSymbol();
		lines[i]->setNumberComponent(0, i + 1);
		lines[i]->setLineWidth(0.5);
		lines[i]->setColor(black);
		map.addSymbol(lines[i], i);
	}
	auto* point = new PointSymbol();
	point->setNumberComponent(0, 3);
	point->setInnerRadius(500);
	point->setInnerColor(black);
	map.addSymbol(point, 2);
	const struct { int symbol; double y; } rows[] = { { 0, 0.0 }, { 0, 4.0 }, { 1, 8.0 } };
	for (auto const& row : rows)
	{
		auto* path = new PathObject(lines[row.symbol]);
		path->addCoordinate(MapCoord(0.0, row.y));
		path->addCoordinate(MapCoord(20.0, row.y + 2.0));
		map.addObject(path);
	}
	auto* dot = new PointObject(point);
	dot->setPosition(MapCoord(40.0, 40.0));
	map.addObject(dot);
	QVERIFY(saveMap(map, file("map.foom")));

	// An image of 100 by 50 pixels with a world file of 2 m per pixel.
	QImage image(100, 50, QImage::Format_RGB32);
	image.fill(QColor(Qt::yellow));
	QVERIFY(image.save(file("a.png")));
	QFile world_file(file("a.pgw"));
	QVERIFY(world_file.open(QIODevice::WriteOnly));
	world_file.write("2\n0\n0\n-2\n500001\n4999999\n");
	world_file.close();

	// Folders of files to import, empty: the reader lists them.
	QDir const folder(dir.path());
	QVERIFY(folder.mkpath(QStringLiteral("drawings")));
	QVERIFY(folder.mkpath(QStringLiteral("shapes")));
	for (auto const* name : { "drawings/b.dxf", "drawings/a.dxf", "drawings/notes.txt", "shapes/streets.shp", "shapes/streets.dbf", "shapes/rivers.shp" })
		QVERIFY(touch(file(name)));
}


/// Accept (19), 1
void XmlScriptTest::exports()
{
	auto const exported = [this](const QByteArray& fields) {
		return read("<File.Export>" + fields + "</File.Export>");
	};
	auto const step = [](const char* path, const char* format, QJsonObject params = {}) {
		params.insert(QStringLiteral("path"), QString::fromLatin1(path));
		params.insert(QStringLiteral("format"), QString::fromLatin1(format));
		return compact(stepOf("export", params));
	};

	auto script = exported(
	    "<File>out\\sheet.pdf</File><Format>PDF</Format><ExportScale>15000</ExportScale><Resolution>600</Resolution>"
	    "<PartOfMap><Enabled>true</Enabled><Coordinates>mm</Coordinates><L>0</L><R>50</R><B>50</B><T>100</T></PartOfMap>"
	    "<Colors>spotColors</Colors><SpotColors><Combine>false</Combine><Enabled>Blue</Enabled><Enabled>Yellow</Enabled></SpotColors>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(script.steps.size(), 2);
	QCOMPARE(compact(script.steps.at(1)), step("out/sheet.pdf", "pdf", {
	    { QStringLiteral("scale"), 15000 },
	    { QStringLiteral("dpi"), 600 },
	    { QStringLiteral("extent"), QJsonArray{ 0, -100, 50, 50 } },
	    { QStringLiteral("mode"), QStringLiteral("separations") },
	}));
	QCOMPARE(script.warnings.at(1).size(), 1);
	QVERIFY(names(script.warnings.at(1), "SpotColors"));

	script = exported(
	    "<File>tiles\\sheet.png</File><Format>PNG</Format><Resolution>300</Resolution><Anti-Aliasing>true</Anti-Aliasing>"
	    "<ColorCorrection>false</ColorCorrection>"
	    "<Tiles><Enabled>true</Enabled><Width>512</Width><Height>256</Height></Tiles>"
	    "<GeoRef><Enabled>true</Enabled><PixelSize>0.5</PixelSize><CreateWorldFile>true</CreateWorldFile></GeoRef>"
	    "<PartOfMap><Enabled>true</Enabled><Coordinates>m</Coordinates><L>500000</L><R>500400</R><B>4999800</B><T>5000000</T></PartOfMap>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(compact(script.steps.at(1)), step("tiles/sheet.png", "png", {
	    { QStringLiteral("dpi"), 300 },
	    { QStringLiteral("tiles"), QJsonArray{ 512, 256 } },
	    { QStringLiteral("world_file"), true },
	    { QStringLiteral("extent"), QJsonObject{ { QStringLiteral("projected"), QJsonArray{ 500000, 4999800, 500400, 5000000 } } } },
	}));
	QCOMPARE(script.warnings.at(1).size(), 1);
	QVERIFY(names(script.warnings.at(1), "GeoRef/PixelSize"));

	// A part of the map which is not enabled is none.
	script = exported("<File>a.png</File><Format>PNG</Format><PartOfMap><Enabled>false</Enabled></PartOfMap><Tiles><Enabled>false</Enabled></Tiles>");
	QCOMPARE(compact(script.steps.at(1)), step("a.png", "png"));
	QVERIFY(script.warnings.at(1).isEmpty());

	script = exported("<File>photo.jpg</File><Format>JPEG</Format><Quality>80</Quality>");
	QCOMPARE(compact(script.steps.at(1)), step("photo.jpg", "jpg"));
	QVERIFY(names(script.warnings.at(1), "Quality"));

	script = exported("<File>a.tif</File><Format>TIFF</Format><ColorMode>2</ColorMode>");
	QCOMPARE(compact(script.steps.at(1)), step("a.tif", "tif", { { QStringLiteral("colours"), QStringLiteral("256") } }));
	QVERIFY(script.warnings.at(1).isEmpty());
	script = exported("<File>a.tif</File><Format>TIFF</Format><ColorMode>3</ColorMode>");
	QCOMPARE(compact(script.steps.at(1)), step("a.tif", "tif", { { QStringLiteral("colours"), QStringLiteral("grey") } }));
	script = exported("<File>a.tif</File><Format>TIFF</Format><ColorMode>0</ColorMode>");
	QCOMPARE(compact(script.steps.at(1)), step("a.tif", "tif", { { QStringLiteral("plates"), QStringLiteral("cmyk") } }));
	script = exported("<File>a.tif</File><Format>TIFF</Format><Colors>spotColors</Colors><ColorMode>5</ColorMode><Compression>4</Compression>");
	QCOMPARE(compact(script.steps.at(1)), step("a.tif", "tif", {
	    { QStringLiteral("plates"), QStringLiteral("spot") },
	    { QStringLiteral("depth"), 1 },
	    { QStringLiteral("compression"), QStringLiteral("fax") },
	}));
	QVERIFY(script.warnings.at(1).isEmpty());
	script = exported("<File>a.tif</File><Format>TIFF</Format><Colors>spotColors</Colors><ColorMode>6</ColorMode>");
	QCOMPARE(compact(script.steps.at(1)), step("a.tif", "tif", {
	    { QStringLiteral("plates"), QStringLiteral("spot") },
	    { QStringLiteral("depth"), 1 },
	    { QStringLiteral("halftone"), true },
	}));
	// Plates take neither tiles nor a world file.
	script = exported("<File>a.tif</File><Format>TIFF</Format><Colors>spotColors</Colors><Tiles><Enabled>true</Enabled><Width>256</Width><Height>256</Height></Tiles>");
	QCOMPARE(compact(script.steps.at(1)), step("a.tif", "tif", { { QStringLiteral("plates"), QStringLiteral("spot") } }));
	QVERIFY(names(script.warnings.at(1), "Tiles"));
	// The compression of a file which is no plate is FOOM's.
	script = exported("<File>a.tif</File><Format>TIFF</Format><ColorMode>1</ColorMode><Compression>5</Compression>");
	QCOMPARE(compact(script.steps.at(1)), step("a.tif", "tif"));
	QVERIFY(names(script.warnings.at(1), "Compression"));

	script = exported("<File>a.gif</File><Format>GIF</Format>");
	QCOMPARE(compact(script.steps.at(1)), step("a.gif", "gif"));

	script = exported("<File>a.svg</File><Format>SVG</Format><ExportScale>10000</ExportScale><CompressFile>true</CompressFile>");
	QCOMPARE(compact(script.steps.at(1)), step("a.svg", "svg"));
	QCOMPARE(script.warnings.at(1).size(), 2);
	QVERIFY(names(script.warnings.at(1), "ExportScale"));
	QVERIFY(names(script.warnings.at(1), "CompressFile"));

	script = exported("<File>a.dxf</File><Format>DXF</Format><UseCrtFileName>tables\\roads.crt</UseCrtFileName>"
	                  "<ExportAsSplines>true</ExportAsSplines><AddSymbolDescription>false</AddSymbolDescription><Coordinates>m</Coordinates>");
	QCOMPARE(compact(script.steps.at(1)), step("a.dxf", "dxf", { { QStringLiteral("crt"), QStringLiteral("tables/roads.crt") } }));
	QCOMPARE(script.warnings.at(1).size(), 1);
	QVERIFY(names(script.warnings.at(1), "ExportAsSplines"));

	script = exported("<File>a.shp</File><Format>SHAPE</Format><PointObjects>false</PointObjects>");
	QCOMPARE(compact(script.steps.at(1)), step("a.shp", "shp"));
	QVERIFY(names(script.warnings.at(1), "PointObjects"));

	// Without a format, the extension says it.
	script = exported("<File>x.png</File>");
	QCOMPARE(compact(script.steps.at(1)), step("x.png", "png"));

	// What cannot run.
	const struct { const char* fields; const char* reason; } refused[] = {
	    { "<File>a.ai</File><Format>AI</Format>", "Format AI" },
	    { "<File>a.eps</File><Format>EPS</Format>", "Format EPS" },
	    { "<Format>PDF</Format>", "File missing" },
	    { "<ExportPath>out\\</ExportPath><Format>SHAPE</Format>", "ExportPath" },
	    { "<File>a.pdf</File><Format>PDF</Format><Encrypt>true</Encrypt>", "Encrypt" },
	    { "<File>a.pdf</File><Format>PDF</Format><PartOfMap><Enabled>true</Enabled><L>0</L><R>5</R><B>0</B><T>5</T></PartOfMap>", "PartOfMap/Coordinates" },
	    { "<File>a.pdf</File><Format>PDF</Format><PartOfMap><Coordinates>mm</Coordinates><L>9</L><R>5</R><B>0</B><T>5</T></PartOfMap>", "PartOfMap" },
	    { "<File>a.png</File><Format>PNG</Format><Tiles><Enabled>true</Enabled><Width>0</Width><Height>256</Height></Tiles>", "Tiles" },
	    { "<File>a.png</File><Format>PNG</Format><Resolution>fine</Resolution>", "Resolution" },
	};
	for (auto const& entry : refused)
	{
		script = exported(entry.fields);
		QVERIFY2(script.steps.size() == 1, entry.fields);
		QVERIFY2(script.unsupported.size() == 1, entry.fields);
		QCOMPARE(script.unsupported.front().command, QStringLiteral("File.Export"));
		QVERIFY2(script.unsupported.front().reason.startsWith(QLatin1String(entry.reason)), qPrintable(script.unsupported.front().reason));
	}

	// The steps are steps of a job: a script of them is read, and fails at its first step, the map which is not there.
	auto const result = runScript("exports.xml",
	    "<OcadScript>\n<File.Open><File>nowhere.foom</File></File.Open>\n"
	    "<File.Export><File>a.pdf</File><Format>PDF</Format><ExportScale>15000</ExportScale><Resolution>600</Resolution>"
	    "<PartOfMap><Coordinates>mm</Coordinates><L>0</L><R>50</R><B>50</B><T>100</T></PartOfMap><Colors>spotColors</Colors></File.Export>\n"
	    "<File.Export><File>a.png</File><Format>PNG</Format><Tiles><Width>512</Width><Height>256</Height></Tiles>"
	    "<GeoRef><CreateWorldFile>true</CreateWorldFile></GeoRef>"
	    "<PartOfMap><Coordinates>m</Coordinates><L>500000</L><R>500400</R><B>4999800</B><T>5000000</T></PartOfMap></File.Export>\n"
	    "<File.Export><File>a.jpg</File><Format>JPEG</Format></File.Export>\n"
	    "<File.Export><File>a.bmp</File><Format>BMP</Format></File.Export>\n"
	    "<File.Export><File>a.gif</File><Format>GIF</Format></File.Export>\n"
	    "<File.Export><File>b.tif</File><Format>TIFF</Format><ColorMode>2</ColorMode></File.Export>\n"
	    "<File.Export><File>c.tif</File><Format>TIFF</Format><ColorMode>3</ColorMode></File.Export>\n"
	    "<File.Export><File>d.tif</File><Format>TIFF</Format><ColorMode>0</ColorMode></File.Export>\n"
	    "<File.Export><File>e.tif</File><Format>TIFF</Format><Colors>spotColors</Colors><ColorMode>5</ColorMode><Compression>4</Compression></File.Export>\n"
	    "<File.Export><File>f.tif</File><Format>TIFF</Format><Colors>spotColors</Colors><ColorMode>6</ColorMode><Compression>5</Compression></File.Export>\n"
	    "<File.Export><File>a.svg</File><Format>SVG</Format>"
	    "<PartOfMap><Coordinates>mm</Coordinates><L>0</L><R>50</R><B>50</B><T>100</T></PartOfMap></File.Export>\n"
	    "<File.Export><File>a.dxf</File><Format>DXF</Format><UseCrtFileName>roads.crt</UseCrtFileName></File.Export>\n"
	    "<File.Export><File>a.shp</File><Format>SHAPE</Format></File.Export>\n"
	    "</OcadScript>\n");
	QVERIFY2(result.exit_code == 1, result.err.constData());
	auto const report = result.lines().front();
	QCOMPARE(report.value(QLatin1String("commands")).toInt(), 14);
	QCOMPARE(report.value(QLatin1String("steps")).toInt(), 14);
	QVERIFY(report.value(QLatin1String("unsupported")).toArray().isEmpty());
}


/// Accept (19), 2
void XmlScriptTest::otherCommands()
{
	auto const text = [](const char* name, const char* value) {
		return QJsonObject{ { QString::fromLatin1(name), QString::fromLatin1(value) } };
	};

	// The map
	auto script = read("<Map.ChangeScale><NewScale>15000</NewScale><EnlargeReduceSymbols>false</EnlargeReduceSymbols>"
	                   "<EnlargeReduceLineWidthOfImageAndGraphicObjects>false</EnlargeReduceLineWidthOfImageAndGraphicObjects></Map.ChangeScale>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(compact(script.steps.at(1)), compact(stepOf("change-scale", { { QStringLiteral("scale"), 15000 }, { QStringLiteral("scale_symbols"), false } })));
	QVERIFY(script.warnings.at(1).isEmpty());
	script = read("<Map.ChangeScale><NewScale>15000</NewScale>"
	              "<EnlargeReduceLineWidthOfImageAndGraphicObjects>false</EnlargeReduceLineWidthOfImageAndGraphicObjects></Map.ChangeScale>");
	QCOMPARE(compact(script.steps.at(1)), compact(stepOf("change-scale", { { QStringLiteral("scale"), 15000 } })));
	QVERIFY(names(script.warnings.at(1), "EnlargeReduceLineWidthOfImageAndGraphicObjects"));

	script = read("<Map.ConvertLayer><CrtFile>tables\\layers.crt</CrtFile></Map.ConvertLayer>"
	              "<Map.LoadSymbolsFrom><File>sets\\forest.foom</File></Map.LoadSymbolsFrom>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(compact(script.steps.at(1)), compact(stepOf("apply-crt", text("path", "tables/layers.crt"))));
	QCOMPARE(compact(script.steps.at(2)), compact(stepOf("replace-symbols", text("path", "sets/forest.foom"))));

	script = read("<Map.DeleteObjectsBySymbol><SymbolNumber>526.002</SymbolNumber><SymbolNumber>101.000</SymbolNumber></Map.DeleteObjectsBySymbol>"
	              "<Map.DeleteObjectsBySymbol><SymbolTreeGroupName>Roads</SymbolTreeGroupName></Map.DeleteObjectsBySymbol>"
	              "<Map.ExportObjectsBySymbol><File>parts\\fences.foom</File><SymbolNumber>526.002</SymbolNumber></Map.ExportObjectsBySymbol>"
	              "<Map.ExportObjectsBySymbol><File>parts\\roads.foom</File><SymbolTreeGroupName>Roads</SymbolTreeGroupName></Map.ExportObjectsBySymbol>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(script.steps.size(), 5);
	QCOMPARE(compact(script.steps.at(1)), compact(stepOf("delete-objects", { { QStringLiteral("symbol"), QJsonArray{ QStringLiteral("526.2"), QStringLiteral("101.0") } } })));
	QCOMPARE(compact(script.steps.at(2)), compact(stepOf("delete-objects", text("group", "Roads"))));
	QCOMPARE(compact(script.steps.at(3)), compact(stepOf("export-objects", {
	    { QStringLiteral("path"), QStringLiteral("parts/fences.foom") },
	    { QStringLiteral("symbol"), QJsonArray{ QStringLiteral("526.2") } },
	})));
	QCOMPARE(compact(script.steps.at(4)), compact(stepOf("export-objects", {
	    { QStringLiteral("path"), QStringLiteral("parts/roads.foom") },
	    { QStringLiteral("group"), QStringLiteral("Roads") },
	})));

	// Objects, the selection, symbols
	script = read("<Object.ChangeSymbol><FromSymbolNumber>101.000</FromSymbolNumber><ToSymbolNumber>102.001</ToSymbolNumber></Object.ChangeSymbol>"
	              "<Select.ObjectsBySymbol><SymbolNumber>1.000</SymbolNumber></Select.ObjectsBySymbol>"
	              "<Select.ObjectsBySymbol><SymbolNumber>2.000</SymbolNumber></Select.ObjectsBySymbol>"
	              "<Object.ChangeSymbolSelectedObjects><SymbolNumber>3.000</SymbolNumber></Object.ChangeSymbolSelectedObjects>"
	              "<Select.ObjectsBySymbol></Select.ObjectsBySymbol>"
	              "<Object.ChangeSymbolSelectedObjects><SymbolNumber>4.000</SymbolNumber></Object.ChangeSymbolSelectedObjects>"
	              "<Symbol.ChangeStatus><SymbolNumber status=\"hidden\">101.000</SymbolNumber><SymbolNumber status=\"protected\">102.001</SymbolNumber></Symbol.ChangeStatus>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(script.steps.size(), 6);
	auto const change = [](const char* from, const char* to) {
		return compact(stepOf("change-symbol", { { QStringLiteral("from"), QString::fromLatin1(from) }, { QStringLiteral("to"), QString::fromLatin1(to) } }));
	};
	QCOMPARE(compact(script.steps.at(1)), change("101.0", "102.1"));
	QCOMPARE(compact(script.steps.at(2)), change("1.0", "3.0"));
	QCOMPARE(compact(script.steps.at(3)), change("2.0", "3.0"));
	auto const state = [](const char* symbol, const char* value) {
		return compact(stepOf("symbol-state", { { QStringLiteral("symbol"), QString::fromLatin1(symbol) }, { QStringLiteral("state"), QString::fromLatin1(value) } }));
	};
	QCOMPARE(compact(script.steps.at(4)), state("101.0", "hidden"));
	QCOMPARE(compact(script.steps.at(5)), state("102.1", "protected"));
	QStringList noted;
	for (auto const& note : script.notes)
		noted.push_back(note.command);
	QCOMPARE(noted, (QStringList{ QStringLiteral("Select.ObjectsBySymbol"), QStringLiteral("Select.ObjectsBySymbol"), QStringLiteral("Select.ObjectsBySymbol"), QStringLiteral("Object.ChangeSymbolSelectedObjects") }));

	// Background maps
	script = read("<BackgroundMap.Open><FileName>scans\\sheet.png</FileName><Visible>false</Visible><Dimm>50</Dimm></BackgroundMap.Open>"
	              "<BackgroundMap.Open><FileName>a.png</FileName><Visible>true</Visible><VisibleInFavorites>true</VisibleInFavorites><Dimm>0</Dimm>"
	              "<Transparent>false</Transparent><Blockout>false</Blockout><Infrared>0</Infrared></BackgroundMap.Open>"
	              "<BackgroundMap.Remove>all</BackgroundMap.Remove>"
	              "<BackgroundMap.Remove>scans\\old.png</BackgroundMap.Remove>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(compact(script.steps.at(1)), compact(stepOf("add-template", text("path", "scans/sheet.png"))));
	QCOMPARE(script.warnings.at(1).size(), 2);
	QVERIFY(names(script.warnings.at(1), "Visible"));
	QVERIFY(names(script.warnings.at(1), "Dimm"));
	QCOMPARE(compact(script.steps.at(2)), compact(stepOf("add-template", text("path", "a.png"))));
	QVERIFY(script.warnings.at(2).isEmpty());
	QCOMPARE(compact(script.steps.at(3)), compact(stepOf("remove-template", { { QStringLiteral("all"), true } })));
	QCOMPARE(compact(script.steps.at(4)), compact(stepOf("remove-template", text("template", "scans/old.png"))));

	// A new map has no file until it is saved.
	auto const fresh = [this](const QByteArray& commands) {
		return Cli::readXmlScript("<OcadScript><File.New><File>sets\\forest.foom</File><MapScale>10000</MapScale></File.New>" + commands + "</OcadScript>", QDir(dir.path()));
	};
	script = fresh("<Map.ChangeScale><NewScale>15000</NewScale></Map.ChangeScale><File.SaveAs><File>new.foom</File></File.SaveAs><File.Save/>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(script.steps.size(), 4);
	QCOMPARE(compact(script.steps.at(0)), compact(stepOf("open", text("path", "sets/forest.foom"))));
	QVERIFY(names(script.warnings.at(0), "MapScale"));
	QCOMPARE(compact(script.steps.at(2)), compact(stepOf("save-as", { { QStringLiteral("path"), QStringLiteral("new.foom") }, { QStringLiteral("current"), true } })));
	QCOMPARE(compact(script.steps.at(3)), compact(stepOf("save-as", text("path", "new.foom"))));
	QVERIFY_EXCEPTION_THROWN(fresh("<File.Save/>"), Cli::JobError);

	// Imports
	script = read("<File.Import.Dxf><Directory>drawings\\</Directory><NewOffset>false</NewOffset><Angle>0</Angle></File.Import.Dxf>"
	              "<File.Import.GeoPackage><GpkgFilename>data\\base.gpkg</GpkgFilename><TableName>roads</TableName><CrtFilename>tables\\base.crt</CrtFilename></File.Import.GeoPackage>"
	              "<File.MultipleFileImport><Directory>shapes</Directory><SearchPattern>s*.shp</SearchPattern><CoordinateSystem>1000</CoordinateSystem>"
	              "<ExtentMinimumEasting>500000</ExtentMinimumEasting><ExtentMaximumEasting>501000</ExtentMaximumEasting>"
	              "<ExtentMinimumNorthing>4999000</ExtentMinimumNorthing><ExtentMaximumNorthing>5000000</ExtentMaximumNorthing></File.MultipleFileImport>"
	              "<File.MultipleFileImport><Directory>shapes</Directory><NewOffset>true</NewOffset><LayerField>KIND</LayerField></File.MultipleFileImport>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(script.steps.size(), 7);
	QCOMPARE(compact(script.steps.at(1)), compact(stepOf("import", { { QStringLiteral("path"), absolute("drawings/a.dxf") } })));
	QCOMPARE(compact(script.steps.at(2)), compact(stepOf("import", { { QStringLiteral("path"), absolute("drawings/b.dxf") } })));
	QVERIFY(script.warnings.at(1).isEmpty());
	QCOMPARE(compact(script.steps.at(3)), compact(stepOf("import", {
	    { QStringLiteral("path"), QStringLiteral("data/base.gpkg") },
	    { QStringLiteral("layer"), QStringLiteral("roads") },
	    { QStringLiteral("crt"), QStringLiteral("tables/base.crt") },
	})));
	QCOMPARE(compact(script.steps.at(4)), compact(stepOf("import", {
	    { QStringLiteral("path"), absolute("shapes/streets.shp") },
	    { QStringLiteral("clip"), QJsonArray{ 500000, 4999000, 501000, 5000000 } },
	})));
	QVERIFY(script.warnings.at(4).isEmpty());
	QCOMPARE(compact(script.steps.at(5)), compact(stepOf("import", { { QStringLiteral("path"), absolute("shapes/rivers.shp") } })));
	QCOMPARE(compact(script.steps.at(6)), compact(stepOf("import", { { QStringLiteral("path"), absolute("shapes/streets.shp") } })));
	QCOMPARE(script.warnings.at(5).size(), 2);
	QVERIFY(names(script.warnings.at(5), "NewOffset"));
	QVERIFY(names(script.warnings.at(5), "LayerField"));

	// Read, and no step
	script = read("<View.Mode>draftMode</View.Mode><View.EntireMap><Enabled>true</Enabled></View.EntireMap>"
	              "<View.MoveTo><X>10</X><Y>20</Y></View.MoveTo><View.Zoom>4</View.Zoom>"
	              "<BackgroundMap.Visible>a.png</BackgroundMap.Visible><BackgroundMap.Reload>all</BackgroundMap.Reload>"
	              "<Map.OptimizeRepair><Enabled>false</Enabled></Map.OptimizeRepair>");
	QVERIFY(script.unsupported.empty());
	QCOMPARE(script.commands, 8);
	QCOMPARE(script.steps.size(), 1);
	QCOMPARE(int(script.notes.size()), 7);

	// What cannot run
	const struct { const char* command; const char* name; const char* reason; } refused[] = {
	    { "<BackgroundMap.Hide>a.png</BackgroundMap.Hide>", "BackgroundMap.Hide", "" },
	    { "<Map.OptimizeRepair><Enabled>true</Enabled></Map.OptimizeRepair>", "Map.OptimizeRepair", "" },
	    { "<Map.ScaleAndCoordinateSystem><MapScale>10000</MapScale><Easting>600000</Easting></Map.ScaleAndCoordinateSystem>", "Map.ScaleAndCoordinateSystem", "" },
	    { "<Map.Transform.ChangeCoordinateSystem><CoordinateSystem>2</CoordinateSystem></Map.Transform.ChangeCoordinateSystem>", "Map.Transform.ChangeCoordinateSystem", "" },
	    { "<Map.LoadSymbolTreeFrom><FileName>a.foom</FileName></Map.LoadSymbolTreeFrom>", "Map.LoadSymbolTreeFrom", "" },
	    { "<Map.DeleteObjectsBySymbol><SymbolNumber>ObjectsWithoutSymbol</SymbolNumber></Map.DeleteObjectsBySymbol>", "Map.DeleteObjectsBySymbol", "SymbolNumber" },
	    { "<Map.ExportObjectsBySymbol><File>a.foom</File></Map.ExportObjectsBySymbol>", "Map.ExportObjectsBySymbol", "SymbolNumber" },
	    { "<Object.ChangeVertexTypesTo><Type>DashVertex</Type></Object.ChangeVertexTypesTo>", "Object.ChangeVertexTypesTo", "" },
	    { "<Object.Fill><SymbolNumber>1.000</SymbolNumber></Object.Fill>", "Object.Fill", "" },
	    { "<Object.MergeObjectsBySymbol><SymbolNumber>1.000</SymbolNumber></Object.MergeObjectsBySymbol>", "Object.MergeObjectsBySymbol", "" },
	    { "<Object.ChangeSymbol><FromImportedLayer>roads</FromImportedLayer><ToSymbolNumber>1.000</ToSymbolNumber></Object.ChangeSymbol>", "Object.ChangeSymbol", "FromImportedLayer" },
	    { "<Symbol.SymbolStatusManager><FileName>a.xml</FileName></Symbol.SymbolStatusManager>", "Symbol.SymbolStatusManager", "" },
	    { "<Symbol.ChangeStatus><SymbolNumber status=\"gone\">1.000</SymbolNumber></Symbol.ChangeStatus>", "Symbol.ChangeStatus", "SymbolNumber" },
	    { "<Database.Dataset.New><DatasetName>a</DatasetName></Database.Dataset.New>", "Database.Dataset.New", "" },
	    { "<File.CreateThematicMap><MapTitle>a</MapTitle></File.CreateThematicMap>", "File.CreateThematicMap", "" },
	    { "<File.Print.Copies>2</File.Print.Copies>", "File.Print.Copies", "" },
	    { "<Map.Frobnicate/>", "Map.Frobnicate", "unknown command" },
	    { "<Map.ChangeScale><NewScale>15000</NewScale><Sharpen>true</Sharpen></Map.ChangeScale>", "Map.ChangeScale", "Sharpen" },
	    { "<Map.ChangeScale><NewScale>large</NewScale></Map.ChangeScale>", "Map.ChangeScale", "NewScale" },
	    { "<BackgroundMap.Open><Visible>true</Visible></BackgroundMap.Open>", "BackgroundMap.Open", "FileName" },
	    { "<File.Import.Dxf><Directory>shapes</Directory></File.Import.Dxf>", "File.Import.Dxf", "Directory" },
	};
	for (auto const& entry : refused)
	{
		script = read(entry.command);
		QVERIFY2(script.steps.size() == 1, entry.command);
		QVERIFY2(script.unsupported.size() == 1, entry.command);
		QCOMPARE(script.unsupported.front().command, QString::fromLatin1(entry.name));
		QCOMPARE(script.unsupported.front().line, 4);
		QVERIFY2(!script.unsupported.front().reason.isEmpty(), entry.command);
		QVERIFY2(script.unsupported.front().reason.startsWith(QLatin1String(entry.reason)), qPrintable(script.unsupported.front().reason));
	}

	// A command on the map while none is open
	QVERIFY_EXCEPTION_THROWN(Cli::readXmlScript("<OcadScript><Map.ChangeScale><NewScale>15000</NewScale></Map.ChangeScale></OcadScript>", QDir(dir.path())), Cli::JobError);
	QVERIFY_EXCEPTION_THROWN(Cli::readXmlScript("<OcadScript><File.Open><File>map.foom</File></File.Open><File.Close/>"
	                                            "<File.Export><File>a.pdf</File><Format>PDF</Format></File.Export></OcadScript>", QDir(dir.path())), Cli::JobError);
}


/// Accept (19), 3
void XmlScriptTest::guessedNames()
{
	auto const script = Cli::readXmlScript(
	    "<OcadScript>"
	    "<FileOpen><FileName>map.foom</FileName></FileOpen>"
	    "<MapChangeScale><Scale>15000</Scale></MapChangeScale>"
	    "<Import><FileName>roads.dxf</FileName><CrtFile>roads.crt</CrtFile></Import>"
	    "<BackgroundMapOpen><FileName>a.png</FileName></BackgroundMapOpen>"
	    "<BackgroundMapRemove><FileName>a.png</FileName></BackgroundMapRemove>"
	    "<ExportPdf><FileName>a.pdf</FileName><Scale>10000</Scale></ExportPdf>"
	    "<ExportPng><FileName>a.png</FileName><Resolution>100</Resolution></ExportPng>"
	    "<ExportRaster><FileName>a.tif</FileName></ExportRaster>"
	    "<ExportGif><FileName>a.gif</FileName></ExportGif>"
	    "<FileSaveAs><FileName>out.foom</FileName></FileSaveAs>"
	    "</OcadScript>", QDir(dir.path()));
	QCOMPARE(script.commands, 10);
	auto const text = [](const char* name, const char* value) {
		return QJsonObject{ { QString::fromLatin1(name), QString::fromLatin1(value) } };
	};
	QList<QJsonObject> const expected = {
	    stepOf("open", text("path", "map.foom")),
	    stepOf("change-scale", { { QStringLiteral("scale"), 15000 } }),
	    stepOf("import", { { QStringLiteral("path"), QStringLiteral("roads.dxf") }, { QStringLiteral("crt"), QStringLiteral("roads.crt") } }),
	    stepOf("add-template", text("path", "a.png")),
	    stepOf("remove-template", text("template", "a.png")),
	    stepOf("export", { { QStringLiteral("path"), QStringLiteral("a.pdf") }, { QStringLiteral("format"), QStringLiteral("pdf") }, { QStringLiteral("scale"), 10000 } }),
	    stepOf("export", { { QStringLiteral("path"), QStringLiteral("a.png") }, { QStringLiteral("format"), QStringLiteral("png") }, { QStringLiteral("dpi"), 100 } }),
	    stepOf("export", text("path", "a.tif")),
	    stepOf("save-as", text("path", "out.foom")),
	};
	QCOMPARE(script.steps.size(), expected.size());
	for (int i = 0; i < expected.size(); ++i)
		QCOMPARE(compact(script.steps.at(i)), compact(expected.at(i)));
	QCOMPARE(int(script.unsupported.size()), 1);
	QCOMPARE(script.unsupported.front().command, QStringLiteral("ExportGif"));
}


/// Accept (19), 4
void XmlScriptTest::run()
{
	QByteArray const part =
	    "<PartOfMap><Enabled>true</Enabled><Coordinates>mm</Coordinates><L>-5</L><R>25</R><B>-15</B><T>5</T></PartOfMap>";
	auto const result = runScript("run.xml",
	    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	    "<!-- the commands of the groups, on a small map -->\n"
	    "<OcadScript>\n"
	    "<File.Open><File>map.foom</File></File.Open>\n"
	    "<View.EntireMap><Enabled>true</Enabled></View.EntireMap>\n"
	    "<Object.ChangeSymbol><FromSymbolNumber>1.000</FromSymbolNumber><ToSymbolNumber>2.000</ToSymbolNumber></Object.ChangeSymbol>\n"
	    "<Map.ExportObjectsBySymbol><File>two.foom</File><SymbolNumber>2.000</SymbolNumber></Map.ExportObjectsBySymbol>\n"
	    "<Symbol.ChangeStatus><SymbolNumber status=\"hidden\">2.000</SymbolNumber></Symbol.ChangeStatus>\n"
	    "<File.Export><File>hidden.png</File><Format>PNG</Format><Resolution>100</Resolution>" + part + "</File.Export>\n"
	    "<Symbol.ChangeStatus><SymbolNumber status=\"visible\">2.000</SymbolNumber></Symbol.ChangeStatus>\n"
	    "<File.Export><File>shown.png</File><Format>PNG</Format><Resolution>100</Resolution>" + part + "</File.Export>\n"
	    "<File.Export><File>part.png</File><Format>PNG</Format><Resolution>254</Resolution>"
	    "<PartOfMap><Coordinates>m</Coordinates><L>500000</L><R>500200</R><B>4999900</B><T>5000000</T></PartOfMap></File.Export>\n"
	    "<File.Export><File>map.svg</File><Format>SVG</Format>" + part + "</File.Export>\n"
	    "<File.Export><File>map.pdf</File><Format>PDF</Format>" + part + "</File.Export>\n"
	    "<Map.DeleteObjectsBySymbol><SymbolNumber>2.000</SymbolNumber></Map.DeleteObjectsBySymbol>\n"
	    "<Map.ChangeScale><NewScale>15000</NewScale></Map.ChangeScale>\n"
	    "<BackgroundMap.Open><FileName>a.png</FileName></BackgroundMap.Open>\n"
	    "<BackgroundMap.Remove>all</BackgroundMap.Remove>\n"
	    "<File.SaveAs><File>out.foom</File></File.SaveAs>\n"
	    "<File.Close><Enabled>true</Enabled></File.Close>\n"
	    "</OcadScript>\n");
	QVERIFY2(result.exit_code == 0, QByteArray(result.err + result.out).constData());
	auto const report = result.lines().front();
	QVERIFY(report.value(QLatin1String("unsupported")).toArray().isEmpty());
	QCOMPARE(report.value(QLatin1String("commands")).toInt(), 17);
	QCOMPARE(report.value(QLatin1String("steps")).toInt(), 15);
	QCOMPARE(result.logOf("change-symbol").value(QLatin1String("objects")).toInt(), 2);
	QCOMPARE(result.logOf("delete-objects").value(QLatin1String("objects")).toInt(), 3);
	QCOMPARE(result.logOf("export-objects").value(QLatin1String("objects")).toInt(), 3);
	QCOMPARE(result.logOf("add-template").value(QLatin1String("templates")).toInt(), 1);
	QCOMPARE(result.logOf("remove-template").value(QLatin1String("removed")).toInt(), 1);

	auto const two = load("two.foom");
	QVERIFY(two);
	QCOMPARE(two->getNumObjects(), 3);
	QVERIFY(symbolOf(*two, "2"));
	QCOMPARE(objectsOf(*two, symbolOf(*two, "2")), 3);

	QImage const hidden(file("hidden.png"));
	QImage const shown(file("shown.png"));
	QVERIFY(!hidden.isNull() && !shown.isNull());
	QCOMPARE(hidden.size(), shown.size());
	QCOMPARE(darkPixels(hidden), 0);
	QVERIFY(darkPixels(shown) > 50);

	QImage const part_image(file("part.png"));
	QCOMPARE(part_image.width(), 200);
	QCOMPARE(part_image.height(), 100);
	QVERIFY(darkPixels(part_image) > 50);

	QFile svg(file("map.svg"));
	QVERIFY(svg.open(QIODevice::ReadOnly));
	auto const svg_text = svg.readAll();
	QVERIFY(svg_text.contains("<svg"));
	QVERIFY(svg_text.contains("<path"));

	QFile pdf(file("map.pdf"));
	QVERIFY(pdf.open(QIODevice::ReadOnly));
	QVERIFY(pdf.read(5) == "%PDF-");

	auto const out = load("out.foom");
	QVERIFY(out);
	QCOMPARE(int(out->getScaleDenominator()), 15000);
	QCOMPARE(out->getNumObjects(), 1);
	QCOMPARE(objectsOf(*out, symbolOf(*out, "3")), 1);
	QCOMPARE(out->getNumTemplates(), 0);
	QVERIFY(symbolOf(*out, "2"));
	QVERIFY(!symbolOf(*out, "2")->isHidden());
	QVERIFY(!symbolOf(*out, "2")->isProtected());
}


/// Accept (19), 5
void XmlScriptTest::newSteps()
{
	auto const text = [](const char* name, const char* value) {
		return QJsonObject{ { QString::fromLatin1(name), QString::fromLatin1(value) } };
	};

	// Malformed
	QList<QJsonObject> const malformed = {
	    stepOf("change-symbol", text("from", "1")),
	    stepOf("symbol-state", { { QStringLiteral("symbol"), 1 }, { QStringLiteral("state"), QStringLiteral("gone") } }),
	    stepOf("symbol-state", text("state", "hidden")),
	    stepOf("delete-objects", { { QStringLiteral("symbol"), 1 }, { QStringLiteral("group"), QStringLiteral("Roads") } }),
	    stepOf("delete-objects"),
	    stepOf("export-objects", { { QStringLiteral("symbol"), 1 } }),
	    stepOf("export", { { QStringLiteral("path"), QStringLiteral("a.svg") }, { QStringLiteral("dpi"), 300 } }),
	    stepOf("export", { { QStringLiteral("path"), QStringLiteral("a.png") }, { QStringLiteral("extent"), QJsonObject{ { QStringLiteral("box"), QJsonArray{ 0, 0, 1, 1 } } } } }),
	    stepOf("export", { { QStringLiteral("path"), QStringLiteral("a.png") }, { QStringLiteral("extent"), QJsonObject{ { QStringLiteral("projected"), QJsonArray{ 0, 0, 1 } } } } }),
	    stepOf("remove-template", { { QStringLiteral("template"), 1 }, { QStringLiteral("all"), true } }),
	    stepOf("remove-template", { { QStringLiteral("all"), false } }),
	};
	for (auto const& step : malformed)
	{
		auto const result = runJob("malformed.json", { step });
		QVERIFY2(result.exit_code == 2, qPrintable(compact(step)));
		QVERIFY(!QFileInfo::exists(file("out.foom")));
	}

	// Steps which fail, and change nothing
	QList<QJsonObject> const failing = {
	    stepOf("delete-objects", { { QStringLiteral("symbol"), QJsonArray{ 1, 9 } } }),
	    stepOf("delete-objects", text("group", "Roads")),
	    stepOf("change-symbol", { { QStringLiteral("from"), 1 }, { QStringLiteral("to"), 3 } }),
	    stepOf("export-objects", { { QStringLiteral("path"), QStringLiteral("none.foom") }, { QStringLiteral("symbol"), 9 } }),
	    stepOf("symbol-state", { { QStringLiteral("symbol"), QStringLiteral("9") }, { QStringLiteral("state"), QStringLiteral("hidden") } }),
	};
	for (auto const& step : failing)
	{
		QList<QJsonObject> const steps = { stepOf("save-as", text("path", "before.foom")), step };
		auto const result = runJob("failing.json", steps);
		QVERIFY2(result.exit_code == 1, qPrintable(compact(step)));
		auto const before = load("before.foom");
		QVERIFY(before);
		QCOMPARE(before->getNumObjects(), 4);
		QCOMPARE(objectsOf(*before, symbolOf(*before, "1")), 2);
		QVERIFY(!QFileInfo::exists(file("none.foom")));
	}

	// The states of symbols, and a symbol named as an OCD file names it
	auto result = runJob("states.json", {
	    stepOf("symbol-state", { { QStringLiteral("symbol"), QJsonArray{ 1, QStringLiteral("2.0") } }, { QStringLiteral("state"), QStringLiteral("protected") } }),
	    stepOf("symbol-state", { { QStringLiteral("symbol"), 3 }, { QStringLiteral("state"), QStringLiteral("hidden") } }),
	    stepOf("delete-objects", { { QStringLiteral("symbol"), QStringLiteral("1.0") } }),
	    stepOf("remove-template", { { QStringLiteral("all"), true } }),
	});
	QVERIFY2(result.exit_code == 0, QByteArray(result.err + result.out).constData());
	QCOMPARE(result.logOf("symbol-state").value(QLatin1String("symbols")).toInt(), 2);
	QCOMPARE(result.logOf("delete-objects").value(QLatin1String("objects")).toInt(), 2);
	QCOMPARE(result.logOf("remove-template").value(QLatin1String("removed")).toInt(), 0);
	auto const out = load("out.foom");
	QVERIFY(out);
	QCOMPARE(out->getNumObjects(), 2);
	for (auto const* number : { "1", "2" })
	{
		QVERIFY(symbolOf(*out, number)->isProtected());
		QVERIFY(!symbolOf(*out, number)->isHidden());
	}
	QVERIFY(symbolOf(*out, "3")->isHidden());
	QVERIFY(!symbolOf(*out, "3")->isProtected());
}


QTEST_MAIN(XmlScriptTest)
#include "xml_script_t.moc"  // IWYU pragma: keep
