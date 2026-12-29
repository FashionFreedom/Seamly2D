//============================================================
//  @file   piece_flip_data.cpp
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

#include "piece_flip_data.h"

namespace
{
const QString sideRight = QStringLiteral("right");
const QString sideLeft  = QStringLiteral("left");
const QString sideUp    = QStringLiteral("up");
const QString sideDown  = QStringLiteral("down");
}

//---------------------------------------------------------------------------------------------------------------------
PieceFlipData::PieceFlipData()
    : horizontal(FlipHorizontal::None)
    , vertical(FlipVertical::None)
    , mx(0)
    , my(0)
    , pieceLabelPos()
    , patternLabelPos()
    , grainlinePos()
{}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Tells if the piece has a flipped copy.
// @return true if a horizontal or a vertical side is set.
bool PieceFlipData::isOn() const
{
    return horizontal != FlipHorizontal::None || vertical != FlipVertical::None;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Compares the sides only.
// @param  other flip data to compare.
// @return true if both have the same horizontal and vertical sides.
bool PieceFlipData::hasSameSides(const PieceFlipData &other) const
{
    return horizontal == other.horizontal && vertical == other.vertical;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Converts a horizontal side to its XML value.
// @param  side horizontal side.
// @return "right", "left", or an empty string for no horizontal flip.
QString PieceFlipData::horizontalToString(FlipHorizontal side)
{
    QString value;
    switch (side)
    {
        case FlipHorizontal::Right:
            value = sideRight;
            break;
        case FlipHorizontal::Left:
            value = sideLeft;
            break;
        case FlipHorizontal::None:
        default:
            break;
    }
    return value;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Converts an XML value to a horizontal side.
// @param  value "right" or "left".
// @return horizontal side; FlipHorizontal::None for any other value.
FlipHorizontal PieceFlipData::stringToHorizontal(const QString &value)
{
    FlipHorizontal side = FlipHorizontal::None;
    if (value == sideRight)
    {
        side = FlipHorizontal::Right;
    }
    else if (value == sideLeft)
    {
        side = FlipHorizontal::Left;
    }
    return side;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Converts a vertical side to its XML value.
// @param  side vertical side.
// @return "up", "down", or an empty string for no vertical flip.
QString PieceFlipData::verticalToString(FlipVertical side)
{
    QString value;
    switch (side)
    {
        case FlipVertical::Up:
            value = sideUp;
            break;
        case FlipVertical::Down:
            value = sideDown;
            break;
        case FlipVertical::None:
        default:
            break;
    }
    return value;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Converts an XML value to a vertical side.
// @param  value "up" or "down".
// @return vertical side; FlipVertical::None for any other value.
FlipVertical PieceFlipData::stringToVertical(const QString &value)
{
    FlipVertical side = FlipVertical::None;
    if (value == sideUp)
    {
        side = FlipVertical::Up;
    }
    else if (value == sideDown)
    {
        side = FlipVertical::Down;
    }
    return side;
}
