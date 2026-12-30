//============================================================
//  @file   flip_piece_tool.cpp
//  @author slspencer
//  @date   28 December, 2026
//
//  @brief  Piece mode tool that makes a flipped copy of a pattern piece.
//
//  @copyright
//  This source code is part of the Seamly2D Project, a pattern making
//  CAD program for parametric apparel design.
//  Copyright (C) 2017 Seamly2D Project
//  <https://github.com/fashionfreedom/seamly2d> All Rights Reserved.
//
//  SPDX-License-Identifier: GPL-3.0-or-later
//  License text: https://www.gnu.org/licenses/gpl-3.0.html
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
//
//============================================================

#include "flip_piece_tool.h"

#include <QPolygonF>
#include <QSet>
#include <QSharedPointer>
#include <QtMath>

#include "../ifc/exception/vexception.h"
#include "../ifc/exception/vexceptionbadid.h"
#include "../vgeometry/varc.h"
#include "../vgeometry/vcubicbezier.h"
#include "../vgeometry/vcubicbezierpath.h"
#include "../vgeometry/vellipticalarc.h"
#include "../vgeometry/vgeometrydef.h"
#include "../vgeometry/vgobject.h"
#include "../vgeometry/vpointf.h"
#include "../vgeometry/vspline.h"
#include "../vgeometry/vsplinepath.h"
#include "../vpatterndb/vcontainer.h"
#include "../vpatterndb/vpiecepath.h"
#include "../vpatterndb/floatItemData/vgrainlinedata.h"
#include "../vpatterndb/floatItemData/vpatternlabeldata.h"
#include "../vpatterndb/floatItemData/vpiecelabeldata.h"

