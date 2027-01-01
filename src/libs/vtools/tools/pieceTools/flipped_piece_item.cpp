//============================================================
//  @file   flipped_piece_item.cpp
//  @author slspencer
//  @date   29 December, 2026
//
//  @brief  Scene item that shows the flipped copy of a pattern piece in Piece mode.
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

#include "flipped_piece_item.h"

#include <QFont>
#include <QGraphicsSceneContextMenuEvent>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSimpleTextItem>

#include "../vmisc/vabstractapplication.h"
#include "../vmisc/vcommonsettings.h"
#include "../vwidgets/global.h"
#include "../vwidgets/vgrainlineitem.h"
#include "../vwidgets/vtextgraphicsitem.h"
#include "../vpatterndb/fold_line_graphic.h"

//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes one node point of the flipped copy. It draws as a node point of a piece, with no name.
// @param  owner flipped copy that owns the point.
// @param  nodeId id of the node in the main path of the parent piece.
FlippedNodeItem::FlippedNodeItem(FlippedPieceItem *owner, quint32 nodeId)
    : VScenePoint(QColor(qApp->Settings()->getPointNameColor()), owner)
    , m_owner(owner)
    , m_nodeId(nodeId)
{
    setOnlyPoint(true);
    setCursor(Qt::ArrowCursor);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Sets the node that the point stands for.
// @param  nodeId id of the node in the main path of the parent piece.
void FlippedNodeItem::setNodeId(quint32 nodeId)
{
    m_nodeId = nodeId;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Accepts the press, so the release comes to this point and not to the copy.
void FlippedNodeItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    VScenePoint::mousePressEvent(event);
    event->accept();
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Chooses the node on a left click.
void FlippedNodeItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        m_owner->chooseNode(m_nodeId);
    }
    VScenePoint::mouseReleaseEvent(event);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes the item and its child items.
// @param  parent parent item; the copy is a top-level scene item, so it is normally nullptr.
FlippedPieceItem::FlippedPieceItem(QGraphicsItem *parent)
    : QObject()
    , QGraphicsPathItem(parent)
    , m_cutLine(new QGraphicsPathItem(this))
    , m_allowanceFill(new QGraphicsPathItem(this))
    , m_notches(new QGraphicsPathItem(this))
    , m_foldLine(new QGraphicsPathItem(this))
    , m_foldArrow(new QGraphicsPathItem(this))
    , m_foldArrowHeads(new QGraphicsPathItem(this))
    , m_foldLabel(new QGraphicsSimpleTextItem(this))
    , m_internalPaths()
    , m_nodes()
    , m_pieceId(NULL_ID)
    , m_pieceLabel(new VTextGraphicsItem(this))
    , m_patternLabel(new VTextGraphicsItem(this))
    , m_grainline(new VGrainlineItem(this))
    , m_rect()
    , m_shape()
    , m_pressPos()
{
    m_cutLine->setFlag(QGraphicsItem::ItemStacksBehindParent, true);
    m_allowanceFill->setPen(Qt::NoPen);
    m_foldArrowHeads->setPen(Qt::NoPen);
    m_foldLabel->setPen(Qt::NoPen);
    m_foldLabel->hide();
    m_pieceLabel->hide();
    m_patternLabel->hide();
    m_grainline->hide();
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setFlag(QGraphicsItem::ItemIsMovable, true);
    setAcceptHoverEvents(true);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Sets the flipped paths of the copy.
// @param  paths paths in the local coordinates of the copy.
void FlippedPieceItem::setPaths(const FlippedPiecePaths &paths)
{
    prepareGeometryChange();
    setPath(paths.seamLine);
    m_cutLine->setPath(paths.cutLine);
    m_allowanceFill->setPath(paths.allowanceFill);
    m_notches->setPath(paths.notches);
    m_foldLine->setPath(paths.foldLine);
    m_foldArrow->setPath(paths.foldArrow);
    m_foldArrowHeads->setPath(paths.foldArrowHeads);

    QPainterPath outline = paths.seamLine;
    outline.addPath(paths.cutLine);
    m_shape = outline;
    m_rect = outline.boundingRect();
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Sets the pens and brushes, so the copy draws like its parent.
// @param  pens pens and brushes of the parent.
void FlippedPieceItem::setPens(const FlippedPiecePens &pens)
{
    setPen(pens.seamLine);
    setBrush(pens.seamBrush);
    m_cutLine->setPen(pens.cutLine);
    m_cutLine->setZValue(-10);
    m_allowanceFill->setBrush(pens.allowanceBrush);
    m_notches->setPen(pens.notches);
    m_foldLine->setPen(pens.foldLine);
    m_foldArrow->setPen(pens.foldArrow);
    m_foldArrowHeads->setBrush(pens.foldArrowHeads);
    m_foldLabel->setBrush(pens.foldLabel);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Sets the "Place on fold" label of the copy. The text stays readable after the flip.
// @param  graphic fold line graphic, already mapped to the copy. A null graphic hides the label.
// @param  base label font family and style; the graphic sets the size.
void FlippedPieceItem::setFoldLabel(const pattern_piece::FoldLineGraphic &graphic, const QFont &base)
{
    if (!graphic.isNull())
    {
        m_foldLabel->setText(pattern_piece::FoldLineGraphic::labelText());
        m_foldLabel->setFont(graphic.labelFont(base));
        m_foldLabel->setTransform(graphic.labelTransform(m_foldLabel->boundingRect().size()));
    }
    m_foldLabel->setVisible(!graphic.isNull());
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Sets the flipped internal paths of the copy. Makes or deletes child items to match the count.
// @param  paths flipped internal paths in the local coordinates of the copy, in the order of the parent piece.
void FlippedPieceItem::setInternalPaths(const QVector<QPainterPath> &paths)
{
    while (m_internalPaths.size() < paths.size())
    {
        m_internalPaths.append(new QGraphicsPathItem(this));
    }
    while (m_internalPaths.size() > paths.size())
    {
        delete m_internalPaths.takeLast();
    }
    for (int i = 0; i < paths.size(); ++i)
    {
        m_internalPaths.at(i)->setPath(paths.at(i));
    }
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Sets the pens of the internal paths, so they draw like the internal paths of the parent.
// @param  pens pens in the order of setInternalPaths().
void FlippedPieceItem::setInternalPathPens(const QVector<QPen> &pens)
{
    const int count = qMin(pens.size(), m_internalPaths.size());
    for (int i = 0; i < count; ++i)
    {
        m_internalPaths.at(i)->setPen(pens.at(i));
    }
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Sets the parent piece id, which a click on the copy reports.
// @param  pieceId id of the parent piece.
void FlippedPieceItem::setPieceId(quint32 pieceId)
{
    m_pieceId = pieceId;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Sets the node points of the copy. Makes or deletes points to match the count.
// @param  nodes node id and flipped position, in the local coordinates of the copy, for each main path point.
void FlippedPieceItem::setNodes(const QVector<QPair<quint32, QPointF>> &nodes)
{
    while (m_nodes.size() < nodes.size())
    {
        m_nodes.append(new FlippedNodeItem(this, NULL_ID));
    }
    while (m_nodes.size() > nodes.size())
    {
        delete m_nodes.takeLast();
    }
    for (int i = 0; i < nodes.size(); ++i)
    {
        m_nodes.at(i)->setNodeId(nodes.at(i).first);
        m_nodes.at(i)->setPos(nodes.at(i).second);
    }
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Reports a click on a node point of the copy, as a click on a node point of a piece.
// @param  nodeId id of the node in the main path of the parent piece.
void FlippedPieceItem::chooseNode(quint32 nodeId)
{
    emit chosenTool(nodeId, SceneObject::Point);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Allows or blocks moving the copy. A locked parent piece locks the copy.
// @param  movable true allows moving.
void FlippedPieceItem::setMovable(bool movable)
{
    setFlag(QGraphicsItem::ItemIsMovable, movable);
}

//---------------------------------------------------------------------------------------------------------------------
VTextGraphicsItem *FlippedPieceItem::pieceLabel() const
{
    return m_pieceLabel;
}

//---------------------------------------------------------------------------------------------------------------------
VTextGraphicsItem *FlippedPieceItem::patternLabel() const
{
    return m_patternLabel;
}

//---------------------------------------------------------------------------------------------------------------------
VGrainlineItem *FlippedPieceItem::grainline() const
{
    return m_grainline;
}

//---------------------------------------------------------------------------------------------------------------------
QRectF FlippedPieceItem::boundingRect() const
{
    QRectF rect = m_rect;
    if (rect.isNull())
    {
        rect = QGraphicsPathItem::boundingRect();
    }
    return rect;
}

//---------------------------------------------------------------------------------------------------------------------
QPainterPath FlippedPieceItem::shape() const
{
    QPainterPath path = QGraphicsPathItem::shape();
    if (!m_shape.isEmpty())
    {
        path = itemShapeFromPath(m_shape, pen());
    }
    return path;
}

//---------------------------------------------------------------------------------------------------------------------
void FlippedPieceItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    m_pressPos = pos();
    // Flip Piece: a click chooses the copy, so tools such as Union can tell it from the parent piece.
    if (event->button() == Qt::LeftButton)
    {
        emit chosenTool(m_pieceId, SceneObject::FlippedPiece);
    }
    QGraphicsPathItem::mousePressEvent(event);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Reports a move of the copy, so the parent can save it.
void FlippedPieceItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    QGraphicsPathItem::mouseReleaseEvent(event);
    if (event->button() == Qt::LeftButton && pos() != m_pressPos)
    {
        emit itemMoved(pos());
    }
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Asks the parent to show the flip menu.
void FlippedPieceItem::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
    emit menuRequested(event->screenPos());
    event->accept();
}
