//---------------------------------------------------------------------------------------------------------------------
//  @file   vlayoutpiece.h
//  @author Douglas S Caskey
//  @date   Dec 27, 2022
//
//  @copyright
//  Copyright (C) 2017 - 2026 Seamly, LLC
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

//---------------------------------------------------------------------------------------------------------------------
//  @file   vlayoutdetail.cpp
//  @author Roman Telezhynskyi <dismine(at)gmail.com>
//  @date   2 1, 2015
//
//  @brief
//  @copyright
//  This source code is part of the Valentina project, a pattern making
//  program, whose allow create and modeling patterns of clothing.
//  Copyright (C) 2016 Valentina project
//  <https://bitbucket.org/dismine/valentina> All Rights Reserved.
//
//  Valentina is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  Valentina is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with Valentina.  If not, see <http://www.gnu.org/licenses/>.
//---------------------------------------------------------------------------------------------------------------------

#ifndef VLAYOUTDETAIL_H
#define VLAYOUTDETAIL_H

#include <qcompilerdetection.h>
#include <QDate>
#include <QLineF>
#include <QTransform>
#include <QPointF>
#include <QRectF>
#include <QSharedDataPointer>
#include <QString>
#include <QTypeInfo>
#include <QVector>
#include <QtGlobal>

#include "../ifc/xml/vabstractpattern.h"
#include "../vpatterndb/floatItemData/vpatternlabeldata.h"
#include "../vpatterndb/floatItemData/vpiecelabeldata.h"
#include "../vpatterndb/vcontainer.h"
#include "vabstractpiece.h"

class VLayoutPieceData;
class VLayoutPiecePath;
class QGraphicsItem;
class QGraphicsPathItem;
class VTextManager;

namespace pattern_piece
{
class FoldLineGraphic;
}

class VLayoutPiece :public VAbstractPiece
{
    Q_DECLARE_TR_FUNCTIONS(VLayoutPiece)
public:
                              VLayoutPiece();
                              VLayoutPiece(const VLayoutPiece &detail);

    virtual                  ~VLayoutPiece() override;

    VLayoutPiece              &operator=(const VLayoutPiece &detail);

#ifdef Q_COMPILER_RVALUE_REFS
	VLayoutPiece                &operator=(VLayoutPiece &&detail) noexcept;
#endif

	  void                      Swap(VLayoutPiece &detail) noexcept;

    static VLayoutPiece       Create(const VPiece &piece, const VContainer *pattern);

    QVector<QPointF>          getContourPoints() const;
    void                      setMainPathPoints(const QVector<QPointF> &points, bool hideMainPath = false);

    QVector<QPointF>          getSeamAllowancePoints() const;
    void                      setSeamAllowancePoints(const QVector<QPointF> &points, bool seamAllowance = true,
                                                     bool seamAllowanceBuiltIn = false);

    QVector<QPointF>          getLayoutAllowancePoints() const;
    void                      SetLayoutAllowancePoints();

    QVector<QLineF>           getNotches() const;
    void                      setNotches(const QVector<QLineF> &notches);

    QVector<QVector<QPointF>> internalPathsForCut (bool cut) const;
    QVector<VLayoutPiecePath> getInternalPaths() const;
    void                      setInternalPaths(const QVector<VLayoutPiecePath> &internalPaths);

    QVector<VLayoutPiecePath> getCutoutPaths() const;
    void                      setCutoutPaths(const QVector<VLayoutPiecePath> &cutoutPaths);

    QPointF                   getPieceTextPosition() const;
    QStringList               getPieceText() const;
    void                      setPieceText(const QString &qsName, const VPieceLabelData& data,
                                           const QFont& font,  const VContainer *pattern);

    QPointF                   getPatternTextPosition() const;
    QStringList               getPatternText() const;
    void                      setPatternText(VAbstractPattern *pDoc, const VPatternLabelData& geom,
                                             const QFont& font, const VContainer *pattern);

    void                      setGrainline(const VGrainlineData& geom, const VContainer *pattern);
    QVector<QPointF>          getGrainline() const;

    void                      setFoldLine(const QLineF& fold_line, const pattern_piece::FoldLineGraphic& graphic);
    QLineF                    getFoldLine() const;
    QLineF                    getFoldLineOnCutLine() const;
    pattern_piece::FoldLineGraphic getFoldLineGraphic() const;

    QTransform                getTransform() const;
    void                      setTransform(const QTransform &transform);

    qreal                     getLayoutGap() const;
    void                      setLayoutGap(const qreal &value);

    bool                      isMirror() const;
    void                      setMirror (bool value);

    void                      Translate(qreal dx, qreal dy);
    void                      Rotate(const QPointF &originPoint, qreal degrees);
    void                      Mirror(const QLineF &edge);

    int                       pieceEdgesCount() const;
    int                       LayoutEdgesCount() const;

    QLineF                    pieceEdge(int i) const;
    QLineF                    LayoutEdge(int i) const;

    int                       pieceEdgeByPoint(const QPointF &p1) const;
    int                       LayoutEdgeByPoint(const QPointF &p1) const;

    QRectF                    pieceBoundingRect() const;
    QRectF                    LayoutBoundingRect() const;
    qreal                     Diagonal() const;

    bool                      isNull() const;
    qint64                    Square() const;

    QPainterPath              createMainPath() const;
    QPainterPath              createAllowancePath() const;
    QPainterPath              createNotchesPath() const;

    QPainterPath              LayoutAllowancePath() const;

    Q_REQUIRED_RESULT QGraphicsItem     *GetItem(bool textAsPaths) const;

private:
    QSharedDataPointer<VLayoutPieceData> d;

    QVector<QPointF>                     piecePath() const;

    Q_REQUIRED_RESULT QGraphicsPathItem *createMainItem() const;
    void                                 createAllowanceItem(QGraphicsItem *parent) const;
    void                                 createNotchesItem(QGraphicsItem *parent) const;
    Q_REQUIRED_RESULT QGraphicsPathItem *getMainPathItem() const;

    void                                 createInternalPathItem(int i, QGraphicsItem *parent) const;
    void                                 createCutoutPathItem(int i, QGraphicsItem *parent) const;
    void                                 createLabelItem(QGraphicsItem *parent, const QVector<QPointF> &labelShape,
                                                         const VTextManager &tm, bool textAsPaths) const;
    void                                 createGrainlineItem(QGraphicsItem *parent, bool textAsPaths) const;
    void                                 createFoldLineItem(QGraphicsItem* parent, bool text_as_paths) const;
    QPainterPath                         openAtFoldLine(const QVector<QPointF>& points) const;

    template <class T>
    QVector<T>                           Map(const QVector<T> &points) const;

    QLineF                               Edge(const QVector<QPointF> &path, int i) const;
    int                                  EdgeByPoint(const QVector<QPointF> &path, const QPointF &p1) const;
};

Q_DECLARE_TYPEINFO(VLayoutPiece, Q_MOVABLE_TYPE);

#endif // VLAYOUTDETAIL_H
