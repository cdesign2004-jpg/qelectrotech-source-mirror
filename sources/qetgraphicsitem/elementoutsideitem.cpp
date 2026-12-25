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
#include "elementoutsideitem.h"

#include "element.h"

#include <QPainter>

/**
	@brief ElementOutsideItem::ElementOutsideItem
	@param element : the parent item
	@param rect : place of the whole drawing of element
*/
ElementOutsideItem::ElementOutsideItem(Element *element, const QRectF &rect) :
	QGraphicsItem(element),
	m_element(element),
	m_rect(rect)
{
	setAcceptedMouseButtons(Qt::NoButton);
	setCacheMode(element->cacheMode());
}

QRectF ElementOutsideItem::boundingRect() const
{
	return m_rect;
}

/**
	@brief ElementOutsideItem::shape
	@return an empty path: a click goes to the items below
*/
QPainterPath ElementOutsideItem::shape() const
{
	return QPainterPath();
}

/**
	@brief ElementOutsideItem::paint
	@param painter
	@param option
	@param widget
*/
void ElementOutsideItem::paint(QPainter *painter,
			       const QStyleOptionGraphicsItem *option,
			       QWidget *widget)
{
	Q_UNUSED(widget)
		//The element draws the inside
	QPainterPath outside;
	outside.addRect(m_rect);
	outside.addRect(m_element->pictureRect() & m_rect);
	painter->save();
	painter->setClipPath(outside, Qt::IntersectClip);
	m_element->drawPicture(painter, option);
	painter->restore();
}
