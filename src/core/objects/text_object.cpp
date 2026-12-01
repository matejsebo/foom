/*
 *    Copyright 2012, 2013 Thomas Schöps
 *    Copyright 2012-2019, 2025, 2026 Kai Pastor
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


#include "text_object.h"

#include <cmath>  // foom
#include <cstddef>  // foom
#include <limits>  // foom
#include <utility>  // foom

#include <QtMath>
#include <QChar>
#include <QLatin1Char>
#include <QFontMetricsF>

#include "settings.h"
#include "core/path_coord.h"  // foom
#include "core/symbols/path_text_layout.h"  // foom
#include "core/symbols/symbol.h"
#include "core/symbols/text_symbol.h"

// IWYU pragma: no_forward_declare QPointF


namespace OpenOrienteering {

// ### TextObjectPartInfo ###

int TextObjectPartInfo::getIndex(double pos_x) const
{
	int left = 0;
	int right = part_text.length();
	while (right != left)
	{
		int middle = (left + right) / 2;
		if (middle && part_text.at(middle-1).isHighSurrogate())
			--middle;
		double x = part_x + metrics.horizontalAdvance(part_text.left(middle));
		if (pos_x >= x)
		{
			if (middle >= right)
				return right;
			int middle_plus_offset = middle + 1;
			if (middle_plus_offset < part_text.length())
			{
				if (part_text.at(middle).isHighSurrogate())
					++middle_plus_offset;
			}
			double next = part_x + metrics.horizontalAdvance(part_text.left(middle_plus_offset));
			if (pos_x < next)
				if (pos_x < (x + next) / 2)
					return middle;
				else
					return middle_plus_offset;
			else
				left = middle_plus_offset;
		}
		else // if (point.x() < x)
		{
			if (middle <= 0)
				return 0;
			int middle_minus_offset = middle - 1;
			if (middle > 1)
			{
				if (part_text.at(middle_minus_offset).isLowSurrogate())
					--middle_minus_offset;
			}
			double prev = part_x + metrics.horizontalAdvance(part_text.left(middle_minus_offset));
			if (pos_x > prev)
				if (pos_x > (x + prev) / 2)
					return middle;
				else
					return middle_minus_offset;
			else
				right = middle_minus_offset;
		}
	}
	return right;
}



// ### TextObjectLineInfo ###

double TextObjectLineInfo::getX(int index) const
{
	int num_parts = part_infos.size();
	int i = 0;
	for ( ; i < num_parts; i++)
	{
		const TextObjectPartInfo& part(part_infos.at(i));
		if (index <= part.end_index)
			return part.getX(index);
	}
	
	return line_x + width;
}

int TextObjectLineInfo::getIndex(double pos_x) const
{
// TODO: evaluate std::vector<TextObjectPartInfo>::iterator it;
	int num_parts = part_infos.size();
	for (int i=0; i < num_parts; i++)
	{
		if (part_infos.at(i).part_x > pos_x)
		{
			if (i==0)
				// before first part
				return start_index;
			else if (part_infos.at(i-1).part_x + part_infos.at(i-1).width < pos_x)
			{
				// between parts
				return (pos_x - (part_infos.at(i-1).part_x + part_infos.at(i-1).width) < part_infos.at(i).part_x - pos_x)
				  ? part_infos.at(i-1).end_index
				  : part_infos.at(i).start_index;
			}
			else
				// inside part
				return part_infos.at(i-1).start_index + part_infos.at(i-1).getIndex(pos_x);
		}
	}
	return part_infos.back().start_index + part_infos.at(num_parts-1).getIndex(pos_x);
}

// ### TextObject ###

TextObject::TextObject(const Symbol* symbol)
 : Object(Object::Text, symbol)
 , h_align(AlignHCenter)
 , v_align(AlignVCenter)
{
	Q_ASSERT(!symbol || (symbol->getType() == Symbol::Text));
	coords.reserve(2); // Extra element used during saving
	coords.push_back(MapCoord(0, 0));
}

TextObject::TextObject(const TextObject& proto)
 : Object(proto)
 , text(proto.text)
 , h_align(proto.h_align)
 , v_align(proto.v_align)
 , has_single_anchor(proto.has_single_anchor)
 , size(proto.size)
 , line_infos(proto.line_infos)
{
	// nothing
}

TextObject* TextObject::duplicate() const
{
	return new TextObject(*this);
}

void TextObject::copyFrom(const Object& other)
{
	if (&other == this)
		return;
	
	Object::copyFrom(other);
	const TextObject& other_text = *other.asText();
	text = other_text.text;
	h_align = other_text.h_align;
	v_align = other_text.v_align;
	has_single_anchor = other_text.has_single_anchor;
	size = other_text.size;
	line_infos = other_text.line_infos;
}

void TextObject::setAnchorPosition(qint32 x, qint32 y)
{
	has_single_anchor = true;
	coords[0].setNativeX(x);
	coords[0].setNativeY(y);
	setOutputDirty();
}

void TextObject::setAnchorPosition(const MapCoord& coord)
{
	has_single_anchor = true;
	coords[0] = coord;
	setOutputDirty();
}

void TextObject::setAnchorPosition(const MapCoordF& coord)
{
	has_single_anchor = true;
	coords[0].setX(coord.x());
	coords[0].setY(coord.y());
	setOutputDirty();
}

MapCoordF TextObject::getAnchorCoordF() const
{
	return MapCoordF(coords[0]);
}


// foom
bool TextObject::followsPath() const
{
	return symbol && symbol->getType() == Symbol::Text && static_cast<const TextSymbol*>(symbol)->followsPath();
}

// foom
void TextObject::setAnchorPath(const MapCoordVector& path)
{
	has_single_anchor = true;
	coords = path;
	setOutputDirty();
}

void TextObject::transform(const QTransform& t)
{
	if (t.isIdentity())
		return;
	
	if (followsPath())  // foom: every coordinate of the anchor path moves
	{
		for (auto& c : coords)
		{
			const auto p = t.map(MapCoordF{c});
			c.setX(p.x());
			c.setY(p.y());
		}
		setOutputDirty();
		return;
	}
	auto& coord = coords.front();
	const auto p = t.map(MapCoordF{coord});
	coord.setX(p.x());
	coord.setY(p.y());
	setOutputDirty();
}



void TextObject::setBox(qint32 mid_x, qint32 mid_y, qreal width, qreal height)
{
	has_single_anchor = false;
	coords[0].setNativeX(mid_x);
	coords[0].setNativeY(mid_y);
	size = {width, height};
	setOutputDirty();
}

void TextObject::setBoxSize(const MapCoord& size)
{
	has_single_anchor = false;
	this->size = size;
	setOutputDirty();
}

std::vector<QPointF> TextObject::controlPoints() const
{
	auto anchor = getAnchorCoordF();
	std::vector<QPointF> handles(4, anchor);
	
	if (hasSingleAnchor())
	{
		handles.resize(1);
	}
	else
	{
		QTransform transform;
		transform.rotate(-qRadiansToDegrees(getRotation()));
		
		handles[0] += transform.map(QPointF(+getBoxWidth() / 2, -getBoxHeight() / 2));
		handles[1] += transform.map(QPointF(+getBoxWidth() / 2, +getBoxHeight() / 2));
		handles[2] += transform.map(QPointF(-getBoxWidth() / 2, +getBoxHeight() / 2));
		handles[3] += transform.map(QPointF(-getBoxWidth() / 2, -getBoxHeight() / 2));
	}
	
	return handles;
}



void TextObject::scale(const MapCoordF& center, double factor)
{
	coords.front() = MapCoord{center + (MapCoordF{coords.front()} - center) * factor};
	if (!has_single_anchor)
		size *= factor;
	setOutputDirty();
}


void TextObject::scale(double factor_x, double factor_y)
{
	auto& coord = coords.front();
	coord.setX(coord.x() * factor_x);
	coord.setY(coord.y() * factor_y);
	if (!has_single_anchor)
	{
		size.setX(size.x() * factor_x);
		size.setY(size.y() * factor_y);
	}
	setOutputDirty();
}



QTransform TextObject::calcTextToMapTransform() const
{
	const TextSymbol* text_symbol = reinterpret_cast<const TextSymbol*>(symbol);
	
	QTransform transform;
	auto const scaling = 1.0 / text_symbol->calculateInternalScaling();
	transform.translate(coords[0].x(), coords[0].y());
	if (getRotation() != 0)
		transform.rotate(-qRadiansToDegrees(getRotation()));
	transform.scale(scaling, scaling);
	
	return transform;
}

QTransform TextObject::calcMapToTextTransform() const
{
	const TextSymbol* text_symbol = reinterpret_cast<const TextSymbol*>(symbol);
	
	QTransform transform;
	auto const scaling = text_symbol->calculateInternalScaling();
	transform.scale(scaling, scaling);
	if (getRotation() != 0)
		transform.rotate(qRadiansToDegrees(getRotation()));
	transform.translate(-coords[0].x(), -coords[0].y());
	
	return transform;
}

void TextObject::setText(const QString& text)
{
	this->text = text;
	this->text.remove(QLatin1Char('\r'));
	setOutputDirty();
}

void TextObject::setHorizontalAlignment(TextObject::HorizontalAlignment h_align)
{
	this->h_align = h_align;
	setOutputDirty();
}

void TextObject::setVerticalAlignment(TextObject::VerticalAlignment v_align)
{
	this->v_align = v_align;
	setOutputDirty();
}

bool TextObject::intersectsBox(const QRectF& box) const
{
	return getExtent().intersects(box);
}

int TextObject::calcTextPositionAt(const MapCoordF& coord, bool find_line_only) const
{
	if (followsPath() && coords.size() >= 2)  // foom: the letters stand along the path
		return calcPathTextPositionAt(coord, find_line_only);
	return calcTextPositionAt(calcMapToTextTransform().map(coord), find_line_only);
}

// foom
int TextObject::calcPathTextPositionAt(const MapCoordF& coord, bool find_line_only) const
{
	// the design notes, "Text on a path".
	if (!followsPath() || coords.size() < 2)
		return -1;
	auto const layout = static_cast<const TextSymbol*>(symbol)->layoutPathText(this);
	if (layout.caret_offsets.size() < 2)
		return -1;
	PathObject anchor_path(nullptr, coords);
	anchor_path.updatePathCoords();
	if (anchor_path.parts().empty() || anchor_path.parts().front().path_coords.size() < 2)
		return -1;
	auto const& part = anchor_path.parts().front();
	// The path of the part itself: the object, which has no symbol, cannot be asked.
	auto const closest = part.findClosestPointTo(coord, std::numeric_limits<double>::max(), part.first_index, part.last_index).path_coord;
	// Along the path the text reaches from its first cursor place to its last.
	auto const along = double(closest.clen);
	if (along < layout.caret_offsets.front() || along > layout.caret_offsets.back())
		return -1;
	auto const tangent = SplitPathCoord::at(closest.clen, SplitPathCoord::begin(part.path_coords)).tangentVector();
	auto const tangent_length = std::hypot(tangent.x(), tangent.y());
	if (!(tangent_length > 0))
		return -1;
	// Across the path it reaches from the bottom to the top of its letters,
	// which stand on the side to the left of the path's direction.
	auto const dx = coord.x() - closest.pos.x();
	auto const dy = coord.y() - closest.pos.y();
	auto const up = (dx * tangent.y() - dy * tangent.x()) / tangent_length;
	if (up < layout.box_bottom || up > layout.box_top)
		return -1;
	// Before the first point of the path and after its last there is no text.
	auto const forward = (dx * tangent.x() + dy * tangent.y()) / tangent_length;
	auto const path_length = double(part.length());
	if ((along <= 1e-6 && forward < -1e-3) || (along >= path_length - 1e-6 && forward > 1e-3))
		return -1;
	if (find_line_only)
		return 0;
	std::size_t nearest = 0;
	for (std::size_t i = 1; i < layout.caret_offsets.size(); ++i)
	{
		if (std::abs(layout.caret_offsets[i] - along) < std::abs(layout.caret_offsets[nearest] - along))
			nearest = i;
	}
	return int(nearest);
}

// foom
QPolygonF TextObject::calcPathTextRange(int begin, int end) const
{
	// the design notes, "Text on a path".
	QPolygonF range;
	if (!followsPath() || coords.size() < 2)
		return range;
	if (begin > end)
		std::swap(begin, end);
	auto const layout = static_cast<const TextSymbol*>(symbol)->layoutPathText(this);
	if (begin < 0 || end >= int(layout.caret_offsets.size()))
		return range;
	PathObject anchor_path(nullptr, coords);
	anchor_path.updatePathCoords();
	if (anchor_path.parts().empty() || anchor_path.parts().front().path_coords.size() < 2)
		return range;
	auto const& part = anchor_path.parts().front();
	QPolygonF tops;
	for (int index = begin; index <= end; ++index)
	{
		auto const split = SplitPathCoord::at(PathCoord::length_type(layout.caret_offsets[std::size_t(index)]), SplitPathCoord::begin(part.path_coords));
		auto tangent = split.tangentVector();
		auto const tangent_length = std::hypot(tangent.x(), tangent.y());
		if (!(tangent_length > 0))
			return {};
		// The letters stand on the side to the left of the path's direction.
		QPointF const up(tangent.y() / tangent_length, -tangent.x() / tangent_length);
		range.push_back(split.pos + up * layout.box_bottom);
		tops.push_front(split.pos + up * layout.box_top);
	}
	range += tops;
	return range;
}

// foom
bool TextObject::pathTextOverflows() const
{
	return followsPath() && coords.size() >= 2 && !text.isEmpty()
	       && static_cast<const TextSymbol*>(symbol)->layoutPathText(this).overflow;
}

// FIXME actually this is two functions, selected by parameter find_line_only; make two functions or return TextObjectLineInfo reference
int TextObject::calcTextPositionAt(const QPointF& point, bool find_line_only) const
{
	auto click_tolerance = Settings::getInstance().getMapEditorClickTolerancePx();
	
	for (int line = 0; line < getNumLines(); ++line)
	{
		const TextObjectLineInfo* line_info = getLineInfo(line);
		if (line_info->line_y - line_info->ascent > point.y())
			return -1;	// NOTE: Only true as long as every line has a bigger or equal y value than the line before
		
		if (point.x() < line_info->line_x - click_tolerance) continue;
		if (point.y() > line_info->line_y + line_info->descent) continue;
		if (point.x() > line_info->line_x + line_info->width + click_tolerance) continue;
		
		// Position in the line rect.
		if (find_line_only)
			return line;
		else
			return line_info->getIndex(point.x());
	}
	return -1;
}

int TextObject::findLineForIndex(int index) const
{
	int line_num = 0;
	for (int line = 1; line < getNumLines(); ++line)
	{
		const TextObjectLineInfo* line_info = getLineInfo(line);
		if (index < line_info->start_index)
			break;
		line_num = line;
	}
	return line_num;
}

const TextObjectLineInfo& TextObject::findLineInfoForIndex(int index) const
{
	const TextObjectLineInfo* line_info = getLineInfo(0);
	for (int line = 1; line < getNumLines(); ++line)
	{
		const TextObjectLineInfo* next_line_info = getLineInfo(line);
		if (index < next_line_info->start_index)
			break;
		line_info = next_line_info;
	}
	return *line_info;
}

namespace {

/**
 * foom: Spreads a line over the box width by widening its spaces.
 *
 * The single part of the line is split into one part per word so that the
 * cursor and the underline follow. See the design notes,
 * "Text symbol properties".
 */
