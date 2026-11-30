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


#include <vector>

#include <QtGlobal>
#include <QtTest>
#include <QAction>
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QGeoPositionInfoSource>
#include <QHostAddress>
#include <QObject>
#include <QProcess>
#include <QSet>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStaticPlugin>
#include <QPoint>
#include <QStatusBar>
#include <QStatusTipEvent>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QVariant>

#include "global.h"
#include "settings.h"
#include "test_config.h"
#include "core/georeferencing.h"
#include "core/latlon.h"
#include "core/map.h"
#include "core/map_color.h"
#include "core/map_view.h"
#include "core/symbols/line_symbol.h"
#include "gui/main_window.h"
#include "gui/map/map_editor.h"
#include "gui/map/map_widget.h"
#include "gui/widgets/symbol_widget.h"
#include "gui/widgets/toast.h"
#include "sensors/gps_display.h"
#include "sensors/nmea_position_plugin.h"
#include "sensors/nmea_source_settings.h"
#include "sensors/position_source_status.h"
#include "sensors/powershell_position_source.h"

Q_IMPORT_PLUGIN(NmeaPositionPlugin)

using namespace OpenOrienteering;


namespace {

QString sourceName()
{
	return QStringLiteral("NMEA (OpenOrienteering)");
}

/// Returns the sentence with its checksum and line end for the text between $ and *.
QByteArray sentence(const QByteArray& body)
{
	int checksum = 0;
	for (auto c : body)
		checksum ^= c;
	return QByteArray("$") + body + QByteArray("*") + QByteArray::number(checksum, 16).rightJustified(2, '0').toUpper() + QByteArray("\r\n");
}

QByteArray rmc(const char* time)
{
	return sentence(QByteArray("GPRMC,") + time + ",A,5000.00000,N,10500.00000,W,0.0,,281126,,,A");
}

/// A GGA with a differential fix of nine satellites.
QByteArray gga(const char* time)
{
	return sentence(QByteArray("GPGGA,") + time + ",5000.00000,N,10500.00000,W,2,09,0.9,362.4,M,47.0,M,,");
}

/// What a receiver sends while it has no fix.
QByteArray noFix(const char* time)
{
	return sentence(QByteArray("GPRMC,") + time + ",V,,,,,,,281126,,,N")
	       + sentence(QByteArray("GPGGA,") + time + ",,,,,0,00,99.9,,M,,M,,");
}

/// A server on this computer which plays the receiver.
struct Receiver
{
	QTcpServer server;
	QTcpSocket* client = nullptr;

	bool listen(quint16 port = 0)
	{
		return server.listen(QHostAddress::LocalHost, port);
	}

	QString address() const
	{
		return QStringLiteral("127.0.0.1:%1").arg(server.serverPort());
	}

	/// Takes the connection of the source, if there is one.
	bool accept()
	{
		if (!server.hasPendingConnections())
			return false;
		client = server.nextPendingConnection();
		return client != nullptr;
	}

	void send(const QByteArray& data)
	{
		client->write(data);
		client->flush();
	}

