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


#ifndef FOOM_COURSE_COMPARE_DIALOG_H
#define FOOM_COURSE_COMPARE_DIALOG_H

#include <QDialog>
#include <QObject>
#include <QString>

class QPlainTextEdit;
class QWidget;

namespace OpenOrienteering {


/**
 * Shows the comparison of the courses of two files as a text, and saves it.
 *
 * See the design notes, "Compare files".
 */
class CourseCompareDialog : public QDialog
{
Q_OBJECT
public:
	explicit CourseCompareDialog(const QString& text, QWidget* parent = nullptr);
	~CourseCompareDialog() override;
	
	/** Writes the text which is shown, in UTF-8. */
	bool save(const QString& path) const;
	
private:
	void saveClicked();
	
	QString text;
	QPlainTextEdit* view;
};


}  // namespace OpenOrienteering

#endif
