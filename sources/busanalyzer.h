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
	gives "?".
*/
class BusAnalyzer
{
	public:
		struct Bus
		{
			QString name;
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

	private:
		static Bus makeBus(const QList<Terminal *> &bus_terminals);
		static QList<Terminal *> connectedBusTerminals(Terminal *start);
};

#endif // BUSANALYZER_H
