//============================================================
//  @file   flip_piece_tool.h
//  @author slspencer
//  @date   25 December, 2026
//
//  @brief  Piece mode tool that makes a flipped copy of a pattern piece.
//
//  @copyright
//  This source code is part of the Seamly2D Project, a pattern making
//  CAD program for parametric apparel design.
//  Copyright (C) 2017 Seamly2D Project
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
//
//============================================================

#ifndef FLIP_PIECE_TOOL_H
#define FLIP_PIECE_TOOL_H

#include <QCoreApplication>
#include <QLineF>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QTransform>
#include <QVector>
#include <QtGlobal>

#include "../vpatterndb/piece_flip_data.h"
#include "../vpatterndb/vpiece.h"
#include "../vpatterndb/vpiecenode.h"
#include "../vpatterndb/vpiecepath.h"

class VContainer;

/**
 * @brief The FlipPieceTool class holds the geometry of the Flip Piece tool.
 *
 * A piece keeps its flip settings in a flip child element. The flipped copy is not saved: it is calculated from
 * the parent piece each time, so it always matches the parent.
 */
class FlipPieceTool
{
    Q_DECLARE_TR_FUNCTIONS(FlipPieceTool)
public:
    static QRectF          pieceRect(const VPiece &piece, const VContainer *data);
    static QVector<QLineF> flipAxes(const QRectF &rect, const PieceFlipData &flip);
    static QTransform      flipTransform(const QRectF &rect, const PieceFlipData &flip);
    static bool            reversesPath(const PieceFlipData &flip);

    static VPieceNode      flipNode(const VPieceNode &node, quint32 newId);
    static QString         flipRotation(const QString &rotation, qreal offset);
    static void            flipLabel(const QTransform &transform, bool reverse, const QSizeF &size, QPointF &pos,
                                       qreal &angle);
    static void            flipGrainline(const QTransform &transform, qreal length, QPointF &pos, qreal &angle);

    static VPiece          flippedPiece(const VPiece &piece, const VContainer *data, VContainer &flippedData);
    static VPiece          flippedInput(const VPiece &piece, FlipAxis axis, const VContainer *data,
                                        VContainer &flippedData);
    static VPiecePath      flippedMainPath(const VPiecePath &path, FlipAxis axis);
};

#endif // FLIP_PIECE_TOOL_H
