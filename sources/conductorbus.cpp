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
#include "conductorbus.h"

#include "conductorproperties.h"
#include "qetgraphicsitem/conductor.h"
#include "QPropertyUndoCommand/qpropertyundocommand.h"

#include <QCoreApplication>
#include <QUndoCommand>
#include <QUuid>

namespace {
QString tr(const char *text)
{
	return QCoreApplication::translate("ConductorBus", text);
}

	/// Add to parent a command setting bus and trunk to conductor
void setBus(Conductor *conductor, const QString &bus, bool trunk,
	    QUndoCommand *parent)
{
	ConductorProperties new_properties = conductor->properties();
	new_properties.m_bus = bus;
	new_properties.m_bus_trunk = trunk;
	if (new_properties == conductor->properties()) {
		return;
	}
	QVariant old_value, new_value;
	old_value.setValue(conductor->properties());
	new_value.setValue(new_properties);
	new QPropertyUndoCommand(conductor, "properties", old_value, new_value,
				 parent);
}

bool inBus(const Conductor *conductor)
{
	return !conductor->properties().m_bus.isEmpty();
}

QList<Conductor *> trunks(const QList<Conductor *> &conductors)
{
	QList<Conductor *> list;
	for (Conductor *c : conductors)
	{
		if (c->isBusTrunk()) {
			list << c;
		}
	}
	return list;
}

QList<Conductor *> freeConductors(const QList<Conductor *> &conductors)
{
	QList<Conductor *> list;
	for (Conductor *c : conductors)
	{
		if (!inBus(c)) {
			list << c;
		}
	}
	return list;
}

QString newBusId()
{
	return QStringLiteral("bus-")
			+ QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
}
}

/**
	@brief ConductorBus::canApply
	@param action
	@param conductors : the selected conductors
	@return true if action can be applied to conductors
*/
bool ConductorBus::canApply(Action action, const QList<Conductor *> &conductors)
{
	switch (action)
	{
		case MakeTrunk:
			return conductors.size() == 1 && !inBus(conductors.first());
		case AddToBus:
			return trunks(conductors).size() == 1
					&& !freeConductors(conductors).isEmpty()
					&& freeConductors(conductors).size() + 1 == conductors.size();
		case RemoveFromBus:
			for (Conductor *c : conductors)
			{
				if (c->isBusMember()) {
					return true;
				}
			}
			return false;
		case Bundle:
			return conductors.size() > 1
					&& freeConductors(conductors).size() == conductors.size();
		case Dissolve:
			for (Conductor *c : conductors)
			{
				if (inBus(c)) {
					return true;
				}
			}
			return false;
	}
	return false;
}

/**
	@brief ConductorBus::apply
	@param action
	@param conductors : the selected conductors
	@return the undo command doing action, or nullptr
*/
QUndoCommand *ConductorBus::apply(Action action, const QList<Conductor *> &conductors)
{
	if (!canApply(action, conductors)) {
		return nullptr;
	}

	auto undo = new QUndoCommand();
	switch (action)
	{
		case MakeTrunk:
			undo->setText(tr("Make a bus line"));
			setBus(conductors.first(), newBusId(), true, undo);
			break;

		case AddToBus:
		{
			undo->setText(tr("Add conductors to a bus"));
			const QString bus = trunks(conductors).first()->properties().m_bus;
			for (Conductor *c : freeConductors(conductors)) {
				setBus(c, bus, false, undo);
			}
			break;
		}

		case RemoveFromBus:
			undo->setText(tr("Remove conductors from their bus"));
			for (Conductor *c : conductors)
			{
				if (c->isBusMember()) {
					setBus(c, QString(), false, undo);
				}
			}
			break;

		case Bundle:
		{
			undo->setText(tr("Bundle conductors"));
				//The longest conductor is the trunk
			Conductor *trunk = conductors.first();
			for (Conductor *c : conductors)
			{
				if (c->length() > trunk->length()) {
					trunk = c;
				}
			}
			const QString bus = newBusId();
			setBus(trunk, bus, true, undo);
			for (Conductor *c : conductors)
			{
				if (c != trunk) {
					setBus(c, bus, false, undo);
				}
			}
			break;
		}

		case Dissolve:
		{
			undo->setText(tr("Dissolve a bus"));
			QList<Conductor *> done;
			for (Conductor *c : conductors)
			{
				if (!inBus(c)) {
					continue;
				}
				for (Conductor *member : c->busConductors())
				{
					if (!done.contains(member)) {
						done << member;
						setBus(member, QString(), false, undo);
					}
				}
			}
			break;
		}
	}

	if (undo->childCount() == 0) {
		delete undo;
		return nullptr;
	}
	return undo;
}
