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
#include "../vpatterndb/FoldLineGraphic.h"
#include "../vpatterndb/floatItemData/vgrainlinedata.h"
#include "../vpatterndb/floatItemData/vpatternlabeldata.h"
#include "../vpatterndb/floatItemData/vpiecelabeldata.h"
#include "../vgeometry/vgobject.h"
#include "../vgeometry/vsplinepath.h"
#include "../ifc/xml/vabstractpattern.h"
#include "../ifc/xml/vpatternconverter.h"
#include "../ifc/exception/vexception.h"
#include "../vlayout/vlayoutpiece.h"
#include "../vmisc/vabstractapplication.h"

#include <QtTest>
#include <QDomDocument>
#include <QFile>
#include <QFontMetricsF>
#include <QTemporaryDir>
#include <QTransform>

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
/// Seam allowance width of the notch test square, in millimeters.
const qreal notchTestSAWidth = 10;

/**
 * @brief Square piece with one slit notch on its top edge.
 * @param builtIn the seam allowance is built into the main path.
 * @param afterWidth seam allowance formula after the notch node; empty keeps the piece width.
 */
VPiece squareSlitPiece(VContainer *data, bool builtIn, const QString &afterWidth)
{
    data->UpdateGObject(1, new VPointF(0, 0, "A1", 0, 0));
    data->UpdateGObject(2, new VPointF(200, 0, "A2", 0, 0));
    data->UpdateGObject(3, new VPointF(400, 0, "A3", 0, 0));
    data->UpdateGObject(4, new VPointF(400, 400, "A4", 0, 0));
    data->UpdateGObject(5, new VPointF(0, 400, "A5", 0, 0));

    VPieceNode notchNode(2, Tool::NodePoint);
    notchNode.setNotch(true);
    notchNode.setNotchType(NotchType::Slit);
    notchNode.setNotchSubType(NotchSubType::Straightforward);
    notchNode.setNotchLength(5);
    notchNode.setNotchWidth(5);
    notchNode.setNotchCount(1);
    notchNode.setShowNotch(true);
    notchNode.setShowSeamlineNotch(false);
    if (!afterWidth.isEmpty())
    {
        notchNode.setAfterSAFormula(afterWidth);
    }

    VPiece piece;
    piece.SetSeamAllowance(true);
    piece.SetSeamAllowanceBuiltIn(builtIn);
    piece.SetSAWidth(notchTestSAWidth);
    piece.GetPath().Append(VPieceNode(1, Tool::NodePoint));
    piece.GetPath().Append(notchNode);
    piece.GetPath().Append(VPieceNode(3, Tool::NodePoint));
    piece.GetPath().Append(VPieceNode(4, Tool::NodePoint));
    piece.GetPath().Append(VPieceNode(5, Tool::NodePoint));

    // Labels and grainline are not under test; hidden, they need no pattern document.
    piece.GetPatternPieceData().SetVisible(false);
    piece.GetPatternInfo().SetVisible(false);
    piece.GetGrainlineGeometry().SetVisible(false);
    return piece;
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief samePoints tells whether two point lists match point by point within 0.01.
 */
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
/**
 * @brief pointsText writes a point list for a failure message.
 */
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
/**
 * @brief squareFoldPiece is the square piece of squareSlitPiece() with a fold line on two of its main path nodes.
 * @param fold_nodes main path indexes of the two fold line nodes.
 */
VPiece squareFoldPiece(VContainer* data, const QVector<int>& fold_nodes)
{
    VPiece piece = squareSlitPiece(data, false, QString());
    QVector<VPieceNode> nodes = piece.GetPath().getNodes();
    for (int index : fold_nodes)
    {
        nodes[index].setFoldLine(true);
    }
    piece.GetPath().setNodes(nodes);
    return piece;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineNodeIndexes_data() const
{
    QTest::addColumn<QVector<int>>("foldNodes");
    QTest::addColumn<QVector<int>>("excludedNodes");
    QTest::addColumn<int>("curveNode");
    QTest::addColumn<QVector<int>>("expected");

    QTest::newRow("no fold line")    << QVector<int>() << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("one node")        << QVector<int>{1} << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("neighbours")      << QVector<int>{1, 2} << QVector<int>() << -1 << QVector<int>{1, 2};
    QTest::newRow("closing segment") << QVector<int>{0, 4} << QVector<int>() << -1 << QVector<int>{4, 0};
    QTest::newRow("not neighbours")  << QVector<int>{0, 2} << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("three nodes")     << QVector<int>{1, 2, 3} << QVector<int>() << -1 << QVector<int>();
    QTest::newRow("across excluded") << QVector<int>{1, 3} << QVector<int>{2} << -1 << QVector<int>{1, 3};
    QTest::newRow("curve node")      << QVector<int>{1, 2} << QVector<int>() << 2 << QVector<int>();
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FoldLineNodeIndexes checks that only two neighbouring point nodes make a fold line.
 */
void TST_VPiece::FoldLineNodeIndexes() const
{
    QFETCH(QVector<int>, foldNodes);
    QFETCH(QVector<int>, excludedNodes);
    QFETCH(int, curveNode);
    QFETCH(QVector<int>, expected);

    QVector<VPieceNode> nodes;
    for (int i = 0; i < 5; ++i)
    {
        VPieceNode node(static_cast<quint32>(i + 1), i == curveNode ? Tool::NodeSpline : Tool::NodePoint);
        node.setFoldLine(foldNodes.contains(i));
        node.SetExcluded(excludedNodes.contains(i));
        nodes.append(node);
    }

    QCOMPARE(VPiece::foldLineNodeIndexes(nodes), expected);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FoldLineHasNoSeamAllowance checks that the cut line runs on the fold line and keeps its width elsewhere.
 */
void TST_VPiece::FoldLineHasNoSeamAllowance() const
{
    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    // Fold line on the left edge, from A5 (0, 400) to A1 (0, 0): the closing segment.
    VPiece piece = squareSlitPiece(data.data(), false, QString());
    QVector<VPieceNode> nodes = piece.GetPath().getNodes();
    nodes[0].setFoldLine(true);
    nodes[4].setFoldLine(true);
    piece.GetPath().setNodes(nodes);

    const QVector<QPointF> cutline = piece.seamAllowancePoints(data.data());
    QVERIFY(!cutline.isEmpty());

    qreal left = cutline.first().x();
    qreal top  = cutline.first().y();
    for (const QPointF &point : cutline)
    {
        left = qMin(left, point.x());
        top  = qMin(top, point.y());
    }
    QVERIFY2(qAbs(left) < 0.01, qPrintable(QString::number(left)));
    QVERIFY2(qAbs(top + ToPixel(notchTestSAWidth, unit)) < 0.01, qPrintable(QString::number(top)));
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FoldLineNodeAttributeIsRead checks the pattern file attribute foldLine on a main path node.
 */
void TST_VPiece::FoldLineNodeAttributeIsRead() const
{
    QDomDocument doc;
    QDomElement nodes = doc.createElement(QStringLiteral("nodes"));

    QDomElement folded = doc.createElement(QStringLiteral("node"));
    folded.setAttribute(QStringLiteral("type"), VAbstractPattern::NodePoint);
    folded.setAttribute(QStringLiteral("idObject"), 7);
    folded.setAttribute(VAbstractPattern::AttrNodeFoldLine, QStringLiteral("true"));
    nodes.appendChild(folded);

    QDomElement plain = folded.cloneNode().toElement();
    plain.removeAttribute(VAbstractPattern::AttrNodeFoldLine);
    nodes.appendChild(plain);

    const VPiecePath path = VAbstractPattern::ParsePieceNodes(nodes);
    QCOMPARE(path.nodeCount(), 2);
    QVERIFY(path.at(0).isFoldLine());
    QVERIFY(!path.at(1).isFoldLine());
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::EndPathAtFoldLine_data() const
{
    QTest::addColumn<QVector<int>>("foldNodes");
    QTest::addColumn<QVector<int>>("excludedNodes");
    QTest::addColumn<int>("curveNode");
    QTest::addColumn<QVector<quint32>>("expected");

    QTest::newRow("no fold line")       << QVector<int>() << QVector<int>() << -1
                                        << QVector<quint32>{1, 2, 3, 4, 5};
    QTest::newRow("middle")             << QVector<int>{1, 2} << QVector<int>() << -1
                                        << QVector<quint32>{4, 5, 1, 2, 3};
    QTest::newRow("closing segment")    << QVector<int>{0, 4} << QVector<int>() << -1
                                        << QVector<quint32>{2, 3, 4, 5, 1};
    QTest::newRow("at the end")         << QVector<int>{3, 4} << QVector<int>() << -1
                                        << QVector<quint32>{1, 2, 3, 4, 5};
    QTest::newRow("across excluded")    << QVector<int>{1, 3} << QVector<int>{2} << -1
                                        << QVector<quint32>{5, 1, 2, 3, 4};
    QTest::newRow("excluded after end") << QVector<int>{1, 2} << QVector<int>{3} << -1
                                        << QVector<quint32>{4, 5, 1, 2, 3};
    QTest::newRow("curve node")         << QVector<int>{1, 2} << QVector<int>() << 2
                                        << QVector<quint32>{1, 2, 3, 4, 5};
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief EndPathAtFoldLine checks that a main path with a fold line is rotated to end with it, node order kept,
 * and that a path without a valid fold line stays as it is.
 */
void TST_VPiece::EndPathAtFoldLine() const
{
    QFETCH(QVector<int>, foldNodes);
    QFETCH(QVector<int>, excludedNodes);
    QFETCH(int, curveNode);
    QFETCH(QVector<quint32>, expected);

    QVector<VPieceNode> nodes;
    for (int i = 0; i < 5; ++i)
    {
        VPieceNode node(static_cast<quint32>(i + 1), i == curveNode ? Tool::NodeSpline : Tool::NodePoint);
        node.setFoldLine(foldNodes.contains(i));
        node.SetExcluded(excludedNodes.contains(i));
        nodes.append(node);
    }

    const QVector<VPieceNode> rotated = VPiece::endPathAtFoldLine(nodes);
    QVector<quint32> ids;
    for (const VPieceNode& node : rotated)
    {
        ids.append(node.GetId());
    }
    QCOMPARE(ids, expected);

    // A valid fold line keeps its direction and ends the path.
    const QVector<int> before = VPiece::foldLineNodeIndexes(nodes);
    const QVector<int> after = VPiece::foldLineNodeIndexes(rotated);
    QCOMPARE(after.isEmpty(), before.isEmpty());
    if (!after.isEmpty())
    {
        QCOMPARE(after.at(1), rotated.size() - 1);
        QCOMPARE(rotated.at(after.at(0)).GetId(), nodes.at(before.at(0)).GetId());
        QCOMPARE(rotated.at(after.at(1)).GetId(), nodes.at(before.at(1)).GetId());
    }
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FoldLineOnCutLine_data() const
{
    QTest::addColumn<QVector<int>>("foldNodes");
    QTest::addColumn<QLineF>("expected");

    // Square A1 (0, 0), A2 (200, 0), A3 (400, 0), A4 (400, 400), A5 (0, 400); seam allowance width w. The cut
    // line runs along the fold line and w past each fold line node.
    const qreal w = ToPixel(notchTestSAWidth, Unit::Mm);
    QTest::newRow("left edge, closing segment") << QVector<int>{0, 4}
                                                << QLineF(QPointF(0, 400 + w), QPointF(0, -w));
    QTest::newRow("bottom edge")                << QVector<int>{3, 4}
                                                << QLineF(QPointF(400 + w, 400), QPointF(-w, 400));
    QTest::newRow("right edge")                 << QVector<int>{2, 3}
                                                << QLineF(QPointF(400, -w), QPointF(400, 400 + w));
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FoldLineOnCutLine checks that the fold line extends, in its own direction, to where the cut line meets it.
 */
void TST_VPiece::FoldLineOnCutLine() const
{
    QFETCH(QVector<int>, foldNodes);
    QFETCH(QLineF, expected);

    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    const VPiece piece = squareFoldPiece(data.data(), foldNodes);
    const QLineF fold = piece.foldLine(data.data());
    const QLineF extended = VPiece::foldLineOnCutLine(piece.seamAllowancePoints(data.data()), fold);

    const QString text = QStringLiteral("(%1, %2) (%3, %4)").arg(extended.x1()).arg(extended.y1())
                                                             .arg(extended.x2()).arg(extended.y2());
    QVERIFY2(QLineF(extended.p1(), expected.p1()).length() < 0.01, qPrintable(text));
    QVERIFY2(QLineF(extended.p2(), expected.p2()).length() < 0.01, qPrintable(text));
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FoldLineOnCutLineKeepsFoldLineWithoutRun checks that the fold line stays as it is without a cut line, or
 * when no cut line edge lies on it.
 */
void TST_VPiece::FoldLineOnCutLineKeepsFoldLineWithoutRun() const
{
    const QLineF fold(QPointF(0, 400), QPointF(0, 0));
    QCOMPARE(VPiece::foldLineOnCutLine(QVector<QPointF>(), fold), fold);

    const QVector<QPointF> offset{QPointF(-10, -10), QPointF(410, -10), QPointF(410, 410), QPointF(-10, 410)};
    QCOMPARE(VPiece::foldLineOnCutLine(offset, fold), fold);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief CutLineEndsWithFoldLine checks that a main path that ends with its fold line gives a cut line that ends
 * with the extended fold line.
 */
void TST_VPiece::CutLineEndsWithFoldLine() const
{
    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    // Fold line on the right edge, A3 to A4; the rotated path is A5, A1, A2, A3, A4.
    VPiece piece = squareFoldPiece(data.data(), QVector<int>{2, 3});
    piece.GetPath().setNodes(VPiece::endPathAtFoldLine(piece.GetPath().getNodes()));
    QCOMPARE(piece.GetPath().getNodes().last().GetId(), quint32(4));

    QVector<QPointF> cut_line = piece.seamAllowancePoints(data.data());
    if (cut_line.size() > 1 && cut_line.first() == cut_line.last())
    {
        cut_line.removeLast();
    }
    QVERIFY(cut_line.size() >= 4);

    const QLineF extended = VPiece::foldLineOnCutLine(cut_line, piece.foldLine(data.data()));
    const QVector<QPointF> last_two{cut_line.at(cut_line.size() - 2), cut_line.last()};
    QVERIFY2(samePoints(last_two, QVector<QPointF>{extended.p1(), extended.p2()}), qPrintable(pointsText(cut_line)));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::CutLineOpensAtFoldLine_data() const
{
    QTest::addColumn<QVector<int>>("foldNodes");

    QTest::newRow("left edge, closing segment") << QVector<int>{0, 4};
    QTest::newRow("bottom edge")                << QVector<int>{3, 4};
    QTest::newRow("right edge")                 << QVector<int>{2, 3};
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief CutLineOpensAtFoldLine checks that the open cut line begins where the extended fold line ends and ends where
 * it begins, and that no cut line edge stays on the fold line.
 */
void TST_VPiece::CutLineOpensAtFoldLine() const
{
    QFETCH(QVector<int>, foldNodes);

    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    const VPiece piece = squareFoldPiece(data.data(), foldNodes);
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
/**
 * @brief OpenAtFoldLineKeepsLineWithoutRun checks that a line with no edge on the fold line stays closed and repeats
 * its first point at the end.
 */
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
/**
 * @brief OpenAtFoldLineRemovesLongestRun checks that of two runs on the fold line only the longer one goes.
 */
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
    QTest::addColumn<QVector<QPointF>>("arrowLine");
    QTest::addColumn<QPointF>("labelCenter");
    QTest::addColumn<qreal>("labelAngle");

    // Fold line 400 long: arrow line 200 long, bends 20, straight part 160, arrow heads 5 long.
    const QVector<QPointF> square{QPointF(0, 0), QPointF(200, 0), QPointF(400, 0), QPointF(400, 400),
                                  QPointF(0, 400)};
    QTest::newRow("left edge, clockwise on screen")
        << QLineF(QPointF(0, 400), QPointF(0, 0)) << square
        << QVector<QPointF>{QPointF(5, 280), QPointF(20, 280), QPointF(20, 120), QPointF(5, 120)}
        << QPointF(10, 200) << qreal(90);

    const QVector<QPointF> reversed{QPointF(0, 0), QPointF(0, 400), QPointF(400, 400), QPointF(400, 0),
                                    QPointF(200, 0)};
    QTest::newRow("left edge, counterclockwise on screen")
        << QLineF(QPointF(0, 0), QPointF(0, 400)) << reversed
        << QVector<QPointF>{QPointF(5, 120), QPointF(20, 120), QPointF(20, 280), QPointF(5, 280)}
        << QPointF(10, 200) << qreal(90);

    QTest::newRow("top edge")
        << QLineF(QPointF(0, 0), QPointF(400, 0)) << square
        << QVector<QPointF>{QPointF(120, 5), QPointF(120, 20), QPointF(280, 20), QPointF(280, 5)}
        << QPointF(200, 10) << qreal(0);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FoldLineGraphicPlacesArrowAndLabel checks the arrow line inside the piece, its heads on the fold line, and
 * the label between the fold line and the arrow line.
 */
void TST_VPiece::FoldLineGraphicPlacesArrowAndLabel() const
{
    QFETCH(QLineF, fold);
    QFETCH(QVector<QPointF>, outline);
    QFETCH(QVector<QPointF>, arrowLine);
    QFETCH(QPointF, labelCenter);
    QFETCH(qreal, labelAngle);

    const pattern_piece::FoldLineGraphic graphic(fold, outline);
    QVERIFY(!graphic.isNull());
    QVERIFY2(samePoints(graphic.arrowLine(), arrowLine), qPrintable(pointsText(graphic.arrowLine())));
    QVERIFY(QLineF(graphic.labelCenter(), labelCenter).length() < 0.01);
    QCOMPARE(graphic.labelAngle(), labelAngle);
    QCOMPARE(graphic.labelRoom(), qreal(20));
    QCOMPARE(graphic.labelLength(), qreal(160));

    // Each head tip touches the fold line, where its bend points.
    const QVector<QPointF> start_head = graphic.startArrowHead();
    const QVector<QPointF> end_head = graphic.endArrowHead();
    QCOMPARE(start_head.size(), 3);
    QCOMPARE(end_head.size(), 3);
    QVERIFY(VGObject::IsPointOnLineviaPDP(start_head.first(), fold.p1(), fold.p2()));
    QVERIFY(VGObject::IsPointOnLineviaPDP(end_head.first(), fold.p1(), fold.p2()));
    QVERIFY(QLineF(start_head.first(), arrowLine.first()).length() < 5.01);
    QVERIFY(QLineF(end_head.first(), arrowLine.last()).length() < 5.01);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FoldLineGraphicNeedsFoldLineAndOutline checks that a null fold line or an outline without area gives a
 * null graphic.
 */
void TST_VPiece::FoldLineGraphicNeedsFoldLineAndOutline() const
{
    const QVector<QPointF> square{QPointF(0, 0), QPointF(400, 0), QPointF(400, 400), QPointF(0, 400)};
    QVERIFY(pattern_piece::FoldLineGraphic().isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(QLineF(), square).isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(QLineF(QPointF(0, 400), QPointF(0, 0)), square.mid(0, 2)).isNull());
    QVERIFY(pattern_piece::FoldLineGraphic(QLineF(QPointF(0, 400), QPointF(0, 0)), square).arrowLine().size() == 4);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FoldLineGraphicMapsUpright checks that a moved, turned or mirrored graphic keeps its label reading upright.
 */
void TST_VPiece::FoldLineGraphicMapsUpright() const
{
    const QVector<QPointF> square{QPointF(0, 0), QPointF(200, 0), QPointF(400, 0), QPointF(400, 400),
                                  QPointF(0, 400)};
    const pattern_piece::FoldLineGraphic graphic(QLineF(QPointF(0, 400), QPointF(0, 0)), square);

    const pattern_piece::FoldLineGraphic moved = graphic.mapped(QTransform::fromTranslate(100, 50));
    QVERIFY(QLineF(moved.labelCenter(), QPointF(110, 250)).length() < 0.01);
    QCOMPARE(moved.labelAngle(), qreal(90));
    QCOMPARE(moved.labelRoom(), graphic.labelRoom());

    QTransform turn;
    turn.rotate(90);
    const pattern_piece::FoldLineGraphic turned = graphic.mapped(turn);
    QVERIFY(qAbs(turned.labelAngle()) < 0.01);

    const pattern_piece::FoldLineGraphic mirrored = graphic.mapped(QTransform(-1, 0, 0, 1, 0, 0));
    QVERIFY(QLineF(mirrored.labelCenter(), QPointF(-10, 200)).length() < 0.01);
    QCOMPARE(mirrored.labelAngle(), qreal(90));

    QVERIFY(pattern_piece::FoldLineGraphic().mapped(turn).isNull());
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FoldLineLabelFitsRoom checks the label font size and that the text box is centered on the label center.
 */
void TST_VPiece::FoldLineLabelFitsRoom() const
{
    const QVector<QPointF> square{QPointF(0, 0), QPointF(200, 0), QPointF(400, 0), QPointF(400, 400),
                                  QPointF(0, 400)};
    const pattern_piece::FoldLineGraphic graphic(QLineF(QPointF(0, 400), QPointF(0, 0)), square);

    // Half the 20 room, and narrower than 80% of the 160 straight part.
    const QFont font = graphic.labelFont(QFont());
    QCOMPARE(font.pixelSize(), 10);
    QVERIFY(QFontMetricsF(font).horizontalAdvance(pattern_piece::FoldLineGraphic::labelText()) <= 128);

    const QSizeF text_size(40, 12);
    const QPointF box_center = graphic.labelTransform(text_size).map(QPointF(20, 6));
    QVERIFY(QLineF(box_center, graphic.labelCenter()).length() < 0.01);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief PieceFlipNamesRoundTrip checks the pattern file names of the flip values.
 */
void TST_VPiece::PieceFlipNamesRoundTrip() const
{
    const QVector<PieceFlip> flips{PieceFlip::None, PieceFlip::Horizontal, PieceFlip::Vertical, PieceFlip::Both};
    for (const PieceFlip flip : flips)
    {
        QVERIFY(stringToPieceFlip(pieceFlipToString(flip)) == flip);
    }

    QCOMPARE(pieceFlipToString(PieceFlip::Horizontal), QStringLiteral("Horizontal"));

    // An empty or unknown name reads as None.
    QVERIFY(stringToPieceFlip(QString()) == PieceFlip::None);
    QVERIFY(stringToPieceFlip(QStringLiteral("true")) == PieceFlip::None);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief PieceFlipTransformMirrorsAboutCenter checks the mirror of each flip value.
 */
void TST_VPiece::PieceFlipTransformMirrorsAboutCenter() const
{
    const QPointF center(10, 20);
    const QPointF point(14, 23);

    QCOMPARE(pieceFlipTransform(PieceFlip::None, center).map(point), point);
    QCOMPARE(pieceFlipTransform(PieceFlip::Horizontal, center).map(point), QPointF(6, 23));
    QCOMPARE(pieceFlipTransform(PieceFlip::Vertical, center).map(point), QPointF(14, 17));
    QCOMPARE(pieceFlipTransform(PieceFlip::Both, center).map(point), QPointF(6, 17));
    QCOMPARE(pieceFlipTransform(PieceFlip::Both, center).map(center), center);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief PieceFlipDefaultIsNone checks the flip default of a new piece and the layout flip permission.
 */
void TST_VPiece::PieceFlipDefaultIsNone() const
{
    VPiece piece;
    QVERIFY(piece.getFlip() == PieceFlip::None);
    QVERIFY(piece.IsForbidFlipping());

    piece.setFlip(PieceFlip::Vertical);
    QVERIFY(piece.getFlip() == PieceFlip::Vertical);
    QVERIFY(!piece.IsForbidFlipping());
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief LayoutPieceKeepsFlip checks that the layout piece keeps the flip of the piece.
 */
void TST_VPiece::LayoutPieceKeepsFlip() const
{
    const Unit unit = Unit::Mm;
    QScopedPointer<VContainer> data(new VContainer(nullptr, &unit));
    qApp->setPatternUnit(unit);

    VPiece piece = squareSlitPiece(data.data(), false, QString());
    piece.setFlip(PieceFlip::Both);

    const VLayoutPiece layout_piece = VLayoutPiece::Create(piece, data.data());
    QVERIFY(layout_piece.getFlip() == PieceFlip::Both);
}

namespace
{
//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief writeOnePiecePattern writes a read-only pattern file with one piece.
 *
 * A read-only file keeps the converter from writing a backup copy into the user backup directory.
 * @param path file to write.
 * @param version pattern format version, for example "0.7.6".
 * @param piece_attributes extra attributes of the piece element, as XML text.
 * @return true when the file was written.
 */
bool writeOnePiecePattern(const QString& path, const QString& version, const QString& piece_attributes)
{
    const QString content = QStringLiteral(R"(<?xml version="1.0" encoding="UTF-8"?>
<pattern readOnly="true">
    <version>%1</version>
    <unit>cm</unit>
    <description/>
    <notes/>
    <measurements/>
    <variables/>
    <draftBlock name="Block 1">
        <calculation>
            <point id="1" mx="0.1" my="0.2" name="A" type="single" x="0" y="0"/>
        </calculation>
        <modeling/>
        <pieces>
            <piece id="2" name="Back" %2>
                <data letter="A"/>
                <nodes>
                    <node idObject="1" type="NodePoint"/>
                </nodes>
            </piece>
        </pieces>
    </draftBlock>
</pattern>
)").arg(version, piece_attributes);

    QFile file(path);
    bool written = false;
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        written = file.write(content.toUtf8()) > 0;
    }
    return written;
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief convertedElement converts a pattern file to the current format.
 *
 * The converter validates each format step and throws VException when a step is not valid.
 * @param path pattern file of an older format.
 * @param tag_name element to return.
 * @return the first tag_name element of the converted file; a null element when it cannot be read.
 */
QDomElement convertedElement(const QString& path, const QString& tag_name)
{
    VPatternConverter converter(path);
    QFile converted(converter.Convert());
    QDomDocument doc;
    if (converted.open(QIODevice::ReadOnly))
    {
        doc.setContent(&converted);
    }
    return doc.elementsByTagName(tag_name).at(0).toElement();
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::ConverterRemovesForbidFlipping_data() const
{
    QTest::addColumn<QString>("forbidFlipping");

    QTest::newRow("forbidden") << QStringLiteral("true");
    QTest::newRow("allowed")   << QStringLiteral("false");
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief ConverterRemovesForbidFlipping checks that a 0.7.6 piece converts to the current format without
 * forbidFlipping and without flip, which reads as None.
 */
void TST_VPiece::ConverterRemovesForbidFlipping() const
{
    QFETCH(QString, forbidFlipping);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("flip.sm2d"));
    QVERIFY(writeOnePiecePattern(path, QStringLiteral("0.7.6"),
                                 QStringLiteral("forbidFlipping=\"%1\"").arg(forbidFlipping)));

    try
    {
        // The converter steps 0.7.6 to 0.7.7 to 0.7.8 and validates each step.
        const QDomElement piece = convertedElement(path, QStringLiteral("piece"));
        QVERIFY(!piece.isNull());
        QVERIFY(!piece.hasAttribute(QStringLiteral("forbidFlipping")));
        QVERIFY(!piece.hasAttribute(QStringLiteral("flip")));
    }
    catch (VException &error)
    {
        QFAIL(qUtf8Printable(error.ErrorMessage()));
    }
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::PieceFlipSchemaValidation_data() const
{
    QTest::addColumn<QString>("pieceAttributes");
    QTest::addColumn<bool>("valid");

    QTest::newRow("no flip")        << QString()                                 << true;
    QTest::newRow("None")           << QStringLiteral("flip=\"None\"")           << true;
    QTest::newRow("Horizontal")     << QStringLiteral("flip=\"Horizontal\"")     << true;
    QTest::newRow("Vertical")       << QStringLiteral("flip=\"Vertical\"")       << true;
    QTest::newRow("Both")           << QStringLiteral("flip=\"Both\"")           << true;
    QTest::newRow("unknown flip")   << QStringLiteral("flip=\"Diagonal\"")       << false;
    QTest::newRow("forbidFlipping") << QStringLiteral("forbidFlipping=\"true\"") << false;
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief PieceFlipSchemaValidation checks the piece attribute flip against the current pattern schema.
 */
void TST_VPiece::PieceFlipSchemaValidation() const
{
    QFETCH(QString, pieceAttributes);
    QFETCH(bool, valid);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("flip.sm2d"));
    QVERIFY(writeOnePiecePattern(path, VPatternConverter::PatternMaxVerStr, pieceAttributes));

    bool validated = true;
    QString message;
    try
    {
        VDomDocument::ValidateXML(VPatternConverter::CurrentSchema, path);
    }
    catch (VException &error)
    {
        validated = false;
        message = error.ErrorMessage();
    }
    QVERIFY2(validated == valid, qUtf8Printable(message));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VPiece::FlippedFoldLineLabelStaysReadable_data() const
{
    QTest::addColumn<int>("flip");
    QTest::addColumn<QPointF>("labelCenter");

    // Square 0..400 with the fold line on its left edge; the label center starts at (10, 200).
    QTest::newRow("None")       << static_cast<int>(PieceFlip::None)       << QPointF(10, 200);
    QTest::newRow("Horizontal") << static_cast<int>(PieceFlip::Horizontal) << QPointF(390, 200);
    QTest::newRow("Vertical")   << static_cast<int>(PieceFlip::Vertical)   << QPointF(10, 200);
    QTest::newRow("Both")       << static_cast<int>(PieceFlip::Both)       << QPointF(390, 200);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief FlippedFoldLineLabelStaysReadable checks that a piece flip moves the fold line label with the fold line
 * and does not mirror its text.
 */
void TST_VPiece::FlippedFoldLineLabelStaysReadable() const
{
    QFETCH(int, flip);
    QFETCH(QPointF, labelCenter);

    const QVector<QPointF> square{QPointF(0, 0), QPointF(200, 0), QPointF(400, 0), QPointF(400, 400),
                                  QPointF(0, 400)};
    const QTransform mirror = pieceFlipTransform(static_cast<PieceFlip>(flip), QPointF(200, 200));
    const pattern_piece::FoldLineGraphic graphic =
        pattern_piece::FoldLineGraphic(QLineF(QPointF(0, 400), QPointF(0, 0)), square).mapped(mirror);

    QVERIFY2(QLineF(graphic.labelCenter(), labelCenter).length() < 0.01,
             qPrintable(pointsText({graphic.labelCenter()})));
    QCOMPARE(graphic.labelAngle(), qreal(90));

    // A text transform with a positive determinant does not mirror the text.
    const QSizeF text_size(40, 12);
    const QTransform text_transform = graphic.labelTransform(text_size);
    QVERIFY(text_transform.determinant() > 0);
    QVERIFY(QLineF(text_transform.map(QPointF(20, 6)), labelCenter).length() < 0.01);
}
