/*
	Copyright 2006-2026 The QElectroTech Team
	This file is part of QElectroTech.

	QElectroTech is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 2 of the License, or
	(at your option) any later version.

	QElectroTech is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with QElectroTech. If not, see <http://www.gnu.org/licenses/>.
*/
#include "updateelementsdialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

/**
	@brief UpdateElementsDialog::UpdateElementsDialog
	@param elements : the outdated elements to show
	@param parent
*/
UpdateElementsDialog::UpdateElementsDialog(
		const QList<ElementUpdater::Outdated> &elements,
		QWidget *parent) :
	QDialog(parent),
	m_elements(elements)
{
	setWindowTitle(tr("Update the elements"));
	auto layout = new QVBoxLayout(this);

	auto label = new QLabel(
			tr("The checked elements are updated from the "
			   "collections: the project is saved and opened again. "
			   "The elements changed in the collections since they "
			   "were added to the project are checked."), this);
	label->setWordWrap(true);
	layout->addWidget(label);

	m_tree = new QTreeWidget(this);
	m_tree->setRootIsDecorated(false);
	m_tree->setHeaderLabels({tr("Element"), tr("Placed"),
				 tr("Collection"), tr("Note")});
	for (int i = 0 ; i < m_elements.size() ; ++i)
	{
		const ElementUpdater::Outdated &outdated = m_elements.at(i);
		auto item = new QTreeWidgetItem(m_tree);
		item->setText(0, outdated.embedded.name());
		item->setToolTip(0, outdated.embedded.collectionPath());
		item->setText(1, QString::number(outdated.placed));
		item->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
		item->setText(2, outdated.source.collectionPath());
		if (!outdated.changed) {
			item->setText(3, tr("Same definition: only the texts and "
					    "the empty informations are updated"));
			item->setForeground(3, Qt::darkGray);
		}
		else if (outdated.lost_conductors) {
			item->setText(3, tr("A terminal moved or was removed: "
					    "%n conductor(s) will be disconnected",
					    nullptr, outdated.lost_conductors));
			item->setForeground(3, Qt::red);
		}
		item->setData(0, Qt::UserRole, i);
		item->setCheckState(0, outdated.changed ? Qt::Checked
							: Qt::Unchecked);
	}
	m_tree->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
	layout->addWidget(m_tree);

	m_reset_texts_cb = new QCheckBox(
			tr("Also create the texts of the placed elements again from "
			   "the definitions (position, font, shown information). "
			   "Texts moved or added by hand on the diagram are lost."),
			this);
	m_reset_texts_cb->setChecked(true);
	layout->addWidget(m_reset_texts_cb);

	m_fill_informations_cb = new QCheckBox(
			tr("Give to the empty informations of the placed elements "
			   "(label, manufacturer...) the value of the definition. "
			   "Informations already filled are kept."),
			this);
	m_fill_informations_cb->setChecked(true);
	layout->addWidget(m_fill_informations_cb);

	auto buttons = new QDialogButtonBox(
			QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	buttons->button(QDialogButtonBox::Ok)->setText(tr("Update"));
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	layout->addWidget(buttons);

	resize(900, 400);
}

/**
	@brief UpdateElementsDialog::resetTexts
	@return true if the texts of the placed elements must be created
	again from the definitions
*/
bool UpdateElementsDialog::resetTexts() const
{
	return m_reset_texts_cb->isChecked();
}

/**
	@brief UpdateElementsDialog::fillInformations
	@return true if the empty informations of the placed elements must
	take the value of the definitions
*/
bool UpdateElementsDialog::fillInformations() const
{
	return m_fill_informations_cb->isChecked();
}

/**
	@brief UpdateElementsDialog::checkedElements
	@return the elements checked by the user
*/
QList<ElementUpdater::Outdated> UpdateElementsDialog::checkedElements() const
{
	QList<ElementUpdater::Outdated> list;
	for (int i = 0 ; i < m_tree->topLevelItemCount() ; ++i)
	{
		const QTreeWidgetItem *item = m_tree->topLevelItem(i);
		if (item->checkState(0) == Qt::Checked) {
			list << m_elements.at(item->data(0, Qt::UserRole).toInt());
		}
	}
	return list;
}
