/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoGeometryGeneric/GeoBoundSurfaceGeneric.h"
#include "GeoGeometryGeneric/GeoIntersectionGeneric.h"
#include <sys/types.h>
#include <cmath>
#include <iostream>


GeoBoundSurfaceGeneric::GeoBoundSurfaceGeneric ( const GeoSurfaceGeneric surf,  std::vector < boundaryLoop > adjacent_surfaces,
						 std::vector< GeoVertexGeneric>& vtx )
  : GeoSurfaceGeneric ( surf.index(), surf.refPoint(), surf.normal(), surf.type(), surf.aux(), surf.inverted() )	      
{
  // define edges
  for (auto gl : adjacent_surfaces) {   // loops
    for ( unsigned int i = 0 ; i< gl.size(); i++ ) {
      int iprev =  i>0 ? i-1 : gl.size()-1;
      int inext =  i< gl.size()-1 ? i+1 : 0;
      m_edges.push_back( GeoEdgeGeneric( std::pair<const GeoSurfaceGeneric, const GeoSurfaceGeneric> ( surf, gl[i] ),
					 std::pair<const GeoSurfaceGeneric, const GeoSurfaceGeneric> ( gl[iprev], gl[inext] ) ) );				    
    }
  }     

}

GeoBoundSurfaceGeneric::GeoBoundSurfaceGeneric ( const GeoSurfaceGeneric surf, boundaryLoop  adjVec,
						 std::vector< GeoVertexGeneric>& vtx )
  : GeoSurfaceGeneric ( surf.index(), surf.refPoint(), surf.normal(), surf.type(), surf.aux(), surf.inverted() )	      
{
  // define edges
  for ( unsigned int i = 0 ; i< adjVec.size(); i++ ) {
    int iprev =  i>0 ? i-1 : adjVec.size()-1;
    int inext =  i< adjVec.size()-1 ? i+1 : 0;
    m_edges.push_back( GeoEdgeGeneric( std::pair<const GeoSurfaceGeneric, const GeoSurfaceGeneric> ( surf, adjVec[i] ),
				       std::pair<const GeoSurfaceGeneric, const GeoSurfaceGeneric> ( adjVec[iprev], adjVec[inext] ) ) );				    
  }     

}

// inside surface bounds
bool GeoBoundSurfaceGeneric::insideBounds( GeoTrf::Vector3D xyz )  const {

  if ( !onSurface(xyz) ) return false;
  
  // inside all adjacent (boundary) surfaces ? ( true for convex shapes )
  bool inBounds = true;
  for ( auto bs : m_edges) if (!bs.adjacentSf().insideSurface(xyz) ) { inBounds = false; break; }

  if ( inBounds ) return true;       // false does not imply being outside 

  // reconstruct intersection path along a direction
  GeoNavigationLine xs = intersectEdges(xyz);

  return xs.inside(0.);        // sampling point coincides with the ref point of navigation line ( distance in native units )    

}

