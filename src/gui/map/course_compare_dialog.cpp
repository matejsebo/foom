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


#include "course_compare_dialog.h"

#include <Qt>
#include <QAbstractButton>
#include <QByteArray>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QIODevice>
#include <QLatin1String>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QVBoxLayout>

namespace OpenOrienteering {

CourseCompareDialog::CourseCompareDialog(const QString& text, QWidget* parent)
: QDialog(parent, Qt::WindowSystemMenuHint | Qt::WindowTitleHint | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint)
, text(text)
{
	setWindowTitle(tr("Compare course files"));
	
	view = new QPlainTextEdit(text);
	view->setObjectName(QStringLiteral("course-compare-text"));
	view->setReadOnly(true);
	view->setLineWrapMode(QPlainTextEdit::NoWrap);
	
	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
	auto* save_button = buttons->addButton(tr("Save..."), QDialogButtonBox::ActionRole);
	save_button->setObjectName(QStringLiteral("course-compare-save"));
	
	auto* layout = new QVBoxLayout(this);
	layout->addWidget(view, 1);
	layout->addWidget(buttons);
	resize(720, 560);
	
	connect(save_button, &QAbstractButton::clicked, this, &CourseCompareDialog::saveClicked);
	connect(buttons, &QDialogButtonBox::rejected, this, &CourseCompareDialog::reject);
}

CourseCompareDialog::~CourseCompareDialog() = default;


bool CourseCompareDialog::save(const QString& path) const
{
	QSaveFile file(path);
	auto const bytes = text.toUtf8();
	return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}


void CourseCompareDialog::saveClicked()
{
	auto path = QFileDialog::getSaveFileName(this, tr("Save the comparison"), {}, tr("Text files (*.txt)"));
	if (path.isEmpty())
		return;
	if (!path.endsWith(QLatin1String(".txt"), Qt::CaseInsensitive))
		path += QLatin1String(".txt");
	if (!save(path))
		QMessageBox::warning(this, windowTitle(), tr("Cannot write %1.").arg(path));
}


}  // namespace OpenOrienteering
