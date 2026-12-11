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
#include "elementupdater.h"

#include "ElementsCollection/xmlelementcollection.h"
#include "diagram.h"
#include "diagramcontext.h"
#include "factory/elementpicturefactory.h"
#include "qet.h"
#include "qetgraphicsitem/conductor.h"
#include "qetgraphicsitem/element.h"
#include "qetgraphicsitem/terminal.h"
#include "qetproject.h"

#include <QDirIterator>
#include <QSet>

namespace {
const QString IMPORT_PREFIX = QStringLiteral("embed://import/");

/**
	@brief terminalKey
	@return a key for a terminal of an element definition: its
	position and its orientation, the way an element placed on a diagram
	finds its terminals again when it is loaded
*/
QString terminalKey(qreal x, qreal y, int orientation)
{
	return QStringLiteral("%1|%2|%3")
			.arg(QString::number(x, 'f', 3),
			     QString::number(y, 'f', 3))
			.arg(orientation);
}

/**
	@brief definitionTerminals
	@return the keys of the terminals of the element definition.
	An element placed on a diagram saves the docking point of its
	terminals (see Terminal::init()), not their position.
*/
QSet<QString> definitionTerminals(const QDomElement &definition)
{
	QSet<QString> keys;
		//The conductors find their terminals by uuid (or by position
		//in old projects, see Diagram::findTerminal())
	const QDomNodeList with_uuid =
			definition.elementsByTagName(QStringLiteral("terminal"));
	for (int i = 0 ; i < with_uuid.count() ; ++i)
	{
		const QUuid uuid(with_uuid.at(i).toElement().attribute(
					 QStringLiteral("uuid")));
		if (!uuid.isNull()) {
			keys << uuid.toString();
		}
	}

	const QDomNodeList terminals =
			definition.elementsByTagName(QStringLiteral("terminal"));
	for (int i = 0 ; i < terminals.count() ; ++i)
	{
		const QDomElement terminal = terminals.at(i).toElement();
		const Qet::Orientation orientation = Qet::orientationFromString(
					terminal.attribute(QStringLiteral("orientation")));
		QPointF dock(terminal.attribute(QStringLiteral("x")).toDouble(),
			     terminal.attribute(QStringLiteral("y")).toDouble());
		switch (orientation)
		{
			case Qet::North:
				dock += QPointF(0, Terminal::terminalSize);
				break;
			case Qet::East:
				dock += QPointF(-Terminal::terminalSize, 0);
				break;
			case Qet::West:
				dock += QPointF(Terminal::terminalSize, 0);
				break;
			case Qet::South:
				dock += QPointF(0, -Terminal::terminalSize);
				break;
		}
		keys << terminalKey(dock.x(), dock.y(), orientation);
	}
	return keys;
}
}

/**
	@brief ElementUpdater::outdatedElements
	@param project
	@return the elements imported in project found in the collections:
	first the ones whose definition differs from the one in the
	collections, then the placed ones with the same definition
	(changed is false)
*/
QList<ElementUpdater::Outdated> ElementUpdater::outdatedElements(
		QETProject *project)
{
	QList<Outdated> list, same_list;
	if (!project) {
		return list;
	}

	XmlElementCollection *collection = project->embeddedElementCollection();
	for (const ElementsLocation &embedded :
	     collection->elementsLocation(collection->importCategory()))
	{
		if (!embedded.isElement()) {
			continue;
		}
		const ElementsLocation source = sourceOf(embedded);
		if (source.isNull()) {
			continue;
		}

		Outdated outdated;
		outdated.embedded = embedded;
		outdated.source = source;
		outdated.changed = !QETProject::sameElementDefinition(
					   embedded.xml(), source.xml());

		const QSet<QString> new_terminals = definitionTerminals(source.xml());
		for (Diagram *diagram : project->diagrams())
		{
			for (Element *element : diagram->elements())
			{
				if (element->location() != embedded) {
					continue;
				}
				++outdated.placed;
				for (Terminal *terminal : element->terminals())
				{
					QString key = terminal->uuid().isNull()
							? QString() : terminal->uuid().toString();
					if (key.isEmpty())
					{
						QDomDocument doc;
						const QDomElement xml = terminal->toXml(doc);
						key = terminalKey(
							xml.attribute(QStringLiteral("x")).toDouble(),
							xml.attribute(QStringLiteral("y")).toDouble(),
							xml.attribute(QStringLiteral("orientation")).toInt());
					}
					if (outdated.changed
							&& !new_terminals.contains(key)) {
						outdated.lost_conductors +=
								terminal->conductors().size();
					}
				}
			}
		}
		if (outdated.changed) {
			list << outdated;
		} else if (outdated.placed) {
			same_list << outdated;
		}
	}
	return list + same_list;
}

