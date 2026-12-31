/***************************************************************************
 **  @file   union_tool.cpp
 **  @author Douglas S Caskey
 **  @date   17 Sep, 2023
 **  @author slspencer
 **  @date   29 December, 2026
 **
 **  @copyright
 **  Copyright (C) 2017 - 2022 Seamly, LLC
 **  https://github.com/fashionfreedom/seamly2d
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Seamly2D project, a pattern making
 **  program to create and model patterns of clothing.
 **  Copyright (C) 2017-2023 Seamly2D project
 **  <https://github.com/fashionfreedom/seamly2d> All Rights Reserved.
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
 *************************************************************************/

/************************************************************************
 **
 **  @file   vtooluniondetails.cpp
 **  @author Roman Telezhynskyi <dismine(at)gmail.com>
 **  @date   26 12, 2013
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentina project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2013-2013 Valentina project
 **  <https://bitbucket.org/dismine/valentina> All Rights Reserved.
 **
 **  Valentina is free software: you can redistribute it and/or modify
 **  it under the terms of the GNU General Public License as published by
 **  the Free Software Foundation, either version 3 of the License, or
 **  (at your option) any later version.
 **
 **  Valentina is distributed in the hope that it will be useful,
 **  but WITHOUT ANY WARRANTY; without even the implied warranty of
 **  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 **  GNU General Public License for more details.
 **
 **  You should have received a copy of the GNU General Public License
 **  along with Valentina.  If not, see <http://www.gnu.org/licenses/>.
 **
 *************************************************************************/

#include "union_tool.h"

#include <QByteArray>
#include <QDomNodeList>
#include <QFileInfo>
#include <QHash>
#include <QLineF>
#include <QMessageLogger>
#include <QSharedPointer>
#include <QString>
#include <QUndoStack>
#include <QtDebug>
#include <new>

#include "flip_piece_tool.h"
#include "pattern_piece_tool.h"
#include "vdatatool.h"
#include "vnodedetail.h"
#include "nodeDetails/anchorpoint_tool.h"
#include "nodeDetails/vnodearc.h"
#include "nodeDetails/vnodeellipticalarc.h"
#include "nodeDetails/vnodepoint.h"
#include "nodeDetails/vnodespline.h"
#include "nodeDetails/vnodesplinepath.h"
#include "nodeDetails/internal_path_tool.h"
#include "../dialogs/tools/dialogtool.h"
#include "../dialogs/tools/union_dialog.h"
#include "../ifc/xml/abstract_converter.h"
#include "../ifc/xml/vdomdocument.h"
#include "../ifc/xml/vlabeltemplateconverter.h"
#include "../ifc/xml/vpatternconverter.h"
#include "../vformat/vlabeltemplate.h"
#include "../vgeometry/varc.h"
#include "../vgeometry/vellipticalarc.h"
#include "../vgeometry/vsplinepath.h"
#include "../vgeometry/vabstractcubicbezier.h"
#include "../vgeometry/vabstractcubicbezierpath.h"
#include "../vgeometry/vgeometrydef.h"
#include "../vgeometry/vpointf.h"
#include "../vgeometry/vspline.h"
#include "../vgeometry/vsplinepoint.h"
#include "../vmisc/vcommonsettings.h"
#include "../vmisc/diagnostic.h"
#include "../vmisc/logging.h"
#include "../vmisc/vabstractapplication.h"
#include "../vpatterndb/vcontainer.h"
#include "../vpatterndb/vpiecepath.h"
#include "../vpatterndb/vpiecenode.h"
#include "../vpatterndb/floatItemData/vgrainlinedata.h"
#include "../vpatterndb/floatItemData/vpatternlabeldata.h"
#include "../vpatterndb/floatItemData/vpiecelabeldata.h"

const QString UnionTool::ToolType         = QStringLiteral("union");
const QString UnionTool::TagUnionPiece    = QStringLiteral("unionPiece");
const QString UnionTool::TagNode          = QStringLiteral("node");
const QString UnionTool::TagChildren      = QStringLiteral("children");
const QString UnionTool::TagChild         = QStringLiteral("child");
const QString UnionTool::AttrIndexD1      = QStringLiteral("indexD1");
const QString UnionTool::AttrIndexD2      = QStringLiteral("indexD2");
const QString UnionTool::AttrFlipAxisD2   = QStringLiteral("flipAxisD2");
const QString UnionTool::AttrIdObject     = QStringLiteral("idObject");
const QString UnionTool::AttrNodeType     = QStringLiteral("nodeType");
const QString UnionTool::NodeTypeContour  = QStringLiteral("Contour");
const QString UnionTool::NodeTypeModeling = QStringLiteral("Modeling");

QT_WARNING_PUSH
QT_WARNING_DISABLE_CLANG("-Wmissing-prototypes")
QT_WARNING_DISABLE_INTEL(1418)

Q_LOGGING_CATEGORY(vToolUnion, "v.toolUnion")

QT_WARNING_POP

