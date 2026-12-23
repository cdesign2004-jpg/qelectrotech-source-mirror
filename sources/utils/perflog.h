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
#ifndef PERFLOG_H
#define PERFLOG_H

#include <QElapsedTimer>

class QObject;
struct QMetaObject;

/**
	@brief The PerfLog namespace
	Tool to find what makes QElectroTech stop responding on a user's
	computer. Off unless the environment variable QET_PERF_LOG gives the
	path of a log file.
	Each event of the application that takes longer than
	QET_PERF_LOG_MS milliseconds (default 200) is written to the log with
	the time spent in the sections measured by PerfLog::Scope meanwhile.
	The time the main thread really worked (cpu) is written too: an event
	that takes much longer than its cpu time waited for something else
	(the disk, another program using the processor...).
	A second where the events took more than QET_PERF_LOG_MS
	milliseconds in all is written too ("busy"), for the slowness made of
	many short events, e.g. the mouse moves of a drag.
*/
namespace PerfLog
{
	bool enabled();
	qint64 threadCpuNsecs();
	void eventStarted();
	void eventFinished(const QMetaObject *receiver_class,
			   QObject *receiver,
			   int event_type,
			   qint64 elapsed_ns,
			   qint64 cpu_ns);

	/**
		@brief The Scope class
		Measure the time spent from its creation to its destruction,
		added to the section name
	*/
	class Scope
	{
		public:
			explicit Scope(const char *name);
			~Scope();
		private:
			const char *m_name;
			QElapsedTimer m_timer;
	};
}

#endif // PERFLOG_H
