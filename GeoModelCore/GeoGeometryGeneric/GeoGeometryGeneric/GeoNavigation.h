/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOGEOMETRYGENERIC_GEONAVIGATION_H
#define GEOGEOMETRYGENERIC_GEONAVIGATION_H

#include "GeoGeometryGeneric/GeoSurfaceGeneric.h"
#include "GeoGeometryGeneric/GeoVertexGeneric.h"
#include "GeoModelKernel/GeoDefinitions.h"

class GeoNavigationPoint 
{
 public:
  //    Constructor for the navigation point ( typically, intersection of line with an (unbound) surface )
  //    distance is expressed in units of line vector, and is calculated w.r.t. the line ref.point ( interpretation handled by the calling algorithm )
  //    orientation stands for the dot product of line vector with the surface normal ( > 0 outgoing, < 0 incoming ) 

 GeoNavigationPoint( GeoTrf::Vector3D position, double distance, double orientation, GeoVertexGenericIndex index)
   : m_position(position)
    ,m_distance(distance)
    ,m_orientation(orientation)
    ,m_index(index)
  {}

 GeoNavigationPoint( GeoVertexGeneric* gvg, GeoTrf::Vector3D refPoint, GeoTrf::Vector3D refVec, double ori)
   : m_position( gvg->position() )
    ,m_distance( (gvg->position() - refPoint).dot(refVec) )
    ,m_orientation( ori )
    ,m_index( gvg->index() )
  {}

  GeoTrf::Vector3D         position() { return m_position; }
  double                   distance() { return m_distance; }
  double                   orientation() { return m_orientation; }
  GeoVertexGenericIndex    index() { return m_index; }
  void                     setFlow( int flow ) { m_flow = flow; } 
  int                      flow() { return m_flow; } 
  void                     dumpInfo() const;
		   
 protected:

  GeoTrf::Vector3D         m_position;
  double                   m_distance;
  double                   m_orientation;
  GeoVertexGenericIndex    m_index;
  int                      m_flow;        // resolving entry/exit

};

class GeoBoundInterval
{
 public:
  //    Constructor for an (oriented) enclosed interval
  GeoBoundInterval( std::pair< GeoNavigationPoint, GeoNavigationPoint > endpoints, GeoEdgeGenericIndex index = GeoEdgeGenericIndex(-1,-1) );
  
  GeoEdgeGenericIndex    index() { return m_index;} ;
  std::pair< GeoNavigationPoint, GeoNavigationPoint > endpoints() { return m_endpoints; }

 protected:
  
  std::pair< GeoNavigationPoint, GeoNavigationPoint > m_endpoints;
  GeoEdgeGenericIndex                                 m_index;
  
};

class GeoNavigationLine
{
 public:
  //    Constructor for a navigation line ( typically, probe line defining set of intervals on a bound surface )
  //    if laying on a surface by construction, the index of the surface is saved on line
  //    resolves bound intervals for navigation purpose 

  GeoNavigationLine( int surfaceIndex ) { m_topSurfIndex = surfaceIndex; }

  std::vector< GeoNavigationPoint> points() { return m_points; }

  std::vector< GeoBoundInterval> intervals() { return m_intervals; }

  int   index() { return m_topSurfIndex; }       

  bool     inside( double dist );

  void   addInterval( std::pair< GeoNavigationPoint, GeoNavigationPoint > endpoints, GeoEdgeGenericIndex index = GeoEdgeGenericIndex(-1,-1) );
  void   addInterval( GeoBoundInterval gbi );
  void   addPoint( GeoNavigationPoint x );
  void   addLine( GeoNavigationLine l );

 private:
  void resolveIntervals();
  
 protected: 
  int                                m_topSurfIndex;
  std::vector< GeoNavigationPoint >  m_points;
  std::vector< GeoBoundInterval >    m_intervals;
  // for internal use
  bool    m_resolved{false};
  double  m_tolerance{1.e-5};
    
};

#endif
