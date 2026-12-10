//---------------------------------------------------------------------------------------------------------------------
//  @file   tst_piece.cpp
//  @date   9 1, 2016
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
//  @file   tst_vdetail.cpp
//  @author Roman Telezhynskyi <dismine(at)gmail.com>
//  @date   9 1, 2016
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

#include "tst_vpiece.h"
#include "../vpatterndb/vcontainer.h"
#include "../vpatterndb/vpiece.h"
#include "../vpatterndb/vpiecenode.h"
#include "../vpatterndb/vpiecepath.h"
#include "../vpatterndb/fold_line_graphic.h"
#include "../vpatterndb/floatItemData/vgrainlinedata.h"
#include "../vpatterndb/floatItemData/vpatternlabeldata.h"
#include "../vpatterndb/floatItemData/vpiecelabeldata.h"
#include "../vgeometry/vgobject.h"
#include "../vgeometry/vsplinepath.h"
#include "../ifc/xml/vabstractpattern.h"
#include "../ifc/xml/vpatternconverter.h"
#include "../ifc/exception/vexception.h"
#include "../vmisc/vabstractapplication.h"

#include <QtTest>
#include <QDomDocument>
#include <QFile>
#include <QTemporaryDir>
#include <QFontMetricsF>
#include <QTransform>
#include <QtMath>

