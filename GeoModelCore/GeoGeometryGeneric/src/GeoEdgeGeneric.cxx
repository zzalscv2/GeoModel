/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoGeometryGeneric/GeoEdgeGeneric.h"
#include "GeoGeometryGeneric/GeoIntersectionGeneric.h"
#include <sys/types.h>
#include <cmath>
#include <iostream>


GeoEdgeGeneric::GeoEdgeGeneric (std::pair<const GeoSurfaceGeneric,const GeoSurfaceGeneric> adjacent_surfaces,
				std::pair<const GeoSurfaceGeneric,const GeoSurfaceGeneric> endpoint_surfaces )
{
  GeoIntersectionGeneric gline(adjacent_surfaces.first, adjacent_surfaces.second);

  m_valid = gline.valid();   // analytical calculation available 
 
  if (!gline.line() ) {
    std::cout << "no edge line produced for input surface types:" << adjacent_surfaces.first.type() <<"," << adjacent_surfaces.second.type() << std::endl;
    std::cout << "dump info about these surfaces:" << std::endl;
    adjacent_surfaces.first.dumpInfo();
    adjacent_surfaces.second.dumpInfo();
  }

  if ( gline.line() ) {

     GeoLineGeneric l = *(gline.line().get());
     m_line = l;

     if (gline.lineBis()) {  // multiple solution

       GeoSurfaceGeneric sc = adjacent_surfaces.first.type()>0 ? adjacent_surfaces.first : adjacent_surfaces.second;  // TODO both can be curved
       GeoSurfaceGeneric sp = adjacent_surfaces.first.type()==0 ? adjacent_surfaces.first : adjacent_surfaces.second;  // TODO both can be curved
       std::pair<double,double> expected_phi = std::pair<double,double>(sc.aux().sPhi, sc.aux().sPhi+ sc.aux().dPhi) ;
       GeoTrf::Vector3D p1 =  (*(gline.line().get())).refPoint();
       GeoTrf::Vector3D p2 =  (*(gline.lineBis().get())).refPoint();
       GeoTrf::Vector3D p1n = p1.dot(sc.normal())*sc.normal();
       GeoTrf::Vector3D p2n = p2.dot(sc.normal())*sc.normal();
       GeoTrf::Vector3D p1t = p1 - p1n; GeoTrf::Vector3D p2t = p2 - p2n;
       double a1 = getPhi(p1t);
       double a2 = getPhi(p2t);
       if ( cos( expected_phi.first - a2 ) > 1.-m_tolerance || cos( expected_phi.second - a2 ) > 1.-m_tolerance ) m_line = *(gline.lineBis().get());
     }

     GeoIntersectionGeneric ep1x; GeoIntersectionGeneric ep2x;
     
     if (m_line.type() == 0 || endpoint_surfaces.first.type()>0 ) ep1x = GeoIntersectionGeneric(m_line,endpoint_surfaces.first);
     else if ( adjacent_surfaces.first.type()==0 ) ep1x = GeoIntersectionGeneric(endpoint_surfaces.first, adjacent_surfaces.first, adjacent_surfaces.second);
     else if ( adjacent_surfaces.second.type()==0 ) ep1x = GeoIntersectionGeneric(adjacent_surfaces.second, endpoint_surfaces.first, adjacent_surfaces.first);
     else ep1x = GeoIntersectionGeneric(m_line,endpoint_surfaces.first);

     std::shared_ptr< GeoVertexGeneric > ep1p = ep1x.vertex();

     if ( ep1x.vertexBis() ) {
       GeoTrf::Vector3D p1 = ep1x.vertex().get()->position();
       GeoTrf::Vector3D p2 = ep1x.vertexBis().get()->position();
       GeoTrf::Vector3D p1n = p1.dot(endpoint_surfaces.first.normal())*endpoint_surfaces.first.normal();
       GeoTrf::Vector3D p2n = p2.dot(endpoint_surfaces.first.normal())*endpoint_surfaces.first.normal();
       GeoTrf::Vector3D p1t = p1 - p1n; GeoTrf::Vector3D p2t = p2 - p2n;
       double a1 = getPhi(p1t);
       double a2 = getPhi(p2t);
       if ( cos(a2 - endpoint_surfaces.first.aux().sPhi) > 1.-m_tolerance || cos(a2 - endpoint_surfaces.first.aux().sPhi - endpoint_surfaces.first.aux().dPhi) > 1.-m_tolerance ) ep1p = ep1x.vertexBis();
     }

     if (m_line.type() == 0 || endpoint_surfaces.second.type()>0 ) ep2x = GeoIntersectionGeneric(m_line,endpoint_surfaces.second);
     else if ( adjacent_surfaces.first.type()==0 ) ep2x = GeoIntersectionGeneric(endpoint_surfaces.second, adjacent_surfaces.first, adjacent_surfaces.second);
     else if ( adjacent_surfaces.second.type()==0 ) ep2x = GeoIntersectionGeneric(adjacent_surfaces.second, endpoint_surfaces.second, adjacent_surfaces.first);
     else ep2x = GeoIntersectionGeneric(m_line,endpoint_surfaces.second);

     std::shared_ptr< GeoVertexGeneric > ep2p = ep2x.vertex();
     
     if ( ep2x.vertexBis() ) {
       GeoTrf::Vector3D p1 = ep2x.vertex().get()->position();
       GeoTrf::Vector3D p2 = ep2x.vertexBis().get()->position();
       GeoTrf::Vector3D p1n = p1.dot(endpoint_surfaces.first.normal())*endpoint_surfaces.first.normal();
       GeoTrf::Vector3D p2n = p2.dot(endpoint_surfaces.first.normal())*endpoint_surfaces.first.normal();
       GeoTrf::Vector3D p1t = p1 - p1n; GeoTrf::Vector3D p2t = p2 - p2n;
       double a1 = getPhi(p1t);
       double a2 = getPhi(p2t);
       if ( cos(a2 - endpoint_surfaces.second.aux().sPhi) > 1.-m_tolerance || cos(a2 - endpoint_surfaces.second.aux().sPhi - endpoint_surfaces.second.aux().dPhi) > 1.-m_tolerance ) ep2p = ep2x.vertexBis();
     }

     m_endpoints = std::pair< std::shared_ptr<GeoVertexGeneric>, std::shared_ptr<GeoVertexGeneric> > (ep1p,ep2p);
     
     // add phi sector information to curved line
     if ( m_line.type()>0 ) {
       GeoTrf::Vector3D perp1 = m_line.refVector().cross( endpoint_surfaces.first.refPoint() );
       GeoTrf::Vector3D perp2 = m_line.refVector().cross( endpoint_surfaces.second.refPoint() );
       int indexCurved = adjacent_surfaces.first.type()>0 ? adjacent_surfaces.first.index() : adjacent_surfaces.second.index(); 
       if (ep1x.vertex() ) m_endpoints.first->setPhiRef( PhiBeacon( indexCurved, getPhi( perp1 ) ) );
       if (ep2x.vertex() ) m_endpoints.second->setPhiRef( PhiBeacon( indexCurved, getPhi( perp2 ) ) );
     }

     if (m_line.type()==0)    // update parameters to derive line properties from endpoints
       m_line = GeoLineGeneric(m_line.index(), m_endpoints.first->position(), m_endpoints.second->position() - m_endpoints.first->position()); 

  }

  m_topSurface = adjacent_surfaces.first;
  m_adjSurface = adjacent_surfaces.second;
  m_endpoint_surfaces = std::pair<const GeoSurfaceGeneric,const GeoSurfaceGeneric> (endpoint_surfaces.first, endpoint_surfaces.second);  

}

double GeoEdgeGeneric::getPhi( GeoTrf::Vector3D perp ) const {

  double phi = 0.;
  
  if ( std::abs(perp.x()) < m_tolerance ) phi = 0.5*acos(-1.);
  else phi = atan( perp.y() / perp.x() );

  if ( perp.x() < 0. ) phi += acos(-1.);

  return phi;

}

GS_edge::GS_edge( GeoEdgeGenericIndex ie, std::pair<GeoVertexGenericIndex, GeoVertexGenericIndex> ep )
 : m_index( ie )
  ,m_epId( ep)
{}