	void drop()
	{
		client->abort();
		client->deleteLater();
		client = nullptr;
	}
};

void setGeoreferencing(Map& map)
{
	Georeferencing georef;
	georef.setScaleDenominator(10000);
	georef.setProjectedCRS(QStringLiteral("UTM 13"), QStringLiteral("+proj=utm +zone=13 +datum=WGS84"));
	georef.setGeographicRefPoint(LatLon(50.0, -105.0));
	map.setGeoreferencing(georef);
}

/// The line which the helper process of the simulated source of Windows writes.
QString& simulatedLine()
{
	static QString line;
	return line;
}

QGeoPositionInfoSource::Error lineSetup(QProcess& process, QByteArray& /* unused */, QByteArray& /* unused */)
{
#if defined(Q_OS_WIN)
	process.setProgram(QStandardPaths::findExecutable(QStringLiteral("cmd")));
	process.setArguments({QStringLiteral("/C"), QStringLiteral("echo"), simulatedLine()});
#else
	process.setProgram(QStringLiteral("/bin/echo"));
	process.setArguments({simulatedLine()});
#endif
	return QGeoPositionInfoSource::NoError;
}

QGeoPositionInfoSource::Error fileSetup(QProcess& process, QByteArray& /* unused */, QByteArray& /* unused */)
{
	auto const test_file = QFileInfo(QDir(QString::fromUtf8(MAPPER_TEST_SOURCE_DIR)).absoluteFilePath(QStringLiteral("data/sensors/powershell_position.txt")));
	if (!test_file.exists())
		return QGeoPositionInfoSource::UnknownSourceError;
#if defined(Q_OS_WIN)
	process.setProgram(QStandardPaths::findExecutable(QStringLiteral("cmd")));
	process.setArguments({QStringLiteral("/C"), QStringLiteral("type"), QDir::toNativeSeparators(test_file.absoluteFilePath())});
#else
	process.setProgram(QStringLiteral("/bin/cat"));
	process.setArguments({test_file.absoluteFilePath()});
#endif
	return QGeoPositionInfoSource::NoError;
}

QGeoPositionInfoSource::Error missingHelperSetup(QProcess& process, QByteArray& /* unused */, QByteArray& /* unused */)
{
	process.setProgram(QStringLiteral("no-such-position-helper"));
	return QGeoPositionInfoSource::NoError;
}

QGeoPositionInfoSource::Error failingSetup(QProcess& /* unused */, QByteArray& /* unused */, QByteArray& /* unused */)
{
	return QGeoPositionInfoSource::UnknownSourceError;
}

/// Records what a source reports of itself, at every change.
struct StatusRecorder : public QObject
{
	std::vector<PositionSourceStatus> seen;

	explicit StatusRecorder(QObject* source)
	{
		source->installEventFilter(this);
	}

	bool eventFilter(QObject* watched, QEvent* event) override
	{
		if (event->type() == QEvent::DynamicPropertyChange
		    && static_cast<QDynamicPropertyChangeEvent*>(event)->propertyName() == PositionSourceStatus::propertyName())
			seen.push_back(PositionSourceStatus::of(watched));
		return false;
	}

	bool saw(PositionSourceStatus::Reason reason) const
	{
		for (auto const& status : seen)
		{
			if (status.reason == reason)
				return true;
		}
		return false;
	}
};

}  // namespace



/**
 * @test Tests that the user is told why no position comes.
 *
 * The location service of the computer is not asked: the source of Windows
 * reads what a stand-in for its helper process writes, and the receiver of
 * the NMEA source is a server of the test.
 *
 * the design notes, "The reason why no position comes".
 */
class GnssStatusTest : public QObject
{
Q_OBJECT
private slots:
	void initTestCase();
	void statusPropertyTest();
	void statusTextTest();
	void windowsSourceTest_data();
	void windowsSourceTest();
	void windowsSourcePositionTest();
	void windowsSourceFailureTest();
	void displayTest();
	void displayRefusedTest();
	void displayWithoutSourceTest();
	void editorTest();
	void mobileTest();

private:
	QTemporaryDir settings_dir;
};


void GnssStatusTest::initTestCase()
{
	QVERIFY(settings_dir.isValid());
	// The settings of this test go to a file in a temporary folder.
	QCoreApplication::setOrganizationName(QStringLiteral("OpenOrienteering.org"));
	QCoreApplication::setApplicationName(QString::fromLatin1(metaObject()->className()));
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings_dir.path());

	Q_INIT_RESOURCE(resources);
	doStaticInitializations();

	QVERIFY(QGeoPositionInfoSource::availableSources().contains(sourceName()));
}


/// Accept (1)
void GnssStatusTest::statusPropertyTest()
{
	QObject source;
	QCOMPARE(int(PositionSourceStatus::of(&source).reason), int(PositionSourceStatus::None));
	QCOMPARE(int(PositionSourceStatus::of(nullptr).reason), int(PositionSourceStatus::None));

	StatusRecorder recorder(&source);
	PositionSourceStatus status;
	status.reason = PositionSourceStatus::NotConnected;
	status.detail = QStringLiteral("receiver:5017");
	status.publish(&source);
	QVERIFY(PositionSourceStatus::of(&source) == status);
	QCOMPARE(int(recorder.seen.size()), 1);
	// The same status again is no change.
	status.publish(&source);
	QCOMPARE(int(recorder.seen.size()), 1);
	status.detail = QStringLiteral("receiver:5018");
	status.publish(&source);
	QCOMPARE(int(recorder.seen.size()), 2);
	PositionSourceStatus{}.publish(&source);
	QCOMPARE(int(recorder.seen.size()), 3);
	QCOMPARE(int(PositionSourceStatus::of(&source).reason), int(PositionSourceStatus::None));
}


