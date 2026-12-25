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
#ifndef ELEMENTOUTSIDEITEM_H
#define ELEMENTOUTSIDEITEM_H

#include <QGraphicsItem>

class Element;

/**
	@brief The ElementOutsideItem class
	Draws the parts of the drawing of an element (the parent item) which
	are outside of its bounding rect, e.g. a text beside it.
	The size of the element is used to move, align, select and paste it: it
	stays the one of its definition. This item is only drawn, the mouse
	does not see it.
*/
class ElementOutsideItem : public QGraphicsItem
{
	public:
		enum { Type = UserType + 1013 };
		int type() const override { return Type; }

		ElementOutsideItem(Element *element, const QRectF &rect);

		QRectF boundingRect() const override;
		QPainterPath shape() const override;
		void paint(QPainter *painter,
			   const QStyleOptionGraphicsItem *option,
			   QWidget *widget) override;

	private:
		Element *m_element;
			/// Place of the whole drawing, outside parts included
		QRectF m_rect;
};

#endif // ELEMENTOUTSIDEITEM_H
