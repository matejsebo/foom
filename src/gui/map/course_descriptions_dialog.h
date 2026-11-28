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


#ifndef FOOM_COURSE_DESCRIPTIONS_DIALOG_H
#define FOOM_COURSE_DESCRIPTIONS_DIALOG_H

#include <QDialog>
#include <QObject>
#include <QString>

#include "course/course_description_sheet.h"

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QRadioButton;
class QWidget;

namespace OpenOrienteering {

class Map;


/**
 * Prints the control descriptions alone and saves them as a PDF file:
 * the courses, symbols or text, the title and the box size, and a
 * preview of the description of the current course.
 *
 * See the design notes, "A sheet of control descriptions".
 */
class CourseDescriptionsDialog : public QDialog
{
Q_OBJECT
public:
	explicit CourseDescriptionsDialog(Map* map, QWidget* parent = nullptr);
	~CourseDescriptionsDialog() override;
	
	/** What the dialog asks for. */
	CourseDescriptionSheetOptions options() const;
	
	/** The name of the description which the preview shows; empty when it shows none. */
	const QString& previewedSheet() const { return previewed; }
	
	/** Writes the descriptions as the PDF export of the dialog does. */
	CourseDescriptionSheetReport savePdf(const QString& path) const;
	
private:
	void updatePreview();
	void printClicked();
	void savePdfClicked();
	void say(const CourseDescriptionSheetReport& report);
	
	Map* map;
	QString previewed;
	QListWidget* courses_list;
	QRadioButton* symbols_button;
	QRadioButton* text_button;
	QLineEdit* title_edit;
	QDoubleSpinBox* box_edit;
	QCheckBox* fill_check;
	QLabel* preview_label;
};


}  // namespace OpenOrienteering

#endif
