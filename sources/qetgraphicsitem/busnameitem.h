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
#ifndef BUSNAMEITEM_H
#define BUSNAMEITEM_H

#include <QGraphicsItem>
#include <QTextLayout>

class Conductor;

/**
	@brief The BusNameItem class
	The name and the number of wires of a bus, drawn near the conductor
	which is the trunk of the bus or a bus line: it is the parent item.
	The user can drag it. The position is kept in the properties of the
	conductor, relative to the default position, so the name follows the
	conductor when it moves.
	This item stays at the origin of the conductor: boundingRect() is the
	place of the text in the coordinates of the conductor.
*/
class BusNameItem : public QGraphicsItem
{
	public:
		enum { Type = UserType + 1012 };
		int type() const override { return Type; }

		explicit BusNameItem(Conductor *conductor);

		void busChanged();

		QRectF boundingRect() const override;
		void paint(QPainter *painter,
			   const QStyleOptionGraphicsItem *option,
			   QWidget *widget) override;

	protected:
		void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
		void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
		void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;
		void mouseDoubleClickEvent(
				QGraphicsSceneMouseEvent *event) override;
		void hoverEnterEvent(QGraphicsSceneHoverEvent *event) override;
		void hoverLeaveEvent(QGraphicsSceneHoverEvent *event) override;

	private:
		void updateLayout() const;

		Conductor *m_conductor;
			/// Text and place, made when they are asked for
		mutable bool m_valid = false;
		mutable QString m_text;
		mutable QTextLayout m_layout;
		mutable QRectF m_rect;
		bool m_hovered = false;
		bool m_dragging = false;
			/// Move of the current drag, not yet in the properties
		QPointF m_drag;
};

#endif // BUSNAMEITEM_H
