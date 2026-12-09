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
#ifndef BUSLISTDIALOG_H
#define BUSLISTDIALOG_H

#include <QDialog>

class Conductor;
class Diagram;
class QETProject;
class QTreeWidget;
class QTreeWidgetItem;

/**
	@brief The BusListDialog class
	Lists the buses of every folio of a project: their name, their
	entries and the members of each entry.
	A double click on a bus emits busActivated() with its bus lines.
*/
class BusListDialog : public QDialog
{
		Q_OBJECT

	public:
		explicit BusListDialog(QETProject *project, QWidget *parent = nullptr);

	signals:
		void busActivated(Diagram *diagram, const QList<Conductor *> &lines);

	private:
		void fill();
		void itemActivated(QTreeWidgetItem *item);

		QETProject *m_project;
		QTreeWidget *m_tree;
		QList<QPair<Diagram *, QList<Conductor *>>> m_bus_lines;
};

#endif // BUSLISTDIALOG_H
