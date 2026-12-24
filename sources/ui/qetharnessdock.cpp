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
#include "qetharnessdock.h"

#include "../diagram.h"
#include "../diagramcontent.h"
#include "../qetgraphicsitem/conductor.h"
#include "../qetgraphicsitem/element.h"
#include "../qetgraphicsitem/terminal.h"
#include "../qetproject.h"

#include <QFontDatabase>
#include <QHeaderView>
#include <QJsonDocument>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {

const int UuidRole = Qt::UserRole;
	/// More selected items are not detailed
const int max_selection = 5;

QString value(const QJsonObject &object, const char *key)
{
	return object.value(QLatin1String(key)).toVariant().toString();
}

QTreeWidgetItem *addRow(QTreeWidgetItem *parent, const QString &name,
			const QString &text, bool in_drawing = true)
{
	auto item = new QTreeWidgetItem(parent, {name, text});
	item->setToolTip(0, name);
	item->setToolTip(1, text);
	if (!in_drawing)
	{
		item->setForeground(0, Qt::gray);
		item->setForeground(1, Qt::gray);
	}
	return item;
}

}

/**
	@brief QetHarnessDock::QetHarnessDock
	@param parent
*/
QetHarnessDock::QetHarnessDock(QWidget *parent) :
	QDockWidget(QStringLiteral("QetHarness"), parent)
{
	setObjectName(QStringLiteral("qetharness_dock_widget"));

	m_message = new QLabel(this);
	m_message->setWordWrap(true);
	m_message->setMargin(6);

	m_harness_tree = new QTreeWidget(this);
	m_harness_tree->setHeaderLabels({tr("No."), tr("Name"), tr("Parts"),
					 tr("Wire"), tr("Cable"), tr("Twist")});
	m_harness_tree->setRootIsDecorated(false);
	m_harness_tree->setAlternatingRowColors(true);
	m_harness_tree->setToolTip(tr("A click selects the parts of the harness "
				      "in the diagram, a double click also shows "
				      "them"));
	connect(m_harness_tree, &QTreeWidget::currentItemChanged, this,
		[this](QTreeWidgetItem *item) {
		m_harness = item ? item->text(0) : QString();
		fillDetails();
	});
	connect(m_harness_tree, &QTreeWidget::itemClicked, this,
		[this]() {activateHarness(false);});
	connect(m_harness_tree, &QTreeWidget::itemDoubleClicked, this,
		[this]() {activateHarness(true);});

	m_details_tree = new QTreeWidget(this);
	m_details_tree->setHeaderLabels({tr("Item"), tr("Setting")});
	m_details_tree->setAlternatingRowColors(true);
	m_details_tree->setExpandsOnDoubleClick(false);
	connect(m_details_tree, &QTreeWidget::itemDoubleClicked, this,
		[this](QTreeWidgetItem *item)
	{
		const QString uuid = item->data(0, UuidRole).toString();
		if (Element *element = drawing().elements.value(uuid)) {
			emit elementsActivated({element}, true);
		}
	});

	m_selection_view = new QTextBrowser(this);
	m_selection_view->setPlaceholderText(
				tr("Select an element or a conductor in the "
				   "diagram to see its settings"));

	auto splitter = new QSplitter(Qt::Horizontal, this);
		//One above the other when the dock is narrow
	connect(this, &QDockWidget::dockLocationChanged, splitter,
		[splitter](Qt::DockWidgetArea area) {
		const bool side = area == Qt::LeftDockWidgetArea
				|| area == Qt::RightDockWidgetArea;
		splitter->setOrientation(side ? Qt::Vertical : Qt::Horizontal);
	});
	splitter->addWidget(m_harness_tree);
	splitter->addWidget(m_details_tree);
	splitter->addWidget(m_selection_view);
	splitter->setStretchFactor(0, 3);
	splitter->setStretchFactor(1, 4);
	splitter->setStretchFactor(2, 2);
	m_harness_page = splitter;

	m_raw_view = new QPlainTextEdit(this);
	m_raw_view->setReadOnly(true);
	m_raw_view->setLineWrapMode(QPlainTextEdit::NoWrap);
	m_raw_view->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

	m_tabs = new QTabWidget(this);
	m_tabs->addTab(m_harness_page, tr("Harnesses"));
	m_tabs->addTab(m_raw_view, tr("Raw JSON"));

	auto widget = new QWidget(this);
	auto layout = new QVBoxLayout(widget);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(m_message);
	layout->addWidget(m_tabs, 1);
	setWidget(widget);

		//The selection changes many times in a row when several items
		//are selected
	m_selection_timer.setSingleShot(true);
	m_selection_timer.setInterval(50);
	connect(&m_selection_timer, &QTimer::timeout,
		this, &QetHarnessDock::fillSelection);
}

