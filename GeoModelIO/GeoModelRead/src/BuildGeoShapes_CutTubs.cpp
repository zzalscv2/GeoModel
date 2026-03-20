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
  
  auto shape = make_intrusive<GeoCutTubs>(RMin, RMax, ZHalfLength, SPhi, DPhi);

  storeBuiltShape(shapeId, std::move(shape));
}
}
