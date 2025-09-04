/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOGEOMETRYGENERIC_GEOEDGEGENERIC_H
#define GEOGEOMETRYGENERIC_GEOEDGEGENERIC_H

#include "GeoGeometryGeneric/GeoVertexGeneric.h"
#include "GeoGeometryGeneric/GeoLineGeneric.h"
#include "GeoModelKernel/GeoDefinitions.h"
#include <memory>

class GeoEdgeGeneric 
{
 public:
  //    Constructor for the GENERIC EDGE ( oriented )
  //    base definition : pair of adjacent generic surfaces (top,adjacent)
  //    endpoint definition : pair of endpoint generic vertices ( oriented pair )
  //    !! edge/shape may be vertex-less !!
  
  GeoEdgeGeneric( std::pair<const GeoSurfaceGeneric,const GeoSurfaceGeneric> adjacent_surfaces,
		  std::pair<const GeoSurfaceGeneric,const GeoSurfaceGeneric> endpoint_surfaces);

  // default constructor
  GeoEdgeGeneric(){}

  bool isValid(){ return m_valid; }

  GeoSurfaceGeneric topSf()  const { return m_topSurface; }
  GeoSurfaceGeneric adjacentSf()  const { return m_adjSurface; }

  const GeoLineGeneric  line() const { return m_line; }

  const GeoTrf::Vector3D adjFaceNormal() const { return m_adjSurface.normal(); }
  const GeoTrf::Vector3D epNormalFirst() const { return m_endpoint_surfaces.first.normal(); }
  const GeoTrf::Vector3D epNormalSecond() const { return m_endpoint_surfaces.second.normal(); }

  std::pair< std::shared_ptr<GeoVertexGeneric>, std::shared_ptr<GeoVertexGeneric> > endpoints() const { return m_endpoints; }

 protected:

  double  getPhi( GeoTrf::Vector3D perp ) const;
  
  GeoLineGeneric       m_line; 
  std::pair< std::shared_ptr<GeoVertexGeneric>, std::shared_ptr<GeoVertexGeneric> > m_endpoints{
    std::pair<std::shared_ptr<GeoVertexGeneric>,std::shared_ptr<GeoVertexGeneric> >(nullptr,nullptr)};
  // keep copy of generating surfaces ( re-evaluate the need when functionality achieved )
  GeoSurfaceGeneric m_topSurface;
  GeoSurfaceGeneric m_adjSurface;
  std::pair<GeoSurfaceGeneric,GeoSurfaceGeneric> m_endpoint_surfaces;

  bool        m_valid{true};
  double      m_tolerance{1.e-5};

};

class GS_edge
{
 public:
  
  GS_edge( GeoEdgeGenericIndex ie, std::pair<GeoVertexGenericIndex, GeoVertexGenericIndex> ep );

  GeoEdgeGenericIndex index() { return m_index; }
  std::pair<GeoVertexGenericIndex, GeoVertexGenericIndex>  ep_ids() { return m_epId; } 
  
 protected:

  GeoEdgeGenericIndex m_index;
  std::pair<GeoVertexGenericIndex, GeoVertexGenericIndex> m_epId;                
};

#endif