/**
	@brief QetHarnessDock::setProject
	@param project : the current project, may be nullptr
*/
void QetHarnessDock::setProject(QETProject *project)
{
		//m_project is null when the project shown was deleted
	if (project == m_shown_project && (m_project || !project)) {
		return;
	}
	m_shown_project = project;
	if (m_project) {
		disconnect(m_project, nullptr, this, nullptr);
	}
	m_project = project;
	m_diagram.clear();
	if (project)
	{
		connect(project, &QETProject::foreignBlocksChanged,
			this, &QetHarnessDock::reload);
	}
	reload();
}

/**
	@brief QetHarnessDock::setDiagram
	The selection of diagram, the current one, changed
	@param diagram
*/
void QetHarnessDock::setDiagram(Diagram *diagram)
{
	m_diagram = diagram;
	if (isVisible()) {
		m_selection_timer.start();
	}
}

void QetHarnessDock::showEvent(QShowEvent *event)
{
	QDockWidget::showEvent(event);
	if (m_dirty) {
		reload();
	}
	m_selection_timer.start();
}

/**
	@brief QetHarnessDock::reload
	Read the settings of the project again
*/
void QetHarnessDock::reload()
{
	m_dirty = !isVisible();
	if (m_dirty) {
		return;
	}
	m_data = m_project ? QetHarnessData(m_project->foreignBlocks())
			   : QetHarnessData();

	QString message;
	if (!m_project) {
		message = tr("No project is open");
	} else if (!m_data.isPresent()) {
		message = tr("This .qet file has no settings of QetHarness");
	} else if (!m_data.isReadable()) {
		message = tr("These settings (version %1) can't be read by this "
			     "QElectroTech: only their text is shown")
			  .arg(m_data.version().isEmpty()
			       ? QStringLiteral("?") : m_data.version());
	}
	m_message->setText(message);
	m_message->setVisible(!message.isEmpty());
	m_tabs->setVisible(m_data.isPresent());
	if (m_data.isPresent())
	{
			//Leave the raw text shown because of unreadable settings
		const bool was_readable = m_tabs->isTabEnabled(0);
		m_tabs->setTabEnabled(0, m_data.isReadable());
		if (!m_data.isReadable()) {
			m_tabs->setCurrentIndex(1);
		} else if (!was_readable) {
			m_tabs->setCurrentIndex(0);
		}
	}

		//QetHarness writes it indented: keep its order of the keys
	QString raw = m_data.rawText();
	if (!raw.contains(QLatin1Char('\n')))
	{
		const QJsonDocument json = QJsonDocument::fromJson(raw.toUtf8());
		if (!json.isNull()) {
			raw = QString::fromUtf8(json.toJson());
		}
	}
	m_raw_view->setPlainText(raw);

	fillHarnesses();
	m_selection_timer.start();
}

/**
	@brief QetHarnessDock::fillHarnesses
*/
void QetHarnessDock::fillHarnesses()
{
	const QString current = m_harness;
	m_harness_tree->clear();
	QTreeWidgetItem *current_item = nullptr;
	for (const QString &harness : m_data.harnesses())
	{
		const QJsonObject spec = m_data.entry(
					QStringLiteral("harness_spec"), harness);
		auto item = new QTreeWidgetItem(m_harness_tree, {
			harness,
			m_data.harnessName(harness),
			QString::number(m_data.parts(harness).size()),
			wireText(spec),
			value(spec, "cable"),
			twistText(spec)});
		if (harness == current) {
			current_item = item;
		}
	}
	for (int i = 0 ; i < m_harness_tree->columnCount() ; ++i) {
		m_harness_tree->resizeColumnToContents(i);
	}
	m_harness_tree->setCurrentItem(
				current_item ? current_item
					     : m_harness_tree->topLevelItem(0));
	fillDetails();
}

