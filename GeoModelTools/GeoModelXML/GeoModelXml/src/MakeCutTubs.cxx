/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Automatically generated code from /home/hessey/prog/gmx2geo/makeshape
#include "GeoModelXml/shape/MakeCutTubs.h"
#include <xercesc/dom/DOM.hpp>
#include "GeoModelKernel/RCBase.h"
#include "GeoModelKernel/GeoCutTubs.h"
#include "GeoModelXml/StringWrappers.h"
#include "GeoModelXml/GmxUtil.h"

#include <array>

using namespace xercesc;
using namespace GeoXML;

GeoIntrusivePtr<RCBase> MakeCutTubs::make(const xercesc::DOMElement *element, GmxUtil &gmxUtil) const {
    constexpr std::size_t nParams = 11;
    
    static const std::array<std::string, nParams> parName {"rmin", "rmax", "zhalflength", "sphi", "dphi", "plowNorm.x", "plowNorm.y", "plowNorm.z",  "phighNorm.x", "phighNorm.y", "phighNorm.z"};
    const std::array<double, nParams> p{fetchAttributes(gmxUtil, *element, parName)};
    GeoTrf::Vector3D low={p[5], p[6], p[7]};
    GeoTrf::Vector3D high={p[8], p[9], p[10]};
    return const_pointer_cast(cacheShape(make_intrusive<GeoCutTubs>(p[0], p[1], p[2], p[3], p[4], low, high)));
}
