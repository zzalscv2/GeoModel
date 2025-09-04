/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOGEOMETRYGENERIC_GEOINTERSECTIONGENERIC_H
#define GEOGEOMETRYGENERIC_GEOINTERSECTIONGENERIC_H

#include "GeoGeometryGeneric/GeoEdgeGeneric.h"
#include "GeoGeometryGeneric/GeoVertexGeneric.h"
#include "GeoGeometryGeneric/GeoNavigation.h"
#include "GeoModelKernel/GeoDefinitions.h"

class GeoIntersectionGeneric
{
 public:
  //    Constructor for the GENERIC INTERSECTION
  //    core processor of the topological information
  //    in "geometry construction" mode : objects stored via smart pointers, keeping trace of surface ordering via indexing
  //    in "navigation" mode : distance to the ref.point as well as orientation ( incoming, neutral, outgoing ) provided 
  
  GeoIntersectionGeneric( const GeoSurfaceGeneric a, const GeoSurfaceGeneric b );

  GeoIntersectionGeneric( const GeoSurfaceGeneric a, const GeoSurfaceGeneric b, const GeoSurfaceGeneric c );

  GeoIntersectionGeneric( const GeoLineGeneric al, const GeoSurfaceGeneric b );

  GeoIntersectionGeneric( const GeoLineGeneric al, const GeoLineGeneric bl );

  GeoIntersectionGeneric() {};

  // navigation mode
  GeoIntersectionGeneric( GeoTrf::Vector3D refPoint, GeoTrf::Vector3D vec, const GeoSurfaceGeneric b );
  GeoIntersectionGeneric( GeoTrf::Vector3D refPoint, GeoTrf::Vector3D vec, const GeoEdgeGeneric b );
  
  // access intersections  
  std::shared_ptr<GeoVertexGeneric> vertex() { return m_point; }
  std::shared_ptr<GeoVertexGeneric> vertexBis() { return m_double_point; }
  std::shared_ptr<GeoLineGeneric> line() { return m_line; }
  std::shared_ptr<GeoLineGeneric> lineBis() { return m_double_line; }
  std::shared_ptr<GeoSurfaceGeneric> surface() { return m_surface; }

  bool empty() {
    if ( m_point || m_double_point || m_line || m_double_line || m_surface) return false;
    return true;
  }

  bool valid() { return m_validCalculation; }

  std::vector< GeoNavigationPoint > navigationPoints() { return m_navigationPoints; }
  std::vector< GeoNavigationLine >  navigationLines()  { return m_navigationLines; }
  
 private:

  // generic plane/plane intersection
  void findLine( const GeoSurfaceGeneric a, const GeoSurfaceGeneric b );
  // generic surface/surface intersection when curved surfaces involved
  bool findCurve( const GeoSurfaceGeneric a, const GeoSurfaceGeneric b );
  // generic intersection of 3+ surfaces
  void findVertex( GeoIntersectionGeneric x, const GeoSurfaceGeneric sf);
  // math line crossing plane
  bool linePlaneIntersection(GeoVertexGenericIndex index, GeoTrf::Vector3D eInit, GeoTrf::Vector3D eVec, GeoTrf::Vector3D point, GeoTrf::Vector3D normal, size_t num=0);
  bool lineCurvedIntersection(GeoVertexGenericIndex index, GeoTrf::Vector3D eInit, GeoTrf::Vector3D eVec, const GeoSurfaceGeneric sf);
  bool curvedLinePlaneIntersection(GeoVertexGenericIndex index, const GeoLineGeneric cl , const GeoSurfaceGeneric sf);
  bool curvedLineCurvedIntersection(GeoVertexGenericIndex index, const GeoLineGeneric, const GeoSurfaceGeneric sf);
  // math line crossing line
  void lineLineIntersection(GeoVertexGenericIndex index, GeoTrf::Vector3D aInit, GeoTrf::Vector3D aVec, GeoTrf::Vector3D bInit, GeoTrf::Vector3D bVec,
			    size_t num=0, bool bound = false, const GeoEdgeGeneric edge = GeoEdgeGeneric());
  bool lineCurvedLineIntersection(GeoVertexGenericIndex index, GeoTrf::Vector3D aInit,	GeoTrf::Vector3D aVec, const GeoLineGeneric lg); 

  // geometry construction
  std::shared_ptr<GeoVertexGeneric>                      m_point{nullptr};
  std::shared_ptr<GeoVertexGeneric>                      m_double_point{nullptr};
  std::shared_ptr<GeoLineGeneric>                        m_line{nullptr};  
  std::shared_ptr<GeoLineGeneric>                        m_double_line{nullptr};
  std::shared_ptr<GeoSurfaceGeneric>                     m_surface{nullptr};

  // navigation
  std::vector< GeoNavigationLine >                       m_navigationLines;
  std::vector< GeoNavigationPoint >                      m_navigationPoints;
  
  bool m_validCalculation{true};  
  double m_tolerance{1.e-5};
  
};

#endif
