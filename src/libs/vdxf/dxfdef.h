//---------------------------------------------------------------------------------------------------------------------
//  @file   dxfdef.h
//  @author Douglas S Caskey
//  @date   8 Jul, 2026
//
//  @brief
//  @copyright
//  This source code is part of the Seamly2D project, a pattern making
//  program to create and model patterns of clothing.
//  Copyright (C) 2017-2026 Seamly2D project
//  <https://github.com/fashionfreedom/seamly2d> All Rights Reserved.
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
// ---------------------------------------------------------------------------------------------------------------------

//---------------------------------------------------------------------------------------------------------------------
//  @file   dxfdef.h
//  @author Valentina Zhuravska <zhuravska19(at)gmail.com>
//  @date   31 Aug, 2015
//
//   @brief
//   @copyright
//   This source code is part of the Valentina project, a pattern making
//   program, whose allow create and modeling patterns of clothing.
//   Copyright (C) 2013-2015 Valentina project
//   <https://bitbucket.org/dismine/valentina> All Rights Reserved.
//
//   Valentina is free software: you can redistribute it and/or modify
//   it under the terms of the GNU General Public License as published by
//   the Free Software Foundation, either version 3 of the License, or
//   (at your option) any later version.
//
//   Valentina is distributed in the hope that it will be useful,
//   but WITHOUT ANY WARRANTY; without even the implied warranty of
//   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//   GNU General Public License for more details.
//
//   You should have received a copy of the GNU General Public License
//   along with Valentina.  If not, see <http://www.gnu.org/licenses/>.
//---------------------------------------------------------------------------------------------------------------------

 #ifndef DXFDEF_H
 #define DXFDEF_H

 #include <QString>
 #include <QtGlobal>

 #ifdef Q_CC_MSVC
     #include <ciso646>
 #endif /* Q_CC_MSVC */

 enum class VarMeasurement : unsigned char { English=0, Metric=1 };

 //Default drawing units for AutoCAD DesignCenter blocks:
 enum class VarInsunits : unsigned char { Inches=1, Millimeters=4, Centimeters=5 };

 /// Helps mark end of string. See VDxfEngine::drawTextItem for more details
 extern const QString eos_place_holder;

 /// DXF group code for layer name
 extern const QString dxf_layer_tag;

 /// Standard AAMA/ASTM DXF layer identifiers
 extern const QString dxf_default_layer;
 extern const QString aama_layer_cut;
 extern const QString aama_layer_notch;
 extern const QString aama_layer_mirror;
 extern const QString aama_layer_grainline;
 extern const QString aama_layer_internal;
 extern const QString aama_layer_cutout;
 extern const QString aama_layer_sew;
 extern const QString aama_layer_drill;
 extern const QString aama_layer_drill2;

 extern const QString aama_layer_text;

 Q_REQUIRED_RESULT static inline bool DL_FuzzyComparePossibleNulls(double p1, double p2);
 static inline bool DL_FuzzyComparePossibleNulls(double p1, double p2)
 {
     if(qFuzzyIsNull(p1))
     {
         return qFuzzyIsNull(p2);
     }
     else if(qFuzzyIsNull(p2))
     {
         return false;
     }
     else
     {
         return qFuzzyCompare(p1, p2);
     }
 }

 #endif // DXFDEF_H
