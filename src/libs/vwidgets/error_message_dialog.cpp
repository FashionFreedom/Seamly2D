//-----------------------------------------------------------------------------
//  @file   error_message_dialog.cpp
//  @author slspencer
//
//  @brief  A dialog that shows all of an error message.
//  @copyright
//  This source code is part of the Seamly2D project, a pattern making
//  CAD program for parametric apparel design.
//  Copyright (C) Seamly2D Project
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
//-----------------------------------------------------------------------------

#include "error_message_dialog.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QStandardPaths>
#include <QStyle>
#include <QTextStream>
#include <QVBoxLayout>

// After the Qt headers: it sets qApp to the Seamly application.
#include "../vmisc/vabstractapplication.h"

namespace
{
//---------------------------------------------------------------------------------------------------------------------
/// @brief standardPixmap returns the style pixmap for a message box icon.
/// @param icon icon of the message type.
/// @return the style pixmap. NoIcon returns the information pixmap.
//---------------------------------------------------------------------------------------------------------------------
QStyle::StandardPixmap standardPixmap(QMessageBox::Icon icon)
{
    switch (icon)
    {
        case QMessageBox::Warning:
            return QStyle::SP_MessageBoxWarning;
        case QMessageBox::Critical:
            return QStyle::SP_MessageBoxCritical;
        case QMessageBox::Question:
            return QStyle::SP_MessageBoxQuestion;
        case QMessageBox::Information:
        case QMessageBox::NoIcon:
        default:
            return QStyle::SP_MessageBoxInformation;
    }
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
/// @brief ErrorMessageDialog shows all of an error message, in a scroll area.
///
/// The first line of the message shows as the error type, next to the icon. The error type is cut to 60 characters. The scroll area shows all of the message.
/// The dialog opens at half the width and half the height of the main window. The user can save the message to a
/// text file.
///
/// @param icon icon of the message type.
/// @param title window title.
/// @param message all of the message. Its first line is the error type.
/// @param parent parent widget. With no parent, the dialog uses mainWindow().
//---------------------------------------------------------------------------------------------------------------------
ErrorMessageDialog::ErrorMessageDialog(QMessageBox::Icon icon, const QString& title, const QString& message,
                                       QWidget* parent)
    : QDialog(parent != nullptr ? parent : mainWindow())
    , m_message(message)
{
    setWindowTitle(title);
    setWindowModality(Qt::ApplicationModal);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    // Error type: the icon and the first line of the message.
    auto* type_layout = new QHBoxLayout();
    if (icon != QMessageBox::NoIcon)
    {
        const int icon_size = style()->pixelMetric(QStyle::PM_MessageBoxIconSize, nullptr, this);
        auto* icon_label = new QLabel(this);
        icon_label->setPixmap(style()->standardIcon(standardPixmap(icon), nullptr, this).pixmap(icon_size, icon_size));
        type_layout->addWidget(icon_label, 0, Qt::AlignTop);
    }
    // Truncate the error type to 60 characters. The scroll area shows all of the message.
    const int max_type_length = 60;
    QString type_text = message.section(QLatin1Char('\n'), 0, 0).trimmed();
    if (type_text.length() > max_type_length)
    {
        type_text = type_text.left(max_type_length).trimmed() + QChar(0x2026);
    }
    auto* type_label = new QLabel(type_text, this);
    type_label->setTextFormat(Qt::PlainText);
    type_label->setWordWrap(true);
    type_layout->addWidget(type_label, 1);

    // All of the message. The user can select and copy the text.
    auto* message_text = new QPlainTextEdit(message, this);
    message_text->setReadOnly(true);

    auto* save_button = new QPushButton(tr("Save error message"), this);
    save_button->setAutoDefault(false);
    connect(save_button, &QPushButton::clicked, this, &ErrorMessageDialog::saveMessage);

    auto* ok_button = new QPushButton(tr("OK"), this);
    ok_button->setDefault(true);
    connect(ok_button, &QPushButton::clicked, this, &ErrorMessageDialog::accept);

    auto* button_layout = new QHBoxLayout();
    button_layout->addStretch(1);
    button_layout->addWidget(save_button);
    button_layout->addWidget(ok_button);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(type_layout);
    layout->addWidget(message_text, 1);
    layout->addLayout(button_layout);

    placeOver(parentWidget());
    ok_button->setFocus();
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief mainWindow returns the visible main window of the application.
/// @return the active window if it is a main window, else the first visible main window, else nullptr.
//---------------------------------------------------------------------------------------------------------------------
QWidget* ErrorMessageDialog::mainWindow()
{
    if (qobject_cast<QMainWindow*>(QApplication::activeWindow()) != nullptr)
    {
        return QApplication::activeWindow();
    }

    const QWidgetList windows = QApplication::topLevelWidgets();
    for (QWidget* window : windows)
    {
        if (qobject_cast<QMainWindow*>(window) != nullptr && window->isVisible())
        {
            return window;
        }
    }
    return nullptr;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief placeOver sets the dialog to half the width and half the height of @p window, and centers it over the window.
/// @param window main window. With no window, the dialog uses half the width and half the height of the screen.
//---------------------------------------------------------------------------------------------------------------------
void ErrorMessageDialog::placeOver(const QWidget* window)
{
    const QScreen* screen = window != nullptr ? window->screen() : QGuiApplication::primaryScreen();
    const QRect available = screen != nullptr ? screen->availableGeometry() : QRect(0, 0, 1280, 800);

    // geometry() is the window without its frame. The dialog gets its own frame.
    const QRect area = window != nullptr ? window->geometry() : available;
    resize(area.width() / 2, area.height() / 2);

    // A window can be partly off the screen, so keep the dialog on the screen.
    QRect placed = rect();
    placed.moveCenter(area.center());
    const int left = qBound(available.left(), placed.left(), qMax(available.left(), available.right() + 1 - width()));
    const int top = qBound(available.top(), placed.top(), qMax(available.top(), available.bottom() + 1 - height()));
    move(left, top);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief saveMessage asks for a file name, then saves the message as a text file.
//---------------------------------------------------------------------------------------------------------------------
void ErrorMessageDialog::saveMessage()
{
    const QString name = QStringLiteral("%1_error_%2.txt")
            .arg(QCoreApplication::applicationName().toLower(),
                 QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_hhmmss")));
    const QString path = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QLatin1Char('/') + name;

    QFileDialog::Options options;
    if (qApp != nullptr && qApp->Settings() != nullptr)
    {
        options = qApp->Settings()->getUseNativeFileDialogs();
    }

    QFileDialog save_dialog(this, tr("Save error message"));
    save_dialog.setOptions(options);
    save_dialog.setAcceptMode(QFileDialog::AcceptSave);
    save_dialog.setFileMode(QFileDialog::AnyFile);
    save_dialog.setNameFilter(tr("Text files") + QLatin1String(" (*.txt)"));
    save_dialog.setDefaultSuffix(QStringLiteral("txt"));
    save_dialog.selectFile(path);
    if (save_dialog.exec() != QDialog::Accepted)
    {
        return;
    }
    const QString file_name = save_dialog.selectedFiles().value(0);
    if (file_name.isEmpty())
    {
        return;
    }

    QFile file(file_name);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
        QMessageBox::warning(this, tr("Save error message"),
                             tr("Can not save the file %1.\n%2").arg(QDir::toNativeSeparators(file_name),
                                                                   file.errorString()));
        return;
    }

    QTextStream out(&file);
    out << m_message;
    if (!m_message.endsWith(QLatin1Char('\n')))
    {
        out << QLatin1Char('\n');
    }
    out.flush();
    if (out.status() != QTextStream::Ok || !file.flush())
    {
        QMessageBox::warning(this, tr("Save error message"),
                             tr("Can not save the file %1.\n%2").arg(QDir::toNativeSeparators(file_name),
                                                                   file.errorString()));
    }
}
