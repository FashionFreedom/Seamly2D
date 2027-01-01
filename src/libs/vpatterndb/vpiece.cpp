//---------------------------------------------------------------------------------------------------------------------
//  @file   vpiece.cpp
//  @author Douglas S Caskey
//  @date   17 Sep, 2023
//  @author slspencer
//  @date   29 December, 2026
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
//  @file   vpiece.cpp
//  @author Roman Telezhynskyi <dismine(at)gmail.com>
//  @date   3 11, 2016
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

#include "vpiece.h"
#include "vpiece_p.h"
#include "vcontainer.h"
#include "calculator.h"
#include "fold_line_graphic.h"
#include "../qmuparser/qmuparsererror.h"
#include "../vgeometry/vpointf.h"
#include "../vgeometry/vabstractcurve.h"
#include "../vgeometry/varc.h"
#include "../vmisc/vabstractapplication.h"
#include "../vmisc/vcommonsettings.h"

#include <QSet>
#include <QSharedPointer>
#include <QDebug>
#include <QPainterPath>
#include <algorithm>

namespace
{
QVector<quint32> PieceMissingNodes(const QVector<quint32> &piece1Nodes, const QVector<quint32> &piece2Nodes)
{
    if (piece1Nodes.size() == piece2Nodes.size()) //-V807
    {
        return QVector<quint32>();
    }

    QSet<quint32> set1;
    for (qint32 i = 0; i < piece1Nodes.size(); ++i)
    {
        set1.insert(piece1Nodes.at(i));
    }

    QSet<quint32> set2;
    for (qint32 j = 0; j < piece2Nodes.size(); ++j)
    {
        set2.insert(piece2Nodes.at(j));
    }

	const QList<quint32> set3 = set1.subtract(set2).values();
    QVector<quint32> setDiff;
    for (qint32 i = 0; i < set3.size(); ++i)
    {
        setDiff.append(set3.at(i));
    }

    return setDiff;
}

//---------------------------------------------------------------------------------------------------------------------
bool notchesPossible(const QVector<VPieceNode> &path)
{
    int countPointNodes = 0;
    int countOthers = 0;

    for (int i = 0; i< path.size(); ++i)
    {
        const VPieceNode &node = path.at(i);
        if (node.isExcluded())
        {
            continue;// skip node
        }

        node.GetTypeTool() == Tool::NodePoint ? ++countPointNodes : ++countOthers;
    }

    return countPointNodes >= 3 || (countPointNodes >= 1 && countOthers >= 1);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns true when two points are closer than RemoveDublicates() keeps apart.
bool samePoint(const QPointF& a, const QPointF& b)
{
    return qAbs(a.x() - b.x()) < VGObject::accuracyPointOnLine && qAbs(a.y() - b.y()) < VGObject::accuracyPointOnLine;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the position of a point node.
QPointF nodePoint(const VPieceNode& node, const VContainer* data)
{
    return static_cast<QPointF>(*data->GeometricObject<VPointF>(node.GetId()));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns true when a run of main path nodes is a straight line of point nodes.
/// @param nodes main path nodes.
/// @param chain main path indexes of the run, end to end.
/// @param data pattern data with the node points.
bool isStraightPointChain(const QVector<VPieceNode>& nodes, const QVector<int>& chain, const VContainer* data)
{
    for (int index : chain)
    {
        if (nodes.at(index).GetTypeTool() != Tool::NodePoint)
        {
            return false;
        }
    }

    const QPointF start = nodePoint(nodes.at(chain.first()), data);
    const QPointF end = nodePoint(nodes.at(chain.last()), data);
    if (samePoint(start, end))
    {
        return false;
    }

    for (int i = 1; i < chain.size() - 1; ++i)
    {
        if (!VGObject::IsPointOnLineSegment(nodePoint(nodes.at(chain.at(i)), data), start, end))
        {
            return false;
        }
    }
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the main path run from the fold line begin node to its end node.
/// @param nodes main path nodes. The main path runs clockwise, so the run is clockwise too.
/// @return main path indexes in path direction, begin node first, end node last. Empty without exactly one begin node
///         and one end node. Skips excluded nodes.
QVector<int> foldLineRun(const QVector<VPieceNode>& nodes)
{
    // Indexes of the nodes in the outline, and the positions of the begin and end nodes among them.
    QVector<int> active;
    QVector<int> begins;
    QVector<int> ends;
    for (int i = 0; i < nodes.size(); ++i)
    {
        if (!nodes.at(i).isExcluded())
        {
            if (nodes.at(i).foldLineEnd() == FoldLineEnd::Begin)
            {
                begins.append(active.size());
            }
            else if (nodes.at(i).foldLineEnd() == FoldLineEnd::End)
            {
                ends.append(active.size());
            }
            active.append(i);
        }
    }

    QVector<int> run;
    if (begins.size() != 1 || ends.size() != 1)
    {
        return run;
    }

    // Walk forward from the begin node to the end node; past the last node, go on from the first.
    for (int position = begins.first(); ; position = (position + 1) % active.size())
    {
        run.append(active.at(position));
        if (position == ends.first())
        {
            break;
        }
    }
    return run;
}
}

//---------------------------------------------------------------------------------------------------------------------

#ifdef Q_COMPILER_RVALUE_REFS
VPiece &VPiece::operator=(VPiece &&piece) noexcept
{ Swap(piece); return *this; }
#endif

void VPiece::Swap(VPiece &piece) noexcept
{ VAbstractPiece::Swap(piece); std::swap(d, piece.d); }

//---------------------------------------------------------------------------------------------------------------------
VPiece::VPiece()
    : VAbstractPiece()
    , d(new VPieceData(PiecePathType::PiecePath))
{}

//---------------------------------------------------------------------------------------------------------------------
VPiece::VPiece(const VPiece &piece)
    : VAbstractPiece(piece)
    , d(piece.d)
{}

//---------------------------------------------------------------------------------------------------------------------
VPiece &VPiece::operator=(const VPiece &piece)
{
    if ( &piece == this )
    {
        return *this;
    }
    VAbstractPiece::operator=(piece);
    d = piece.d;
    return *this;
}

//---------------------------------------------------------------------------------------------------------------------
VPiece::~VPiece()
{}

//---------------------------------------------------------------------------------------------------------------------
VPiecePath VPiece::GetPath() const
{
    return d->m_path;
}

//---------------------------------------------------------------------------------------------------------------------
VPiecePath &VPiece::GetPath()
{
    return d->m_path;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::SetPath(const VPiecePath &path)
{
    d->m_path = path;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QPointF> VPiece::mainPathPoints(const VContainer *data) const
{
    QVector<QPointF> points = GetPath().PathPoints(data);
    points = CheckLoops(CorrectEquidistantPoints(points));//A path can contains loops
    return points;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<VPointF> VPiece::mainPathNodePoints(const VContainer *data, bool showExcluded) const
{
    return GetPath().PathNodePoints(data, showExcluded);
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Finds the fold line of a main path.
/// @param nodes main path nodes.
/// @param data pattern data with the node points.
/// @return main path indexes in path direction: begin node, nodes between, end node. Empty without a valid fold line.
///
/// One begin point node and one end point node mark the ends. The fold line runs clockwise from the begin node to the
/// end node, the same way as the main path. Nodes on that run must be points on the line; no curves or arcs. Excluded
/// nodes don't count.
QVector<int> VPiece::foldLineNodeIndexes(const QVector<VPieceNode>& nodes, const VContainer* data)
{
    SCASSERT(data != nullptr);

    const QVector<int> run = foldLineRun(nodes);
    return !run.isEmpty() && isStraightPointChain(nodes, run, data) ? run : QVector<int>();
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns true when a curve or arc lies on the clockwise run from the fold line begin node to its end node.
/// @param nodes main path nodes.
/// @return false without exactly one begin node and one end node.
bool VPiece::isCurveBetweenFoldLineEnds(const QVector<VPieceNode>& nodes)
{
    const QVector<int> run = foldLineRun(nodes);
    return std::any_of(run.cbegin(), run.cend(), [&nodes](int index)
    {
        return nodes.at(index).GetTypeTool() != Tool::NodePoint;
    });
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Sets the seam allowance widths on the fold line to 0.
/// @param nodes main path nodes. The function changes their width formulas.
/// @param data pattern data with the node points.
/// @param replaced widths that the fold line replaced. Keep it between calls, so a side that leaves the fold line gets
///        its width back.
/// @return true if a width formula changed.
///
/// Fold line sides: after the begin node, before the end node, and both sides of the nodes between. A replaced width
/// of 0 goes back as the piece width.
bool VPiece::setFoldLineSeamAllowance(QVector<VPieceNode>& nodes, const VContainer* data,
                                      FoldLineSeamAllowance& replaced)
{
    const QVector<int> run = foldLineNodeIndexes(nodes, data);

    // Node ids with a fold line side.
    QSet<quint32> before_ids;
    QSet<quint32> after_ids;
    for (int i = 0; i < run.size(); ++i)
    {
        const quint32 id = nodes.at(run.at(i)).GetId();
        if (i > 0)
        {
            before_ids.insert(id);
        }
        if (i < run.size() - 1)
        {
            after_ids.insert(id);
        }
    }

    const QString zero = QStringLiteral("0");

    // A fold line side keeps its width in saved and gets 0. A side that leaves the fold line gets its width back.
    const auto side_formula = [&zero](const QString& formula, quint32 id, const QSet<quint32>& fold_ids,
                                      QMap<quint32, QString>& saved)
    {
        if (fold_ids.contains(id))
        {
            if (!saved.contains(id))
            {
                saved.insert(id, formula);
            }
            return zero;
        }
        if (saved.contains(id))
        {
            const QString width = saved.value(id);
            return width == zero ? currentSeamAllowance : width;
        }
        return formula;
    };

    bool changed = false;
    for (VPieceNode& node : nodes)
    {
        const QString before = side_formula(node.GetFormulaSABefore(), node.GetId(), before_ids, replaced.before);
        const QString after = side_formula(node.GetFormulaSAAfter(), node.GetId(), after_ids, replaced.after);
        if (before != node.GetFormulaSABefore() || after != node.GetFormulaSAAfter())
        {
            node.setBeforeSAFormula(before);
            node.setAfterSAFormula(after);
            changed = true;
        }
    }

    // Forget the sides that left the fold line. A node can be in the path twice, so this waits for the loop end.
    const auto forget = [](QMap<quint32, QString>& saved, const QSet<quint32>& fold_ids)
    {
        for (auto it = saved.begin(); it != saved.end();)
        {
            it = fold_ids.contains(it.key()) ? std::next(it) : saved.erase(it);
        }
    };
    forget(replaced.before, before_ids);
    forget(replaced.after, after_ids);
    return changed;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns true when the main path has a valid fold line.
bool VPiece::hasFoldLine(const VContainer* data) const
{
    return !foldLineNodeIndexes(GetPath().getNodes(), data).isEmpty();
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the fold line, begin node to end node; a null line without a valid fold line.
QLineF VPiece::foldLine(const VContainer* data) const
{
    SCASSERT(data != nullptr);

    const QVector<VPieceNode> nodes = GetPath().getNodes();
    const QVector<int> indexes = foldLineNodeIndexes(nodes, data);
    if (indexes.isEmpty())
    {
        return QLineF();
    }

    // The indexes run from the begin node to the end node.
    return QLineF(nodePoint(nodes.at(indexes.first()), data), nodePoint(nodes.at(indexes.last()), data));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the arrow line length formula, arrow tip to arrow tip; empty for the default.
QString VPiece::foldLineLength() const
{
    return d->m_fold_line_length;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::setFoldLineLength(const QString& formula)
{
    d->m_fold_line_length = formula;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the arrow line width formula, fold line to arrow line; empty for the default.
QString VPiece::foldLineWidth() const
{
    return d->m_fold_line_width;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::setFoldLineWidth(const QString& formula)
{
    d->m_fold_line_width = formula;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the arrow head length formula, tip to base; empty for the default.
QString VPiece::foldLineArrowLength() const
{
    return d->m_fold_line_arrow_length;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::setFoldLineArrowLength(const QString& formula)
{
    d->m_fold_line_arrow_length = formula;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the arrow head width formula, across its base; empty for the default.
QString VPiece::foldLineArrowWidth() const
{
    return d->m_fold_line_arrow_width;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::setFoldLineArrowWidth(const QString& formula)
{
    d->m_fold_line_arrow_width = formula;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the default arrow line length, 15 cm, in @p unit.
QString VPiece::defaultFoldLineLength(Unit unit)
{
    return QString::number(UnitConvertor(15, Unit::Cm, unit));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the default arrow line width, 1.5 cm, in @p unit.
QString VPiece::defaultFoldLineWidth(Unit unit)
{
    return QString::number(UnitConvertor(1.5, Unit::Cm, unit));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the default arrow head length, 0.5 cm, in @p unit.
QString VPiece::defaultFoldLineArrowLength(Unit unit)
{
    return QString::number(UnitConvertor(0.5, Unit::Cm, unit));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the default arrow head width, 0.5 cm, in @p unit.
QString VPiece::defaultFoldLineArrowWidth(Unit unit)
{
    return QString::number(UnitConvertor(0.5, Unit::Cm, unit));
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the fold line arrow and label, sized by the line and arrow formulas.
/// @return a null graphic without a valid fold line, or for a failed or not positive formula.
pattern_piece::FoldLineGraphic VPiece::foldLineGraphic(const VContainer* data) const
{
    SCASSERT(data != nullptr);

    const QLineF fold = foldLine(data);
    if (fold.isNull())
    {
        return pattern_piece::FoldLineGraphic();
    }

    // An empty formula takes its default. The result is in pixels.
    const Unit unit = *data->GetPatternUnit();
    const auto evaluate = [data, unit](const QString& formula, const QString& default_formula)
    {
        Calculator calculator;
        const QString used = formula.isEmpty() ? default_formula : formula;
        return ToPixel(calculator.EvalFormula(data->DataVariables(), used), unit);
    };

    try
    {
        const qreal length = evaluate(d->m_fold_line_length, defaultFoldLineLength(unit));
        const qreal width = evaluate(d->m_fold_line_width, defaultFoldLineWidth(unit));
        const qreal arrow_length = evaluate(d->m_fold_line_arrow_length, defaultFoldLineArrowLength(unit));
        const qreal arrow_width = evaluate(d->m_fold_line_arrow_width, defaultFoldLineArrowWidth(unit));
        return pattern_piece::FoldLineGraphic(fold, mainPathPoints(data), length, width, arrow_length, arrow_width);
    }
    catch (const qmu::QmuParserError&)
    {
        return pattern_piece::FoldLineGraphic();
    }
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Extends the fold line to the cut line.
/// @param cut_line closed cut line; the first point may repeat at the end.
/// @param fold begin node to end node.
/// @return the fold line between the cut line ends on it; @p fold when no cut line edge lies on it.
///
/// The cut line runs along the fold line and past both nodes. Of the runs of cut line edges on the fold line, the one
/// that covers most of it gives the ends. The result is never shorter than @p fold.
QLineF VPiece::foldLineOnCutLine(const QVector<QPointF>& cut_line, const QLineF& fold)
{
    QVector<QPointF> ring = cut_line;
    if (ring.size() > 1 && samePoint(ring.first(), ring.last()))
    {
        ring.removeLast();
    }
    const int count = ring.size();
    const qreal length = fold.length();

    // Edge i runs from vertex i to vertex i + 1. Start after an edge off the fold line, so no run wraps.
    QVector<bool> on_fold(count, false);
    int first_off = -1;
    for (int i = 0; count >= 3 && length > 0 && i < count; ++i)
    {
        on_fold[i] = VGObject::IsPointOnLineviaPDP(ring.at(i), fold.p1(), fold.p2())
                     && VGObject::IsPointOnLineviaPDP(ring.at((i + 1) % count), fold.p1(), fold.p2());
        if (!on_fold.at(i) && first_off < 0)
        {
            first_off = i;
        }
    }

    // Distance along the fold line from its begin node.
    const QPointF direction = length > 0 ? (fold.p2() - fold.p1()) / length : QPointF();
    const auto along = [&fold, &direction](const QPointF& point)
    {
        return QPointF::dotProduct(point - fold.p1(), direction);
    };

    // Each run spans [run_first, run_last]; the best run overlaps the fold line most.
    qreal best_overlap = 0;
    qreal best_first = 0;
    qreal best_last = length;
    bool in_run = false;
    qreal run_first = 0;
    qreal run_last = 0;
    for (int k = 1; first_off >= 0 && k <= count; ++k)
    {
        const int i = (first_off + k) % count;
        if (on_fold.at(i))
        {
            const qreal from = along(ring.at(i));
            const qreal to   = along(ring.at((i + 1) % count));
            run_first = in_run ? qMin(run_first, qMin(from, to)) : qMin(from, to);
            run_last  = in_run ? qMax(run_last, qMax(from, to)) : qMax(from, to);
            in_run = true;
        }
        else
        {
            // An edge off the fold line ends the run.
            const qreal overlap = qMin(run_last, length) - qMax(run_first, qreal(0));
            if (in_run && overlap > best_overlap)
            {
                best_overlap = overlap;
                best_first = run_first;
                best_last = run_last;
            }
            in_run = false;
        }
    }

    QLineF extended = fold;
    if (best_overlap > 0)
    {
        extended = QLineF(fold.p1() + direction * qMin(best_first, qreal(0)),
                          fold.p1() + direction * qMax(best_last, length));
    }
    return extended;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Removes the part of a closed line that lies on the fold line.
/// @param points closed line; the first point may repeat at the end.
/// @param fold fold line of the piece.
/// @return the open line, from the vertex after the removed run to the vertex where it starts. Without an edge on the
///         fold line: @p points, closed with its first point.
///
/// Of several runs of edges on the fold line, the longest goes.
QVector<QPointF> VPiece::openAtFoldLine(const QVector<QPointF>& points, const QLineF& fold)
{
    QVector<QPointF> ring = points;
    if (ring.size() > 1 && samePoint(ring.first(), ring.last()))
    {
        ring.removeLast();
    }
    const int count = ring.size();

    // Edge i runs from vertex i to vertex i + 1. Start after an edge off the fold line, so no run wraps.
    QVector<bool> on_fold(count, false);
    int first_off = -1;
    for (int i = 0; count >= 3 && !fold.isNull() && i < count; ++i)
    {
        on_fold[i] = VGObject::IsPointOnLineviaPDP(ring.at(i), fold.p1(), fold.p2())
                     && VGObject::IsPointOnLineviaPDP(ring.at((i + 1) % count), fold.p1(), fold.p2());
        if (!on_fold.at(i) && first_off < 0)
        {
            first_off = i;
        }
    }

    // The longest run of edges on the fold line.
    int best_start = -1;
    int best_count = 0;
    qreal best_length = 0;
    int run_start = -1;
    int run_count = 0;
    qreal run_length = 0;
    for (int k = 1; first_off >= 0 && k <= count; ++k)
    {
        const int i = (first_off + k) % count;
        if (on_fold.at(i))
        {
            run_start = run_count == 0 ? i : run_start;
            ++run_count;
            run_length += QLineF(ring.at(i), ring.at((i + 1) % count)).length();
        }
        else
        {
            // An edge off the fold line ends the run.
            if (run_count > 0 && run_length > best_length)
            {
                best_start = run_start;
                best_count = run_count;
                best_length = run_length;
            }
            run_count = 0;
            run_length = 0;
        }
    }

    // From the vertex after the run to the vertex where it starts.
    QVector<QPointF> line;
    if (best_start >= 0)
    {
        const int start = (best_start + best_count) % count;
        for (int k = 0; k <= count - best_count; ++k)
        {
            line.append(ring.at((start + k) % count));
        }
    }
    else if (!ring.isEmpty())
    {
        line = ring;
        line.append(ring.first());
    }
    return line;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QPointF> VPiece::seamAllowancePoints(const VContainer *data) const
{
    SCASSERT(data != nullptr);


    if (!hasSeamAllowance() || hasSeamAllowanceBuiltIn())
    {
        return QVector<QPointF>();
    }

    const QVector<CustomSARecord> records = FilterRecords(GetValidRecords());
    int recordIndex = -1;
    bool insertingCSA = false;
    const qreal width = ToPixel(GetSAWidth(), *data->GetPatternUnit());
    const QVector<VPieceNode> unitedPath = GetUnitedPath(data);

    // No seam allowance on the fold line: after its first node in path direction, before its last node, around the
    // nodes between. The begin and end marks don't change the sides.
    const QVector<VPieceNode> main_nodes = GetPath().getNodes();
    const QVector<int> fold_indexes = foldLineNodeIndexes(main_nodes, data);
    const quint32 fold_first_id = fold_indexes.isEmpty() ? NULL_ID : main_nodes.at(fold_indexes.first()).GetId();
    const quint32 fold_last_id = fold_indexes.isEmpty() ? NULL_ID : main_nodes.at(fold_indexes.last()).GetId();
    QSet<quint32> fold_middle_ids;
    for (int i = 1; i < fold_indexes.size() - 1; ++i)
    {
        fold_middle_ids.insert(main_nodes.at(fold_indexes.at(i)).GetId());
    }

    QVector<VSAPoint> pointsEkv;
    for (int i = 0; i< unitedPath.size(); ++i)
    {
        const VPieceNode &node = unitedPath.at(i);
        if (node.isExcluded())
        {
            continue;// skip excluded node
        }

        switch (node.GetTypeTool())
        {
            case (Tool::NodePoint):
            {
                if (!insertingCSA)
                {
                    pointsEkv.append(VPiecePath::PreparePointEkv(node, data));
                    const bool fold_middle = fold_middle_ids.contains(node.GetId());
                    if (fold_middle || (node.isFoldLine() && node.GetId() == fold_first_id))
                    {
                        pointsEkv.last().SetSAAfter(0);
                    }
                    if (fold_middle || (node.isFoldLine() && node.GetId() == fold_last_id))
                    {
                        pointsEkv.last().SetSABefore(0);
                    }

                    recordIndex = IsCSAStart(records, node.GetId());
                    if (recordIndex != -1 && records.at(recordIndex).includeType == PiecePathIncludeType::AsCustomSA)
                    {
                        insertingCSA = true;

                        const VPiecePath path = data->getPiecePath(records.at(recordIndex).path);
                        QVector<VSAPoint> r = path.seamAllowancePoints(data, width, records.at(recordIndex).reverse);

                        for (int j = 0; j < r.size(); ++j)
                        {
                            r[j].SetAngleType(PieceNodeAngle::ByLength);
                            r[j].SetSABefore(0);
                            r[j].SetSAAfter(0);
                        }

                        pointsEkv += r;
                    }
                }
                else
                {
                    if (records.at(recordIndex).endPoint == node.GetId())
                    {
                        insertingCSA = false;
                        recordIndex = -1;

                        pointsEkv.append(VPiecePath::PreparePointEkv(node, data));
                    }
                }
            }
            break;
            case (Tool::NodeArc):
            case (Tool::NodeElArc):
            case (Tool::NodeSpline):
            case (Tool::NodeSplinePath):
            {
                if (!insertingCSA)
                {
                    const QSharedPointer<VAbstractCurve> curve = data->GeometricObject<VAbstractCurve>(node.GetId());

                    pointsEkv += VPiecePath::CurveSeamAllowanceSegment(data, unitedPath, curve, i, node.GetReverse(),
                                                                       width);
                }
            }
            break;
            default:
                qWarning() << "Get wrong tool type. Ignore."<< static_cast<char>(node.GetTypeTool());
                break;
        }
    }

    return Equidistant(pointsEkv, width);
}

QVector<QPointF> VPiece::cutPathPoints(const VContainer *data) const
{
    if (hasSeamAllowance() && !hasSeamAllowanceBuiltIn())
    {
        return seamAllowancePoints(data);
    }
    else
    {
        return mainPathPoints(data);
    }
}

//---------------------------------------------------------------------------------------------------------------------
namespace
{
// Length of a path taken as a closed loop (the last point joined back to the first).
qreal closedPathLength(QVector<QPointF> points)
{
    if (points.size() < 2)
    {
        return 0;
    }
    if (points.first() != points.last())
    {
        points.append(points.first());
    }
    return VAbstractCurve::PathLength(points);
}
} // anonymous namespace

//---------------------------------------------------------------------------------------------------------------------
// seamlineLength: length round the piece's main path, in pixels. With the seam allowance built in, the main path
// is the cutting line.
qreal VPiece::seamlineLength(const VContainer* data) const
{
    return closedPathLength(mainPathPoints(data));
}

//---------------------------------------------------------------------------------------------------------------------
// cutPathLength: length round the cutting line (see cutPathPoints), in pixels.
qreal VPiece::cutPathLength(const VContainer* data) const
{
    return closedPathLength(cutPathPoints(data));
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createNotchLines(const VContainer *data, const QVector<QPointF> &seamAllowance) const
{
    const QVector<VPieceNode> unitedPath = GetUnitedPath(data);
    if (!notchesPossible(unitedPath))
    {
        return QVector<QLineF>();
    }

    QVector<QLineF> notches;

    for (int i = 0; i< unitedPath.size(); ++i)
    {
        const VPieceNode &node = unitedPath.at(i);
        if (node.isExcluded() || !node.isNotch())
        {
            continue;// skip node
        }

        const int previousIndex = VPiecePath::FindInLoopNotExcludedUp(i, unitedPath);
        const int nextIndex = VPiecePath::FindInLoopNotExcludedDown(i, unitedPath);

        notches += createNotch(unitedPath, previousIndex, i, nextIndex, data, seamAllowance);
    }

    return notches;
}

//---------------------------------------------------------------------------------------------------------------------
QPainterPath VPiece::mainPath(const VContainer *data) const
{
    const QVector<QPointF> points = mainPathPoints(data);
    QPainterPath path;

    if (!points.isEmpty())
    {
        path.moveTo(points[0]);
        for (qint32 i = 1; i < points.count(); ++i)
        {
            path.lineTo(points.at(i));
        }
        path.lineTo(points.at(0));
        path.setFillRule(Qt::WindingFill);
    }

    return path;
}

//---------------------------------------------------------------------------------------------------------------------
QPainterPath VPiece::seamAllowancePath(const VContainer *data) const
{
    return seamAllowancePath(seamAllowancePoints(data));
}

//---------------------------------------------------------------------------------------------------------------------
QPainterPath VPiece::seamAllowancePath(const QVector<QPointF> &points) const
{
    QPainterPath ekv;

    // seam allowence
    if (hasSeamAllowance() && !hasSeamAllowanceBuiltIn())
    {
        if (!points.isEmpty())
        {
            ekv.moveTo(points.at(0));
            for (qint32 i = 1; i < points.count(); ++i)
            {
                ekv.lineTo(points.at(i));
            }

            ekv.setFillRule(Qt::WindingFill);
        }
    }

    return ekv;
}

//---------------------------------------------------------------------------------------------------------------------
QPainterPath VPiece::getNotchesPath(const VContainer *data, const QVector<QPointF> &pathPoints) const
{
    const QVector<QLineF> notches = createNotchLines(data, pathPoints);
    QPainterPath path;

    // seam allowence
    if (hasSeamAllowance())
    {
        if (!notches.isEmpty())
        {
            for (qint32 i = 0; i < notches.count(); ++i)
            {
                path.moveTo(notches.at(i).p1());
                path.lineTo(notches.at(i).p2());
            }

            path.setFillRule(Qt::WindingFill);
        }
    }

    return path;
}

//---------------------------------------------------------------------------------------------------------------------
bool VPiece::isInLayout() const
{
    return d->m_inLayout;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::setInLayout(bool inLayout)
{
    d->m_inLayout = inLayout;
}

//---------------------------------------------------------------------------------------------------------------------
bool VPiece::isLocked() const
{
    return d->m_isLocked;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::setIsLocked(bool isLocked)
{
    d->m_isLocked = isLocked;
}

//---------------------------------------------------------------------------------------------------------------------
bool VPiece::IsUnited() const
{
    return d->m_united;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::SetUnited(bool united)
{
    d->m_united = united;
}

//---------------------------------------------------------------------------------------------------------------------
QString VPiece::getSeamAllowanceWidthFormula() const
{
    return d->m_formulaWidth;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::setSeamAllowanceWidthFormula(const QString &formula, qreal value)
{
    SetSAWidth(value);
    const qreal width = GetSAWidth();
    width >= 0 ? d->m_formulaWidth = formula : d->m_formulaWidth = QLatin1String("0");
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> VPiece::getInternalPaths() const
{
    return d->m_internalPaths;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> &VPiece::getInternalPaths()
{
    return d->m_internalPaths;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::SetInternalPaths(const QVector<quint32> &iPaths)
{
    d->m_internalPaths = iPaths;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<CustomSARecord> VPiece::getCustomSARecords() const
{
    return d->m_customSARecords;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<CustomSARecord> &VPiece::getCustomSARecords()
{
    return d->m_customSARecords;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::SetCustomSARecords(const QVector<CustomSARecord> &records)
{
    d->m_customSARecords = records;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> VPiece::getAnchors() const
{
    return d->m_anchors;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> &VPiece::getAnchors()
{
    return d->m_anchors;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::setAnchors(const QVector<quint32> &anchors)
{
    d->m_anchors = anchors;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief MissingNodes find missing nodes in piece. When we deleted object in piece and return this piece need
///  understand, what nodes need make invisible.
/// @param piece changed piece.
/// @return  list with missing nodes.
//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> VPiece::MissingNodes(const VPiece &piece) const
{
    return d->m_path.MissingNodes(piece.GetPath());
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> VPiece::MissingCSAPath(const VPiece &piece) const
{
    QVector<quint32> oldCSARecords;
    for (qint32 i = 0; i < d->m_customSARecords.size(); ++i)
    {
        oldCSARecords.append(d->m_customSARecords.at(i).path);
    }

    QVector<quint32> newCSARecords;
    for (qint32 i = 0; i < piece.getCustomSARecords().size(); ++i)
    {
        newCSARecords.append(piece.getCustomSARecords().at(i).path);
    }

    return PieceMissingNodes(oldCSARecords, newCSARecords);
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> VPiece::MissingInternalPaths(const VPiece &piece) const
{
    return PieceMissingNodes(d->m_internalPaths, piece.getInternalPaths());
}

//---------------------------------------------------------------------------------------------------------------------
QVector<quint32> VPiece::missingAnchors(const VPiece &piece) const
{
    return PieceMissingNodes(d->m_anchors, piece.getAnchors());
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::SetPatternPieceData(const VPieceLabelData &data)
{
    d->m_ppData = data;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns full access to the pattern piece data object
/// @return pattern piece data object
//---------------------------------------------------------------------------------------------------------------------
VPieceLabelData &VPiece::GetPatternPieceData()
{
    return d->m_ppData;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the read only reference to the pattern piece data object
/// @return pattern piece data object
//---------------------------------------------------------------------------------------------------------------------
const VPieceLabelData &VPiece::GetPatternPieceData() const
{
    return d->m_ppData;
}

//---------------------------------------------------------------------------------------------------------------------
void VPiece::SetPatternInfo(const VPatternLabelData &info)
{
    d->m_piPatternInfo = info;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns full access to the pattern info geometry object
/// @return pattern info geometry object
//---------------------------------------------------------------------------------------------------------------------
VPatternLabelData &VPiece::GetPatternInfo()
{
    return d->m_piPatternInfo;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief Returns the read only reference to the pattern info geometry object
/// @return pattern info geometry object
//---------------------------------------------------------------------------------------------------------------------
const VPatternLabelData &VPiece::GetPatternInfo() const
{
    return d->m_piPatternInfo;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief VDetail::GetGrainlineGeometry full access to the grainline geometry object
/// @return reference to grainline geometry object
//---------------------------------------------------------------------------------------------------------------------
VGrainlineData &VPiece::GetGrainlineGeometry()
{
    return d->m_glGrainline;
}

//---------------------------------------------------------------------------------------------------------------------
/// @brief VDetail::GetGrainlineGeometry returns the read-only reference to the grainline geometry object
/// @return reference to grainline geometry object
//---------------------------------------------------------------------------------------------------------------------
const VGrainlineData &VPiece::GetGrainlineGeometry() const
{
    return d->m_glGrainline;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flip Piece: full access to the settings of the flipped copy.
// @return reference to the flip settings.
PieceFlipData &VPiece::getFlip()
{
    return d->m_flip;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flip Piece: read-only access to the settings of the flipped copy.
// @return reference to the flip settings.
const PieceFlipData &VPiece::getFlip() const
{
    return d->m_flip;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flip Piece: sets the settings of the flipped copy.
// @param  flip new flip settings.
void VPiece::setFlip(const PieceFlipData &flip)
{
    d->m_flip = flip;
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flip Piece: tells if the piece has a flipped copy.
// @return true if a side is set.
bool VPiece::isFlipped() const
{
    return d->m_flip.isOn();
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flip Piece: tells if the file keeps a flip attribute for this piece.
// @return true if the piece is or was flipped.
bool VPiece::wasFlipped() const
{
    return d->m_wasFlipped || d->m_flip.isOn();
}

//---------------------------------------------------------------------------------------------------------------------
// @brief  Flip Piece: marks that the file keeps a flip attribute for this piece.
// @param  value true if the file has a flip attribute.
void VPiece::setWasFlipped(bool value)
{
    d->m_wasFlipped = value;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<VPieceNode> VPiece::GetUnitedPath(const VContainer *data) const
{
    SCASSERT(data != nullptr)

    QVector<VPieceNode> united = d->m_path.getNodes();
    if (hasSeamAllowance() && hasSeamAllowanceBuiltIn())
    {
        return united;
    }

    const QVector<CustomSARecord> records = FilterRecords(GetValidRecords());

    for (int i = 0; i < records.size(); ++i)
    {
        if (records.at(i).includeType == PiecePathIncludeType::AsMainPath)
        {
            const int indexStartPoint = VPiecePath::indexOfNode(united, records.at(i).startPoint);
            const int indexEndPoint = VPiecePath::indexOfNode(united, records.at(i).endPoint);

            if (indexStartPoint == -1 || indexEndPoint == -1)
            {
                continue;
            }

            const QVector<VPieceNode> midBefore = united.mid(0, indexStartPoint+1);
            const QVector<VPieceNode> midAfter = united.mid(indexEndPoint);

            QVector<VPieceNode> customNodes = data->getPiecePath(records.at(i).path).getNodes();
            if (records.at(i).reverse)
            {
                customNodes = VGObject::GetReversePoints(customNodes);
            }

            for (int j = 0; j < customNodes.size(); ++j)
            {
                // Additionally reverse all curves
                if (records.at(i).reverse)
                {
                    // don't make a check because node point will ignore the change
                    customNodes[j].SetReverse(!customNodes.at(j).GetReverse());
                }

                // If seam allowance is built in or seam allowance hidden
                // user will not see a notch provided by piece path.
                if (hasSeamAllowanceBuiltIn())
                {
                    customNodes[j].setNotch(false);
                }
                else
                {
                    customNodes[j].SetMainPathNode(false);
                }
            }

            united = midBefore + customNodes + midAfter;
        }
    }
    return united;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<CustomSARecord> VPiece::GetValidRecords() const
{
    QVector<CustomSARecord> records;
    for (int i = 0; i < d->m_customSARecords.size(); ++i)
    {
        const CustomSARecord &record = d->m_customSARecords.at(i);
        const int indexStartPoint = d->m_path.indexOfNode(record.startPoint);
        const int indexEndPoint = d->m_path.indexOfNode(record.endPoint);

        if (record.startPoint > NULL_ID
                && record.path > NULL_ID
                && record.endPoint > NULL_ID
                && indexStartPoint != -1
                && !d->m_path.at(indexStartPoint).isExcluded()
                && indexEndPoint != -1
                && !d->m_path.at(indexEndPoint).isExcluded()
                && indexStartPoint < indexEndPoint)
        {
            records.append(record);
        }
    }
    return records;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<CustomSARecord> VPiece::FilterRecords(QVector<CustomSARecord> records) const
{
    if (records.size() < 2)
    {
        return records;
    }

    // cppcheck-suppress variableScope
    bool foundFilter = false;// Need in case "filter" will stay empty.
    CustomSARecord filter;
    int startIndex = d->m_path.nodeCount()-1;

    for (int i = 0; i < records.size(); ++i)
    {
        const int indexStartPoint = d->m_path.indexOfNode(records.at(i).startPoint);
        if (indexStartPoint < startIndex)
        {
            startIndex = i;
            filter = records.at(i);
            // cppcheck-suppress unreadVariable
            foundFilter = true;
        }
    }

    if (!foundFilter)
    {
        return records; // return as is
    }

    records.remove(startIndex);

    QVector<CustomSARecord> secondRound;
    for (int i = 0; i < records.size(); ++i)
    {
        const int indexStartPoint = d->m_path.indexOfNode(records.at(i).startPoint);
        const int indexEndPoint = d->m_path.indexOfNode(filter.endPoint);
        if (indexStartPoint > indexEndPoint)
        {
            secondRound.append(records.at(i));
        }
    }

    QVector<CustomSARecord> filtered;
    filtered.append(filter);

    filtered += FilterRecords(secondRound);

    return filtered;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<VSAPoint> VPiece::getNodeSAPoints(const QVector<VPieceNode> &path, int index, const VContainer *data) const
{
    SCASSERT(data != nullptr)

    if (index < 0 || index >= path.size())
    {
        return QVector<VSAPoint>();
    }

    const VPieceNode &node = path.at(index);
    QVector<VSAPoint> points;

    if (node.GetTypeTool() == Tool::NodePoint)
    {
        points.append(VPiecePath::PreparePointEkv(node, data));
    }
    else
    {
        const QSharedPointer<VAbstractCurve> curve = data->GeometricObject<VAbstractCurve>(node.GetId());
        const qreal width = ToPixel(GetSAWidth(), *data->GetPatternUnit());

        points += VPiecePath::CurveSeamAllowanceSegment(data, path, curve, index, node.GetReverse(), width);
    }
    return points;
}

//---------------------------------------------------------------------------------------------------------------------
bool VPiece::getNotchSAPoint(const QVector<VPieceNode> &path, int index, const VContainer *data,
                             VSAPoint &point) const
{
    SCASSERT(data != nullptr)

    const QVector<VSAPoint> points = getNodeSAPoints(path, index, data);

    if (points.isEmpty() || points.size() > 1)
    {
        return false;
    }

    point = points.first();
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
bool VPiece::getNotchPreviousSAPoints(const QVector<VPieceNode> &path, int index, const VSAPoint &notchSAPoint,
                                      const VContainer *data, VSAPoint &point) const
{
    SCASSERT(data != nullptr)

    const QVector<VSAPoint> points = getNodeSAPoints(path, index, data);

    if (points.isEmpty())
    {
        return false; // Something wrong
    }

    bool found = false;
    int nodeIndex = points.size()-1;
    do
    {
        const VSAPoint previous = points.at(nodeIndex);
        if (notchSAPoint.toPoint() != previous.toPoint())
        {
            point = previous;
            found = true;
        }
        --nodeIndex;
    } while (nodeIndex >= 0 && !found);

    if (!found)
    {
        return false; // Something wrong
    }
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
int VPiece::getNextNotchSAPoints(const QVector<VPieceNode> &path, int index, const VSAPoint &notchSAPoint,
                                 const VContainer *data, VSAPoint &point) const
{
    SCASSERT(data != nullptr)

    const QVector<VSAPoint> points = getNodeSAPoints(path, index, data);

    if (points.isEmpty())
    {
        return false; // Something wrong
    }

    bool found = false;
    int nodeIndex = 0;
    do
    {
        const VSAPoint next = points.at(nodeIndex);
        if (notchSAPoint.toPoint() != next.toPoint())
        {
            point = next;
            found = true;
        }
        ++nodeIndex;

    } while (nodeIndex < points.size() && !found);

    if (!found)
    {
        return false; // Something wrong
    }
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
bool VPiece::getSeamNotchSAPoint(const VSAPoint &previousSAPoint, const VSAPoint &notchSAPoint,
                                    const VSAPoint &nextSAPoint, const VContainer *data, QPointF &point) const
{
    SCASSERT(data != nullptr)

    QVector<QPointF> ekvPoints;
    const qreal width = ToPixel(GetSAWidth(), *data->GetPatternUnit());

    /* Because method VAbstractPiece::EkvPoint has troubles with edges on the same line we should specially treat such
       cases.
       First check if two edges and seam allowance create parallel lines.
       Second case check if two edges are on a same line geometrically and a notch point has equal SA width.*/
    if (IsEkvPointOnLine(notchSAPoint, previousSAPoint, nextSAPoint)// see issue #665
        || (IsEkvPointOnLine(static_cast<QPointF>(notchSAPoint), static_cast<QPointF>(previousSAPoint),
                             static_cast<QPointF>(nextSAPoint))
            && qAbs(notchSAPoint.GetSABefore(width)
                    - notchSAPoint.GetSAAfter(width)) < VGObject::accuracyPointOnLine))
    {
        QLineF line (notchSAPoint, nextSAPoint);
        line.setAngle(line.angle() + 90);
        line.setLength(VAbstractPiece::MaxLocalSA(notchSAPoint, width));
        ekvPoints.append(line.p2());
    }
    else
    {
        ekvPoints = EkvPoint(previousSAPoint, notchSAPoint, nextSAPoint, notchSAPoint, width);
    }

    if (ekvPoints.isEmpty())
    { // Just in case
        return false; // Something wrong
    }

    if (ekvPoints.size() == 1 || ekvPoints.size() > 2)
    {
        point = ekvPoints.first();
    }
    else if (ekvPoints.size() == 2)
    {
        QLineF line = QLineF(ekvPoints.at(0), ekvPoints.at(1));
        line.setLength(line.length()/2.);
        point = line.p2();
    }
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
bool VPiece::isNotchVisible(const QVector<VPieceNode> &path, int notchIndex) const
{
    if (notchIndex < 0 || notchIndex >= path.size())
    {
        return false;
    }

    const VPieceNode &node = path.at(notchIndex);
    if (node.GetTypeTool() != Tool::NodePoint || !node.isNotch() || node.isExcluded())
    {
        return false;
    }

    if (hasSeamAllowance() && hasSeamAllowanceBuiltIn())
    {
        return true;
    }

    const QVector<CustomSARecord> records = FilterRecords(GetValidRecords());
    if (records.isEmpty())
    {
        return true;
    }

    for (int i = 0; i < records.size(); ++i)
    {
        if (records.at(i).includeType == PiecePathIncludeType::AsCustomSA)
        {
            const int indexStartPoint = VPiecePath::indexOfNode(path, records.at(i).startPoint);
            const int indexEndPoint = VPiecePath::indexOfNode(path, records.at(i).endPoint);
            if (notchIndex > indexStartPoint && notchIndex < indexEndPoint)
            {
                return false;
            }
        }
    }
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createNotch(const QVector<VPieceNode> &path, int previousIndex, int notchIndex,
                                       int nextIndex, const VContainer *data,
                                       const QVector<QPointF> &pathPoints) const
{
    SCASSERT(data != nullptr);

    if (!isNotchVisible(path, notchIndex))
    {
        return QVector<QLineF>();
    }

    VSAPoint notchSAPoint;
    if (!getNotchSAPoint(path, notchIndex, data, notchSAPoint))
    {
        return QVector<QLineF>(); // Something wrong
    }

    VSAPoint previousSAPoint;
    if (!getNotchPreviousSAPoints(path, previousIndex, notchSAPoint, data, previousSAPoint))
    {
        return QVector<QLineF>(); // Something wrong
    }

    VSAPoint nextSAPoint;
    if (!getNextNotchSAPoints(path, nextIndex, notchSAPoint, data, nextSAPoint))
    {
        return QVector<QLineF>(); // Something wrong
    }

    const QVector<QPointF> main_path_points = mainPathPoints(data);
    if (!hasSeamAllowanceBuiltIn())
    {
        QVector<QLineF> lines;
        if (path.at(notchIndex).showNotch() && qApp->Settings()->showSeamAllowances())
        {
            lines += createSeamAllowanceNotch(path, previousSAPoint, notchSAPoint,  nextSAPoint,
                                              data, notchIndex, pathPoints);
        }
        if (!isHideSeamLine()
                && path.at(notchIndex).IsMainPathNode()
                && path.at(notchIndex).getNotchSubType() != NotchSubType::Intersection
                && path.at(notchIndex).showSeamlineNotch())
        {
            lines += createBuiltInSaNotch(path, previousSAPoint, notchSAPoint, nextSAPoint,
                                          data, notchIndex, main_path_points);
        }
        return lines;
    }
    else
    {
        if (path.at(notchIndex).showNotch())
        {
            return createBuiltInSaNotch(path, previousSAPoint, notchSAPoint, nextSAPoint,
                                        data, notchIndex, main_path_points);
        }
        else
        {
            return QVector<QLineF>();
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createSeamAllowanceNotch(const QVector<VPieceNode> &path, VSAPoint &previousSAPoint,
                                                 const VSAPoint &notchSAPoint, VSAPoint &nextSAPoint,
                                                 const VContainer *data, int notchIndex,
                                                 const QVector<QPointF> &pathPoints) const
{
    QPointF seamNotchSAPoint;
    if (!getSeamNotchSAPoint(previousSAPoint, notchSAPoint, nextSAPoint, data, seamNotchSAPoint))
    {
        return QVector<QLineF>(); // Something wrong
    }

    QVector<QLineF> notches;

    const VPieceNode &node = path.at(notchIndex);

    NotchData notchData;
    notchData.type    = node.getNotchType();
    notchData.subType = node.getNotchSubType();
    notchData.length  = ToPixel(node.getNotchLength(), *data->GetPatternUnit());
    notchData.width   = ToPixel(node.getNotchWidth(),  *data->GetPatternUnit());
    notchData.angle   = node.getNotchAngle();
    notchData.count   = node.getNotchCount();


    if (node.getNotchSubType() == NotchSubType::Straightforward)
    {
        QLineF line = QLineF(seamNotchSAPoint, notchSAPoint);
        line.setLength(notchData.length);
        notchData.line  = line;
        notches += createNotches(notchData, pathPoints);
    }
    else if (node.getNotchSubType() == NotchSubType::Bisector)
    {
        const QLineF bigLine1 = createParallelLine(previousSAPoint, notchSAPoint, notchData.width );
        const QLineF bigLine2 = createParallelLine(notchSAPoint, nextSAPoint, notchData.width );

        QLineF edge1 = QLineF(seamNotchSAPoint, bigLine1.p1());
        QLineF edge2 = QLineF(seamNotchSAPoint, bigLine2.p2());

        edge1.setAngle(edge1.angle() + edge1.angleTo(edge2)/2.);
        edge1.setLength(notchData.length);

        notchData.line  = edge1;
        notches += createNotches(notchData, pathPoints);
    }
    else if (node.getNotchSubType() == NotchSubType::Intersection)
    {
        QVector<QPointF> seamPoints;
        pathPoints.isEmpty() ? seamPoints = seamAllowancePoints(data) : seamPoints = pathPoints;

        {
            // After notch
            QLineF line(notchSAPoint, previousSAPoint);
            line.setAngle(line.angle() - 180.0);
            line.setLength(40000.0);

            QVector<QPointF> intersections = VAbstractCurve::CurveIntersectLine(seamPoints, line);
            intersections.removeOne(notchSAPoint);
            if (!intersections.isEmpty())
            {
                line = QLineF(intersections.last(), notchSAPoint);
                line.setLength(notchData.length);
                notchData.line = line;
                notches += createNotches(notchData, pathPoints);
            }
        }


        {
            // Before notch
            QLineF line(notchSAPoint, nextSAPoint);
            line.setAngle(line.angle() - 180.0);
            line.setLength(40000.0);

            QVector<QPointF> intersections = VAbstractCurve::CurveIntersectLine(seamPoints, line);
            intersections.removeOne(notchSAPoint);
            if (!intersections.isEmpty())
            {
                line = QLineF(intersections.last(), notchSAPoint);
                line.setLength(notchData.length);
                notchData.line = line;
                notches += createNotches(notchData, pathPoints);
            }
        }
    }

    return notches;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createBuiltInSaNotch(const QVector<VPieceNode> &path, const VSAPoint &previousSAPoint,
                                             const VSAPoint &notchSAPoint, const VSAPoint &nextSAPoint,
                                             const VContainer *data, int notchIndex,
                                             const QVector<QPointF> &pathPoints) const
{
    QVector<QLineF> notches;

    const VPieceNode &node = path.at(notchIndex);

    QLineF edge1 = QLineF(notchSAPoint, previousSAPoint);
    QLineF edge2 = QLineF(notchSAPoint, nextSAPoint);

    NotchData notchData;
    notchData.type    = node.getNotchType();
    notchData.subType = node.getNotchSubType();
    notchData.length  = ToPixel(node.getNotchLength(), *data->GetPatternUnit());
    notchData.width   = ToPixel(node.getNotchWidth(), *data->GetPatternUnit());
    notchData.angle   = node.getNotchAngle();
    notchData.count   = node.getNotchCount();

    edge1.setAngle(edge1.angle() + edge1.angleTo(edge2)/2.);
    edge1.setLength(notchData.length);
    notchData.line = edge1;
    notches += createNotches(notchData, pathPoints);

    return notches;
}

//---------------------------------------------------------------------------------------------------------------------
int VPiece::IsCSAStart(const QVector<CustomSARecord> &records, quint32 id)
{
    for (int i = 0; i < records.size(); ++i)
    {
        if (records.at(i).startPoint == id)
        {
            return i;
        }
    }

    return -1;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createSlitNotch(NotchData notchData, const QVector<QPointF> &pathPoints) const
{
    QLineF refline = QLineF(notchData.line);
    qreal  angle   = notchData.angle;
    qreal  offset  = notchData.offset;

    QLineF line = createParallelLine(refline.p1(), refline.p2(), offset);
    line.setAngle(line.angle() + angle);

    QVector<QLineF> lines;
    lines.append(findIntersection(pathPoints, QLineF(line.p2(), line.p1())));
    return lines;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createTNotch(NotchData notchData, const QVector<QPointF> &pathPoints) const
{
    QLineF refline = QLineF(notchData.line);
    qreal length   = notchData.length;
    qreal width    = notchData.width;
    qreal angle    = notchData.angle;
    qreal offset   = notchData.offset;

    QLineF tempLine = createParallelLine(refline.p1(), refline.p2(), offset);
    tempLine.setAngle(tempLine.angle() + angle);
    tempLine = findIntersection(pathPoints, QLineF(tempLine.p2(), tempLine.p1()));
    QLineF line = QLineF(tempLine.p2(), tempLine.p1());
    line.setLength(length);

    QPointF p1;
    {
        QLineF tempLine = QLineF(line.p2(), line.p1());
        tempLine.setAngle(tempLine.angle() - 90);
        tempLine.setLength(width  * 0.75 / 2);
        p1 = tempLine.p2();
    }

    QPointF p2;
    {
        QLineF tempLine = QLineF(line.p2(), line.p1());
        tempLine.setAngle(tempLine.angle() + 90);
        tempLine.setLength(width * 0.75 / 2);
        p2 = tempLine.p2();
    }

    QVector<QLineF> lines;
    lines.append(line);
    lines.append(QLineF(p1, p2));
    return lines;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createUNotch(const NotchData notchData, const QVector<QPointF> &pathPoints) const
{
    QLineF refline = QLineF(notchData.line);
    qreal length   = notchData.length;
    qreal width    = notchData.width;
    qreal angle    = notchData.angle;
    qreal offset   = notchData.offset;

    QLineF centerLine = createParallelLine(refline.p1(), refline.p2(), offset);

    QLineF line1 = createParallelLine(centerLine.p1(), centerLine.p2(), width / 2.);
    line1.setLength(length / 2.);
    line1.setAngle(line1.angle() + angle);

    QLineF line2 = createParallelLine(centerLine.p1(), centerLine.p2(), - width / 2.);
    line2.setLength(length / 2.);
    line2.setAngle(line2.angle() + angle);

    centerLine.setLength(length / 2.);
    centerLine.setAngle(centerLine.angle() + angle);

    VArc arc(VPointF(centerLine.p2()), width / 2., QLineF(centerLine.p2(), line2.p2()).angle(), QLineF(centerLine.p2(), line1.p2()).angle());

    QVector<QLineF> lines;
    lines.append(arc.getSegments());
    lines.append(findIntersection(pathPoints, QLineF(line1.p2(), line1.p1())));
    lines.append(findIntersection(pathPoints, QLineF(line2.p2(), line2.p1())));
    return lines;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createVInternalNotch(NotchData notchData, const QVector<QPointF> &pathPoints) const
{
    QLineF refline = QLineF(notchData.line);
    qreal length   = notchData.length;
    qreal width    = notchData.width;
    qreal angle    = notchData.angle;
    qreal offset   = notchData.offset;

    QLineF tempLine = createParallelLine(refline.p1(), refline.p2(), offset);
    tempLine.setAngle(tempLine.angle() + angle);
    tempLine = findIntersection(pathPoints, QLineF(tempLine.p2(), tempLine.p1()));
    QLineF line = QLineF(tempLine.p2(), tempLine.p1());
    line.setLength(length);

    QPointF p1;
    {
        QLineF tempLine = QLineF(line.p2(), line.p1());
        tempLine.setAngle(tempLine.angle() - 90);
        tempLine.setLength(width / 2);
        p1 = tempLine.p2();
    }

    QPointF p2;
    {
        QLineF tempLine = QLineF(line.p2(), line.p1());
        tempLine.setAngle(tempLine.angle() + 90);
        tempLine.setLength(width / 2);
        p2 = tempLine.p2();
    }

    QVector<QLineF> lines;
    lines.append(QLineF(line.p1(), p2));
    lines.append(QLineF(line.p1(), p1));
    return lines;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createVExternalNotch(NotchData notchData, const QVector<QPointF> &pathPoints) const
{
    QLineF refline = QLineF(notchData.line);
    qreal width    = notchData.width;
    qreal angle    = notchData.angle;
    qreal offset   = notchData.offset;

    QLineF line = createParallelLine(refline.p1(), refline.p2(), offset);
    line.setAngle(line.angle() + angle);

    QPointF p1;
    {
        QLineF tempLine = QLineF(line.p1(), line.p2());
        tempLine.setAngle(tempLine.angle() - 90);
        tempLine.setLength(width / 2);
        p1 = tempLine.p2();
    }

    QPointF p2;
    {
        QLineF tempLine = QLineF(line.p1(), line.p2());
        tempLine.setAngle(tempLine.angle() + 90);
        tempLine.setLength(width / 2);
        p2 = tempLine.p2();
    }

    QVector<QLineF> lines;
    lines.append(findIntersection(pathPoints, QLineF(line.p2(), p2)));
    lines.append(findIntersection(pathPoints, QLineF(line.p2(), p1)));
    return lines;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createCastleNotch(const NotchData notchData, const QVector<QPointF> &pathPoints) const
{
    QLineF refline = notchData.line;
    qreal width    = notchData.width;
    qreal angle    = notchData.angle;
    qreal offset   = notchData.offset;

    QLineF line = createParallelLine(refline.p1(), refline.p2(), offset);

    QLineF line1 = createParallelLine(line.p1(), line.p2(), width / 2.);
    line1.setAngle(line1.angle() + angle);
    QLineF line2 = createParallelLine(line.p1(), line.p2(), -width / 2.);
    line2.setAngle(line2.angle() + angle);

    QVector<QLineF> lines;
    lines.append(QLineF(line1.p2(), line2.p2()));
    lines.append(findIntersection(pathPoints, QLineF(line1.p2(), line1.p1())));
    lines.append(findIntersection(pathPoints, QLineF(line2.p2(), line2.p1())));
    return lines;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createDiamondNotch(NotchData notchData, const QVector<QPointF> &pathPoints) const
{
    //QLineF refline = notchData.line;
    //qreal length    = notchData.length;
    //qreal width    = notchData.width;
    qreal angle    = notchData.angle;
    //qreal offset   = notchData.offset;

    QVector<QLineF> lines;
    lines += createVExternalNotch(notchData, pathPoints);
    notchData.angle = angle - 180;
    lines += createVExternalNotch(notchData, pathPoints);
    return lines;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QLineF> VPiece::createNotches(NotchData notchData, const QVector<QPointF> &pathPoints) const
{
    int count            = notchData.count;
    NotchType type       = notchData.type;
    NotchSubType subType = notchData.subType;
    qreal width          = notchData.width;

    QVector<QLineF> notches;

    if (subType == NotchSubType::Straightforward)
    {
        switch (type)
        {
            case NotchType::TNotch:
            {
                switch (count)
                {
                    case 2:
                        notchData.offset = width * .625;
                        notches += createTNotch(notchData, pathPoints);
                        notchData.offset = -(width * .625);
                        notches += createTNotch(notchData, pathPoints);
                        break;
                    case 3:
                        notchData.offset = 0;
                        notches += createTNotch(notchData, pathPoints);
                        notchData.offset = width * 1.25;
                        notches += createTNotch(notchData, pathPoints);
                        notchData.offset = -(width * 1.25);
                        notches += createTNotch(notchData, pathPoints);
                        break;
                    case 1:
                    default:
                        notchData.offset = 0;
                        notches += createTNotch(notchData, pathPoints);
                        break;
                }
                break;
            case NotchType::UNotch:
                switch (count)
                {
                    case 2:
                        notchData.offset = width * .625;
                        notches += createUNotch(notchData, pathPoints);
                        notchData.offset = -(width * .625);
                        notches += createUNotch(notchData, pathPoints);
                        break;
                    case 3:
                        notchData.offset = 0;
                        notches += createUNotch(notchData, pathPoints);
                        notchData.offset = width * 1.375;
                        notches += createUNotch(notchData, pathPoints);
                        notchData.offset = -(width * 1.375);
                        notches += createUNotch(notchData, pathPoints);
                        break;
                    case 1:
                    default:
                        notchData.offset = 0;
                        notches += createUNotch(notchData, pathPoints);
                        break;
                }
                break;
            case NotchType::VInternal:
                switch (count)
                {
                    case 2:
                        notchData.offset = width * .625;
                        notches += createVInternalNotch(notchData, pathPoints);
                        notchData.offset = -(width * .625);
                        notches += createVInternalNotch(notchData, pathPoints);
                        break;
                    case 3:
                        notchData.offset = 0;
                        notches += createVInternalNotch(notchData, pathPoints);
                        notchData.offset = width * 1.25;
                        notches += createVInternalNotch(notchData, pathPoints);
                        notchData.offset = -(width * 1.25);
                        notches += createVInternalNotch(notchData, pathPoints);
                        break;
                    case 1:
                    default:
                        notchData.offset = 0;
                        notches += createVInternalNotch(notchData, pathPoints);
                        break;
                }
                break;
            case NotchType::VExternal:
                switch (count)
                {
                    case 2:
                        notchData.offset = width * .625;
                        notches += createVExternalNotch(notchData, pathPoints);
                        notchData.offset = -(width * .625);
                        notches += createVExternalNotch(notchData, pathPoints);
                        break;
                    case 3:
                        notchData.offset = 0;
                        notches += createVExternalNotch(notchData, pathPoints);
                        notchData.offset = width * 1.25;
                        notches += createVExternalNotch(notchData, pathPoints);
                        notchData.offset = -(width * 1.25);
                        notches += createVExternalNotch(notchData, pathPoints);
                        break;
                    case 1:
                    default:
                        notchData.offset = 0;
                        notches += createVExternalNotch(notchData, pathPoints);
                        break;
                }
                break;
            case NotchType::Castle:
                switch (count)
                {
                    case 2:
                        notchData.offset = width * .625;
                        notches += createCastleNotch(notchData, pathPoints);
                        notchData.offset = -(width * .625);
                        notches += createCastleNotch(notchData, pathPoints);
                        break;
                    case 3:
                        notchData.offset = 0;
                        notches += createCastleNotch(notchData, pathPoints);
                        notchData.offset = width * 1.375;
                        notches += createCastleNotch(notchData, pathPoints);
                        notchData.offset = -(width * 1.375);
                        notches += createCastleNotch(notchData, pathPoints);
                        break;
                    case 1:
                    default:
                        notchData.offset = 0;
                        notches += createCastleNotch(notchData, pathPoints);
                        break;
                }
                break;
                case NotchType::Diamond:
                    switch (count)
                    {
                        case 2:
                            notchData.offset = width * .625;
                            notches += createDiamondNotch(notchData, pathPoints);
                            notchData.offset = -(width * .625);
                            notches += createDiamondNotch(notchData, pathPoints);
                            break;
                        case 3:
                            notchData.offset = 0;
                            notches += createDiamondNotch(notchData, pathPoints);
                            notchData.offset = width * 1.375;
                            notches += createDiamondNotch(notchData, pathPoints);
                            notchData.offset = -(width * 1.375);
                            notches += createDiamondNotch(notchData, pathPoints);
                            break;
                        case 1:
                        default:
                            notchData.offset = 0;
                            notches += createDiamondNotch(notchData, pathPoints);
                            break;
                    }
                    break;
            case NotchType::Slit:
            default:
                switch (count)
                {
                    case 2:
                        notchData.offset = width * .625;
                        notches += createSlitNotch(notchData, pathPoints);
                        notchData.offset = -(width * .625);
                        notches += createSlitNotch(notchData, pathPoints);
                        break;
                    case 3:
                        notchData.offset = 0;
                        notches += createSlitNotch(notchData, pathPoints);
                        notchData.offset = width * 1.25;
                        notches += createSlitNotch(notchData, pathPoints);
                        notchData.offset = -(width * 1.25);
                        notches += createSlitNotch(notchData, pathPoints);
                        break;
                    case 1:
                    default:
                        notchData.offset = 0;
                        notches += createSlitNotch(notchData, pathPoints);
                        break;
                }
            }
        }
    }
    else
    {
        notchData.offset = 0;
        notches += createSlitNotch(notchData, pathPoints);
    }

    return notches;
}

QLineF VPiece::findIntersection(const QVector<QPointF> &pathPoints, const QLineF &line) const
{
    QLineF tempLine = line;
    tempLine.setLength(tempLine.length()*1.5);
    QVector<QPointF> intersections = VAbstractCurve::CurveIntersectLine(pathPoints, tempLine);
    if (!intersections.isEmpty())
    {
        return QLineF(line.p1(), intersections.last());
    }

    return line;
}