/**
	@brief ElementUpdater::update
	Write the definitions of the collections in the project, for elements.
	@param project
	@param elements
	@param reset_texts : true to create the texts of the placed elements
	again from the new definitions (see Element::resetDynamicTexts())
	@param fill_informations : true to give to the empty informations of
	the placed elements (e.g. the label) the value of the definition.
	The informations of an element are copied from its definition when
	it is placed, then they belong to the element.
	@return the number of definitions written
*/
int ElementUpdater::update(QETProject *project,
			   const QList<Outdated> &elements,
			   bool reset_texts,
			   bool fill_informations)
{
	int count = 0;
	for (const Outdated &outdated : elements)
	{
		if (outdated.embedded.project() != project) {
			continue;
		}
		if (outdated.changed)
		{
			const QUuid old_uuid = outdated.embedded.uuid();
			QDomDocument document;
			document.appendChild(document.importNode(
						     outdated.source.xml(), true));
			if (!outdated.embedded.setXml(document)) {
				continue;
			}
			ElementPictureFactory::instance()->forget(old_uuid);
			ElementPictureFactory::instance()->forget(
						outdated.embedded.uuid());
		}

		if (!reset_texts && !fill_informations) {
			count += outdated.changed ? 1 : 0;
			continue;
		}
		++count;
		const QDomElement definition = outdated.embedded.xml();
		DiagramContext definition_informations;
		definition_informations.fromXml(
				definition.firstChildElement(
					QStringLiteral("elementInformations")),
				QStringLiteral("elementInformation"));
		for (Diagram *diagram : project->diagrams())
		{
			for (Element *element : diagram->elements())
			{
				if (element->location() != outdated.embedded) {
					continue;
				}
				if (fill_informations) {
					fillInformations(element, definition_informations);
				}
				if (reset_texts) {
					element->resetDynamicTexts(definition);
				}
			}
		}
	}
	if (count) {
		project->setModified(true);
	}
	return count;
}

/**
	@brief ElementUpdater::fillInformations
	Give to the empty informations of element the value they have in
	definition_informations.
	@param element
	@param definition_informations
*/
void ElementUpdater::fillInformations(
		Element *element,
		const DiagramContext &definition_informations)
{
	DiagramContext informations = element->elementInformations();
	bool changed = false;
	for (const QString &key : definition_informations.keys())
	{
		const QVariant value = definition_informations.value(key);
		if (value.toString().trimmed().isEmpty()
				|| !informations.value(key).toString().isEmpty()) {
			continue;
		}
		informations.addValue(key, value,
				      definition_informations.keyMustShow(key));
		changed = true;
	}
	if (changed) {
		element->setElementInformations(informations);
	}
}

/**
	@brief ElementUpdater::sourceOf
	An element imported from a collection is embedded at the same path
	under "import", but the collection it comes from is not kept.
	The element at the same path in the custom, company then common
	collection is its source; the one with the same uuid first.
	If there is none, the element with the same uuid in the custom or
	company collection (it may have been moved or renamed).
	@param embedded
	@return the source of embedded, or a null location
*/
ElementsLocation ElementUpdater::sourceOf(const ElementsLocation &embedded)
{
	const QString path = embedded.collectionPath();
	if (!path.startsWith(IMPORT_PREFIX)) {
		return ElementsLocation();
	}
	const QString relative = path.mid(IMPORT_PREFIX.size());
	const QUuid uuid = embedded.uuid();
	const QStringList collections {QStringLiteral("custom://"),
				       QStringLiteral("company://"),
				       QStringLiteral("common://")};

	ElementsLocation first;
	for (const QString &collection : collections)
	{
		ElementsLocation location(collection + relative);
		if (!location.exist()) {
			continue;
		}
		if (!uuid.isNull() && location.uuid() == uuid) {
			return location;
		}
		if (first.isNull()) {
			first = location;
		}
	}
	if (!first.isNull() || uuid.isNull()) {
		return first;
	}

	for (const QString &collection : collections.mid(0, 2))
	{
		const QString root = ElementsLocation(collection).fileSystemPath();
		if (root.isEmpty()) {
			continue;
		}
		QDirIterator it(root, {QStringLiteral("*.elmt")}, QDir::Files,
				QDirIterator::Subdirectories);
		while (it.hasNext())
		{
			const QString file = it.next();
			ElementsLocation location(
				collection + QDir(root).relativeFilePath(file));
			if (location.uuid() == uuid) {
				return location;
			}
		}
	}
	return ElementsLocation();
}
