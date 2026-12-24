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
#ifndef FOREIGNXML_H
#define FOREIGNXML_H

#include <QByteArray>
#include <QStringList>
#include <QVector>

/**
	@brief The ForeignXml class
	The children of the <project> element of a .qet file that QElectroTech
	does not know, e.g. <qetharness>, written by another program.
	They are taken out of the text of the file and put back as they are,
	never parsed and written again, so not a character of them changes.
	Line ends are always "\n", as QElectroTech writes them.
*/
class ForeignXml
{
	public:
			/// An element, from its "<" to its last ">"
		struct Block
		{
			QString tag;
			QByteArray xml;
			bool operator==(const Block &other) const {
				return tag == other.tag && xml == other.xml;
			}
			bool operator!=(const Block &other) const {
				return !(*this == other);
			}
		};

			/// The content of a file, separated
		struct Content
		{
				/// False if the text is not a project
			bool valid = false;
			QVector<Block> blocks;
				/// The file without the blocks
			QByteArray rest;
		};

		static Content split(const QByteArray &file);
		static QByteArray insert(const QByteArray &project,
					 const QVector<Block> &blocks);
		static QVector<Block> merge(const QVector<Block> &old_blocks,
					    const QVector<Block> &new_blocks);
};

#endif // FOREIGNXML_H
