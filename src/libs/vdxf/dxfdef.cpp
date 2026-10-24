//---------------------------------------------------------------------------------------------------------------------
//  @file   dxfdef.cpp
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
//  @file   dxfdef.cpp
//  @author Valentina Zhuravska <zhuravska19(at)gmail.com>
//  @date   29 Jun, 2015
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

#include "dxfdef.h"

    const QString eos_place_holder     = QStringLiteral("%&?_?&%"); /// End of string place holder
    const QString dxf_layer_tag        = QStringLiteral("8");       /// DXF group code for layer name

    const QString dxf_default_layer    = QStringLiteral("0");       /// Default DXF layer
    const QString aama_layer_cut       = QStringLiteral("1");       /// AAMA boundary / cut line
    const QString aama_layer_notch     = QStringLiteral("4");       /// AAMA notch
    const QString aama_layer_mirror    = QStringLiteral("6");       /// AAMA mirror
    const QString aama_layer_grainline = QStringLiteral("7");       /// AAMA grainline
    const QString aama_layer_internal  = QStringLiteral("8");       /// AAMA internal draw line
    const QString aama_layer_cutout    = QStringLiteral("11");      /// AAMA internal cutout
    const QString aama_layer_drill     = QStringLiteral("13");      /// AAMA drill
    const QString aama_layer_sew       = QStringLiteral("14");      /// AAMA sew / seam line
    const QString aama_layer_drill2    = QStringLiteral("15");      /// AAMA drill
    const QString aama_layer_text      = QStringLiteral("19");      /// AAMA global text
