//============================================================
//  @file   flip_piece_dialog.h
//  @author slspencer
//  @date   28 December, 2026
//
//  @brief  Dialog for the Flip Piece tool.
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

#ifndef FLIP_PIECE_DIALOG_H
#define FLIP_PIECE_DIALOG_H

#include <qcompilerdetection.h>
#include <QMetaObject>
#include <QObject>
#include <QSoundEffect>
#include <QString>
#include <QtGlobal>

#include "../vmisc/def.h"
#include "dialogtool.h"

namespace Ui
{
    class FlipPieceDialog;
}

// @brief The FlipPieceDialog class lets the user select a piece and the sides of its flipped copy.
class FlipPieceDialog : public DialogTool
{
    Q_OBJECT
public:
                 FlipPieceDialog(const VContainer *data, const quint32 &toolId, QWidget *parent = nullptr);
    virtual     ~FlipPieceDialog() override;

    quint32        getPieceId() const;
    void           setPieceId(quint32 pieceId);
    FlipHorizontal getHorizontal() const;
    FlipVertical   getVertical() const;

public slots:
    virtual void ChosenObject(quint32 id, const SceneObject &type) override;

private slots:
    void         updateOkButton();

private:
    Q_DISABLE_COPY(FlipPieceDialog)

    bool         isPieceValid(quint32 pieceId) const;

    Ui::FlipPieceDialog *ui;
    quint32              m_pieceId;
    QSoundEffect        *m_beep;
};

#endif // FLIP_PIECE_DIALOG_H
