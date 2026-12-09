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

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>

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

	if (cpd.exec() == QDialog::Rejected
			|| cpd.properties() == conductor->properties()) return;

	QVariant old_value, new_value;
	old_value.setValue(conductor->properties());
	new_value.setValue(cpd.properties());

	QPropertyUndoCommand *undo = new QPropertyUndoCommand(conductor, "properties", old_value, new_value);
	undo->setText(tr("Modifier les propriétés d'un conducteur", "undo caption"));

	if (!conductor->relatedPotentialConductors().isEmpty() && cpd.applyAll())
	{
		undo->setText(tr("Modifier les propriétés de plusieurs conducteurs", "undo caption"));

		foreach (Conductor *potential_conductor, conductor->relatedPotentialConductors())
		{
			old_value.setValue(potential_conductor->properties());
			new QPropertyUndoCommand (potential_conductor, "properties", old_value, new_value, undo);
		}
	}

	conductor->diagram()->undoStack().push(undo);
}

/**
	@brief ConductorPropertiesDialog::busAndCableDialog
	Open a dialog to set the bus and the cable of several conductors at once.
	A field shared by every conductor is shown with its value, a field whose
	values differ is shown empty. Only the fields the user edits are applied,
	in one undo command.
	@param conductors : the conductors to edit
	@param parent : parent widget
*/
void ConductorPropertiesDialog::busAndCableDialog(
		const QList<Conductor *> &conductors,
		QWidget *parent)
{
	if (conductors.isEmpty()) {
		return;
	}
	Diagram *diagram = conductors.first()->diagram();
	if (!diagram) {
		return;
	}

	QDialog dialog(parent);
	dialog.setWindowTitle(tr("Bus and cable of %1 conductors")
				  .arg(conductors.size()));

	auto bus_le = new QLineEdit(&dialog);
	auto cable_le = new QLineEdit(&dialog);
	bool same_bus = true;
	bool same_cable = true;
	const ConductorProperties first = conductors.first()->properties();
	for (Conductor *c : conductors)
	{
		same_bus = same_bus && c->properties().m_bus == first.m_bus;
		same_cable = same_cable && c->properties().m_cable == first.m_cable;
	}
	if (same_bus) {
		bus_le->setText(first.m_bus);
	} else {
		bus_le->setPlaceholderText(tr("Several values"));
	}
	if (same_cable) {
		cable_le->setText(first.m_cable);
	} else {
		cable_le->setPlaceholderText(tr("Several values"));
	}

	bool bus_edited = false;
	bool cable_edited = false;
	connect(bus_le, &QLineEdit::textEdited,
		[&bus_edited]() {bus_edited = true;});
	connect(cable_le, &QLineEdit::textEdited,
		[&cable_edited]() {cable_edited = true;});

	auto buttons = new QDialogButtonBox(
				QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
				&dialog);
	connect(buttons, &QDialogButtonBox::accepted,
		&dialog, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected,
		&dialog, &QDialog::reject);

	auto layout = new QFormLayout(&dialog);
	layout->addRow(tr("Bus:"), bus_le);
	layout->addRow(tr("Cable:"), cable_le);
	layout->addRow(buttons);

	if (dialog.exec() == QDialog::Rejected
			|| (!bus_edited && !cable_edited)) {
		return;
	}

	auto undo = new QUndoCommand(
				tr("Modify the bus and cable of %1 conductors")
				.arg(conductors.size()));
	for (Conductor *c : conductors)
	{
		ConductorProperties new_properties = c->properties();
		if (bus_edited) {
			new_properties.m_bus = bus_le->text();
		}
		if (cable_edited) {
			new_properties.m_cable = cable_le->text();
		}
		if (new_properties == c->properties()) {
			continue;
		}
		QVariant old_value, new_value;
		old_value.setValue(c->properties());
		new_value.setValue(new_properties);
		new QPropertyUndoCommand(c, "properties", old_value, new_value, undo);
	}

	if (undo->childCount()) {
		diagram->undoStack().push(undo);
	} else {
		delete undo;
	}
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
