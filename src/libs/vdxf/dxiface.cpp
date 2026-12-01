//---------------------------------------------------------------------------------------------------------------------
//  @file   dxiface.cpp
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

// ---------------------------------------------------------------------------------------------------------------------                                                                     **
// Copyright (C) 2015 José F. Soriano, rallazz@gmail.com
//
// This library is free software, licensed under the terms of the GNU
// General Public License as published by the Free Software Foundation,
// either version 2 of the License, or (at your option) any later version.
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
// ---------------------------------------------------------------------------------------------------------------------

#include "dxiface.h"
#include "../vmisc/vabstractapplication.h"
#include "libdxfrw/libdxfrw.h"

#include <QDateTime>
#include <QFont>
#include <QLocale>
#include <algorithm>
#include <iostream>

dx_iface::dx_iface(const std::string &file,
                   DRW::Version v,
                   VarMeasurement measurement,
                   VarInsunits units)
    : m_dxf_writer(new dxfRW(file.c_str()))
    , m_data()
    , m_version(v)
{
    initHeader(measurement, units);
    initTextstyles();
    initAppId();
}

dx_iface::~dx_iface()
{
    delete m_dxf_writer;
}

bool dx_iface::fileExport(bool binary)
{
    bool success = m_dxf_writer->write(this, m_version, binary);
    return success;
}

void dx_iface::writeEntity(DRW_Entity *e)
{
    switch (e->eType)
    {
    case DRW::POINT:
        m_dxf_writer->writePoint(static_cast<DRW_Point *>(e));
        break;
    case DRW::LINE:
        m_dxf_writer->writeLine(static_cast<DRW_Line *>(e));
        break;
    case DRW::CIRCLE:
        m_dxf_writer->writeCircle(static_cast<DRW_Circle *>(e));
        break;
    case DRW::ARC:
        m_dxf_writer->writeArc(static_cast<DRW_Arc *>(e));
        break;
    case DRW::SOLID:
        m_dxf_writer->writeSolid(static_cast<DRW_Solid *>(e));
        break;
    case DRW::ELLIPSE:
        m_dxf_writer->writeEllipse(static_cast<DRW_Ellipse *>(e));
        break;
    case DRW::LWPOLYLINE:
        m_dxf_writer->writeLWPolyline(static_cast<DRW_LWPolyline *>(e));
        break;
    case DRW::POLYLINE:
        m_dxf_writer->writePolyline(static_cast<DRW_Polyline *>(e));
        break;
    case DRW::SPLINE:
        m_dxf_writer->writeSpline(static_cast<DRW_Spline *>(e));
        break;
        //    case RS2::EntitySplinePoints:
        //        writeSplinePoints(static_cast<DRW_Point*>(e));
        //        break;
        //    case RS2::EntityVertex:
        //        break;
    case DRW::INSERT:
        m_dxf_writer->writeInsert(static_cast<DRW_Insert *>(e));
        break;
    case DRW::MTEXT:
        m_dxf_writer->writeMText(static_cast<DRW_MText *>(e));
        break;
    case DRW::TEXT:
        m_dxf_writer->writeText(static_cast<DRW_Text *>(e));
        break;
    case DRW::DIMLINEAR:
    case DRW::DIMALIGNED:
    case DRW::DIMANGULAR:
    case DRW::DIMANGULAR3P:
    case DRW::DIMRADIAL:
    case DRW::DIMDIAMETRIC:
    case DRW::DIMORDINATE:
        m_dxf_writer->writeDimension(static_cast<DRW_Dimension *>(e));
        break;
    case DRW::LEADER:
        m_dxf_writer->writeLeader(static_cast<DRW_Leader *>(e));
        break;
    case DRW::HATCH:
        m_dxf_writer->writeHatch(static_cast<DRW_Hatch *>(e));
        break;
    case DRW::IMAGE:
        m_dxf_writer->writeImage(static_cast<DRW_Image *>(e), static_cast<dx_ifaceImg *>(e)->path);
        break;
    default:
        break;
    }
}

void dx_iface::writeHeader(DRW_Header &data)
{
    //complete copy of header vars:
    data = m_data.headerC;
    //or copy one by one:
    //        for (std::map<std::string,DRW_Variant*>::iterator it=m_data->headerC.vars.begin(); it != m_data->headerC.vars.end(); ++it)
    //            data.vars[it->first] = new DRW_Variant( *(it->second) );
}