/// Accept (2)
void GnssStatusTest::statusTextTest()
{
	QVERIFY(GPSDisplay::statusText({}).isEmpty());

	QSet<QString> sentences;
	for (auto reason : { PositionSourceStatus::Starting, PositionSourceStatus::NoPositionYet, PositionSourceStatus::ServiceOff,
	                     PositionSourceStatus::AccessDenied, PositionSourceStatus::SourceFailed, PositionSourceStatus::NotConnected,
	                     PositionSourceStatus::PortNotOpened, PositionSourceStatus::NoFix })
	{
		PositionSourceStatus status;
		status.reason = reason;
		auto const plain = GPSDisplay::statusText(status);
		QVERIFY2(!plain.isEmpty(), QByteArray::number(int(reason)));
		QVERIFY2(plain.endsWith(QLatin1Char('.')), qPrintable(plain));
		QVERIFY2(!plain.contains(QLatin1Char('%')), qPrintable(plain));
		QVERIFY2(!sentences.contains(plain), qPrintable(plain));
		sentences.insert(plain);
	}
	QCOMPARE(sentences.size(), 8);

	QCOMPARE(GPSDisplay::statusText({ PositionSourceStatus::ServiceOff, {} }),
	         QStringLiteral("The location service is turned off. Turn it on in the location settings of the system."));
	QCOMPARE(GPSDisplay::statusText({ PositionSourceStatus::AccessDenied, {} }),
	         QStringLiteral("The system does not allow this program to use the location. Allow it in the location settings of the system."));
	QCOMPARE(GPSDisplay::statusText({ PositionSourceStatus::NoPositionYet, {} }),
	         QStringLiteral("The location service has no position yet."));
	QCOMPARE(GPSDisplay::statusText({ PositionSourceStatus::NoFix, {} }),
	         QStringLiteral("The receiver has no fix."));
	// A sentence names what the source names.
	QCOMPARE(GPSDisplay::statusText({ PositionSourceStatus::NotConnected, QStringLiteral("receiver:5017 (Connection refused)") }),
	         QStringLiteral("There is no connection to the network receiver receiver:5017 (Connection refused)."));
	QCOMPARE(GPSDisplay::statusText({ PositionSourceStatus::PortNotOpened, QStringLiteral("COM7 (Access is denied.)") }),
	         QStringLiteral("The serial port COM7 (Access is denied.) cannot be opened."));
	QCOMPARE(GPSDisplay::statusText({ PositionSourceStatus::SourceFailed, QStringLiteral("The helper process could not be started.") }),
	         QStringLiteral("The position source does not work: The helper process could not be started."));
}


/// Accept (3)
void GnssStatusTest::windowsSourceTest_data()
{
	QTest::addColumn<QString>("line");
	QTest::addColumn<int>("reason_at_error");
	QTest::addColumn<int>("reason_at_end");

	// The helper process of the test ends after its line. A reason which
	// will not go away by itself outlasts the process.
	QTest::newRow("no position yet")
	        << QStringLiteral("Status;NoData")
	        << int(PositionSourceStatus::NoPositionYet) << int(PositionSourceStatus::None);
	QTest::newRow("location turned off")
	        << QStringLiteral("Status;Disabled")
	        << int(PositionSourceStatus::ServiceOff) << int(PositionSourceStatus::ServiceOff);
	QTest::newRow("access denied")
	        << QStringLiteral("Permission;Denied")
	        << int(PositionSourceStatus::AccessDenied) << int(PositionSourceStatus::AccessDenied);
	QTest::newRow("unknown status")
	        << QStringLiteral("Status;Nonsense")
	        << int(PositionSourceStatus::SourceFailed) << int(PositionSourceStatus::SourceFailed);
	QTest::newRow("unreadable position")
	        << QStringLiteral("Position;yesterday;north;east;up;near;far")
	        << int(PositionSourceStatus::SourceFailed) << int(PositionSourceStatus::SourceFailed);
}

