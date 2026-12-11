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
#ifndef UPDATEELEMENTSDIALOG_H
#define UPDATEELEMENTSDIALOG_H

#include "../elementupdater.h"

#include <QDialog>

class QCheckBox;
class QTreeWidget;

/**
	@brief The UpdateElementsDialog class
	Lists the elements of a project whose definition changed in the
	collections, and lets the user choose which ones to update.
*/
class UpdateElementsDialog : public QDialog
{
		Q_OBJECT

	public:
		UpdateElementsDialog(
			const QList<ElementUpdater::Outdated> &elements,
			QWidget *parent = nullptr);

		QList<ElementUpdater::Outdated> checkedElements() const;
		bool resetTexts() const;
		bool fillInformations() const;

	private:
		QList<ElementUpdater::Outdated> m_elements;
		QTreeWidget *m_tree = nullptr;
		QCheckBox *m_reset_texts_cb = nullptr;
		QCheckBox *m_fill_informations_cb = nullptr;
};

#endif // UPDATEELEMENTSDIALOG_H