void dx_iface::writeBlocks()
{
    /// write each block
    for (dx_ifaceBlock *bk : m_data.blocks)
    {
        m_dxf_writer->writeBlock(bk);

        /// write each entity in block
        for (DRW_Entity *ent : bk->ent)
        {
            writeEntity(ent);
        }
    }
}

void dx_iface::writeBlockRecords()
{
    for (const dx_ifaceBlock *bk : m_data.blocks)
    {
        m_dxf_writer->writeBlockRecord(bk->name);
    }
}

void dx_iface::writeEntities()
{
    for (DRW_Entity *ent : m_data.mBlock->ent)
    {
        writeEntity(ent);
    }
}

void dx_iface::writeLTypes()
{
    for (DRW_LType &ltype : m_data.lineTypes)
    {
        m_dxf_writer->writeLineType(&ltype);
    }
}

void dx_iface::writeLayers()
{
    for (DRW_Layer &layer : m_data.layers)
    {
        m_dxf_writer->writeLayer(&layer);
    }
}

void dx_iface::writeTextstyles()
{
    for (DRW_Textstyle &style : m_data.textStyles)
    {
        m_dxf_writer->writeTextstyle(&style);
    }
}

void dx_iface::writeVports()
{
    for (DRW_Vport &vport : m_data.VPorts)
    {
        m_dxf_writer->writeVport(&vport);
    }
}

void dx_iface::writeDimstyles()
{
    for (DRW_Dimstyle &dimstyle : m_data.dimStyles)
    {
        m_dxf_writer->writeDimstyle(&dimstyle);
    }
}

void dx_iface::writeAppId()
{
    for (DRW_AppId &appId : m_data.appIds)
    {
        m_dxf_writer->writeAppId(&appId);
    }
}


void dx_iface::initHeader(VarMeasurement measurement, VarInsunits units)
{
    m_data.headerC.addComment("Seamly2D DXF File");

    // 1 = Clockwise angles, 0 = Counterclockwise
    m_data.headerC.addInt("$ANGDIR", 0, 70); // Qt use counterclockwise

    // Sets drawing units: 0 = English; 1 = Metric
    m_data.headerC.addInt("$MEASUREMENT", static_cast<int>(measurement), 70);
    m_data.headerC.addInt("$INSUNITS", static_cast<int>(units), 70);

    QString date_time = QDateTime::currentDateTime().toString("yyyyMMdd.HHmmsszzz");
    date_time.chop(1); // we need hundredths of a second
    m_data.headerC.addStr("$TDCREATE", date_time.toStdString(), 40);

    if (m_version >= DRW::AC1021)
    { // Full support Unicode
        m_data.headerC.addStr("$DWGCODEPAGE", "UTF-8", 3);
    }
    else
    {
        m_data.headerC.addStr("$DWGCODEPAGE", localeToISO(), 3);
    }
}

void dx_iface::addQtLTypes()
{
    DRW_LType line_type;
    line_type.name = "DOT";
    line_type.desc = "Dot . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .";
    line_type.size = 2;
    line_type.length = 0.125;
    line_type.path.push_back(0.0);
    line_type.path.push_back(-0.125);
    m_data.lineTypes.push_back(line_type);

    line_type.path.clear();
    line_type.name = "DASHED";
    line_type.desc = "Dashed _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _";
    line_type.size = 2;
    line_type.length = 0.375;
    line_type.path.push_back(0.25);
    line_type.path.push_back(-0.125);
    m_data.lineTypes.push_back(line_type);

    line_type.path.clear();
    line_type.name = "DASHDOT2";
    line_type.desc = "Dash dot2 _._._._._._._._._._._._._._._._._._._._._._._._._._._._._._.";
    line_type.size = 4;
    line_type.length = 0.5;
    line_type.path.push_back(0.25);
    line_type.path.push_back(-0.125);
    line_type.path.push_back(0.0);
    line_type.path.push_back(-0.125);
    m_data.lineTypes.push_back(line_type);

    line_type.path.clear();
    line_type.name = "DIVIDE2";
    line_type.desc = "Divide2 __..__..__..__..__..__..__..__..__..__..__..__..__..__..__..__..";
    line_type.size = 6;
    line_type.length = 0.625;
    line_type.path.push_back(0.25);
    line_type.path.push_back(-0.125);
    line_type.path.push_back(0.0);
    line_type.path.push_back(-0.125);
    line_type.path.push_back(0.0);
    line_type.path.push_back(-0.125);
    m_data.lineTypes.push_back(line_type);
}

