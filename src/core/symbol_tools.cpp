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

#include "symbol_tools.h"

#include <algorithm>
#include <memory>

#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>

#include "core/map.h"
#include "core/map_color.h"
#include "core/map_part.h"
#include "core/objects/object.h"
#include "core/symbols/symbol.h"
#include "core/symbols/text_symbol.h"
#include "undo/object_undo.h"
#include "undo/undo.h"


namespace OpenOrienteering {

namespace {

template <class Test>
std::vector<const Symbol*> collect(const Map& map, Test test)
{
	std::vector<const Symbol*> found;
	for (int i = 0; i < map.getNumPublicSymbols(); ++i)
	{
		auto const* symbol = map.getSymbol(i);
		if (test(symbol))
			found.push_back(symbol);
	}
	return found;
}

bool inScope(const std::vector<const Symbol*>& scope, const Symbol* symbol)
{
	return scope.empty() || std::find(scope.begin(), scope.end(), symbol) != scope.end();
}

/// Redraws what the changed symbols draw and marks the symbols changed.
void changed(Map& map, const std::vector<int>& indices)
{
	if (indices.empty())
		return;
	for (auto const i : indices)
	{
		auto* symbol = map.getSymbol(i);
		symbol->resetIcon();
		emit map.symbolChanged(i, symbol, symbol);
	}
	map.updateAllObjects();
	map.setSymbolsDirty();
}

/// The favourites, status sets and symbol groups follow renumbered symbols;
/// a number which a symbol outside the renumbering still carries stays.
void renumberReferences(Map& map, const QHash<QString, QStringList>& renamed, const std::vector<int>& renumbered)
{
	QSet<QString> kept;
	for (int i = 0; i < map.getNumPublicSymbols(); ++i)
	{
		if (std::find(renumbered.begin(), renumbered.end(), i) == renumbered.end())
			kept.insert(map.getSymbol(i)->getNumberAsString());
	}
	auto const remap = [&renamed, &kept](const QStringList& numbers) {
		QStringList result;
		auto const add = [&result](const QString& number) {
			if (!result.contains(number))
				result << number;
		};
		for (auto const& number : numbers)
		{
			auto const found = renamed.constFind(number);
			if (found == renamed.constEnd())
			{
				add(number);
				continue;
			}
			for (auto const& new_number : *found)
				add(new_number);
			if (kept.contains(number))
				add(number);
		}
		return result;
	};
	
	map.setFavouriteSymbols(remap(map.favouriteSymbols()));
	auto sets = map.statusSets();
	for (auto& set : sets)
	{
		set.hidden = remap(set.hidden);
		set.protected_symbols = remap(set.protected_symbols);
	}
	map.setStatusSets(std::move(sets));
	auto groups = map.symbolTree();
	for (auto& group : groups)
		group.numbers = remap(group.numbers);
	map.setSymbolTree(std::move(groups));
}

}  // namespace



std::vector<const Symbol*> symbolsUsingColor(const Map& map, const MapColor* color)
{
	return collect(map, [color](const Symbol* symbol) { return color && symbol->containsColor(color); });
}


std::vector<const Symbol*> symbolsUsingFont(const Map& map, const QString& family)
{
	return collect(map, [&family](const Symbol* symbol) {
		return symbol->getType() == Symbol::Text && symbol->asText()->getFontFamily() == family;
	});
}


std::vector<const Symbol*> symbolsOfType(const Map& map, int type)
{
	return collect(map, [type](const Symbol* symbol) { return symbol->getType() == type; });
}


std::vector<const Symbol*> symbolsWithStatus(const Map& map, SymbolStatus status)
{
	return collect(map, [status](const Symbol* symbol) {
		switch (status)
		{
		case SymbolStatus::Hidden:    return symbol->isHidden();
		case SymbolStatus::Protected: return symbol->isProtected();
		case SymbolStatus::Normal:    return !symbol->isHidden() && !symbol->isProtected();
		}
		return false;
	});
}


std::vector<const Symbol*> symbolsMatchingNumber(const Map& map, const QString& pattern)
{
	QRegularExpression const expression(QRegularExpression::anchoredPattern(QRegularExpression::wildcardToRegularExpression(pattern)));
	return collect(map, [&expression](const Symbol* symbol) { return expression.match(symbol->getNumberAsString()).hasMatch(); });
}


QStringList fontFamilies(const Map& map)
{
	QStringList families;
	for (auto const* symbol : symbolsOfType(map, Symbol::Text))
	{
		auto const& family = symbol->asText()->getFontFamily();
		if (!families.contains(family))
			families.push_back(family);
	}
	families.sort();
	return families;
}


int replaceFont(Map& map, const QString& from, const QString& to, const std::vector<const Symbol*>& scope)
{
	std::vector<int> indices;
	for (int i = 0; i < map.getNumPublicSymbols(); ++i)
	{
		auto* symbol = map.getSymbol(i);
		if (symbol->getType() == Symbol::Text && inScope(scope, symbol) && symbol->asText()->getFontFamily() == from)
		{
			symbol->asText()->setFontFamily(to);
			indices.push_back(i);
		}
	}
	changed(map, indices);
	return int(indices.size());
}


int replaceColor(Map& map, const MapColor* from, const MapColor* to, const std::vector<const Symbol*>& scope)
{
	if (!from || !to || from == to)
		return 0;
	MapColorMap colors;
	colors[from] = to;
	std::vector<int> indices;
	for (int i = 0; i < map.getNumPublicSymbols(); ++i)
	{
		auto* symbol = map.getSymbol(i);
		if (inScope(scope, symbol) && symbol->containsColor(from))
		{
			symbol->replaceColors(colors);
			indices.push_back(i);
		}
	}
	changed(map, indices);
	return int(indices.size());
}


int renumberSymbols(Map& map, int start, int step, const std::vector<const Symbol*>& scope)
{
	std::vector<int> indices;
	QHash<QString, QStringList> renamed;  // old number -> new numbers
	auto number = start;
	for (int i = 0; i < map.getNumPublicSymbols(); ++i)
	{
		auto* symbol = map.getSymbol(i);
		if (!inScope(scope, symbol))
			continue;
		auto const old_number = symbol->getNumberAsString();
		symbol->setNumberComponent(0, number);
		symbol->setNumberComponent(1, -1);
		symbol->setNumberComponent(2, -1);
		renamed[old_number] << symbol->getNumberAsString();
		number += step;
		indices.push_back(i);
	}
	if (!renamed.isEmpty())
		renumberReferences(map, renamed, indices);
	changed(map, indices);
	return int(indices.size());
}


void addFavourites(Map& map, const std::vector<const Symbol*>& symbols)
{
	// the design notes, "Favourites".
	auto favourites = map.favouriteSymbols();
	for (auto const* symbol : symbols)
	{
		auto const number = symbol->getNumberAsString();
		if (!favourites.contains(number))
			favourites.push_back(number);
	}
	if (favourites != map.favouriteSymbols())
	{
		map.setFavouriteSymbols(favourites);
		map.setSymbolsDirty();
	}
}


void removeFavourites(Map& map, const std::vector<const Symbol*>& symbols)
{
	auto favourites = map.favouriteSymbols();
	for (auto const* symbol : symbols)
		favourites.removeAll(symbol->getNumberAsString());
	if (favourites != map.favouriteSymbols())
	{
		map.setFavouriteSymbols(favourites);
		map.setSymbolsDirty();
	}
}


bool isFavourite(const Map& map, const Symbol* symbol)
{
	return symbol && map.favouriteSymbols().contains(symbol->getNumberAsString());
}


QHash<const Symbol*, int> symbolUsageCounts(const Map& map)
{
	QHash<const Symbol*, int> counts;
	for (int p = 0; p < map.getNumParts(); ++p)
	{
		auto const* part = map.getPart(std::size_t(p));
		for (int i = 0; i < part->getNumObjects(); ++i)
			++counts[part->getObject(i)->getSymbol()];
	}
	return counts;
}


std::function<bool (const Symbol*, const Symbol*)> symbolOrder(const Map& map, SymbolSortKey key)
{
	switch (key)
	{
	case SymbolSortKey::Type:
		{
			auto const rank = [](const Symbol* symbol) {
				switch (symbol->getType())
				{
				case Symbol::Point:    return 0;
				case Symbol::Line:     return 1;
				case Symbol::Area:     return 2;
				case Symbol::Text:     return 3;
				case Symbol::Combined: return 4;
				default:               return 5;
				}
			};
			return [rank](const Symbol* a, const Symbol* b) { return rank(a) < rank(b); };
		}
	case SymbolSortKey::Status:
		{
			auto const rank = [](const Symbol* symbol) { return symbol->isHidden() ? 2 : symbol->isProtected() ? 1 : 0; };
			return [rank](const Symbol* a, const Symbol* b) { return rank(a) < rank(b); };
		}
	case SymbolSortKey::Usage:
		{
			auto const counts = symbolUsageCounts(map);
			return [counts](const Symbol* a, const Symbol* b) { return counts.value(a) > counts.value(b); };
		}
	}
	return [](const Symbol*, const Symbol*) { return false; };
}


void sortSymbols(Map& map, SymbolSortKey key)
{
	map.sortSymbols(symbolOrder(map, key));
}


int deleteObjectsOfSymbols(Map& map, const std::vector<const Symbol*>& symbols)
{
	auto undo_step = std::unique_ptr<CombinedUndoStep>(new CombinedUndoStep(&map));
	auto count = 0;
	for (int p = 0; p < map.getNumParts(); ++p)
	{
		auto* part = map.getPart(std::size_t(p));
		auto add_step = std::unique_ptr<AddObjectsUndoStep>(new AddObjectsUndoStep(&map));
		add_step->setPartIndex(p);
		for (int i = 0; i < part->getNumObjects(); ++i)
		{
			auto* object = part->getObject(i);
			if (std::find(symbols.begin(), symbols.end(), object->getSymbol()) != symbols.end())
			{
				add_step->addObject(i, object);
				++count;
			}
		}
		if (add_step->isEmpty())
			continue;
		add_step->removeContainedObjects(false);
		undo_step->push(add_step.release());
	}
	if (count > 0)
	{
		map.push(undo_step.release());
		map.setObjectsDirty();
		map.emitSelectionChanged();
	}
	return count;
}


}  // namespace OpenOrienteering
