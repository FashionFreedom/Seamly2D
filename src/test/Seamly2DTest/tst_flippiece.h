//============================================================
//  @file   tst_flippiece.h
//  @author slspencer
//  @date   28 December, 2026
//
//  @brief  Tests for the Flip Piece tool.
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

#ifndef TST_FLIPPIECE_H
#define TST_FLIPPIECE_H

#include <QObject>

class TST_FlipPiece : public QObject
{
    Q_OBJECT
public:
    explicit TST_FlipPiece(QObject *parent = nullptr);

private slots:
    void flipAxes_data() const;
    void flipAxes() const;
    void flipTransform_data() const;
    void flipTransform() const;
    void reversesPath() const;
    void flipPointAcrossAxis() const;
    void flipArcKeepsRadius() const;
    void flipNodeSwapsSides() const;
    void flipNodeTogglesCurveReverse() const;
    void flipRotation_data() const;
    void flipRotation() const;
    void flipLabelKeepsText() const;
    void flipGrainline() const;
    void foldLabelReadable_data() const;
    void foldLabelReadable() const;
    void flippedPieceOneFlip() const;
    void flippedPieceTwoFlips() const;
    void flippedPieceInternalPathAndAnchor() const;
    void flipAxisStrings() const;
    void flippedInputForUnion() const;
    void flipSchema_data() const;
    void flipSchema() const;
    void convertToCurrentVersion() const;

private:
    Q_DISABLE_COPY(TST_FlipPiece)
};

#endif // TST_FLIPPIECE_H
