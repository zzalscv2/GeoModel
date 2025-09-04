/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOGEOMETRYGENERIC_GEOBOUNDSURFACEGENERIC_H
#define GEOGEOMETRYGENERIC_GEOBOUNDSURFACEGENERIC_H

#include "GeoSurfaceGeneric.h"
#include "GeoEdgeGeneric.h"
#include "GeoNavigation.h"
#include "GeoModelKernel/GeoDefinitions.h"

typedef std::vector <GeoSurfaceGeneric>  boundaryLoop;

class GeoBoundSurfaceGeneric : public GeoSurfaceGeneric 
{
 public:
  //    Constructor for a bound GENERIC SURFACE via definition of an ordered loop of adjacent surfaces
  //    bounds ( edges ) defined as intersections of 2 generic surfaces: may not have an analytical description
  //    
  GeoBoundSurfaceGeneric (const GeoSurfaceGeneric gs, std::vector < boundaryLoop > adjacent_surfaces, std::vector< GeoVertexGeneric>& vtx);
  GeoBoundSurfaceGeneric (const GeoSurfaceGeneric gs, boundaryLoop adjacent_surfaces, std::vector< GeoVertexGeneric>& vtx);

  // navigation 
  bool insideBounds( GeoTrf::Vector3D xyz ) const;

  // area delimited by edges
  double area() const;

  // pertinent for curved surfaces 
  bool volume( double& vol) const;

  std::vector<GeoEdgeGeneric> edges() const { return m_edges; }

  GeoNavigationLine intersectEdges(GeoTrf::Vector3D xyz, GeoTrf::Vector3D vec) const;
  GeoNavigationLine intersectEdges(GeoTrf::Vector3D xyz) const;

  void dumpBounds() const;

 private:
  
  GeoTrf::Vector3D findPerpendicularDirection() const;
  GeoTrf::Vector3D findAngularDirection() const;
  
 protected:

  std::vector<GeoEdgeGeneric> m_edges;
  
};

#endif
