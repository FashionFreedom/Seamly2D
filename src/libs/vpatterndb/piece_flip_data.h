//============================================================
//  @file   piece_flip_data.h
//  @author slspencer
//  @date   29 December, 2026
//
//  @brief  Flip Piece settings of a pattern piece: sides, position, and label positions of the flipped copy.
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

#ifndef PIECE_FLIP_DATA_H
#define PIECE_FLIP_DATA_H

#include <QPointF>
#include <QString>
#include <QtGlobal>

#include "../vmisc/def.h"

// The flipped copy is calculated from the parent piece. Only the user choices and the positions are kept.
struct PieceFlipData
{
    PieceFlipData();

    bool isOn() const;
    bool hasSameSides(const PieceFlipData &other) const;

    static QString        horizontalToString(FlipHorizontal side);
    static FlipHorizontal stringToHorizontal(const QString &value);
    static QString        verticalToString(FlipVertical side);
    static FlipVertical   stringToVertical(const QString &value);

    FlipHorizontal horizontal;      ///< Right or left side, or no horizontal flip.
    FlipVertical   vertical;        ///< Up or down side, or no vertical flip.
    qreal          mx;              ///< Position of the flipped copy, in pixels.
    qreal          my;              ///< Position of the flipped copy, in pixels.
    QPointF        pieceLabelPos;   ///< Unpinned piece label position on the copy.
    QPointF        patternLabelPos; ///< Unpinned pattern label position on the copy.
    QPointF        grainlinePos;    ///< Unpinned grainline position on the copy.
};

#endif // PIECE_FLIP_DATA_H