namespace
{
//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes a flipped copy of one geometric object.
// @param  object source object.
// @param  axis flip line.
// @return new object in modeling mode. The caller owns it. Throws VException for an unknown object type.
VGObject *flipObject(const QSharedPointer<VGObject> &object, const QLineF &axis)
{
    VGObject *result = nullptr;
    switch (object->getType())
    {
        case GOType::Point:
            result = new VPointF(object.staticCast<VPointF>()->Flip(axis));
            break;
        case GOType::Arc:
            result = new VArc(object.staticCast<VArc>()->Flip(axis));
            break;
        case GOType::EllipticalArc:
            result = new VEllipticalArc(object.staticCast<VEllipticalArc>()->Flip(axis));
            break;
        case GOType::Spline:
            result = new VSpline(object.staticCast<VSpline>()->Flip(axis));
            break;
        case GOType::CubicBezier:
            result = new VCubicBezier(object.staticCast<VCubicBezier>()->Flip(axis));
            break;
        case GOType::SplinePath:
            result = new VSplinePath(object.staticCast<VSplinePath>()->Flip(axis));
            break;
        case GOType::CubicBezierPath:
            result = new VCubicBezierPath(object.staticCast<VCubicBezierPath>()->Flip(axis));
            break;
        default:
            break;
    }

    if (result == nullptr)
    {
        VException error(QString("Flip piece can't flip object with id='%1'.").arg(object->id()));
        throw error;
    }

    result->setMode(Draw::Modeling);
    return result;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Collects the ids of the node objects of one path.
// @param  path piece path.
// @param  ids receives the node object ids.
void collectPathIds(const VPiecePath &path, QSet<quint32> &ids)
{
    for (int i = 0; i < path.nodeCount(); ++i)
    {
        ids.insert(path.at(i).GetId());
    }
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Collects the ids of all objects that a piece uses.
// @param  piece source piece.
// @param  data container with the piece paths.
// @return object ids of the main path, custom seam allowance paths, internal paths, and anchors.
QSet<quint32> collectObjectIds(const VPiece &piece, const VContainer *data)
{
    QSet<quint32> ids;
    collectPathIds(piece.GetPath(), ids);

    const QVector<CustomSARecord> records = piece.getCustomSARecords();
    for (int i = 0; i < records.size(); ++i)
    {
        collectPathIds(data->getPiecePath(records.at(i).path), ids);
    }

    const QVector<quint32> paths = piece.getInternalPaths();
    for (int i = 0; i < paths.size(); ++i)
    {
        collectPathIds(data->getPiecePath(paths.at(i)), ids);
    }

    const QVector<quint32> anchors = piece.getAnchors();
    for (int i = 0; i < anchors.size(); ++i)
    {
        ids.insert(anchors.at(i));
    }
    return ids;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Reverses a path. Each node swaps its before and after values.
// @param  path source path.
// @return reversed path with the same node ids.
VPiecePath reversePath(const VPiecePath &path)
{
    VPiecePath newPath(path);
    newPath.Clear();
    for (int i = path.nodeCount() - 1; i >= 0; --i)
    {
        const VPieceNode &node = path.at(i);
        newPath.Append(FlipPieceTool::flipNode(node, node.GetId()));
    }
    return newPath;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Reverses the custom seam allowance paths. The start and end points swap because the main path reverses.
// @param  records source records.
// @param  flippedData container that receives the reversed paths.
// @return new records.
QVector<CustomSARecord> reverseCustomSA(const QVector<CustomSARecord> &records, VContainer &flippedData)
{
    QVector<CustomSARecord> newRecords;
    for (int i = 0; i < records.size(); ++i)
    {
        CustomSARecord record = records.at(i);
        flippedData.UpdatePiecePath(record.path, reversePath(flippedData.getPiecePath(record.path)));
        record.startPoint = records.at(i).endPoint;
        record.endPoint = records.at(i).startPoint;
        newRecords.append(record);
    }
    return newRecords;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flips a label for the flipped copy. Pinned labels follow the flipped anchors.
// @param  label piece label or pattern label data.
// @param  pos label position on the copy, used when the label is not pinned.
// @param  reverse true for one flip; false for two flips.
void flipLabelData(VPatternLabelData &label, const QPointF &pos, bool reverse)
{
    const bool cornerPinned = label.topLeftAnchorPoint() != NULL_ID && label.bottomRightAnchorPoint() != NULL_ID;
    if (!cornerPinned && label.centerAnchorPoint() == NULL_ID)
    {
        label.SetPos(pos);
    }
    if (reverse)
    {
        label.SetRotation(FlipPieceTool::flipRotation(label.getRotation(), 0));
    }
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flips the grainline for the flipped copy. A pinned grainline follows the flipped anchors.
// @param  grainline grainline data.
// @param  pos grainline start point on the copy, used when the grainline is not pinned.
// @param  flip flip settings.
void flipGrainlineData(VGrainlineData &grainline, const QPointF &pos, const PieceFlipData &flip)
{
    if (grainline.centerAnchorPoint() == NULL_ID
        && (grainline.topAnchorPoint() == NULL_ID || grainline.bottomAnchorPoint() == NULL_ID))
    {
        grainline.SetPos(pos);
    }
    if (flip.hasHorizontal())
    {
        grainline.setRotation(FlipPieceTool::flipRotation(grainline.getRotation(), 180));
    }
    if (flip.hasVertical())
    {
        grainline.setRotation(FlipPieceTool::flipRotation(grainline.getRotation(), 0));
    }
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
// @brief  Finds the bounding rectangle of the main path. Its edges hold the flip lines.
// @param  piece source piece.
// @param  data container with variables.
// @return bounding rectangle of the main path points.
QRectF FlipPieceTool::pieceRect(const VPiece &piece, const VContainer *data)
{
    return QPolygonF(piece.mainPathPoints(data)).boundingRect();
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Finds the flip lines of the piece bounding rectangle. A horizontal flip uses the right edge, so the copy
//         is to the right. A vertical flip uses the bottom edge, so the copy is down.
// @param  rect bounding rectangle of the source main path.
// @param  flip flip settings.
// @return the right edge line for a horizontal flip, then the bottom edge line for a vertical flip.
QVector<QLineF> FlipPieceTool::flipAxes(const QRectF &rect, const PieceFlipData &flip)
{
    QVector<QLineF> axes;
    if (flip.hasHorizontal())
    {
        axes.append(QLineF(rect.right(), 0, rect.right(), 100));
    }
    if (flip.hasVertical())
    {
        axes.append(QLineF(0, rect.bottom(), 100, rect.bottom()));
    }
    return axes;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes the transform that maps the piece to its flipped copy. It exists only in memory.
// @param  rect bounding rectangle of the source main path.
// @param  flip flip settings.
// @return flip across the right edge, the bottom edge, or both; identity if no axis is set.
QTransform FlipPieceTool::flipTransform(const QRectF &rect, const PieceFlipData &flip)
{
    qreal scaleX = 1;
    qreal scaleY = 1;
    qreal dx = 0;
    qreal dy = 0;

    if (flip.hasHorizontal())
    {
        scaleX = -1;
        dx = 2 * rect.right();
    }
    if (flip.hasVertical())
    {
        scaleY = -1;
        dy = 2 * rect.bottom();
    }
    return QTransform(scaleX, 0, 0, scaleY, dx, dy);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Tells if the flip reverses the direction of the main path.
// @param  flip flip settings.
// @return true for exactly one flip. Two flips keep the direction.
bool FlipPieceTool::reversesPath(const PieceFlipData &flip)
{
    return flip.axis == FlipAxis::Horizontal || flip.axis == FlipAxis::Vertical;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes a main path node for a reversed path order.
// @param  node source node.
// @param  newId id of the node object.
// @return node that swaps the before and after values of the source node.
VPieceNode FlipPieceTool::flipNode(const VPieceNode &node, quint32 newId)
{
    VPieceNode newNode(node);
    newNode.SetId(newId);

    if (node.GetTypeTool() != Tool::NodePoint)
    {
        newNode.SetReverse(!node.GetReverse());
    }

    newNode.setBeforeSAFormula(node.GetFormulaSAAfter());
    newNode.setAfterSAFormula(node.GetFormulaSABefore());

    switch (node.foldLineEnd())
    {
        case FoldLineEnd::Begin:
            newNode.setFoldLineEnd(FoldLineEnd::End);
            break;
        case FoldLineEnd::End:
            newNode.setFoldLineEnd(FoldLineEnd::Begin);
            break;
        default:
            break;
    }

    switch (node.GetAngleType())
    {
        case PieceNodeAngle::ByFirstEdgeSymmetry:
            newNode.SetAngleType(PieceNodeAngle::BySecondEdgeSymmetry);
            break;
        case PieceNodeAngle::BySecondEdgeSymmetry:
            newNode.SetAngleType(PieceNodeAngle::ByFirstEdgeSymmetry);
            break;
        case PieceNodeAngle::ByFirstEdgeRightAngle:
            newNode.SetAngleType(PieceNodeAngle::BySecondEdgeRightAngle);
            break;
        case PieceNodeAngle::BySecondEdgeRightAngle:
            newNode.SetAngleType(PieceNodeAngle::ByFirstEdgeRightAngle);
            break;
        default:
            break;
    }

    newNode.setNotchAngle(-node.getNotchAngle());
    return newNode;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flips a rotation angle.
// @param  rotation angle in degrees, as a number or a formula. An empty string means 0.
// @param  offset 0 flips across a horizontal line; 180 flips across a vertical line.
// @return offset minus the angle. A number result is in the range [0, 360).
QString FlipPieceTool::flipRotation(const QString &rotation, qreal offset)
{
    QString result;
    const QString text = rotation.trimmed();
    bool isNumber = false;
    qreal value = text.toDouble(&isNumber);
    if (text.isEmpty())
    {
        isNumber = true;
        value = 0;
    }

    if (isNumber)
    {
        qreal angle = std::fmod(offset - value, 360.0);
        if (angle < 0)
        {
            angle += 360.0;
        }
        result = QString::number(angle);
    }
    else if (qFuzzyIsNull(offset))
    {
        result = QString("-(%1)").arg(text);
    }
    else
    {
        result = QString("%1-(%2)").arg(offset).arg(text);
    }
    return result;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Moves a label to its flipped place. The text stays readable, so only the label box moves.
// @param  transform flip transform.
// @param  reverse true for one flip; false for two flips.
// @param  size label size in pixels.
// @param  pos label top-left corner; receives the new top-left corner.
// @param  angle label angle in degrees, counterclockwise; receives the new angle.
void FlipPieceTool::flipLabel(const QTransform &transform, bool reverse, const QSizeF &size, QPointF &pos,
                                qreal &angle)
{
    const QPointF half(size.width() / 2.0, size.height() / 2.0);
    const QPointF center = pos + QTransform().rotate(-angle).map(half);
    if (reverse)
    {
        angle = -angle;
    }
    pos = transform.map(center) - QTransform().rotate(-angle).map(half);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Moves a grainline to its flipped place.
// @param  transform flip transform.
// @param  length grainline length in pixels.
// @param  pos grainline start point; receives the new start point.
// @param  angle grainline angle in degrees, counterclockwise; receives the new angle.
void FlipPieceTool::flipGrainline(const QTransform &transform, qreal length, QPointF &pos, qreal &angle)
{
    QLineF line = QLineF::fromPolar(length, angle);
    line.translate(pos);
    const QLineF flippedLine(transform.map(line.p1()), transform.map(line.p2()));
    pos = flippedLine.p1();
    angle = flippedLine.angle();
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes the flipped copy of a piece, for layout, export, and union.
// @param  piece source piece with flip settings.
// @param  data container with the source objects.
// @param  flippedData receives a copy of data. Each object that the piece uses is replaced with its flipped object
//         under the same id. The source container does not change.
// @return flipped copy that uses the objects in flippedData. Throws VException for an object that can't flip.
VPiece FlipPieceTool::flippedPiece(const VPiece &piece, const VContainer *data, VContainer &flippedData)
{
    const PieceFlipData flip = piece.getFlip();
    const QVector<QLineF> axes = flipAxes(pieceRect(piece, data), flip);
    const bool reverse = reversesPath(flip);

    flippedData = *data;
    // Copies share the objects and the piece path table, so replace pointers and separate the table.
    flippedData.separatePiecePaths();
    const QSet<quint32> ids = collectObjectIds(piece, data);
    for (auto it = ids.constBegin(); it != ids.constEnd(); ++it)
    {
        QSharedPointer<VGObject> object = data->GetGObject(*it);
        for (int i = 0; i < axes.size(); ++i)
        {
            object = QSharedPointer<VGObject>(flipObject(object, axes.at(i)));
        }
        flippedData.replaceGObject(*it, object);
    }

    VPiece newPiece(piece);
    if (reverse)
    {
        newPiece.SetPath(reversePath(piece.GetPath()));
        newPiece.SetCustomSARecords(reverseCustomSA(piece.getCustomSARecords(), flippedData));
    }

    flipLabelData(newPiece.GetPatternPieceData(), flip.pieceLabelPos, reverse);
    flipLabelData(newPiece.GetPatternInfo(), flip.patternLabelPos, reverse);
    flipGrainlineData(newPiece.GetGrainlineGeometry(), flip.grainlinePos, flip);

    newPiece.SetName(tr("%1 flipped").arg(piece.GetName()));
    newPiece.SetMx(flip.mx);
    newPiece.SetMy(flip.my);
    newPiece.setFlip(PieceFlipData());
    return newPiece;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flip Piece: makes the flipped copy of a union input. Union reads the copy from flippedData and writes its
//         new objects into its own container.
// @param  piece source piece; only its paths and anchors are used.
// @param  axis flip axis that the union stores.
// @param  data container with the source objects.
// @param  flippedData receives the flipped objects, as for flippedPiece().
// @return flipped copy with the same node ids.
VPiece FlipPieceTool::flippedInput(const VPiece &piece, FlipAxis axis, const VContainer *data,
                                   VContainer &flippedData)
{
    VPiece source(piece);
    PieceFlipData flip;
    flip.axis = axis;
    source.setFlip(flip);
    return flippedPiece(source, data, flippedData);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flip Piece: gives the main path of the flipped copy, so a dialog can find the edge index on the copy.
// @param  path main path of the source piece.
// @param  axis flip axis.
// @return the reversed path for one flip; the same path for both flips or no flip.
VPiecePath FlipPieceTool::flippedMainPath(const VPiecePath &path, FlipAxis axis)
{
    PieceFlipData flip;
    flip.axis = axis;
    return reversesPath(flip) ? reversePath(path) : path;
}
