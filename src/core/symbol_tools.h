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

#ifndef FOOM_CORE_SYMBOL_TOOLS_H
#define FOOM_CORE_SYMBOL_TOOLS_H

#include <functional>
#include <vector>

#include <QHash>
#include <QString>
#include <QStringList>

namespace OpenOrienteering {

class Map;
class MapColor;
class Symbol;


/*
 * Selecting symbols, replacing fonts and colours, renumbering, over the map's
 * public symbols in the table's order.
 *
 * See the design notes, "Selecting symbols, replacing fonts and colours, renumbering".
 */

enum class SymbolStatus { Normal, Protected, Hidden };

/// Symbols which draw (themselves or a part) in the colour.
std::vector<const Symbol*> symbolsUsingColor(const Map& map, const MapColor* color);

/// Text symbols of the font family.
std::vector<const Symbol*> symbolsUsingFont(const Map& map, const QString& family);

/// Symbols of the type (a Symbol::Type).
std::vector<const Symbol*> symbolsOfType(const Map& map, int type);

/// Symbols of the status; normal is neither hidden nor protected.
std::vector<const Symbol*> symbolsWithStatus(const Map& map, SymbolStatus status);

/// Symbols whose number, as text, matches the pattern (* any characters, ? one).
std::vector<const Symbol*> symbolsMatchingNumber(const Map& map, const QString& pattern);

/// The font families of the text symbols, sorted, each once.
QStringList fontFamilies(const Map& map);

/// Gives the text symbols of the family from among the scope (all when empty) the family to; returns their number.
int replaceFont(Map& map, const QString& from, const QString& to, const std::vector<const Symbol*>& scope = {});

/// Draws the scope's symbols' elements of the colour from in the colour to; returns the symbols changed.
int replaceColor(Map& map, const MapColor* from, const MapColor* to, const std::vector<const Symbol*>& scope = {});

/// Numbers the scope's symbols start, start + step, ... in the table's order; returns their number.
int renumberSymbols(Map& map, int start, int step, const std::vector<const Symbol*>& scope = {});


/// Makes the symbols favourites (by number), each number once.
void addFavourites(Map& map, const std::vector<const Symbol*>& symbols);

/// Removes the symbols' numbers from the favourites.
void removeFavourites(Map& map, const std::vector<const Symbol*>& symbols);

/// Whether the symbol's number is a favourite.
bool isFavourite(const Map& map, const Symbol* symbol);


/*
 * Sorting by type, status and usage, and deleting the objects of symbols.
 *
 * See the design notes, "Sorting by type, status and usage, and deleting by symbol".
 */

enum class SymbolSortKey { Type, Status, Usage };

/// The number of objects which carry each symbol, over all parts; a symbol without objects is not in it.
QHash<const Symbol*, int> symbolUsageCounts(const Map& map);

/**
 * An order for Map::sortSymbols(), which keeps equal symbols as they were:
 * by type (point, line, area, text, combined), by status (normal, protected,
 * hidden; a hidden symbol counts as hidden whether or not it is protected),
 * or by usage, the symbol with the most objects first.
 */
std::function<bool (const Symbol*, const Symbol*)> symbolOrder(const Map& map, SymbolSortKey key);

/// Sorts the map's public symbols by the key.
void sortSymbols(Map& map, SymbolSortKey key);

/// Deletes the objects of the symbols in every part, as one undo step; returns their number.
int deleteObjectsOfSymbols(Map& map, const std::vector<const Symbol*>& symbols);


}  // namespace OpenOrienteering

#endif
