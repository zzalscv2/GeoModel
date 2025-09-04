/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoGeometryGeneric/GeoShapeGeneric.h"
#include "GeoGeometryGeneric/GeoShapeTranslator.h"
#include "GeoModelKernel/GeoShapeShift.h"
#include <sys/types.h>
#include <cmath>
#include <iostream>

// constructor
GeoShapeGeneric::GeoShapeGeneric (std::vector< GeoSurfaceGeneric > surfaces, std::vector< surfaceBoundsByIndex > bounds )
{
  // extract boundaries from bounds, use global indexing 
  for ( auto surf : surfaces ) {
    // collect all loops of adjacent surfaces
    std::vector< boundaryLoop> bls;
    for ( auto loop : bounds ) {
      if (loop.first == surf.index()) {	
	std::vector<GeoSurfaceGeneric> ls;
	for ( auto l : loop.second ) {
	  for ( auto sa : surfaces ) if ( sa.index() == l ) { ls.push_back( surfaces[l] ); break; }
	}
	bls.push_back(ls);
      }	
    }
    m_surfaces.push_back( GeoBoundSurfaceGeneric( surf, bls, m_vertices ) );
  }

  // keep trace of origin
  m_boundsByIndex = bounds;

  // run validation
  if ( !isValid() ) std::cout << " PROBLEM in GeoShapeGeneric construction " << std::endl;
}

// copy constructor
GeoShapeGeneric::GeoShapeGeneric (const GeoShapeGeneric& gsg) {

  m_surfaces = gsg.boundarySurfaces();
  m_vertices = gsg.vertices();
  m_boundsByIndex = gsg.boundsByIndex();
  
}

// inside shape
bool GeoShapeGeneric::insideShape( GeoTrf::Vector3D xyz ) {

  // inside all boundary surfaces ? ( true for convex shapes )
  bool insideBounds = true;
  for ( auto bs : m_surfaces) if (!bs.insideSurface(xyz) ) { insideBounds = false; break; }

  if ( insideBounds ) return true;       // false does not imply being outside 
  
  // reconstruct intersection path along a direction
  GeoNavigationLine xs = intersectBounds(xyz);

  return xs.inside(0.);     //  refPoint of the navigation plane defined by the sampled point ( distance in native units )

}

// inside shape method, returning next intersection along input direction, or last valid intersection if no next
bool GeoShapeGeneric::insideShape( GeoTrf::Vector3D xyz, const GeoTrf::Vector3D testDir, std::shared_ptr<GeoNavigationPoint>& gnp) {

  GeoNavigationLine xs = intersectBounds(xyz, testDir);

  bool inside = xs.inside(0.);

  std::vector< GeoNavigationPoint > points = xs.points(); 
  if ( points.size() ) {

    GeoNavigationPoint xLast = points[0];

    for ( auto x : points ) {
      xLast = x;
      if ( x.distance() > 0 ) break; 
    }
    gnp = std::make_shared<GeoNavigationPoint>(xLast);
  } 

  return inside;

}

// volume calculation ( may require polyhedrization )
double GeoShapeGeneric::volumePrimary() {

  GeoTrf::Vector3D refVtx = boundarySurfaces()[0].edges()[0].line().refPoint();  // reference point
  double vol = 0.; bool calculable = true;
  
  for ( auto bs : m_surfaces ) {
    
    if ( bs.type()>0 ) {

      double volC; double ori = bs.inverted() ? -1. : 1.;
      if ( bs.volume( volC ) )  vol += ori * volC;
      else { calculable = false; break; }
      
    } else {    // remove bounds of curved surfaces

      bool curvedBound = false; for ( auto edge : bs.edges() ) if ( edge.adjacentSf().type() > 0 ) curvedBound = true;
      if (!curvedBound) vol += 0.5 * bs.area() * ( bs.refPoint() - refVtx ).dot(bs.normal() ) / 3.;
    }
    
  }

  if (!calculable) vol = -1.;
  
  return vol;

}

