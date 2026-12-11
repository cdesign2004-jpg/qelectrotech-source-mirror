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
#include "diagrameventaddconductor.h"

#include "../diagram.h"
#include "../qetgraphicsitem/terminal.h"

#include <QGraphicsSceneMouseEvent>
#include <QKeyEvent>

/**
	@brief DiagramEventAddConductor::DiagramEventAddConductor
	@param diagram
	@param start : the terminal the conductor starts from
*/
DiagramEventAddConductor::DiagramEventAddConductor(Diagram *diagram,
						   Terminal *start) :
	DiagramEventInterface(diagram),
	m_start(start)
{
	m_running = true;
	m_diagram->setConductor(true);
}

/**
	@brief DiagramEventAddConductor::~DiagramEventAddConductor
*/
DiagramEventAddConductor::~DiagramEventAddConductor()
{
	setHovered(nullptr);
	if (m_diagram) {
		m_diagram->setConductor(false);
	}
}

/**
	@brief DiagramEventAddConductor::mousePressEvent
	Left click on a terminal: link it to the start terminal.
	Any other click: cancel the conductor.
	@param event
*/
void DiagramEventAddConductor::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
		//Let the view be panned with the middle button
	if (event->button() == Qt::MiddleButton) {
		return;
	}
	event->setAccepted(true);

	Terminal *terminal = terminalAt(event->scenePos());
	if (event->button() == Qt::LeftButton
			&& m_start
			&& terminal
			&& terminal != m_start)
	{
		if (!m_start->canBeLinkedTo(terminal)) {
			return; //Wait for a terminal it can be linked to
		}
		Terminal *start = m_start;
		stop();
		start->linkTo(terminal);
		emit finish();
		return;
	}
	if (terminal == m_start) {
		return;
	}

	stop();
	emit finish();
}

/**
	@brief DiagramEventAddConductor::mouseMoveEvent
	The conductor follows the mouse, the terminal under the mouse shows
	whether the conductor can be linked to it.
	@param event
*/
void DiagramEventAddConductor::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
	if (!m_start) {
		stop();
		emit finish();
		return;
	}
	if (event->buttons() & Qt::MiddleButton) {
		return;
	}
	event->setAccepted(true);
	m_diagram->setConductorStop(event->scenePos());

	Terminal *terminal = terminalAt(event->scenePos());
	setHovered(terminal != m_start ? terminal : nullptr);
}

/**
	@brief DiagramEventAddConductor::mouseReleaseEvent
	@param event
*/
void DiagramEventAddConductor::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
	if (event->button() != Qt::MiddleButton) {
		event->setAccepted(true);
	}
}

/**
	@brief DiagramEventAddConductor::mouseDoubleClickEvent
	@param event
*/
void DiagramEventAddConductor::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
	event->setAccepted(true);
}

/**
	@brief DiagramEventAddConductor::keyPressEvent
	Escape cancels the conductor
	@param event
*/
void DiagramEventAddConductor::keyPressEvent(QKeyEvent *event)
{
	if (event->key() == Qt::Key_Escape)
	{
		event->setAccepted(true);
		stop();
		emit finish();
	}
}

/**
	@brief DiagramEventAddConductor::terminalAt
	@param pos : a scene position
	@return the terminal at pos, or nullptr
*/
Terminal *DiagramEventAddConductor::terminalAt(const QPointF &pos) const
{
	if (!m_diagram) {
		return nullptr;
	}
	for (QGraphicsItem *item : m_diagram->items(pos))
	{
		if (Terminal *terminal = qgraphicsitem_cast<Terminal *>(item)) {
			return terminal;
		}
	}
	return nullptr;
}

/**
	@brief DiagramEventAddConductor::setHovered
	@param terminal : the terminal under the mouse, or nullptr
*/
void DiagramEventAddConductor::setHovered(Terminal *terminal)
{
	if (m_hovered == terminal) {
		return;
	}
	if (m_hovered) {
		m_hovered->clearLinkFeedback();
	}
	m_hovered = terminal;
	if (m_hovered && m_start) {
		m_hovered->showLinkFeedback(m_start);
	}
}

/**
	@brief DiagramEventAddConductor::stop
	Remove the conductor preview
*/
void DiagramEventAddConductor::stop()
{
	m_running = false;
	setHovered(nullptr);
	if (m_diagram) {
		m_diagram->setConductor(false);
	}
}