void GnssStatusTest::windowsSourceTest()
{
	QFETCH(QString, line);
	QFETCH(int, reason_at_error);
	QFETCH(int, reason_at_end);

	simulatedLine() = line;
	PowershellPositionSource source(lineSetup);
	QCOMPARE(int(PositionSourceStatus::of(&source).reason), int(PositionSourceStatus::None));

	std::vector<int> reasons_at_error;
	connect(&source, QOverload<QGeoPositionInfoSource::Error>::of(&QGeoPositionInfoSource::error), &source, [&source, &reasons_at_error]() {
		reasons_at_error.push_back(int(PositionSourceStatus::of(&source).reason));
	});

	source.startUpdates();
	// Until the helper process has reported, the source is starting.
	QCOMPARE(int(PositionSourceStatus::of(&source).reason), int(PositionSourceStatus::Starting));
	QTRY_VERIFY(!reasons_at_error.empty());
	// The reason is there when the error is reported, for those who ask then.
	QCOMPARE(reasons_at_error.front(), reason_at_error);
	QTRY_COMPARE(int(PositionSourceStatus::of(&source).reason), reason_at_end);
	if (reason_at_end == int(PositionSourceStatus::SourceFailed))
		QVERIFY(!PositionSourceStatus::of(&source).detail.isEmpty());
	else
		QVERIFY(PositionSourceStatus::of(&source).detail.isEmpty());
}

void GnssStatusTest::windowsSourcePositionTest()
{
	// A position: nothing stands in the way any more.
	PowershellPositionSource source(fileSetup);
	QCOMPARE(int(source.error()), int(QGeoPositionInfoSource::NoError));
	StatusRecorder recorder(&source);
	QSignalSpy position_spy(&source, &QGeoPositionInfoSource::positionUpdated);
	source.startUpdates();
	QVERIFY(recorder.saw(PositionSourceStatus::Starting));
	QVERIFY(position_spy.wait());
	QCOMPARE(int(PositionSourceStatus::of(&source).reason), int(PositionSourceStatus::None));
	source.stopUpdates();
}

void GnssStatusTest::windowsSourceFailureTest()
{
	{
		// The script or the program of the helper process is not found.
		PowershellPositionSource source(failingSetup);
		auto const status = PositionSourceStatus::of(&source);
		QCOMPARE(int(status.reason), int(PositionSourceStatus::SourceFailed));
		QVERIFY(!status.detail.isEmpty());
	}
#if defined(Q_OS_WIN)
	{
		// Elsewhere, QProcess learns later that a program is missing.
		PowershellPositionSource source(missingHelperSetup);
		source.startUpdates();
		auto const status = PositionSourceStatus::of(&source);
		QCOMPARE(int(status.reason), int(PositionSourceStatus::SourceFailed));
		QVERIFY2(status.detail.startsWith(QLatin1String("The helper process could not be started")), qPrintable(status.detail));
		// The detail is one sentence: what the helper process wrote is for the log.
		QVERIFY(!status.detail.contains(QLatin1String("Error output")));
	}
#endif
}


