/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOGEOMETRYGENERIC_GEOVERTEXGENERIC_H
#define GEOGEOMETRYGENERIC_GEOVERTEXGENERIC_H

#include "GeoGeometryGeneric/GeoSurfaceGeneric.h"
#include "GeoModelKernel/GeoDefinitions.h"

struct PhiBeacon{
  // additional information to distinguish between multiple intersections on a curved surface
  double phiRef{0.};
  int index{-1};  // index of reference curved surface
  PhiBeacon( int sfIndex, double phi ) {
    index = sfIndex;
    phiRef = phi;
  }
  PhiBeacon(){}
};

class GeoVertexGeneric 
{
 public:
  //    Constructor for the GENERIC VERTEX ( oriented )
  //    base definition : triplet of adjacent generic surfaces (top,adjacent,hit surface)
  
  GeoVertexGeneric( GeoVertexGenericIndex index, GeoTrf::Vector3D position); 

  GeoVertexGenericIndex index() { return m_index; } 
  
  GeoTrf::Vector3D position() { return m_position; }

  PhiBeacon        phiRefCurved() { return m_phiRef; }
  void             setPhiRef( PhiBeacon phiInput ) { m_phiRef = phiInput; }
		   
 protected:

  GeoVertexGenericIndex  m_index;
  GeoTrf::Vector3D       m_position{GeoTrf::Vector3D(1.e5,1.e5,1.e5)};
  PhiBeacon              m_phiRef;


};


class GS_vertex: public GeoVertexGeneric
{
 public:
  //    Constructor for the GENERIC VERTEX ( oriented ) with decorations needed for processing of complex (boolean) shapes

  GS_vertex( GeoVertexGeneric vx ); 
  
 protected:

  std::vector< GeoVertexGenericIndex >  m_edgeFlow;   // to keep trace of valid intersections
  
};


#endif
