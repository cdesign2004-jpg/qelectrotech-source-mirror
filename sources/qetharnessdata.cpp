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
#include "qetharnessdata.h"

#include "qetgraphicsitem/conductor.h"
#include "qetgraphicsitem/element.h"
#include "qetgraphicsitem/terminal.h"

#include <QDomDocument>
#include <QJsonArray>
#include <QJsonDocument>

/**
	@brief QetHarnessData::QetHarnessData
	@param blocks : the foreign blocks of a project
*/
QetHarnessData::QetHarnessData(const QVector<ForeignXml::Block> &blocks)
{
	for (const ForeignXml::Block &block : blocks)
	{
		if (block.tag != QLatin1String("qetharness")) {
			continue;
		}
		m_present = true;
		m_raw = QString::fromUtf8(block.xml);

		QDomDocument document;
		if (!document.setContent(block.xml)) {
			return;
		}
		const QDomElement root = document.documentElement();
		m_raw = root.text().trimmed();
		m_version = root.attribute(QStringLiteral("version"));

		const QJsonDocument json = QJsonDocument::fromJson(m_raw.toUtf8());
		if (!json.isObject()) {
			return;
		}
		m_data = json.object();
			//A later version may have another meaning
		const QString format = QStringLiteral("QetHarness");
		m_readable = root.attribute(QStringLiteral("format")) == format
				&& m_version == QLatin1String("1")
				&& m_data.value(QStringLiteral("format"))
				   .toString() == format
				&& m_data.value(QStringLiteral("version"))
				   .toInt() == 1;
		return;
	}
}

/**
	@brief QetHarnessData::harnesses
	@return the numbers of the harnesses (W01, W02...), sorted
*/
QStringList QetHarnessData::harnesses() const
{
	return section(QStringLiteral("harnesses")).keys();
}

/**
	@brief QetHarnessData::parts
	@param harness
	@return the uuids of the elements of harness
*/
QStringList QetHarnessData::parts(const QString &harness) const
{
	QStringList list;
	const QJsonArray array = entry(QStringLiteral("harnesses"), harness)
				 .value(QStringLiteral("parts")).toArray();
	for (const QJsonValue &value : array) {
		list << value.toString();
	}
	return list;
}

QString QetHarnessData::harnessName(const QString &harness) const
{
	return entry(QStringLiteral("harnesses"), harness)
			.value(QStringLiteral("name")).toString();
}

/**
	@brief QetHarnessData::section
	@param name : e.g. "wire_spec"
	@return the section, empty if the settings are not readable
*/
QJsonObject QetHarnessData::section(const QString &name) const
{
	return m_readable ? m_data.value(name).toObject() : QJsonObject();
}

QJsonObject QetHarnessData::entry(const QString &section_name,
				  const QString &key) const
{
	return section(section_name).value(key).toObject();
}

/**
	@brief QetHarnessData::harnessesOf
	@param elements : uuids of the elements of a wire or of an end
	@return the harnesses which have the most of these elements. A device
	may be in several harnesses, the element of its other side tells which.
*/
QStringList QetHarnessData::harnessesOf(const QStringList &elements) const
{
	QStringList best;
	int best_count = 1;
	for (const QString &harness : harnesses())
	{
		const QStringList harness_parts = parts(harness);
		int count = 0;
		for (const QString &element : elements) {
			count += harness_parts.contains(element) ? 1 : 0;
		}
		if (count > best_count) {
			best.clear();
			best_count = count;
		}
		if (count == best_count) {
			best << harness;
		}
	}
	return best;
}

/**
	@brief QetHarnessData::conductorKey
	@param conductor
	@return the key of conductor in the settings
*/
QString QetHarnessData::conductorKey(const Conductor *conductor)
{
	QStringList ends;
	for (const Terminal *terminal : {conductor->terminal1,
					 conductor->terminal2})
	{
		const Element *element = terminal->parentElement();
		ends << (element ? element->uuid().toString() : QString())
			+ QLatin1Char('/') + terminal->uuid().toString();
	}
	ends.sort();
	return ends.join(QLatin1Char('|'));
}

/**
	@brief QetHarnessData::elementOf
	@param key : key of an end
	@return the uuid of its element
*/
QString QetHarnessData::elementOf(const QString &key)
{
	return key.section(QLatin1Char('/'), 0, 0);
}

bool QetHarnessData::isBusWire(const QString &wire_key)
{
	return wire_key.startsWith(QLatin1String("B:"));
}

/**
	@brief QetHarnessData::conductorsOf
	@param wire_key
	@return the keys of the conductors (or bus lines) of the wire
*/
QStringList QetHarnessData::conductorsOf(const QString &wire_key)
{
	return wire_key.section(QLatin1Char(':'), 1, 1)
			.split(QLatin1Char(','), Qt::SkipEmptyParts);
}

/**
	@brief QetHarnessData::endsOf
	@param wire_key
	@return the ends to show for the wire: the pins of a wire in a bus, else
	the ends of its conductors
*/
QStringList QetHarnessData::endsOf(const QString &wire_key)
{
	if (isBusWire(wire_key)) {
		return wire_key.section(QLatin1Char(':'), 2)
				.split(QLatin1Char(','), Qt::SkipEmptyParts);
	}
	QStringList ends;
	for (const QString &conductor : conductorsOf(wire_key)) {
		ends << conductor.split(QLatin1Char('|'), Qt::SkipEmptyParts);
	}
	ends.removeDuplicates();
	return ends;
}