/**
	@brief QetHarnessDock::fillDetails
	Show the settings of the current harness
*/
void QetHarnessDock::fillDetails()
{
	m_details_tree->clear();
	if (m_harness.isEmpty() || !m_data.isReadable()) {
		return;
	}
	const Drawing items = drawing();
	const auto section = [this](const QString &title) {
		auto item = new QTreeWidgetItem(m_details_tree, {title});
		QFont font = item->font(0);
		font.setBold(true);
		item->setFont(0, font);
		return item;
	};
	const auto endSection = [](QTreeWidgetItem *item) {
		item->setText(0, QStringLiteral("%1 (%2)").arg(item->text(0))
			      .arg(item->childCount()));
		item->setExpanded(true);
	};
	const QString missing = tr("not in the drawing");

	auto parts = section(tr("Parts"));
	for (const QString &uuid : m_data.parts(m_harness))
	{
		Element *element = items.elements.value(uuid);
		QString place = missing;
		if (element)
		{
			place = tr("Folio %1").arg(m_project->folioIndex(
							   element->diagram()) + 1);
			if (!element->name().isEmpty()) {
				place += QStringLiteral(" - ") + element->name();
			}
		}
		auto item = addRow(parts, elementText(items, uuid), place, element);
		item->setData(0, UuidRole, uuid);
	}
	endSection(parts);

	auto wires = section(tr("Settings of the wires"));
	const QJsonObject wire_specs = m_data.section(QStringLiteral("wire_spec"));
	for (const QString &key : wire_specs.keys())
	{
		const QStringList conductors = QetHarnessData::conductorsOf(key);
		QStringList elements;
		bool in_drawing = !conductors.isEmpty();
		for (const QString &conductor : conductors)
		{
			in_drawing &= items.conductors.contains(conductor);
			for (const QString &end : conductor.split(QLatin1Char('|'))) {
				elements << QetHarnessData::elementOf(end);
			}
		}
		if (!m_data.harnessesOf(elements).contains(m_harness)) {
			continue;
		}
		QStringList ends;
		for (const QString &end : QetHarnessData::endsOf(key)) {
			ends << endText(items, end);
		}
		QString text = wireText(wire_specs.value(key).toObject());
		if (!in_drawing) {
			text += QStringLiteral(" (%1)").arg(missing);
		}
		addRow(wires, ends.join(QStringLiteral(" - ")), text, in_drawing);
	}
	endSection(wires);

	auto ends = section(tr("End treatments"));
	QStringList end_keys = m_data.section(QStringLiteral("end_spec")).keys()
			+ m_data.section(QStringLiteral("contact_spec")).keys()
			+ m_data.section(QStringLiteral("terminal_spec")).keys();
	end_keys.removeDuplicates();
	for (const QString &key : end_keys)
	{
		if (!harnessesOfEnd(items, key).contains(m_harness)) {
			continue;
		}
		const QString uuid = QetHarnessData::elementOf(key);
		auto item = addRow(ends, endText(items, key),
				   endSettings(key).join(QStringLiteral(" / ")),
				   items.elements.contains(uuid));
		item->setData(0, UuidRole, uuid);
	}
	endSection(ends);

	auto info = section(tr("Drawing information"));
	const QJsonObject drawing_info = m_data.entry(
				QStringLiteral("drawing_info"), m_harness);
	const QVector<QPair<const char *, QString>> fields {
		{"part_no", tr("Part number")}, {"title", tr("Title")},
		{"revision", tr("Revision")}, {"date", tr("Date")},
		{"revision_note", tr("Revision note")},
		{"drawn_by", tr("Drawn by")}, {"checked_by", tr("Checked by")},
		{"approved_by", tr("Approved by")}, {"notes", tr("Notes")}
	};
	for (const auto &field : fields)
	{
		const QString text = value(drawing_info, field.first);
		if (!text.isEmpty()) {
			addRow(info, field.second, text);
		}
	}
	if (!info->childCount()) {
		addRow(info, tr("Automatic"), QString(), false);
	}
	info->setExpanded(true);

	m_details_tree->resizeColumnToContents(0);
}