//---------------------------------------------------------------------------------------------------------------------
TST_VPiece::TST_VPiece(QObject *parent)
    :AbstractTest(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::ClearLoop()
{
    // Input data taken from real case
    // See file <root>/src/app/share/collection/jacketМ6_30-110.val
    // Check correct seam allowance
    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);
    qApp->Settings()->setDefaultNotchLength(.250);
    qApp->Settings()->setDefaultNotchWidth(.250);

    data->UpdateGObject(304, new VPointF(61.866708661417327, 446.92270866141735, "Ф1", 5.0000125984251973,
                                         9.9999874015748045));
    data->UpdateGObject(307, new VPointF(642.96276692900597, 581.21895343695326, "С1", 88.99993700787401,
                                         50.000125984251973));

    data->UpdateGObject(56, new VPointF(802.08718110236236, 850.6707401574804, "Г6", 20.733316535433072,
                                        18.132850393700789));
    data->UpdateGObject(57, new VPointF(690.47666217505162, 804.29700711628709, "З", -11.505637795275591,
                                        31.221543307086616));
    data->UpdateGObject(203, new VPointF(642.96276692900597, 581.21895343695326, "С1", 88.99993700787401,
                                         50.000125984251973));

    QVector<VFSplinePoint> points;

    {
        const QSharedPointer<VPointF> point = data->GeometricObject<VPointF>(203);
        VFSplinePoint p(*point.data(), 0.79455646129695412, 449.62747641208136, 1.6867283804609809, 269.62747641208136);
        points.append(p);
    }

    {
        const QSharedPointer<VPointF> point = data->GeometricObject<VPointF>(57);
        VFSplinePoint p(*point.data(), 0.4456850846354396, 120.24000000000034, 1.0255399999999999, 300.24000000000035);
        points.append(p);
    }

    {
        const QSharedPointer<VPointF> point = data->GeometricObject<VPointF>(56);
        VFSplinePoint p(*point.data(), 1.0085299999999999, 184.58891, 1, 4.5889100000000003);
        points.append(p);
    }

    data->UpdateGObject(308, new VSplinePath(points));

    data->UpdateGObject(309, new VPointF(799.45989815267649, 850.6707401574804, "Г8", -30.431206299212597,
                                         29.487155905511813));
    data->UpdateGObject(310, new VPointF(802.08718110236236, 1653.9337322834645, "Н5", 5.0000125984251973,
                                         9.9999874015748045));

    VPiece piece;
    piece.SetSeamAllowance(true);
    piece.SetSAWidth(7);
    piece.GetPath().Append(VPieceNode(304, Tool::NodePoint));
    piece.GetPath().Append(VPieceNode(307, Tool::NodePoint));
    piece.GetPath().Append(VPieceNode(308, Tool::NodeSplinePath));
    piece.GetPath().Append(VPieceNode(309, Tool::NodePoint));
    piece.GetPath().Append(VPieceNode(310, Tool::NodePoint));
    // Closed
    piece.GetPath()[0].setBeforeSAFormula("0");
    piece.GetPath()[piece.GetPath().nodeCount()-1].setAfterSAFormula("0");

    const QVector<QPointF> pointsEkv = piece.seamAllowancePoints(data.data());

    QVector<QPointF> origPoints;
    origPoints.append(QPointF(42.46405659601932, 415.2845470563871));
    origPoints.append(QPointF(669.4711112822802, 560.1912138528764));
    origPoints.append(QPointF(669.3860586912449, 594.8702688224456));
    origPoints.append(QPointF(669.8537241707239, 619.8499975627876));
    origPoints.append(QPointF(670.904422406071, 642.3178846003559));
    origPoints.append(QPointF(672.4760946214147, 662.4793325519112));
    origPoints.append(QPointF(674.5043075280212, 680.4882882996908));
    origPoints.append(QPointF(676.9236185537709, 696.5023899408525));
    origPoints.append(QPointF(679.6685049649096, 710.6850434378523));
    origPoints.append(QPointF(682.6751345782424, 723.2078546770477));
    origPoints.append(QPointF(685.8841825335202, 734.2530219317046));
    origPoints.append(QPointF(689.2446146317781, 744.0149891243127));
    origPoints.append(QPointF(692.7177992446996, 752.7004886151328));
    origPoints.append(QPointF(696.2448548679188, 760.4478278509594));
    origPoints.append(QPointF(701.8005387196029, 771.2301295961994));
    origPoints.append(QPointF(709.4908502689113, 784.4621360005407));
    origPoints.append(QPointF(713.2090350731621, 790.7616409320319));
    origPoints.append(QPointF(715.0121915355467, 793.763727920337));
    origPoints.append(QPointF(718.7808834775552, 799.1742815201673));
    origPoints.append(QPointF(722.5723522600899, 803.7317522627161));
    origPoints.append(QPointF(726.4900810611796, 807.6675956080389));
    origPoints.append(QPointF(730.558043384579, 811.0692054929614));
    origPoints.append(QPointF(734.8172463181712, 814.0137888810656));
    origPoints.append(QPointF(739.318992665584, 816.5616228424284));
    origPoints.append(QPointF(744.1159693320302, 818.7532201983325));
    origPoints.append(QPointF(749.2539447976853, 820.6109034502547));
    origPoints.append(QPointF(754.7662623591739, 822.1435546205067));
    origPoints.append(QPointF(760.6718473722125, 823.3525044481979));
    origPoints.append(QPointF(766.9761113390083, 824.236813134474));
    origPoints.append(QPointF(773.6735265709667, 824.7970381873482));
    origPoints.append(QPointF(780.6615727577812, 825.0343457026618));
    origPoints.append(QPointF(792.109995909239, 824.8480813766124));
    origPoints.append(QPointF(825.8211754072381, 821.4551806381257));
    origPoints.append(QPointF(828.6858753986579, 1697.305833468011));
    origPoints.append(QPointF(42.46405659601932, 415.2845470563871));

    // Begin comparison
    Comparison(pointsEkv, origPoints);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::Issue620()
{
    // See file <root>/src/app/share/collection/bugs/Issue_#620.vit
    // Check main path
    const Unit unit = Unit::Cm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    data->UpdateGObject(1, new VPointF(30, 39.999874015748034, "A", 5.0000125984251973, 9.9999874015748045));
    data->UpdateGObject(2, new VPointF(333.80102715408322, 37.242158125518621, "A1", 5.0000125984251973,
                                       9.9999874015748045));
    data->UpdateGObject(3, new VPointF(345.43524385831239, 572.57275904711241, "A2", 5.0000125984251973,
                                       9.9999874015748045));
    VPointF *p4 = new VPointF(-43.770684129917051, 567.84465074396087, "A3", 5.0000125984251973,
                              9.9999874015748045);
    data->UpdateGObject(4, p4);

    VPointF *p5 = new VPointF(101.73836126698214, 289.83563666815587, "A4", 5.0000125984251973, 9.9999874015748045);
    data->UpdateGObject(5, p5);
    data->UpdateGObject(6, new VPointF(34.070501467722302, 568.79027240459118, "A5", 5.0000125984251973,
                                       9.9999874015748045));

    QVector<VSplinePoint> points;

    {
        const QSharedPointer<VPointF> point = data->GeometricObject<VPointF>(6);
        VSplinePoint p(*point.data(), 239.37700000000001, "239.377", 419.37700000000001, "59.3765",
                       0, "0", 109.55943307086613, "2.89876");
        points.append(p);
    }

    {
        const QSharedPointer<VPointF> point = data->GeometricObject<VPointF>(5);
        VSplinePoint p(*point.data(), 273.97199999999998, "273.972", 453.97199999999998, "93.9724",
                       88.161637795275595, "2.33261", 56.135055118110238, "1.48524");
        points.append(p);
    }

    {
        const QSharedPointer<VPointF> point = data->GeometricObject<VPointF>(1);
        VSplinePoint p(*point.data(), 337.32600000000002, "337.326", 157.32599999999999, "157.326",
                       71.189669291338589, "1.88356", 50.093858267716534, "1.3254");
        points.append(p);
    }

    data->UpdateGObject(7, new VSplinePath(points));

    data->UpdateGObject(8, new VSpline(*p4, *p5, 59.932499999999997, "59.9325", 257.56999999999999,
                                       "257.57", 170.46425196850396, "4.5102", 150.6164409448819,
                                       "3.98506"));

    VPiece piece;
    piece.SetSeamAllowance(false);
    piece.SetSAWidth(7);
    piece.GetPath().Append(VPieceNode(1, Tool::NodePoint));
    piece.GetPath().Append(VPieceNode(2, Tool::NodePoint));
    piece.GetPath().Append(VPieceNode(3, Tool::NodePoint));
    piece.GetPath().Append(VPieceNode(4, Tool::NodePoint));
    piece.GetPath().Append(VPieceNode(8, Tool::NodeSpline));
    piece.GetPath().Append(VPieceNode(7, Tool::NodeSplinePath));

    const QVector<QPointF> pointsEkv = piece.mainPathPoints(data.data());

    QVector<QPointF> origPoints;

    origPoints.append(QPointF(30.0, 39.999874015748034));
    origPoints.append(QPointF(333.8010271540832, 37.24215812551862));
    origPoints.append(QPointF(345.4352438583124, 572.5727590471124));
    origPoints.append(QPointF(-43.77068412991705, 567.8446507439609));
    origPoints.append(QPointF(-35.87661251446703, 554.334665281764));
    origPoints.append(QPointF(-21.170117796937717, 530.280231438072));
    origPoints.append(QPointF(-7.679257977133303, 509.352260960953));
    origPoints.append(QPointF(4.687459520857305, 491.0705525945524));
    origPoints.append(QPointF(21.441835284502346, 467.3785713839818));
    origPoints.append(QPointF(40.52832726053379, 440.9303122452387));
    origPoints.append(QPointF(52.86115234049136, 422.54889846842264));
    origPoints.append(QPointF(60.404360001732, 410.06053639339046));
    origPoints.append(QPointF(67.46387337253645, 396.85702763809604));
    origPoints.append(QPointF(74.13118502881582, 382.4581709466849));
    origPoints.append(QPointF(80.49778754648119, 366.3837650633026));
    origPoints.append(QPointF(86.65517350144364, 348.15360873209477));
    origPoints.append(QPointF(92.69483546961428, 327.287500697207));
    origPoints.append(QPointF(98.70826602690417, 303.30523970278495));
    origPoints.append(QPointF(101.73836126698214, 289.83563666815587));
    origPoints.append(QPointF(100.33414592841483, 265.38578532087524));
    origPoints.append(QPointF(96.68026149584162, 212.73003048920282));
    origPoints.append(QPointF(93.50326130663731, 183.65468712210458));
    origPoints.append(QPointF(90.71558574640727, 163.99193793167092));
    origPoints.append(QPointF(87.25149211813451, 144.48122290748523));
    origPoints.append(QPointF(83.01539723892088, 125.48779016127345));
    origPoints.append(QPointF(77.91171792586823, 107.37688780476151));
    origPoints.append(QPointF(73.4247676790375, 94.64014475361638));
    origPoints.append(QPointF(70.13263046316489, 86.58901147237839));
    origPoints.append(QPointF(66.56983159845231, 78.96396285141125));
    origPoints.append(QPointF(62.72442318703749, 71.81065490468066));
    origPoints.append(QPointF(58.58445733105817, 65.17474364615236));
    origPoints.append(QPointF(54.13798613265208, 59.10188508979212));
    origPoints.append(QPointF(49.373061693956934, 53.63773524956568));
    origPoints.append(QPointF(44.277736117110486, 48.827950139438784));
    origPoints.append(QPointF(38.84006150425045, 44.71818577337716));
    origPoints.append(QPointF(33.04808995751456, 41.35409816534657));

    // Begin comparison
    Comparison(pointsEkv, origPoints);
}

//---------------------------------------------------------------------------------------------------------------------
namespace
{
/// Seam allowance width of the test square, in millimeters.
const qreal square_sa_width = 10;

/// @brief Returns a square piece with seam allowance: A1 (0, 0), A2 (200, 0), A3 (400, 0), A4 (400, 400), A5 (0, 400).
VPiece squarePiece(VContainer* data)
{
    data->UpdateGObject(1, new VPointF(0, 0, "A1", 0, 0));
    data->UpdateGObject(2, new VPointF(200, 0, "A2", 0, 0));
    data->UpdateGObject(3, new VPointF(400, 0, "A3", 0, 0));
    data->UpdateGObject(4, new VPointF(400, 400, "A4", 0, 0));
    data->UpdateGObject(5, new VPointF(0, 400, "A5", 0, 0));

    VPiece piece;
    piece.SetSeamAllowance(true);
    piece.SetSAWidth(square_sa_width);
    for (quint32 id = 1; id <= 5; ++id)
    {
        piece.GetPath().Append(VPieceNode(id, Tool::NodePoint));
    }

    // Labels and grainline are hidden; they need no pattern document.
    piece.GetPatternPieceData().SetVisible(false);
    piece.GetPatternInfo().SetVisible(false);
    piece.GetGrainlineGeometry().SetVisible(false);
    return piece;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns true when two point lists match point by point within 0.01.
bool samePoints(const QVector<QPointF>& actual, const QVector<QPointF>& expected)
{
    bool same = actual.size() == expected.size();
    for (int i = 0; same && i < actual.size(); ++i)
    {
        same = QLineF(actual.at(i), expected.at(i)).length() < 0.01;
    }
    return same;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns a point list as text for a failure message.
QString pointsText(const QVector<QPointF>& points)
{
    QStringList parts;
    for (const QPointF& point : points)
    {
        parts.append(QStringLiteral("(%1, %2)").arg(point.x()).arg(point.y()));
    }
    return parts.join(QLatin1Char(' '));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the fold line mark of a main path node.
/// @param fold_nodes main path indexes of the marked nodes: begin, end, then begin and end again.
/// @param index main path index of the node.
FoldLineEnd foldLineEndAt(const QVector<int>& fold_nodes, int index)
{
    const int position = fold_nodes.indexOf(index);
    if (position < 0)
    {
        return FoldLineEnd::None;
    }
    return position % 2 == 0 ? FoldLineEnd::Begin : FoldLineEnd::End;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the squarePiece() square with fold line marks.
/// @param fold_nodes main path indexes of the marked nodes: begin, end, then begin and end again.
VPiece squareFoldPiece(VContainer* data, const QVector<int>& fold_nodes)
{
    VPiece piece = squarePiece(data);
    QVector<VPieceNode> nodes = piece.GetPath().getNodes();
    for (int i = 0; i < nodes.size(); ++i)
    {
        nodes[i].setFoldLineEnd(foldLineEndAt(fold_nodes, i));
    }
    piece.GetPath().setNodes(nodes);
    return piece;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineEndStrings_data() const
{
    QTest::addColumn<FoldLineEnd>("end");
    QTest::addColumn<QString>("text");

    QTest::newRow("none")  << FoldLineEnd::None << QString();
    QTest::newRow("begin") << FoldLineEnd::Begin << QStringLiteral("begin");
    QTest::newRow("end")   << FoldLineEnd::End << QStringLiteral("end");
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks the pattern file values of the fold line marks, both ways.
void TST_VPiece::FoldLineEndStrings() const
{
    QFETCH(FoldLineEnd, end);
    QFETCH(QString, text);

    QCOMPARE(foldLineEndToString(end), text);
    QCOMPARE(stringToFoldLineEnd(text), end);

    // An unknown value marks nothing.
    QCOMPARE(stringToFoldLineEnd(QStringLiteral("true")), FoldLineEnd::None);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineNodeIndexes_data() const
{
    QTest::addColumn<QVector<int>>("fold_nodes");
    QTest::addColumn<QVector<int>>("excluded_nodes");
    QTest::addColumn<int>("curve_node");
    QTest::addColumn<QVector<int>>("expected");

    // Square A1 (0, 0), A2 (200, 0), A3 (400, 0), A4 (400, 400), A5 (0, 400), clockwise on screen. fold_nodes: begin,
    // end, then begin and end again. The fold line runs clockwise, in path direction, from begin to end.
    QTest::newRow("no fold line")      << QVector<int>() << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("begin only")        << QVector<int>{1} << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("neighbours")        << QVector<int>{2, 3} << QVector<int>() << -1 << QVector<int>{2, 3};
    QTest::newRow("end before begin")  << QVector<int>{3, 2} << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("closing segment")   << QVector<int>{4, 0} << QVector<int>() << -1 << QVector<int>{4, 0};
    QTest::newRow("closing, swapped")  << QVector<int>{0, 4} << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("point between")     << QVector<int>{0, 2} << QVector<int>() << -1 << QVector<int>{0, 1, 2};
    QTest::newRow("corner between")    << QVector<int>{1, 3} << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("two begins")        << QVector<int>{1, 2, 3} << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("two of each")       << QVector<int>{0, 1, 2, 3} << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("end excluded")      << QVector<int>{1, 2} << QVector<int>{2} << -1 << QVector<int>();
    QTest::newRow("across excluded")   << QVector<int>{1, 3} << QVector<int>{2} << -1 << QVector<int>{1, 3};
    QTest::newRow("curve end")         << QVector<int>{1, 2} << QVector<int>() << 2 << QVector<int>();
    QTest::newRow("curve between")     << QVector<int>{0, 2} << QVector<int>() << 1 << QVector<int>();
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that a begin point and an end point with only points on the line between them, clockwise, make a
/// fold line.
void TST_VPiece::FoldLineNodeIndexes() const
{
    QFETCH(QVector<int>, fold_nodes);
    QFETCH(QVector<int>, excluded_nodes);
    QFETCH(int, curve_node);
    QFETCH(QVector<int>, expected);

    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    squarePiece(data.data());

    QVector<VPieceNode> nodes;
    for (int i = 0; i < 5; ++i)
    {
        VPieceNode node(static_cast<quint32>(i + 1), i == curve_node ? Tool::NodeSpline : Tool::NodePoint);
        node.setFoldLineEnd(foldLineEndAt(fold_nodes, i));
        node.SetExcluded(excluded_nodes.contains(i));
        nodes.append(node);
    }

    QCOMPARE(VPiece::foldLineNodeIndexes(nodes, data.data()), expected);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::CurveBetweenFoldLineEnds_data() const
{
    QTest::addColumn<QVector<int>>("fold_nodes");
    QTest::addColumn<QVector<int>>("excluded_nodes");
    QTest::addColumn<QVector<int>>("curve_nodes");
    QTest::addColumn<bool>("expected");

    // Five nodes in a ring, 0 to 4, in clockwise path direction. fold_nodes: begin, end.
    QTest::newRow("no fold line")       << QVector<int>() << QVector<int>() << QVector<int>{1, 3} << false;
    QTest::newRow("one node")           << QVector<int>{0} << QVector<int>() << QVector<int>{1, 3} << false;
    QTest::newRow("two begins")         << QVector<int>{0, 2, 4} << QVector<int>() << QVector<int>{1, 3} << false;
    QTest::newRow("only points")        << QVector<int>{1, 3} << QVector<int>() << QVector<int>() << false;
    QTest::newRow("curve on the run")   << QVector<int>{0, 2} << QVector<int>() << QVector<int>{1} << true;
    QTest::newRow("curve off the run")  << QVector<int>{0, 2} << QVector<int>() << QVector<int>{3} << false;
    QTest::newRow("run past last node") << QVector<int>{3, 1} << QVector<int>() << QVector<int>{4} << true;
    QTest::newRow("curve before begin") << QVector<int>{3, 1} << QVector<int>() << QVector<int>{2} << false;
    QTest::newRow("curve excluded")     << QVector<int>{0, 2} << QVector<int>{1} << QVector<int>{1, 3} << false;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that a curve or arc on the clockwise run from the begin node to the end node is found.
void TST_VPiece::CurveBetweenFoldLineEnds() const
{
    QFETCH(QVector<int>, fold_nodes);
    QFETCH(QVector<int>, excluded_nodes);
    QFETCH(QVector<int>, curve_nodes);
    QFETCH(bool, expected);

    QVector<VPieceNode> nodes;
    for (int i = 0; i < 5; ++i)
    {
        VPieceNode node(static_cast<quint32>(i + 1), curve_nodes.contains(i) ? Tool::NodeSpline : Tool::NodePoint);
        node.setFoldLineEnd(foldLineEndAt(fold_nodes, i));
        node.SetExcluded(excluded_nodes.contains(i));
        nodes.append(node);
    }

    QCOMPARE(VPiece::isCurveBetweenFoldLineEnds(nodes), expected);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that the fold line sets its seam allowance widths to 0, and gives them back when it moves.
void TST_VPiece::FoldLineSetsSeamAllowanceToZero() const
{
    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    QVector<VPieceNode> nodes = squarePiece(data.data()).GetPath().getNodes();
    const QString zero = QStringLiteral("0");
    const QString user_width = QStringLiteral("5");
    nodes[1].setBeforeSAFormula(user_width);

    // Sets the marks: begin index, end index; -1 for none.
    const auto mark = [&nodes](int begin, int end)
    {
        for (int i = 0; i < nodes.size(); ++i)
        {
            nodes[i].setFoldLineEnd(i == begin ? FoldLineEnd::Begin : i == end ? FoldLineEnd::End : FoldLineEnd::None);
        }
    };

    // Before and after widths of each node.
    const auto widths = [&nodes]()
    {
        QStringList list;
        for (const VPieceNode& node : nodes)
        {
            list << node.GetFormulaSABefore() + QLatin1Char('|') + node.GetFormulaSAAfter();
        }
        return list;
    };
    const QString sa = currentSeamAllowance;

    // Fold line A1 to A3 through A2: A1 after, A2 both sides, A3 before.
    FoldLineSeamAllowance replaced;
    mark(0, 2);
    QVERIFY(VPiece::setFoldLineSeamAllowance(nodes, data.data(), replaced));
    QCOMPARE(widths(), QStringList({sa + "|0", "0|0", "0|" + sa, sa + "|" + sa, sa + "|" + sa}));

    // No change the second time.
    QVERIFY(!VPiece::setFoldLineSeamAllowance(nodes, data.data(), replaced));

    // End moves to A2: A2 after and A3 before get their widths back.
    mark(0, 1);
    QVERIFY(VPiece::setFoldLineSeamAllowance(nodes, data.data(), replaced));
    QCOMPARE(widths(), QStringList({sa + "|0", "0|" + sa, sa + "|" + sa, sa + "|" + sa, sa + "|" + sa}));

    // No fold line: A2 before gets the user width back.
    mark(-1, -1);
    QVERIFY(VPiece::setFoldLineSeamAllowance(nodes, data.data(), replaced));
    QCOMPARE(widths(), QStringList({sa + "|" + sa, user_width + "|" + sa, sa + "|" + sa, sa + "|" + sa,
                                    sa + "|" + sa}));
    QVERIFY(replaced.before.isEmpty() && replaced.after.isEmpty());

    // A saved fold line has 0 already. Without the fold line, the piece width comes back, not 0.
    mark(0, 1);
    nodes[0].setAfterSAFormula(zero);
    nodes[1].setBeforeSAFormula(zero);
    FoldLineSeamAllowance opened;
    QVERIFY(!VPiece::setFoldLineSeamAllowance(nodes, data.data(), opened));
    mark(-1, -1);
    QVERIFY(VPiece::setFoldLineSeamAllowance(nodes, data.data(), opened));
    QCOMPARE(nodes.at(0).GetFormulaSAAfter(), sa);
    QCOMPARE(nodes.at(1).GetFormulaSABefore(), sa);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that the cut line runs on the fold line and keeps its width elsewhere.
void TST_VPiece::FoldLineHasNoSeamAllowance() const
{
    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    // Fold line on the left edge, from A5 (0, 400) to A1 (0, 0): the closing segment.
    VPiece piece = squarePiece(data.data());
    QVector<VPieceNode> nodes = piece.GetPath().getNodes();
    nodes[4].setFoldLineEnd(FoldLineEnd::Begin);
    nodes[0].setFoldLineEnd(FoldLineEnd::End);
    piece.GetPath().setNodes(nodes);

    const QVector<QPointF> cut_line = piece.seamAllowancePoints(data.data());
    QVERIFY(!cut_line.isEmpty());

    qreal left = cut_line.first().x();
    qreal top = cut_line.first().y();
    for (const QPointF& point : cut_line)
    {
        left = qMin(left, point.x());
        top  = qMin(top, point.y());
    }
    QVERIFY2(qAbs(left) < 0.01, qPrintable(QString::number(left)));
    QVERIFY2(qAbs(top + ToPixel(square_sa_width, unit)) < 0.01, qPrintable(QString::number(top)));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that a point between the fold line ends gets no seam allowance.
void TST_VPiece::FoldLineThroughPointHasNoSeamAllowance() const
{
    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    // Fold line on the top edge, A1 (0, 0) to A3 (400, 0), through A2 (200, 0).
    const VPiece piece = squareFoldPiece(data.data(), QVector<int>{0, 2});
    QCOMPARE(piece.foldLine(data.data()), QLineF(QPointF(0, 0), QPointF(400, 0)));

    const QVector<QPointF> cut_line = piece.seamAllowancePoints(data.data());
    QVERIFY(!cut_line.isEmpty());

    qreal left = cut_line.first().x();
    qreal top = cut_line.first().y();
    for (const QPointF& point : cut_line)
    {
        left = qMin(left, point.x());
        top = qMin(top, point.y());
    }
    QVERIFY2(qAbs(top) < 0.01, qPrintable(QString::number(top)));
    QVERIFY2(qAbs(left + ToPixel(square_sa_width, unit)) < 0.01, qPrintable(QString::number(left)));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineRunsBeginToEnd_data() const
{
    QTest::addColumn<QVector<int>>("fold_nodes");
    QTest::addColumn<QLineF>("expected");

    // Square A1 (0, 0), A2 (200, 0), A3 (400, 0), A4 (400, 400), A5 (0, 400), clockwise. fold_nodes: begin, end.
    QTest::newRow("top edge")    << QVector<int>{0, 2} << QLineF(QPointF(0, 0), QPointF(400, 0));
    QTest::newRow("right edge")  << QVector<int>{2, 3} << QLineF(QPointF(400, 0), QPointF(400, 400));
    QTest::newRow("bottom edge") << QVector<int>{3, 4} << QLineF(QPointF(400, 400), QPointF(0, 400));
    QTest::newRow("left edge")   << QVector<int>{4, 0} << QLineF(QPointF(0, 400), QPointF(0, 0));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that the fold line runs clockwise from the begin node to the end node, with its graphic inside the
/// piece.
void TST_VPiece::FoldLineRunsBeginToEnd() const
{
    QFETCH(QVector<int>, fold_nodes);
    QFETCH(QLineF, expected);

    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    const VPiece piece = squareFoldPiece(data.data(), fold_nodes);
    QCOMPARE(piece.foldLine(data.data()), expected);

    const pattern_piece::FoldLineGraphic graphic = piece.foldLineGraphic(data.data());
    QVERIFY(!graphic.isNull());
    QCOMPARE(graphic.foldLine(), expected);
    const QPointF center = graphic.labelCenter();
    QVERIFY2(center.x() > 0 && center.x() < 400 && center.y() > 0 && center.y() < 400,
             qPrintable(pointsText(QVector<QPointF>{center})));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::SwappedFoldLineMarksMakeNoFoldLine_data() const
{
    QTest::addColumn<QVector<int>>("fold_nodes");

    // The clockwise run from begin to end goes the long way around the square, over its corners.
    QTest::newRow("top edge")   << QVector<int>{2, 0};
    QTest::newRow("right edge") << QVector<int>{3, 2};
    QTest::newRow("left edge")  << QVector<int>{0, 4};
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that begin and end marks against the clockwise path make no fold line, and the cut line stays closed.
void TST_VPiece::SwappedFoldLineMarksMakeNoFoldLine() const
{
    QFETCH(QVector<int>, fold_nodes);

    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    const VPiece piece = squareFoldPiece(data.data(), fold_nodes);
    QVERIFY(!piece.hasFoldLine(data.data()));
    QVERIFY(piece.foldLine(data.data()).isNull());
    QVERIFY(piece.foldLineGraphic(data.data()).isNull());

    const QVector<QPointF> cut_line = piece.seamAllowancePoints(data.data());
    const QVector<QPointF> plain_cut_line = squarePiece(data.data()).seamAllowancePoints(data.data());
    QVERIFY2(samePoints(cut_line, plain_cut_line), qPrintable(pointsText(cut_line)));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks the pattern file attribute foldLine on a main path node: begin, end, or none.
void TST_VPiece::FoldLineNodeAttributeIsRead() const
{
    QDomDocument doc;
    QDomElement nodes = doc.createElement(QStringLiteral("nodes"));

    QDomElement begin = doc.createElement(QStringLiteral("node"));
    begin.setAttribute(QStringLiteral("type"), VAbstractPattern::NodePoint);
    begin.setAttribute(QStringLiteral("idObject"), 7);
    begin.setAttribute(VAbstractPattern::AttrNodeFoldLine, QStringLiteral("begin"));
    nodes.appendChild(begin);

    QDomElement end = begin.cloneNode().toElement();
    end.setAttribute(VAbstractPattern::AttrNodeFoldLine, QStringLiteral("end"));
    nodes.appendChild(end);

    QDomElement plain = begin.cloneNode().toElement();
    plain.removeAttribute(VAbstractPattern::AttrNodeFoldLine);
    nodes.appendChild(plain);

    const VPiecePath path = VAbstractPattern::ParsePieceNodes(nodes);
    QCOMPARE(path.nodeCount(), 3);
    QCOMPARE(path.at(0).foldLineEnd(), FoldLineEnd::Begin);
    QCOMPARE(path.at(1).foldLineEnd(), FoldLineEnd::End);
    QCOMPARE(path.at(2).foldLineEnd(), FoldLineEnd::None);
    QVERIFY(path.at(0).isFoldLine());
    QVERIFY(path.at(1).isFoldLine());
    QVERIFY(!path.at(2).isFoldLine());
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineNodeAttributeSchema_data() const
{
    QTest::addColumn<QString>("begin");
    QTest::addColumn<QString>("end");
    QTest::addColumn<bool>("valid");

    QTest::newRow("begin and end") << QStringLiteral("begin") << QStringLiteral("end") << true;
    QTest::newRow("boolean")       << QStringLiteral("true") << QStringLiteral("true") << false;
    QTest::newRow("unknown")       << QStringLiteral("begin") << QStringLiteral("finish") << false;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that the current pattern schema takes "begin" and "end" for the node attribute foldLine, and
/// nothing else. The piece element foldLine holds all four formulas.
void TST_VPiece::FoldLineNodeAttributeSchema() const
{
    QFETCH(QString, begin);
    QFETCH(QString, end);
    QFETCH(bool, valid);

    Q_INIT_RESOURCE(schema);

    // Smallest pattern with a fold line: A, A1 and A2 on a vertical line, a curve from A4 to A3.
    const QString pattern = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<pattern><version>0.7.7</version><unit>cm</unit><description/><notes/><patternLabel/><measurements/>"
        "<variables/><draftBlock name=\"Block 1\"><calculation>"
        "<point id=\"1\" mx=\"0\" my=\"0\" name=\"A\" type=\"single\" x=\"2\" y=\"2\"/>"
        "<point angle=\"270\" basePoint=\"1\" id=\"2\" length=\"20\" lineColor=\"black\" lineType=\"solidLine\" "
        "mx=\"0\" my=\"0\" name=\"A1\" type=\"endLine\"/>"
        "<point angle=\"270\" basePoint=\"1\" id=\"3\" length=\"40\" lineColor=\"black\" lineType=\"solidLine\" "
        "mx=\"0\" my=\"0\" name=\"A2\" type=\"endLine\"/>"
        "<point angle=\"0\" basePoint=\"3\" id=\"4\" length=\"15\" lineColor=\"black\" lineType=\"solidLine\" "
        "mx=\"0\" my=\"0\" name=\"A3\" type=\"endLine\"/>"
        "<point angle=\"0\" basePoint=\"1\" id=\"5\" length=\"12\" lineColor=\"black\" lineType=\"solidLine\" "
        "mx=\"0\" my=\"0\" name=\"A4\" type=\"endLine\"/>"
        "<spline angle1=\"270\" angle2=\"90\" color=\"black\" id=\"6\" length1=\"10\" length2=\"10\" point1=\"5\" "
        "point4=\"4\" type=\"simpleInteractive\"/>"
        "</calculation><modeling>"
        "<point id=\"7\" idObject=\"1\" inUse=\"true\" mx=\"0\" my=\"0\" type=\"modeling\"/>"
        "<point id=\"8\" idObject=\"5\" inUse=\"true\" mx=\"0\" my=\"0\" type=\"modeling\"/>"
        "<spline id=\"9\" idObject=\"6\" inUse=\"true\" type=\"modelingSpline\"/>"
        "<point id=\"10\" idObject=\"4\" inUse=\"true\" mx=\"0\" my=\"0\" type=\"modeling\"/>"
        "<point id=\"11\" idObject=\"3\" inUse=\"true\" mx=\"0\" my=\"0\" type=\"modeling\"/>"
        "<point id=\"12\" idObject=\"2\" inUse=\"true\" mx=\"0\" my=\"0\" type=\"modeling\"/>"
        "</modeling><pieces>"
        "<piece forbidFlipping=\"false\" id=\"13\" inLayout=\"true\" mx=\"0\" my=\"0\" name=\"Front\" "
        "seamAllowance=\"true\" version=\"2\" width=\"1\">"
        "<foldLine arrowLength=\"0.5\" arrowWidth=\"0.5\" length=\"10\" width=\"2\"/><nodes>"
        "<node foldLine=\"%1\" idObject=\"7\" type=\"NodePoint\"/>"
        "<node idObject=\"8\" type=\"NodePoint\"/>"
        "<node idObject=\"9\" reverse=\"0\" type=\"NodeSpline\"/>"
        "<node idObject=\"10\" type=\"NodePoint\"/>"
        "<node foldLine=\"%2\" idObject=\"11\" type=\"NodePoint\"/>"
        "<node idObject=\"12\" type=\"NodePoint\"/>"
        "</nodes></piece></pieces><groups/></draftBlock></pattern>\n").arg(begin, end);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString file_name = dir.filePath(QStringLiteral("fold.sm2d"));
    QFile file(file_name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(pattern.toUtf8());
    file.close();

    bool accepted = true;
    try
    {
        VDomDocument::ValidateXML(VPatternConverter::CurrentSchema, file_name);
    }
    catch (const VException&)
    {
        accepted = false;
    }
    QCOMPARE(accepted, valid);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineOnCutLine_data() const
{
    QTest::addColumn<QVector<int>>("fold_nodes");
    QTest::addColumn<QLineF>("expected");

    // Square A1 (0, 0), A2 (200, 0), A3 (400, 0), A4 (400, 400), A5 (0, 400); seam allowance width w. The cut
    // line runs along the fold line and w past each fold line node.
    const qreal w = ToPixel(square_sa_width, Unit::Mm);
    QTest::newRow("left edge, closing segment") << QVector<int>{4, 0}
                                                << QLineF(QPointF(0, 400 + w), QPointF(0, -w));
    QTest::newRow("bottom edge")                << QVector<int>{3, 4}
                                                << QLineF(QPointF(400 + w, 400), QPointF(-w, 400));
    QTest::newRow("right edge")                 << QVector<int>{2, 3}
                                                << QLineF(QPointF(400, -w), QPointF(400, 400 + w));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that the fold line extends, in its own direction, to where the cut line meets it.
void TST_VPiece::FoldLineOnCutLine() const
{
    QFETCH(QVector<int>, fold_nodes);
    QFETCH(QLineF, expected);

    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    const VPiece piece = squareFoldPiece(data.data(), fold_nodes);
    const QLineF fold = piece.foldLine(data.data());
    const QLineF extended = VPiece::foldLineOnCutLine(piece.seamAllowancePoints(data.data()), fold);

    const QString text = QStringLiteral("(%1, %2) (%3, %4)").arg(extended.x1()).arg(extended.y1())
                                                             .arg(extended.x2()).arg(extended.y2());
    QVERIFY2(QLineF(extended.p1(), expected.p1()).length() < 0.01, qPrintable(text));
    QVERIFY2(QLineF(extended.p2(), expected.p2()).length() < 0.01, qPrintable(text));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that the fold line stays as it is without a cut line edge on it.
void TST_VPiece::FoldLineOnCutLineKeepsFoldLineWithoutRun() const
{
    const QLineF fold(QPointF(0, 400), QPointF(0, 0));
    QCOMPARE(VPiece::foldLineOnCutLine(QVector<QPointF>(), fold), fold);

    const QVector<QPointF> offset{QPointF(-10, -10), QPointF(410, -10), QPointF(410, 410), QPointF(-10, 410)};
    QCOMPARE(VPiece::foldLineOnCutLine(offset, fold), fold);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::CutLineOpensAtFoldLine_data() const
{
    QTest::addColumn<QVector<int>>("fold_nodes");

    QTest::newRow("left edge, closing segment") << QVector<int>{4, 0};
    QTest::newRow("bottom edge")                << QVector<int>{3, 4};
    QTest::newRow("right edge")                 << QVector<int>{2, 3};
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that the open cut line runs from the extended fold line end to its start, with no edge on it.
void TST_VPiece::CutLineOpensAtFoldLine() const
{
    QFETCH(QVector<int>, fold_nodes);

    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    const VPiece piece = squareFoldPiece(data.data(), fold_nodes);
    const QLineF fold = piece.foldLine(data.data());
    const QVector<QPointF> cut_line = piece.seamAllowancePoints(data.data());
    const QLineF extended = VPiece::foldLineOnCutLine(cut_line, fold);
    const QVector<QPointF> open = VPiece::openAtFoldLine(cut_line, fold);

    const QString text = pointsText(open);
    QVERIFY2(open.size() >= 4, qPrintable(text));
    QVERIFY2(QLineF(open.first(), extended.p2()).length() < 0.01, qPrintable(text));
    QVERIFY2(QLineF(open.last(), extended.p1()).length() < 0.01, qPrintable(text));
    for (int i = 0; i + 1 < open.size(); ++i)
    {
        const bool on_fold = VGObject::IsPointOnLineviaPDP(open.at(i), fold.p1(), fold.p2())
                             && VGObject::IsPointOnLineviaPDP(open.at(i + 1), fold.p1(), fold.p2());
        QVERIFY2(!on_fold, qPrintable(text));
    }
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that a line with no edge on the fold line stays closed, first point repeated at the end.
void TST_VPiece::OpenAtFoldLineKeepsLineWithoutRun() const
{
    const QLineF fold(QPointF(0, 400), QPointF(0, 0));
    const QVector<QPointF> offset{QPointF(-10, -10), QPointF(410, -10), QPointF(410, 410), QPointF(-10, 410)};
    const QVector<QPointF> closed = offset + QVector<QPointF>{offset.first()};

    QCOMPARE(VPiece::openAtFoldLine(offset, fold), closed);
    QCOMPARE(VPiece::openAtFoldLine(closed, fold), closed);
    QCOMPARE(VPiece::openAtFoldLine(closed, QLineF()), closed);
    QCOMPARE(VPiece::openAtFoldLine(QVector<QPointF>(), fold), QVector<QPointF>());
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that of two runs on the fold line only the longer one goes.
void TST_VPiece::OpenAtFoldLineRemovesLongestRun() const
{
    // Runs on the line x = 0: (0, 0) to (0, 100), and the longer (0, 200) to (0, 400).
    const QVector<QPointF> ring{QPointF(0, 0), QPointF(0, 100), QPointF(20, 150), QPointF(0, 200), QPointF(0, 400),
                                QPointF(100, 400), QPointF(100, 0), QPointF(0, 0)};
    const QVector<QPointF> expected{QPointF(0, 400), QPointF(100, 400), QPointF(100, 0), QPointF(0, 0),
                                    QPointF(0, 100), QPointF(20, 150), QPointF(0, 200)};

    QCOMPARE(VPiece::openAtFoldLine(ring, QLineF(QPointF(0, 0), QPointF(0, 400))), expected);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineGraphicPlacesArrowAndLabel_data() const
{
    QTest::addColumn<QLineF>("fold");
    QTest::addColumn<QVector<QPointF>>("outline");
    QTest::addColumn<QVector<QPointF>>("arrow_line");
    QTest::addColumn<QPointF>("label_center");
    QTest::addColumn<qreal>("label_angle");

    // Fold line 400 long; arrow line 160 long and 20 wide; arrow heads 5 long.
    const QVector<QPointF> square{QPointF(0, 0), QPointF(200, 0), QPointF(400, 0), QPointF(400, 400),
                                  QPointF(0, 400)};
    QTest::newRow("left edge, clockwise on screen")
        << QLineF(QPointF(0, 400), QPointF(0, 0)) << square
        << QVector<QPointF>{QPointF(5, 280), QPointF(20, 280), QPointF(20, 120), QPointF(5, 120)}
        << QPointF(10, 200) << qreal(-90);

    // A fold line against the outline direction keeps the graphic inside.
    QTest::newRow("left edge, against the outline")
        << QLineF(QPointF(0, 0), QPointF(0, 400)) << square
        << QVector<QPointF>{QPointF(5, 120), QPointF(20, 120), QPointF(20, 280), QPointF(5, 280)}
        << QPointF(10, 200) << qreal(-90);

    QTest::newRow("top edge, against the outline")
        << QLineF(QPointF(400, 0), QPointF(0, 0)) << square
        << QVector<QPointF>{QPointF(280, 5), QPointF(280, 20), QPointF(120, 20), QPointF(120, 5)}
        << QPointF(200, 10) << qreal(0);

    const QVector<QPointF> reversed{QPointF(0, 0), QPointF(0, 400), QPointF(400, 400), QPointF(400, 0),
                                    QPointF(200, 0)};
    QTest::newRow("left edge, counterclockwise on screen")
        << QLineF(QPointF(0, 0), QPointF(0, 400)) << reversed
        << QVector<QPointF>{QPointF(5, 120), QPointF(20, 120), QPointF(20, 280), QPointF(5, 280)}
        << QPointF(10, 200) << qreal(-90);

    QTest::newRow("top edge")
        << QLineF(QPointF(0, 0), QPointF(400, 0)) << square
        << QVector<QPointF>{QPointF(120, 5), QPointF(120, 20), QPointF(280, 20), QPointF(280, 5)}
        << QPointF(200, 10) << qreal(0);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks the arrow line inside the piece, its heads on the fold line, and the label between them.
void TST_VPiece::FoldLineGraphicPlacesArrowAndLabel() const
{
    QFETCH(QLineF, fold);
    QFETCH(QVector<QPointF>, outline);
    QFETCH(QVector<QPointF>, arrow_line);
    QFETCH(QPointF, label_center);
    QFETCH(qreal, label_angle);

    const pattern_piece::FoldLineGraphic graphic(fold, outline, 160, 20, 5, 6);
    QVERIFY(!graphic.isNull());
    QVERIFY2(samePoints(graphic.arrowLine(), arrow_line), qPrintable(pointsText(graphic.arrowLine())));
    QVERIFY(QLineF(graphic.labelCenter(), label_center).length() < 0.01);
    QCOMPARE(graphic.labelAngle(), label_angle);
    QCOMPARE(graphic.labelRoom(), qreal(20));
    QCOMPARE(graphic.labelLength(), qreal(160));

    // Each head tip touches the fold line, where its bend points.
    const QVector<QPointF> start_head = graphic.startArrowHead();
    const QVector<QPointF> end_head = graphic.endArrowHead();
    QCOMPARE(start_head.size(), 3);
    QCOMPARE(end_head.size(), 3);
    QVERIFY(VGObject::IsPointOnLineviaPDP(start_head.first(), fold.p1(), fold.p2()));
    QVERIFY(VGObject::IsPointOnLineviaPDP(end_head.first(), fold.p1(), fold.p2()));
    QVERIFY(QLineF(start_head.first(), arrow_line.first()).length() < 5.01);
    QVERIFY(QLineF(end_head.first(), arrow_line.last()).length() < 5.01);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that a null fold line, an outline without area, or a size that is not positive gives a null graphic.
void TST_VPiece::FoldLineGraphicNeedsFoldLineAndOutline() const
{
    const QVector<QPointF> square{QPointF(0, 0), QPointF(400, 0), QPointF(400, 400), QPointF(0, 400)};
    const QLineF fold(QPointF(0, 400), QPointF(0, 0));
    QVERIFY(pattern_piece::FoldLineGraphic().isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(QLineF(), square, 160, 20, 5, 6).isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(fold, square.mid(0, 2), 160, 20, 5, 6).isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(fold, square, 0, 20, 5, 6).isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(fold, square, 160, -1, 5, 6).isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(fold, square, 160, 20, 0, 6).isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(fold, square, 160, 20, 5, -1).isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(fold, square, 160, 20, 5, 6).arrowLine().size() == 4);

    // An arrow longer than the fold line keeps its tips on the fold line.
    QCOMPARE(pattern_piece::FoldLineGraphic(fold, square, 1000, 20, 5, 6).labelLength(), qreal(400));
}

//---------------------------------------------------------------------------------------------------------------------
namespace
{
/// @brief Returns the length of an arrow head, tip to the middle of its base.
/// @param head tip, then the two base corners.
qreal headLength(const QVector<QPointF>& head)
{
    return QLineF(head.at(0), (head.at(1) + head.at(2)) / 2).length();
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the width of an arrow head across its base.
/// @param head tip, then the two base corners.
qreal headWidth(const QVector<QPointF>& head)
{
    return QLineF(head.at(1), head.at(2)).length();
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineArrowHeadSize_data() const
{
    QTest::addColumn<qreal>("arrow_length");
    QTest::addColumn<qreal>("arrow_width");
    QTest::addColumn<qreal>("expected_length");
    QTest::addColumn<qreal>("expected_width");

    // Arrow line 20 wide.
    QTest::newRow("small heads")              << qreal(8) << qreal(6) << qreal(8) << qreal(6);
    QTest::newRow("wide heads")               << qreal(4) << qreal(12) << qreal(4) << qreal(12);
    QTest::newRow("longer than line width")   << qreal(30) << qreal(6) << qreal(20) << qreal(6);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that the arrow head length and width size both heads, and that the line width limits the length.
void TST_VPiece::FoldLineArrowHeadSize() const
{
    QFETCH(qreal, arrow_length);
    QFETCH(qreal, arrow_width);
    QFETCH(qreal, expected_length);
    QFETCH(qreal, expected_width);

    const QVector<QPointF> square{QPointF(0, 0), QPointF(400, 0), QPointF(400, 400), QPointF(0, 400)};
    const pattern_piece::FoldLineGraphic graphic(QLineF(QPointF(0, 400), QPointF(0, 0)), square, 160, 20,
                                                 arrow_length, arrow_width);
    QVERIFY(!graphic.isNull());

    for (const QVector<QPointF>& head : {graphic.startArrowHead(), graphic.endArrowHead()})
    {
        QVERIFY2(qAbs(headLength(head) - expected_length) < 0.01, qPrintable(pointsText(head)));
        QVERIFY2(qAbs(headWidth(head) - expected_width) < 0.01, qPrintable(pointsText(head)));
    }

    // The arrow line starts and ends at the head bases.
    const qreal start_gap = QLineF(graphic.arrowLine().first(), graphic.startArrowHead().first()).length();
    const qreal end_gap = QLineF(graphic.arrowLine().last(), graphic.endArrowHead().first()).length();
    QVERIFY(qAbs(start_gap - expected_length) < 0.01);
    QVERIFY(qAbs(end_gap - expected_length) < 0.01);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that a moved, turned or mirrored graphic keeps its label reading upright.
void TST_VPiece::FoldLineGraphicMapsUpright() const
{
    const QVector<QPointF> square{QPointF(0, 0), QPointF(200, 0), QPointF(400, 0), QPointF(400, 400),
                                  QPointF(0, 400)};
    const pattern_piece::FoldLineGraphic graphic(QLineF(QPointF(0, 400), QPointF(0, 0)), square, 160, 20, 5, 6);

    const pattern_piece::FoldLineGraphic moved = graphic.mapped(QTransform::fromTranslate(100, 50));
    QVERIFY(QLineF(moved.labelCenter(), QPointF(110, 250)).length() < 0.01);
    QCOMPARE(moved.labelAngle(), qreal(-90));
    QCOMPARE(moved.labelRoom(), graphic.labelRoom());

    QTransform turn;
    turn.rotate(90);
    const pattern_piece::FoldLineGraphic turned = graphic.mapped(turn);
    QVERIFY(qAbs(turned.labelAngle()) < 0.01);

    const pattern_piece::FoldLineGraphic mirrored = graphic.mapped(QTransform(-1, 0, 0, 1, 0, 0));
    QVERIFY(QLineF(mirrored.labelCenter(), QPointF(-10, 200)).length() < 0.01);
    QCOMPARE(mirrored.labelAngle(), qreal(-90));

    QVERIFY(pattern_piece::FoldLineGraphic().mapped(turn).isNull());
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that the line and arrow formulas size the graphic, and that empty formulas give the defaults.
void TST_VPiece::FoldLineGraphicUsesFormulas() const
{
    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    // Fold line on the left edge, 400 long.
    VPiece piece = squareFoldPiece(data.data(), QVector<int>{4, 0});
    piece.setFoldLineLength(QStringLiteral("25*2"));
    piece.setFoldLineWidth(QStringLiteral("5"));
    piece.setFoldLineArrowLength(QStringLiteral("2*2"));
    piece.setFoldLineArrowWidth(QStringLiteral("3"));

    pattern_piece::FoldLineGraphic graphic = piece.foldLineGraphic(data.data());
    QVERIFY(!graphic.isNull());
    QVERIFY(qAbs(graphic.labelLength() - ToPixel(50, unit)) < 0.01);
    QVERIFY(qAbs(graphic.labelRoom() - ToPixel(5, unit)) < 0.01);
    QVERIFY(qAbs(headLength(graphic.startArrowHead()) - ToPixel(4, unit)) < 0.01);
    QVERIFY(qAbs(headWidth(graphic.startArrowHead()) - ToPixel(3, unit)) < 0.01);

    // Defaults: 150 mm is longer than the fold line, so the arrow line spans the fold line. Heads are 5 mm.
    piece.setFoldLineLength(QString());
    piece.setFoldLineWidth(QString());
    piece.setFoldLineArrowLength(QString());
    piece.setFoldLineArrowWidth(QString());
    graphic = piece.foldLineGraphic(data.data());
    QVERIFY(qAbs(graphic.labelLength() - 400) < 0.01);
    QVERIFY(qAbs(graphic.labelRoom() - ToPixel(15, unit)) < 0.01);
    QVERIFY(qAbs(headLength(graphic.startArrowHead()) - ToPixel(5, unit)) < 0.01);
    QVERIFY(qAbs(headWidth(graphic.startArrowHead()) - ToPixel(5, unit)) < 0.01);

    // A formula that fails gives no graphic.
    piece.setFoldLineArrowWidth(QStringLiteral("1/0*"));
    QVERIFY(piece.foldLineGraphic(data.data()).isNull());
    piece.setFoldLineArrowWidth(QString());
    piece.setFoldLineWidth(QStringLiteral("1/0*"));
    QVERIFY(piece.foldLineGraphic(data.data()).isNull());
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineLabelReadsBottomToTop_data() const
{
    QTest::addColumn<QLineF>("line");
    QTest::addColumn<qreal>("expected");

    QTest::newRow("down")              << QLineF(0, 0, 0, 100) << qreal(-90);
    QTest::newRow("up")                << QLineF(0, 100, 0, 0) << qreal(-90);
    QTest::newRow("almost down")       << QLineF(0, 0, 1, 100) << qRadiansToDegrees(qAtan2(100, 1)) - 180;
    QTest::newRow("almost down, flip") << QLineF(0, 0, -1, 100) << qRadiansToDegrees(qAtan2(-100, 1));
    QTest::newRow("right")             << QLineF(0, 0, 100, 0) << qreal(0);
    QTest::newRow("left")              << QLineF(100, 0, 0, 0) << qreal(0);
    QTest::newRow("down right")        << QLineF(0, 0, 100, 100) << qreal(45);
    QTest::newRow("up left")           << QLineF(100, 100, 0, 0) << qreal(45);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that a label never reads upside down, and that it reads bottom to top on a vertical line.
void TST_VPiece::FoldLineLabelReadsBottomToTop() const
{
    QFETCH(QLineF, line);
    QFETCH(qreal, expected);

    const qreal angle = pattern_piece::FoldLineGraphic::uprightAngle(line);
    QVERIFY2(qAbs(angle - expected) < 0.001, qPrintable(QString::number(angle)));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks that a mirror moves the label and keeps it reading bottom to top on a vertical fold line.
void TST_VPiece::FlippedFoldLineLabelMovesOnly() const
{
    const QVector<QPointF> square{QPointF(0, 0), QPointF(200, 0), QPointF(400, 0), QPointF(400, 400),
                                  QPointF(0, 400)};

    // A fold line a little off vertical turns the other way after a mirror; its label still reads bottom to top.
    const pattern_piece::FoldLineGraphic graphic(QLineF(QPointF(0, 400), QPointF(2, 0)), square, 160, 20, 5, 6);
    const pattern_piece::FoldLineGraphic flipped = graphic.mapped(QTransform(-1, 0, 0, 1, 400, 0));

    QVERIFY(graphic.labelAngle() < -89 && graphic.labelAngle() > -91);
    QVERIFY(flipped.labelAngle() < -89 && flipped.labelAngle() > -91);
    const QPointF expected_center(400 - graphic.labelCenter().x(), graphic.labelCenter().y());
    QVERIFY(QLineF(flipped.labelCenter(), expected_center).length() < 0.01);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Checks the label font size and that the text box is centered on the label center.
void TST_VPiece::FoldLineLabelFitsRoom() const
{
    const QVector<QPointF> square{QPointF(0, 0), QPointF(200, 0), QPointF(400, 0), QPointF(400, 400),
                                  QPointF(0, 400)};
    const pattern_piece::FoldLineGraphic graphic(QLineF(QPointF(0, 400), QPointF(0, 0)), square, 160, 20, 5, 6);

    // Half the 20 room, and narrower than 80% of the 160 straight part.
    const QFont font = graphic.labelFont(QFont());
    QCOMPARE(font.pixelSize(), 10);
    QVERIFY(QFontMetricsF(font).horizontalAdvance(pattern_piece::FoldLineGraphic::labelText()) <= 128);

    const QSizeF text_size(40, 12);
    const QPointF box_center = graphic.labelTransform(text_size).map(QPointF(20, 6));
    QVERIFY(QLineF(box_center, graphic.labelCenter()).length() < 0.01);

    // The outlined text lies across the label center, inside the room between the fold line and the arrow line.
    const QRectF outline = graphic.labelPath(QFont()).boundingRect();
    QVERIFY(!outline.isEmpty());
    QVERIFY2(qAbs(outline.center().y() - graphic.labelCenter().y()) < 40,
             qPrintable(QString::number(outline.center().y())));
    QVERIFY2(outline.left() > 0 && outline.right() < 20, qPrintable(QString::number(outline.right())));
}