double GeoBoundSurfaceGeneric::area() const {

  bool curved = false;
  double area = 0.;

  if (type()==0) {

    GeoTrf::Vector3D areaVec (0.,0.,0.);
    for ( auto edge : m_edges ) {
      if ( edge.line().type()>0 ) { curved = true; break; }
      areaVec += edge.endpoints().second.get()->position().cross(edge.endpoints().first.get()->position()) ;
    }

    if (!curved) area = areaVec.dot( normal() );

    else {
      double phiDiff = m_edges.front().endpoints().first && m_edges.front().endpoints().second ?
	std::abs(m_edges.front().endpoints().second->phiRefCurved().phiRef - m_edges.front().endpoints().first->phiRefCurved().phiRef) : 2*acos(-1.);   
      if ( std::abs(normal().dot(m_edges.front().adjacentSf().normal())) > 1.-m_tolerance ) area = 0.5*phiDiff * pow(m_edges.front().adjacentSf().radius(),2); 
    }

  }

  if (  area < 0. ) {

    std::cout << "negative area, investigate: normal:" << normal().x() << "," << normal().y() << "," << normal().z() << std::endl;
    for ( auto edge : m_edges ) {
      GeoTrf::Vector3D p1 = edge.endpoints().first.get()->position();
      GeoTrf::Vector3D p2 = edge.endpoints().second.get()->position();
      GeoVertexGenericIndex id1 = edge.endpoints().first.get()->index();
      GeoVertexGenericIndex id2 = edge.endpoints().second.get()->index();
      double a1 = std::abs(p1.x())<m_tolerance ? 0.5*acos(-1.) : atan( p1.y() / p1.x() ); if ( p1.x() < 0 ) a1 -= acos(-1.); if (a1 < -acos(-1.)) a1 += 2* acos(-1.);
      double a2 = std::abs(p2.x())<m_tolerance ? 0.5*acos(-1.) : atan( p2.y() / p2.x() ); if ( p2.x() < 0 ) a2 -= acos(-1.); if (a2 < -acos(-1.)) a2 += 2* acos(-1.);

      std::cout<<":endpoints id:" << id1.top <<"," << id1.adj <<"," << id1.hit << std::endl;
      std::cout<<":endpoints id:" << id2.top <<"," << id2.adj <<"," << id2.hit << std::endl;
      std::cout<<":endpoints:(" <<p1.x()<<","<<p1.y()<<","<<p1.z()<<")("<< p2.x()<<","<<p2.y()<<","<<p2.z()<<"):rad:"<<
	sqrt(pow(p1.x(),2)+pow(p1.y(),2)) <<"," <<  sqrt(pow(p2.x(),2)+pow(p2.y(),2)) <<":phi:" << a1 << "," << a2 << std::endl;
    }

  }

  return area;

}

bool GeoBoundSurfaceGeneric::volume( double& vol) const {

  bool validCalculation = true;
 
  if ( type() == 0 ) { vol = 0.; return validCalculation; }

  vol = -1.;

  // loop over boundary surfaces to see if calculable
  double htop = 0.; double hbot = 0.; bool top = false; bool bot = false; double rtop = 0.; double rbot = 0.; double refZ = refPoint().dot(normal());
  for ( auto edge : m_edges ) {
    // intersection of two curved surfaces only calculable if parallel
    if ( edge.adjacentSf().type()>0 && normal().cross(edge.adjacentSf().normal()).norm() > m_tolerance)  { validCalculation = false; break; }
    // top and bottom just an arbitrary naming
    if ( (edge.adjacentSf().normal().cross(normal())).norm() < m_tolerance && edge.line().type()>0 ) {
      if (!top) {
	top = true; htop = edge.line().refPoint().dot(normal()); rtop = edge.line().radius();
      } else {
	bot = true; hbot = edge.line().refPoint().dot(normal());  rbot = edge.line().radius();
      }
    }
  }

  if (validCalculation && top && bot ) {

    if ( type()==1 ) vol = 0.5*aux().dPhi* pow(aux().radius,2) * std::abs( htop - hbot) ;
    if ( type()==2 ) vol = 1./6.*aux().dPhi* std::abs(pow(rtop,2)*( htop - refZ) - pow(rbot,2)*(hbot - refZ) )  ;
       
  }

  return ( validCalculation );
}

