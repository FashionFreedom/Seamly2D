//---------------------------------------------------------------------------------------------------------------------
//  @file   vdxfengine.h
//  @author Douglas S Caskey
//  @date   8 Jul, 2026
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

//---------------------------------------------------------------------------------------------------------------------
//  @file   vdxfengine.h
//  @author Valentina Zhuravska <zhuravska19(at)gmail.com>
//  @date   12 8, 2015
//
//   @brief
//   @copyright
//   This source code is part of the Valentina project, a pattern making
//   program, whose allow create and modeling patterns of clothing.
//   Copyright (C) 2013-2015 Valentina project
//   <https://bitbucket.org/dismine/valentina> All Rights Reserved.
//
//   Valentina is free software: you can redistribute it and/or modify
//   it under the terms of the GNU General Public License as published by
//   the Free Software Foundation, either version 3 of the License, or
//   (at your option) any later version.
//
//   Valentina is distributed in the hope that it will be useful,
//   but WITHOUT ANY WARRANTY; without even the implied warranty of
//   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//   GNU General Public License for more details.
//
//   You should have received a copy of the GNU General Public License
//   along with Valentina.  If not, see <http://www.gnu.org/licenses/>.
//---------------------------------------------------------------------------------------------------------------------

#ifndef VDXFENGINE_H
#define VDXFENGINE_H

#include <qcompilerdetection.h>
#include <QTransform>
#include <QPaintEngine>
#include <QPointF>
#include <QRectF>
#include <QSize>
#include <QString>
#include <QtGlobal>
#include <string>

#include "../vmisc/def.h"
#include "dxfdef.h"
#include "libdxfrw/drw_base.h"

class QTextStream;
class dx_iface;
class DRW_Text;
class VLayoutPiece;
class DRW_Entity;
class dx_ifaceBlock;

class VDxfEngine : public QPaintEngine
{
    friend class VDxfPaintDevice;

public:
                 VDxfEngine();
    virtual     ~VDxfEngine();

    virtual bool begin(QPaintDevice *device) override;
    virtual bool end() override;
    virtual void updateState(const QPaintEngineState &state) override;
    virtual void drawPath(const QPainterPath &path) override;
    virtual void drawLines(const QLineF * lines, int line_count) override;
    virtual void drawLines(const QLine * lines, int line_count) override;
    virtual void drawPolygon(const QPointF *points, int point_count, PolygonDrawMode mode) override;
    virtual void drawPolygon(const QPoint *points, int point_count, PolygonDrawMode mode) override;
    virtual void drawEllipse(const QRectF &rect) override;
    virtual void drawEllipse(const QRect &rect) override;
    virtual void drawTextItem(const QPointF &point, const QTextItem & textItem) override;
    virtual Type type() const override;
    virtual void drawPixmap(const QRectF &rect, const QPixmap &pixmap, const QRectF &s_rect) override;

    QSize        getSize() const;
    void         setSize(const QSize &value);

    double       getResolution() const;
    void         setResolution(double value);

    QString      getFileName() const;
    void         setFileName(const QString &value);

    DRW::Version getVersion() const;
    void         setVersion(DRW::Version version);

    void         setBinaryFormat(bool binary);
    bool         isBinaryFormat() const;

    std::string  getPenStyle();
    int          getPenColor();

    void         setMeasurement(const VarMeasurement &var);
    void         setInsunits(const VarInsunits &units);

private:
    Q_DISABLE_COPY(VDxfEngine)
    QSize                     m_size;
    double                    m_resolution;
    QString                   m_fileName;
    DRW::Version              m_version;
    bool                      m_binary;
    QTransform                m_transform;
    QSharedPointer<dx_iface>  m_input;
    VarMeasurement            m_measurement;
    VarInsunits               m_insunits;
    DRW_Text                 *m_text_buffer;
    QString                   m_export_error;

    Q_REQUIRED_RESULT double FromPixel(double pix, const VarInsunits &unit) const;
    Q_REQUIRED_RESULT double ToPixel(double val, const VarInsunits &unit) const;

    bool exportToAAMA(const QVector<VLayoutPiece> &pieces);
    void exportAAMACutLine(dx_ifaceBlock *detail_block, const VLayoutPiece &piece);
    void exportAAMASeamLine(dx_ifaceBlock *detail_block, const VLayoutPiece &piece);
    void exportAAMACutouts(dx_ifaceBlock *detail_block, const VLayoutPiece &piece);
    void exportAAMAInternals(dx_ifaceBlock *detail_block, const VLayoutPiece &piece);
    void exportAAMANotches(dx_ifaceBlock *detail_block, const VLayoutPiece &piece);
    void exportAAMAGrainline(dx_ifaceBlock *detail_block, const VLayoutPiece &piece);
    void exportAAMAFoldLine(dx_ifaceBlock* piece_block, const VLayoutPiece& piece);
    void exportAAMAText(dx_ifaceBlock *detail_block, const VLayoutPiece &piece);
    void exportAAMAGlobalText(const QSharedPointer<dx_iface> &input, const QVector<VLayoutPiece> &pieces);

    Q_REQUIRED_RESULT DRW_Entity *getAAMAPolygon(const QVector<QPointF> &polygon, const QString &layer, bool force_closed);
    Q_REQUIRED_RESULT DRW_Entity *getAAMALine(const QLineF &line, const QString &layer);
    Q_REQUIRED_RESULT DRW_Entity *getAAMAText(const QPointF &pos, const QString &text, const QString &layer);

    template<class P, class V>
    Q_REQUIRED_RESULT P *createAAMAPolygon(const QVector<QPointF> &polygon, const QString &layer, bool force_closed);
};

#endif // VDXFENGINE_H
