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
const QString axisHorizontal = QStringLiteral("horizontal");
const QString axisVertical   = QStringLiteral("vertical");
const QString axisBoth       = QStringLiteral("both");
}

//---------------------------------------------------------------------------------------------------------------------
PieceFlipData::PieceFlipData()
    : axis(FlipAxis::None)
    , mx(0)
    , my(0)
    , pieceLabelPos()
    , patternLabelPos()
    , grainlinePos()
{}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Tells if the piece has a flipped copy.
// @return true if an axis is set.
bool PieceFlipData::isOn() const
{
    return axis != FlipAxis::None;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Compares the axis only.
// @param  other flip data to compare.
// @return true if both have the same axis.
bool PieceFlipData::hasSameAxis(const PieceFlipData &other) const
{
    return axis == other.axis;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Tells if the copy flips across the right edge.
// @return true for a horizontal flip or both.
bool PieceFlipData::hasHorizontal() const
{
    return axis == FlipAxis::Horizontal || axis == FlipAxis::Both;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Tells if the copy flips across the bottom edge.
// @return true for a vertical flip or both.
bool PieceFlipData::hasVertical() const
{
    return axis == FlipAxis::Vertical || axis == FlipAxis::Both;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Converts an axis to its XML value.
// @param  axis flip axis.
// @return "horizontal", "vertical", "both", or an empty string for no flip.
QString PieceFlipData::axisToString(FlipAxis axis)
{
    QString value;
    switch (axis)
    {
        case FlipAxis::Horizontal:
            value = axisHorizontal;
            break;
        case FlipAxis::Vertical:
            value = axisVertical;
            break;
        case FlipAxis::Both:
            value = axisBoth;
            break;
        case FlipAxis::None:
        default:
            break;
    }
    return value;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Converts an XML value to an axis.
// @param  value "horizontal", "vertical", or "both".
// @return flip axis; FlipAxis::None for any other value.
FlipAxis PieceFlipData::stringToAxis(const QString &value)
{
    FlipAxis axis = FlipAxis::None;
    if (value == axisHorizontal)
    {
        axis = FlipAxis::Horizontal;
    }
    else if (value == axisVertical)
    {
        axis = FlipAxis::Vertical;
    }
    else if (value == axisBoth)
    {
        axis = FlipAxis::Both;
    }
    return axis;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes an axis from the two direction choices.
// @param  horizontal true to flip across the right edge.
// @param  vertical true to flip across the bottom edge.
// @return flip axis; FlipAxis::None if neither is set.
FlipAxis PieceFlipData::makeAxis(bool horizontal, bool vertical)
{
    FlipAxis axis = FlipAxis::None;
    if (horizontal && vertical)
    {
        axis = FlipAxis::Both;
    }
    else if (horizontal)
    {
        axis = FlipAxis::Horizontal;
    }
    else if (vertical)
    {
        axis = FlipAxis::Vertical;
    }
    return axis;
}
