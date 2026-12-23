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
#ifndef BUSANALYZER_H
#define BUSANALYZER_H

#include <QList>
#include <QString>
#include <QStringList>

class Conductor;
class Diagram;
class Element;
class Terminal;

/**
	@brief The BusAnalyzer class
	Finds the buses of a diagram.
	A bus entry is an element with a bus terminal: a terminal whose name
	is one of busTerminalNames() ("Bus" and "HARNESS" by default).
	Its other terminals are the members of the bus, named by their
	terminal name.
	A bus line is a conductor between two bus terminals. The bus entries
	joined by bus lines make one bus.
	The name of a bus is the label of its entries, from left to right
	(then from top to bottom), joined by "-". An entry without label
	gives "?". The user can set another name, and the number of wires:
	they are kept in the properties of the bus lines (m_bus_name and
	m_bus_wires), the same on every line of the bus.
	A bus line put in a bus made of conductors (ConductorBus) belongs to
	that bus for its name and number of wires.
*/
class BusAnalyzer
{
	public:
		struct Bus
		{
				/// The name set by the user, else auto_name
			QString name;
				/// The name made from the labels of the entries
			QString auto_name;
				/// The different names set on the lines, sorted.
				/// More than one: the drawing is not coherent
			QStringList set_names;
				/// The number of wires set by the user, else
				/// auto_wires
			int wires = 0;
				/// The smallest number of members of an entry
			int auto_wires = 0;
				/// The number of wires set on the lines, or 0
			int set_wires = 0;
				/// Entries from left to right, then from top to bottom
			QList<Element *> entries;
			QList<Conductor *> lines;
		};

		static QStringList busTerminalNames();
		static bool isBusTerminal(const Terminal *terminal);
		static bool isBusLine(const Conductor *conductor);
		static QList<Terminal *> memberTerminals(const Element *entry);
		static QString entryLabel(Element *entry);
		static QList<Bus> buses(Diagram *diagram);
		static Bus busOf(Conductor *bus_line);
		static void busChanged(Terminal *bus_terminal);

	private:
		static Bus makeBus(const QList<Terminal *> &bus_terminals);
		static QList<Terminal *> connectedBusTerminals(Terminal *start);
};

#endif // BUSANALYZER_H
