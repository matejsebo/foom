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


#include "symbol_steps.h"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <vector>

#include <QtGlobal>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QLatin1String>
#include <QStringList>

#include "job.h"
#include "core/map.h"
#include "core/map_part.h"
#include "core/symbol_tree.h"
#include "core/objects/object.h"
#include "core/symbols/symbol.h"
#include "fileformats/map_export.h"
#include "undo/undo_manager.h"


namespace OpenOrienteering {

namespace Cli {

namespace {

const QLatin1String change_symbol_step("change-symbol");
const QLatin1String delete_objects_step("delete-objects");
const QLatin1String export_objects_step("export-objects");
const QLatin1String symbol_state_step("symbol-state");


/** The parameters of a step, checked. */
class Args
{
public:
	explicit Args(const Step& step) : step(step) {}

	Q_NORETURN void fail(const QString& what) const
	{
		throw JobError(step.prefix() + what);
	}

	bool has(const char* name) const { return step.params.contains(QLatin1String(name)); }
	QJsonValue value(const char* name) const { return step.params.value(QLatin1String(name)); }

	void known(std::initializer_list<const char*> names) const
	{
		for (auto const& key : step.params.keys())
		{
			if (std::none_of(names.begin(), names.end(), [&key](const char* name) { return key == QLatin1String(name); }))
				fail(QString::fromLatin1("unknown parameter \"%1\"").arg(key));
		}
	}

	QString string(const char* name) const
	{
		auto const v = value(name);
		if (!v.isString() || v.toString().isEmpty())
			fail(QString::fromLatin1("parameter \"%1\" must be a non-empty string").arg(QLatin1String(name)));
		return v.toString();
	}

	/// The number of a symbol, given as text or as a number.
	QString number(const QJsonValue& v, const char* name) const
	{
		if (v.isDouble())
			return QString::number(v.toDouble());
		if (v.isString() && !v.toString().isEmpty())
			return v.toString();
		fail(QString::fromLatin1("\"%1\" must be the number of a symbol").arg(QLatin1String(name)));
	}

	/// The numbers of `symbol`: one, or a list which is not empty.
	QStringList numbers() const
	{
		auto const v = value("symbol");
		QStringList result;
		if (v.isArray())
		{
			if (v.toArray().isEmpty())
				fail(QLatin1String("\"symbol\" must not be an empty list"));
			for (auto const& item : v.toArray())
				result.push_back(number(item, "symbol"));
		}
		else
		{
			result.push_back(number(v, "symbol"));
		}
		return result;
	}

	/// `symbol` or `group`, one of the two.
	void symbolOrGroup() const
	{
		if (has("symbol") == has("group"))
			fail(QLatin1String("needs one of \"symbol\" and \"group\""));
		if (has("symbol"))
			numbers();
		else
			string("group");
	}