GeoNavigationLine GeoBoundSurfaceGeneric::intersectEdges(GeoTrf::Vector3D xyz, GeoTrf::Vector3D vec) const {

  GeoNavigationLine lineCut(m_index);       //  indicates that probes lies within surfaces
    
  for (auto be : m_edges) {
    GeoIntersectionGeneric xx( xyz, vec, be );    // the call interface ensures the output goes into navigation objects
    // filter valid intersections ( take into account edge bounds )
    if (xx.navigationLines().size() && be.endpoints().first && be.endpoints().second ) { // probe laying on boundary edge
      // convert endpoints into coordinates of the probe
      GeoNavigationPoint gnp1(be.endpoints().first.get(), xyz, vec, vec.dot(be.epNormalFirst()) );
      GeoNavigationPoint gnp2(be.endpoints().second.get(), xyz, vec, vec.dot(be.epNormalSecond()) );
      std::pair<GeoNavigationPoint, GeoNavigationPoint> ep = gnp1.distance() < gnp2.distance() ? std::pair<GeoNavigationPoint, GeoNavigationPoint> (gnp1, gnp2) :
	std::pair<GeoNavigationPoint, GeoNavigationPoint> (gnp2, gnp1) ;
      lineCut.addInterval( ep, GeoEdgeGenericIndex( m_index, be.line().index().adj ) );
    }
    if (xx.navigationPoints().size() ) {
      for ( auto x : xx.navigationPoints() ) lineCut.addPoint(x);    // boundary check ( on edge ) was done already
    }    
  }
 
  return lineCut;  
  
}

GeoNavigationLine GeoBoundSurfaceGeneric::intersectEdges(GeoTrf::Vector3D xyz) const {

  GeoTrf::Vector3D direction;
  // find suitable probe direction
  if (type() == 0) {
    GeoTrf::Vector3D diff = m_point - xyz;
    if ( diff.norm() > m_tolerance ) direction = diff.normalized();
    else {
      direction = findPerpendicularDirection ();
    }
  } else if (type() == 1 ) {
    direction = m_direction;
  } else if (type() == 2 ) {
    GeoTrf::Vector3D diff = m_point - xyz;
    if ( diff.norm() > m_tolerance ) direction = diff.normalized();
    else {
      direction = findAngularDirection ();
    }
  }

  return GeoBoundSurfaceGeneric::intersectEdges( xyz, direction );
}

GeoTrf::Vector3D GeoBoundSurfaceGeneric::findPerpendicularDirection() const {

  // with respect to the normal / when sampling point coincides with refPoint
  
  if ( m_direction.x() == 0. ) return GeoTrf::Vector3D(1.,0.,0.);
  else if ( m_direction.y() == 0. ) return GeoTrf::Vector3D(0.,1.,0.);
  else if ( m_direction.z() == 0. ) return GeoTrf::Vector3D(0.,0.,1.);
  else {
    GeoTrf::Vector3D vec( -m_direction.y() / m_direction.x(), 1., 0.); 
    return vec.normalized();
  }

}

GeoTrf::Vector3D GeoBoundSurfaceGeneric::findAngularDirection() const {

  // direction along cone when sampling point coincides with refPoint
  GeoTrf::Vector3D perp = findPerpendicularDirection();

  return GeoTrf::Vector3D( cos(m_aux.angle) * m_direction + sin(m_aux.angle) * perp ); 

}

void GeoBoundSurfaceGeneric::dumpBounds() const {

  std::cout << "GeoBoundSurfaceGeneric info: area:" << area() << std::endl;

  for ( auto edge : m_edges ) {
    std::cout << " dump edge definition:" << edge.line().index().top << ":" << edge.line().index().adj << std::endl;
    if (edge.endpoints().first && edge.endpoints().second) {
      GeoTrf::Vector3D ep1 = edge.endpoints().first.get()->position();
      GeoTrf::Vector3D ep2 = edge.endpoints().second.get()->position();
      double phi1 = std::abs(ep1.x())>m_tolerance ? atan(ep1.y() /ep1.x()) : 0.5*acos(-1.);
      if (ep1.x()< 0) phi1 += acos(-1.);
      double phi2 = std::abs(ep2.x())>m_tolerance ? atan(ep2.y() /ep2.x()) : 0.5*acos(-1.);
      if (ep2.x()< 0) phi2 += acos(-1.);
      std::cout << "(" << ep1.x() <<"," << ep1.y() <<"," << ep1.z() << ")(" << ep2.x() <<"," << ep2.y() <<"," << ep2.z() << ")" <<":phi:" << phi1 << ":" << phi2 << std::endl;
    }
  }

}





