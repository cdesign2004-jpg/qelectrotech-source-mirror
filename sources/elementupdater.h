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
#ifndef ELEMENTUPDATER_H
#define ELEMENTUPDATER_H

#include "ElementsCollection/elementslocation.h"

#include <QList>

class QETProject;

/**
	@brief The ElementUpdater class
	Finds the elements embedded in a project whose definition changed
	in the collections since they were imported, and writes the new
	definitions in the project.
	The elements placed on the diagrams are built again from the new
	definitions the next time the project is opened.
*/
class ElementUpdater
{
	public:
		/**
			@brief The Outdated struct
			An embedded element whose definition differs from the
			one in the collections
		*/
		struct Outdated
		{
				/// The element embedded in the project
			ElementsLocation embedded;
				/// The element in the collections
			ElementsLocation source;
				/// Number of elements placed on the diagrams
			int placed = 0;
				/// Number of conductors connected to a terminal
				/// that the new definition does not have any more
			int lost_conductors = 0;
		};

		static QList<Outdated> outdatedElements(QETProject *project);
		static int update(QETProject *project,
				  const QList<Outdated> &elements);

	private:
		static ElementsLocation sourceOf(const ElementsLocation &embedded);
};

#endif // ELEMENTUPDATER_H
