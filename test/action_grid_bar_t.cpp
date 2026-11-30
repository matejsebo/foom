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
#include <QObject>
#include <QRect>
#include <QString>
#include <QToolButton>
#include <QWidget>

#include "gui/widgets/action_grid_bar.h"

using namespace OpenOrienteering;


/**
 * Tests the bar of buttons of the mobile interface: every button is either
 * on the bar, alone on its place, or among the remaining items.
 */
class ActionGridBarTest : public QObject
{
Q_OBJECT
private slots:
	/**
	 * A bar of two rows with a button at its end which is two rows high, as
	 * the symbol button of the bottom bar is, and buttons in both rows from
	 * the start. Whatever the width, no shown button lies under another one,
	 * and a button which is not shown is among the remaining items.
	 */
	void tallButtonAtEndTest()
	{
		// The bar lies in a window, as in the program: a bar which is a window
		// of its own would be resized again by its own layout.
		QWidget window;
		window.setAttribute(Qt::WA_DontShowOnScreen);
		ActionGridBar bar(ActionGridBar::Horizontal, 2, &window);
		auto const button_size = bar.sizeHint().height() / 2;
		window.resize(12 * button_size, 4 * button_size);
		QVERIFY(button_size > 0);

		QAction tall(QStringLiteral("tall"), nullptr);
		bar.addActionAtEnd(&tall, 0, 0, 2, 1);
		std::vector<QAction*> upper;
		std::vector<QAction*> lower;
		for (int col = 0; col < 6; ++col)
		{
			upper.push_back(new QAction(QString::fromLatin1("upper %1").arg(col), &bar));
			bar.addAction(upper.back(), 0, col);
			lower.push_back(new QAction(QString::fromLatin1("lower %1").arg(col), &bar));
			bar.addAction(lower.back(), 1, col);
		}
		window.show();

		for (int columns = 8; columns >= 3; --columns)
		{
			bar.resize(columns * button_size + button_size / 2, 2 * button_size);
			QCoreApplication::processEvents();
			QCOMPARE(bar.columnCount(), columns);

			auto const* tall_button = bar.getButtonForAction(&tall);
			QCOMPARE(bar.buttonDisplay(tall_button), ActionGridBar::DisplayNormal);
			auto const tall_rect = tall_button->geometry();
			for (int col = 0; col < 6; ++col)
			{
				for (auto const* action : { upper[std::size_t(col)], lower[std::size_t(col)] })
				{
					auto const* button = bar.getButtonForAction(action);
					auto const shown = bar.buttonDisplay(button) == ActionGridBar::DisplayNormal;
					// The tall button has the last column; the others have what is before it.
					QVERIFY2(shown == (col < columns - 1), qPrintable(QString::fromLatin1("%1 at %2 columns").arg(action->text()).arg(columns)));
					QCOMPARE(button->isVisibleTo(&bar), shown);
					if (shown)
						QVERIFY2(!button->geometry().intersects(tall_rect), qPrintable(action->text()));
				}
			}
			QCOMPARE(bar.getOverflowAction()->isEnabled(), columns - 1 < 6);
		}
	}
};



/*
 * We don't need a real GUI window.
 */
#ifndef Q_OS_MACOS
namespace  {
	auto Q_DECL_UNUSED qpa_selected = qputenv("QT_QPA_PLATFORM", "offscreen");  // clazy:exclude=non-pod-global-static
}
#endif


QTEST_MAIN(ActionGridBarTest)
#include "action_grid_bar_t.moc"  // IWYU pragma: keep
