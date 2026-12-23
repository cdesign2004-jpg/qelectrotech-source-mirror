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
#include "busanalyzer.h"

#include "diagram.h"
#include "qetgraphicsitem/conductor.h"
#include "qetgraphicsitem/element.h"
#include "qetgraphicsitem/terminal.h"

#include <QSet>
#include <QSettings>
#include <algorithm>

/**
	@brief BusAnalyzer::busTerminalNames
	@return the names of the terminals that join an element to a bus.
	Read from the setting "diagrameditor/bus_terminal_names"
	(names separated by commas), "Bus" and "HARNESS" by default.
	The setting is read once: it is asked for at every terminal.
*/
QStringList BusAnalyzer::busTerminalNames()
{
	static const QStringList names = []()
	{
		QSettings settings;
		const QString value = settings.value(
					QStringLiteral("diagrameditor/bus_terminal_names"),
					QStringLiteral("Bus,HARNESS")).toString();
		QStringList list;
		for (const QString &name : value.split(QLatin1Char(',')))
		{
			const QString trimmed = name.trimmed();
			if (!trimmed.isEmpty()) {
				list << trimmed;
			}
		}
		return list;
	}();
	return names;
}

/**
	@brief BusAnalyzer::isBusTerminal
	@param terminal
	@return true if the name of terminal is a bus terminal name
	(case is ignored)
*/
bool BusAnalyzer::isBusTerminal(const Terminal *terminal)
{
	if (!terminal) {
		return false;
	}
	return busTerminalNames().contains(terminal->name(), Qt::CaseInsensitive);
}

/**
	@brief BusAnalyzer::isBusLine
	@param conductor
	@return true if both ends of conductor are bus terminals
*/
bool BusAnalyzer::isBusLine(const Conductor *conductor)
{
	return conductor
			&& isBusTerminal(conductor->terminal1)
			&& isBusTerminal(conductor->terminal2);
}

/**
	@brief BusAnalyzer::memberTerminals
	@param entry
	@return the terminals of entry which are not bus terminals
*/
QList<Terminal *> BusAnalyzer::memberTerminals(const Element *entry)
{
	QList<Terminal *> members;
	if (!entry) {
		return members;
	}
	for (Terminal *terminal : entry->terminals())
	{
		if (!isBusTerminal(terminal)) {
			members << terminal;
		}
	}
	return members;
}

/**
	@brief BusAnalyzer::entryLabel
	@param entry
	@return the label of entry, or "?" when it has none
*/
QString BusAnalyzer::entryLabel(Element *entry)
{
	const QString label = entry ? entry->actualLabel().trimmed() : QString();
	return label.isEmpty() ? QStringLiteral("?") : label;
}

/**
	@brief BusAnalyzer::buses
	@param diagram
	@return every bus of diagram, each bus once
*/
QList<BusAnalyzer::Bus> BusAnalyzer::buses(Diagram *diagram)
{
	QList<Bus> bus_list;
	if (!diagram) {
		return bus_list;
	}

	QSet<Terminal *> done;
	for (Conductor *conductor : diagram->conductors())
	{
		if (!isBusLine(conductor) || done.contains(conductor->terminal1)) {
			continue;
		}
		const QList<Terminal *> terminals =
				connectedBusTerminals(conductor->terminal1);
		for (Terminal *terminal : terminals) {
			done.insert(terminal);
		}
		bus_list << makeBus(terminals);
	}

	return bus_list;
}

/**
	@brief BusAnalyzer::busOf
	@param bus_line : a conductor between two bus terminals
	@return the bus of bus_line, an empty bus if it is not a bus line
*/
BusAnalyzer::Bus BusAnalyzer::busOf(Conductor *bus_line)
{
	if (!isBusLine(bus_line)) {
		return Bus();
	}
	return makeBus(connectedBusTerminals(bus_line->terminal1));
}

/**
	@brief BusAnalyzer::busChanged
	The name, the number of wires or the lines of the bus of bus_terminal
	may have changed: its bus lines have to be drawn again.
	@param bus_terminal : nothing is done if it is not a bus terminal
*/
void BusAnalyzer::busChanged(Terminal *bus_terminal)
{
	for (Terminal *terminal : connectedBusTerminals(bus_terminal))
	{
		for (Conductor *conductor : terminal->conductors())
		{
				//Each line is found from its two ends
			if (conductor->terminal1 == terminal) {
				conductor->busLineChanged();
			}
		}
	}
}

/**
	@brief BusAnalyzer::connectedBusTerminals
	@param start : a bus terminal
	@return start and every bus terminal joined to it by bus lines
*/
QList<Terminal *> BusAnalyzer::connectedBusTerminals(Terminal *start)
{
	QList<Terminal *> found;
	if (!isBusTerminal(start)) {
		return found;
	}

	QList<Terminal *> to_visit {start};
	QSet<Terminal *> seen {start};
	while (!to_visit.isEmpty())
	{
		Terminal *terminal = to_visit.takeFirst();
		found << terminal;
		for (Conductor *conductor : terminal->conductors())
		{
			if (!isBusLine(conductor)) {
				continue;
			}
			Terminal *other = conductor->terminal1 == terminal
					? conductor->terminal2
					: conductor->terminal1;
			if (!seen.contains(other)) {
				seen.insert(other);
				to_visit << other;
			}
		}
	}
	return found;
}

/**
	@brief BusAnalyzer::makeBus
	@param bus_terminals : the bus terminals of one bus
	@return the bus made of the elements of bus_terminals and of the
	bus lines between them
*/
BusAnalyzer::Bus BusAnalyzer::makeBus(const QList<Terminal *> &bus_terminals)
{
	Bus bus;
	QSet<Conductor *> lines;
	for (Terminal *terminal : bus_terminals)
	{
		Element *entry = terminal->parentElement();
		if (entry && !bus.entries.contains(entry)) {
			bus.entries << entry;
		}
		for (Conductor *conductor : terminal->conductors())
		{
			if (isBusLine(conductor)) {
				lines.insert(conductor);
			}
		}
	}
	bus.lines = lines.values();

	std::sort(bus.entries.begin(), bus.entries.end(),
		  [](Element *a, Element *b)
	{
		const QPoint pa = a->scenePos().toPoint();
		const QPoint pb = b->scenePos().toPoint();
		if (pa.x() != pb.x()) {
			return pa.x() < pb.x();
		}
		return pa.y() < pb.y();
	});

	QStringList labels;
	for (Element *entry : bus.entries) {
		labels << entryLabel(entry);
	}
	bus.auto_name = labels.join(QLatin1Char('-'));

		//Some entries only have a bus terminal: they say nothing about
		//the number of wires
	for (Element *entry : bus.entries)
	{
		const int members = memberTerminals(entry).size();
		if (members && (!bus.auto_wires || members < bus.auto_wires)) {
			bus.auto_wires = members;
		}
	}

		//Every line should have the same name and number of wires, but
		//another program may write them on some lines only
	for (const Conductor *line : bus.lines)
	{
		if (!line->isBusLine()) {
			continue;
		}
		const ConductorProperties properties = line->properties();
		const QString name = properties.m_bus_name.trimmed();
		if (!name.isEmpty() && !bus.set_names.contains(name)) {
			bus.set_names << name;
		}
		bus.set_wires = qMax(bus.set_wires, properties.m_bus_wires);
	}
	bus.set_names.sort();
	bus.name = bus.set_names.isEmpty() ? bus.auto_name
					   : bus.set_names.first();
	bus.wires = bus.set_wires ? bus.set_wires : bus.auto_wires;
	return bus;
}
