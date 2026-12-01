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

#include "ocd_symbol_tree.h"

#include <algorithm>
#include <cstddef>
#include <functional>

#include <QChar>
#include <QLatin1Char>
#include <QStringRef>
#include <QVector>

namespace OpenOrienteering {

OcdSymbolGroup parseOcdSymbolGroup(const QString& string)
{
	// the design notes, "The symbol tree and the base colours in OCD files".
	OcdSymbolGroup group;
	auto const fields = string.splitRef(QLatin1Char('\t'));
	if (fields.isEmpty())
		return group;
	group.name = fields.front().toString();
	for (int i = 1; i < fields.size(); ++i)
	{
		auto const& field = fields[i];
		if (field.size() < 2)
			continue;
		auto ok = false;
		auto const value = field.mid(1).toInt(&ok);
		if (!ok)
			continue;
		switch (field.at(0).unicode())
		{
		case 'g':
			group.id = value;
			break;
		case 'e':
			group.expanded = value != 0;
			break;
		case 'f':
			group.first = value != 0;
			break;
		case 'l':
			group.last = value != 0;
			break;
		case 'i':
			group.depth = value;
			break;
		default:
			;  // nothing
		}
	}
	return group;
}


QString formatOcdSymbolGroup(const OcdSymbolGroup& group)
{
	return group.name + QStringLiteral("\tg%1\te%2\tf%3\tl%4\ti%5")
	       .arg(group.id).arg(group.expanded ? 1 : 0).arg(group.first ? 1 : 0).arg(group.last ? 1 : 0).arg(group.depth);
}


std::vector<SymbolGroup> symbolTreeFromOcd(const std::vector<OcdSymbolGroup>& strings, const QHash<int, QStringList>& numbers_by_id)
{
	std::vector<SymbolGroup> tree;
	std::vector<int> depths;
	for (auto const& string : strings)
	{
		if (string.depth <= 0 || string.id < 0)
			continue;  // the root
		SymbolGroup group;
		group.name = string.name;
		group.expanded = string.expanded;
		group.numbers = numbers_by_id.value(string.id);
		// The parent is the nearest group before whose depth is one less.
		for (auto before = tree.size(); before > 0; --before)
		{
			if (depths[before - 1] == string.depth - 1)
			{
				group.parent = int(before - 1);
				break;
			}
			if (depths[before - 1] < string.depth - 1)
				break;
		}
		tree.push_back(group);
		depths.push_back(string.depth);
	}
	return tree;
}


std::vector<OcdSymbolGroup> symbolTreeToOcd(const std::vector<SymbolGroup>& tree, QHash<QString, std::vector<int>>* ids_by_number)
{
	std::vector<OcdSymbolGroup> strings;
	if (tree.empty())
		return strings;
	OcdSymbolGroup root;
	root.name = QStringLiteral("All symbols");
	root.id = -1;
	root.expanded = false;  // as in a file whose tree was never opened
	root.first = true;
	root.last = true;
	root.depth = 0;
	strings.push_back(root);

	auto next_id = 1;
	std::function<void (int, int)> add_below = [&](int parent, int depth) {
		std::vector<std::size_t> children;
		for (std::size_t g = 0; g < tree.size(); ++g)
		{
			// A group whose parent is not a group of the tree stands at the top.
			auto const group_parent = tree[g].parent >= 0 && tree[g].parent < int(tree.size()) && tree[g].parent != int(g) ? tree[g].parent : -1;
			if (group_parent == parent)
				children.push_back(g);
		}
		for (std::size_t k = 0; k < children.size(); ++k)
		{
			auto const& group = tree[children[k]];
			OcdSymbolGroup string;
			string.name = group.name;
			string.id = next_id++;
			// Only a group with groups below it is open or closed.
			string.expanded = group.expanded && std::any_of(tree.begin(), tree.end(), [&](const SymbolGroup& other) {
				return other.parent == int(children[k]) && &other != &group;
			});
			string.first = k == 0;
			string.last = depth > 1 && k + 1 == children.size();
			string.depth = depth;
			strings.push_back(string);
			if (ids_by_number)
			{
				for (auto const& number : group.numbers)
					(*ids_by_number)[number].push_back(string.id);
			}
			if (depth < int(tree.size()) + 1)  // a tree whose parents run in a circle ends here
				add_below(int(children[k]), depth + 1);
		}
	};
	add_below(-1, 1);
	return strings;
}


}  // namespace OpenOrienteering
