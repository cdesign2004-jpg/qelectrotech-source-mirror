/*
	Copyright 2006-2026 The QElectroTech Team
	This file is part of QElectroTech.

	QElectroTech is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 2 of the License, or
	(at your option) any later version.

	QElectroTech is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with QElectroTech.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef CONDUCTORPROPERTIESDIALOG_H
#define CONDUCTORPROPERTIESDIALOG_H

#include "../conductorproperties.h"

#include <QDialog>

class Conductor;
class ConductorPropertiesWidget;
class QCheckBox;
class QLineEdit;
class QSpinBox;

namespace Ui {
	class ConductorPropertiesDialog;
}

class ConductorPropertiesDialog : public QDialog
{
		Q_OBJECT

	public:
		explicit ConductorPropertiesDialog (
			Conductor *conductor, QWidget *parent = nullptr);
		static void PropertiesDialog (
				Conductor *conductor, QWidget *parent = nullptr);
		~ConductorPropertiesDialog() override;

		ConductorProperties properties() const;
		bool applyAll() const;
		int busWires() const;
		QString busName() const;

	private:
		void addBusGroup(const QString &name, const QString &auto_name,
				 int wires, const QString &auto_wires_text,
				 const ConductorProperties &text_properties);

		Ui::ConductorPropertiesDialog *ui;
		ConductorPropertiesWidget *m_cpw;
			/// Number of wires of the bus of the conductor, or
			/// nullptr if the conductor is not in a bus
		QSpinBox *m_bus_wires_sb = nullptr;
			/// Name of the bus set by the user, or nullptr
		QLineEdit *m_bus_name_le = nullptr;
			/// Size of the text of the name of the bus, or nullptr
		QSpinBox *m_bus_text_size_sb = nullptr;
			/// Show the number of wires after the name, or nullptr
		QCheckBox *m_bus_show_wires_cb = nullptr;
			/// Put the name back to its default place, or nullptr
		QCheckBox *m_bus_text_reset_cb = nullptr;
};

#endif // CONDUCTORPROPERTIESDIALOG_H