void dx_iface::addAAMALayers()
{
    DRW_Layer layer;

    layer.name  = aama_layer_cut.toUtf8();       // CUT, OUTLINE
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    layer.name  = aama_layer_internal.toUtf8();  // DRAW, INK
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    layer.name  = aama_layer_grainline.toUtf8(); // GRAINLINE
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    layer.name  = aama_layer_mirror.toUtf8();    // MIRROR LINES
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    layer.name  = aama_layer_cutout.toUtf8();    // CUTOUT
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    layer.name  = aama_layer_drill.toUtf8();     // DRILL
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    layer.name  = aama_layer_drill2.toUtf8();    // DRILL 2
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    layer.name = aama_layer_sew.toUtf8();        // SEWLINES
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    layer.name  = aama_layer_notch.toUtf8();     // NOTCH
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    // Optitex doesn't like this layer
    layer.name  = aama_layer_text.toUtf8();      // TEXT
    layer.color = DRW::black;
    m_data.layers.push_back(layer);

    //    layer.name = "26";// REF
    //    layer.color = DRW::black;
    //    m_data.layers.push_back(layer);
}

void dx_iface::addAAMAHeaderData()
{
    m_data.headerC.addStr("$CLAYER", aama_layer_cut.toStdString(), 8);
}

void dx_iface::addDefLayers()
{
    DRW_Layer defLayer;
    defLayer.name        = dxf_default_layer.toUtf8();
    defLayer.color       = DRW::black;           // default color
    defLayer.line_weight = DRW_LW_Conv::width03; // default width
    m_data.layers.push_back(defLayer);
}

void dx_iface::initTextstyles()
{
    DRW_Textstyle style;
    style.name       = "Standard";
    style.lastHeight = 2.5;
    style.font       = "txt";

    m_data.textStyles.push_back(style);
}

void dx_iface::initAppId()
{
    DRW_AppId ai;
    ai.name = "Seamly2D";
    m_data.appIds.push_back(ai);
}

void dx_iface::addEntity(DRW_Entity *e)
{
    m_data.mBlock->ent.push_back(e);
}

UTF8STRING dx_iface::addFont(const QFont &f)
{
    DRW_Textstyle ts;
    ts.name = f.family().toUpper().toStdString();

    // Idea source https://stackoverflow.com/questions/20111522/writing-text-styles-into-dxf-from-a-delphi-application
    if (f.bold())
    {
        ts.name += "_BOLD";
        ts.fontFamily += 0x2000000;
    }

    if (f.italic())
    {
        ts.name += "_ITALIC";
        ts.fontFamily += 0x1000000;
    }

    for (auto it = m_data.textStyles.begin(); it != m_data.textStyles.end(); ++it)
    {
        if ((*it).name == ts.name)
        {
            return ts.name;
        }
    }

    ts.font = f.family().toStdString();

    m_data.textStyles.push_back(ts);

    return ts.name;
}

void dx_iface::addBlock(dx_ifaceBlock *block)
{
    m_data.blocks.push_back(block);
}