void justifyLine(std::vector<TextObjectPartInfo>& part_infos, double right_edge, const QFontMetricsF& metrics)
{
	auto const part = part_infos.front();
	auto const num_gaps = part.part_text.count(QLatin1Char(' '));
	if (num_gaps <= 0)
		return;
	
	auto const space = metrics.horizontalAdvance(QString(QLatin1Char(' ')));
	std::vector<TextObjectPartInfo> words;
	words.reserve(std::size_t(num_gaps) + 1);
	auto natural = num_gaps * space;
	auto word_start = 0;
	for (auto i = 0; i <= part.part_text.length(); ++i)
	{
		if (i < part.part_text.length() && part.part_text.at(i) != QLatin1Char(' '))
			continue;
		auto const word = part.part_text.mid(word_start, i - word_start);
		auto const width = metrics.horizontalAdvance(word);
		natural += width;
		words.push_back({ word, part.start_index + word_start, part.start_index + i, 0.0, width, metrics });
		word_start = i + 1;
	}
	
	auto const extra = (right_edge - part.part_x - natural) / num_gaps;
	if (extra <= 0.0)
		return;
	auto x = part.part_x;
	for (auto& word : words)
	{
		word.part_x = x;
		x += word.width + space + extra;
	}
	part_infos = std::move(words);
}

