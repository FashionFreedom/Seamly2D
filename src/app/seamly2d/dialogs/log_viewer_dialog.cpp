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
//#include "../core/application_2d.h"

#include "ui_log_viewer_dialog.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHeaderView>
#include <QLocale>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTextStream>
#include <QTreeWidgetItem>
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
    , m_current_log_file()
{
    if (!current_log_file.isEmpty())
    {
        m_current_log_file = QDir::cleanPath(QFileInfo(current_log_file).absoluteFilePath());
    }

    ui->setupUi(this);

    /// Apply the system monospace font dynamically so it respects OS font settings
    ui->log_text_edit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    /// Configure header resize behavior so the file name stretches and date fits cleanly
    QHeaderView *header = ui->file_tree_widget->header();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    setupFilterComboBox();

    connect(ui->filter_combo_box, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &LogViewerDialog::onFilterChanged);
    connect(ui->file_tree_widget, &QTreeWidget::currentItemChanged,
            this, &LogViewerDialog::onLogSelectionChanged);
    connect(ui->copy_button, &QPushButton::clicked,
            this, &LogViewerDialog::onCopyClicked);
    connect(ui->delete_button, &QPushButton::clicked,
            this, &LogViewerDialog::onDeleteClicked);
    connect(ui->delete_old_logs_button, &QPushButton::clicked,
            this, &LogViewerDialog::onDeleteOldLogsClicked);
    connect(ui->open_folder_button, &QPushButton::clicked,
            this, &LogViewerDialog::onOpenFolderClicked);
    connect(ui->close_button, &QPushButton::clicked,
            this, &QDialog::accept);
    connect(ui->save_log_button, &QToolButton::clicked,
            this, &LogViewerDialog::onSaveLogClicked);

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

    /// Default to Current Session if provided, otherwise Last 2 Days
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
    ui->file_tree_widget->clear();
    ui->log_text_edit->clear();

    QDir dir(m_log_directory);
    if (!dir.exists())
    {
        return;
    }

    const LogFilter active_filter = static_cast<LogFilter>(ui->filter_combo_box->currentData().toInt());
    const QStringList filters = {QStringLiteral("*.log")};
    const QFileInfoList file_list = dir.entryInfoList(filters, QDir::Files, QDir::Time);
    const QLocale locale = QLocale::system();

    for (const QFileInfo &file_info : file_list)
    {
        const QDateTime last_modified = file_info.lastModified();
        if (!matchesFilter(file_info.canonicalFilePath(), last_modified, active_filter))
        {
            continue;
        }

        const QString formatted_date = locale.toString(last_modified, QLocale::ShortFormat);
        QTreeWidgetItem *item = new QTreeWidgetItem(ui->file_tree_widget,
                                                    {file_info.fileName(), formatted_date});
        item->setData(0, Qt::UserRole, file_info.absoluteFilePath());
        item->setToolTip(0, file_info.fileName());
        item->setToolTip(1, last_modified.toString(Qt::ISODate));
    }

    if (ui->file_tree_widget->topLevelItemCount() > 0)
    {
        ui->file_tree_widget->setCurrentItem(ui->file_tree_widget->topLevelItem(0));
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
void LogViewerDialog::onLogSelectionChanged(QTreeWidgetItem *current, QTreeWidgetItem *previous)
{
    Q_UNUSED(previous)
    ui->log_text_edit->clear();

    if (current == nullptr)
    {
        updateButtonStates();
        return;
    }

    const QString file_path = current->data(0, Qt::UserRole).toString();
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
    QTreeWidgetItem *current = ui->file_tree_widget->currentItem();
    if (current == nullptr)
    {
        return;
    }

    const QString file_name = current->text(0);
    const QString file_path = current->data(0, Qt::UserRole).toString();

    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        tr("Delete Log File"),
        tr("Are you sure you want to move '%1' to the trash?").arg(file_name),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (reply != QMessageBox::Yes)
    {
        return;
    }

    if (QFile::moveToTrash(file_path))
    {
        delete ui->file_tree_widget->takeTopLevelItem(ui->file_tree_widget->indexOfTopLevelItem(current));
        updateButtonStates();
    }
    else
    {
        QMessageBox::warning(
            this,
            tr("Delete Failed"),
            tr("Could not move '%1' to the trash. It may be locked by the active session.").arg(file_name));
    }
}

///
/// @brief Prompts for confirmation and moves all inactive .log files in the log directory to the OS trash.
///
void LogViewerDialog::onDeleteOldLogsClicked()
{
    QDir dir(m_log_directory);
    if (!dir.exists())
    {
        return;
    }

    const QStringList filters = {QStringLiteral("*.log")};
    const QFileInfoList file_list = dir.entryInfoList(filters, QDir::Files);

    QStringList files_to_delete;
    for (const QFileInfo &file_info : file_list)
    {
        if (isCurrentSessionLog(file_info))
        {
            continue;
        }

        files_to_delete.append(file_info.absoluteFilePath());
    }

    if (files_to_delete.isEmpty())
    {
        QMessageBox::information(
            this,
            tr("No Old Logs"),
            tr("There are no inactive log files to delete."));
        return;
    }

    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        tr("Delete All Old Logs"),
        tr("Are you sure you want to move %n old log file(s) to the trash?",
           nullptr,
           static_cast<int>(files_to_delete.size())),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (reply != QMessageBox::Yes)
    {
        return;
    }

    int failed_count = 0;
    for (const QString &file_path : files_to_delete)
    {
        if (!QFile::moveToTrash(file_path))
        {
            ++failed_count;
        }
    }

    loadLogFiles();
    updateButtonStates();

    if (failed_count > 0)
    {
        QMessageBox::warning(
            this,
            tr("Delete Incomplete"),
            tr("Could not move %n log file(s) to the trash. They may be locked by another running session.",
               nullptr,
               failed_count));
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
/// @brief Enables or disables action buttons based on current selection, text availability, and log files on disk.
///
void LogViewerDialog::updateButtonStates()
{
    QTreeWidgetItem *current = ui->file_tree_widget->currentItem();
    const bool has_selection = (current != nullptr);
    const bool has_text = !ui->log_text_edit->toPlainText().isEmpty();

    bool is_current_session_log = false;
    if (has_selection && !m_current_log_file.isEmpty())
    {
        const QString selected_canonical = QFileInfo(current->data(0, Qt::UserRole).toString()).canonicalFilePath();
        is_current_session_log = (selected_canonical == m_current_log_file);
    }

    QDir dir(m_log_directory);
    const QFileInfoList all_logs = dir.entryInfoList({QStringLiteral("*.log")}, QDir::Files);
    bool has_old_logs = false;
    for (const QFileInfo &file_info : all_logs)
    {
        if (m_current_log_file.isEmpty() ||
            file_info.canonicalFilePath() != m_current_log_file)
        {
            has_old_logs = true;
            break;
        }
    }

    ui->copy_button->setEnabled(has_text);
    ui->save_log_button->setEnabled(has_selection && has_text);
    ui->delete_button->setEnabled(has_selection && !is_current_session_log);
    ui->delete_old_logs_button->setEnabled(has_old_logs);
    ui->open_folder_button->setEnabled(dir.exists());
}

///
/// @brief Opens a Save File dialog and writes the currently displayed log contents to disk.
///
void LogViewerDialog::onSaveLogClicked()
{
    QTreeWidgetItem *current = ui->file_tree_widget->currentItem();
    if (current == nullptr)
    {
        return;
    }

    const QString default_dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString default_path = QDir(default_dir).filePath(current->text(0));

    const QString save_path = QFileDialog::getSaveFileName(
        this,
        tr("Save Log File"),
        default_path,
        tr("Log Files (*.log);;Text Files (*.txt);;All Files (*)"));

    if (save_path.isEmpty())
    {
        return;
    }

    QFile out_file(save_path);
    if (out_file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
        QTextStream out(&out_file);
        out << ui->log_text_edit->toPlainText();
        out_file.close();
    }
    else
    {
        QMessageBox::warning(
            this,
            tr("Save Failed"),
            tr("Could not save log file to '%1':\n%2").arg(save_path, out_file.errorString()));
    }
}

/// Helper lambda or private method to check if a QFileInfo is the active session's log
bool LogViewerDialog::isCurrentSessionLog(const QFileInfo &file_info) const
{
    if (!m_current_log_file.isEmpty())
    {
        const QString candidate = QDir::cleanPath(file_info.absoluteFilePath());
#ifdef Q_OS_WIN
        return (candidate.compare(m_current_log_file, Qt::CaseInsensitive) == 0);
#else
        return (candidate == m_current_log_file);
#endif
    }

    /// Fallback if m_current_log_file was not provided: match the running process PID in the filename
    const QString pid_str = QString::number(QCoreApplication::applicationPid());
    return file_info.baseName().contains(pid_str);
}
