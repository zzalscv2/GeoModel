/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOGEOMETRYGENERIC_GEOLINEGENERIC_H
#define GEOGEOMETRYGENERIC_GEOLINEGENERIC_H

#include "GeoModelKernel/GeoDefinitions.h"
#include "GeoGeometryGeneric/GeoSurfaceGeneric.h"

class GeoLineGeneric
{
 public:
  //    Constructor for the GENERIC LINE describing non-trivial surface-surface intersection
  GeoLineGeneric(GeoEdgeGenericIndex index, GeoTrf::Vector3D point, GeoTrf::Vector3D vect, size_t type = 0, double rad = -1., bool inverted = false);
  
  //    Default constructor
  GeoLineGeneric(){};

  //    Returns the line index ( derived from id of generating surfaces )
  GeoEdgeGenericIndex index() const { return m_index; }

  //    Returns the line type ( 0 straight line, 1 circle, 2 ellipse, ... )
  size_t type() const { return m_lineType; }
 
  //    Returns the surface normal / axis direction for curved
  GeoTrf::Vector3D refVector() const { return m_vector; }
  
  //    Returns the ref.point / centre for curved
  GeoTrf::Vector3D refPoint() const { return m_point; }
  
  //    Returns the radius ( meaningful for cylinder only )
  double radius() const { return m_radius; }

  //    inverted normal for curved
  bool inverted() const { return m_inverted; }

  void dumpInfo() const;
  
 protected:
  
  GeoEdgeGenericIndex m_index{GeoEdgeGenericIndex(0,0)};
  size_t m_lineType{0};
  GeoTrf::Vector3D m_point{GeoTrf::Vector3D(0.,0.,0.)};
  GeoTrf::Vector3D m_vector{GeoTrf::Vector3D(0.,0.,1.)};
  double m_radius{-1.};
  bool m_inverted{false};
  
  double m_tolerance{1.e-5};
};

#endif
