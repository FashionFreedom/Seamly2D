//---------------------------------------------------------------------------------------------------------------------
//  @file   vdxfengine.cpp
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
//  @file   vdxfengine.cpp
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

#include "vdxfengine.h"

#include <QCoreApplication>
#include <QSet>

#include <QByteArray>
#include <QColor>
#include <QDateTime>
#include <QFlag>
#include <QFlags>
#include <QFont>
#include <QLineF>
#include <QList>
#include <QMessageLogger>
#include <QPaintEngineState>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QTextItem>
#include <Qt>
#include <QtDebug>

#include "dxfdef.h"
#include "../vmisc/def.h"
#include "../vmisc/diagnostic.h"
#include "../vmisc/vmath.h"
#include "dxiface.h"
#include "../vlayout/vlayoutpiece.h"
#include "../vpatterndb/fold_line_graphic.h"

static const qreal AAMATextHeight = 2.5;

//---------------------------------------------------------------------------------------------------------------------
static inline QPaintEngine::PaintEngineFeatures svgEngineFeatures()
{
QT_WARNING_PUSH
QT_WARNING_DISABLE_CLANG("-Wsign-conversion")
QT_WARNING_DISABLE_INTEL(68)

    return QPaintEngine::PaintEngineFeatures(
        QPaintEngine::AllFeatures
        & ~QPaintEngine::PatternBrush
        & ~QPaintEngine::PerspectiveTransform
        & ~QPaintEngine::ConicalGradientFill
        & ~QPaintEngine::PorterDuff);

QT_WARNING_POP
}

//---------------------------------------------------------------------------------------------------------------------
namespace
{
QString getAamaPolygonError (const QVector<QPointF>& points)
{
    QVector<QPointF> distinct_points;
    for (const QPointF& point : points)
    {
        if (!qIsFinite(point.x()) || !qIsFinite(point.y()))
        {
            return QCoreApplication::translate("VDxfEngine", "contains a non-finite coordinate");
        }
        if (distinct_points.size() < 3 && !distinct_points.contains(point))
        {
            distinct_points.append(point);
        }
    }
    if (distinct_points.size() < 3)
    {
        return QCoreApplication::translate("VDxfEngine", "requires at least three distinct points");
    }

    qreal twice_area = 0;
    const QPointF origin = points.first();
    for (int i = 0; i < points.size(); ++i)
    {
        const QPointF first = points.at(i) - origin;
        const QPointF second = points.at((i + 1) % points.size()) - origin;
        twice_area += first.x() * second.y() - second.x() * first.y();
    }
    if (!qIsFinite(twice_area) || qFuzzyIsNull(twice_area))
    {
        return QCoreApplication::translate("VDxfEngine", "has no finite, non-zero enclosed area");
    }
    return QString();
}
}

//---------------------------------------------------------------------------------------------------------------------
VDxfEngine::VDxfEngine()
    : QPaintEngine(svgEngineFeatures())
    , m_size()
    , m_resolution(static_cast<int>(PrintDPI))
    , m_fileName()
    , m_version(DRW::AC1014)
    , m_binary(false)
    , m_transform()
    , m_input()
    , m_measurement(VarMeasurement::Metric)
    , m_insunits(VarInsunits::Millimeters)
    , m_text_buffer(new DRW_Text())
    , m_export_error()
{
}

//---------------------------------------------------------------------------------------------------------------------
VDxfEngine::~VDxfEngine()
{
    delete m_text_buffer;
}

