//---------------------------------------------------------------------------------------------------------------------
//  @file   tst_vdxf.h
//  @author Seamly2D contributors.
//  @date   24 Nov, 2026
//
//  @copyright
//  Copyright (C) 2026 Seamly, LLC
//  https://github.com/fashionfreedom/seamly2d
//
//  @brief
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
//  along with Seamly2D. If not, see <http://www.gnu.org/licenses/>.
//---------------------------------------------------------------------------------------------------------------------

#ifndef TST_VDXF_H
#define TST_VDXF_H

#include <QObject>
#include "../vdxf/dxfdef.h"

class TST_VDxf : public QObject
{
    Q_OBJECT
private slots:
    void validLayers();
    void invalidPieces_data();
    void invalidPieces();
    void duplicateNames();
    void failedWrite();
    void emptyExport();
};

#endif // TST_VDXF_H
