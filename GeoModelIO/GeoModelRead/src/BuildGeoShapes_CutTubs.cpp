/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/*
 * Created on: March, 2026
 * Author: Bandieramonte Marilena <marilena.bandieramonte@cern.ch>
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
    std::cout<<"BuildGeoShapes_CutTubs::buildShape "<<std::endl;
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
    std::cout<<"BuildGeoShapes_CutTubs::buildShape 1"<<std::endl;
  const double MLowNorm_x = GeoModelHelpers::variantHelper::getFromVariant_Double(row[7], "CutTubs:lowNormX");
  const double MLowNorm_y = GeoModelHelpers::variantHelper::getFromVariant_Double(row[8], "CutTubs:lowNormY");
  const double MLowNorm_z = GeoModelHelpers::variantHelper::getFromVariant_Double(row[9], "CutTubs:lowNormZ");
  const double MHighNorm_x = GeoModelHelpers::variantHelper::getFromVariant_Double(row[10], "CutTubs:highNormX");
  const double MHighNorm_y = GeoModelHelpers::variantHelper::getFromVariant_Double(row[11], "CutTubs:highNormY");
  const double MHighNorm_z = GeoModelHelpers::variantHelper::getFromVariant_Double(row[12], "CutTubs:highNormZ");
    std::cout<<"BuildGeoShapes_CutTubs::buildShape 2"<<std::endl;
  GeoTrf::Vector3D lowNorm={MLowNorm_x, MLowNorm_y, MLowNorm_z};
  GeoTrf::Vector3D highNorm={MHighNorm_x, MHighNorm_y, MHighNorm_z};
    std::cout<<"BuildGeoShapes_CutTubs::buildShape 3 "<<std::endl;
  auto shape = make_intrusive<GeoCutTubs>(RMin, RMax, ZHalfLength, SPhi, DPhi,lowNorm, highNorm );
    std::cout<<"BuildGeoShapes_CutTubs::buildShape 4"<<std::endl;

  storeBuiltShape(shapeId, std::move(shape));
    std::cout<<"BuildGeoShapes_CutTubs::buildShape 5"<<std::endl;
}
}
