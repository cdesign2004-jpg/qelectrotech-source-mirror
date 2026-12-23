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
#include "busnameitem.h"

#include "../QPropertyUndoCommand/qpropertyundocommand.h"
#include "../diagram.h"
#include "conductor.h"

#include <QApplication>
#include <QCoreApplication>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QTimer>

/**
	@brief BusNameItem::BusNameItem
	@param conductor : the trunk of a bus or a bus line
*/
BusNameItem::BusNameItem(Conductor *conductor) :
	QGraphicsItem(conductor),
	m_conductor(conductor)
{
	setAcceptHoverEvents(true);
	setCursor(Qt::SizeAllCursor);
}

/**
	@brief BusNameItem::busChanged
	The name, the path or the properties of the conductor changed
*/
void BusNameItem::busChanged()
{
		//Already known by the scene. The text must not be read here:
		//this may be called while the elements of the bus are deleted
	if (!m_valid) {
		return;
	}
	prepareGeometryChange();
	m_valid = false;
	update();
}

/**
	@brief BusNameItem::updateLayout
*/
void BusNameItem::updateLayout() const
{
	if (m_valid) {
		return;
	}
	m_valid = true;
	m_rect = QRectF();

	const ConductorProperties properties = m_conductor->properties();
	bool vertical = false;
	QPointF anchor;
	m_text = m_conductor->busCaption();
	if (m_text.isEmpty()
			|| !m_conductor->busNameAnchor(anchor, vertical)) {
		m_text.clear();
		return;
	}

	QFont font = QApplication::font();
	font.setPointSize(properties.m_bus_text_size);
	m_layout.setFont(font);
	m_layout.setText(m_text);
	m_layout.beginLayout();
	m_layout.createLine();
	m_layout.endLayout();
	const QSizeF size(m_layout.lineAt(0).naturalTextWidth(),
			  m_layout.lineAt(0).height());

		//Above the line, or on its right where it is vertical, else
		//the thick line would hide the name
	const QPointF top_left = vertical
			? QPointF(anchor.x() + 6,
				  anchor.y() - size.height() / 2)
			: QPointF(anchor.x() - size.width() / 2,
				  anchor.y() - 4 - size.height());
	m_rect = QRectF(top_left + properties.m_bus_text_offset + m_drag, size);
}

/**
	@brief BusNameItem::boundingRect
	@return
*/
QRectF BusNameItem::boundingRect() const
{
	updateLayout();
	return m_rect.isEmpty() ? QRectF() : m_rect.adjusted(-2, -1, 2, 1);
}

/**
	@brief BusNameItem::paint
	@param painter
	@param option
	@param widget
*/
void BusNameItem::paint(QPainter *painter,
			const QStyleOptionGraphicsItem *option,
			QWidget *widget)
{
	Q_UNUSED(option)
	Q_UNUSED(widget)
	updateLayout();

		//E.g. a member of the bus was deleted: the size of the item
		//can't change while it is drawn
	if (m_conductor->busCaption() != m_text)
	{
		QPointer<Conductor> conductor(m_conductor);
		QTimer::singleShot(0, m_conductor, [conductor]() {
			if (conductor) {
				conductor->busNameChanged();
			}
		});
	}
	if (m_text.isEmpty()) {
		return;
	}

	painter->save();
	painter->setPen(m_conductor->drawnColor());
	painter->setBrush(Qt::NoBrush);
	m_layout.draw(painter, m_rect.topLeft());
	if (m_hovered || m_dragging)
	{
		QPen pen(Qt::darkGray, 0, Qt::DashLine);
		painter->setPen(pen);
		painter->drawRect(m_rect.adjusted(-1, 0, 1, 0));
	}
	painter->restore();
}

/**
	@brief BusNameItem::mousePressEvent
	A click selects the conductor, like a click on the line
	@param event
*/
void BusNameItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
	event->accept();
	m_dragging = false;
	m_drag = QPointF();
	if (event->button() == Qt::LeftButton)
	{
		if (event->modifiers() & Qt::ControlModifier) {
			m_conductor->setSelected(!m_conductor->isSelected());
		}
		else if (!m_conductor->isSelected())
		{
			if (scene()) {
				scene()->clearSelection();
			}
			m_conductor->setSelected(true);
		}
	}
}

/**
	@brief BusNameItem::mouseMoveEvent
	@param event
*/
void BusNameItem::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
	Diagram *diagram = m_conductor->diagram();
	if (!(event->buttons() & Qt::LeftButton)
			|| !diagram || diagram->isReadOnly()) {
		return;
	}
	if (!m_dragging)
	{
		const QPoint moved = event->screenPos()
				- event->buttonDownScreenPos(Qt::LeftButton);
		if (moved.manhattanLength()
				< QApplication::startDragDistance()) {
			return;
		}
		m_dragging = true;
	}
	busChanged();
	m_drag = event->pos() - event->buttonDownPos(Qt::LeftButton);
}

/**
	@brief BusNameItem::mouseReleaseEvent
	@param event
*/
void BusNameItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
	if (event->button() != Qt::LeftButton || !m_dragging) {
		return;
	}
	busChanged();
	const QPointF drag = m_drag;
	m_dragging = false;
	m_drag = QPointF();

	Diagram *diagram = m_conductor->diagram();
	if (!diagram || drag.isNull()) {
		return;
	}
	ConductorProperties properties = m_conductor->properties();
	QVariant old_value, new_value;
	old_value.setValue(properties);
		//Whole pixels: the file keeps the exact value
	properties.m_bus_text_offset =
			QPointF((properties.m_bus_text_offset + drag).toPoint());
	new_value.setValue(properties);
	auto undo = new QPropertyUndoCommand(m_conductor, "properties",
					     old_value, new_value);
	undo->setText(QCoreApplication::translate("BusNameItem",
						  "Move the name of a bus"));
	diagram->undoStack().push(undo);
}

/**
	@brief BusNameItem::mouseDoubleClickEvent
	@param event
*/
void BusNameItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
	event->accept();
	m_conductor->editProperty();
}

/**
	@brief BusNameItem::hoverEnterEvent
	@param event
*/
void BusNameItem::hoverEnterEvent(QGraphicsSceneHoverEvent *event)
{
	Q_UNUSED(event)
	m_hovered = true;
	update();
}

/**
	@brief BusNameItem::hoverLeaveEvent
	@param event
*/
void BusNameItem::hoverLeaveEvent(QGraphicsSceneHoverEvent *event)
{
	Q_UNUSED(event)
	m_hovered = false;
	update();
}