/// Accept (4)
void GnssStatusTest::displayTest()
{
	Receiver receiver;
	QVERIFY(receiver.listen());

	Map map;
	setGeoreferencing(map);
	Settings::getInstance().setPositionSource(sourceName());
	NmeaSourceSettings nmea;
	nmea.tcp = receiver.address();
	nmea.save();

	MapView view(&map);
	MapWidget widget(false, false);
	widget.setMapView(&view);
	widget.resize(200, 200);

	GPSDisplay display(&widget, map.getGeoreferencing());
	auto* source = display.findChild<QGeoPositionInfoSource*>();
	QVERIFY(source);
	QStringList reasons;
	connect(&display, &GPSDisplay::unavailableReasonChanged, this, [&reasons](const QString& reason) { reasons.push_back(reason); });
	auto const message = QStringLiteral("No position.");

	// Before the updates are started nobody waits for a position, whatever the source says.
	QVERIFY(display.unavailableReason().isEmpty());
	PositionSourceStatus{ PositionSourceStatus::ServiceOff, {} }.publish(source);
	QVERIFY(display.unavailableReason().isEmpty());
	PositionSourceStatus{}.publish(source);
	QVERIFY(reasons.isEmpty());
	QCOMPARE(display.withUnavailableReason(message), message);

	display.startUpdates();
	QTRY_VERIFY(receiver.server.hasPendingConnections());
	QVERIFY(receiver.accept());
	QVERIFY(display.unavailableReason().isEmpty());

	// The receiver says that it has no fix.
	auto const no_fix = QStringLiteral("The receiver has no fix.");
	receiver.send(noFix("101500.00"));
	QTRY_COMPARE(display.unavailableReason(), no_fix);
	QCOMPARE(reasons, QStringList{ no_fix });
	QVERIFY(!display.hasValidPosition());
	QCOMPARE(display.withUnavailableReason(message), QStringLiteral("No position. The receiver has no fix."));

	// A position: the reason is gone.
	receiver.send(rmc("101501.00") + gga("101501.00"));
	QTRY_VERIFY(display.hasValidPosition());
	QVERIFY(display.unavailableReason().isEmpty());
	QCOMPARE(reasons, (QStringList{ no_fix, QString{} }));

	// Whatever a source reports of itself is told at once, and taken back at once.
	PositionSourceStatus{ PositionSourceStatus::ServiceOff, {} }.publish(source);
	QCOMPARE(display.unavailableReason(), GPSDisplay::statusText({ PositionSourceStatus::ServiceOff, {} }));
	PositionSourceStatus{ PositionSourceStatus::AccessDenied, {} }.publish(source);
	QCOMPARE(display.unavailableReason(), GPSDisplay::statusText({ PositionSourceStatus::AccessDenied, {} }));
	PositionSourceStatus{}.publish(source);
	QVERIFY(display.unavailableReason().isEmpty());
	QCOMPARE(reasons.size(), 5);

	// The receiver is silent: no position arrives.
	QTRY_COMPARE_WITH_TIMEOUT(display.unavailableReason(), QStringLiteral("No position arrives from the position source."), 10000);
	receiver.send(rmc("101510.00") + gga("101510.00"));
	QTRY_VERIFY_WITH_TIMEOUT(display.unavailableReason().isEmpty(), 10000);

	// The receiver drops the connection.
	auto const address = receiver.address();
	receiver.drop();
	QTRY_VERIFY(display.unavailableReason().startsWith(QStringLiteral("There is no connection to the network receiver %1").arg(address)));
	QVERIFY2(display.unavailableReason().endsWith(QLatin1Char('.')), qPrintable(display.unavailableReason()));

	// Stopping the updates ends the waiting, and the reason with it.
	display.stopUpdates();
	QVERIFY(display.unavailableReason().isEmpty());
	QVERIFY(reasons.back().isEmpty());

	// A receiver which is silent is named every time the updates are started,
	// not only the first time in the life of the source.
	auto const silent = QStringLiteral("No position arrives from the position source.");
	for (int run = 0; run < 2; ++run)
	{
		display.startUpdates();
		QTRY_VERIFY(receiver.server.hasPendingConnections());
		QVERIFY(receiver.accept());
		QTRY_COMPARE_WITH_TIMEOUT(display.unavailableReason(), silent, 10000);
		display.stopUpdates();
		QVERIFY(display.unavailableReason().isEmpty());
		receiver.drop();
	}

	Settings::getInstance().setPositionSource({});
	NmeaSourceSettings{}.save();
}

void GnssStatusTest::displayRefusedTest()
{
	// A port on which nothing listens.
	QString address;
	{
		Receiver receiver;
		QVERIFY(receiver.listen());
		address = receiver.address();
	}

	Map map;
	setGeoreferencing(map);
	Settings::getInstance().setPositionSource(sourceName());
	NmeaSourceSettings nmea;
	nmea.tcp = address;
	nmea.save();

	MapView view(&map);
	MapWidget widget(false, false);
	widget.setMapView(&view);
	widget.resize(200, 200);

	GPSDisplay display(&widget, map.getGeoreferencing());
	QVERIFY(display.findChild<QGeoPositionInfoSource*>());
	display.startUpdates();
	QTRY_VERIFY_WITH_TIMEOUT(display.unavailableReason().startsWith(QStringLiteral("There is no connection to the network receiver %1").arg(address)), 15000);
	display.stopUpdates();
	QVERIFY(display.unavailableReason().isEmpty());

	Settings::getInstance().setPositionSource({});
	NmeaSourceSettings{}.save();
}

