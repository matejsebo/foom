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


#include "course_descriptions_dialog.h"

#include <Qt>
#include <QAbstractButton>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLatin1Char>
#include <QLatin1String>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPixmap>
#include <QPrintDialog>
#include <QPrinter>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QStringList>
#include <QVBoxLayout>

#include "core/map.h"
#include "course/course_data.h"

namespace OpenOrienteering {

namespace {

/// The preview is drawn with so many pixels for a mm.
const double preview_pixel_per_mm = 5.0;

}  // namespace


CourseDescriptionsDialog::CourseDescriptionsDialog(Map* map, QWidget* parent)
: QDialog(parent, Qt::WindowSystemMenuHint | Qt::WindowTitleHint | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint)
, map(map)
{
	setWindowTitle(tr("Print control descriptions"));
	auto const& data = map->courseData();
	
	courses_list = new QListWidget();
	courses_list->setObjectName(QStringLiteral("course-descriptions-courses"));
	for (auto const& course : data.courses)
	{
		auto* item = new QListWidgetItem(course.name, courses_list);
		item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
		item->setCheckState(Qt::Checked);
	}
	if (courses_list->count() > 0)
		courses_list->setCurrentRow(0);
	
	symbols_button = new QRadioButton(tr("Symbols"));
	symbols_button->setObjectName(QStringLiteral("course-descriptions-symbols"));
	symbols_button->setChecked(true);
	text_button = new QRadioButton(tr("Text"));
	text_button->setObjectName(QStringLiteral("course-descriptions-text"));
	auto* kind_layout = new QHBoxLayout();
	kind_layout->addWidget(symbols_button);
	kind_layout->addWidget(text_button);
	kind_layout->addStretch(1);
	
	title_edit = new QLineEdit(data.options.eventTitle());
	title_edit->setObjectName(QStringLiteral("course-descriptions-title"));
	
	box_edit = new QDoubleSpinBox();
	box_edit->setObjectName(QStringLiteral("course-descriptions-box"));
	box_edit->setRange(3.0, 20.0);
	box_edit->setDecimals(2);
	box_edit->setSingleStep(0.5);
	box_edit->setSuffix(QLatin1Char(' ') + tr("mm"));
	box_edit->setValue(data.options.boxSize());
	
	fill_check = new QCheckBox(tr("As many copies as the page holds"));
	fill_check->setObjectName(QStringLiteral("course-descriptions-fill"));
	
	auto* form = new QFormLayout();
	form->addRow(tr("Courses:"), courses_list);
	form->addRow(tr("Descriptions:"), kind_layout);
	form->addRow(tr("Title:"), title_edit);
	form->addRow(tr("Box size:"), box_edit);
	form->addRow(QString(), fill_check);
	
	preview_label = new QLabel();
	preview_label->setObjectName(QStringLiteral("course-descriptions-preview"));
	preview_label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
	auto* preview_area = new QScrollArea();
	preview_area->setWidget(preview_label);
	preview_area->setWidgetResizable(true);
	preview_area->setMinimumWidth(320);
	
	auto* top_layout = new QHBoxLayout();
	top_layout->addLayout(form);
	top_layout->addWidget(preview_area, 1);
	
	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
	auto* print_button = buttons->addButton(tr("Print..."), QDialogButtonBox::ActionRole);
	print_button->setObjectName(QStringLiteral("course-descriptions-print"));
	auto* pdf_button = buttons->addButton(tr("Save as PDF..."), QDialogButtonBox::ActionRole);
	pdf_button->setObjectName(QStringLiteral("course-descriptions-pdf"));
	
	auto* layout = new QVBoxLayout(this);
	layout->addLayout(top_layout, 1);
	layout->addWidget(buttons);
	resize(760, 620);
	
	connect(courses_list, &QListWidget::currentRowChanged, this, &CourseDescriptionsDialog::updatePreview);
	connect(symbols_button, &QAbstractButton::toggled, this, &CourseDescriptionsDialog::updatePreview);
	connect(title_edit, &QLineEdit::textChanged, this, &CourseDescriptionsDialog::updatePreview);
	connect(box_edit, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &CourseDescriptionsDialog::updatePreview);
	connect(print_button, &QAbstractButton::clicked, this, &CourseDescriptionsDialog::printClicked);
	connect(pdf_button, &QAbstractButton::clicked, this, &CourseDescriptionsDialog::savePdfClicked);
	connect(buttons, &QDialogButtonBox::rejected, this, &CourseDescriptionsDialog::reject);
	updatePreview();
}

CourseDescriptionsDialog::~CourseDescriptionsDialog() = default;


CourseDescriptionSheetOptions CourseDescriptionsDialog::options() const
{
	CourseDescriptionSheetOptions result;
	for (int row = 0; row < courses_list->count(); ++row)
	{
		if (courses_list->item(row)->checkState() == Qt::Checked)
			result.courses.push_back(courses_list->item(row)->text());
	}
	result.in_text = text_button->isChecked();
	result.own_title = true;
	result.title = title_edit->text();
	result.box_size = box_edit->value();
	// A file has pages of paper when the copies are to fill them.
	result.fill_page = fill_check->isChecked();
	result.page = result.fill_page ? CourseDescriptionSheetOptions::A4 : CourseDescriptionSheetOptions::Fit;
	return result;
}


void CourseDescriptionsDialog::updatePreview()
{
	previewed.clear();
	QImage image;
	auto const* item = courses_list->currentItem();
	if (item)
	{
		// Of a relay the first variant.
		auto const sheets = courseDescriptionSheets(map->courseData(), { item->text() });
		if (!sheets.empty())
		{
			image = courseDescriptionSheetImage(*map, sheets.front(), options(), preview_pixel_per_mm);
			if (!image.isNull())
				previewed = sheets.front().name;
		}
	}
	if (image.isNull())
	{
		preview_label->setPixmap({});
		preview_label->setText(item ? tr("This course has no control description.") : QString());
	}
	else
	{
		preview_label->setPixmap(QPixmap::fromImage(image));
	}
}


CourseDescriptionSheetReport CourseDescriptionsDialog::savePdf(const QString& path) const
{
	auto const chosen = options();
	if (chosen.courses.isEmpty())
	{
		CourseDescriptionSheetReport report;
		report.error = tr("No course is checked.");
		return report;
	}
	return writeCourseDescriptionSheets(*map, chosen, path);
}


void CourseDescriptionsDialog::say(const CourseDescriptionSheetReport& report)
{
	if (!report.ok)
	{
		QMessageBox::warning(this, windowTitle(), report.error);
		return;
	}
	auto text = tr("%n control description(s).", nullptr, report.sheets.size());
	if (!report.skipped.isEmpty())
		text += QLatin1Char('\n') + tr("Without a description: %1").arg(report.skipped.join(QLatin1String(", ")));
	QMessageBox::information(this, windowTitle(), text);
}


void CourseDescriptionsDialog::printClicked()
{
	auto const chosen = options();
	if (chosen.courses.isEmpty())
	{
		QMessageBox::warning(this, windowTitle(), tr("No course is checked."));
		return;
	}
	QPrinter printer(QPrinter::HighResolution);
	printer.setDocName(windowTitle());
	QPrintDialog dialog(&printer, this);
	if (dialog.exec() != QDialog::Accepted)
		return;
	say(printCourseDescriptionSheets(*map, chosen, &printer));
}


void CourseDescriptionsDialog::savePdfClicked()
{
	auto path = QFileDialog::getSaveFileName(this, tr("Save as PDF"), {}, tr("PDF files (*.pdf)"));
	if (path.isEmpty())
		return;
	if (!path.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive))
		path += QLatin1String(".pdf");
	say(savePdf(path));
}


}  // namespace OpenOrienteering
