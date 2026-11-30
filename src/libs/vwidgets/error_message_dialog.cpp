/******************************************************************************
 **  @file   error_message_dialog.cpp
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
// Twice the width that QMessageBox gives a message with details.
constexpr int dialogWidth = 1000;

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
/**
 * @brief ErrorMessageDialog constructor.
 * @param icon icon of the message type.
 * @param title window title.
 * @param message all of the message. Its first line is the error type.
 * @param parent parent widget. With no parent, the dialog uses mainWindow().
 */
ErrorMessageDialog::ErrorMessageDialog(QMessageBox::Icon icon, const QString &title, const QString &message,
                                       QWidget *parent)
    : QDialog(parent != nullptr ? parent : mainWindow())
    , m_message(message)
{
    setWindowTitle(title);
    setWindowModality(Qt::ApplicationModal);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    // Error type: the icon and the first line of the message.
    auto *typeLayout = new QHBoxLayout();
    if (icon != QMessageBox::NoIcon)
    {
        const int iconSize = style()->pixelMetric(QStyle::PM_MessageBoxIconSize, nullptr, this);
        auto *iconLabel = new QLabel(this);
        iconLabel->setPixmap(style()->standardIcon(standardPixmap(icon), nullptr, this).pixmap(iconSize, iconSize));
        typeLayout->addWidget(iconLabel, 0, Qt::AlignTop);
    }
    auto *typeLabel = new QLabel(message.section(QLatin1Char('\n'), 0, 0).trimmed(), this);
    typeLabel->setTextFormat(Qt::PlainText);
    typeLabel->setWordWrap(true);
    typeLayout->addWidget(typeLabel, 1);

    // All of the message. The user can select and copy the text.
    auto *messageText = new QPlainTextEdit(message, this);
    messageText->setReadOnly(true);

    auto *saveButton = new QPushButton(tr("Save error message"), this);
    saveButton->setAutoDefault(false);
    connect(saveButton, &QPushButton::clicked, this, &ErrorMessageDialog::saveMessage);

    auto *okButton = new QPushButton(tr("OK"), this);
    okButton->setDefault(true);
    connect(okButton, &QPushButton::clicked, this, &ErrorMessageDialog::accept);

    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch(1);
    buttonLayout->addWidget(saveButton);
    buttonLayout->addWidget(okButton);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(typeLayout);
    layout->addWidget(messageText, 1);
    layout->addLayout(buttonLayout);

    placeOver(parentWidget());
    okButton->setFocus();
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief mainWindow returns the visible main window of the application.
 * @return the active window if it is a main window, else the first visible main window, else nullptr.
 */
QWidget *ErrorMessageDialog::mainWindow()
{
    if (qobject_cast<QMainWindow *>(QApplication::activeWindow()) != nullptr)
    {
        return QApplication::activeWindow();
    }

    const QWidgetList windows = QApplication::topLevelWidgets();
    for (QWidget *window : windows)
    {
        if (qobject_cast<QMainWindow *>(window) != nullptr && window->isVisible())
        {
            return window;
        }
    }
    return nullptr;
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief placeOver sets the dialog as tall as @p window, and puts it at the top of the window, in the center.
 * @param window main window. With no window, the dialog uses most of the screen height.
 */
void ErrorMessageDialog::placeOver(const QWidget *window)
{
    const QScreen *screen = window != nullptr ? window->screen() : QGuiApplication::primaryScreen();
    const QRect available = screen != nullptr ? screen->availableGeometry() : QRect(0, 0, 1280, 800);

    if (window == nullptr)
    {
        resize(qMin(dialogWidth, available.width()), available.height() * 8 / 10);
        move(available.center() - rect().center());
        return;
    }

    // geometry() is the window without its frame. The dialog gets the same frame, so the two are the same height.
    // A maximized window has part of its frame off the screen, so keep the dialog on the screen.
    const QRect frame = window->frameGeometry();
    const int frameHeight = frame.height() - window->geometry().height();
    const int top = qMax(frame.top(), available.top());
    const int width = qMin(dialogWidth, available.width());
    const int height = qMin(window->geometry().height(), available.bottom() + 1 - top - frameHeight);
    resize(width, height);
    move(frame.left() + (frame.width() - width) / 2, top);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief saveMessage asks for a file name, then saves the message as a text file.
 */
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

    QFileDialog saveDialog(this, tr("Save error message"));
    saveDialog.setOptions(options);
    saveDialog.setAcceptMode(QFileDialog::AcceptSave);
    saveDialog.setFileMode(QFileDialog::AnyFile);
    saveDialog.setNameFilter(tr("Text files") + QLatin1String(" (*.txt)"));
    saveDialog.setDefaultSuffix(QStringLiteral("txt"));
    saveDialog.selectFile(path);
    if (saveDialog.exec() != QDialog::Accepted)
    {
        return;
    }
    const QString fileName = saveDialog.selectedFiles().value(0);
    if (fileName.isEmpty())
    {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
        QMessageBox::warning(this, tr("Save error message"),
                             tr("Can't save the file %1.\n%2").arg(QDir::toNativeSeparators(fileName),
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
                             tr("Can't save the file %1.\n%2").arg(QDir::toNativeSeparators(fileName),
                                                                   file.errorString()));
    }
}
