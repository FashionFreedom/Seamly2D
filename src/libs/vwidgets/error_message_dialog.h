/******************************************************************************
 **  @file   error_message_dialog.h
 **  @author slspencer
 **
 **  @brief
 **  A dialog that shows all of an error message.
 **
 **  @copyright
 **  This source code is part of the Seamly2D project, a pattern making
 **  CAD program for parametric apparel design.
 **  Copyright (C) Seamly2D Project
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

#ifndef ERROR_MESSAGE_DIALOG_H
#define ERROR_MESSAGE_DIALOG_H

#include <QDialog>
#include <QMessageBox>
#include <QString>

/**
 * @brief ErrorMessageDialog shows all of an error message, in a scroll area.
 *
 * The first line of the message shows as the error type, next to the icon. The scroll area shows all of the message.
 * The dialog opens at half the width and half the height of the main window. The user can save the message to a
 * text file.
 */
class ErrorMessageDialog : public QDialog
{
    Q_OBJECT
public:
    ErrorMessageDialog(QMessageBox::Icon icon, const QString &title, const QString &message,
                       QWidget *parent = nullptr);

    static QWidget *mainWindow();

private slots:
    void saveMessage();

private:
    Q_DISABLE_COPY(ErrorMessageDialog)

    QString m_message;

    void placeOver(const QWidget *window);
};

#endif // ERROR_MESSAGE_DIALOG_H