/**
	@brief QetHarnessDock::fillSelection
	Show the settings of the items selected in the diagram
*/
void QetHarnessDock::fillSelection()
{
	QStringList html;
	const auto add = [&html](const QString &title, const QStringList &lines)
	{
		QStringList escaped;
		for (const QString &line : lines) {
			escaped << line.toHtmlEscaped();
		}
		html << QStringLiteral("<p><b>%1</b><br/>%2</p>")
			.arg(title.toHtmlEscaped(),
			     escaped.join(QStringLiteral("<br/>")));
	};

	if (m_diagram && m_project && m_data.isReadable()
			&& m_diagram->project() == m_project)
	{
		const Drawing items = drawing();
		const DiagramContent content(m_diagram, true);
		const QList<Element *> elements = content.m_elements;
		const QList<Conductor *> conductors = content.conductors(
					DiagramContent::AnyConductor);
		int count = 0;
		for (Element *element : elements)
		{
			if (++count > max_selection) {
				break;
			}
			const QString uuid = element->uuid().toString();
			QStringList lines;
			for (const QString &harness : m_data.harnesses()) {
				if (m_data.parts(harness).contains(uuid)) {
					lines << harnessText(harness);
				}
			}
			if (lines.isEmpty()) {
				lines << tr("In no harness");
			}
			QStringList keys =
				m_data.section(QStringLiteral("end_spec")).keys()
				+ m_data.section(QStringLiteral("contact_spec")).keys()
				+ m_data.section(QStringLiteral("terminal_spec")).keys();
			keys.removeDuplicates();
			for (const QString &key : keys)
			{
				if (QetHarnessData::elementOf(key) == uuid) {
					lines << endText(items, key)
						 + QStringLiteral(": ")
						 + endSettings(key).join(
							 QStringLiteral(" / "));
				}
			}
			add(elementText(items, uuid), lines);
		}
		const QJsonObject wires = m_data.section(QStringLiteral("wire_spec"));
		for (Conductor *conductor : conductors)
		{
				//The conductors of a selected element are not
				//selected themselves
			if (!conductor->isSelected()) {
				continue;
			}
			if (++count > max_selection) {
				break;
			}
			const QString key = QetHarnessData::conductorKey(conductor);
			const QStringList ends = key.split(QLatin1Char('|'));
			QStringList lines, titles, uuids;
			for (const QString &end : ends) {
				titles << endText(items, end);
				uuids << QetHarnessData::elementOf(end);
			}
			for (const QString &harness : m_data.harnessesOf(uuids))
			{
				lines << harnessText(harness);
				const QString text = wireText(m_data.entry(
					QStringLiteral("harness_spec"), harness));
				if (!text.isEmpty()) {
					lines << tr("Default of the harness: %1").arg(text);
				}
			}
			for (const QString &wire : wires.keys())
			{
				if (!QetHarnessData::conductorsOf(wire).contains(key)) {
					continue;
				}
				const QString text = wireText(wires.value(wire).toObject());
				if (QetHarnessData::isBusWire(wire))
				{
					QStringList pins;
					for (const QString &pin : QetHarnessData::endsOf(wire)) {
						pins << endText(items, pin);
					}
					lines << pins.join(QStringLiteral(" - "))
						 + QStringLiteral(": ") + text;
				} else {
					lines << tr("This wire: %1").arg(text);
				}
			}
			for (const Terminal *terminal : {conductor->terminal1,
							 conductor->terminal2})
			{
				const Element *element = terminal->parentElement();
				if (!element) {
					continue;
				}
				const QString uuid = element->uuid().toString();
				QStringList end_keys {
					uuid + QLatin1Char('/')
						+ terminal->uuid().toString(),
					uuid + QLatin1Char('/') + terminal->name(),
					uuid};
				end_keys.removeDuplicates();
				for (const QString &end_key : end_keys)
				{
					const QStringList settings = endSettings(end_key);
					if (!settings.isEmpty()) {
						lines << endText(items, end_key)
							 + QStringLiteral(": ")
							 + settings.join(
								 QStringLiteral(" / "));
					}
				}
			}
			add(titles.join(QStringLiteral(" - ")), lines);
		}
		if (count > max_selection) {
			html << QStringLiteral("<p>...</p>");
		}
	}
	m_selection_view->setHtml(html.join(QString()));
}

