/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOGEOMETRYGENERIC_GEOSHAPEGENERIC_H
#define GEOGEOMETRYGENERIC_GEOSHAPEGENERIC_H

#include "GeoGeometryGeneric/GeoBoundSurfaceGeneric.h"
#include "GeoGeometryGeneric/GeoVertexGeneric.h"
#include "GeoGeometryGeneric/GeoIntersectionGeneric.h"
#include "GeoModelKernel/GeoDefinitions.h"
#include "GeoModelKernel/GeoShape.h"

typedef std::vector< size_t >  boundaryLoopByIndex;
typedef std::pair< size_t , boundaryLoopByIndex >  surfaceBoundsByIndex;   

class GeoShapeGeneric 
{
 public:
  //    Constructor for the GENERIC SHAPE
  //    defined as a set of generic surfaces, with surface bounds defined by ordering of adjacent (generic) surfaces
  //    multiple loop definition for the same surface admitted
  GeoShapeGeneric (std::vector< GeoSurfaceGeneric > surfaces, std::vector< surfaceBoundsByIndex > bounds);

  // copy constructor
  GeoShapeGeneric (const GeoShapeGeneric& gsg);

  // default constructor
  GeoShapeGeneric() {}

  // on bound surface method
  //bool onBoundSurface(size_t iSurface, GeoTrf::Vector3D xyz );
  
  // inside shape method
  bool insideShape( GeoTrf::Vector3D xyz ); 

  // inside shape method, returning distance to nearest boundary intersection along input direction
  bool insideShape( GeoTrf::Vector3D xyz, const GeoTrf::Vector3D testDir, std::shared_ptr<GeoNavigationPoint>& gnp );

  // volume calculation ( returns negative when non-calculable )
  double volumePrimary();

  // bound surface representing shape projection
  GeoBoundSurfaceGeneric projection( GeoSurfaceGeneric target );

  // bound surface representing shape footprint ( intersection with target surface )
  GeoBoundSurfaceGeneric footprint( GeoSurfaceGeneric target );

  // boundary surfaces
  std::vector< GeoBoundSurfaceGeneric > boundarySurfaces() const { return m_surfaces; }

  // boundary surfaces by local index
  std::vector< surfaceBoundsByIndex >  boundsByIndex() const { return m_boundsByIndex; }

  std::vector< GeoVertexGeneric> vertices() const { return m_vertices; }

  // check of internal consistency: collects vertices and edges 
  bool isValid(); 

 private:
  // collect intersection with bound surfaces along path
  GeoNavigationLine intersectBounds(GeoTrf::Vector3D xyz, GeoTrf::Vector3D probe); 
  GeoNavigationLine intersectBounds(GeoTrf::Vector3D xyz); 
 
  
 protected:
  //virtual ~GeoShapeGeneric() = default;
 
  std::vector< GeoBoundSurfaceGeneric > m_surfaces;
  std::vector< GeoVertexGeneric > m_vertices;

  // list of edge

  std::vector< surfaceBoundsByIndex >  m_boundsByIndex;      // to facilitate polyhedrization & debugging

  double m_tolerance{1.e-5};
  GeoTrf::Vector3D m_navigationAxis{GeoTrf::Vector3D(0.,0.,1.)};
};

#endif
