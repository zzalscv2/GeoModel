/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/*
 * BuildGeoShapes_CutTubs.h
 *
 * Created on: March, 2026
 * Author: Marilena Bandieramonte <marilena.bandieramonte@cern.ch>
 *
 */

#ifndef GEOMODELREAD_BuildGeoShapes_CutTubs_H
#define GEOMODELREAD_BuildGeoShapes_CutTubs_H

#include "GeoModelRead/BuildGeoShapes.h"

#include <vector>
#include <variant>

namespace GeoModelIO {

class BuildGeoShapes_CutTubs : public BuildGeoShapes {
    public:
      /** @brief Constructor taking all defined entries in the database
       *         to construct GeoCutTubss */
      BuildGeoShapes_CutTubs(DBRowsList&& allTubsData);
    private:
      void buildShape(const DBRowEntry row) override;
};
}
#endif
