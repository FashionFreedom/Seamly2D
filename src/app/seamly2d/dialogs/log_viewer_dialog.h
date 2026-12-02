//-----------------------------------------------------------------------------
//  @file   log_viewer_dialog.h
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

#ifndef LOG_VIEWER_DIALOG_H
#define LOG_VIEWER_DIALOG_H

#include <QDialog>
#include <QFileInfo>
#include <QString>

class QTreeWidgetItem;

namespace Ui
{
class LogViewerDialog;
}

///
/// @brief A lightweight dialog for viewing, filtering, copying, saving, and deleting .log files.
///
class LogViewerDialog : public QDialog
{
    Q_OBJECT

public:
    enum LogFilter
    {
        CurrentLog = 0,
        LastDay,
        Last2Days,
        AllLogs
    };
    Q_ENUM(LogFilter)

    explicit LogViewerDialog(const QString &log_directory,
                             const QString &current_log_file = QString(),
                             QWidget *parent = nullptr);
    ~LogViewerDialog() override;

private slots:
    void onFilterChanged(int index);
    void onLogSelectionChanged(QTreeWidgetItem *current, QTreeWidgetItem *previous);
    void onCopyClicked();
    void onSaveLogClicked();
    void onDeleteClicked();
    void onDeleteOldLogsClicked();
    void onOpenFolderClicked();

private:
    void setupFilterComboBox();
    void loadLogFiles();
    bool matchesFilter(const QString &canonical_path, const QDateTime &last_modified, LogFilter filter) const;
    bool isCurrentSessionLog(const QFileInfo &file_info) const;
    void updateButtonStates();

    Ui::LogViewerDialog *ui;
    QString m_log_directory;
    QString m_current_log_file;
};

#endif // LOG_VIEWER_DIALOG_H
