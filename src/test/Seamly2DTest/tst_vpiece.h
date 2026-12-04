/***************************************************************************
 *                                                                         *
 *   Copyright (C) 2017  Seamly, LLC                                       *
 *                                                                         *
 *   https://github.com/fashionfreedom/seamly2d                             *
 *                                                                         *
 ***************************************************************************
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
 **************************************************************************

 ************************************************************************
 **
 **  @file   tst_vdetail.h
 **  @author Roman Telezhynskyi <dismine(at)gmail.com>
 **  @date   9 1, 2016
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentine project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2016 Seamly2D project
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

#ifndef TST_VDETAIL_H
#define TST_VDETAIL_H

#include "../vtest/abstracttest.h"

class TST_VPiece : public AbstractTest
{
    Q_OBJECT
public:
    explicit TST_VPiece(QObject *parent = nullptr);

private slots:
    void ClearLoop();
    void Issue620();
    void FoldLineEndStrings_data() const;
    void FoldLineEndStrings() const;
    void FoldLineNodeIndexes_data() const;
    void FoldLineNodeIndexes() const;
    void CurveBetweenFoldLineEnds_data() const;
    void CurveBetweenFoldLineEnds() const;
    void FoldLineSetsSeamAllowanceToZero() const;
    void FoldLineHasNoSeamAllowance() const;
    void FoldLineThroughPointHasNoSeamAllowance() const;
    void FoldLineRunsBeginToEnd_data() const;
    void FoldLineRunsBeginToEnd() const;
    void SwappedFoldLineMarksMakeNoFoldLine_data() const;
    void SwappedFoldLineMarksMakeNoFoldLine() const;
    void FoldLineNodeAttributeIsRead() const;
    void FoldLineNodeAttributeSchema_data() const;
    void FoldLineNodeAttributeSchema() const;
    void FoldLineOnCutLine_data() const;
    void FoldLineOnCutLine() const;
    void FoldLineOnCutLineKeepsFoldLineWithoutRun() const;
    void CutLineOpensAtFoldLine_data() const;
    void CutLineOpensAtFoldLine() const;
    void OpenAtFoldLineKeepsLineWithoutRun() const;
    void OpenAtFoldLineRemovesLongestRun() const;
    void FoldLineGraphicPlacesArrowAndLabel_data() const;
    void FoldLineGraphicPlacesArrowAndLabel() const;
    void FoldLineGraphicNeedsFoldLineAndOutline() const;
    void FoldLineArrowHeadSize_data() const;
    void FoldLineArrowHeadSize() const;
    void FoldLineGraphicMapsUpright() const;
    void FoldLineGraphicUsesFormulas() const;
    void FoldLineLabelReadsBottomToTop_data() const;
    void FoldLineLabelReadsBottomToTop() const;
    void FlippedFoldLineLabelMovesOnly() const;
    void FoldLineLabelFitsRoom() const;

private:
    Q_DISABLE_COPY(TST_VPiece)
};

#endif // TST_VDETAIL_H