	const Step& step;
};


StepResult failure(const QString& message)
{
	StepResult result;
	result.ok = false;
	result.message = message;
	return result;
}

/// A symbol number without its trailing ".0": 101.000 of an OCD file is "101.0" in the map read from it and "101" in FOOM's sets.
QString plainNumber(QString number)
{
	while (number.endsWith(QLatin1String(".0")))
		number.chop(2);
	return number;
}

/// The map's symbol of the number: the one whose number is this text, or else the one whose number is the same without trailing ".0".
Symbol* findSymbol(Map& map, const QString& number)
{
	Symbol* loose = nullptr;
	auto const plain = plainNumber(number);
	for (int i = 0; i < map.getNumSymbols(); ++i)
	{
		auto* symbol = map.getSymbol(i);
		auto const symbol_number = symbol->getNumberAsString();
		if (symbol_number == number)
			return symbol;
		if (!loose && plainNumber(symbol_number) == plain)
			loose = symbol;
	}
	return loose;
}

/// The symbols of `symbol` or of `group`. With a symbol or group which the map has not, error says so.
std::vector<Symbol*> symbolsOf(Map& map, const Args& a, QString& error)
{
	QStringList numbers;
	if (a.has("symbol"))
	{
		numbers = a.numbers();
	}
	else
	{
		auto const name = a.string("group");
		auto const& groups = map.symbolTree();
		auto const group = std::find_if(groups.begin(), groups.end(), [&name](const SymbolGroup& entry) { return entry.name == name; });
		if (group == groups.end())
		{
			error = QString::fromLatin1("the symbol tree of the map has no group \"%1\"").arg(name);
			return {};
		}
		numbers = symbolGroupNumbers(map, int(group - groups.begin()), true);
	}
	std::vector<Symbol*> symbols;
	for (auto const& number : qAsConst(numbers))
	{
		auto* symbol = findSymbol(map, number);
		if (!symbol)
		{
			error = QString::fromLatin1("the map has no symbol %1").arg(number);
			return {};
		}
		if (std::find(symbols.begin(), symbols.end(), symbol) == symbols.end())
			symbols.push_back(symbol);
	}
	return symbols;
}

/// The objects of the symbols, in all parts.
std::vector<const Object*> objectsOf(const Map& map, const std::vector<Symbol*>& symbols)
{
	std::vector<const Object*> objects;
	for (int p = 0; p < map.getNumParts(); ++p)
	{
		auto const* part = map.getPart(std::size_t(p));
		for (int i = 0; i < part->getNumObjects(); ++i)
		{
			auto const* object = part->getObject(i);
			if (std::find(symbols.begin(), symbols.end(), object->getSymbol()) != symbols.end())
				objects.push_back(object);
		}
	}
	return objects;
}

QString stateOf(const Args& a)
{
	auto const state = a.string("state");
	if (state != QLatin1String("visible") && state != QLatin1String("protected") && state != QLatin1String("hidden"))
		a.fail(QString::fromLatin1("unknown state \"%1\": expected \"visible\", \"protected\" or \"hidden\"").arg(state));
	return state;
}


/// The objects of one symbol get another, as "Switch symbol" does for a selection.
StepResult changeSymbol(Map& map, const Args& a)
{
	auto const from_number = a.number(a.value("from"), "from");
	auto const to_number = a.number(a.value("to"), "to");
	auto const* from = findSymbol(map, from_number);
	auto const* to = findSymbol(map, to_number);
	if (!from || !to)
		return failure(QString::fromLatin1("the map has no symbol %1").arg(from ? to_number : from_number));
	if (!Symbol::areTypesCompatible(from->getType(), to->getType()))
		return failure(QString::fromLatin1("the objects of symbol %1 cannot have symbol %2: the two are of different kinds").arg(from_number, to_number));

	auto const count = int(objectsOf(map, { const_cast<Symbol*>(from) }).size());
	if (count > 0 && from != to)
	{
		map.changeSymbolForAllObjects(from, to);
		map.undoManager().clear();
		map.setObjectsDirty();
	}
	StepResult result;
	result.details.insert(QLatin1String("objects"), count);
	return result;
}

StepResult deleteObjects(Map& map, const Args& a)
{
	QString error;
	auto const symbols = symbolsOf(map, a, error);
	if (!error.isEmpty())
		return failure(error);
	auto const count = int(objectsOf(map, symbols).size());
	for (auto const* symbol : symbols)
		map.deleteAllObjectsWithSymbol(symbol);
	if (count > 0)
	{
		// As Map::deleteSymbol(): the steps of the undo history may name the objects.
		map.undoManager().clear();
		map.setObjectsDirty();
	}
	StepResult result;
	result.details.insert(QLatin1String("objects"), count);
	return result;
}

/// A map file of the objects of the symbols, as "Export objects" of the editor writes it.
StepResult exportObjects(Map& map, const Job& job, const Args& a)
{
	auto const path = job.resolvePath(a.string("path"));
	QString error;
	auto const symbols = symbolsOf(map, a, error);
	if (!error.isEmpty())
		return failure(error);
	auto const objects = objectsOf(map, symbols);
	if (objects.empty())
		return failure(QLatin1String("there are no objects to export"));
	auto const extracted = extractMap(map, objects);
	if (!saveMapFile(*extracted, path, &error))
		return failure(error);
	StepResult result;
	result.details.insert(QLatin1String("path"), path);
	result.details.insert(QLatin1String("objects"), int(objects.size()));
	return result;
}

StepResult symbolState(Map& map, const Args& a)
{
	auto const state = stateOf(a);
	QString error;
	auto const symbols = symbolsOf(map, a, error);
	if (!error.isEmpty())
		return failure(error);
	for (auto* symbol : symbols)
	{
		// The three states of a symbol in an OCD file.
		symbol->setHidden(state == QLatin1String("hidden"));
		symbol->setProtected(state == QLatin1String("protected"));
		map.updateAllObjectsWithSymbol(symbol);
	}
	map.setSymbolsDirty();
	StepResult result;
	result.details.insert(QLatin1String("symbols"), int(symbols.size()));
	result.details.insert(QLatin1String("state"), state);
	return result;
}

}  // namespace



bool isSymbolStep(const QString& name)
{
	return name == change_symbol_step || name == delete_objects_step || name == export_objects_step || name == symbol_state_step;
}


void validateSymbolStep(const Step& step, bool map_open)
{
	Args a(step);
	if (!map_open)
		a.fail(QLatin1String("needs an open map: add an \"open\" step first"));
	auto const& name = step.name;
	if (name == change_symbol_step)
	{
		a.known({ "from", "to" });
		a.number(a.value("from"), "from");
		a.number(a.value("to"), "to");
	}
	else if (name == delete_objects_step)
	{
		a.known({ "symbol", "group" });
		a.symbolOrGroup();
	}
	else if (name == export_objects_step)
	{
		a.known({ "path", "symbol", "group" });
		a.string("path");
		a.symbolOrGroup();
	}
	else if (name == symbol_state_step)
	{
		a.known({ "symbol", "state" });
		if (!a.has("symbol"))
			a.fail(QLatin1String("needs \"symbol\": the number of a symbol, or a list of numbers"));
		a.numbers();
		stateOf(a);
	}
}


StepResult runSymbolStep(Map& map, const Job& job, const Step& step)
{
	Args a(step);
	auto const& name = step.name;
	if (name == change_symbol_step)
		return changeSymbol(map, a);
	if (name == delete_objects_step)
		return deleteObjects(map, a);
	if (name == export_objects_step)
		return exportObjects(map, job, a);
	if (name == symbol_state_step)
		return symbolState(map, a);
	return failure(QString::fromLatin1("unknown step \"%1\"").arg(name));
}


}  // namespace Cli

}  // namespace OpenOrienteering