/**
	@brief QetHarnessDock::activateHarness
	Select the parts of the current harness in the diagram
	@param show : show them
*/
void QetHarnessDock::activateHarness(bool show)
{
	const Drawing items = drawing();
	QList<Element *> elements;
	for (const QString &uuid : m_data.parts(m_harness)) {
		if (Element *element = items.elements.value(uuid)) {
			elements << element;
		}
	}
	if (!elements.isEmpty()) {
		emit elementsActivated(elements, show);
	}
}

/**
	@brief QetHarnessDock::drawing
	@return the elements and conductors of the project, by their key. They
	are never kept: the user may delete them.
*/
QetHarnessDock::Drawing QetHarnessDock::drawing() const
{
	Drawing drawing;
	if (!m_project) {
		return drawing;
	}
	for (Diagram *diagram : m_project->diagrams())
	{
		for (Element *element : diagram->elements()) {
			drawing.elements.insert(element->uuid().toString(), element);
		}
		for (Conductor *conductor : diagram->conductors()) {
			drawing.conductors.insert(
				QetHarnessData::conductorKey(conductor), conductor);
		}
	}
	return drawing;
}

/**
	@brief QetHarnessDock::elementText
	@param drawing
	@param uuid
	@return the label of the element, else its name
*/
QString QetHarnessDock::elementText(const Drawing &drawing,
				    const QString &uuid) const
{
	Element *element = drawing.elements.value(uuid);
	if (!element) {
		return QStringLiteral("?");
	}
	const QString label = element->actualLabel().trimmed();
	return label.isEmpty() ? QStringLiteral("(%1)").arg(element->name())
			       : label;
}

/**
	@brief QetHarnessDock::endText
	@param drawing
	@param key : key of an end
	@return e.g. "PCB1-J12:2"
*/
QString QetHarnessDock::endText(const Drawing &drawing, const QString &key) const
{
	const QString uuid = QetHarnessData::elementOf(key);
	QString pin = key.section(QLatin1Char('/'), 1);
	if (pin.startsWith(QLatin1Char('{')))
	{
		QString name;
		if (const Element *element = drawing.elements.value(uuid)) {
			for (const Terminal *terminal : element->terminals()) {
				if (terminal->uuid().toString() == pin) {
					name = terminal->name();
				}
			}
		}
		pin = name;
	}
	const QString text = elementText(drawing, uuid);
	return pin.isEmpty() ? text : text + QLatin1Char(':') + pin;
}

/**
	@brief QetHarnessDock::harnessesOfEnd
	@param drawing
	@param key : key of an end
	@return the harnesses of the end. When its element is in several ones,
	the conductors of its terminal tell which.
*/
QStringList QetHarnessDock::harnessesOfEnd(const Drawing &drawing,
					   const QString &key) const
{
	const QString uuid = QetHarnessData::elementOf(key);
	const QStringList harnesses = m_data.harnessesOf({uuid});
	const Element *element = drawing.elements.value(uuid);
	if (harnesses.size() < 2 || !element) {
		return harnesses;
	}
	const QString pin = key.section(QLatin1Char('/'), 1);
	QStringList found;
	for (const Terminal *terminal : element->terminals())
	{
		if (terminal->uuid().toString() != pin && terminal->name() != pin) {
			continue;
		}
		for (const Conductor *conductor : terminal->conductors())
		{
			const Terminal *other = conductor->terminal1 == terminal
						? conductor->terminal2
						: conductor->terminal1;
			if (const Element *e = other->parentElement()) {
				found << m_data.harnessesOf({uuid, e->uuid().toString()});
			}
		}
	}
	found.removeDuplicates();
	return found.isEmpty() ? harnesses : found;
}

