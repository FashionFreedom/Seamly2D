/******************************************************************************
 **  @file   fold_line_graphic.h
 **  @author slspencer
 **
 **  @brief
 **  Arrow line and "On Fold" label that mark the fold line of a piece.
 **
 **  @copyright
 **  This source code is part of the Seamly2D project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2026 Seamly2D Project
 **  <https://github.com/fashionfreedom/seamly2d> All Rights Reserved.
 **
 **  SPDX-License-Identifier: GPL-3.0-or-later
 **  License text: https://www.gnu.org/licenses/gpl-3.0.html
 **
 **  Seamly2D is free software: you can redistribute it and/or modify
 **  it under the terms of the GNU General Public License as published by
 **  the Free Software Foundation, either version 3 of the License, or
 **  (at your option) any later version.
 **
 **  Seamly2D is distributed in the hope that it will be useful,
 **  but WITHOUT ANY WARRANTY; without even the implied warranty of
 **  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 **  GNU General Public License for more details.
 **
 **  You should have received a copy of the GNU General Public License
 **  along with Seamly2D.  If not, see <http://www.gnu.org/licenses/>.
 **
 *****************************************************************************/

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

/// @brief Drawings that mark a pattern piece and are computed from its data.
namespace pattern_piece
{
/// @brief Places the arrow line and the "On Fold" label of a fold line.
///
/// The arrow line lies inside the piece, parallel to the fold line and centered on it. Its ends bend 90 degrees
/// toward the fold line, and an arrow head on each bend touches the fold line. The length and width formulas of the
/// piece size it, so it stays readable on a small piece. The label reads along the fold line, between the fold line
/// and the arrow line. All geometry is in the coordinates of the fold line it was made from.
class FoldLineGraphic
{
public:
                     FoldLineGraphic();
                     FoldLineGraphic(const QLineF& fold_line, const QVector<QPointF>& outline, qreal length,
                                     qreal width);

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
    QLineF           m_fold_line;        ///< Fold line, start node to end node.
    QVector<QPointF> m_arrow_line;       ///< Arrow line from the start arrow head base to the end arrow head base.
    QVector<QPointF> m_start_arrow_head; ///< Arrow head triangle at the fold line start side, tip first.
    QVector<QPointF> m_end_arrow_head;   ///< Arrow head triangle at the fold line end side, tip first.
    QPointF          m_label_center;     ///< Center of the label text.
    qreal            m_label_room;       ///< Distance between the fold line and the arrow line.
    qreal            m_label_length;     ///< Length of the arrow line part parallel to the fold line.
};
} // namespace pattern_piece

#endif // FOLD_LINE_GRAPHIC_H
