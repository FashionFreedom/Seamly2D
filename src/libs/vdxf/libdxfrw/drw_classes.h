//---------------------------------------------------------------------------------------------------------------------
//  @file   drw_classes.h
//  @author Douglas S Caskey
//  @date   26 Nov, 2026
//
//  @brief
//  @copyright
//  This source code is part of the Seamly2D project, a pattern making
//  program to create and model patterns of clothing.
//  Copyright (C) 2017-2026 Seamly2D project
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
// ---------------------------------------------------------------------------------------------------------------------

// ---------------------------------------------------------------------------------------------------------------------
//  libDXFrw - Library to read/write DXF files (ascii & binary)
//
//  Copyright (C) 2011-2015 José F. Soriano, rallazz@gmail.com
//
//  This library is free software, licensed under the terms of the GNU
//  General Public License as published by the Free Software Foundation,
//  either version 2 of the License, or (at your option) any later version.
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <http://www.gnu.org/licenses/>.
// ---------------------------------------------------------------------------------------------------------------------

#ifndef DRW_CLASSES_H
#define DRW_CLASSES_H

#include "drw_base.h"

class dxfReader;
class dxfWriter;

// ---------------------------------------------------------------------------------------------------------------------
/// Class to handle classes entries
///
/// Class to handle classes table entries
/// TODO: verify the dxf read/write part
/// @author Rallaz
// ---------------------------------------------------------------------------------------------------------------------
class DRW_Class
{
public:
    DRW_Class()
        : recName()
        , className()
        , appName()
        , proxyFlag()
        , instanceCount()
        , wasaProxyFlag()
        , entityFlag()
    {
    }

    ~DRW_Class() = default;

    void parseCode(int code, dxfReader *reader);
    void write(dxfWriter *writer, DRW::Version ver);

public:
    UTF8STRING recName;   /// record name, code 1
    UTF8STRING className; /// C++ class name, code 2
    UTF8STRING appName;   /// app name, code 3
    int proxyFlag;        /// Proxy capabilities flag, code 90
    int instanceCount;    /// number of instances for a custom class, code 91
    int wasaProxyFlag;    /// proxy flag (app loaded on save), code 280
    int entityFlag;       /// entity flag, code 281 (0 object, 1 entity)
};

#endif

// EOF
