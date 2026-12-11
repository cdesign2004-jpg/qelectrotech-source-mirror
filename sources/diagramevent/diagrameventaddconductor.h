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
#ifndef DIAGRAMEVENTADDCONDUCTOR_H
#define DIAGRAMEVENTADDCONDUCTOR_H

#include "diagrameventinterface.h"

#include <QPointF>
#include <QPointer>

class Terminal;

/**
	@brief The DiagramEventAddConductor class
	Draw a conductor from a terminal clicked by the user: the conductor
	follows the mouse, without holding the button, until the user clicks
	on another terminal. Meanwhile the view can be scrolled, panned with
	the middle button and zoomed with the wheel.
	A click elsewhere, the right button or Escape cancels the conductor.
*/
class DiagramEventAddConductor : public DiagramEventInterface
{
		Q_OBJECT

	public:
		DiagramEventAddConductor(Diagram *diagram, Terminal *start);
		~DiagramEventAddConductor() override;

		void mousePressEvent   (QGraphicsSceneMouseEvent *event) override;
		void mouseMoveEvent    (QGraphicsSceneMouseEvent *event) override;
		void mouseReleaseEvent (QGraphicsSceneMouseEvent *event) override;
		void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;
		void keyPressEvent     (QKeyEvent *event) override;

	private:
		Terminal *terminalAt(const QPointF &pos) const;
		void setHovered(Terminal *terminal);
		void stop();

		QPointer<Terminal> m_start;
		QPointer<Terminal> m_hovered;
};

#endif // DIAGRAMEVENTADDCONDUCTOR_H
