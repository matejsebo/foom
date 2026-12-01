/*
 *    Copyright 2026 Matej Šebo
 *
 *    This file is part of FOOM.
 *
 *    FOOM is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    FOOM is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with FOOM.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "ocd_base_colour.h"

#include <QLatin1String>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QRegularExpressionMatchIterator>

namespace OpenOrienteering {

QHash<int, QString> parseOcdBaseColours(const QString& string)
{
	// the design notes, "The symbol tree and the base colours in OCD files".
	QHash<int, QString> identifiers;
	static const QRegularExpression element(QStringLiteral("<BaseColor\\s[^>]*>"));
	static const QRegularExpression number(QStringLiteral("\\snumber=\"(\\d+)\""));
	static const QRegularExpression identifier(QStringLiteral("\\sidentifier=\"([^\"]*)\""));
	auto elements = element.globalMatch(string);
	while (elements.hasNext())
	{
		auto const tag = elements.next().captured(0);
		auto const number_match = number.match(tag);
		auto const identifier_match = identifier.match(tag);
		if (number_match.hasMatch() && identifier_match.hasMatch())
			identifiers.insert(number_match.captured(1).toInt(), identifier_match.captured(1));
	}
	return identifiers;
}


ColourGroup colourGroupOfOcdBaseColour(const QString& identifier)
{
	struct Known
	{
		const char* identifier;
		ColourGroup group;
	};
	static const Known known[] = {
		{ "BLACK", ColourGroup::Black },
		{ "BLUE", ColourGroup::Blue },
		{ "BROWN", ColourGroup::Brown },
		{ "GREEN", ColourGroup::Green },
		{ "YELLOW", ColourGroup::Yellow },
		{ "PURPLE", ColourGroup::Purple },
		{ "DARK GREEN", ColourGroup::Green },
		{ "OLIVE GREEN", ColourGroup::Green },
		{ "LIGHT BROWN", ColourGroup::Brown },
		{ "GREEN FOR SKI-O", ColourGroup::Other },
		{ "ORANGE FOR SKI-O AND BIKE-O", ColourGroup::Other },
		{ "WHITE", ColourGroup::Other },
	};
	auto const upper = identifier.trimmed().toUpper();
	for (auto const& entry : known)
	{
		if (upper == QLatin1String(entry.identifier))
			return entry.group;
	}
	return ColourGroup::Undefined;
}


}  // namespace OpenOrienteering
