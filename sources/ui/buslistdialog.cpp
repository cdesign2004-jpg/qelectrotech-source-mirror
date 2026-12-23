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
#include "buslistdialog.h"

#include "../busanalyzer.h"
#include "../diagram.h"
#include "../qetgraphicsitem/element.h"
#include "../qetgraphicsitem/terminal.h"
#include "../qetproject.h"

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QTreeWidget>
#include <QVBoxLayout>

/**
	@brief BusListDialog::BusListDialog
	@param project : the project whose buses are listed
	@param parent : parent widget
*/
BusListDialog::BusListDialog(QETProject *project, QWidget *parent) :
	QDialog(parent),
	m_project(project),
	m_tree(new QTreeWidget(this))
{
	setWindowTitle(tr("Buses of the project"));
	resize(720, 480);

	m_tree->setColumnCount(4);
	m_tree->setHeaderLabels({tr("Folio"), tr("Bus"), tr("Entry"),
				 tr("Members")});
	m_tree->setRootIsDecorated(true);
	m_tree->setAlternatingRowColors(true);
	m_tree->setExpandsOnDoubleClick(false);
	connect(m_tree, &QTreeWidget::itemDoubleClicked,
		this, &BusListDialog::itemActivated);

	auto buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto layout = new QVBoxLayout(this);
	layout->addWidget(new QLabel(
				  tr("A double click on a bus selects its bus lines."),
				  this));
	layout->addWidget(m_tree);
	layout->addWidget(buttons);

	fill();
}

/**
	@brief BusListDialog::fill
	Fill the tree: one row per bus, one child row per entry
*/
void BusListDialog::fill()
{
	m_tree->clear();
	m_bus_lines.clear();
	if (!m_project) {
		return;
	}

	for (Diagram *diagram : m_project->diagrams())
	{
		const QString folio = QString::number(
					m_project->folioIndex(diagram) + 1);
		for (const BusAnalyzer::Bus &bus : BusAnalyzer::buses(diagram))
		{
			auto bus_item = new QTreeWidgetItem(m_tree);
			bus_item->setText(0, folio);
			bus_item->setText(1, bus.name);
				//Another program wrote different names on the
				//lines of the bus
			if (bus.set_names.size() > 1)
			{
				bus_item->setText(1, tr("%1 (different names on its "
							"lines: %2)")
						  .arg(bus.name,
						       bus.set_names.join(
							QStringLiteral(", "))));
				bus_item->setForeground(1, Qt::red);
				bus_item->setToolTip(1, tr("Set the name again in the "
							   "properties of a line of "
							   "the bus"));
			}
			bus_item->setText(2, QString::number(bus.entries.size()));
			bus_item->setData(0, Qt::UserRole, m_bus_lines.size());
			m_bus_lines << qMakePair(diagram, bus.lines);

			for (Element *entry : bus.entries)
			{
				QStringList members;
				for (Terminal *terminal :
				     BusAnalyzer::memberTerminals(entry)) {
					members << terminal->name();
				}
				auto entry_item = new QTreeWidgetItem(bus_item);
				entry_item->setText(2, BusAnalyzer::entryLabel(entry));
				entry_item->setText(3, members.join(QStringLiteral(", ")));
				entry_item->setData(0, Qt::UserRole,
						    bus_item->data(0, Qt::UserRole));
			}
		}
	}

	m_tree->expandAll();
	for (int i = 0 ; i < m_tree->columnCount() ; ++i) {
		m_tree->resizeColumnToContents(i);
	}
}

/**
	@brief BusListDialog::itemActivated
	@param item : the double clicked item
*/
void BusListDialog::itemActivated(QTreeWidgetItem *item)
{
	if (!item) {
		return;
	}
	const int index = item->data(0, Qt::UserRole).toInt();
	if (index < 0 || index >= m_bus_lines.size()) {
		return;
	}
	emit busActivated(m_bus_lines.at(index).first,
			  m_bus_lines.at(index).second);
}
