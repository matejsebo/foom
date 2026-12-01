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

#ifndef FOOM_OCD_SYMBOL_TREE_H
#define FOOM_OCD_SYMBOL_TREE_H

#include <vector>

#include <QHash>
#include <QString>
#include <QStringList>

#include "core/symbol_tree.h"

namespace OpenOrienteering {


/**
 * The symbol tree of OCD files, version 11 and later.
 *
 * The file has one string of type 15 for every group, and the order of these
 * strings is the tree from top to bottom with every group open: a group is
 * followed by the groups below it, and each string has its depth. The parent
 * of a group is the nearest string before it whose depth is one less. The
 * first string is the root, of depth 0, which stands for all symbols. A
 * symbol says which groups list it: its record has room for the ids of 64
 * groups.
 *
 * See the design notes, "The symbol tree and the base colours in OCD files".
 */

/** The type of the strings of the symbol tree. */
constexpr int ocd_symbol_tree_string_type = 15;

/** The number of groups a symbol record can name. */
constexpr int ocd_symbol_group_places = 64;

/** What the string of one group says. */
struct OcdSymbolGroup
{
	QString name;
	int id = 0;             ///< g: the number by which symbols name the group; -1 for the root.
	bool expanded = false;  ///< e
	bool first = false;     ///< f: the first of the groups under its parent.
	bool last = false;      ///< l: the last of them; among the groups right under the root it is not set.
	int depth = 1;          ///< i: 0 for the root, 1 for a group, 2 for a group below a group.
};

/** Reads the string of a group; fields which are missing keep their defaults. */
OcdSymbolGroup parseOcdSymbolGroup(const QString& string);

/** Writes the string of a group. */
QString formatOcdSymbolGroup(const OcdSymbolGroup& group);

/**
 * Makes the tree of a map from the strings in the order of the file and the
 * numbers of the symbols which name each id. The root is left out, so a file
 * with the root alone gives an empty tree.
 */
std::vector<SymbolGroup> symbolTreeFromOcd(const std::vector<OcdSymbolGroup>& strings, const QHash<int, QStringList>& numbers_by_id);

/**
 * Makes the strings for the tree of a map: the root first, then the groups
 * with the groups below each behind it, with ids from 1 in that order. The
 * root is closed, and so is every group which has no group below it. An
 * empty tree gives no string at all. When ids_by_number is given, it gets
 * for every symbol number the ids of the groups which list it.
 */
std::vector<OcdSymbolGroup> symbolTreeToOcd(const std::vector<SymbolGroup>& tree, QHash<QString, std::vector<int>>* ids_by_number = nullptr);


}  // namespace OpenOrienteering

#endif
