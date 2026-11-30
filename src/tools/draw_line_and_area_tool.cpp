/*
 *    Copyright 2012, 2013 Thomas Schöps
 *    Copyright 2013-2015 Kai Pastor
 *
 *    This file is part of OpenOrienteering.
 *
 *    OpenOrienteering is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    OpenOrienteering is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with OpenOrienteering.  If not, see <http://www.gnu.org/licenses/>.
 */


#include "draw_line_and_area_tool.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

#include <QtGlobal>
#include <QFlags>
#include <QPainter>
#include <QPoint>

#include "tools/drawing_settings.h"  // foom
#include "core/map.h"
#include "core/map_coord.h"
#include "core/map_part.h"
#include "core/map_view.h"
#include "core/objects/object.h"
#include "core/renderables/renderable.h"
#include "core/symbol_tree.h"  // foom
#include "core/symbols/combined_symbol.h"
#include "core/symbols/line_symbol.h"
#include "core/symbols/point_symbol.h"
#include "core/symbols/symbol.h"
#include "gui/map/map_editor.h"
#include "gui/map/map_widget.h"
#include "undo/object_undo.h"
#include "util/util.h"


namespace OpenOrienteering {

DrawLineAndAreaTool::DrawLineAndAreaTool(MapEditorController* editor, Type type, QAction* tool_action, bool is_helper_tool)
: MapEditorTool(editor, type, tool_action)
, path_combination(duplicate(*Map::getCoveringCombinedLine()))
, renderables(new MapRenderables(map()))
, is_helper_tool(is_helper_tool)
{
	// Helper tools don't draw the active symbol.
	if (!is_helper_tool)
	{
		drawing_symbol = editor->activeSymbol();
		if (drawing_symbol)
			createPreviewPoints();
		
	}
	
	connect(editor, &MapEditorController::activeSymbolChanged, this, &DrawLineAndAreaTool::setDrawingSymbol);
}


DrawLineAndAreaTool::~DrawLineAndAreaTool()
{
	deletePreviewObjects();
}



void DrawLineAndAreaTool::leaveEvent(QEvent* event)
{
	Q_UNUSED(event);
	
	if (!editingInProgress())
		map()->clearDrawingBoundingBox();
}

void DrawLineAndAreaTool::finishEditing()
{
	finishDrawing();
	MapEditorTool::finishEditing();
}

void DrawLineAndAreaTool::setDrawingSymbol(const Symbol* symbol)
{
	// Avoid using deleted symbol
	if (map()->findSymbolIndex(drawing_symbol) == -1)
		symbol = nullptr;
	
	// End current editing
	if (editingInProgress())
	{
		if (symbol)
			finishDrawing();
		else
			abortDrawing();
	}
	
	// Handle new symbol
	if (!is_helper_tool)
		drawing_symbol = symbol;
	
	if (!symbol)
		deactivate();
	else if (symbol->isHidden())
		deactivate();
	else if ((symbol->getType() & (Symbol::Line | Symbol::Area | Symbol::Combined)) == 0)
		switchToDefaultDrawTool(symbol);
	else
		createPreviewPoints();
}

void DrawLineAndAreaTool::createPreviewPoints()
{
	deletePreviewObjects();
	
	preview_point_radius = 0;
	addPreviewPointSymbols(drawing_symbol);
	
	// Create objects for the new symbols
	for (auto& preview_point_vector : preview_points)
	{
		preview_point_vector.resize(preview_point_symbols.size());
		std::transform(begin(preview_point_symbols), end(preview_point_symbols), begin(preview_point_vector),
		               [](const auto* symbol) { return new PointObject(symbol); });
	}
}

void DrawLineAndAreaTool::setPreviewPointsPosition(const MapCoordF& map_coord, int points_index)
{
	const auto& preview_point_vector = preview_points[std::size_t(points_index)];
	for (auto* preview_point : preview_point_vector)
	{
		if (preview_points_shown)
			renderables->removeRenderablesOfObject(preview_point, false);
		preview_point->setPosition(map_coord);
		preview_point->update();
		renderables->insertRenderablesOfObject(preview_point);
	}
	preview_points_shown = true;
}

void DrawLineAndAreaTool::hidePreviewPoints()
{
	if (preview_points_shown)
	{
		for (const auto& preview_point_vector : preview_points)
		{
			for (const auto* preview_point : preview_point_vector)
				renderables->removeRenderablesOfObject(preview_point, false);
		}
		
		preview_points_shown = false;
	}
}

void DrawLineAndAreaTool::includePreviewRects(QRectF& rect)
{
	if (preview_path)
		rectIncludeSafe(rect, preview_path->getExtent());
	
	if (preview_points_shown)
	{
		for (const auto& preview_point_vector : preview_points)
		{
			for (const auto* preview_point : preview_point_vector)
				rectIncludeSafe(rect, preview_point->getExtent());
		}
	}
}

void DrawLineAndAreaTool::drawPreviewObjects(QPainter* painter, MapWidget* widget)
{
	if (preview_path || preview_points_shown)
	{
		const MapView* map_view = widget->getMapView();
		painter->save();
		painter->translate(widget->width() / 2.0 + map_view->panOffset().x(),
						   widget->height() / 2.0 + map_view->panOffset().y());
		painter->setWorldTransform(map_view->worldTransform(), true);
		
		RenderConfig config = { *map(), map_view->calculateViewedRect(widget->viewportToView(widget->rect())), map_view->calculateFinalZoomFactor(), RenderConfig::Tool, 0.5 };
		renderables->draw(painter, config);
		
		painter->restore();
	}
}

void DrawLineAndAreaTool::startDrawing()
{
	auto num_symbol_parts = Map::getCoveringCombinedLine()->getNumParts();
	if (drawing_symbol)
	{
		path_combination->setNumParts(num_symbol_parts + 1);
		path_combination->setPart(num_symbol_parts, drawing_symbol, false);
	}
	else
	{
		path_combination->setNumParts(num_symbol_parts);
	}
	
	preview_path = new PathObject(path_combination.get());
	
	setEditingInProgress(true);
}

void DrawLineAndAreaTool::updatePreviewPath()
{
	renderables->removeRenderablesOfObject(preview_path, false);
	preview_path->update();
	renderables->insertRenderablesOfObject(preview_path);
}

void DrawLineAndAreaTool::abortDrawing()
{
	renderables->removeRenderablesOfObject(preview_path, false);
	delete preview_path;
	map()->clearDrawingBoundingBox();
	
	preview_path = nullptr;
	
	setEditingInProgress(false);
	
	emit pathAborted();
}

void DrawLineAndAreaTool::finishDrawing()
{
    finishDrawing(nullptr);
}

// foom: the design notes, "Join while drawing"
PathObject* DrawLineAndAreaTool::autoJoinTarget()
{
	if (!preview_path || !drawing_symbol || !(drawing_symbol->getContainedTypes() & Symbol::Line)
	    || preview_path->parts().empty() || preview_path->parts().front().isClosed() || preview_path->getCoordinateCount() < 2)
		return nullptr;
	auto const tolerance = autoJoinToleranceMm();
	auto const& coords = preview_path->getRawCoordinateVector();
	auto const first = MapCoordF(coords.front());
	auto const last = MapCoordF(coords.back());
	// A line of the drawing symbol is taken before one of another symbol of its group.
	PathObject* best[2] = { nullptr, nullptr };
	double best_distance[2] = { tolerance, tolerance };
	auto const across_groups = autoJoinAcrossGroups();
	auto* part = map()->getCurrentPart();
	for (int i = 0; i < part->getNumObjects(); ++i)
	{
		auto* object = part->getObject(i);
		if (object == preview_path || object->getType() != Object::Path)
			continue;
		auto const kind = object->getSymbol() == drawing_symbol ? 0 : 1;
		if (kind == 1
		    && (!across_groups || !object->getSymbol()
		        || object->getSymbol()->getType() != Symbol::Line
		        || !symbolsShareGroup(*map(), drawing_symbol, object->getSymbol())))
			continue;
		auto* path = object->asPath();
		for (auto const& other : path->parts())
		{
			if (other.isClosed())
				continue;
			for (auto const* end : { &path->getRawCoordinateVector()[other.first_index], &path->getRawCoordinateVector()[other.last_index] })
			{
				for (auto const& mine : { first, last })
				{
					auto const distance = mine.distanceTo(MapCoordF(*end));
					if (distance <= best_distance[kind])
					{
						best_distance[kind] = distance;
						best[kind] = path;
					}
				}
			}
		}
	}
	return best[0] ? best[0] : best[1];
}

void DrawLineAndAreaTool::finishDrawing(PathObject* append_to_object)
{
	// foom: the design notes, "Join while drawing"
	auto connect_threshold_sq = 0.01*0.01;
	if (!append_to_object && !is_helper_tool && autoJoinEnabled())
	{
		append_to_object = autoJoinTarget();
		if (append_to_object)
			connect_threshold_sq = autoJoinToleranceMm() * autoJoinToleranceMm();
	}

	if (preview_path)
	{
		renderables->removeRenderablesOfObject(preview_path, false);
	
		if (preview_path->getRawCoordinateVector().empty())
		{
			qDebug("DrawLineAndAreaTool::finishDrawing called with empty preview object");
		}
		else if (!is_helper_tool)
		{
			Q_ASSERT(drawing_symbol);
			preview_path->setSymbol(drawing_symbol, true);
			
			bool can_be_appended = false;
			if (append_to_object)
				can_be_appended = append_to_object->canBeConnected(preview_path, connect_threshold_sq);  // foom: was 0.01*0.01
			
			if (can_be_appended)
			{
				auto undo_duplicate = append_to_object->duplicate();
				append_to_object->connectIfClose(preview_path, connect_threshold_sq);  // foom: was 0.01*0.01
				delete preview_path;
				
				auto cur_part = map()->getCurrentPart();
				auto undo_step = new ReplaceObjectsUndoStep(map());
				undo_step->addObject(cur_part->findObjectIndex(append_to_object), undo_duplicate);
				map()->push(undo_step);
				
				// foom: a line joined onto one of another symbol of its group is
				// not selected: the selection would make that symbol the active
				// one, which ends this tool while it finishes.
				map()->clearObjectSelection(false);
				if (append_to_object->getSymbol() == drawing_symbol)
					map()->addObjectToSelection(append_to_object, true);
				else
					map()->emitSelectionChanged();
				// foom: the longer line is drawn at once, also when it is not selected.
				append_to_object->update();
				map()->setObjectAreaDirty(append_to_object->getExtent());
			}
			else
			{
				int index = map()->addObject(preview_path);
				map()->clearObjectSelection(false);
				map()->addObjectToSelection(preview_path, true);
				
				auto undo_step = new DeleteObjectsUndoStep(map());
				undo_step->addObject(index);
				map()->push(undo_step);
			}
		}
	}
	map()->clearDrawingBoundingBox();
	map()->setObjectsDirty();
	
	setEditingInProgress(false);
	
	if (is_helper_tool)
	{
		if (preview_path)
		{
			// Ugly HACK to make it possible to delete this tool as response to pathFinished
			PathObject* temp_path = preview_path;
			preview_path = nullptr;
			emit pathFinished(temp_path);
			delete temp_path;
		}
		else
			emit pathAborted();
	}
	else
		preview_path = nullptr;
}

void DrawLineAndAreaTool::deletePreviewObjects()
{
	for (auto& preview_point_vector : preview_points)
	{
		for (const auto* preview_point : preview_point_vector)
			renderables->removeRenderablesOfObject(preview_point, false);
		preview_point_vector.clear();
	}
	
	auto is_external = begin(preview_point_symbols_external);
	for (auto* symbol : preview_point_symbols)
	{
		if (!*is_external)
			delete symbol;
		++is_external;
	}
	preview_point_symbols.clear();
	preview_point_symbols_external.clear();

	if (preview_path)
	{
		renderables->removeRenderablesOfObject(preview_path, false);
		delete preview_path;
		preview_path = nullptr;
	}
	//drawing_in_progress = false; // FIXME: does not belong here
}

void DrawLineAndAreaTool::addPreviewPointSymbols(const Symbol* symbol)
{
	if (!symbol)
	{
		// Don't abort in release build
		Q_ASSERT(symbol); 
	}
	else if (symbol->getType() == Symbol::Line)
	{
		const LineSymbol* line = reinterpret_cast<const LineSymbol*>(symbol);
		
		bool has_main_line = line->getLineWidth() > 0 && line->getColor();
		bool has_border_line = line->hasBorder() && (line->getBorder().isVisible() || line->getRightBorder().isVisible());
		if (has_main_line || has_border_line)
		{
			if (has_main_line)
			{
				auto preview = new PointSymbol();
				preview->setInnerRadius(line->getLineWidth() / 2);
				preview->setInnerColor(line->getColor());
				preview_point_symbols.push_back(preview);
				preview_point_symbols_external.push_back(false);
				if (preview->getInnerColor())
					preview_point_radius = qMax(preview_point_radius, preview->getInnerRadius());
			}
			if (has_border_line)
			{
				addPreviewPointSymbolsForBorder(line, &line->getBorder());
				if (line->areBordersDifferent())
					addPreviewPointSymbolsForBorder(line, &line->getRightBorder());
			}
		}
		else if (line->getMidSymbol() && !line->getMidSymbol()->isEmpty())
		{
			preview_point_symbols.push_back(line->getMidSymbol());
			preview_point_symbols_external.push_back(true);
			if (line->getMidSymbol()->getOuterColor())
				preview_point_radius = qMax(preview_point_radius, line->getMidSymbol()->getInnerRadius() + line->getMidSymbol()->getOuterWidth());
			else if (line->getMidSymbol()->getInnerColor())
				preview_point_radius = qMax(preview_point_radius, line->getMidSymbol()->getInnerRadius());
		}
	}
	else if (symbol->getType() == Symbol::Combined)
	{
		const CombinedSymbol* combined = reinterpret_cast<const CombinedSymbol*>(symbol);
		
		int size = combined->getNumParts();
		for (int i = 0; i < size; ++i)
		{
			if (combined->getPart(i))
				addPreviewPointSymbols(combined->getPart(i));
		}
	}
}

void DrawLineAndAreaTool::addPreviewPointSymbolsForBorder(const LineSymbol* line, const LineSymbolBorder* border)
{
	if (!border->isVisible())
		return;
	
	auto preview = new PointSymbol();
	preview->setInnerRadius(line->getLineWidth() / 2 - border->width / 2 + border->shift);
	preview->setOuterWidth(border->width);
	preview->setOuterColor(border->color);
	
	preview_point_symbols.push_back(preview);
	preview_point_symbols_external.push_back(false);
	
	if (preview->getOuterColor())
		preview_point_radius = qMax(preview_point_radius, preview->getInnerRadius() + preview->getOuterWidth());
}


}  // namespace OpenOrienteering
