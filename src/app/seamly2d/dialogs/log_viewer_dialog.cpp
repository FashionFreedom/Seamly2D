//-----------------------------------------------------------------------------
//  @file   log_viewer_dialog.cpp
//  @author Douglas S Caskey
//  @date   1 Dec, 2026
//
//  @brief
//  @copyright
//  This source code is part of the Seamly2D project, a pattern making
//  program, whose allow create and modeling patterns of clothing.
//  Copyright (C) 2026 Seamly2D project
//  <https://github.com/fashionfreedom/seamly2d> All Rights Reserved.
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

#include "log_viewer_dialog.h"
#include "../core/application_2d.h"

#include "ui_log_viewer_dialog.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QTextStream>
#include <QUrl>

///
/// @brief Constructs the LogViewerDialog and populates it with filtered .log files.
/// @param log_directory Path to the directory containing .log files.
/// @param current_log_file Optional path to the active session's log file.
/// @param parent Parent widget.
///
LogViewerDialog::LogViewerDialog(const QString &log_directory,
                                 const QString &current_log_file,
                                 QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::LogViewerDialog)
    , m_log_directory(log_directory)
    , m_current_log_file(QFileInfo(current_log_file).canonicalFilePath())
{
    ui->setupUi(this);

    /// Apply the system monospace font dynamically so it respects OS font settings
    ui->log_text_edit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    setupFilterComboBox();

    connect(ui->filter_combo_box, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &LogViewerDialog::onFilterChanged);
    connect(ui->file_list_widget, &QListWidget::currentItemChanged,
            this, &LogViewerDialog::onLogSelectionChanged);
    connect(ui->copy_button, &QPushButton::clicked,
            this, &LogViewerDialog::onCopyClicked);
    connect(ui->delete_button, &QPushButton::clicked,
            this, &LogViewerDialog::onDeleteClicked);
    connect(ui->open_folder_button, &QPushButton::clicked,
            this, &LogViewerDialog::onOpenFolderClicked);
    connect(ui->close_button, &QPushButton::clicked,
            this, &QDialog::accept);

    loadLogFiles();
    updateButtonStates();
}

///
/// @brief Destructor releasing the generated UI pointer.
///
LogViewerDialog::~LogViewerDialog()
{
    delete ui;
}

///
/// @brief Populates the filter dropdown with time-range and session options.
///
void LogViewerDialog::setupFilterComboBox()
{
    ui->filter_combo_box->addItem(tr("Current Session"), CurrentLog);
    ui->filter_combo_box->addItem(tr("Last Day (24 Hours)"), LastDay);
    ui->filter_combo_box->addItem(tr("Last 2 Days"), Last2Days);
    ui->filter_combo_box->addItem(tr("All Log Files"), AllLogs);

    /// Default to Current Session if provided, otherwise Last 7 Days
    const int default_filter = m_current_log_file.isEmpty() ? Last2Days : CurrentLog;
    const int default_index = ui->filter_combo_box->findData(default_filter);
    if (default_index >= 0)
    {
        ui->filter_combo_box->setCurrentIndex(default_index);
    }
}

///
/// @brief Reloads the log file list whenever the user changes the filter selection.
///
void LogViewerDialog::onFilterChanged(int index)
{
    Q_UNUSED(index)
    loadLogFiles();
    updateButtonStates();
}

///
/// @brief Scans the log directory and lists .log files matching the active filter.
///
void LogViewerDialog::loadLogFiles()
{
    ui->file_list_widget->clear();
    ui->log_text_edit->clear();

    QDir dir(m_log_directory);
    if (!dir.exists())
    {
        return;
    }

    const LogFilter active_filter = static_cast<LogFilter>(ui->filter_combo_box->currentData().toInt());
    const QStringList filters = {QStringLiteral("*.log")};
    const QFileInfoList file_list = dir.entryInfoList(filters, QDir::Files, QDir::Time);

    for (const QFileInfo &file_info : file_list)
    {
        if (!matchesFilter(file_info.canonicalFilePath(), file_info.lastModified(), active_filter))
        {
            continue;
        }

        QListWidgetItem *item = new QListWidgetItem(file_info.fileName(), ui->file_list_widget);
        item->setData(Qt::UserRole, file_info.absoluteFilePath());
    }

    if (ui->file_list_widget->count() > 0)
    {
        ui->file_list_widget->setCurrentRow(0);
    }
}

