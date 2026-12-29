//============================================================
//  @file   save_piece_flip.cpp
//  @author slspencer
//  @date   29 December, 2026
//
//  @brief  Undo command that turns the flipped copy of a piece on or off, or changes its sides.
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

#include "save_piece_flip.h"

//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes the command.
// @param  oldPiece piece before the flip change.
// @param  newPiece piece after the flip change.
// @param  doc dom document container.
// @param  id piece id.
// @param  parent parent command.
SavePieceFlip::SavePieceFlip(const VPiece &oldPiece, const VPiece &newPiece, VAbstractPattern *doc, quint32 id,
                             QUndoCommand *parent)
    : SavePieceOptions(oldPiece, newPiece, doc, id, parent)
{
    setText(QObject::tr("flip piece"));
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Never merges, so each flip change is its own undo step.
// @return false.
bool SavePieceFlip::mergeWith(const QUndoCommand *command)
{
    Q_UNUSED(command)
    return false;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Returns -1, so QUndoStack does not try to merge this command.
// @return -1.
int SavePieceFlip::id() const
{
    return -1;
}
