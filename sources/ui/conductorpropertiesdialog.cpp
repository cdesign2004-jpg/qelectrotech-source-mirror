/*
	Copyright 2006-2026 The QElectroTech Team
	This file is part of QElectroTech.

	QElectroTech is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 2 of the License, or
	(at your option) any later version.

	QElectroTech is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with QElectroTech.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "conductorpropertiesdialog.h"

#include "../QPropertyUndoCommand/qpropertyundocommand.h"
#include "../diagram.h"
#include "../qetgraphicsitem/conductor.h"
#include "conductorpropertieswidget.h"
#include "ui_conductorpropertiesdialog.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QSpinBox>

/**
	@brief ConductorPropertiesDialog::ConductorPropertiesDialog
	Constructor
	@param conductor : conductor to edit properties
	@param parent : parent widget
*/
ConductorPropertiesDialog::ConductorPropertiesDialog(
		Conductor *conductor, QWidget *parent) :
	QDialog(parent),
	ui(new Ui::ConductorPropertiesDialog)
{
	ui->setupUi(this);
	m_cpw = new ConductorPropertiesWidget(conductor->properties());
	m_cpw -> setHiddenOneTextPerFolio(true);
	m_cpw->setHiddenAvailableAutonum(true);
	if (conductor -> diagram() -> defaultConductorProperties.m_one_text_per_folio == true &&
		conductor -> relatedPotentialConductors().size()) {
		m_cpw->setDisabledShowText();
	}
	ui -> main_layout -> insertWidget(0, m_cpw);

		//The bus made of conductors: its number of wires is kept
		//on its trunk, whichever conductor of the bus is edited
	if (Conductor *trunk = conductor->busTrunk())
	{
		auto group = new QGroupBox(tr("Bus"), this);
		auto layout = new QFormLayout(group);
		layout->addRow(tr("Name:"), new QLabel(conductor->busName(), group));
		m_bus_wires_sb = new QSpinBox(group);
		m_bus_wires_sb->setRange(0, 999);
		m_bus_wires_sb->setSpecialValueText(
					tr("Auto (%n conductor(s) bundled)", nullptr,
					   conductor->busConductors().size()));
		m_bus_wires_sb->setValue(trunk->properties().m_bus_wires);
		layout->addRow(tr("Number of wires:"), m_bus_wires_sb);
		ui -> main_layout -> insertWidget(1, group);
	}
}

/**
	@brief ConductorPropertiesDialog::~ConductorPropertiesDialog
*/
ConductorPropertiesDialog::~ConductorPropertiesDialog()
{
	delete ui;
}

/**
	@brief ConductorPropertiesDialog::PropertiesDialog
	Static method for open and apply properties.
	@param conductor : conductor to edit properties
	@param parent : parent widget
*/
void ConductorPropertiesDialog::PropertiesDialog(Conductor *conductor,
						 QWidget *parent)
{
	ConductorPropertiesDialog cpd (conductor, parent);

	if (cpd.exec() == QDialog::Rejected) return;

		//The bus of a conductor is not edited here: each conductor
		//keeps its own bus and trunk state
	const auto withOwnBus = [&cpd](Conductor *c)
	{
		ConductorProperties p = cpd.properties();
		p.m_bus = c->properties().m_bus;
		p.m_bus_trunk = c->properties().m_bus_trunk;
		p.m_bus_wires = c->properties().m_bus_wires;
		return p;
	};

		//The new properties of each edited conductor, in order
	QList<Conductor *> edited {conductor};
	QHash<Conductor *, ConductorProperties> new_properties;
	new_properties.insert(conductor, withOwnBus(conductor));
	const bool several = !conductor->relatedPotentialConductors().isEmpty()
			     && cpd.applyAll();
	if (several)
	{
		for (Conductor *potential_conductor :
		     conductor->relatedPotentialConductors())
		{
			edited << potential_conductor;
			new_properties.insert(potential_conductor,
					      withOwnBus(potential_conductor));
		}
	}

	if (Conductor *trunk = conductor->busTrunk())
	{
		if (!new_properties.contains(trunk)) {
			edited << trunk;
			new_properties.insert(trunk, trunk->properties());
		}
		new_properties[trunk].m_bus_wires = cpd.busWires();
	}

	auto undo = new QUndoCommand(
			several ? tr("Modifier les propriétés de plusieurs conducteurs",
				     "undo caption")
				: tr("Modifier les propriétés d'un conducteur",
				     "undo caption"));
	for (Conductor *c : edited)
	{
		if (new_properties.value(c) == c->properties()) {
			continue;
		}
		QVariant old_value, new_value;
		old_value.setValue(c->properties());
		new_value.setValue(new_properties.value(c));
		new QPropertyUndoCommand(c, "properties", old_value, new_value, undo);
	}

	if (!undo->childCount()) {
		delete undo;
		return;
	}
	conductor->diagram()->undoStack().push(undo);
}

/**
	@brief ConductorPropertiesDialog::properties
	@return the edited properties
*/
ConductorProperties ConductorPropertiesDialog::properties() const
{
	return m_cpw -> properties();
}

/**
	@brief ConductorPropertiesDialog::applyAll
	@return
	true -> must apply properties to all conductors at the same potential
	false -> must apply properties only for the edited conductor
*/
bool ConductorPropertiesDialog::applyAll() const
{
	return ui -> m_apply_all_cb -> isChecked();
}

/**
	@brief ConductorPropertiesDialog::busWires
	@return the number of wires of the bus of the edited conductor:
	0 when it is not set or the conductor is not in a bus
*/
int ConductorPropertiesDialog::busWires() const
{
	return m_bus_wires_sb ? m_bus_wires_sb->value() : 0;
}
