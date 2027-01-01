//============================================================
//  @file   flipped_piece_item.h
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

#ifndef FLIPPED_PIECE_ITEM_H
#define FLIPPED_PIECE_ITEM_H

#include <QBrush>
#include <QGraphicsPathItem>
#include <QObject>
#include <QPainterPath>
#include <QPair>
#include <QPen>
#include <QPoint>
#include <QPointF>
#include <QRectF>
#include <QVector>
#include <QtGlobal>

#include "../vmisc/def.h"
#include "../vwidgets/vscenepoint.h"

class QFont;
class QGraphicsSimpleTextItem;
class VGrainlineItem;
class VTextGraphicsItem;

namespace pattern_piece
{
class FoldLineGraphic;
}

// Paths of one piece, in the local coordinates of the piece item.
struct FlippedPiecePaths
{
    QPainterPath seamLine;
    QPainterPath cutLine;
    QPainterPath allowanceFill;
    QPainterPath notches;
    QPainterPath foldLine;
    QPainterPath foldArrow;
    QPainterPath foldArrowHeads;
};

// Pens and brushes of one piece, so the copy draws like its parent.
struct FlippedPiecePens
{
    QPen   seamLine;
    QBrush seamBrush;
    QPen   cutLine;
    QBrush allowanceBrush;
    QPen   notches;
    QPen   foldLine;
    QPen   foldArrow;
    QBrush foldArrowHeads;
    QBrush foldLabel;
};

class FlippedPieceItem;

/**
 * @brief The FlippedNodeItem class shows one main path point of the flipped copy. A click chooses the node, as a
 *        click on a node point of a piece does, so tools such as Union can use the copy.
 */
class FlippedNodeItem : public VScenePoint
{
public:
                            FlippedNodeItem(FlippedPieceItem *owner, quint32 nodeId);
    virtual                ~FlippedNodeItem() = default;

    void                    setNodeId(quint32 nodeId);

protected:
    virtual void            mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    virtual void            mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

private:
    Q_DISABLE_COPY(FlippedNodeItem)

    FlippedPieceItem       *m_owner;
    quint32                 m_nodeId;
};

/**
 * @brief The FlippedPieceItem class shows the flipped copy of a piece.
 *
 * The parent PatternPieceTool owns the item and gives it the flippedData paths. The copy can move, and its labels can
 * move, but its nodes can't change. All changes go back to the parent piece.
 */
class FlippedPieceItem : public QObject, public QGraphicsPathItem
{
    Q_OBJECT
public:
    explicit                FlippedPieceItem(QGraphicsItem *parent = nullptr);
    virtual                ~FlippedPieceItem() Q_DECL_EQ_DEFAULT;

    void                    setPaths(const FlippedPiecePaths &paths);
    void                    setPens(const FlippedPiecePens &pens);
    void                    setMovable(bool movable);
    void                    setFoldLabel(const pattern_piece::FoldLineGraphic &graphic, const QFont &base);
    void                    setInternalPaths(const QVector<QPainterPath> &paths);
    void                    setInternalPathPens(const QVector<QPen> &pens);
    void                    setPieceId(quint32 pieceId);
    void                    setNodes(const QVector<QPair<quint32, QPointF>> &nodes);
    void                    chooseNode(quint32 nodeId);

    VTextGraphicsItem      *pieceLabel() const;
    VTextGraphicsItem      *patternLabel() const;
    VGrainlineItem         *grainline() const;

    virtual int             type() const override {return Type;}
    enum                    {Type = UserType + static_cast<int>(Tool::FlipPiece)};

    virtual QRectF          boundingRect() const override;
    virtual QPainterPath    shape() const override;

signals:
    void                    itemMoved(const QPointF &pos);
    void                    menuRequested(const QPoint &screenPos);
    void                    chosenTool(quint32 id, SceneObject type);

protected:
    virtual void            mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    virtual void            mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;
    virtual void            contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;

private:
    Q_DISABLE_COPY(FlippedPieceItem)

    QGraphicsPathItem      *m_cutLine;
    QGraphicsPathItem      *m_allowanceFill;
    QGraphicsPathItem      *m_notches;
    QGraphicsPathItem      *m_foldLine;
    QGraphicsPathItem      *m_foldArrow;
    QGraphicsPathItem      *m_foldArrowHeads;
    QGraphicsSimpleTextItem *m_foldLabel;
    QVector<QGraphicsPathItem *> m_internalPaths;
    QVector<FlippedNodeItem *> m_nodes;
    quint32                 m_pieceId;
    VTextGraphicsItem      *m_pieceLabel;
    VTextGraphicsItem      *m_patternLabel;
    VGrainlineItem         *m_grainline;
    QRectF                  m_rect;
    QPainterPath            m_shape;
    QPointF                 m_pressPos;
};

#endif // FLIPPED_PIECE_ITEM_H
