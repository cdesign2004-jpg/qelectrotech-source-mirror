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
#include "perflog.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QEvent>
#include <QFile>
#include <QHash>
#include <QMetaEnum>
#include <QObject>
#include <QTextStream>
#include <QThread>
#include <QVector>

#include <algorithm>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <time.h>
#endif

namespace {
struct Section
{
	qint64 count = 0;
	qint64 nsecs = 0;
};

bool initialized = false;
bool is_enabled = false;
QString log_path;
qint64 threshold_ms = 200;
int depth = 0;
QHash<const char *, Section> sections;

	//The events of the current second, for the "busy" lines
QElapsedTimer window_timer;
qint64 window_busy_ns = 0;
qint64 window_cpu_ns = 0;
qint64 window_events = 0;
QHash<const char *, Section> window_sections;

void init()
{
	if (initialized) {
		return;
	}
	initialized = true;
	log_path = QString::fromLocal8Bit(qgetenv("QET_PERF_LOG"));
	is_enabled = !log_path.isEmpty();
	bool ok = false;
	const qint64 ms = qEnvironmentVariableIntValue("QET_PERF_LOG_MS", &ok);
	if (ok && ms > 0) {
		threshold_ms = ms;
	}
	if (is_enabled)
	{
		QFile file(log_path);
		if (file.open(QIODevice::Append | QIODevice::Text)) {
			QTextStream(&file)
				<< QDateTime::currentDateTime().toString(Qt::ISODate)
				<< " start, threshold " << threshold_ms << " ms\n";
		}
	}
}

	/// Write the sections, the longest first, at most max_count
void writeSections(QTextStream &out,
		   const QHash<const char *, Section> &hash,
		   int max_count)
{
	QVector<QPair<const char *, Section>> list;
	for (auto it = hash.cbegin() ; it != hash.cend() ; ++it) {
		list << qMakePair(it.key(), it.value());
	}
	std::sort(list.begin(), list.end(),
		  [](const QPair<const char *, Section> &a,
		     const QPair<const char *, Section> &b) {
		return a.second.nsecs > b.second.nsecs;
	});
	int count = 0;
	for (const auto &pair : list) {
		if (++count > max_count) {
			break;
		}
		out << "    " << pair.first << ": "
		    << pair.second.nsecs / 1000000 << " ms, "
		    << pair.second.count << " times\n";
	}
}

	/// Count the event in the current second, and write the second if
	/// it was busy
void addToWindow(qint64 elapsed_ns, qint64 cpu_ns)
{
	if (!window_timer.isValid()) {
		window_timer.start();
	}
	window_busy_ns += elapsed_ns;
	window_cpu_ns += cpu_ns;
	++window_events;
	for (auto it = sections.cbegin() ; it != sections.cend() ; ++it) {
		Section &section = window_sections[it.key()];
		section.count += it.value().count;
		section.nsecs += it.value().nsecs;
	}

	const qint64 window_ms = window_timer.elapsed();
	if (window_ms < 1000) {
		return;
	}
	if (window_busy_ns / 1000000 >= threshold_ms)
	{
		QFile file(log_path);
		if (file.open(QIODevice::Append | QIODevice::Text))
		{
			QTextStream out(&file);
			out << QDateTime::currentDateTime().toString(
				       QStringLiteral("hh:mm:ss.zzz"))
			    << " busy " << window_busy_ns / 1000000
			    << " ms (cpu " << window_cpu_ns / 1000000
			    << " ms) of " << window_ms << " ms in "
			    << window_events << " events\n";
			writeSections(out, window_sections, 12);
		}
	}
	window_timer.restart();
	window_busy_ns = 0;
	window_cpu_ns = 0;
	window_events = 0;
	window_sections.clear();
}

bool isMainThread()
{
	return QCoreApplication::instance()
		&& QThread::currentThread()
		   == QCoreApplication::instance()->thread();
}
}

/**
	@brief PerfLog::enabled
	@return true if the log is on
*/
bool PerfLog::enabled()
{
	init();
	return is_enabled;
}

/**
	@brief PerfLog::threadCpuNsecs
	@return the processor time used by the calling thread, in
	nanoseconds
*/
qint64 PerfLog::threadCpuNsecs()
{
#ifdef Q_OS_WIN
	FILETIME creation, exit, kernel, user;
	if (!GetThreadTimes(GetCurrentThread(), &creation, &exit,
			    &kernel, &user)) {
		return 0;
	}
	const auto to100ns = [](const FILETIME &time) {
		return (qint64(time.dwHighDateTime) << 32) | time.dwLowDateTime;
	};
	return (to100ns(kernel) + to100ns(user)) * 100;
#else
	timespec time;
	if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time) != 0) {
		return 0;
	}
	return qint64(time.tv_sec) * 1000000000 + time.tv_nsec;
#endif
}

/**
	@brief PerfLog::eventStarted
	Called before the application dispatches an event
*/
void PerfLog::eventStarted()
{
	if (depth++ == 0) {
		sections.clear();
	}
}

/**
	@brief PerfLog::eventFinished
	Called after the application dispatched an event
	@param receiver_class : the class of the receiver
	@param receiver : the receiver, or nullptr if it was deleted meanwhile
	@param event_type : the type of the event
	@param elapsed_ns : time spent to dispatch the event
	@param cpu_ns : processor time used by the main thread meanwhile
*/
void PerfLog::eventFinished(const QMetaObject *receiver_class,
			    QObject *receiver,
			    int event_type,
			    qint64 elapsed_ns,
			    qint64 cpu_ns)
{
	--depth;
	if (depth != 0) {
		return;
	}
	addToWindow(elapsed_ns, cpu_ns);
	const qint64 elapsed_ms = elapsed_ns / 1000000;
	if (elapsed_ms < threshold_ms) {
		return;
	}

	QFile file(log_path);
	if (!file.open(QIODevice::Append | QIODevice::Text)) {
		return;
	}
	QTextStream out(&file);
	const QMetaEnum types = QMetaEnum::fromType<QEvent::Type>();
	const char *type = types.valueToKey(event_type);
	out << QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz"))
	    << " " << elapsed_ms << " ms (cpu " << cpu_ns / 1000000
	    << " ms)  event "
	    << (type ? type : "?") << " (" << event_type << ")  to "
	    << receiver_class->className();
	if (!receiver) {
		out << " (deleted)";
	} else {
		if (!receiver->objectName().isEmpty()) {
			out << " \"" << receiver->objectName() << "\"";
		}
		if (receiver->parent()) {
			out << " in " << receiver->parent()->metaObject()->className();
		}
	}
	out << "\n";
	writeSections(out, sections, 1000);
}

/**
	@brief PerfLog::Scope::Scope
	@param name : the section, a string literal
*/
PerfLog::Scope::Scope(const char *name) :
	m_name(nullptr)
{
	if (enabled() && isMainThread())
	{
		m_name = name;
		m_timer.start();
	}
}

/**
	@brief PerfLog::Scope::~Scope
*/
PerfLog::Scope::~Scope()
{
	if (m_name)
	{
		Section &section = sections[m_name];
		++section.count;
		section.nsecs += m_timer.nsecsElapsed();
	}
}
