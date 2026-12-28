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
#include "../busanalyzer.h"
#include "../diagram.h"
#include "../qetgraphicsitem/conductor.h"
#include "conductorpropertieswidget.h"
#include "ui_conductorpropertiesdialog.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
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

		//The bus made of conductors: its name and number of wires are
		//kept on its trunk, whichever conductor of the bus is edited
	if (Conductor *trunk = conductor->busTrunk())
	{
		addBusGroup(trunk->properties().m_bus_name,
			    conductor->busAutoName(),
			    trunk->properties().m_bus_wires,
			    tr("Auto (%n conductor(s) bundled)", nullptr,
			       conductor->busConductors().size()),
			    trunk->properties());
	}
		//The bus lines between two bus terminals: every line of the
		//bus has the same name and number of wires
	else if (conductor->isBusLine())
	{
		const BusAnalyzer::Bus bus = BusAnalyzer::busOf(conductor);
		addBusGroup(bus.set_names.value(0), bus.auto_name,
			    bus.set_wires,
			    tr("Auto (%n wire(s))", nullptr, bus.auto_wires),
			    conductor->properties());
	}
}

/**
	@brief ConductorPropertiesDialog::addBusGroup
	Add the group to edit the bus of the conductor
	@param name : the name set by the user, or an empty string
	@param auto_name : the name of the bus when name is empty
	@param wires : the number of wires set by the user, or 0
	@param auto_wires_text : the text shown when wires is 0
	@param text_properties : the properties of the conductor whose name of
	bus is shown: size and place of the text
*/
void ConductorPropertiesDialog::addBusGroup(const QString &name,
					    const QString &auto_name,
					    int wires,
					    const QString &auto_wires_text,
					    const ConductorProperties
					    &text_properties)
{
	auto group = new QGroupBox(tr("Bus"), this);
	auto layout = new QFormLayout(group);
	m_bus_name_le = new QLineEdit(name, group);
	m_bus_name_le->setPlaceholderText(auto_name);
	m_bus_name_le->setClearButtonEnabled(true);
	m_bus_name_le->setToolTip(
				tr("Empty: the name is made from the labels of the "
				   "elements at the ends of the bus (%1)")
				.arg(auto_name));
	layout->addRow(tr("Name:"), m_bus_name_le);
	m_bus_wires_sb = new QSpinBox(group);
	m_bus_wires_sb->setRange(0, 999);
	m_bus_wires_sb->setSpecialValueText(auto_wires_text);
	m_bus_wires_sb->setValue(wires);
	layout->addRow(tr("Number of wires:"), m_bus_wires_sb);
	m_bus_show_wires_cb = new QCheckBox(tr("Show the number of wires"),
					    group);
	m_bus_show_wires_cb->setChecked(text_properties.m_bus_show_wires);
	layout->addRow(m_bus_show_wires_cb);
	m_bus_text_size_sb = new QSpinBox(group);
	m_bus_text_size_sb->setRange(1, 200);
	m_bus_text_size_sb->setValue(text_properties.m_bus_text_size);
	layout->addRow(tr("Text size of the name:"), m_bus_text_size_sb);
	m_bus_text_reset_cb = new QCheckBox(
				tr("Put the name back to its default place"),
				group);
	m_bus_text_reset_cb->setEnabled(
				!text_properties.m_bus_text_offset.isNull());
	m_bus_text_reset_cb->setToolTip(
				tr("Drag the name on the drawing to move it"));
	layout->addRow(m_bus_text_reset_cb);
	ui -> main_layout -> insertWidget(1, group);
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
		p.m_bus_name = c->properties().m_bus_name;
		p.m_bus_text_offset = c->properties().m_bus_text_offset;
		p.m_bus_text_size = c->properties().m_bus_text_size;
		p.m_bus_show_wires = c->properties().m_bus_show_wires;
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

		//The conductors which keep the name and the number of wires
		//of the bus
	QList<Conductor *> bus_conductors;
	if (Conductor *trunk = conductor->busTrunk()) {
		bus_conductors << trunk;
	}
	else if (conductor->isBusLine())
	{
		for (Conductor *line : BusAnalyzer::busOf(conductor).lines)
		{
			if (line->isBusLine()) {
				bus_conductors << line;
			}
		}
	}
	for (Conductor *c : qAsConst(bus_conductors))
	{
		if (!new_properties.contains(c)) {
			edited << c;
			new_properties.insert(c, c->properties());
		}
		new_properties[c].m_bus_wires = cpd.busWires();
		new_properties[c].m_bus_name = cpd.busName();
		new_properties[c].m_bus_text_size =
				cpd.m_bus_text_size_sb->value();
			//Each line of the bus has its own place for the name
		if (cpd.m_bus_text_reset_cb->isChecked()
				&& (c == conductor || c->isBusTrunk())) {
			new_properties[c].m_bus_text_offset = QPointF();
		}
	}

		//The number of wires is shown or not for the whole bus: all its
		//conductors have the same value, as QetHarness writes it
	if (cpd.m_bus_show_wires_cb)
	{
		for (Conductor *c : bus_conductors + conductor->busConductors())
		{
			if (!new_properties.contains(c)) {
				edited << c;
				new_properties.insert(c, c->properties());
			}
			new_properties[c].m_bus_show_wires =
					cpd.m_bus_show_wires_cb->isChecked();
		}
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

/**
	@brief ConductorPropertiesDialog::busName
	@return the name of the bus of the edited conductor set by the user:
	empty when the name is made from the labels, or the conductor is not
	in a bus
*/
QString ConductorPropertiesDialog::busName() const
{
	return m_bus_name_le ? m_bus_name_le->text().trimmed() : QString();
}
