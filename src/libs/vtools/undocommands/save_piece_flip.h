//============================================================
//  @file   save_piece_flip.h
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

#ifndef SAVE_PIECE_FLIP_H
#define SAVE_PIECE_FLIP_H

#include <QtGlobal>

#include "savepieceoptions.h"

/**
 * @brief The SavePieceFlip class saves a flip change as its own undo step.
 *
 * SavePieceOptions merges back-to-back edits of one piece. A flip change must not merge, so that one Undo does not
 * remove a flip together with a later label move.
 */
class SavePieceFlip : public SavePieceOptions
{
public:
                  SavePieceFlip(const VPiece &oldPiece, const VPiece &newPiece, VAbstractPattern *doc,
                                quint32 id, QUndoCommand *parent = nullptr);
    virtual      ~SavePieceFlip() Q_DECL_EQ_DEFAULT;

    virtual bool  mergeWith(const QUndoCommand *command) override;
    virtual int   id() const override;

private:
    Q_DISABLE_COPY(SavePieceFlip)
};

#endif // SAVE_PIECE_FLIP_H