///
/// @brief Evaluates whether a given log file satisfies the selected filter criteria.
///
bool LogViewerDialog::matchesFilter(const QString &canonical_path,
                                    const QDateTime &last_modified,
                                    LogFilter filter) const
{
    if (filter == AllLogs)
    {
        return true;
    }

    if (filter == CurrentLog)
    {
        if (!m_current_log_file.isEmpty())
        {
            return (canonical_path == m_current_log_file);
        }

        /// Fallback if no explicit current log path was supplied: match today's files
        return (last_modified.date() == QDate::currentDate());
    }

    const QDateTime now = QDateTime::currentDateTime();
    switch (filter)
    {
        case LastDay:
            return (last_modified >= now.addDays(-1));
        case Last2Days:
            return (last_modified >= now.addDays(-2));
        default:
            return true;
    }
}

///
/// @brief Loads the selected log file into the read-only text area.
///
void LogViewerDialog::onLogSelectionChanged(QListWidgetItem *current, QListWidgetItem *previous)
{
    Q_UNUSED(previous)
    ui->log_text_edit->clear();

    if (current == nullptr)
    {
        updateButtonStates();
        return;
    }

    const QString file_path = current->data(Qt::UserRole).toString();
    QFile file(file_path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QTextStream in(&file);
        ui->log_text_edit->setPlainText(in.readAll());
        file.close();
    }
    else
    {
        ui->log_text_edit->setPlainText(tr("Unable to open file: %1").arg(file.errorString()));
    }

    updateButtonStates();
}

///
/// @brief Copies the currently displayed log text (or selected portion) to the system clipboard.
///
void LogViewerDialog::onCopyClicked()
{
    QString text_to_copy = ui->log_text_edit->textCursor().selectedText();
    if (text_to_copy.isEmpty())
    {
        text_to_copy = ui->log_text_edit->toPlainText();
    }
    else
    {
        /// QTextCursor::selectedText() uses Unicode paragraph separators (U+2029)
        text_to_copy.replace(QChar(0x2029), QLatin1Char('\n'));
    }

    if (!text_to_copy.isEmpty())
    {
        QApplication::clipboard()->setText(text_to_copy);
    }
}

///
/// @brief Prompts for confirmation and deletes the selected log file from disk.
///
void LogViewerDialog::onDeleteClicked()
{
    QListWidgetItem *current = ui->file_list_widget->currentItem();
    if (current == nullptr)
    {
        return;
    }

    const QString file_name = current->text();
    const QString file_path = current->data(Qt::UserRole).toString();

    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        tr("Delete Log File"),
        tr("Are you sure you want to permanently delete '%1'?").arg(file_name),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (reply != QMessageBox::Yes)
    {
        return;
    }

    if (QFile::remove(file_path))
    {
        delete ui->file_list_widget->takeItem(ui->file_list_widget->row(current));
        updateButtonStates();
    }
    else
    {
        QMessageBox::warning(
            this,
            tr("Delete Failed"),
            tr("Could not delete '%1'. It may be locked by the active session.").arg(file_name));
    }
}

///
/// @brief Opens the log directory in the system's native file manager.
///
void LogViewerDialog::onOpenFolderClicked()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_log_directory));
}

///
/// @brief Enables or disables buttons based on current selection and text availability.
///
void LogViewerDialog::updateButtonStates()
{
    QListWidgetItem *current = ui->file_list_widget->currentItem();
    const bool has_selection = (current != nullptr);
    const bool has_text = !ui->log_text_edit->toPlainText().isEmpty();

    bool is_current_session_log = false;
    if (has_selection && !m_current_log_file.isEmpty())
    {
        const QString selected_canonical = QFileInfo(current->data(Qt::UserRole).toString()).canonicalFilePath();
        is_current_session_log = (selected_canonical == m_current_log_file);
    }

    ui->copy_button->setEnabled(has_text);
    ui->delete_button->setEnabled(has_selection && !is_current_session_log);
}