std::string dx_iface::localeToISO()
{
    QMap<std::string, std::string> locMap;
    locMap["croatian"]  = "ISO8859-2";
    locMap["cs"]        = "ISO8859-2";
    locMap["cs_CS"]     = "ISO8859-2";
    locMap["cs_CZ"]     = "ISO8859-2";
    locMap["cz"]        = "ISO8859-2";
    locMap["cz_CZ"]     = "ISO8859-2";
    locMap["czech"]     = "ISO8859-2";
    locMap["hr"]        = "ISO8859-2";
    locMap["hr_HR"]     = "ISO8859-2";
    locMap["hu"]        = "ISO8859-2";
    locMap["hu_HU"]     = "ISO8859-2";
    locMap["hungarian"] = "ISO8859-2";
    locMap["pl"]        = "ISO8859-2";
    locMap["pl_PL"]     = "ISO8859-2";
    locMap["polish"]    = "ISO8859-2";
    locMap["ro"]        = "ISO8859-2";
    locMap["ro_RO"]     = "ISO8859-2";
    locMap["rumanian"]  = "ISO8859-2";
    locMap["serbocroatian"] = "ISO8859-2";
    locMap["sh"]        = "ISO8859-2";
    locMap["sh_SP"]     = "ISO8859-2";
    locMap["sh_YU"]     = "ISO8859-2";
    locMap["sk"]        = "ISO8859-2";
    locMap["sk_SK"]     = "ISO8859-2";
    locMap["sl"]        = "ISO8859-2";
    locMap["sl_CS"]     = "ISO8859-2";
    locMap["sl_SI"]     = "ISO8859-2";
    locMap["slovak"]    = "ISO8859-2";
    locMap["slovene"]   = "ISO8859-2";
    locMap["sr_SP"]     = "ISO8859-2";
    locMap["eo"]        = "ISO8859-3";
    locMap["ee"]        = "ISO8859-4";
    locMap["ee_EE"]     = "ISO8859-4";
    locMap["mk"]        = "ISO8859-5";
    locMap["mk_MK"]     = "ISO8859-5";
    locMap["sp"]        = "ISO8859-5";
    locMap["sp_YU"]     = "ISO8859-5";
    locMap["ar_AA"]     = "ISO8859-6";
    locMap["ar_SA"]     = "ISO8859-6";
    locMap["arabic"]    = "ISO8859-6";
    locMap["el"]        = "ISO8859-7";
    locMap["el_GR"]     = "ISO8859-7";
    locMap["greek"]     = "ISO8859-7";
    locMap["hebrew"]    = "ISO8859-8";
    locMap["he"]        = "ISO8859-8";
    locMap["he_IL"]     = "ISO8859-8";
    locMap["iw"]        = "ISO8859-8";
    locMap["iw_IL"]     = "ISO8859-8";
    locMap["tr"]        = "ISO8859-9";
    locMap["tr_TR"]     = "ISO8859-9";
    locMap["turkish"]   = "ISO8859-9";
    locMap["lt"]        = "ISO8859-13";
    locMap["lt_LT"]     = "ISO8859-13";
    locMap["lv"]        = "ISO8859-13";
    locMap["lv_LV"]     = "ISO8859-13";
    locMap["et"]        = "ISO8859-15";
    locMap["et_EE"]     = "ISO8859-15";
    locMap["br_FR"]     = "ISO8859-15";
    locMap["ca_ES"]     = "ISO8859-15";
    locMap["de"]        = "ISO8859-15";
    locMap["de_AT"]     = "ISO8859-15";
    locMap["de_BE"]     = "ISO8859-15";
    locMap["de_DE"]     = "ISO8859-15";
    locMap["de_LU"]     = "ISO8859-15";
    locMap["en_IE"]     = "ISO8859-15";
    locMap["es"]        = "ISO8859-15";
    locMap["es_ES"]     = "ISO8859-15";
    locMap["eu_ES"]     = "ISO8859-15";
    locMap["fi"]        = "ISO8859-15";
    locMap["fi_FI"]     = "ISO8859-15";
    locMap["finnish"]   = "ISO8859-15";
    locMap["fr"]        = "ISO8859-15";
    locMap["fr_FR"]     = "ISO8859-15";
    locMap["fr_BE"]     = "ISO8859-15";
    locMap["fr_LU"]     = "ISO8859-15";
    locMap["french"]    = "ISO8859-15";
    locMap["ga_IE"]     = "ISO8859-15";
    locMap["gl_ES"]     = "ISO8859-15";
    locMap["it"]        = "ISO8859-15";
    locMap["it_IT"]     = "ISO8859-15";
    locMap["oc_FR"]     = "ISO8859-15";
    locMap["nl"]        = "ISO8859-15";
    locMap["nl_BE"]     = "ISO8859-15";
    locMap["nl_NL"]     = "ISO8859-15";
    locMap["pt"]        = "ISO8859-15";
    locMap["pt_PT"]     = "ISO8859-15";
    locMap["sv_FI"]     = "ISO8859-15";
    locMap["wa_BE"]     = "ISO8859-15";
    locMap["uk"]        = "KOI8-U";
    locMap["uk_UA"]     = "KOI8-U";
    locMap["ru_YA"]     = "KOI8-U";
    locMap["ukrainian"] = "KOI8-U";
    locMap["ru_RU"]     = "KOI8-U";
    locMap["be"]        = "KOI8-R";
    locMap["be_BY"]     = "KOI8-R";
    locMap["bg"]        = "KOI8-R";
    locMap["bg_BG"]     = "KOI8-R";
    locMap["bulgarian"] = "KOI8-R";
    locMap["ba_RU"]     = "KOI8-R";
    locMap["ky"]        = "KOI8-R";
    locMap["ky_KG"]     = "KOI8-R";
    locMap["kk"]        = "KOI8-R";
    locMap["kk_KZ"]     = "KOI8-R";

    QLocale locale(qApp->Settings()->getLocale());
    return locMap.value(locale.name().toStdString(), "ISO8859-1");
}
