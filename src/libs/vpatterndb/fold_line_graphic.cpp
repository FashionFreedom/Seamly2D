//-----------------------------------------------------------------------------
//  @file   fold_line_graphic.cpp
//  @author slspencer
//
//  @brief  Arrow line and "Place On Fold" label that mark the fold line of a piece.
//  @copyright
//  This source code is part of the Seamly2D project, a pattern making
//  CAD program for parametric apparel design.
//  Copyright (C) Seamly2D Project
//  <https://github.com/fashionfreedom/seamly2d> All Rights Reserved.
//
//  SPDX-License-Identifier: GPL-3.0-or-later
//  License text: https://www.gnu.org/licenses/gpl-3.0.html
//
//  Seamly2D is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  Seamly2D is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with Seamly2D.  If not, see <http://www.gnu.org/licenses/>.
//-----------------------------------------------------------------------------

#include "fold_line_graphic.h"

#include "../vgeometry/vgobject.h"

#include <QCoreApplication>
#include <QFontMetricsF>
#include <QtMath>

namespace pattern_piece
{
namespace
{
/// @brief Label text height, as a part of the arrow line width.
constexpr qreal label_height_ratio = 0.5;

/// @brief Largest label text width, as a part of the arrow line length.
constexpr qreal label_width_ratio = 0.8;

/// @brief Largest angle in degrees from the vertical that still counts as vertical.
constexpr qreal vertical_tolerance = 1.0;

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns twice the signed area of a closed polygon.
/// @return positive when the polygon turns from the x axis to the y axis; 0 for fewer than 3 points.
qreal signedArea(const QVector<QPointF>& points)
{
    qreal area = 0;
    for (int i = 0; i < points.size(); ++i)
    {
        const QPointF& a = points.at(i);
        const QPointF& b = points.at((i + 1) % points.size());
        area += a.x() * b.y() - b.x() * a.y();
    }
    return area;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns true when the fold line runs against the outline direction.
/// @param fold_line fold line.
/// @param outline closed outline.
/// @return false when no outline edge lies on the fold line.
bool runsAgainstOutline(const QLineF& fold_line, const QVector<QPointF>& outline)
{
    for (int i = 0; i < outline.size(); ++i)
    {
        // An outline edge on the fold line gives the outline direction there.
        const QPointF& from = outline.at(i);
        const QPointF& to = outline.at((i + 1) % outline.size());
        if (QLineF(from, to).length() > VGObject::accuracyPointOnLine
            && VGObject::IsPointOnLineSegment(from, fold_line.p1(), fold_line.p2())
            && VGObject::IsPointOnLineSegment(to, fold_line.p1(), fold_line.p2()))
        {
            return QPointF::dotProduct(to - from, fold_line.p2() - fold_line.p1()) < 0;
        }
    }
    return false;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the points mapped by @p transform.
QVector<QPointF> mapPoints(const QTransform& transform, const QVector<QPointF>& points)
{
    QVector<QPointF> mapped;
    mapped.reserve(points.size());
    for (const QPointF& point : points)
    {
        mapped.append(transform.map(point));
    }
    return mapped;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
/// @brief Makes a null graphic.
FoldLineGraphic::FoldLineGraphic()
    : m_fold_line()
    , m_arrow_line()
    , m_start_arrow_head()
    , m_end_arrow_head()
    , m_label_center()
    , m_label_room(0)
    , m_label_length(0)
{
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Places the arrow line and the label of a fold line.
/// @param fold_line begin node to end node, either way along the outline.
/// @param outline main path points in path direction. The graphic goes on the inside of the piece.
/// @param length arrow line length, arrow tip to arrow tip. The fold line length limits it.
/// @param width arrow line width, fold line to arrow line. It also sizes the label.
/// @param arrow_length arrow head length, tip to base. The arrow line width limits it.
/// @param arrow_width arrow head width across its base.
///
/// The graphic is null for a null fold line, fewer than 3 outline points, or a size that is not a positive number.
FoldLineGraphic::FoldLineGraphic(const QLineF& fold_line, const QVector<QPointF>& outline, qreal length, qreal width,
                                 qreal arrow_length, qreal arrow_width)
    : FoldLineGraphic()
{
    const auto is_size = [](qreal size)
    {
        return size > 0 && !qIsInf(size);
    };

    // The outline turn direction gives the inside of the piece.
    const qreal area = signedArea(outline);
    const qreal fold_length = fold_line.length();
    if (outline.size() < 3 || qFuzzyIsNull(area) || fold_length <= 0 || !is_size(length) || !is_size(width)
        || !is_size(arrow_length) || !is_size(arrow_width))
    {
        return;
    }

    // The inside lies left of the outline direction for a positive area. A fold line against it swaps sides.
    const QPointF along = (fold_line.p2() - fold_line.p1()) / fold_length;
    const bool inside_left = (area > 0) != runsAgainstOutline(fold_line, outline);
    const QPointF inside = inside_left ? QPointF(-along.y(), along.x()) : QPointF(along.y(), -along.x());

    // The heads stay on the arrow line ends, between the fold line and the arrow line.
    const qreal straight = qMin(length, fold_length);
    const qreal head = qMin(arrow_length, width);
    const qreal half_width = arrow_width / 2;

    // Arrow tips on the fold line, centered between its ends.
    const QPointF middle = (fold_line.p1() + fold_line.p2()) / 2;
    const QPointF start_tip = middle - along * (straight / 2);
    const QPointF end_tip = middle + along * (straight / 2);
    const QPointF start_base = start_tip + inside * head;
    const QPointF end_base = end_tip + inside * head;

    m_fold_line = fold_line;
    m_arrow_line = {start_base, start_tip + inside * width, end_tip + inside * width, end_base};
    m_start_arrow_head = {start_tip, start_base + along * half_width, start_base - along * half_width};
    m_end_arrow_head = {end_tip, end_base + along * half_width, end_base - along * half_width};
    m_label_center = middle + inside * (width / 2);
    m_label_room = width;
    m_label_length = straight;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns true when the graphic has nothing to draw.
bool FoldLineGraphic::isNull() const
{
    return m_arrow_line.isEmpty();
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the fold line; a null line for a null graphic.
QLineF FoldLineGraphic::foldLine() const
{
    return m_fold_line;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the arrow line: 4 points, start head base to end head base. Empty for a null graphic.
QVector<QPointF> FoldLineGraphic::arrowLine() const
{
    return m_arrow_line;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the start side arrow head: tip, then the two base corners.
QVector<QPointF> FoldLineGraphic::startArrowHead() const
{
    return m_start_arrow_head;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the end side arrow head: tip, then the two base corners.
QVector<QPointF> FoldLineGraphic::endArrowHead() const
{
    return m_end_arrow_head;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the label center, halfway between the fold line and the arrow line.
QPointF FoldLineGraphic::labelCenter() const
{
    return m_label_center;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the label rotation in degrees. See uprightAngle().
qreal FoldLineGraphic::labelAngle() const
{
    return uprightAngle(m_fold_line);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the fold line to arrow line distance.
qreal FoldLineGraphic::labelRoom() const
{
    return m_label_room;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the arrow tip to arrow tip distance.
qreal FoldLineGraphic::labelLength() const
{
    return m_label_length;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the graphic moved by @p transform.
///
/// The label moves but does not turn with the transform; its angle follows the mapped fold line. After a mirror the
/// text still reads upright.
FoldLineGraphic FoldLineGraphic::mapped(const QTransform& transform) const
{
    FoldLineGraphic result;
    if (!isNull())
    {
        const qreal scale = qSqrt(qAbs(transform.determinant()));
        result.m_fold_line = transform.map(m_fold_line);
        result.m_arrow_line = mapPoints(transform, m_arrow_line);
        result.m_start_arrow_head = mapPoints(transform, m_start_arrow_head);
        result.m_end_arrow_head = mapPoints(transform, m_end_arrow_head);
        result.m_label_center = transform.map(m_label_center);
        result.m_label_room = m_label_room * scale;
        result.m_label_length = m_label_length * scale;
    }
    return result;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns @p base sized for the label.
///
/// The text is half the arrow width high. A text wider than 80% of the arrow length gets smaller.
QFont FoldLineGraphic::labelFont(const QFont& base) const
{
    QFont font = base;
    int pixel_size = qMax(1, qFloor(m_label_room * label_height_ratio));
    font.setPixelSize(pixel_size);

    const qreal width = QFontMetricsF(font).horizontalAdvance(labelText());
    const qreal widest = m_label_length * label_width_ratio;
    if (width > widest && width > 0)
    {
        pixel_size = qMax(1, qFloor(pixel_size * widest / width));
        font.setPixelSize(pixel_size);
    }
    return font;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the transform that centers a text box on the label center and turns it.
/// @param text_size text box size; the box top left corner is at (0, 0).
QTransform FoldLineGraphic::labelTransform(const QSizeF& text_size) const
{
    // Applied last to first: center the box on (0, 0), turn it, move it to the label center.
    QTransform transform;
    transform.translate(m_label_center.x(), m_label_center.y());
    transform.rotate(labelAngle());
    transform.translate(-text_size.width() / 2, -text_size.height() / 2);
    return transform;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the label text as outlines, in place; empty for a null graphic.
/// @param base font family and style; labelFont() sets the size.
QPainterPath FoldLineGraphic::labelPath(const QFont& base) const
{
    QPainterPath path;
    if (isNull())
    {
        return path;
    }

    const QFont font = labelFont(base);
    const QFontMetricsF metrics(font);
    const QString text = labelText();
    path.addText(0, metrics.ascent(), font, text); // text box top left at (0, 0)
    return labelTransform(QSizeF(metrics.horizontalAdvance(text), metrics.height())).map(path);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the translated label text.
QString FoldLineGraphic::labelText()
{
    return QCoreApplication::translate("FoldLineGraphic", "Place On Fold");
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the rotation that lays a text along @p line, never upside down.
/// @return degrees in [-91, 89), clockwise on screen, as QTransform::rotate() takes them. A line within 1 degree of
///         vertical gives about -90: the text reads bottom to top in both directions and after a mirror.
qreal FoldLineGraphic::uprightAngle(const QLineF& line)
{
    qreal angle = qRadiansToDegrees(qAtan2(line.dy(), line.dx()));
    if (angle >= 90 - vertical_tolerance)
    {
        angle -= 180;
    }
    else if (angle < -90 - vertical_tolerance)
    {
        angle += 180;
    }
    return angle;
}
} // namespace pattern_piece
