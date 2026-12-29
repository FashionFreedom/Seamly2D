//============================================================
//  @file   flip_piece_dialog.cpp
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

#include "flip_piece_dialog.h"

#include <QGroupBox>
#include <QIcon>
#include <QUrl>

#include "../ifc/ifcdef.h"
#include "../vmisc/vabstractapplication.h"
#include "../vpatterndb/vcontainer.h"
#include "../vpatterndb/vpiece.h"
#include "../vpatterndb/vpiecenode.h"
#include "dialogtool.h"
#include "ui_flip_piece_dialog.h"

//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes the dialog. The dialog stays hidden until the user selects a piece.
// @param  data container with data.
// @param  toolId tool id.
// @param  parent parent widget.
FlipPieceDialog::FlipPieceDialog(const VContainer *data, const quint32 &toolId, QWidget *parent)
    : DialogTool(data, toolId, parent)
    , ui(new Ui::FlipPieceDialog)
    , m_pieceId(NULL_ID)
    , m_beep(new QSoundEffect())
{
    m_beep->setSource(QUrl(qApp->Settings()->getSelectionSound()));

    ui->setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setWindowIcon(QIcon(":/toolicon/32x32/flip_piece.png"));

    setDialogPosition();

    initializeOkCancel(ui);

    connect(ui->horizontal_GroupBox, &QGroupBox::toggled, this, &FlipPieceDialog::updateOkButton);
    connect(ui->vertical_GroupBox,   &QGroupBox::toggled, this, &FlipPieceDialog::updateOkButton);
}

//---------------------------------------------------------------------------------------------------------------------
FlipPieceDialog::~FlipPieceDialog()
{
    delete ui;
    delete m_beep;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Gives the selected piece.
// @return piece id, or NULL_ID if no piece is selected.
quint32 FlipPieceDialog::getPieceId() const
{
    return m_pieceId;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Sets the piece when the dialog opens from the piece context menu, with no scene selection.
// @param  pieceId piece id.
void FlipPieceDialog::setPieceId(quint32 pieceId)
{
    m_pieceId = pieceId;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Gives the horizontal side of the flipped copy.
// @return right or left; FlipHorizontal::None if Horizontal is off.
FlipHorizontal FlipPieceDialog::getHorizontal() const
{
    FlipHorizontal side = FlipHorizontal::None;
    if (ui->horizontal_GroupBox->isChecked())
    {
        side = ui->left_RadioButton->isChecked() ? FlipHorizontal::Left : FlipHorizontal::Right;
    }
    return side;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Gives the vertical side of the flipped copy.
// @return up or down; FlipVertical::None if Vertical is off.
FlipVertical FlipPieceDialog::getVertical() const
{
    FlipVertical side = FlipVertical::None;
    if (ui->vertical_GroupBox->isChecked())
    {
        side = ui->up_RadioButton->isChecked() ? FlipVertical::Up : FlipVertical::Down;
    }
    return side;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Enables OK only when Horizontal or Vertical is on.
void FlipPieceDialog::updateOkButton()
{
    SCASSERT(ok_Button != nullptr)
    ok_Button->setEnabled(ui->horizontal_GroupBox->isChecked() || ui->vertical_GroupBox->isChecked());
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Keeps the first valid piece that the user selects, then shows the dialog.
// @param  id id of the selected object.
// @param  type type of the selected object.
void FlipPieceDialog::ChosenObject(quint32 id, const SceneObject &type)
{
    if (m_pieceId == NULL_ID && type == SceneObject::Piece)
    {
        m_beep->play();
        if (isPieceValid(id))
        {
            m_pieceId = id;
            emit ToolTip("");
            show();
        }
        else
        {
            emit ToolTip(tr("Pattern piece should have at least two points and three objects"));
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that a piece has enough objects to flip.
// @param  pieceId piece id.
// @return true if the main path has three or more nodes and two or more points.
bool FlipPieceDialog::isPieceValid(quint32 pieceId) const
{
    bool isValid = false;
    if (pieceId != NULL_ID)
    {
        const VPiece piece = data->GetPiece(pieceId);
        isValid = piece.GetPath().nodeCount() >= 3 && piece.GetPath().ListNodePoint().size() >= 2;
    }
    return isValid;
}
