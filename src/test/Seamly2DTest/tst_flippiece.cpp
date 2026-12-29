//============================================================
//  @file   tst_flippiece.cpp
//  @author slspencer
//  @date   28 December, 2026
//
//  @brief  Tests for the Flip Piece tool.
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

#include "tst_flippiece.h"

#include <QDomDocument>
#include <QFile>
#include <QLineF>
#include <QRectF>
#include <QTemporaryDir>
#include <QTransform>
#include <QtTest>

#include "../vtools/tools/flip_piece_tool.h"
#include "../vgeometry/varc.h"
#include "../vgeometry/vpointf.h"
#include "../vpatterndb/fold_line_graphic.h"
#include "../vpatterndb/vcontainer.h"
#include "../vpatterndb/vpiece.h"
#include "../vpatterndb/vpiecenode.h"
#include "../vpatterndb/vpiecepath.h"
#include "../ifc/exception/vexception.h"
#include "../ifc/xml/vdomdocument.h"
#include "../ifc/xml/vpatternconverter.h"

Q_DECLARE_METATYPE(FlipHorizontal)
Q_DECLARE_METATYPE(FlipVertical)

namespace
{
// @brief  Gives a small pattern with one piece (id 13) and an optional union tool.
// @param  version pattern format version.
// @param  pieceAttributes extra attributes of the piece element.
// @param  pieceChildren extra child elements of the piece, after the nodes element.
// @param  tool union tools element, or an empty string for no tool.
// @return pattern text.
QString makePattern(const QString &version, const QString &pieceAttributes = QString(),
                    const QString &pieceChildren = QString(), const QString &tool = QString())
{
    return QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<pattern><version>%1</version><unit>cm</unit><description/><notes/><patternLabel/><measurements/>"
        "<variables/><draftBlock name=\"Block 1\"><calculation>"
        "<point id=\"1\" mx=\"0\" my=\"0\" name=\"A\" type=\"single\" x=\"2\" y=\"2\"/>"
        "<point angle=\"270\" basePoint=\"1\" id=\"2\" length=\"20\" lineColor=\"black\" lineType=\"solidLine\" "
        "mx=\"0\" my=\"0\" name=\"A1\" type=\"endLine\"/>"
        "<point angle=\"0\" basePoint=\"1\" id=\"3\" length=\"15\" lineColor=\"black\" lineType=\"solidLine\" "
        "mx=\"0\" my=\"0\" name=\"A2\" type=\"endLine\"/>"
        "</calculation><modeling>"
        "<point id=\"7\" idObject=\"1\" inUse=\"true\" mx=\"0\" my=\"0\" type=\"modeling\"/>"
        "<point id=\"8\" idObject=\"2\" inUse=\"true\" mx=\"0\" my=\"0\" type=\"modeling\"/>"
        "<point id=\"9\" idObject=\"3\" inUse=\"true\" mx=\"0\" my=\"0\" type=\"modeling\"/>"
        "%4"
        "</modeling><pieces>"
        "<piece forbidFlipping=\"false\" id=\"13\" inLayout=\"true\" mx=\"0\" my=\"0\" name=\"Front\" "
        "seamAllowance=\"true\" version=\"2\" width=\"1\"%2><nodes>"
        "<node idObject=\"7\" type=\"NodePoint\"/>"
        "<node idObject=\"8\" type=\"NodePoint\"/>"
        "<node idObject=\"9\" type=\"NodePoint\"/>"
        "</nodes>%3</piece></pieces><groups/></draftBlock></pattern>\n")
        .arg(version, pieceAttributes, pieceChildren, tool);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Gives a union tools element that uses the flipped copy of piece 13.
// @return tools element text.
QString makeUnionTool()
{
    const QString nodes = QStringLiteral("<unionPiece><nodes>"
                                         "<node idObject=\"7\" type=\"NodePoint\"/>"
                                         "<node idObject=\"8\" type=\"NodePoint\"/>"
                                         "<node idObject=\"9\" type=\"NodePoint\"/>"
                                         "</nodes></unionPiece>");
    return QStringLiteral("<tools flipH1=\"left\" flipV1=\"up\" id=\"14\" indexD1=\"0\" indexD2=\"0\" "
                          "type=\"union\">%1%1<children/></tools>").arg(nodes);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Writes text to a file.
// @param  fileName file path.
// @param  text file text.
// @return true if the write succeeds.
bool writeFile(const QString &fileName, const QString &text)
{
    bool isWritten = false;
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly))
    {
        isWritten = file.write(text.toUtf8()) > 0;
        file.close();
    }
    return isWritten;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Makes flip settings.
// @param  horizontal horizontal side.
// @param  vertical vertical side.
// @return flip settings.
PieceFlipData makeFlip(FlipHorizontal horizontal, FlipVertical vertical)
{
    PieceFlipData flip;
    flip.horizontal = horizontal;
    flip.vertical = vertical;
    return flip;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Puts three points in a container and makes a piece that uses them.
// @param  data container that receives the points.
// @return piece with the point ids in path order.
VPiece makePiece(VContainer &data)
{
    VPiecePath path;
    path.Append(VPieceNode(data.AddGObject(new VPointF(0, 0, QStringLiteral("A"), 0, 0)), Tool::NodePoint));
    path.Append(VPieceNode(data.AddGObject(new VPointF(0, 20, QStringLiteral("B"), 0, 0)), Tool::NodePoint));
    path.Append(VPieceNode(data.AddGObject(new VPointF(15, 0, QStringLiteral("C"), 0, 0)), Tool::NodePoint));

    VPiece piece;
    piece.SetName(QStringLiteral("Front"));
    piece.SetPath(path);
    return piece;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
TST_FlipPiece::TST_FlipPiece(QObject *parent)
    : QObject(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FlipPiece::flipAxes_data() const
{
    QTest::addColumn<FlipHorizontal>("horizontal");
    QTest::addColumn<FlipVertical>("vertical");
    QTest::addColumn<int>("count");
    QTest::addColumn<qreal>("first");

    QTest::newRow("right") << FlipHorizontal::Right << FlipVertical::None << 1 << 110.0;
    QTest::newRow("left") << FlipHorizontal::Left << FlipVertical::None << 1 << 10.0;
    QTest::newRow("up") << FlipHorizontal::None << FlipVertical::Up << 1 << 20.0;
    QTest::newRow("down") << FlipHorizontal::None << FlipVertical::Down << 1 << 70.0;
    QTest::newRow("right and down") << FlipHorizontal::Right << FlipVertical::Down << 2 << 110.0;
    QTest::newRow("none") << FlipHorizontal::None << FlipVertical::None << 0 << 0.0;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that the flip lines are at the chosen edges of the bounding rectangle.
void TST_FlipPiece::flipAxes() const
{
    QFETCH(FlipHorizontal, horizontal);
    QFETCH(FlipVertical, vertical);
    QFETCH(int, count);
    QFETCH(qreal, first);

    const QVector<QLineF> axes = FlipPieceTool::flipAxes(QRectF(10, 20, 100, 50), makeFlip(horizontal, vertical));
    QCOMPARE(axes.size(), count);
    if (count > 0)
    {
        const QLineF axis = axes.first();
        const bool isVerticalLine = qFuzzyCompare(axis.p1().x(), axis.p2().x());
        QCOMPARE(isVerticalLine, horizontal != FlipHorizontal::None);
        QCOMPARE(isVerticalLine ? axis.p1().x() : axis.p1().y(), first);
    }
    if (count > 1)
    {
        QCOMPARE(axes.at(1).p1().y(), 70.0);
        QCOMPARE(axes.at(1).p2().y(), 70.0);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FlipPiece::flipTransform_data() const
{
    QTest::addColumn<FlipHorizontal>("horizontal");
    QTest::addColumn<FlipVertical>("vertical");
    QTest::addColumn<QPointF>("expected");

    // Rectangle (0, 0, 100, 50); source point (30, 10).
    QTest::newRow("right") << FlipHorizontal::Right << FlipVertical::None << QPointF(170, 10);
    QTest::newRow("left") << FlipHorizontal::Left << FlipVertical::None << QPointF(-30, 10);
    QTest::newRow("up") << FlipHorizontal::None << FlipVertical::Up << QPointF(30, -10);
    QTest::newRow("down") << FlipHorizontal::None << FlipVertical::Down << QPointF(30, 90);
    QTest::newRow("left and up") << FlipHorizontal::Left << FlipVertical::Up << QPointF(-30, -10);
    QTest::newRow("none") << FlipHorizontal::None << FlipVertical::None << QPointF(30, 10);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that the transform and the flip lines put a point at the same place.
void TST_FlipPiece::flipTransform() const
{
    QFETCH(FlipHorizontal, horizontal);
    QFETCH(FlipVertical, vertical);
    QFETCH(QPointF, expected);

    const QRectF rect(0, 0, 100, 50);
    const PieceFlipData flip = makeFlip(horizontal, vertical);
    const QPointF source(30, 10);
    QCOMPARE(FlipPieceTool::flipTransform(rect, flip).map(source), expected);

    QPointF byAxes = source;
    const QVector<QLineF> axes = FlipPieceTool::flipAxes(rect, flip);
    for (int i = 0; i < axes.size(); ++i)
    {
        byAxes = VPointF::FlipPF(axes.at(i), byAxes);
    }
    QCOMPARE(byAxes, expected);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that only one flip reverses the path direction.
void TST_FlipPiece::reversesPath() const
{
    QCOMPARE(FlipPieceTool::reversesPath(makeFlip(FlipHorizontal::Right, FlipVertical::None)), true);
    QCOMPARE(FlipPieceTool::reversesPath(makeFlip(FlipHorizontal::None, FlipVertical::Down)), true);
    QCOMPARE(FlipPieceTool::reversesPath(makeFlip(FlipHorizontal::Left, FlipVertical::Up)), false);
    QCOMPARE(FlipPieceTool::reversesPath(makeFlip(FlipHorizontal::None, FlipVertical::None)), false);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that a point flips to the other side of the axis.
void TST_FlipPiece::flipPointAcrossAxis() const
{
    const QRectF rect(0, 0, 100, 50);

    const QLineF right = FlipPieceTool::flipAxes(rect, makeFlip(FlipHorizontal::Right, FlipVertical::None)).first();
    const QPointF horizontal = VPointF::FlipPF(right, QPointF(30, 10));
    QCOMPARE(horizontal.x(), 170.0);
    QCOMPARE(horizontal.y(), 10.0);

    const QLineF down = FlipPieceTool::flipAxes(rect, makeFlip(FlipHorizontal::None, FlipVertical::Down)).first();
    const QPointF vertical = VPointF::FlipPF(down, QPointF(30, 10));
    QCOMPARE(vertical.x(), 30.0);
    QCOMPARE(vertical.y(), 90.0);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that a flipped arc has the flipped center and the same radius.
void TST_FlipPiece::flipArcKeepsRadius() const
{
    const VPointF center(30, 10, QStringLiteral("C"), 0, 0);
    const VArc arc(center, 20, 0, 90);
    const QRectF rect(0, 0, 100, 50);
    const VArc flipped = arc.Flip(FlipPieceTool::flipAxes(rect, makeFlip(FlipHorizontal::Right,
                                                                         FlipVertical::None)).first());

    QCOMPARE(flipped.GetCenter().x(), 170.0);
    QCOMPARE(flipped.GetCenter().y(), 10.0);
    QCOMPARE(flipped.GetRadius(), 20.0);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that a point node for a reversed path swaps its before and after values.
void TST_FlipPiece::flipNodeSwapsSides() const
{
    VPieceNode node(5, Tool::NodePoint, false);
    node.setBeforeSAFormula(QStringLiteral("1"));
    node.setAfterSAFormula(QStringLiteral("2"));
    node.setFoldLineEnd(FoldLineEnd::Begin);
    node.SetAngleType(PieceNodeAngle::ByFirstEdgeSymmetry);
    node.setNotchAngle(30);

    const VPieceNode flipped = FlipPieceTool::flipNode(node, 42);

    QCOMPARE(flipped.GetId(), 42u);
    QCOMPARE(flipped.GetFormulaSABefore(), QStringLiteral("2"));
    QCOMPARE(flipped.GetFormulaSAAfter(), QStringLiteral("1"));
    QCOMPARE(flipped.foldLineEnd(), FoldLineEnd::End);
    QCOMPARE(flipped.GetAngleType(), PieceNodeAngle::BySecondEdgeSymmetry);
    QCOMPARE(flipped.getNotchAngle(), -30.0);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that a curve node toggles its reverse flag and a point node does not.
void TST_FlipPiece::flipNodeTogglesCurveReverse() const
{
    const VPieceNode point(5, Tool::NodePoint, false);
    QCOMPARE(FlipPieceTool::flipNode(point, 6).GetReverse(), false);

    const VPieceNode curve(7, Tool::NodeSpline, false);
    const VPieceNode flipped = FlipPieceTool::flipNode(curve, 8);
    QCOMPARE(flipped.GetReverse(), true);
    QCOMPARE(flipped.GetTypeTool(), Tool::NodeSpline);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FlipPiece::flipRotation_data() const
{
    QTest::addColumn<QString>("rotation");
    QTest::addColumn<qreal>("offset");
    QTest::addColumn<QString>("expected");

    QTest::newRow("empty, across horizontal line") << QString() << 0.0 << QStringLiteral("0");
    QTest::newRow("number, across horizontal line") << QStringLiteral("30") << 0.0 << QStringLiteral("330");
    QTest::newRow("number, across vertical line") << QStringLiteral("30") << 180.0 << QStringLiteral("150");
    QTest::newRow("90, across vertical line") << QStringLiteral("90") << 180.0 << QStringLiteral("90");
    QTest::newRow("formula, across horizontal line") << QStringLiteral("a+1") << 0.0 << QStringLiteral("-(a+1)");
    QTest::newRow("formula, across vertical line") << QStringLiteral("a+1") << 180.0
                                                   << QStringLiteral("180-(a+1)");
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks the flipped rotation for numbers and formulas.
void TST_FlipPiece::flipRotation() const
{
    QFETCH(QString, rotation);
    QFETCH(qreal, offset);
    QFETCH(QString, expected);

    QCOMPARE(FlipPieceTool::flipRotation(rotation, offset), expected);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that a label box moves to its flipped place and its text is not flipped.
void TST_FlipPiece::flipLabelKeepsText() const
{
    const QRectF rect(0, 0, 100, 50);
    const QSizeF size(20, 10);

    // One flip: the center (20, 15) maps to (180, 15). The angle changes sign.
    const QTransform right = FlipPieceTool::flipTransform(rect, makeFlip(FlipHorizontal::Right, FlipVertical::None));
    QPointF pos(10, 10);
    qreal angle = 0;
    FlipPieceTool::flipLabel(right, true, size, pos, angle);
    QCOMPARE(pos, QPointF(170, 10));
    QCOMPARE(angle + 1, 1.0);

    angle = 30;
    FlipPieceTool::flipLabel(right, true, size, pos, angle);
    QCOMPARE(angle, -30.0);

    // Two flips: a 180 degree turn about the corner. The angle does not change.
    const QTransform both = FlipPieceTool::flipTransform(rect, makeFlip(FlipHorizontal::Right, FlipVertical::Down));
    pos = QPointF(10, 10);
    angle = 0;
    FlipPieceTool::flipLabel(both, false, size, pos, angle);
    QCOMPARE(pos, QPointF(170, 80));
    QCOMPARE(angle + 1, 1.0);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that both end points of a grainline flip.
void TST_FlipPiece::flipGrainline() const
{
    const QRectF rect(0, 0, 100, 50);
    const QTransform right = FlipPieceTool::flipTransform(rect, makeFlip(FlipHorizontal::Right, FlipVertical::None));

    QPointF pos(10, 10);
    qreal angle = 0;
    FlipPieceTool::flipGrainline(right, 20, pos, angle);
    QCOMPARE(pos, QPointF(190, 10));
    QCOMPARE(angle, 180.0);

    const QTransform down = FlipPieceTool::flipTransform(rect, makeFlip(FlipHorizontal::None, FlipVertical::Down));
    pos = QPointF(10, 10);
    angle = 90;
    FlipPieceTool::flipGrainline(down, 20, pos, angle);
    QCOMPARE(pos, QPointF(10, 90));
    QCOMPARE(angle, 270.0);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FlipPiece::foldLabelReadable_data() const
{
    QTest::addColumn<QLineF>("fold");
    QTest::addColumn<FlipHorizontal>("horizontal");
    QTest::addColumn<FlipVertical>("vertical");
    QTest::addColumn<QPointF>("center");

    // Square 400 x 400; arrow line 20 from the fold line, so the label center is 10 from it.
    const QLineF top(QPointF(0, 0), QPointF(400, 0));
    const QLineF left(QPointF(0, 400), QPointF(0, 0));
    QTest::newRow("top fold, right") << top << FlipHorizontal::Right << FlipVertical::None << QPointF(600, 10);
    QTest::newRow("top fold, down") << top << FlipHorizontal::None << FlipVertical::Down << QPointF(200, 790);
    QTest::newRow("top fold, left and up") << top << FlipHorizontal::Left << FlipVertical::Up << QPointF(-200, -10);
    QTest::newRow("left fold, right") << left << FlipHorizontal::Right << FlipVertical::None << QPointF(790, 200);
    QTest::newRow("left fold, up") << left << FlipHorizontal::None << FlipVertical::Up << QPointF(10, -200);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that the "Place on fold" label of the copy moves with the flip and its text stays readable.
void TST_FlipPiece::foldLabelReadable() const
{
    QFETCH(QLineF, fold);
    QFETCH(FlipHorizontal, horizontal);
    QFETCH(FlipVertical, vertical);
    QFETCH(QPointF, center);

    const QVector<QPointF> square{QPointF(0, 0), QPointF(200, 0), QPointF(400, 0), QPointF(400, 400),
                                  QPointF(0, 400)};
    const pattern_piece::FoldLineGraphic graphic(fold, square, 160, 20, 5, 6);
    QVERIFY(!graphic.isNull());

    const QTransform transform = FlipPieceTool::flipTransform(QRectF(0, 0, 400, 400), makeFlip(horizontal, vertical));
    const pattern_piece::FoldLineGraphic flippedGraphic = graphic.mapped(transform);
    QVERIFY(!flippedGraphic.isNull());
    QVERIFY2(QLineF(flippedGraphic.labelCenter(), center).length() < 0.01,
             qPrintable(QStringLiteral("(%1, %2)").arg(flippedGraphic.labelCenter().x())
                                                  .arg(flippedGraphic.labelCenter().y())));

    // Readable text: not flipped, and not upside down.
    QVERIFY(flippedGraphic.labelTransform(QSizeF(50, 10)).determinant() > 0);
    QVERIFY(flippedGraphic.labelAngle() > -91.0);
    QVERIFY(flippedGraphic.labelAngle() < 89.0);
    QCOMPARE(flippedGraphic.labelRoom(), graphic.labelRoom());
    QCOMPARE(flippedGraphic.labelLength(), graphic.labelLength());
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks a flipped copy with one flip: flipped points, reversed path, source unchanged.
void TST_FlipPiece::flippedPieceOneFlip() const
{
    const Unit unit = Unit::Cm;
    VContainer data(nullptr, &unit);
    VPiece piece = makePiece(data);
    PieceFlipData flip = makeFlip(FlipHorizontal::Right, FlipVertical::None);
    flip.mx = 5;
    flip.my = 6;
    piece.setFlip(flip);

    VContainer flippedData(data);
    const VPiece flipped = FlipPieceTool::flippedPiece(piece, &data, flippedData);

    const quint32 first = piece.GetPath().at(0).GetId();
    const quint32 last = piece.GetPath().at(2).GetId();

    // The bounding rectangle right edge is at x = 15, so point A (0, 0) maps to (30, 0).
    QCOMPARE(flippedData.GeometricObject<VPointF>(first)->toQPointF(), QPointF(30, 0));
    QCOMPARE(data.GeometricObject<VPointF>(first)->toQPointF(), QPointF(0, 0));

    QCOMPARE(flipped.GetPath().nodeCount(), 3);
    QCOMPARE(flipped.GetPath().at(0).GetId(), last);
    QCOMPARE(flipped.GetPath().at(2).GetId(), first);
    QCOMPARE(flipped.GetName(), QStringLiteral("Front flipped"));
    QCOMPARE(flipped.GetMx(), 5.0);
    QCOMPARE(flipped.GetMy(), 6.0);
    QVERIFY(!flipped.isFlipped());
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks a flipped copy with two flips: the path order does not change.
void TST_FlipPiece::flippedPieceTwoFlips() const
{
    const Unit unit = Unit::Cm;
    VContainer data(nullptr, &unit);
    VPiece piece = makePiece(data);
    piece.setFlip(makeFlip(FlipHorizontal::Left, FlipVertical::Up));

    VContainer flippedData(data);
    const VPiece flipped = FlipPieceTool::flippedPiece(piece, &data, flippedData);

    const quint32 second = piece.GetPath().at(1).GetId();
    QCOMPARE(flipped.GetPath().at(1).GetId(), second);

    // Left edge x = 0, top edge y = 0: point B (0, 20) maps to (0, -20).
    QCOMPARE(flippedData.GeometricObject<VPointF>(second)->toQPointF(), QPointF(0, -20));
    QCOMPARE(data.GeometricObject<VPointF>(second)->toQPointF(), QPointF(0, 20));
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that a flipped copy flips its internal paths and anchors. The source container does not change.
void TST_FlipPiece::flippedPieceInternalPathAndAnchor() const
{
    const Unit unit = Unit::Cm;
    VContainer data(nullptr, &unit);
    VPiece piece = makePiece(data);

    VPiecePath internalPath(PiecePathType::InternalPath);
    const quint32 first = data.AddGObject(new VPointF(5, 5, QStringLiteral("D"), 0, 0));
    const quint32 second = data.AddGObject(new VPointF(10, 5, QStringLiteral("E"), 0, 0));
    internalPath.Append(VPieceNode(first, Tool::NodePoint));
    internalPath.Append(VPieceNode(second, Tool::NodePoint));
    const quint32 pathId = data.AddPiecePath(internalPath);
    piece.SetInternalPaths(QVector<quint32>() << pathId);

    const quint32 anchor = data.AddGObject(new VPointF(3, 4, QStringLiteral("F"), 0, 0));
    piece.setAnchors(QVector<quint32>() << anchor);
    piece.setFlip(makeFlip(FlipHorizontal::Right, FlipVertical::None));

    VContainer flippedData(data);
    const VPiece flipped = FlipPieceTool::flippedPiece(piece, &data, flippedData);

    // The bounding rectangle right edge is at x = 15.
    QCOMPARE(flipped.getInternalPaths(), QVector<quint32>() << pathId);
    const VPiecePath flippedPath = flippedData.getPiecePath(pathId);
    QCOMPARE(flippedPath.nodeCount(), 2);
    QCOMPARE(flippedPath.at(0).GetId(), first);
    QCOMPARE(flippedData.GeometricObject<VPointF>(first)->toQPointF(), QPointF(25, 5));
    QCOMPARE(flippedData.GeometricObject<VPointF>(second)->toQPointF(), QPointF(20, 5));
    QCOMPARE(flipped.getAnchors(), QVector<quint32>() << anchor);
    QCOMPARE(flippedData.GeometricObject<VPointF>(anchor)->toQPointF(), QPointF(27, 4));

    QCOMPARE(data.GeometricObject<VPointF>(first)->toQPointF(), QPointF(5, 5));
    QCOMPARE(data.GeometricObject<VPointF>(anchor)->toQPointF(), QPointF(3, 4));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FlipPiece::flipSchema_data() const
{
    QTest::addColumn<QString>("attributes");
    QTest::addColumn<QString>("children");
    QTest::addColumn<QString>("tool");
    QTest::addColumn<bool>("valid");

    const QString positions = QStringLiteral("<data mx=\"1\" my=\"2\"/><patternInfo mx=\"3\" my=\"4\"/>"
                                             "<grainline mx=\"5\" my=\"6\"/>");
    QTest::newRow("right") << QStringLiteral(" flip=\"true\"")
                           << QStringLiteral("<flip horizontal=\"right\" mx=\"1\" my=\"1\">%1</flip>").arg(positions)
                           << QString() << true;
    QTest::newRow("down") << QStringLiteral(" flip=\"true\"")
                          << QStringLiteral("<flip vertical=\"down\" mx=\"0\" my=\"0\"/>") << QString() << true;
    QTest::newRow("left and up") << QStringLiteral(" flip=\"true\"")
                                 << QStringLiteral("<flip horizontal=\"left\" vertical=\"up\"/>")
                                 << QString() << true;
    QTest::newRow("flip off") << QStringLiteral(" flip=\"false\"") << QString() << QString() << true;
    QTest::newRow("unknown side") << QStringLiteral(" flip=\"true\"")
                                  << QStringLiteral("<flip horizontal=\"diagonal\"/>") << QString() << false;
    QTest::newRow("two flip elements") << QStringLiteral(" flip=\"true\"")
                                       << QStringLiteral("<flip horizontal=\"right\"/><flip vertical=\"up\"/>")
                                       << QString() << false;
    QTest::newRow("empty flip attribute") << QStringLiteral(" flip=\"\"") << QString() << QString() << false;
    QTest::newRow("union with flipped copy") << QStringLiteral(" flip=\"true\"")
                                             << QStringLiteral("<flip horizontal=\"left\" vertical=\"up\"/>")
                                             << makeUnionTool() << true;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that the current schema takes the flip element and attributes of a piece.
void TST_FlipPiece::flipSchema() const
{
    QFETCH(QString, attributes);
    QFETCH(QString, children);
    QFETCH(QString, tool);
    QFETCH(bool, valid);

    Q_INIT_RESOURCE(schema);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString fileName = dir.filePath(QStringLiteral("flip.sm2d"));
    QVERIFY(writeFile(fileName, makePattern(QStringLiteral("0.7.8"), attributes, children, tool)));

    bool isAccepted = true;
    try
    {
        VDomDocument::ValidateXML(VPatternConverter::CurrentSchema, fileName);
    }
    catch (const VException &)
    {
        isAccepted = false;
    }
    QCOMPARE(isAccepted, valid);
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Checks that the converter moves a 0.7.7 pattern to the current version.
void TST_FlipPiece::convertToCurrentVersion() const
{
    Q_INIT_RESOURCE(schema);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString fileName = dir.filePath(QStringLiteral("old.sm2d"));
    QVERIFY(writeFile(fileName, makePattern(QStringLiteral("0.7.7"))));

    QString version;
    try
    {
        // The converter owns the converted temp file, so read it while the converter exists.
        VPatternConverter converter(fileName);
        QFile file(converter.Convert());
        QDomDocument document;
        if (file.open(QIODevice::ReadOnly) && document.setContent(&file))
        {
            version = document.documentElement().firstChildElement(QStringLiteral("version")).text();
        }
    }
    catch (const VException &error)
    {
        QFAIL(qUtf8Printable(error.ErrorMessage()));
    }

    QCOMPARE(version, VPatternConverter::PatternMaxVerStr);
    QCOMPARE(VPatternConverter::PatternMaxVerStr, QStringLiteral("0.7.8"));
}
