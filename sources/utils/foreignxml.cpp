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
#include "foreignxml.h"

namespace {

	/// The children of <project> read and written by QETProject
bool isKnown(const QByteArray &tag)
{
	static const QList<QByteArray> known {
		"titleblocktemplates", "properties", "newdiagrams", "diagram",
		"terminal_strips", "collection"
	};
	return known.contains(tag);
}

	/// @return the position after the markup (tag, comment, CDATA...)
	/// which starts at pos, or -1 if it has no end
int markupEnd(const QByteArray &text, int pos)
{
	const auto after = [&text, pos](const char *end) {
		const int found = text.indexOf(end, pos);
		return found < 0 ? -1 : found + int(qstrlen(end));
	};
	if (text.mid(pos, 4) == "<!--") {
		return after("-->");
	}
	if (text.mid(pos, 9) == "<![CDATA[") {
		return after("]]>");
	}
	if (text.mid(pos, 2) == "<?") {
		return after("?>");
	}
		//The value of an attribute may contain ">"
	char quote = 0;
	for (int i = pos + 1 ; i < text.size() ; ++i)
	{
		const char c = text.at(i);
		if (quote) {
			if (c == quote) {
				quote = 0;
			}
		} else if (c == '"' || c == '\'') {
			quote = c;
		} else if (c == '>') {
			return i + 1;
		}
	}
	return -1;
}

QByteArray tagName(const QByteArray &text, int pos)
{
	int end = pos;
	while (end < text.size()
	       && !QByteArrayLiteral(" \t\n\r/>").contains(text.at(end))) {
		++end;
	}
	return text.mid(pos, end - pos);
}

}

/**
	@brief ForeignXml::split
	@param file : the content of a .qet file, well-formed and in UTF-8
	@return
*/
ForeignXml::Content ForeignXml::split(const QByteArray &file)
{
	Content content;
	QByteArray text = file;
	text.replace("\r\n", "\n");

	int depth = 0;
	int kept = 0;		//Everything before is in rest or in a block
	int block_start = -1;
	QByteArray block_tag;
	int pos = text.indexOf('<');
	while (pos >= 0)
	{
		const int end = markupEnd(text, pos);
		if (end < 0) {
			return Content();
		}
		const char next = pos + 1 < text.size() ? text.at(pos + 1) : 0;
		if (next != '!' && next != '?')
		{
			const bool closing = next == '/';
			const bool empty = !closing && text.at(end - 2) == '/';
			if (!closing)
			{
				const QByteArray tag = tagName(text, pos + 1);
				if (depth == 0 && tag != "project") {
					return Content();
				}
				if (depth == 1 && !isKnown(tag)) {
					block_start = pos;
					block_tag = tag;
				}
				++depth;
			}
			if (closing || empty) {
				--depth;
			}
			if (depth == 1 && block_start >= 0)
			{
				content.blocks << Block {
					QString::fromUtf8(block_tag),
					text.mid(block_start, end - block_start)};
					//Its indentation and its line end are not
					//in the rest: a block added or removed
					//leaves the same rest
				int from = block_start;
				while (from > kept && (text.at(from - 1) == ' '
						|| text.at(from - 1) == '\t')) {
					--from;
				}
				content.rest += text.mid(kept, from - kept);
				kept = end;
				while (kept < text.size()
				       && (text.at(kept) == ' '
					   || text.at(kept) == '\t')) {
					++kept;
				}
				if (kept < text.size() && text.at(kept) == '\n') {
					++kept;
				}
				block_start = -1;
			}
		}
		pos = text.indexOf('<', end);
	}
	content.rest += text.mid(kept);
	content.valid = depth == 0;
	return content;
}

/**
	@brief ForeignXml::insert
	@param project : the text of a project, without foreign blocks
	@param blocks
	@return project with the blocks as last children of <project>
*/
QByteArray ForeignXml::insert(const QByteArray &project,
			      const QVector<Block> &blocks)
{
	const int end = project.lastIndexOf("</project>");
	if (blocks.isEmpty() || end < 0) {
		return project;
	}
	QByteArray text = project.left(end);
	for (const Block &block : blocks) {
		text += "    " + block.xml + "\n";
	}
	return text + project.mid(end);
}

/**
	@brief ForeignXml::merge
	@param old_blocks
	@param new_blocks
	@return new_blocks, and the blocks of old_blocks whose tag is not in
	new_blocks
*/
QVector<ForeignXml::Block> ForeignXml::merge(const QVector<Block> &old_blocks,
					     const QVector<Block> &new_blocks)
{
	QStringList new_tags;
	for (const Block &block : new_blocks) {
		new_tags << block.tag;
	}
	QVector<Block> merged;
	for (const Block &block : old_blocks) {
		if (!new_tags.contains(block.tag)) {
			merged << block;
		}
	}
	return merged + new_blocks;
}