void GnssStatusTest::displayWithoutSourceTest()
{
	Map map;
	setGeoreferencing(map);
	Settings::getInstance().setPositionSource(QStringLiteral("No such position source"));

	MapView view(&map);
	MapWidget widget(false, false);
	widget.setMapView(&view);

	GPSDisplay display(&widget, map.getGeoreferencing());
	QVERIFY(!display.findChild<QGeoPositionInfoSource*>());
	QVERIFY(display.unavailableReason().isEmpty());
	display.startUpdates();
	QCOMPARE(display.unavailableReason(), QStringLiteral("No position source is available."));
	display.stopUpdates();
	QVERIFY(display.unavailableReason().isEmpty());

	Settings::getInstance().setPositionSource({});
}


/// Accept (5)
void GnssStatusTest::editorTest()
{
	Receiver receiver;
	QVERIFY(receiver.listen());
	Settings::getInstance().setPositionSource(sourceName());
	NmeaSourceSettings nmea;
	nmea.tcp = receiver.address();
	nmea.save();

	auto* map = new Map();
	map->setScaleDenominator(10000);
	setGeoreferencing(*map);
	auto* black = new MapColor(QStringLiteral("Black"), 0);
	black->setCmyk(MapColorCmyk(0.0f, 0.0f, 0.0f, 1.0f));
	black->setRgbFromCmyk();
	map->addColor(black, 0);
	auto* line = new LineSymbol();
	line->setLineWidth(0.5);
	line->setColor(black);
	map->addSymbol(line, 0);

	auto* window = new MainWindow();
	auto* editor = new MapEditorController(MapEditorController::MapEditor, map);
	window->setController(editor);
	QVERIFY(!editor->isInMobileMode());
	editor->getSymbolWidget()->selectSingleSymbol(line);
	editor->setEditTool();
	QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

	auto* display_act = editor->getAction("gpsdisplay");
	auto* path_act = editor->getAction("drawpath");
	auto* add_act = editor->getAction("gps-add-vertex");
	QVERIFY(display_act && path_act && add_act);
	auto const* display = editor->gpsDisplay();
	QVERIFY(display);
	auto const message = [window]() {
		return window->statusBar()->currentMessage();
	};
	auto const no_fix = QStringLiteral("The receiver has no fix.");

	display_act->trigger();
	QVERIFY(display_act->isChecked());
	QTRY_VERIFY(receiver.server.hasPendingConnections());
	QVERIFY(receiver.accept());

	// The status bar says why no position comes.
	receiver.send(noFix("101500.00"));
	QTRY_COMPARE(message(), no_fix);
	// The reason stays while a status tip comes and goes, as when the mouse
	// crosses a button of a tool bar after the click in the menu.
	auto const tip = [window](const QString& text) {
		QStatusTipEvent event(text);
		QCoreApplication::sendEvent(window, &event);
	};
	tip(QStringLiteral("A status tip"));
	QCOMPARE(message(), no_fix);
	tip({});
	QCOMPARE(message(), no_fix);
	// A position: the message is taken away.
	receiver.send(rmc("101501.00") + gga("101501.00"));
	QTRY_VERIFY(display->hasValidPosition());
	QCOMPARE(message(), QString{});
	// Without a reason status tips are shown as ever.
	tip(QStringLiteral("A status tip"));
	QCOMPARE(message(), QStringLiteral("A status tip"));
	tip({});
	QCOMPARE(message(), QString{});

	// A message of something else is left alone when the reason goes.
	receiver.send(noFix("101502.00"));
	QTRY_COMPARE(message(), no_fix);
	window->showStatusBarMessage(QStringLiteral("Something else"), 0);
	receiver.send(rmc("101503.00") + gga("101503.00"));
	QTRY_VERIFY(display->unavailableReason().isEmpty());
	QCOMPARE(message(), QStringLiteral("Something else"));

	// The connection is lost.
	auto const address = receiver.address();
	receiver.drop();
	QTRY_VERIFY(message().startsWith(QStringLiteral("There is no connection to the network receiver %1").arg(address)));

	// The display off and on again: no position yet, and a command which needs one says why.
	display_act->trigger();
	QVERIFY(!display_act->isChecked());
	QVERIFY(display->unavailableReason().isEmpty());
	display_act->trigger();
	QVERIFY(display_act->isChecked());
	QTRY_VERIFY(receiver.server.hasPendingConnections());
	QVERIFY(receiver.accept());
	path_act->trigger();
	QVERIFY(add_act->isEnabled());
	add_act->trigger();
	QCOMPARE(message(), QStringLiteral("There is no GPS position which can be used."));
	receiver.send(noFix("101510.00"));
	QTRY_COMPARE(message(), no_fix);
	add_act->trigger();
	QCOMPARE(message(), QStringLiteral("There is no GPS position which can be used. The receiver has no fix."));

	editor->setEditTool();
	QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
	display_act->trigger();
	QVERIFY(!display_act->isChecked());

	Settings::getInstance().setPositionSource({});
	NmeaSourceSettings{}.save();
	window->deleteLater();
	QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void GnssStatusTest::mobileTest()
{
	Receiver receiver;
	QVERIFY(receiver.listen());
	auto& settings = Settings::getInstance();
	settings.setPositionSource(sourceName());
	NmeaSourceSettings nmea;
	nmea.tcp = receiver.address();
	nmea.save();
	auto const touch_mode = settings.touchModeEnabled();
	settings.setTouchModeEnabled(true);

	auto* map = new Map();
	map->setScaleDenominator(10000);
	setGeoreferencing(*map);
	auto* window = new MainWindow();
	auto* editor = new MapEditorController(MapEditorController::MapEditor, map);
	window->setController(editor);
	QVERIFY(editor->isInMobileMode());
	auto* toast = window->findChild<Toast*>();
	QVERIFY(toast);
	// The window lies away from the origin of the screen.
	window->setAttribute(Qt::WA_DontShowOnScreen);
	window->setGeometry(300, 200, 520, 800);
	window->show();
	QCoreApplication::processEvents();
	QCOMPARE(window->geometry().topLeft(), QPoint(300, 200));
	auto const inWindow = [window, toast]() {
		return toast->isVisible() && window->rect().contains(toast->geometry());
	};
	auto* display_act = editor->getAction("gpsdisplay");
	QVERIFY(display_act);

	display_act->trigger();
	QVERIFY(display_act->isChecked());
	QTRY_VERIFY(receiver.server.hasPendingConnections());
	QVERIFY(receiver.accept());

	// The message which stands for the status bar says why no position comes.
	receiver.send(noFix("101500.00"));
	QTRY_COMPARE(toast->text(), QStringLiteral("The receiver has no fix."));
	// It lies inside the window, and stays there when the window gets another size.
	QVERIFY2(inWindow(), qPrintable(QStringLiteral("%1 %2 in %3 x %4").arg(toast->x()).arg(toast->y()).arg(window->width()).arg(window->height())));
	window->resize(420, 640);
	QCoreApplication::processEvents();
	QVERIFY2(inWindow(), qPrintable(QStringLiteral("%1 %2 in %3 x %4").arg(toast->x()).arg(toast->y()).arg(window->width()).arg(window->height())));
	auto const address = receiver.address();
	receiver.send(rmc("101501.00") + gga("101501.00"));
	QTRY_VERIFY(editor->gpsDisplay()->hasValidPosition());
	receiver.drop();
	QTRY_VERIFY(toast->text().startsWith(QStringLiteral("There is no connection to the network receiver %1").arg(address)));

	display_act->trigger();
	QVERIFY(!display_act->isChecked());

	settings.setPositionSource({});
	NmeaSourceSettings{}.save();
	window->deleteLater();
	QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
	settings.setTouchModeEnabled(touch_mode);
}


/*
 * We don't need a real GUI window.
 */
#ifndef Q_OS_MACOS
namespace  {
	auto Q_DECL_UNUSED qpa_selected = qputenv("QT_QPA_PLATFORM", "offscreen");  // clazy:exclude=non-pod-global-static
}
#endif


QTEST_MAIN(GnssStatusTest)
#include "gnss_status_t.moc"  // IWYU pragma: keep
