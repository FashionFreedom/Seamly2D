//-----------------------------------------------------------------------------
//  @file   fold_line_graphic.h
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

#ifndef FOLD_LINE_GRAPHIC_H
#define FOLD_LINE_GRAPHIC_H

#include <QFont>
#include <QLineF>
#include <QPainterPath>
#include <QPointF>
#include <QSizeF>
#include <QString>
#include <QTransform>
#include <QVector>

/// @brief Piece marks computed from the piece data.
namespace pattern_piece
{
/// @brief Arrow line and "Place On Fold" label of a fold line.
///
/// The arrow line lies inside the piece, parallel to the fold line and centered on it. Its ends bend toward the fold
/// line, and their arrow heads touch it. The label lies between the fold line and the arrow line. Piece formulas set
/// the arrow line length and width, and the arrow head length and width. All points use the coordinates of the fold
/// line.
class FoldLineGraphic
{
public:
                     FoldLineGraphic();
                     FoldLineGraphic(const QLineF& fold_line, const QVector<QPointF>& outline, qreal length,
                                     qreal width, qreal arrow_length, qreal arrow_width);

    bool             isNull() const;
    QLineF           foldLine() const;
    QVector<QPointF> arrowLine() const;
    QVector<QPointF> startArrowHead() const;
    QVector<QPointF> endArrowHead() const;
    QPointF          labelCenter() const;
    qreal            labelAngle() const;
    qreal            labelRoom() const;
    qreal            labelLength() const;

    FoldLineGraphic  mapped(const QTransform& transform) const;
    QFont            labelFont(const QFont& base) const;
    QTransform       labelTransform(const QSizeF& text_size) const;
    QPainterPath     labelPath(const QFont& base) const;

    static QString   labelText();
    static qreal     uprightAngle(const QLineF& line);

private:
    QLineF           m_fold_line;        ///< Begin node to end node.
    QVector<QPointF> m_arrow_line;       ///< Start head base to end head base.
    QVector<QPointF> m_start_arrow_head; ///< Head at the start side, tip first.
    QVector<QPointF> m_end_arrow_head;   ///< Head at the end side, tip first.
    QPointF          m_label_center;     ///< Label text center.
    qreal            m_label_room;       ///< Fold line to arrow line distance.
    qreal            m_label_length;     ///< Arrow tip to arrow tip distance.
};
} // namespace pattern_piece

#endif // FOLD_LINE_GRAPHIC_H
