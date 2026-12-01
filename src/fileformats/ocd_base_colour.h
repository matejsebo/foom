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

#ifndef FOOM_OCD_BASE_COLOUR_H
#define FOOM_OCD_BASE_COLOUR_H

#include <QHash>
#include <QString>

#include "core/color_group.h"

namespace OpenOrienteering {


/**
 * The base colours of OCD files.
 *
 * A file has one string of type 1097 with its set of base colours, each with
 * a number and an identifier, and a colour says with the field B of its
 * string which base colour it is a tint of. A colour without that field has
 * no base colour.
 *
 * See the design notes, "The symbol tree and the base colours in OCD files".
 */

/** The type of the string with the set of base colours. */
constexpr int ocd_base_colour_string_type = 1097;

/** Reads the string with the set of base colours: the identifier of every base colour by its number. */
QHash<int, QString> parseOcdBaseColours(const QString& string);

/**
 * The colour group of a base colour by its identifier: the six colours of a
 * map by their names, the dark and the olive green as green and the light
 * brown as brown, the white and the colours of the ski and bike disciplines
 * as other. An identifier which is not known gives ColourGroup::Undefined,
 * which leaves the group to the guess from the colour itself.
 */
ColourGroup colourGroupOfOcdBaseColour(const QString& identifier);


}  // namespace OpenOrienteering

#endif
