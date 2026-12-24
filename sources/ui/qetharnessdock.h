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
#ifndef QETHARNESSDOCK_H
#define QETHARNESSDOCK_H

#include "../qetharnessdata.h"

#include <QDockWidget>
#include <QHash>
#include <QPointer>
#include <QTimer>

class Diagram;
class QETProject;
class QLabel;
class QPlainTextEdit;
class QTabWidget;
class QTextBrowser;
class QTreeWidget;
class QTreeWidgetItem;

/**
	@brief The QetHarnessDock class
	Shows the settings of QetHarness of the current project, read only:
	the harnesses, the settings of the harness clicked in the list, and the
	settings of the elements and conductors selected in the diagram.
*/
class QetHarnessDock : public QDockWidget
{
		Q_OBJECT

	public:
		explicit QetHarnessDock(QWidget *parent = nullptr);

		void setProject(QETProject *project);
		void setDiagram(Diagram *diagram);

	signals:
			/// Select these elements of the project
			/// @param show : scroll the view to them
		void elementsActivated(const QList<Element *> &elements,
				       bool show);

	protected:
		void showEvent(QShowEvent *event) override;

	private:
			/// What the drawing has, to resolve the keys
		struct Drawing
		{
			QHash<QString, Element *> elements;
			QHash<QString, Conductor *> conductors;
		};

		void reload();
		void fillHarnesses();
		void fillDetails();
		void fillSelection();
		void activateHarness(bool show);
		Drawing drawing() const;
		QString elementText(const Drawing &drawing,
				    const QString &uuid) const;
		QString endText(const Drawing &drawing, const QString &key) const;
		QStringList harnessesOfEnd(const Drawing &drawing,
					   const QString &key) const;
		QString harnessText(const QString &harness) const;
		QStringList endSettings(const QString &key) const;
		static QString wireText(const QJsonObject &spec);
		static QString twistText(const QJsonObject &spec);
		static QString endSpecText(const QJsonObject &spec);

		QPointer<QETProject> m_project;
			/// Only compared: it may be deleted
		const void *m_shown_project = nullptr;
		QPointer<Diagram> m_diagram;
		QetHarnessData m_data;
			/// The settings or the project changed while hidden
		bool m_dirty = true;
		QString m_harness;

		QLabel *m_message = nullptr;
		QTabWidget *m_tabs = nullptr;
		QWidget *m_harness_page = nullptr;
		QTreeWidget *m_harness_tree = nullptr;
		QTreeWidget *m_details_tree = nullptr;
		QTextBrowser *m_selection_view = nullptr;
		QPlainTextEdit *m_raw_view = nullptr;
		QTimer m_selection_timer;
};

#endif // QETHARNESSDOCK_H