bool GeoShapeGeneric::isValid() {

  bool valid = true;

  std::vector<GS_edge> edges;
  std::vector<GeoEdgeGeneric> gedges;

  for ( auto bs : m_surfaces ) {
    for ( auto ee : bs.edges() ) {
      GeoVertexGenericIndex vi1 = ee.endpoints().first ? ee.endpoints().first->index() : GeoVertexGenericIndex();
      GeoVertexGenericIndex vi2 = ee.endpoints().second ? ee.endpoints().second->index() : GeoVertexGenericIndex();
      edges.push_back( GS_edge( ee.line().index(), std::pair<GeoVertexGenericIndex,GeoVertexGenericIndex>(vi1, vi2) ) );
      gedges.push_back( ee );
    }

    if (bs.area() < 0) {
      std::cout << "PROBLEM: negative face area:" <<bs.index() <<":type:" << bs.type()<< ":" << bs.area() << std::endl;
    }
  }

  for (unsigned int i = 0; i < edges.size(); i++) {
    int inverted = -1; int mult = -1;
    GeoEdgeGenericIndex id = edges[i].index();
    for ( unsigned int j = 0; j < edges.size(); j++) {
      if (j==i) continue;
      GeoEdgeGenericIndex jd = edges[j].index();
      if ( id.top == jd.adj && id.adj == jd.top ) {
	if (inverted<0) {
	  inverted = j;

	  if ( gedges[i].line().type() < 1 || gedges[i].endpoints().first) {
	    if ( (gedges[i].endpoints().first.get()->position() - gedges[j].endpoints().second.get()->position()).norm() > m_tolerance ) std::cout << "PROBLEM endpoints not matching" << std::endl;
	    if ( (gedges[i].endpoints().second.get()->position() - gedges[j].endpoints().first.get()->position()).norm() > m_tolerance ) std::cout << "PROBLEM endpoints not matching" << std::endl;
	    std::cout << "endpoints inside?" << insideShape(gedges[i].endpoints().first.get()->position()) << ":" << insideShape(gedges[i].endpoints().second.get()->position()) << std::endl;
	  }
	} else { std::cout << "PROBLEM in shape validation, multiple inverted" << std::endl; valid = false; }		
      }
    }
    if ( inverted < 0 ) { std::cout << "PROBLEM in shape validation, missing inverted:" << id.top <<":" << id.adj  << std::endl; valid = false; }
  }

  if (!valid) {
    std::cout << "invalid definition of generic shape, dump info:" << std::endl;
    for (auto bs : m_surfaces) bs.dumpBounds(); 
  }
  
  return valid;
}

// bound surface representing shape projection
GeoBoundSurfaceGeneric GeoShapeGeneric::projection( GeoSurfaceGeneric target ) {

  return GeoBoundSurfaceGeneric(target, std::vector< boundaryLoop >(), m_vertices);
}

// bound surface representing shape footprint ( intersection with target surface )
GeoBoundSurfaceGeneric GeoShapeGeneric::footprint( GeoSurfaceGeneric target ) {

  return GeoBoundSurfaceGeneric(target, std::vector< boundaryLoop>(), m_vertices);
}

GeoNavigationLine GeoShapeGeneric::intersectBounds(GeoTrf::Vector3D xyz, GeoTrf::Vector3D vec) {

  GeoNavigationLine lineCut(-1);
  
  std::vector<GeoNavigationLine> lines;
  std::vector<GeoNavigationPoint> points;   // here only valid intersections will be stored
  
  for (auto bs : m_surfaces) {
    GeoIntersectionGeneric xx( xyz, vec, bs );    // the call interface ensures the output goes into navigation objects
    if (xx.navigationLines().size() ) { // probe laying on boundary surface
      lines.push_back(bs.intersectEdges(xyz,vec));        
    }
    if (xx.navigationPoints().size() ) {
      for ( auto x : xx.navigationPoints() ) {
	if ( bs.insideBounds( x.position() ) ) lineCut.addPoint(x);
      }
    }
  }

  for (auto l : lines) lineCut.addLine(l);

  return lineCut;  
  
}

GeoNavigationLine GeoShapeGeneric::intersectBounds(GeoTrf::Vector3D xyz) {

  return GeoShapeGeneric::intersectBounds( xyz, m_navigationAxis );
}
  