/** foom: Returns true if the text has a row of spaces. */
bool hasSpaceRun(const QString& text)
{
	return text.contains(QLatin1String("  "));
}

/**
 * foom: Splits the parts of a line at the rows of spaces which are set the
 * legacy way, so that the letters, the cursor and the underline follow.
 * See the design notes, "Runs of spaces".
 */
void splitSpaceRuns(std::vector<TextObjectPartInfo>& part_infos, const TextSymbol& symbol)
{
	std::vector<TextObjectPartInfo> pieces;
	pieces.reserve(part_infos.size());
	for (auto const& part : part_infos)
	{
		if (!hasSpaceRun(part.part_text))
		{
			pieces.push_back(part);
			continue;
		}
		for (auto const& piece : symbol.spaceRunPieces(part.part_text))
			pieces.push_back({ part.part_text.mid(piece.start, piece.end - piece.start), part.start_index + piece.start, part.start_index + piece.end, part.part_x + piece.x, piece.width, part.metrics });
	}
	part_infos = std::move(pieces);
}

}  // namespace


void TextObject::prepareLineInfos() const
{
	const TextSymbol* text_symbol = reinterpret_cast<const TextSymbol*>(symbol);
	
	double scaling = text_symbol->calculateInternalScaling();
	QFontMetricsF metrics = text_symbol->getFontMetrics();
	double line_spacing = text_symbol->getLineSpacing() * metrics.lineSpacing();
	double paragraph_spacing = scaling * text_symbol->getParagraphSpacing() + (text_symbol->hasLineBelow() ? (scaling * (text_symbol->getLineBelowDistance() + text_symbol->getLineBelowWidth())) : 0);
	double ascent = metrics.ascent();
	
	// foom: indents and justification, see the design notes, "Text symbol properties".
	bool const indented_alignment = h_align == TextObject::AlignLeft || h_align == TextObject::AlignJustify;
	double const indent_first = indented_alignment ? scaling * 0.001 * text_symbol->getIndentFirst() : 0.0;
	double const indent_other = indented_alignment ? scaling * 0.001 * text_symbol->getIndentOther() : 0.0;
	bool paragraph_start = true;
	// foom: rows of spaces set the legacy way, see the design notes, "Runs of spaces".
	bool const legacy_space_runs = text_symbol->hasLegacySpaceRuns();
	
	bool word_wrap = ! hasSingleAnchor();
	double box_width  = word_wrap ? (scaling * getBoxWidth())  : 0.0;
	double box_height = word_wrap ? (scaling * getBoxHeight()) : 0.0;
	
	int text_end = text.length();
	const QLatin1Char line_break('\n');
	const QLatin1Char part_break('\t');
	const QLatin1Char word_break(' ');
	
	line_infos.clear();
	
	// Initialize offsets
	
	double line_x = 0.0;
	if (h_align == TextObject::AlignLeft || h_align == TextObject::AlignJustify)  // foom
		line_x -= 0.5 * box_width;
	else if (h_align == TextObject::AlignRight)
		line_x += 0.5 * box_width;

	double line_y = 0.0;
	if (v_align == TextObject::AlignTop || v_align == TextObject::AlignBaseline)
		line_y += -0.5 * box_height;
	if (v_align != TextObject::AlignBaseline)
		line_y += ascent;
	
	// Determine lines and parts
	
	//double next_line_x_offset = 0; // to keep indentation after word wrap in a line with tabs
	int num_paragraphs = 0;
	int line_start = 0;
	while (line_start <= text_end) 
	{
		// Initialize input line
		double line_width = 0.0;
		int line_end = text.indexOf(line_break, line_start);
		if (line_end == -1)
			line_end = text_end;
		bool paragraph_end = true;
		
		std::vector<TextObjectPartInfo> part_infos;
		
		int part_start = line_start;
		double part_x = line_x + (paragraph_start ? indent_first : indent_other);  // foom
		
		while (part_start <= line_end)
		{
			// Initialize part (sequence of letters terminated by tab or line break)
			int part_end = text.indexOf(part_break, part_start);
			if (part_end == -1)
				part_end = line_end;
			else if (part_end > line_end)
				part_end = line_end;
			
			if (part_start > 0 && text[part_start - 1] == part_break)
				part_x = line_x + text_symbol->getNextTab(part_x - line_x);
			
			QString part = text.mid(part_start, part_end - part_start);
			double part_width = metrics.boundingRect(part).width();
			if (legacy_space_runs && hasSpaceRun(part))  // foom
				part_width = text_symbol->spaceRunsAdvance(part);
			
			if (word_wrap)
			{
				// shrink overflowing part to maximum possible size
				while (part_x + part_width - line_x > box_width)
				{
					// find latest possible break
					int new_part_end =  text.lastIndexOf(word_break, part_end - 1);
					if (new_part_end <= part_start)
					{
						// part won't fit
						if (part_start > line_start)
						{
							// don't put another part on this line
							part_end = part_start - 1;
							paragraph_end = false;
						}
						break;
					}
					
					paragraph_end = false;
					
					// Shrink the part and the line
					part_end = new_part_end;
					part = text.mid(part_start, part_end - part_start);
					part_width = metrics.horizontalAdvance(part);
					if (legacy_space_runs && hasSpaceRun(part))  // foom
						part_width = text_symbol->spaceRunsAdvance(part);
					line_end = part_end;
				}
			}
			if (part_end < part_start)
				break;
			
			// Add the current part
			part_infos.push_back( { part, part_start, part_end, part_x, metrics.horizontalAdvance(part), metrics } );
			
			// Advance to next part position
			part_start = part_end + 1;
			part_x += part_width;
		}
		
		TextObjectPartInfo& last_part_info = part_infos.back();
		line_end   = last_part_info.end_index;
		line_width = last_part_info.part_x + last_part_info.width - line_x;
		if (h_align == TextObject::AlignJustify && word_wrap && !paragraph_end && part_infos.size() == 1)  // foom
		{
			justifyLine(part_infos, line_x + box_width, metrics);
			line_width = part_infos.back().part_x + part_infos.back().width - line_x;
		}
		else if (legacy_space_runs)  // foom: a justified line spreads its spaces by its own rule
		{
			splitSpaceRuns(part_infos, *text_symbol);
			line_width = part_infos.back().part_x + part_infos.back().width - line_x;
		}
		
		// Jump over whitespace after the end of the line and check if it contains a newline character to determine if it is a paragraph end
		int next_line_start = line_end + 1;
		/*while (next_line_start < text.size() && (text[next_line_start] == line_break || text[next_line_start] == part_break || text[next_line_start] == word_break))
		{
			if (text[next_line_start - 1] == line_break)
			{
				paragraph_end = true;
				break;
			}
			++next_line_start;
		}*/
		
		line_infos.push_back( { line_start, line_end, paragraph_end, line_x, line_y, line_width, metrics.ascent(), metrics.descent(), part_infos } );
		
		// Advance to next line
		line_y += line_spacing;
		if (paragraph_end)
		{
			line_y += paragraph_spacing;
			num_paragraphs++;
		}
		line_start = next_line_start;
		paragraph_start = paragraph_end;  // foom
	}
	
	// Update the line and part offset for every other alignment than top-left or baseline-left
	
	double delta_y = 0.0;
	if (v_align == TextObject::AlignBottom || v_align == TextObject::AlignVCenter)
	{
		int num_lines = getNumLines();
		double height = ascent + (num_lines - 1) * line_spacing + (num_paragraphs - 1) * paragraph_spacing;
		
		if (v_align == TextObject::AlignVCenter)
			delta_y = -0.5 * height;
		else if (v_align == TextObject::AlignBottom)
			delta_y = -height + 0.5 * box_height;
	}
	
	if (delta_y != 0.0 || h_align != TextObject::AlignLeft)
	{
		int num_lines = getNumLines();
		for (int i = 0; i < num_lines; i++)
		{
			TextObjectLineInfo* line_info = &line_infos[i];
			
			double delta_x = 0.0;
			if (h_align == TextObject::AlignHCenter)
				delta_x = -0.5 * line_info->width;
			else if (h_align == TextObject::AlignRight)
				delta_x -= line_info->width;
			
			line_info->line_x += delta_x;
			line_info->line_y += delta_y;
			
			int num_parts = line_info->part_infos.size();
			for (int j = 0; j < num_parts; j++)
			{
				line_info->part_infos.at(j).part_x += delta_x;
			}
		}
	}
}


}  // namespace OpenOrienteering
