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
#ifndef CONDUCTORBUS_H
#define CONDUCTORBUS_H

#include <QList>

class Conductor;
class QUndoCommand;

/**
	@brief The ConductorBus class
	Edits the buses made of conductors: a trunk conductor, drawn thick,
	and member conductors drawn from their terminals to the ends of the
	trunk. Each action returns an undo command, or nullptr when it can't
	be applied to the given conductors.
*/
class ConductorBus
{
	public:
		enum Action {
			MakeTrunk,	///< one conductor becomes the trunk of a new bus
			AddToBus,	///< conductors join the bus of the selected trunk
			RemoveFromBus,	///< members leave their bus
			Bundle,		///< several conductors become one bus
			Dissolve	///< every conductor of the bus is set free
		};

		static bool canApply(Action action, const QList<Conductor *> &conductors);
		static QUndoCommand *apply(Action action, const QList<Conductor *> &conductors);
		static void separate(const QList<Conductor *> &conductors,
				     bool renew_ids);
};

#endif // CONDUCTORBUS_H
