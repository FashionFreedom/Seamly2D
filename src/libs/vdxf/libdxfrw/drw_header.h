//---------------------------------------------------------------------------------------------------------------------
//  @file   drw_header.h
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

#ifndef DRW_HEADER_H
#define DRW_HEADER_H

#include "drw_base.h"
#include <map>

class dxfReader;
class dxfWriter;

#define SETHDRFRIENDS friend class dxfRW;

class DRW_Header
{
    SETHDRFRIENDS
public:
    DRW_Header();

    ~DRW_Header() { clearVars(); }

    DRW_Header(const DRW_Header &header)
        : vars()
        , comments(header.comments)
        , name()
        , curr(nullptr)
        , version(header.version)
        , linetypeCtrl()
        , layerCtrl()
        , styleCtrl()
        , dimstyleCtrl()
        , appidCtrl()
        , blockCtrl()
        , viewCtrl()
        , ucsCtrl()
        , vportCtrl()
        , vpEntHeaderCtrl()
    {
        for (std::map<std::string, DRW_Variant *>::const_iterator it = header.vars.begin();
             it != header.vars.end();
             ++it)
        {
            this->vars[it->first] = new DRW_Variant(*(it->second));
        }
    }

    DRW_Header &operator=(const DRW_Header &header)
    {
        if (this != &header)
        {
            clearVars();
            this->version  = header.version;
            this->comments = header.comments;
            for (std::map<std::string, DRW_Variant *>::const_iterator it = header.vars.begin();
                 it != header.vars.end();
                 ++it)
            {
                this->vars[it->first] = new DRW_Variant(*(it->second));
            }
        }
        return *this;
    }

    void        addDouble(std::string key, double value, int code);
    void        addInt(std::string key, int value, int code);
    void        addStr(std::string key, std::string value, int code);
    void        addCoord(std::string key, DRW_Coord value, int code);
    std::string getComments() const { return comments; }
    void        write(dxfWriter *writer, DRW::Version ver);
    void        addComment(const std::string &c);

protected:
    void        parseCode(int code, dxfReader *reader);

private:
    bool        getDouble(std::string key, double *varDouble);
    bool        getInt(std::string key, int *varInt);
    bool        getStr(std::string key, std::string *varStr);
    bool        getCoord(std::string key, DRW_Coord *varCoord);
    void        clearVars()
    {
        for (std::map<std::string, DRW_Variant *>::iterator it = vars.begin(); it != vars.end();
             ++it)
        {
            delete it->second;
        }
        vars.clear();
    }

public:
    std::map<std::string, DRW_Variant *> vars;

private:
    std::string  comments;
    std::string  name;
    DRW_Variant *curr;
    int          version; //to use on read

    duint32      linetypeCtrl;
    duint32      layerCtrl;
    duint32      styleCtrl;
    duint32      dimstyleCtrl;
    duint32      appidCtrl;
    duint32      blockCtrl;
    duint32      viewCtrl;
    duint32      ucsCtrl;
    duint32      vportCtrl;
    duint32      vpEntHeaderCtrl;
};

#endif

// EOF