/**
	@brief QetHarnessDock::harnessText
	@param harness
	@return its number and its name if any
*/
QString QetHarnessDock::harnessText(const QString &harness) const
{
	const QString name = m_data.harnessName(harness);
	return tr("Harness: %1").arg(name.isEmpty() ? harness
				     : harness + QLatin1Char(' ') + name);
}

/**
	@brief QetHarnessDock::endSettings
	@param key : key of an end
	@return the settings of the end
*/
QStringList QetHarnessDock::endSettings(const QString &key) const
{
	QStringList list;
	const QString text = endSpecText(
				m_data.entry(QStringLiteral("end_spec"), key));
	if (!text.isEmpty()) {
		list << text;
	}
	const QString contact = m_data.section(QStringLiteral("contact_spec"))
				.value(key).toString();
	if (!contact.isEmpty()) {
		list << tr("Contact: %1").arg(contact);
	}
	const QString terminal = m_data.section(QStringLiteral("terminal_spec"))
				 .value(key).toString();
	if (!terminal.isEmpty()) {
		list << tr("Crimp terminal: %1").arg(terminal);
	}
	return list;
}

/**
	@brief QetHarnessDock::wireText
	@param spec : settings of a wire or of a harness
	@return e.g. "UL1007 AWG20 red 300 mm 12 V 3 A"
*/
QString QetHarnessDock::wireText(const QJsonObject &spec)
{
	QStringList list;
	const auto add = [&](const char *key, const QString &format) {
		const QString text = value(spec, key);
		if (!text.isEmpty()) {
			list << format.arg(text);
		}
	};
	add("type", QStringLiteral("%1"));
	add("awg", QStringLiteral("AWG%1"));
	add("color", QStringLiteral("%1"));
	add("length", QStringLiteral("%1 mm"));
	add("voltage", QStringLiteral("%1 V"));
	add("current", QStringLiteral("%1 A"));
	return list.join(QLatin1Char(' '));
}

QString QetHarnessDock::twistText(const QJsonObject &spec)
{
	const QString twist = value(spec, "twist");
	QString text = twist == QLatin1String("pair") ? tr("Twisted pairs")
			: twist == QLatin1String("all") ? tr("All wires twisted")
			: twist;
	const QString pitch = value(spec, "twist_pitch");
	if (!text.isEmpty() && !pitch.isEmpty()) {
		text += tr(" (pitch %1 mm)").arg(pitch);
	}
	return text;
}

QString QetHarnessDock::endSpecText(const QJsonObject &spec)
{
	const QHash<QString, QString> methods {
		{QStringLiteral("contact"), tr("Crimp contact")},
		{QStringLiteral("terminal"), tr("Crimp terminal")},
		{QStringLiteral("solder"), tr("Soldered")},
		{QStringLiteral("screw"), tr("Screwed (bare wire)")},
		{QStringLiteral("idc"), tr("Insulation displacement")},
		{QStringLiteral("flat"), tr("Flat cable (insulation displacement)")},
		{QStringLiteral("other"), tr("Other")},
		{QStringLiteral("none"), tr("None (wire coming out of the device)")}
	};
	QStringList list;
	const QString method = value(spec, "method");
	if (!method.isEmpty()) {
		list << methods.value(method, method);
	}
	const auto add = [&](const char *key, const QString &format) {
		const QString text = value(spec, key);
		if (!text.isEmpty()) {
			list << format.arg(text);
		}
	};
	add("part", QStringLiteral("%1"));
	add("strip", tr("strip %1 mm"));
	if (value(spec, "presolder") == QLatin1String("1")) {
		list << tr("pre-tinned");
	}
	add("tube", tr("heat shrink tube %1"));
	const QString mark_tube = value(spec, "mtube");
	if (mark_tube == QLatin1String("each")) {
		list << tr("a mark tube on each wire");
	} else if (mark_tube == QLatin1String("0")) {
		list << tr("no mark tube");
	}
	add("note", tr("note: %1"));
	return list.join(QStringLiteral(", "));
}