namespace
{
//---------------------------------------------------------------------------------------------------------------------
VPiecePath getPiecePath(int piece, VAbstractPattern *doc, quint32 id)
{
    const QDomElement tool = doc->elementById(id, VAbstractPattern::TagTools);
    if (tool.isNull())
    {
        VException e(QString("Can't get tool by id='%1'.").arg(id));
        throw e;
    }

    const QDomNodeList nodesList = tool.childNodes();
    for (qint32 i = 0; i < nodesList.size(); ++i)
    {
        const QDomElement element = nodesList.at(i).toElement();
        if (!element.isNull() && element.tagName() == UnionTool::TagUnionPiece && i+1 == piece)
        {
            const QDomNodeList pieceList = element.childNodes();
            for (qint32 j = 0; j < pieceList.size(); ++j)
            {
                const QDomElement element = pieceList.at(j).toElement();
                if (!element.isNull() && element.tagName() == VAbstractPattern::TagNodes)
                {
                    return VAbstractPattern::ParsePieceNodes(element);
                }
            }
        }
    }

    return VPiecePath();
}

//---------------------------------------------------------------------------------------------------------------------
VPiecePath GetPiece1MainPath(VAbstractPattern *doc, quint32 id)
{
    return getPiecePath(1, doc, id);
}

//---------------------------------------------------------------------------------------------------------------------
VPiecePath GetPiece2MainPath(VAbstractPattern *doc, quint32 id)
{
    return getPiecePath(2, doc, id);
}

//---------------------------------------------------------------------------------------------------------------------
QVector<CustomSARecord> GetPiece2CSAPaths(VAbstractPattern *doc, quint32 id)
{
    const QDomElement tool = doc->elementById(id, VAbstractPattern::TagTools);
    if (tool.isNull())
    {
        VException e(QString("Can't get tool by id='%1'.").arg(id));
        throw e;
    }

    const QDomNodeList nodesList = tool.childNodes();
    for (qint32 i = 0; i < nodesList.size(); ++i)
    {
        const QDomElement element = nodesList.at(i).toElement();
        if (!element.isNull() && element.tagName() == UnionTool::TagUnionPiece && i+1 == 2)
        {
            const QDomNodeList pieceList = element.childNodes();
            for (qint32 j = 0; j < pieceList.size(); ++j)
            {
                const QDomElement element = pieceList.at(j).toElement();
                if (!element.isNull() && element.tagName() == PatternPieceTool::TagCSA)
                {
                    return VAbstractPattern::ParsePieceCSARecords(element);
                }
            }
        }
    }

    return QVector<CustomSARecord>();
}

//---------------------------------------------------------------------------------------------------------------------
// Flip Piece: reads the internal paths of one piece of a union; piece is 1 or 2.
QVector<quint32> getPieceInternalPaths(int piece, VAbstractPattern *doc, quint32 id)
{
    const QDomElement tool = doc->elementById(id, VAbstractPattern::TagTools);
    if (tool.isNull())
    {
        VException e(QString("Can't get tool by id='%1'.").arg(id));
        throw e;
    }

    const QDomNodeList nodesList = tool.childNodes();
    for (qint32 i = 0; i < nodesList.size(); ++i)
    {
        const QDomElement element = nodesList.at(i).toElement();
        if (!element.isNull() && element.tagName() == UnionTool::TagUnionPiece && i+1 == piece)
        {
            const QDomNodeList pieceList = element.childNodes();
            for (qint32 j = 0; j < pieceList.size(); ++j)
            {
                const QDomElement element = pieceList.at(j).toElement();
                if (!element.isNull() && element.tagName() == PatternPieceTool::TagIPaths)
                {
                    return VAbstractPattern::ParsePieceInternalPaths(element);
                }
            }
        }
    }

    return QVector<quint32>();
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> GetPiece2InternalPaths(VAbstractPattern *doc, quint32 id)
{
    return getPieceInternalPaths(2, doc, id);
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> GetPiece2Anchors(VAbstractPattern *doc, quint32 id)
{
    const QDomElement tool = doc->elementById(id, VAbstractPattern::TagTools);
    if (tool.isNull())
    {
        VException e(QString("Can't get tool by id='%1'.").arg(id));
        throw e;
    }

    const QDomNodeList nodesList = tool.childNodes();
    for (qint32 i = 0; i < nodesList.size(); ++i)
    {
        const QDomElement element = nodesList.at(i).toElement();
        if (!element.isNull() && element.tagName() == UnionTool::TagUnionPiece && i+1 == 2)
        {
            const QDomNodeList pieceList = element.childNodes();
            for (qint32 j = 0; j < pieceList.size(); ++j)
            {
                const QDomElement element = pieceList.at(j).toElement();
                if (!element.isNull() && element.tagName() == PatternPieceTool::TagAnchors)
                {
                    return VAbstractPattern::ParsePieceAnchors(element);
                }
            }
        }
    }

    return QVector<quint32>();
}

//---------------------------------------------------------------------------------------------------------------------
QString getBlockName(VAbstractPattern *doc, quint32 piece1_Id, quint32 piece2_Id)
{
    const QDomElement piece1 = doc->elementById(piece1_Id, VAbstractPattern::TagPiece);
    if (piece1.isNull())
    {
        return QString();
    }

    const QDomElement piece2 = doc->elementById(piece2_Id, VAbstractPattern::TagPiece);
    if (piece2.isNull())
    {
        return QString();
    }

    const QDomElement block1 = piece1.parentNode().parentNode().toElement();
    if (block1.isNull() || not block1.hasAttribute(VAbstractPattern::AttrName))
    {
        return QString();
    }

    const QDomElement block2 = piece2.parentNode().parentNode().toElement();
    if (block2.isNull() || not block2.hasAttribute(VAbstractPattern::AttrName))
    {
        return QString();
    }

    const QString block1Name = block1.attribute(VAbstractPattern::AttrName);
    const QString block2Name = block2.attribute(VAbstractPattern::AttrName);

    if (block1Name == block2Name)
    {
        return block1Name;
    }

    const QDomElement pattern = block1.parentNode().toElement();
    if (pattern.isNull())
    {
        return QString();
    }

    int piece1_Index = 0;
    int piece2_Index = 0;
    const QDomNodeList blockList = pattern.elementsByTagName(VAbstractPattern::TagDraftBlock);
    for (int i=0; i < blockList.size(); ++i)
    {
        const QDomElement draftBlockElement = blockList.at(i).toElement();
        if (draftBlockElement == block1)
        {
            piece1_Index = i;
        }

        if (draftBlockElement == block2)
        {
            piece2_Index = i;
        }
    }

    if (piece1_Index >= piece2_Index)
    {
        return block1Name;
    }
    else
    {
        return block2Name;
    }
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief BiasRotatePoint bias and rotate point.
 * @param point point.
 * @param dx bias x axis.
 * @param dy bias y axis.
 * @param pRotate point rotation.
 * @param angle angle rotation.
 */
void BiasRotatePoint(VPointF *point, qreal dx, qreal dy, const QPointF &pRotate, qreal angle)
{
    point->setX(point->x()+dx);
    point->setY(point->y()+dy);
    QLineF line(pRotate, static_cast<QPointF>(*point));
    line.setAngle(line.angle()+angle);
    point->setX(line.p2().x());
    point->setY(line.p2().y());
}

//---------------------------------------------------------------------------------------------------------------------
void PointsOnEdge(const VPiecePath &path, quint32 index, VPointF &p1, VPointF &p2, const VContainer *data)
{
    VPieceNode piece2_Pt1;
    VPieceNode piece2_Pt2;
    path.NodeOnEdge(index, piece2_Pt1, piece2_Pt2);
    p1 = VPointF(*data->GeometricObject<VPointF>(piece2_Pt1.GetId()));
    p2 = VPointF(*data->GeometricObject<VPointF>(piece2_Pt2.GetId()));
}

//---------------------------------------------------------------------------------------------------------------------
// Flip Piece: source2 holds the objects of the second piece, which are flipped for a flipped copy.
void UnionInitParameters(const UnionToolInitData &initData, const VPiecePath &piece1Path, const VPiecePath &piece2Path,
                         const VContainer *source2, VPieceNode &piece1_Pt1, qreal &dx, qreal &dy, qreal &angle)
{
    VPieceNode piece1_Pt2;
    piece1Path.NodeOnEdge(initData.piece1_Index, piece1_Pt1, piece1_Pt2);
    Q_UNUSED(piece1_Pt2)

    VPointF point1;
    VPointF point2;
    PointsOnEdge(piece1Path, initData.piece1_Index, point1, point2, initData.data);

    VPointF point3;
    VPointF point4;
    PointsOnEdge(piece2Path, initData.piece2_Index, point3, point4, source2);

    dx = point1.x() - point4.x();
    dy = point1.y() - point4.y();

    point3.setX(point3.x()+dx);
    point3.setY(point3.y()+dy);

    point4.setX(point4.x()+dx);
    point4.setY(point4.y()+dy);

    const QLineF p4p3 = QLineF(static_cast<QPointF>(point4), static_cast<QPointF>(point3));
    const QLineF p1p2 = QLineF(static_cast<QPointF>(point1), static_cast<QPointF>(point2));

    angle = p4p3.angleTo(p1p2);
}

//---------------------------------------------------------------------------------------------------------------------
quint32 AddNodePoint(const VPieceNode &node, const UnionToolInitData &initData, const VContainer *source,
                     quint32 idTool,
                     QVector<quint32> &children, const QString &blockName, qreal dx, qreal dy,
                     quint32 pRotate, qreal angle)
{
    QScopedPointer<VPointF> point(new VPointF(*source->GeometricObject<VPointF>(node.GetId())));
    point->setMode(Draw::Modeling);

    if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
    {
        BiasRotatePoint(point.data(), dx, dy, static_cast<QPointF>(*initData.data->GeometricObject<VPointF>(pRotate)),
                        angle);
    }

    QScopedPointer<VPointF> point1(new VPointF(*point));

    const quint32 objectId = initData.data->AddGObject(point.take());
    children.append(objectId);
    point1->setMode(Draw::Modeling);
    const quint32 id = initData.data->AddGObject(point1.take());
    VNodePoint::Create(initData.doc, initData.data, initData.scene, id, objectId, Document::FullParse, Source::FromTool,
                       blockName, idTool);
    return id;
}

//---------------------------------------------------------------------------------------------------------------------
quint32 AddAnchorPoint(quint32 id, const UnionToolInitData &initData, const VContainer *source, quint32 idTool,
                       QVector<quint32> &children,
               const QString &blockName, qreal dx, qreal dy, quint32 pRotate, qreal angle)
{
    QScopedPointer<VPointF> point(new VPointF(*source->GeometricObject<VPointF>(id)));
    point->setMode(Draw::Modeling);

    if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
    {
        BiasRotatePoint(point.data(), dx, dy, static_cast<QPointF>(*initData.data->GeometricObject<VPointF>(pRotate)),
                        angle);
    }

    QScopedPointer<VPointF> point1(new VPointF(*point));

    const quint32 objectId = initData.data->AddGObject(point.take());
    children.append(objectId);
    point1->setMode(Draw::Modeling);
    const quint32 anchorId = initData.data->AddGObject(point1.take());
    AnchorPointTool::Create(anchorId, objectId, 0, initData.doc, initData.data, Document::FullParse,
                            Source::FromTool, blockName, idTool);
    return anchorId;
}

//---------------------------------------------------------------------------------------------------------------------
quint32 AddNodeArc(const VPieceNode &node, const UnionToolInitData &initData, const VContainer *source, quint32 idTool,
                   QVector<quint32> &children, const QString &blockName, qreal dx, qreal dy,
                   quint32 pRotate, qreal angle)
{
    const QSharedPointer<VArc> arc = source->GeometricObject<VArc>(node.GetId());
    VPointF p1 = VPointF(arc->GetP1(), "A", 0, 0);
    VPointF p2 = VPointF(arc->GetP2(), "A", 0, 0);
    QScopedPointer<VPointF> center(new VPointF(arc->GetCenter()));

    if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
    {
        const QPointF p = static_cast<QPointF>(*initData.data->GeometricObject<VPointF>(pRotate));

        BiasRotatePoint(&p1, dx, dy, p, angle);
        BiasRotatePoint(&p2, dx, dy, p, angle);
        BiasRotatePoint(center.data(), dx, dy, p, angle);
    }

    QLineF l1(static_cast<QPointF>(*center), static_cast<QPointF>(p1));
    QLineF l2(static_cast<QPointF>(*center), static_cast<QPointF>(p2));
    center->setMode(Draw::Modeling);
    VPointF *tmpCenter = center.take();
    const quint32 idCenter = initData.data->AddGObject(tmpCenter);
    Q_UNUSED(idCenter)
    QScopedPointer<VArc> arc1(new VArc(*tmpCenter, arc->GetRadius(), arc->GetFormulaRadius(), l1.angle(),
                                       QString().setNum(l1.angle()), l2.angle(), QString().setNum(l2.angle())));
    arc1->setMode(Draw::Modeling);

    QScopedPointer<VArc>arc2(new VArc(*arc1));

    const quint32 objectId = initData.data->AddGObject(arc1.take());
    children.append(objectId);

    arc2->setMode(Draw::Modeling);
    const quint32 id = initData.data->AddGObject(arc2.take());

    VNodeArc::Create(initData.doc, initData.data, id, objectId, Document::FullParse, Source::FromTool, blockName,
                     idTool);
    return id;
}

//---------------------------------------------------------------------------------------------------------------------
quint32 AddNodeElArc(const VPieceNode &node, const UnionToolInitData &initData, const VContainer *source,
                     quint32 idTool,
                     QVector<quint32> &children, const QString &blockName, qreal dx, qreal dy,
                     quint32 pRotate, qreal angle)
{
    const QSharedPointer<VEllipticalArc> arc = source->GeometricObject<VEllipticalArc>(node.GetId());
    VPointF p1 = VPointF(arc->GetP1(), "A", 0, 0);
    VPointF p2 = VPointF(arc->GetP2(), "A", 0, 0);
    QScopedPointer<VPointF> center(new VPointF(arc->GetCenter()));

    if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
    {
        const QPointF p = static_cast<QPointF>(*initData.data->GeometricObject<VPointF>(pRotate));

        BiasRotatePoint(&p1, dx, dy, p, angle);
        BiasRotatePoint(&p2, dx, dy, p, angle);
        BiasRotatePoint(center.data(), dx, dy, p, angle);
    }

    QLineF l1(static_cast<QPointF>(*center), static_cast<QPointF>(p1));
    QLineF l2(static_cast<QPointF>(*center), static_cast<QPointF>(p2));
    center->setMode(Draw::Modeling);
    VPointF *tmpCenter = center.take();
    quint32 idCenter = initData.data->AddGObject(tmpCenter);
    Q_UNUSED(idCenter)
    QScopedPointer<VEllipticalArc> arc1(new VEllipticalArc (*tmpCenter, arc->GetRadius1(), arc->GetRadius2(),
                                                            arc->GetFormulaRadius1(), arc->GetFormulaRadius2(),
                                                            l1.angle(), QString().setNum(l1.angle()), l2.angle(),
                                                            QString().setNum(l2.angle()), 0, "0"));
    arc1->setMode(Draw::Modeling);

    QScopedPointer<VEllipticalArc> arc2(new VEllipticalArc(*arc1));

    const quint32 objectId = initData.data->AddGObject(arc1.take());
    children.append(objectId);

    arc2->setMode(Draw::Modeling);
    const quint32 id = initData.data->AddGObject(arc2.take());

    VNodeEllipticalArc::Create(initData.doc, initData.data, id, objectId, Document::FullParse, Source::FromTool,
                               blockName, idTool);
    return id;
}

//---------------------------------------------------------------------------------------------------------------------
quint32 AddNodeSpline(const VPieceNode &node, const UnionToolInitData &initData, const VContainer *source,
                      quint32 idTool,
                      QVector<quint32> &children, const QString &blockName, qreal dx, qreal dy,
                      quint32 pRotate, qreal angle)
{
    const QSharedPointer<VAbstractCubicBezier> spline =
            source->GeometricObject<VAbstractCubicBezier>(node.GetId());

    QScopedPointer<VPointF> p1(new VPointF(spline->GetP1()));
    VPointF p2 = VPointF(spline->GetP2());
    VPointF p3 = VPointF(spline->GetP3());
    QScopedPointer<VPointF> p4(new VPointF(spline->GetP4()));

    if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
    {
        const QPointF p = static_cast<QPointF>(*initData.data->GeometricObject<VPointF>(pRotate));

        BiasRotatePoint(p1.data(), dx, dy, p, angle);
        BiasRotatePoint(&p2, dx, dy, p, angle);
        BiasRotatePoint(&p3, dx, dy, p, angle);
        BiasRotatePoint(p4.data(), dx, dy, p, angle);
    }

    VSpline *spl = new VSpline(*p1, static_cast<QPointF>(p2), static_cast<QPointF>(p3), *p4, 0, Draw::Modeling);
    const quint32 objectId = initData.data->AddGObject(spl);
    children.append(objectId);

    VSpline *spl1 = new VSpline(*spl);
    spl1->setMode(Draw::Modeling);
    const quint32 id = initData.data->AddGObject(spl1);
    VNodeSpline::Create(initData.doc, initData.data, id, objectId, Document::FullParse, Source::FromTool, blockName,
                        idTool);
    return id;
}

//---------------------------------------------------------------------------------------------------------------------
quint32 AddNodeSplinePath(const VPieceNode &node, const UnionToolInitData &initData, const VContainer *source,
                          quint32 idTool,
                          QVector<quint32> &children, const QString &blockName, qreal dx, qreal dy,
                          quint32 pRotate, qreal angle)
{
    QScopedPointer<VSplinePath> path(new VSplinePath());
    path->setMode(Draw::Modeling);
    const QSharedPointer<VAbstractCubicBezierPath> splinePath =
            source->GeometricObject<VAbstractCubicBezierPath>(node.GetId());
    for (qint32 i = 1; i <= splinePath->CountSubSpl(); ++i)
    {
        const VSpline spline = splinePath->GetSpline(i);

        QScopedPointer<VPointF> p1(new VPointF(spline.GetP1()));
        VPointF p2 = VPointF(spline.GetP2());
        VPointF p3 = VPointF(spline.GetP3());
        QScopedPointer<VPointF> p4(new VPointF(spline.GetP4()));
        if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
        {
            const QPointF p = static_cast<QPointF>(*initData.data->GeometricObject<VPointF>(pRotate));

            BiasRotatePoint(p1.data(), dx, dy, p, angle);
            BiasRotatePoint(&p2, dx, dy, p, angle);
            BiasRotatePoint(&p3, dx, dy, p, angle);
            BiasRotatePoint(p4.data(), dx, dy, p, angle);
        }

        VSpline spl = VSpline(*p1, static_cast<QPointF>(p2), static_cast<QPointF>(p3), *p4);
        if (i==1)
        {
            const qreal angle1 = spl.GetStartAngle()+180;
            const QString angle1F = QString().number(angle1);

            path->append(VSplinePoint(*p1, angle1, angle1F, spl.GetStartAngle(), spl.GetStartAngleFormula(),
                                      0, "0", spline.GetC1Length(), spline.GetC1LengthFormula()));
        }

        const qreal angle2 = spl.GetEndAngle()+180;
        const QString angle2F = QString().number(angle2);
        qreal pL2 = 0;
        QString pL2F("0");
        if (i+1 <= splinePath->CountSubSpl())
        {
            const VSpline nextSpline = splinePath->GetSpline(i+1);
            pL2 = nextSpline.GetC1Length();
            pL2F = nextSpline.GetC1LengthFormula();
        }

        path->append(VSplinePoint(*p4, spl.GetEndAngle(), spl.GetEndAngleFormula(), angle2, angle2F,
                                  spline.GetC2Length(), spline.GetC2LengthFormula(), pL2, pL2F));
    }
    QScopedPointer<VSplinePath> path1(new VSplinePath(*path));

    const quint32 objectId = initData.data->AddGObject(path.take());
    children.append(objectId);

    path1->setMode(Draw::Modeling);
    const quint32 id = initData.data->AddGObject(path1.take());

    VNodeSplinePath::Create(initData.doc, initData.data, id, objectId, Document::FullParse, Source::FromTool, blockName,
                            idTool);
    return id;
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief AddNodeToNewPath create union adding one node at a  time.
 */
void AddNodeToNewPath(const UnionToolInitData &initData, const VContainer *source, VPiecePath &newPath, VPieceNode node,
                      quint32 idTool, QVector<quint32> &children, const QString &blockName, qreal dx = 0, qreal dy = 0,
                      quint32 pRotate = NULL_ID, qreal angle = 0);

void AddNodeToNewPath(const UnionToolInitData &initData, const VContainer *source, VPiecePath &newPath, VPieceNode node,
                      quint32 idTool, QVector<quint32> &children, const QString &blockName, qreal dx, qreal dy,
                      quint32 pRotate, qreal angle)
{
    quint32 id = 0;
    switch (node.GetTypeTool())
    {
        case (Tool::NodePoint):
            id = AddNodePoint(node, initData, source, idTool, children, blockName, dx, dy, pRotate, angle);
            break;
        case (Tool::NodeArc):
            id = AddNodeArc(node, initData, source, idTool, children, blockName, dx, dy, pRotate, angle);
            break;
        case (Tool::NodeElArc):
            id = AddNodeElArc(node, initData, source, idTool, children, blockName, dx, dy, pRotate, angle);
            break;
        case (Tool::NodeSpline):
            id = AddNodeSpline(node, initData, source, idTool, children, blockName, dx, dy, pRotate, angle);
            break;
        case (Tool::NodeSplinePath):
            id = AddNodeSplinePath(node, initData, source, idTool, children, blockName, dx, dy, pRotate, angle);
            break;
        default:
            qWarning() << "May be wrong tool type!!! Ignoring." << Q_FUNC_INFO;
            break;
    }

    node.SetId(id);
    newPath.Append(node);
}

//---------------------------------------------------------------------------------------------------------------------
void FindIndexJ(qint32 piece2Points, const VPiecePath &piece2Path, quint32 piece2_Index, qint32 &j)
{
    if (piece2Points == 0)
    {
        VPieceNode node1;
        VPieceNode node2;
        piece2Path.NodeOnEdge(piece2_Index, node1, node2);
        const VPiecePath removedPiece = piece2Path.RemoveEdge(piece2_Index);
        const int k = removedPiece.indexOfNode(node2.GetId());
        SCASSERT(k != -1)
        if (k == removedPiece.nodeCount()-1)
        {//We have last node in piece, we wil begin from 0
            j = 0;
        }
        else
        {// Continue from next node
            j = k+1;
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
QDomElement GetTagChildren(VAbstractPattern *doc, quint32 id)
{
    QDomElement toolUnion = doc->elementById(id, VAbstractPattern::TagTools);
    if (toolUnion.isNull())
    {
        VException e(QString("Can't get tool by id='%1'.").arg(id));
        throw e;
    }

    QDomElement tagChildren = toolUnion.firstChildElement(UnionTool::TagChildren);

    if (tagChildren.isNull())
    {
        tagChildren = doc->createElement(UnionTool::TagChildren);
        toolUnion.appendChild(tagChildren);
    }

    return tagChildren;
}

//---------------------------------------------------------------------------------------------------------------------
void SaveChildren(VAbstractPattern *doc, quint32 id, QDomElement section, const QVector<quint32> &children)
{
    if (children.size() > 0)
    {
        for (int i=0; i<children.size(); ++i)
        {
            QDomElement tagChild = doc->createElement(UnionTool::TagChild);
            tagChild.appendChild(doc->createTextNode(QString().setNum(children.at(i))));
            section.appendChild(tagChild);
        }

        GetTagChildren(doc, id).appendChild(section);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void SaveNodesChildren(VAbstractPattern *doc, quint32 id, const QVector<quint32> &children)
{
    SaveChildren(doc, id, doc->createElement(VAbstractPattern::TagNodes), children);
}

//---------------------------------------------------------------------------------------------------------------------
void SaveCSAChildren(VAbstractPattern *doc, quint32 id, const QVector<quint32> &children)
{
    SaveChildren(doc, id, doc->createElement(PatternPieceTool::TagCSA), children);
}

//---------------------------------------------------------------------------------------------------------------------
void SaveInternalPathsChildren(VAbstractPattern *doc, quint32 id, const QVector<quint32> &children)
{
    SaveChildren(doc, id, doc->createElement(PatternPieceTool::TagIPaths), children);
}

//---------------------------------------------------------------------------------------------------------------------
void SaveAnchorsChildren(VAbstractPattern *doc, quint32 id, const QVector<quint32> &children)
{
    SaveChildren(doc, id, doc->createElement(PatternPieceTool::TagAnchors), children);
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> GetChildren(VAbstractPattern *doc, quint32 id, const QString &tagName)
{
    const QDomElement toolUnion = doc->elementById(id, VAbstractPattern::TagTools);
    if (toolUnion.isNull())
    {
        return QVector<quint32>();
    }

    const QDomElement tagChildren = toolUnion.firstChildElement(UnionTool::TagChildren);
    if (tagChildren.isNull())
    {
        return QVector<quint32>();
    }

    const QDomElement tagNodes = tagChildren.firstChildElement(tagName);
    if (tagNodes.isNull())
    {
        return QVector<quint32>();
    }

    QVector<quint32> childrenId;
    const QDomNodeList listChildren = tagNodes.elementsByTagName(UnionTool::TagChild);
    for (int i=0; i < listChildren.size(); ++i)
    {
        const QDomElement domElement = listChildren.at(i).toElement();
        if (!domElement.isNull())
        {
            childrenId.append(domElement.text().toUInt());
        }
    }
    return childrenId;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> GetNodesChildren(VAbstractPattern *doc, quint32 id)
{
    return GetChildren(doc, id, VAbstractPattern::TagNodes);
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> GetCSAChildren(VAbstractPattern *doc, quint32 id)
{
    return GetChildren(doc, id, PatternPieceTool::TagCSA);
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> getInternalPathsChildren(VAbstractPattern *doc, quint32 id)
{
    return GetChildren(doc, id, PatternPieceTool::TagIPaths);
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> getAnchorChildren(VAbstractPattern *doc, quint32 id)
{
    return GetChildren(doc, id, PatternPieceTool::TagAnchors);
}

//---------------------------------------------------------------------------------------------------------------------
quint32 TakeNextId(QVector<quint32> &children)
{
    quint32 idChild = NULL_ID;
    if (!children.isEmpty())
    {
        idChild = children.takeFirst();
    }
    else
    {
        idChild = NULL_ID;
    }
    return idChild;
}

//---------------------------------------------------------------------------------------------------------------------
void UpdateNodePoint(VContainer *data, const VContainer *source,
                     const VPieceNode &node, QVector<quint32> &children, qreal dx, qreal dy,
                     quint32 pRotate, qreal angle)
{
    QScopedPointer<VPointF> point(new VPointF(*source->GeometricObject<VPointF>(node.GetId())));
    point->setMode(Draw::Modeling);
    if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
    {
        BiasRotatePoint(point.data(), dx, dy, static_cast<QPointF>(*data->GeometricObject<VPointF>(pRotate)), angle);
    }
    data->UpdateGObject(TakeNextId(children), point.take());
}

//---------------------------------------------------------------------------------------------------------------------
void UpdateNodeArc(VContainer *data, const VContainer *source,
                   const VPieceNode &node, QVector<quint32> &children, qreal dx, qreal dy,
                   quint32 pRotate, qreal angle)
{
    const QSharedPointer<VArc> arc = source->GeometricObject<VArc>(node.GetId());
    VPointF p1 = VPointF(arc->GetP1());
    VPointF p2 = VPointF(arc->GetP2());
    QScopedPointer<VPointF> center(new VPointF(arc->GetCenter()));

    if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
    {
        const QPointF p = static_cast<QPointF>(*data->GeometricObject<VPointF>(pRotate));

        BiasRotatePoint(&p1, dx, dy, p, angle);
        BiasRotatePoint(&p2, dx, dy, p, angle);
        BiasRotatePoint(center.data(), dx, dy, p, angle);
    }

    QLineF l1(static_cast<QPointF>(*center), static_cast<QPointF>(p1));
    QLineF l2(static_cast<QPointF>(*center), static_cast<QPointF>(p2));

    QScopedPointer<VArc> arc1(new VArc(*center, arc->GetRadius(), arc->GetFormulaRadius(), l1.angle(),
                                       QString().setNum(l1.angle()), l2.angle(), QString().setNum(l2.angle())));
    arc1->setMode(Draw::Modeling);
    data->UpdateGObject(TakeNextId(children), arc1.take());
}

//---------------------------------------------------------------------------------------------------------------------
void UpdateNodeElArc(VContainer *data, const VContainer *source,
                     const VPieceNode &node, QVector<quint32> &children, qreal dx, qreal dy,
                     quint32 pRotate, qreal angle)
{
    const QSharedPointer<VEllipticalArc> arc = source->GeometricObject<VEllipticalArc>(node.GetId());
    VPointF p1 = VPointF(arc->GetP1());
    VPointF p2 = VPointF(arc->GetP2());
    QScopedPointer<VPointF> center(new VPointF(arc->GetCenter()));

    if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
    {
        const QPointF p = static_cast<QPointF>(*data->GeometricObject<VPointF>(pRotate));

        BiasRotatePoint(&p1, dx, dy, p, angle);
        BiasRotatePoint(&p2, dx, dy, p, angle);
        BiasRotatePoint(center.data(), dx, dy, p, angle);
    }

    QLineF l1(static_cast<QPointF>(*center), static_cast<QPointF>(p1));
    QLineF l2(static_cast<QPointF>(*center), static_cast<QPointF>(p2));

    QScopedPointer<VEllipticalArc> arc1(new VEllipticalArc (*center, arc->GetRadius1(), arc->GetRadius2(),
                                                            arc->GetFormulaRadius1(), arc->GetFormulaRadius2(),
                                                            l1.angle(), QString().setNum(l1.angle()), l2.angle(),
                                                            QString().setNum(l2.angle()), 0, "0"));
    arc1->setMode(Draw::Modeling);
    data->UpdateGObject(TakeNextId(children), arc1.take());
}

//---------------------------------------------------------------------------------------------------------------------
void UpdateNodeSpline(VContainer *data, const VContainer *source,
                      const VPieceNode &node, QVector<quint32> &children, qreal dx, qreal dy,
                      quint32 pRotate, qreal angle)
{
    const QSharedPointer<VAbstractCubicBezier> spline =
            source->GeometricObject<VAbstractCubicBezier>(node.GetId());

    QScopedPointer<VPointF> p1(new VPointF(spline->GetP1()));
    VPointF p2 = VPointF(spline->GetP2());
    VPointF p3 = VPointF(spline->GetP3());
    QScopedPointer<VPointF> p4(new VPointF(spline->GetP4()));

    if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
    {
        const QPointF p = static_cast<QPointF>(*data->GeometricObject<VPointF>(pRotate));

        BiasRotatePoint(p1.data(), dx, dy, p, angle);
        BiasRotatePoint(&p2, dx, dy, p, angle);
        BiasRotatePoint(&p3, dx, dy, p, angle);
        BiasRotatePoint(p4.data(), dx, dy, p, angle);
    }

    QScopedPointer<VSpline> spl(new VSpline(*p1, static_cast<QPointF>(p2), static_cast<QPointF>(p3), *p4, 0,
                                            Draw::Modeling));
    data->UpdateGObject(TakeNextId(children), spl.take());
}

//---------------------------------------------------------------------------------------------------------------------
void UpdateNodeSplinePath(VContainer *data, const VContainer *source,
                          const VPieceNode &node, QVector<quint32> &children, qreal dx, qreal dy,
                          quint32 pRotate, qreal angle)
{
    QScopedPointer<VSplinePath> path(new VSplinePath());
    path->setMode(Draw::Modeling);
    const QSharedPointer<VAbstractCubicBezierPath> splinePath =
            source->GeometricObject<VAbstractCubicBezierPath>(node.GetId());
    SCASSERT(splinePath != nullptr)
    for (qint32 i = 1; i <= splinePath->CountSubSpl(); ++i)
    {
        const VSpline spline = splinePath->GetSpline(i);

        QScopedPointer<VPointF> p1(new VPointF(spline.GetP1()));
        VPointF p2 = VPointF(spline.GetP2());
        VPointF p3 = VPointF(spline.GetP3());
        QScopedPointer<VPointF> p4(new VPointF(spline.GetP4()));

        if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
        {
            const QPointF p = static_cast<QPointF>(*data->GeometricObject<VPointF>(pRotate));

            BiasRotatePoint(p1.data(), dx, dy, p, angle);
            BiasRotatePoint(&p2, dx, dy, p, angle);
            BiasRotatePoint(&p3, dx, dy, p, angle);
            BiasRotatePoint(p4.data(), dx, dy, p, angle);
        }

        VSpline spl = VSpline(*p1, static_cast<QPointF>(p2), static_cast<QPointF>(p3), *p4);
        if (i==1)
        {
            const qreal angle1 = spl.GetStartAngle()+180;
            const QString angle1F = QString().number(angle1);

            path->append(VSplinePoint(*p1, angle1, angle1F, spl.GetStartAngle(), spl.GetStartAngleFormula(),
                                      0, "0", spline.GetC1Length(), spline.GetC1LengthFormula()));
        }

        const qreal angle2 = spl.GetEndAngle()+180;
        const QString angle2F = QString().number(angle2);

        qreal pL2 = 0;
        QString pL2F("0");
        if (i+1 <= splinePath->CountSubSpl())
        {
            const VSpline nextSpline = splinePath->GetSpline(i+1);
            pL2 = nextSpline.GetC1Length();
            pL2F = nextSpline.GetC1LengthFormula();
        }

        path->append(VSplinePoint(*p4, spl.GetEndAngle(), spl.GetEndAngleFormula(), angle2, angle2F,
                                  spline.GetC2Length(), spline.GetC2LengthFormula(), pL2, pL2F));
    }
    data->UpdateGObject(TakeNextId(children), path.take());
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief UpdateNodes update nodes of union.
 * @param data container with variables.
 * @param source container with the source object of the node; flipped for a flipped copy.
 * @param node piece's node.
 * @param children list ids of all children.
 * @param dx bias node x axis.
 * @param dy bias node y axis.
 * @param pRotate point rotation.
 * @param angle angle rotation.
 */
void UpdatePathNode(VContainer *data, const VContainer *source, const VPieceNode &node, QVector<quint32> &children,
                 qreal dx = 0, qreal dy = 0, quint32 pRotate = NULL_ID, qreal angle = 0);
void UpdatePathNode(VContainer *data, const VContainer *source,
                    const VPieceNode &node, QVector<quint32> &children, qreal dx, qreal dy,
                 quint32 pRotate, qreal angle)
{
    switch (node.GetTypeTool())
    {
        case (Tool::NodePoint):
            UpdateNodePoint(data, source, node, children, dx, dy, pRotate, angle);
            break;
        case (Tool::NodeArc):
            UpdateNodeArc(data, source, node, children, dx, dy, pRotate, angle);
            break;
        case (Tool::NodeElArc):
            UpdateNodeElArc(data, source, node, children, dx, dy, pRotate, angle);
            break;
        case (Tool::NodeSpline):
            UpdateNodeSpline(data, source, node, children, dx, dy, pRotate, angle);
            break;
        case (Tool::NodeSplinePath):
            UpdateNodeSplinePath(data, source, node, children, dx, dy, pRotate, angle);
            break;
        default:
            qWarning() << "May be wrong tool type!!! Ignoring." << Q_FUNC_INFO;
            break;
    }
}

//---------------------------------------------------------------------------------------------------------------------
void CreateUnitedNodes(VPiece &newPiece, const VPiece &piece1, const VPiece &piece2, const VContainer *source2,
                       quint32 id, const QString &blockName, const UnionToolInitData &initData, qreal dx, qreal dy,
                       quint32 pRotate, qreal angle)
{
    const VPiecePath piece1Path = piece1.GetPath().RemoveEdge(initData.piece1_Index);
    const VPiecePath piece2Path = piece2.GetPath().RemoveEdge(initData.piece2_Index);

    const qint32 piece1NodeCount = piece1Path.nodeCount();
    const qint32 piece2NodeCount = piece2Path.nodeCount();

    qint32 piece2Points = 0; //Keeps number points the second piece, what we have already added.
    qint32 i = 0;
    QVector<quint32> children;
    VPiecePath newPath;
    const int piece1_Pt1_Index = piece1.GetPath().indexOfNode(pRotate);

    // Flip Piece: the joined edges can have different lengths. The part of the longer edge that stays open keeps the
    // seam allowance width of its own piece along its whole length. Without this the width changes along the part.
    VPieceNode piece1EdgeStart;
    VPieceNode piece1EdgeEnd;
    piece1.GetPath().NodeOnEdge(initData.piece1_Index, piece1EdgeStart, piece1EdgeEnd);
    VPieceNode piece2EdgeStart;
    VPieceNode piece2EdgeEnd;
    piece2.GetPath().NodeOnEdge(initData.piece2_Index, piece2EdgeStart, piece2EdgeEnd);
    const QPointF edge1Start = static_cast<QPointF>(*initData.data->GeometricObject<VPointF>(piece1EdgeStart.GetId()));
    const QPointF edge1End = static_cast<QPointF>(*initData.data->GeometricObject<VPointF>(piece1EdgeEnd.GetId()));
    const QPointF edge2Start = static_cast<QPointF>(*source2->GeometricObject<VPointF>(piece2EdgeStart.GetId()));
    const QPointF edge2End = static_cast<QPointF>(*source2->GeometricObject<VPointF>(piece2EdgeEnd.GetId()));
    const qreal length1 = QLineF(edge1Start, edge1End).length();
    const qreal length2 = QLineF(edge2Start, edge2End).length();
    const bool piece1Longer = length1 - length2 > 0.1;
    const bool piece2Longer = length2 - length1 > 0.1;

    do
    {
        VPieceNode node1 = piece1Path.at(i);
        if (piece2Longer && node1.GetId() == piece1EdgeEnd.GetId())
        {
            node1.setBeforeSAFormula(piece2EdgeStart.GetFormulaSAAfter());
        }
        AddNodeToNewPath(initData, initData.data, newPath, node1, id, children, blockName);
        ++i;
        if (i > piece1_Pt1_Index && piece2Points < piece2NodeCount-1)
        {
            // Flip Piece: the first node of piece 2 on the joined edge is not added, so the segment that leaves
            // the join must use the seam allowance width after that node. The width after the first node of
            // piece 1 belongs to the joined edge, which can be 0.
            newPath[newPath.nodeCount() - 1].setAfterSAFormula(piece2EdgeEnd.GetFormulaSAAfter());

            qint32 j = 0;
            FindIndexJ(piece2Points, piece2.GetPath(), initData.piece2_Index, j);
            do
            {
                if (j >= piece2NodeCount)
                {
                    j=0;
                }
                VPieceNode node2 = piece2Path.at(j);
                if (piece1Longer && node2.GetId() == piece2EdgeStart.GetId())
                {
                    node2.setAfterSAFormula(piece1EdgeEnd.GetFormulaSABefore());
                }
                AddNodeToNewPath(initData, source2, newPath, node2, id, children, blockName, dx, dy,
                                 pRotate, angle);
                ++piece2Points;
                ++j;
            } while (piece2Points < piece2NodeCount-1);
        }
    } while (i < piece1NodeCount);

    newPiece.SetPath(newPath);

    SCASSERT(!children.isEmpty())
    SaveNodesChildren(initData.doc, id, children);
}

//---------------------------------------------------------------------------------------------------------------------
void createCSAUnion(VPiece &newPiece, const VPiece &d, const VContainer *source, QVector<quint32> &children, quint32 id,
                           const QString &blockName, const UnionToolInitData &initData, qreal dx, qreal dy,
                           quint32 pRotate, qreal angle)
{
    QVector<quint32> nodeChildren;
    for(int i=0; i < d.getCustomSARecords().size(); ++i)
    {
        CustomSARecord record = d.getCustomSARecords().at(i);
        const VPiecePath path = source->getPiecePath(record.path);
        VPiecePath newPath = path;
        newPath.Clear();//Clear nodes
        // Flip Piece: keep the children of one path together, as the path id and then its node ids. Update reads
        // them in this order. The old order of all path ids first misreads a union with two or more paths.
        QVector<quint32> pathChildren;
        for (int i=0; i < path.nodeCount(); ++i)
        {
            AddNodeToNewPath(initData, source, newPath, path.at(i), id, pathChildren, blockName, dx, dy, pRotate,
                             angle);
        }
        const quint32 idPath = initData.data->AddPiecePath(newPath);
        InternalPathTool::Create(idPath, newPath, NULL_ID, initData.scene, initData.doc, initData.data, initData.parse,
                               Source::FromTool, blockName, id);
        record.path = idPath;
        newPiece.getCustomSARecords().append(record);
        nodeChildren.append(idPath);
        nodeChildren += pathChildren;
    }
    children += nodeChildren;
}

//---------------------------------------------------------------------------------------------------------------------
void CreateUnitedCSA(VPiece &newPiece, const VPiece &piece1, const VPiece &piece2, const VContainer *source2,
                     quint32 id, const QString &blockName, const UnionToolInitData &initData, qreal dx, qreal dy,
                     quint32 pRotate, qreal angle)
{
    for (int i = 0; i < piece1.getCustomSARecords().size(); ++i)
    {
        newPiece.getCustomSARecords().append(piece1.getCustomSARecords().at(i));
    }

    QVector<quint32> children;
    createCSAUnion(newPiece, piece2, source2, children, id, blockName, initData, dx, dy, pRotate, angle);
    SaveCSAChildren(initData.doc, id, children);
}

//---------------------------------------------------------------------------------------------------------------------
void createUnionInternalPaths(VPiece &newPiece, const VPiece &d, const VContainer *source, QVector<quint32> &children,
                              quint32 id,
                                     const QString &blockName, const UnionToolInitData &initData, qreal dx,
                                     qreal dy, quint32 pRotate, qreal angle)
{
    QVector<quint32> nodeChildren;
    for(int i=0; i < d.getInternalPaths().size(); ++i)
    {
        const VPiecePath path = source->getPiecePath(d.getInternalPaths().at(i));
        VPiecePath newPath = path;
        newPath.Clear();//Clear nodes

        // Flip Piece: keep the children of one path together, as the path id and then its node ids. Update reads
        // them in this order. The old order of all path ids first misreads a union with two or more paths.
        QVector<quint32> pathChildren;
        for (int i=0; i < path.nodeCount(); ++i)
        {
            AddNodeToNewPath(initData, source, newPath, path.at(i), id, pathChildren, blockName, dx, dy, pRotate,
                             angle);
        }
        const quint32 idPath = initData.data->AddPiecePath(newPath);
        InternalPathTool::Create(idPath, newPath, NULL_ID, initData.scene, initData.doc, initData.data, initData.parse,
                               Source::FromTool, blockName, id);
        newPiece.getInternalPaths().append(idPath);
        nodeChildren.append(idPath);
        nodeChildren += pathChildren;
    }
    children += nodeChildren;
}

//---------------------------------------------------------------------------------------------------------------------
void CreateUnitedInternalPaths(VPiece &newPiece, const VPiece &piece1, const VPiece &piece2, const VContainer *source2,
                               quint32 id, const QString &blockName, const UnionToolInitData &initData, qreal dx,
                               qreal dy, quint32 pRotate, qreal angle)
{
    // Flip Piece: copy the internal paths of piece 1 as for piece 2, with no move. One path item has one parent,
    // so a shared path would leave the original piece and show only in the union piece.
    QVector<quint32> piece1Children;
    createUnionInternalPaths(newPiece, piece1, initData.data, piece1Children, id, blockName, initData, 0, 0, NULL_ID,
                             0);

    // The children of piece 2 come first; the children of piece 1 follow. Update reads them in this order.
    QVector<quint32> children;
    createUnionInternalPaths(newPiece, piece2, source2, children, id, blockName, initData, dx, dy, pRotate, angle);
    children += piece1Children;

    SaveInternalPathsChildren(initData.doc, id, children);
}

//---------------------------------------------------------------------------------------------------------------------
void createUnionAnchors(VPiece &newPiece, const VPiece &d, const VContainer *source, QVector<quint32> &children,
                        quint32 idTool,
                            const QString &blockName, const UnionToolInitData &initData, qreal dx, qreal dy,
                            quint32 pRotate, qreal angle)
{
    QVector<quint32> nodeChildren;
    for(int i=0; i < d.getAnchors().size(); ++i)
    {
        const quint32 id = AddAnchorPoint(d.getAnchors().at(i), initData, source, idTool, children, blockName, dx, dy,
                                          pRotate, angle);
        newPiece.getAnchors().append(id);
        nodeChildren.prepend(id);
    }
    children += nodeChildren;
}

//---------------------------------------------------------------------------------------------------------------------
void createUnitedAnchors(VPiece &newPiece, const VPiece &piece1, const VPiece &piece2, const VContainer *source2,
                         quint32 id, const QString &blockName, const UnionToolInitData &initData, qreal dx, qreal dy,
                         quint32 pRotate, qreal angle)
{
    for (int i = 0; i < piece1.getAnchors().size(); ++i)
    {
        newPiece.getAnchors().append(piece1.getAnchors().at(i));
    }

    QVector<quint32> children;
    createUnionAnchors(newPiece, piece2, source2, children, id, blockName, initData, dx, dy, pRotate, angle);
    SaveAnchorsChildren(initData.doc, id, children);
}

//---------------------------------------------------------------------------------------------------------------------
// Flip Piece: piece2Path is the flipped path for a flipped copy, and source2 holds its flipped objects.
void UpdateUnitedNodes(quint32 id, const UnionToolInitData &initData, const VPiecePath &piece1Path,
                       const VPiecePath &piece2Path, const VContainer *source2, qreal dx, qreal dy, quint32 pRotate,
                       qreal angle)
{
    const VPiecePath piece1REPath = piece1Path.RemoveEdge(initData.piece1_Index);
    const VPiecePath piece2REPath = piece2Path.RemoveEdge(initData.piece2_Index);

    const qint32 piece1NodeCount = piece1REPath.nodeCount();
    const qint32 piece2NodeCount = piece2REPath.nodeCount();

    QVector<quint32> children = GetNodesChildren(initData.doc, id);
    if (!children.isEmpty())
    {
        // This check need for backward compatibility
        // Remove check and "else" part if min version is 0.3.2
        Q_STATIC_ASSERT_X(VPatternConverter::PatternMinVer < CONVERTER_VERSION_CHECK(0, 3, 2),
                          "Time to refactor the code.");
        if (children.size() == piece1NodeCount + piece2NodeCount-1)
        {
            qint32 piece2Points = 0; //Keeps number points the second piece, what we have already added.
            qint32 i = 0;
            const int indexOfNode = piece1Path.indexOfNode(pRotate);
            do
            {
                UpdatePathNode(initData.data, initData.data, piece1REPath.at(i), children);
                ++i;
                if (i > indexOfNode && piece2Points < piece2NodeCount-1)
                {
                    qint32 j = 0;
                    FindIndexJ(piece2Points, piece2Path, initData.piece2_Index, j);
                    do
                    {
                        if (j >= piece2NodeCount)
                        {
                            j=0;
                        }
                        UpdatePathNode(initData.data, source2, piece2REPath.at(j), children, dx, dy, pRotate,
                                       angle);
                        ++piece2Points;
                        ++j;
                    } while (piece2Points < piece2NodeCount-1);
                }
            } while (i<piece1NodeCount);
        }
        else // remove if min version is 0.3.2
        {
            qint32 piece2Points = 0; //Keeps number points the second piece, what we have already added.
            qint32 i = 0;
            const int indexOfNode = piece1Path.indexOfNode(pRotate);
            do
            {
                ++i;
                if (i > indexOfNode)
                {
                    const int childrenCount = children.size();
                    qint32 j = 0;
                    FindIndexJ(piece2Points, piece2Path, initData.piece2_Index, j);
                    do
                    {
                        if (j >= piece2NodeCount)
                        {
                            j=0;
                        }
                        UpdatePathNode(initData.data, source2, piece2REPath.at(j), children, dx, dy, pRotate,
                                       angle);
                        ++piece2Points;
                        ++j;
                    } while (piece2Points < childrenCount);
                    break;
                }
            } while (i<piece1NodeCount);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
void createUnionPaths(const UnionToolInitData &initData, const VContainer *source, qreal dx, qreal dy, quint32 pRotate,
                             qreal angle, const QVector<quint32> &records, QVector<quint32> &children)
{
    for (int i=0; i < records.size(); ++i)
    {
        const VPiecePath path = source->getPiecePath(records.at(i));
        const quint32 updatedId = TakeNextId(children);

        VPiecePath updatedPath(path);
        updatedPath.Clear();

        for (int j=0; j < path.nodeCount(); ++j)
        {
            const VPieceNode &node = path.at(j);
            const quint32 id = TakeNextId(children);
            updatedPath.Append(VPieceNode(id, node.GetTypeTool(), node.GetReverse()));
            QVector<quint32> nodeChildren = {id};
            UpdatePathNode(initData.data, source, path.at(j), nodeChildren, dx, dy, pRotate, angle);
        }
        initData.data->UpdatePiecePath(updatedId, updatedPath);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void updateUnionCSA(quint32 id, const UnionToolInitData &initData, const VContainer *source, qreal dx, qreal dy,
                    quint32 pRotate,
                           qreal angle, const QVector<CustomSARecord> &records)
{
    QVector<quint32> idRecords;
    for (int i = 0; i < records.size(); ++i)
    {
        idRecords.append(records.at(i).path);
    }
    QVector<quint32> children = GetCSAChildren(initData.doc, id);
    createUnionPaths(initData, source, dx, dy, pRotate, angle, idRecords, children);
}

//---------------------------------------------------------------------------------------------------------------------
void updateUnionInternalPaths(quint32 id, const UnionToolInitData &initData, const VContainer *source,
                              qreal dx, qreal dy,
                                     quint32 pRotate, qreal angle, const QVector<quint32> &records)
{
    QVector<quint32> children = getInternalPathsChildren(initData.doc, id);
    createUnionPaths(initData, source, dx, dy, pRotate, angle, records, children);

    // Flip Piece: the children of piece 1 follow those of piece 2. A union saved before the paths of piece 1 were
    // copied has none left, so piece 1 keeps its shared paths.
    if (!children.isEmpty())
    {
        createUnionPaths(initData, initData.data, 0, 0, NULL_ID, 0, getPieceInternalPaths(1, initData.doc, id),
                         children);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void updateUnionAnchors(quint32 id, const UnionToolInitData &initData, const VContainer *source, qreal dx, qreal dy,
                            quint32 pRotate, qreal angle, const QVector<quint32> &records)
{
    QVector<quint32> children = getAnchorChildren(initData.doc, id);

    for (int i = 0; i < records.size(); ++i)
    {
        QScopedPointer<VPointF> point(new VPointF(*source->GeometricObject<VPointF>(records.at(i))));
        point->setMode(Draw::Modeling);
        if (!qFuzzyIsNull(dx) || not qFuzzyIsNull(dy) || pRotate != NULL_ID)
        {
            BiasRotatePoint(point.data(), dx, dy,
                            static_cast<QPointF>(*initData.data->GeometricObject<VPointF>(pRotate)), angle);
        }
        initData.data->UpdateGObject(TakeNextId(children), point.take());
    }
}

//---------------------------------------------------------------------------------------------------------------------
// Flip Piece: piece2 is the flipped copy for a flipped input, and source2 holds its flipped objects.
void createUnion(quint32 id, const UnionToolInitData &initData, const VPiece &piece1, const VPiece &piece2,
                 const VContainer *source2, qreal dx, qreal dy, quint32 pRotate, qreal angle)
{
    const QString blockName = getBlockName(initData.doc, initData.piece1_Id, initData.piece2_Id);
    SCASSERT(!blockName.isEmpty())

    VPiece newPiece;

    CreateUnitedNodes(newPiece, piece1, piece2, source2, id, blockName, initData, dx, dy, pRotate, angle);
    CreateUnitedCSA(newPiece, piece1, piece2, source2, id, blockName, initData, dx, dy, pRotate, angle);
    CreateUnitedInternalPaths(newPiece, piece1, piece2, source2, id, blockName, initData, dx, dy, pRotate, angle);
    createUnitedAnchors(newPiece, piece1, piece2, source2, id, blockName, initData, dx, dy, pRotate, angle);

    VPiecePath path = newPiece.GetPath();
    const QRectF rect = QPolygonF(path.PathPoints(initData.data)).boundingRect();

    newPiece.SetName(QObject::tr("Union piece"));
    newPiece.SetSeamAllowance(qApp->Settings()->getDefaultSeamAllowanceVisibilty());
    newPiece.GetPatternInfo().SetVisible(qApp->Settings()->showPatternLabels());
    newPiece.GetPatternInfo().SetLabelWidth(QString::number(qApp->Settings()->getDefaultLabelWidth()));
    newPiece.GetPatternInfo().SetLabelHeight(QString::number(qApp->Settings()->getDefaultLabelHeight()));
    qreal width =  newPiece.GetPatternInfo().GetLabelWidth().toDouble();
    qreal height = newPiece.GetPatternInfo().GetLabelHeight().toDouble();
    qreal xPos = rect.left() + (rect.width()/2.0 - width)/2.0;
    qreal yPos = rect.center().y() - height/2.0;
    newPiece.GetPatternInfo().SetPos(QPointF(xPos, yPos));

    newPiece.GetPatternPieceData().SetVisible(qApp->Settings()->showPieceLabels());
    newPiece.GetPatternPieceData().SetLabelWidth(QString::number(qApp->Settings()->getDefaultLabelWidth()));
    newPiece.GetPatternPieceData().SetLabelHeight(QString::number(qApp->Settings()->getDefaultLabelHeight()));
    QString filename = qApp->Settings()->getDefaultPieceTemplate();
    if (QFileInfo(filename).exists())
    {
        VLabelTemplate labelTemplate;
        labelTemplate.setXMLContent(VLabelTemplateConverter(filename).Convert());
        newPiece.GetPatternPieceData().SetLabelTemplate(labelTemplate.ReadLines());
    }

    width = newPiece.GetPatternPieceData().GetLabelWidth().toDouble();
    height = newPiece.GetPatternPieceData().GetLabelHeight().toDouble();
    xPos = rect.center().x() + (rect.width()/2.0 - width)/2.0;
    yPos = rect.center().y() - height/2.0;
    newPiece.GetPatternPieceData().SetPos(QPointF(xPos, yPos));

    newPiece.GetGrainlineGeometry().SetVisible(qApp->Settings()->getDefaultGrainlineVisibilty());
    newPiece.GetGrainlineGeometry().setLength(QString::number(qApp->Settings()->getDefaultGrainlineLength()));
    qreal length =  newPiece.GetGrainlineGeometry().getLength().toDouble();
    xPos = rect.center().x();
    yPos = rect.center().y();
    newPiece.GetGrainlineGeometry().SetPos(QPointF(xPos, yPos + length/2.0));

    QString formulaSAWidth = piece1.getSeamAllowanceWidthFormula();
    newPiece.setSeamAllowanceWidthFormula(formulaSAWidth, piece1.GetSAWidth());
    newPiece.SetMx(piece1.GetMx());
    newPiece.SetMy(piece1.GetMy());
    newPiece.SetUnited(true);
    PatternPieceTool::Create(0, newPiece, formulaSAWidth, initData.scene, initData.doc, initData.data,
                               initData.parse, Source::FromTool, blockName);

}

//---------------------------------------------------------------------------------------------------------------------
// Flip Piece: piece2 holds the paths and anchors of the second piece, flipped for a flipped copy.
void updateUnion(quint32 id, const UnionToolInitData &initData, const VPiecePath &piece1Path, const VPiece &piece2,
                 const VContainer *source2, qreal dx, qreal dy, quint32 pRotate, qreal angle)
{
    UpdateUnitedNodes(id, initData, piece1Path, piece2.GetPath(), source2, dx, dy, pRotate, angle);
    updateUnionCSA(id, initData, source2, dx, dy, pRotate, angle, piece2.getCustomSARecords());
    updateUnionInternalPaths(id, initData, source2, dx, dy, pRotate, angle, piece2.getInternalPaths());
    updateUnionAnchors(id, initData, source2, dx, dy, pRotate, angle, piece2.getAnchors());
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flip Piece: reads the second piece of a union from the file.
// @param  doc dom document container.
// @param  id union tool id.
// @return piece with the main path, custom seam allowance, internal paths, and anchors of the second piece.
VPiece getPiece2FromFile(VAbstractPattern *doc, quint32 id)
{
    VPiece piece;
    piece.SetPath(GetPiece2MainPath(doc, id));
    piece.SetCustomSARecords(GetPiece2CSAPaths(doc, id));
    piece.SetInternalPaths(GetPiece2InternalPaths(doc, id));
    piece.setAnchors(GetPiece2Anchors(doc, id));
    return piece;
}

//---------------------------------------------------------------------------------------------------------------------
void unitePieces(quint32 id, const UnionToolInitData &initData)
{
    VPieceNode piece1_Pt1;
    qreal dx = 0;
    qreal dy = 0;
    qreal angle = 0;

    // Flip Piece: a flipped second piece reads its objects from flippedData; all new objects go to initData.data.
    VContainer flippedData(*initData.data);
    const VContainer *source2 = initData.data;
    if (initData.typeCreation == Source::FromGui)
    {
        const VPiece piece1 = initData.data->GetPiece(initData.piece1_Id);
        VPiece piece2 = initData.data->GetPiece(initData.piece2_Id);
        if (initData.piece2Flip != FlipAxis::None)
        {
            piece2 = FlipPieceTool::flippedInput(piece2, initData.piece2Flip, initData.data, flippedData);
            source2 = &flippedData;
        }
        UnionInitParameters(initData, piece1.GetPath(), piece2.GetPath(), source2, piece1_Pt1, dx, dy, angle);
        createUnion(id, initData, piece1, piece2, source2, dx, dy, piece1_Pt1.GetId(), angle);
    }
    else
    {
        const VPiecePath piece1Path = GetPiece1MainPath(initData.doc, id);
        VPiece piece2 = getPiece2FromFile(initData.doc, id);
        if (initData.piece2Flip != FlipAxis::None)
        {
            piece2 = FlipPieceTool::flippedInput(piece2, initData.piece2Flip, initData.data, flippedData);
            source2 = &flippedData;
        }
        UnionInitParameters(initData, piece1Path, piece2.GetPath(), source2, piece1_Pt1, dx, dy, angle);
        updateUnion(id, initData, piece1Path, piece2, source2, dx, dy, piece1_Pt1.GetId(), angle);
    }
}
} // static functions

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief UnionTool costructor.
 * @param id object id in container.
 * @param initData global init data.
 * @param parent parent object.
 */
UnionTool::UnionTool(quint32 id, const UnionToolInitData &initData, QObject *parent)
    : VAbstractTool(initData.doc, initData.data, id, parent)
    , piece1_Id(initData.piece1_Id)
    , piece2_Id(initData.piece2_Id)
    , piece1_Index(initData.piece1_Index)
    , piece2_Index(initData.piece2_Index)
    , piece2Flip(initData.piece2Flip)
{
    _referens = 0;
    ToolCreation(initData.typeCreation);
}

//---------------------------------------------------------------------------------------------------------------------
QString UnionTool::getTagName() const
{
    return VAbstractPattern::TagTools;
}

//---------------------------------------------------------------------------------------------------------------------
void UnionTool::ShowVisualization(bool show)
{
    Q_UNUSED(show)
}

//---------------------------------------------------------------------------------------------------------------------
void UnionTool::incrementReferens()
{
    VDataTool::incrementReferens();
    if (_referens == 1)
    {
        const QVector<quint32> objects = GetReferenceObjects();
        for(int i = 0; i < objects.size(); ++i)
        {
            doc->IncrementReferens(objects.at(i));
        }

        QDomElement domElement = doc->elementById(m_id, getTagName());
        if (domElement.isElement())
        {
            doc->SetParametrUsage(domElement, AttrInUse, NodeUsage::InUse);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
void UnionTool::decrementReferens()
{
    VDataTool::decrementReferens();
    if (_referens == 0)
    {
        const QVector<quint32> objects = GetReferenceObjects();
        for(int i = 0; i < objects.size(); ++i)
        {
            doc->DecrementReferens(objects.at(i));
        }

        QDomElement domElement = doc->elementById(m_id, getTagName());
        if (domElement.isElement())
        {
            doc->SetParametrUsage(domElement, AttrInUse, NodeUsage::NotInUse);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
void UnionTool::GroupVisibility(quint32 object, bool visible)
{
    Q_UNUSED(object)
    Q_UNUSED(visible)
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief Create help create tool from GUI.
 * @param dialog dialog.
 * @param doc dom document container.
 * @param data container with variables.
 */
UnionTool* UnionTool::Create(QSharedPointer<DialogTool> dialog, VMainGraphicsScene *scene,
                                             VAbstractPattern *doc, VContainer *data)
{
    SCASSERT(!dialog.isNull())
    QSharedPointer<UnionDialog> dialogTool = dialog.objectCast<UnionDialog>();
    SCASSERT(!dialogTool.isNull())

    UnionToolInitData initData;
    initData.piece1_Id = dialogTool->getPiece1Id();
    initData.piece2_Id = dialogTool->getPiece2Id();
    initData.piece1_Index = static_cast<quint32>(dialogTool->getPiece1Index());
    initData.piece2_Index = static_cast<quint32>(dialogTool->getPiece2Index());
    initData.piece2Flip = dialogTool->getPiece2Flip();
    // Flip Piece: Union copies all parts of the second piece but reuses some parts of the first piece by id. A
    // flipped copy must be the second piece, so swap the pieces when the user chooses the flipped copy first.
    if (dialogTool->getPiece1Flip() != FlipAxis::None)
    {
        qSwap(initData.piece1_Id, initData.piece2_Id);
        qSwap(initData.piece1_Index, initData.piece2_Index);
        initData.piece2Flip = dialogTool->getPiece1Flip();
    }
    initData.scene = scene;
    initData.doc = doc;
    initData.data = data;
    initData.parse = Document::FullParse;
    initData.typeCreation = Source::FromGui;

    qApp->getUndoStack()->beginMacro(tr("union pieces"));
    UnionTool* tool = Create(0, initData);
    qApp->getUndoStack()->endMacro();
    return tool;
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief Create help create tool.
 * @param _id tool id, 0 if tool doesn't exist yet.
 * @param initData contains all init data.
 */
UnionTool *UnionTool::Create(const quint32 _id, const UnionToolInitData &initData)
{
    UnionTool *tool = nullptr;
    quint32 id = _id;
    if (initData.typeCreation == Source::FromGui)
    {
        id = VContainer::getNextId();
    }
    else
    {
        if (initData.parse != Document::FullParse)
        {
            initData.doc->UpdateToolData(id, initData.data);
        }
    }

    //First add tool to file
    if (initData.parse == Document::FullParse)
    {
        VAbstractTool::AddRecord(id, Tool::Union, initData.doc);
        //Scene doesn't show this tool, so doc will destroy this object.
        tool = new UnionTool(id, initData);
        VAbstractPattern::AddTool(id, tool);
        // Unfortunatelly doc will destroy all objects only in the end, but we should delete them before each FullParse
        initData.doc->AddToolOnRemove(tool);
    }
    unitePieces(id, initData);
    return tool;
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief AddToFile add tag with Information about tool into file.
 */
void UnionTool::AddToFile()
{
    QDomElement domElement = doc->createElement(getTagName());

    doc->SetAttribute(domElement, VDomDocument::AttrId, m_id);
    doc->SetAttribute(domElement, AttrType, ToolType);
    doc->SetAttribute(domElement, AttrIndexD1, piece1_Index);
    doc->SetAttribute(domElement, AttrIndexD2, piece2_Index);
    // Flip Piece: the second piece is the flipped copy, made on this axis. No attribute means a normal piece.
    if (piece2Flip != FlipAxis::None)
    {
        doc->SetAttribute(domElement, AttrFlipAxisD2, PieceFlipData::axisToString(piece2Flip));
    }

    addPiece(domElement, data.GetPiece(piece1_Id));
    addPiece(domElement, data.GetPiece(piece2_Id));

    AddToModeling(domElement);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief addPiece add piece to xml file.
 * @param domElement tag in xml tree.
 * @param piece piece.
 */
void UnionTool::addPiece(QDomElement &domElement, const VPiece &piece) const
{
    QDomElement element = doc->createElement(TagUnionPiece);

    // nodes
    PatternPieceTool::addNodes(doc, element, piece);
    //custom seam allowance
    PatternPieceTool::addCSARecords(doc, element, piece.getCustomSARecords());
    PatternPieceTool::addInternalPaths(doc, element, piece.getInternalPaths());
    PatternPieceTool::addAnchors(doc, element, piece.getAnchors());

    domElement.appendChild(element);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief AddToModeling add tool to xml tree.
 * @param domElement tag in xml tree.
 */
void UnionTool::AddToModeling(const QDomElement &domElement)
{
    const QString blockName = getBlockName(doc, piece1_Id, piece2_Id);
    SCASSERT(!blockName.isEmpty())

    QDomElement modeling = doc->getDraftBlockElement(blockName).firstChildElement(VAbstractPattern::TagModeling);
    if (!modeling.isNull())
    {
        modeling.appendChild(domElement);
    }
    else
    {
        qCCritical(vToolUnion, "Can't find tag %s.", qUtf8Printable(VAbstractPattern::TagModeling));
        return;
    }
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> UnionTool::GetReferenceObjects() const
{
    QVector<quint32> list;
    const QDomElement tool = doc->elementById(m_id, getTagName());
    if (tool.isNull())
    {
        return list;
    }

    const QStringList parts = QStringList() << VAbstractPattern::TagNodes    /*0*/
                                            << PatternPieceTool::TagCSA      /*1*/
                                            << PatternPieceTool::TagIPaths   /*2*/
                                            << PatternPieceTool::TagAnchors; /*3*/

    const QDomNodeList nodesList = tool.childNodes();
    for (qint32 i = 0; i < nodesList.size(); ++i)
    {
        const QDomElement element = nodesList.at(i).toElement();
        if (!element.isNull() && element.tagName() == UnionTool::TagUnionPiece)
        {
            const QDomNodeList pieceList = element.childNodes();
            for (qint32 j = 0; j < pieceList.size(); ++j)
            {
                const QDomElement element = pieceList.at(j).toElement();
                if (!element.isNull())
                {
                    switch (parts.indexOf(element.tagName()))
                    {
                        case 0://VAbstractPattern::TagNodes
                            list += ReferenceObjects(element, TagNode, AttrIdObject);
                            break;
                        case 1://PatternPieceTool::TagCSA
                        case 2://PatternPieceTool::TagIPaths
                            list += ReferenceObjects(element, PatternPieceTool::TagRecord,
                                                     VAbstractPattern::AttrPath);
                            break;
                        case 3://PatternPieceTool::TagAnchors
                        {
                            const QDomNodeList children = element.childNodes();
                            for (qint32 i = 0; i < children.size(); ++i)
                            {
                                const QDomElement record = children.at(i).toElement();
                                if (!record.isNull() && record.tagName() == PatternPieceTool::TagRecord)
                                {
                                    list.append(record.text().toUInt());
                                }
                            }
                            break;
                        }
                        default:
                            break;
                    }
                }
            }
        }
    }
    return list;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> UnionTool::ReferenceObjects(const QDomElement &root, const QString &tag,
                                                     const QString &attribute) const
{
    QVector<quint32> objects;

    const QDomNodeList list = root.childNodes();
    for (qint32 i = 0; i < list.size(); ++i)
    {
        const QDomElement element = list.at(i).toElement();
        if (!element.isNull() && element.tagName() == tag)
        {
            const quint32 id = doc->GetParametrUInt(element, attribute, NULL_ID_STR);
            if (id > NULL_ID)
            {
                objects.append(id);
            }
        }
    }

    return objects;
}
