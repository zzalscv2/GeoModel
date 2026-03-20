/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/*
 * Created on: March, 2026
 * Author: Marilena Bandieramonte <marilena.bandieramonte@cern.ch>
 */

#include "BuildGeoShapes_CutTubs.h"

#include "GeoModelKernel/GeoCutTubs.h"
#include "GeoModelHelpers/variantHelpers.h"

#include <vector>
#include <iostream>

namespace GeoModelIO {

BuildGeoShapes_CutTubs::BuildGeoShapes_CutTubs(DBRowsList&& allTubsData):
    BuildGeoShapes{GeoCutTubs::getClassType(), std::move(allTubsData)}{}

void BuildGeoShapes_CutTubs::buildShape(const DBRowEntry row) {
  // === get shape numeric data from the DB row
  // shape ID
  const int shapeId = GeoModelHelpers::variantHelper::getFromVariant_Int(row[0], "CutTubs:shapeID");
  // shape volume
  const double shapeVolume = GeoModelHelpers::variantHelper::getFromVariant_Double(row[1], "CutTubs:shapeVolume");
  // shape parameters
  const double RMin = GeoModelHelpers::variantHelper::getFromVariant_Double(row[2], "CutTubs:RMin");
  const double RMax = GeoModelHelpers::variantHelper::getFromVariant_Double(row[3], "CutTubs:RMax");
  const double ZHalfLength = GeoModelHelpers::variantHelper::getFromVariant_Double(row[4], "CutTubs:ZHalfLength");
  const double SPhi = GeoModelHelpers::variantHelper::getFromVariant_Double(row[5], "CutTubs:SPhi");
  const double DPhi = GeoModelHelpers::variantHelper::getFromVariant_Double(row[6], "CutTubs:DPhi");
  const double PLowNorm_x= GeoModelHelpers::variantHelper::getFromVariant_Double(row[7], "CutTubs:PLowNorm.x()");
  const double PLowNorm_y= GeoModelHelpers::variantHelper::getFromVariant_Double(row[8], "CutTubs:PLowNorm.y()");
  const double PLowNorm_z= GeoModelHelpers::variantHelper::getFromVariant_Double(row[9], "CutTubs:PLowNorm.z()");
  const double PHighNorm_x= GeoModelHelpers::variantHelper::getFromVariant_Double(row[10], "CutTubs:PHighNorm.x()");
  const double PHighNorm_y= GeoModelHelpers::variantHelper::getFromVariant_Double(row[11], "CutTubs:PHighNorm.y()");
  const double PHighNorm_z= GeoModelHelpers::variantHelper::getFromVariant_Double(row[12], "CutTubs:PHighNorm.z()");
 
    
  GeoTrf::Vector3D PLowNorm= GeoTrf::Vector3D {PLowNorm_x, PLowNorm_y, PLowNorm_z};
  GeoTrf::Vector3D PHighNorm= GeoTrf::Vector3D {PHighNorm_x, PHighNorm_y, PHighNorm_z};
    
  auto shape = make_intrusive<GeoCutTubs>(RMin, RMax, ZHalfLength, SPhi, DPhi,PLowNorm, PHighNorm );

    
    GeoTrf::Vector3D  m_pLowNorm{0., 0., 0.};
    GeoTrf::Vector3D  m_pHighNorm{0., 0., 0.};
  storeBuiltShape(shapeId, std::move(shape));
}
}