//---------------------------------------------------------------------------------------------------------------------
bool VDxfEngine::begin(QPaintDevice *pdev)
{
    Q_UNUSED(pdev)

    if (isActive())
    {
        qWarning("VDxfEngine::begin(), the engine was alredy activated");
        return false;
    }

    if (m_size.isValid() == false)
    {
        qWarning() << "VDxfEngine::begin(), size is not valid";
        return false;
    }

    m_input = QSharedPointer<dx_iface>(new dx_iface(m_fileName.toStdString(), m_version, m_measurement, m_insunits));
    m_input->addQtLTypes();
    m_input->addDefLayers();
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
bool VDxfEngine::end()
{
    const bool res = m_input->fileExport(m_binary);
    return res;
}

//---------------------------------------------------------------------------------------------------------------------
// cppcheck-suppress unusedFunction
void VDxfEngine::updateState(const QPaintEngineState &state)
{
    QPaintEngine::DirtyFlags flags = state.state();

    // always stream full gstate, which is not required, but...
    flags |= QPaintEngine::AllDirty;


    if (flags & QPaintEngine::DirtyTransform)
    {
        m_transform = state.transform(); // Save new transformation for moving paths
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::drawPath(const QPainterPath &path)
{
    const QList<QPolygonF> subpaths = path.toSubpathPolygons(m_transform);

    for (int j=0; j < subpaths.size(); ++j)
    {
        const QPolygonF polygon = subpaths.at(j);
        if (polygon.isEmpty())
        {
            continue;
        }

        if (m_version > DRW::AC1009)
        { // Use lwpolyline
            DRW_LWPolyline *poly = new DRW_LWPolyline();
            poly->layer          = dxf_default_layer.toUtf8();
            poly->color          = getPenColor();
            poly->line_weight    = DRW_LW_Conv::widthByLayer;
            poly->line_type      = getPenStyle();

            if (polygon.size() > 1 && polygon.first() == polygon.last())
            {
                poly->flags |= 0x1; // closed
            }

            poly->flags |= 0x80; // plinegen

            for (int i=0; i < polygon.count(); ++i)
            {
                poly->addVertex(DRW_Vertex2D(FromPixel(polygon.at(i).x(), m_insunits),
                                             FromPixel(getSize().height() - polygon.at(i).y(), m_insunits), 0));
            }

            m_input->addEntity(poly);
        }
        else
        {
            // Use polyline
            DRW_Polyline *poly = new DRW_Polyline();
            poly->layer        = dxf_default_layer.toUtf8();
            poly->color        = getPenColor();
            poly->line_weight  = DRW_LW_Conv::widthByLayer;
            poly->line_type    = getPenStyle();
            if (polygon.size() > 1 && polygon.first() == polygon.last())
            {
                poly->flags |= 0x1; // closed
            }

            poly->flags |= 0x80; // plinegen

            for (int i=0; i < polygon.count(); ++i)
            {
                poly->addVertex(DRW_Vertex(FromPixel(polygon.at(i).x(), m_insunits),
                                           FromPixel(getSize().height() - polygon.at(i).y(), m_insunits), 0, 0));
            }

            m_input->addEntity(poly);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::drawLines(const QLineF * lines, int line_count)
{
    for (int i = 0; i < line_count; ++i)
    {
        const QPointF p1 = m_transform.map(lines[i].p1());
        const QPointF p2 = m_transform.map(lines[i].p2());

        DRW_Line *line    = new DRW_Line();
        line->basePoint   = DRW_Coord(FromPixel(p1.x(), m_insunits),
                                      FromPixel(getSize().height() - p1.y(), m_insunits), 0);
        line->secPoint    = DRW_Coord(FromPixel(p2.x(), m_insunits),
                                      FromPixel(getSize().height() - p2.y(), m_insunits), 0);
        line->layer       = dxf_default_layer.toUtf8();
        line->color       = getPenColor();
        line->line_weight = DRW_LW_Conv::widthByLayer;
        line->line_type   = getPenStyle();

        m_input->addEntity(line);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::drawLines(const QLine * lines, int line_count)
{
    QPaintEngine::drawLines(lines, line_count);
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::drawPolygon(const QPointF *points, int point_count, PolygonDrawMode mode)
{
    Q_UNUSED(mode)

    if (point_count <= 0)
    {
        return;
    }

    if (m_version > DRW::AC1009)
    {
        // Use lwpolyline
        DRW_LWPolyline *poly = new DRW_LWPolyline();
        poly->layer          = dxf_default_layer.toUtf8();
        poly->color          = getPenColor();
        poly->line_weight    = DRW_LW_Conv::widthByLayer;
        poly->line_type      = getPenStyle();

        if (point_count > 1 && points[0] == points[point_count])
        {
            poly->flags |= 0x1; // closed
        }

        poly->flags |= 0x80; // plinegen

        for (int i = 0; i < point_count; ++i)
        {
            const QPointF p = m_transform.map(points[i]);
            poly->addVertex(DRW_Vertex2D(FromPixel(p.x(), m_insunits),
                                         FromPixel(getSize().height() - p.y(), m_insunits), 0));
        }

        m_input->addEntity(poly);
    }
    else
    {
        // Use polyline
        DRW_Polyline *poly = new DRW_Polyline();
        poly->layer        = dxf_default_layer.toUtf8();
        poly->color        = getPenColor();
        poly->line_weight  = DRW_LW_Conv::widthByLayer;
        poly->line_type    = getPenStyle();

        if (point_count > 1 && points[0] == points[point_count])
        {
            poly->flags |= 0x1; // closed
        }

        poly->flags |= 0x80; // plinegen

        for (int i = 0; i < point_count; ++i)
        {
            const QPointF p = m_transform.map(points[i]);
            poly->addVertex(DRW_Vertex(FromPixel(p.x(), m_insunits),
                                       FromPixel(getSize().height() - p.y(), m_insunits), 0, 0));
        }

        m_input->addEntity(poly);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::drawPolygon(const QPoint *points, int point_count, QPaintEngine::PolygonDrawMode mode)
{
    QPaintEngine::drawPolygon(points, point_count, mode);
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::drawEllipse(const QRectF &rect)
{
    const QRectF new_rect = m_transform.mapRect(rect);
    const double rotation_angle = atan(m_transform.m12()/m_transform.m11());

    double major_x, major_y; // distanse between center and endpoint of the major axis
    double ratio; // ratio of minor axis to major axis
    if(rect.width()<= rect.height())
    {
        major_x = (rect.top() - rect.center().y())*sin(rotation_angle)*m_transform.m11()/cos(rotation_angle);
        // major axis * sin(rotation angle) * x-scale-factor
        major_y = (rect.top() - rect.center().y())*m_transform.m22();
        // major axis * cos(rotation angle) * y-scale-factor, where y-scale-factor = m_transform.m22()/cos(rotation_angle)
        ratio  = rect.width()/rect.height();
    }
    else
    {
        major_x = (rect.right() - rect.center().x())*m_transform.m11();
        // major axis * cos(rotation angle) * x-scale-factor, where y-scale-factor = m_transform.m22()/cos(rotation_angle)
        major_y = (rect.right() - rect.center().x())*sin(rotation_angle)*m_transform.m22()/cos(rotation_angle);
        // major axis * sin(rotation angle) * y-scale-factor
        ratio  = rect.height()/rect.width();
    }

    DRW_Ellipse *ellipse = new DRW_Ellipse();
    ellipse->basePoint   = DRW_Coord(FromPixel(new_rect.center().x(), m_insunits),
                                     FromPixel(getSize().height() - new_rect.center().y(),
                                     m_insunits), 0);
    ellipse->secPoint    = DRW_Coord(FromPixel(major_x, m_insunits), FromPixel(major_y, m_insunits), 0);
    ellipse->ratio       = ratio;
    ellipse->staparam    = 0;
    ellipse->endparam    = 2*M_PI;
    ellipse->layer       = dxf_default_layer.toUtf8();
    ellipse->color       = getPenColor();
    ellipse->line_weight = DRW_LW_Conv::widthByLayer;
    ellipse->line_type   = getPenStyle();

    m_input->addEntity(ellipse);
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::drawEllipse(const QRect &rect)
{
    QPaintEngine::drawEllipse(rect);
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::drawTextItem(const QPointF &point, const QTextItem &text_item)
{
    if (m_text_buffer->text.size() == 0)
    {
        const QPointF start_point = m_transform.map(point);
        const double rotation_angle = qRadiansToDegrees(qAtan2(m_transform.m12(), m_transform.m11()));

        const QFont font = text_item.font();
        const UTF8STRING fontStyle = m_input->addFont(font);

        m_text_buffer->basePoint   = DRW_Coord(FromPixel(start_point.x(), m_insunits),
                                            FromPixel(getSize().height() - start_point.y(),
                                            m_insunits), 0);
        m_text_buffer->secPoint    = DRW_Coord(FromPixel(start_point.x(), m_insunits),
                                               FromPixel(getSize().height() - start_point.y(),
                                              m_insunits), 0);
        m_text_buffer->height      = FromPixel(QFontMetrics(font).height(), m_insunits);
        m_text_buffer->style       = fontStyle;
        m_text_buffer->angle       = -rotation_angle;
        m_text_buffer->layer       = dxf_default_layer.toUtf8();
        m_text_buffer->color       = getPenColor();
        m_text_buffer->line_weight = DRW_LW_Conv::widthByLayer;
        m_text_buffer->line_type   = getPenStyle();
    }

    // Because QPaintEngine::drawTextItem doesn't pass whole string per time we
    // mark end of each string by adding special placholder.
    QString text = text_item.text();
    const bool found_eos = text.contains(eos_place_holder);

    if (found_eos)
    {
        text.replace(eos_place_holder, "");
    }

    m_text_buffer->text += text.toStdString();

    if (found_eos)
    {
        m_input->addEntity(m_text_buffer);
        m_text_buffer = new DRW_Text();
    }
}

//---------------------------------------------------------------------------------------------------------------------
QPaintEngine::Type VDxfEngine::type() const
{
    return QPaintEngine::User;
}

//---------------------------------------------------------------------------------------------------------------------
// cppcheck-suppress unusedFunction
void VDxfEngine::drawPixmap(const QRectF &r, const QPixmap &pm, const QRectF &sr)
{
    Q_UNUSED(r)
    Q_UNUSED(pm)
    Q_UNUSED(sr)
}

 //---------------------------------------------------------------------------------------------------------------------
QSize VDxfEngine::getSize() const
{
    return m_size;
}

 //---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::setSize(const QSize &value)
{
    Q_ASSERT(!isActive());
    m_size = value;
}

 //---------------------------------------------------------------------------------------------------------------------
double VDxfEngine::getResolution() const
{
    return m_resolution;
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::setResolution(double value)
{
    Q_ASSERT(!isActive());
    m_resolution = value;
}

//---------------------------------------------------------------------------------------------------------------------
QString VDxfEngine::getFileName() const
{
    return m_fileName;
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::setFileName(const QString &text)
{
    Q_ASSERT(!isActive());
    m_fileName = text;
}

//---------------------------------------------------------------------------------------------------------------------
DRW::Version VDxfEngine::getVersion() const
{
    return m_version;
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::setVersion(DRW::Version version)
{
    Q_ASSERT(!isActive());
    m_version = version;
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::setBinaryFormat(bool binary)
{
    m_binary = binary;
}

//---------------------------------------------------------------------------------------------------------------------
bool VDxfEngine::isBinaryFormat() const
{
    return m_binary;
}

//---------------------------------------------------------------------------------------------------------------------
std::string VDxfEngine::getPenStyle()
{
    switch (state->pen().style())
    {
        case Qt::DashLine:
            return "DASHED";
        case Qt::DotLine:
            return "DOT";
        case Qt::DashDotLine:
            return "DASHDOT2";
        case Qt::DashDotDotLine:
            return "DIVIDE2";
        case Qt::SolidLine:
        default:
            return "BYLAYER";
    }
}

//---------------------------------------------------------------------------------------------------------------------
int VDxfEngine::getPenColor()
{
    QColor color = state->pen().color();

    if(color == Qt::black)
    {
        return DRW::black;
    }
    else if(color == Qt::white)
    {
        return DRW::white;
    }
    else if(color == Qt::darkGray)
    {
        return DRW::gray;
    }
    else if(color == Qt::gray)
    {
        return DRW::l_gray;
    }
    else if(color == Qt::darkMagenta)
    {
        return DRW::magenta;
    }
    else if(color == Qt::magenta)
    {
        return DRW::l_magenta;
    }
    else if(color == Qt::cyan)
    {
        return DRW::l_cyan;
    }
    else if(color == Qt::darkCyan)
    {
        return DRW::cyan;
    }
    else if(color == Qt::blue)
    {
        return DRW::l_blue;
    }
    else if(color == Qt::darkBlue)
    {
        return DRW::blue;
    }
    else if(color == Qt::darkGreen)
    {
        return DRW::green;
    }
    else if(color == Qt::green)
    {
        return DRW::l_green;
    }
    else if(color == Qt::darkRed)
    {
        return DRW::red;
    }
    else if(color == Qt::red)
    {
        return DRW::l_red;
    }
    else if(color == Qt::yellow)
    {
        return DRW::yellow;
    }
    else
    {
        return DRW::ColorByLayer;
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::setMeasurement(const VarMeasurement &var)
{
    Q_ASSERT(!isActive());
    m_measurement = var;
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::setInsunits(const VarInsunits &units)
{
    Q_ASSERT(!isActive());
    m_insunits = units;
}

//---------------------------------------------------------------------------------------------------------------------
QT_WARNING_PUSH
QT_WARNING_DISABLE_GCC("-Wswitch-default")

double VDxfEngine::FromPixel(double pix, const VarInsunits &unit) const
{
    switch (unit)
    {
        case VarInsunits::Millimeters:
            return pix / m_resolution * 25.4;
        case VarInsunits::Centimeters:
            return pix / m_resolution * 25.4 / 10.0;
        case VarInsunits::Inches:
            return pix / m_resolution;
    }
    return pix;
}

//---------------------------------------------------------------------------------------------------------------------
double VDxfEngine::ToPixel(double val, const VarInsunits &unit) const
{
    switch (unit)
    {
        case VarInsunits::Millimeters:
            return (val / 25.4) * m_resolution;
        case VarInsunits::Centimeters:
            return ((val * 10.0) / 25.4) * m_resolution;
        case VarInsunits::Inches:
            return val * m_resolution;
    }
    return val;
}

QT_WARNING_POP

//---------------------------------------------------------------------------------------------------------------------
bool VDxfEngine::exportToAAMA(const QVector<VLayoutPiece> &pieces)
{
    m_export_error.clear();
    if (!m_size.isValid() || m_size.isEmpty())
    {
        m_export_error = QCoreApplication::translate("VDxfEngine", "The export size must be positive.");
        return false;
    }
    if (pieces.isEmpty())
    {
        m_export_error = QCoreApplication::translate("VDxfEngine", "There are no pieces to export.");
        return false;
    }

    QSet<QString> block_names;
    for (const VLayoutPiece& piece : pieces)
    {
        QString block_name = piece.GetName();
        if (block_name.trimmed().isEmpty())
        {
            m_export_error = QCoreApplication::translate("VDxfEngine", "An exported piece has no name.");
            return false;
        }
        if (m_version <= DRW::AC1009)
        {
            block_name.replace(QLatin1Char(' '), QLatin1Char('_'));
        }
        const QString block_key = block_name.toCaseFolded();
        if (block_names.contains(block_key))
        {
            m_export_error = QCoreApplication::translate("VDxfEngine", "Duplicate DXF block name '%1'.")
                .arg(block_name);
            return false;
        }
        block_names.insert(block_key);

        QVector<QPointF> cut_line;
        if (piece.hasSeamAllowance() && !piece.hasSeamAllowanceBuiltIn())
        {
            cut_line = piece.getSeamAllowancePoints();
        }
        else
        {
            cut_line = piece.getContourPoints();
        }
        QString reason = getAamaPolygonError (cut_line);
        if (!reason.isEmpty())
        {
            m_export_error = QCoreApplication::translate("VDxfEngine", "Piece '%1': cutting outline %2.")
                .arg(piece.GetName(), reason);
            return false;
        }
        if (!piece.isHideSeamLine())
        {
            reason = getAamaPolygonError (piece.getContourPoints());
            if (!reason.isEmpty())
            {
                m_export_error = QCoreApplication::translate("VDxfEngine", "Piece '%1': stitch outline %2.")
                    .arg(piece.GetName(), reason);
                return false;
            }
        }
    }

    m_input = QSharedPointer<dx_iface>(new dx_iface(m_fileName.toStdString(), m_version, m_measurement, m_insunits));
    m_input->addAAMAHeaderData();
    if (m_version > DRW::AC1009)
    {
        m_input->addDefLayers();
    }
    m_input->addAAMALayers();

    exportAAMAGlobalText(m_input, pieces);

    for(int i = 0; i < pieces.size(); ++i)
    {
        const VLayoutPiece &piece = pieces.at(i);

        dx_ifaceBlock *piece_block = new dx_ifaceBlock();

        QString blockName = piece.GetName();
        if (m_version <= DRW::AC1009)
        {
            blockName.replace(' ', '_');
        }

        piece_block->name = blockName.toStdString();
        piece_block->layer = aama_layer_cut.toUtf8();

        exportAAMACutLine(piece_block, piece);
        exportAAMASeamLine(piece_block, piece);
        exportAAMACutouts(piece_block, piece);
        exportAAMAInternals(piece_block, piece);
        exportAAMANotches(piece_block, piece);
        exportAAMAGrainline(piece_block, piece);
        exportAAMAFoldLine(piece_block, piece);
        exportAAMAText(piece_block, piece);

        m_input->addBlock(piece_block);

        DRW_Insert *insert = new DRW_Insert();
        insert->name = blockName.toStdString();
        insert->layer = aama_layer_cut.toUtf8();

        m_input->addEntity(insert);
    }

    const bool success = m_input->fileExport(m_binary);
    if (!success)
    {
        m_export_error = QCoreApplication::translate("VDxfEngine", "Cannot write DXF file '%1'.").arg(m_fileName);
    }
    return success;
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::exportAAMACutLine(dx_ifaceBlock *piece_block, const VLayoutPiece &piece)
{
    QVector<QPointF> cut_line;
    if (piece.hasSeamAllowance() && !piece.hasSeamAllowanceBuiltIn())
    {
        cut_line = piece.getSeamAllowancePoints();
    }
    else
    {
        cut_line = piece.getContourPoints();
    }

    DRW_Entity *entity = getAAMAPolygon(cut_line, aama_layer_cut, true);
    if (entity)
    {
        piece_block->ent.push_back(entity);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::exportAAMASeamLine(dx_ifaceBlock *piece_block, const VLayoutPiece &piece)
{
    if (!piece.isHideSeamLine())
    {
        QVector<QPointF> seam_line = piece.getContourPoints();
        DRW_Entity *entity = getAAMAPolygon(seam_line, aama_layer_sew, true);
        if (entity)
        {
            piece_block->ent.push_back(entity);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Exports non-cut internal paths to AAMA layer 8.
/// @param piece_block Target DXF block for the pattern piece.
/// @param piece Pattern piece containing the internal paths.
void VDxfEngine::exportAAMAInternals(dx_ifaceBlock *piece_block, const VLayoutPiece &piece)
{
    const QVector<QVector<QPointF>> internal_paths = piece.internalPathsForCut(false);
    for (const QVector<QPointF> &path : internal_paths)
    {
        DRW_Entity *entity = getAAMAPolygon(path, aama_layer_internal, false);
        if (entity)
        {
            piece_block->ent.push_back(entity);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Exports internal cutout paths to AAMA layer 11.
/// @param piece_block Target DXF block for the pattern piece.
/// @param piece Pattern piece containing the cutout paths.
void VDxfEngine::exportAAMACutouts(dx_ifaceBlock *piece_block, const VLayoutPiece &piece)
{
    const QVector<QVector<QPointF>> cutout_paths = piece.internalPathsForCut(true);
    for (const QVector<QPointF> &path : cutout_paths)
    {
        DRW_Entity *entity = getAAMAPolygon(path, aama_layer_cutout, false);
        if (entity)
        {
            piece_block->ent.push_back(entity);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::exportAAMANotches(dx_ifaceBlock *piece_block, const VLayoutPiece &piece)
{
    if (piece.hasSeamAllowance())
    {
        QVector<QLineF> notches = piece.getNotches();
        for(int i = 0; i < notches.size(); ++i)
        {
            DRW_Entity *entity = getAAMALine(notches.at(i), aama_layer_notch);
            if (entity)
            {
                piece_block->ent.push_back(entity);
            }
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::exportAAMAGrainline(dx_ifaceBlock *piece_block, const VLayoutPiece &piece)
{
    const QVector<QPointF> grain_line = piece.getGrainline();
    if (grain_line.count() > 1)
    {
        DRW_Entity *entity = getAAMALine(QLineF(grain_line.first(), grain_line.last()), aama_layer_grainline);
        if (entity)
        {
            piece_block->ent.push_back(entity);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Exports the fold line to the AAMA mirror line layer, and its arrow and label to the draw layer.
/// @param piece_block Target DXF block for the pattern piece.
/// @param piece Pattern piece with the fold line.
void VDxfEngine::exportAAMAFoldLine(dx_ifaceBlock* piece_block, const VLayoutPiece& piece)
{
    // The cut line meets the fold line past both nodes.
    const QLineF fold = piece.getFoldLineOnCutLine();
    if (fold.isNull())
    {
        return;
    }

    if (DRW_Entity* entity = getAAMALine(fold, aama_layer_mirror))
    {
        piece_block->ent.push_back(entity);
    }

    const pattern_piece::FoldLineGraphic graphic = piece.getFoldLineGraphic();
    if (graphic.isNull())
    {
        return;
    }

    const QVector<QVector<QPointF>> parts{graphic.arrowLine(), graphic.startArrowHead(), graphic.endArrowHead()};
    for (int i = 0; i < parts.size(); ++i)
    {
        // The arrow line is open; the arrow heads are closed.
        if (DRW_Entity* entity = getAAMAPolygon(parts.at(i), aama_layer_internal, i > 0))
        {
            piece_block->ent.push_back(entity);
        }
    }

    // Label centered on its place; DXF angles turn counterclockwise, screen angles clockwise.
    const QFont font = graphic.labelFont(QFont());
    const QPointF center = graphic.labelCenter();
    DRW_Text* label = new DRW_Text();
    label->basePoint = DRW_Coord(FromPixel(center.x(), m_insunits),
                                 FromPixel(getSize().height() - center.y(), m_insunits), 0);
    label->secPoint = label->basePoint;
    label->height = FromPixel(font.pixelSize(), m_insunits);
    label->angle = -graphic.labelAngle();
    label->alignH = DRW_Text::HCenter;
    label->alignV = DRW_Text::VMiddle;
    label->layer = aama_layer_internal.toStdString();
    label->text = pattern_piece::FoldLineGraphic::labelText().toStdString();
    piece_block->ent.push_back(label);
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::exportAAMAText(dx_ifaceBlock *piece_block, const VLayoutPiece &piece)
{
    const QStringList list = piece.getPieceText();
    const QPointF startPos = piece.getPieceTextPosition();

    for (int i = 0; i < list.size(); ++i)
    {
        QPointF pos(startPos.x(), startPos.y() - ToPixel(AAMATextHeight, m_insunits)*(list.size() - i-1));
        piece_block->ent.push_back(getAAMAText(pos, list.at(i), aama_layer_cut));
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VDxfEngine::exportAAMAGlobalText(const QSharedPointer<dx_iface> &input, const QVector<VLayoutPiece> &pieces)
{
    for(int i = 0; i < pieces.size(); ++i)
    {
        const QStringList strings = pieces.at(i).getPatternText();
        if (!strings.isEmpty())
        {
            for (int j = 0; j < strings.size(); ++j)
            {
                QPointF pos(0, getSize().height() - ToPixel(AAMATextHeight, m_insunits)*(strings.size() - j-1));
                input->addEntity(getAAMAText(pos, strings.at(j), aama_layer_cut));
            }
            return;
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
DRW_Entity *VDxfEngine::getAAMAPolygon(const QVector<QPointF> &polygon, const QString &layer, bool force_closed)
{
    if (polygon.isEmpty())
    {
        return nullptr;
    }

    if (m_version > DRW::AC1009)
    { // Use lwpolyline
        return createAAMAPolygon<DRW_LWPolyline, DRW_Vertex2D>(polygon, layer, force_closed);
    }
    else
    { // Use polyline
        return createAAMAPolygon<DRW_Polyline, DRW_Vertex>(polygon, layer, force_closed);
    }
}

//---------------------------------------------------------------------------------------------------------------------
DRW_Entity *VDxfEngine::getAAMALine(const QLineF &line, const QString &layer)
{
    DRW_Line *lineEnt = new DRW_Line();
    lineEnt->basePoint = DRW_Coord(FromPixel(line.p1().x(), m_insunits),
                                   FromPixel(getSize().height() - line.p1().y(), m_insunits), 0);
    lineEnt->secPoint =  DRW_Coord(FromPixel(line.p2().x(), m_insunits),
                                   FromPixel(getSize().height() - line.p2().y(), m_insunits), 0);
    lineEnt->layer = layer.toStdString();

    return lineEnt;
}

//---------------------------------------------------------------------------------------------------------------------
DRW_Entity *VDxfEngine::getAAMAText(const QPointF &pos, const QString &text, const QString &layer)
{
    DRW_Text *text_line = new DRW_Text();

    text_line->basePoint = DRW_Coord(FromPixel(pos.x(), m_insunits),
                                    FromPixel(getSize().height() - pos.y(), m_insunits), 0);
    text_line->secPoint = DRW_Coord(FromPixel(pos.x(), m_insunits),
                                   FromPixel(getSize().height() - pos.y(), m_insunits), 0);
    text_line->height = AAMATextHeight;
    text_line->layer = layer.toStdString();
    text_line->text = text.toStdString();

    return text_line;
}

//---------------------------------------------------------------------------------------------------------------------
template<class P, class V>
P *VDxfEngine::createAAMAPolygon(const QVector<QPointF> &polygon, const QString &layer, bool force_closed)
{
    P *poly = new P();
    poly->layer = layer.toStdString();

    if (force_closed)
    {
        poly->flags |= 0x1; // closed
    }
    else
    {
        if (polygon.size() > 1 && polygon.first() == polygon.last())
        {
            poly->flags |= 0x1; // closed
        }
    }

    for (int i=0; i < polygon.count(); ++i)
    {
        poly->addVertex(V(FromPixel(polygon.at(i).x(), m_insunits),
                          FromPixel(getSize().height() - polygon.at(i).y(), m_insunits)));
    }

    return poly;
}
