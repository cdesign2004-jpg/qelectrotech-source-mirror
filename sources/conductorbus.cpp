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

#include "busanalyzer.h"
#include "conductorproperties.h"
#include "qetgraphicsitem/conductor.h"
#include "qetgraphicsitem/terminal.h"
#include "QPropertyUndoCommand/qpropertyundocommand.h"

#include <QCoreApplication>
#include <QHash>
#include <QLineF>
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
		//A conductor leaving its bus does not keep the name and the
		//number of wires of the bus, they would come back if it was
		//bundled again. A bus line (between two bus terminals) has its
		//own name: it keeps it.
	if (bus.isEmpty() && !BusAnalyzer::isBusLine(conductor)) {
		new_properties.m_bus_name.clear();
		new_properties.m_bus_wires = 0;
		new_properties.m_bus_text_offset = QPointF();
		new_properties.m_bus_text_size =
				ConductorProperties::default_bus_text_size;
		new_properties.m_bus_show_wires = true;
	}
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

/**
	@brief ConductorBus::separate
	Make sure that each bus of conductors has only one trunk.
	A bus id is shared by several trunks when the conductors of a bus
	are pasted, or when a tool copies them in the .qet file: the
	members were drawn to one of the trunks, and the bus shown twice.
	The first trunk keeps the id, each other trunk gets a new one, and
	each member goes to the trunk whose ends are the nearest to its own.
	This is not undoable: call it on conductors just loaded or pasted.
	@param conductors : the conductors to check, e.g. the conductors
	loaded or pasted in a diagram
	@param renew_ids : give a new id to each bus of conductors, e.g.
	for pasted conductors, which must not join the bus they are a copy of
*/
void ConductorBus::separate(const QList<Conductor *> &conductors,
			    bool renew_ids)
{
	const auto setId = [](Conductor *conductor, const QString &id)
	{
		ConductorProperties properties = conductor->properties();
		if (properties.m_bus != id) {
			properties.m_bus = id;
			conductor->setProperties(properties);
		}
	};

	if (renew_ids)
	{
		QHash<QString, QString> new_ids;
		for (Conductor *conductor : conductors)
		{
			const QString id = conductor->properties().m_bus;
			if (!id.startsWith(QLatin1String("bus-"))) {
				continue;
			}
			if (!new_ids.contains(id)) {
				new_ids.insert(id, newBusId());
			}
			setId(conductor, new_ids.value(id));
		}
	}

	QHash<QString, QList<Conductor *>> buses;
	for (Conductor *conductor : conductors)
	{
		const QString id = conductor->properties().m_bus;
		if (id.startsWith(QLatin1String("bus-"))) {
			buses[id] << conductor;
		}
	}

	for (const QList<Conductor *> &bus : qAsConst(buses))
	{
		const QList<Conductor *> bus_trunks = trunks(bus);
		if (bus_trunks.size() < 2) {
			continue;
		}

		QHash<Conductor *, QString> ids;
		for (int i = 0 ; i < bus_trunks.size() ; ++i)
		{
			ids.insert(bus_trunks.at(i),
				   i ? newBusId()
				     : bus_trunks.at(i)->properties().m_bus);
		}

		for (Conductor *member : bus)
		{
			if (member->properties().m_bus_trunk) {
				continue;
			}
			const QPointF m1 = member->terminal1->dockConductor();
			const QPointF m2 = member->terminal2->dockConductor();
			Conductor *nearest = nullptr;
			qreal nearest_distance = 0;
			for (Conductor *trunk : bus_trunks)
			{
				const QPointF t1 = trunk->terminal1->dockConductor();
				const QPointF t2 = trunk->terminal2->dockConductor();
				const qreal distance = qMin(
					QLineF(m1, t1).length() + QLineF(m2, t2).length(),
					QLineF(m1, t2).length() + QLineF(m2, t1).length());
				if (!nearest || distance < nearest_distance) {
					nearest = trunk;
					nearest_distance = distance;
				}
			}
			setId(member, ids.value(nearest));
		}
		for (Conductor *trunk : bus_trunks) {
			setId(trunk, ids.value(trunk));
		}
	}
}
