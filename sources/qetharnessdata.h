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
#ifndef QETHARNESSDATA_H
#define QETHARNESSDATA_H

#include "utils/foreignxml.h"

#include <QJsonObject>
#include <QStringList>

class Conductor;
class QETProject;
class Element;

/**
	@brief The QetHarnessData class
	The settings of QetHarness (another program, which makes the drawings
	of the harnesses) kept in the <qetharness> element of a project file.
	They are only read here: QetHarness is the only one to write them.

	The keys link the settings to the drawing:
	- conductor: "element/terminal|element/terminal", the ends are sorted
	- wire: "C:" + conductors joined by ",", or for a wire inside bus lines
	  "B:" + bus lines joined by "," + ":" + pins joined by ","
	- end: "element/terminal", "housing/pin number", or only "element"
	  (crimp terminal)
	where element and terminal are uuids.
*/
class QetHarnessData
{
	public:
		QetHarnessData() = default;
		explicit QetHarnessData(const QVector<ForeignXml::Block> &blocks);

		bool isPresent() const {return m_present;}
		bool isReadable() const {return m_readable;}
		QString version() const {return m_version;}
		QString rawText() const {return m_raw;}

		QStringList harnesses() const;
		QStringList parts(const QString &harness) const;
		QString harnessName(const QString &harness) const;
		QJsonObject section(const QString &name) const;
		QJsonObject entry(const QString &section_name,
				  const QString &key) const;
		QStringList harnessesOf(const QStringList &elements) const;

		static QString conductorKey(const Conductor *conductor);
		static QString elementOf(const QString &key);
		static bool isBusWire(const QString &wire_key);
		static QStringList conductorsOf(const QString &wire_key);
		static QStringList endsOf(const QString &wire_key);

	private:
		bool m_present = false;
		bool m_readable = false;
		QString m_version;
		QString m_raw;
		QJsonObject m_data;
};

#endif // QETHARNESSDATA_H
