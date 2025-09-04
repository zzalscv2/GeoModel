/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoGeometryGeneric/GeoShapeTranslator.h"
#include "GeoModelKernel/GeoShapeShift.h"
#include "GeoModelKernel/GeoShapeUnion.h"
#include "GeoModelKernel/GeoShapeSubtraction.h"
#include "GeoModelKernel/GeoShapeIntersection.h"
#include "GeoModelKernel/GeoBox.h"
#include "GeoModelKernel/GeoTrd.h"
#include "GeoModelKernel/GeoTrap.h"
#include "GeoModelKernel/GeoTube.h"
#include "GeoModelKernel/GeoTubs.h"
#include "GeoModelKernel/GeoSimplePolygonBrep.h"
#include "GeoModelKernel/GeoPcon.h"
#include <sys/types.h>
#include <cmath>
#include <iostream>

const GeoShapeGeneric GeoShapeTranslator::translateToGeneric( const GeoShape* shape, const GeoTrf::Transform3D& trf, int polyhedrize) {

  m_surfaces.clear();
  m_vertices.clear();
  
  if (shape->type() == "Shift")  {
    const GeoShapeShift* shift = dynamic_cast<const GeoShapeShift*> (shape);
    if (shift) {
      GeoTrf::Transform3D trshift =  trf*shift->getX();
      return translateToGeneric( shift->getOp(), trshift, polyhedrize );      
    }
  }
  else if (shape->type() == "Union")  {
    const GeoShapeUnion* uni = dynamic_cast<const GeoShapeUnion*> (shape);
    const GeoShapeGeneric gpA = translateToGeneric(uni->getOpA(), trf, polyhedrize);
    const GeoShapeGeneric gpB = translateToGeneric(uni->getOpB(), trf, polyhedrize);

    return boolean(gpA, gpB, 2);
  }
  else if (shape->type() == "Subtraction")  {   
    const GeoShapeSubtraction* sub = dynamic_cast<const GeoShapeSubtraction*> (shape);
    const GeoShapeGeneric gpA = translateToGeneric(sub->getOpA(), trf, polyhedrize);
    const GeoShapeGeneric gpB = translateToGeneric(sub->getOpB(), trf, polyhedrize);
    
    return boolean(gpA, gpB, 1);
  }
  else if (shape->type() == "Intersection")  {
    const GeoShapeIntersection* ix = dynamic_cast<const GeoShapeIntersection*> (shape);
    const GeoShapeGeneric gpA = translateToGeneric(ix->getOpA(), trf, polyhedrize);
    const GeoShapeGeneric gpB = translateToGeneric(ix->getOpB(), trf, polyhedrize);

    return boolean(gpA, gpB, 0);
  }
  
  return translatePrimaryNumbers(shape,trf,polyhedrize);

}


const GeoShapeGeneric GeoShapeTranslator::translatePrimaryNumbers( const GeoShape* gs, const GeoTrf::Transform3D& trf, int polyhedrize )
{
  if ( curved(gs) ) return translateCurved( gs, trf, polyhedrize );
 
  // here the generic (plane) surfaces are created
  std::vector< GeoSurfaceGeneric > surfaces;   // keep trace of global indices in local surface collection
  
  // all standard shapes with parallel top and bottom faces handled in a similar way
  double hz = 0.;
  std::vector<GeoTrf::Vector3D> vtx;
  std::vector<GeoTrf::Vector3D> vtx_bottom;
  
  if ( topSymBottom(gs) ) { getShapeDefinition(gs, hz, vtx);
  
    m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0., hz), trf.linear() * GeoTrf::Vector3D(0.,0., 1.)) ); surfaces.push_back(m_surfaces.back());
    m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0.,-hz), trf.linear() * GeoTrf::Vector3D(0.,0.,-1.)) ); surfaces.push_back(m_surfaces.back());

    for ( unsigned int iv = 0; iv < vtx.size(); iv++ ) {
    
      int prev = (iv > 0) ? iv - 1 : vtx.size()-1; 
      GeoTrf::Vector3D vtb( vtx[iv].x(), vtx[iv].y(), -vtx[iv].z() );
      GeoTrf::Vector3D normal( ((vtx[prev] - vtx[iv]).cross(vtx[iv] - vtb)).normalized() );

      m_surfaces.push_back(GeoSurfaceGeneric(m_surfaces.size(), trf * vtx[iv], trf.linear() * normal)); surfaces.push_back(m_surfaces.back());   
    }
  } else { getShapeDefinition(gs, hz, vtx, vtx_bottom);
  
    m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0., hz), trf.linear() * GeoTrf::Vector3D(0.,0., 1.)) ); surfaces.push_back(m_surfaces.back()); 
    m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0.,-hz), trf.linear() * GeoTrf::Vector3D(0.,0.,-1.)) ); surfaces.push_back(m_surfaces.back()); 

    for ( unsigned int iv = 0; iv < vtx.size(); iv++ ) { 
    
      int prev = (iv > 0) ? iv - 1 : vtx.size()-1; 
      GeoTrf::Vector3D vtb( vtx_bottom[iv].x(), vtx_bottom[iv].y(), vtx_bottom[iv].z() );
      GeoTrf::Vector3D normal( ((vtx[prev] - vtx[iv]).cross(vtx[iv] - vtb)).normalized() );

      m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * vtx[iv], trf.linear() * normal) );  surfaces.push_back(m_surfaces.back());   
    }
  }

  for ( auto sf : m_surfaces ) {
    sf.dumpInfo();
  }
  
  std::vector<surfaceBoundsByIndex > adjacent;
  std::vector<size_t> sf0; for (unsigned int i = 2; i< surfaces.size(); i++) sf0.push_back(surfaces[i].index());  adjacent.push_back(surfaceBoundsByIndex(surfaces[0].index(),sf0));
  std::vector<size_t> sf1; for (unsigned int i = surfaces.size()-1; i>1; i--) sf1.push_back(surfaces[i].index()); adjacent.push_back(surfaceBoundsByIndex(surfaces[1].index(),sf1));

  for ( unsigned int i = 2; i< surfaces.size(); i++) {
    size_t prev = i>2 ? i-1 : surfaces.size()-1;
    size_t next = i< surfaces.size()-1 ? i+1 : 2;
    std::vector<size_t> sf{surfaces[next].index(),surfaces[0].index(),surfaces[prev].index(),surfaces[1].index()};  // verify ordering
    adjacent.push_back(surfaceBoundsByIndex(surfaces[i].index(),sf));
  }

  // validate the result
  GeoShapeGeneric gsg( surfaces, adjacent );

  //GeoShapeGenericPH gpgph;
  //if ( gsg.isValid() ) gpgph = GeoShapeGenericPH( gsg );
  //if ( gpgph.isValid() ) std::cout << "native polyhedra shape:type, volume:"<< gs->type() <<"," << gs->volume() <<":translation:"<< gpgph.volume() << std::endl;

  return gsg;

}

void GeoShapeTranslator::getShapeDefinition(const GeoShape* shape, double& hz, std::vector< GeoTrf::Vector3D>& vtx) {

  if (shape->type() == "Box") {
    const GeoBox* box = dynamic_cast<const GeoBox*> (shape); 
    double hx = box->getXHalfLength();
    double hy = box->getYHalfLength();
    hz = box->getZHalfLength();
      
    vtx.push_back(GeoTrf::Vector3D(-hx,-hy, hz));
    vtx.push_back(GeoTrf::Vector3D(-hx,+hy, hz));
    vtx.push_back(GeoTrf::Vector3D(+hx,+hy, hz));
    vtx.push_back(GeoTrf::Vector3D(+hx,-hy, hz));
  }

  if (shape->type() == "SimplePolygonBrep") {

    const GeoSimplePolygonBrep* spb = dynamic_cast<const GeoSimplePolygonBrep*> (shape); 
    hz = spb->getDZ();
    unsigned int nvtx = spb->getNVertices();

    std::vector<GeoTrf::Vector3D> vtxSPB;
    for (unsigned int i=0; i < nvtx; i++) vtxSPB.push_back(GeoTrf::Vector3D(spb->getXVertex(i),spb->getYVertex(i),hz));

    // consistent coding requires points to be ordered clockwise
    double clockwise = 0.;
    for (unsigned int iv = 0; iv < nvtx; iv++) {
      unsigned int iv1 = iv < nvtx-1 ? iv + 1 : iv + 1 - nvtx;
      double pn = (vtxSPB[iv1].cross(vtxSPB[iv])).z();
      clockwise += pn;
    }
    
    if (clockwise < 0.) for (int i = vtxSPB.size()-1; i>=0; i--) vtx.push_back(vtxSPB[i]);
    else for (unsigned int i=0; i< vtxSPB.size(); i++) vtx.push_back(vtxSPB[i]);
 
  }
  
}

const GeoShapeGeneric  GeoShapeTranslator::translateCurved(const GeoShape* shape, const GeoTrf::Transform3D& trf, int polyhedrize ) {
  
  if (shape->type() == "Tube" || shape->type() == "Tubs" ) {
    
    const GeoTube* tube = (shape->type() == "Tube") ? dynamic_cast<const GeoTube*> (shape) : nullptr;
    const GeoTubs* tubs = (shape->type() == "Tubs") ? dynamic_cast<const GeoTubs*> (shape) : nullptr;
    
    double hz = tube ? tube->getZHalfLength() : tubs->getZHalfLength();
    double rtmin = tube ? tube->getRMin() : tubs->getRMin();
    double rtmax = tube ? tube->getRMax() : tubs->getRMax();
    double rbmin = rtmin;
    double rbmax = rtmax;
    double sPhi = tubs ? tubs->getSPhi() : 0.;
    double dPhi = tubs ? tubs->getDPhi() : 2*acos(-1.);

    std::vector< zR_input > zR;    // order from top to bottom
    zR.push_back( zR_input( hz, rtmax, rtmin) );
    zR.push_back( zR_input(-hz, rtmax, rtmin) );
    
    GeoShapeGeneric gsg = translateCurvedElement( zR, sPhi, dPhi, trf, polyhedrize );

    // std::cout << "raw cylindrical shape:type, volume:"<< shape->type() <<"," << shape->volume() <<":translation:"<< gsg.volumePrimary() << std::endl;

    //GeoShapeGenericPH gpgph;
    //if ( gsg.isValid() && polyhedrize >=0 ) gpgph = GeoShapeGenericPH( gsg );   
    //if ( gpgph.isValid() ) std::cout << "polyhedrized cylindrical shape:type, volume:"<< shape->type() <<"," << shape->volume() <<":translation:"<< gpgph.volume() << std::endl;
    
    return gsg;
  }
  
  if ( shape->type() == "Pcon") {   
    
    const GeoPcon* pcon = dynamic_cast<const GeoPcon*> (shape);
    
    double sPhi = pcon->getSPhi();
    double dPhi = pcon->getDPhi();
    bool sector = dPhi < 2*acos(-1.);
    unsigned int nplanes = pcon->getNPlanes();
    int pord = ( pcon->getZPlane(0) < pcon->getZPlane(nplanes-1) ) ? -1 : 1;
    
    std::vector< zR_input> zR;
    
    for (unsigned int iz = 0; iz < nplanes; iz++) {
      
      double z = pcon->getZPlane(iz); 
      double rmin = pcon->getRMinPlane(iz); 
      double rmax = pcon->getRMaxPlane(iz);

      if ( zR.size() && std::abs(z-zR.back().z) < m_tolerance && std::abs(rmin-zR.back().rInn) < m_tolerance && std::abs(rmax-zR.back().rOut) < m_tolerance ) continue;

      if ( pord >0 ) zR.push_back( zR_input( z, rmax, rmin ) );
      else zR.insert(zR.begin(), zR_input( z, rmax, rmin ) );
    }

    GeoShapeGeneric gsg = translateCurvedElement( zR, sPhi, dPhi, trf, polyhedrize );

    // std::cout << "raw conical shape:type, volume:"<< shape->type() <<"," << shape->volume() <<":translation:"<< gsg.volumePrimary() << std::endl;

    //GeoShapeGenericPH gpgph;
    //if ( gsg.isValid() && polyhedrize >=0 ) gpgph = GeoShapeGenericPH( gsg );
    //if ( gpgph.isValid() ) std::cout << "polyhedrized conical shape:type, volume:"<< shape->type() <<"," << shape->volume() <<":translation:"<< gpgph.volume() << std::endl;

    return gsg;
    
  }

  std::cout << " WARNING : curved shape type not recognized, translate into dummy :" << shape->type() << std::endl;

  return GeoShapeGeneric();
}

const GeoShapeGeneric  GeoShapeTranslator::translateCurvedElement( std::vector< zR_input > zR, double sPhi, double dPhi,
							     const GeoTrf::Transform3D& trf, int polyhedrize ) {

  // here the generic surfaces are created
  std::vector< GeoSurfaceGeneric > surfaces;   // keep trace of global indices in local surface collection

  int indeC = m_surfaces.size();
  
  // start by defining phi sector bounds if present
  std::vector<size_t> sfL; std::vector<size_t> sfU; int phiL = -1; int phiU = -1;
  if ( dPhi < 2*acos(-1.) ) {  
    double phiSec = sPhi+dPhi; CurvedAuxiliary aux_phi(std::pair<int,int>(indeC+2,2)); // multiple curved adjacent potentially, assigne the top
    GeoTrf::Vector3D refX( 0., 0., 0.5*(zR.front().z + zR.back().z) ); 
    GeoTrf::Vector3D normal( cos(phiSec+0.5*acos(-1.)),sin(phiSec+0.5*acos(-1.)),0.);    
    phiL = m_surfaces.size();
    m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * refX, trf.linear() * normal, 0, aux_phi ) );  surfaces.push_back(m_surfaces.back());
  }
      
  // upper phi sector bound
  if ( dPhi < 2*acos(-1.) ) {
    double phiSec = sPhi; CurvedAuxiliary aux_phi(std::pair<int,int>(indeC+2,3)); // multiple curved adjacent potentially, assigne the top
    GeoTrf::Vector3D refX( 0., 0., 0.5*(zR.front().z + zR.back().z));
    GeoTrf::Vector3D normal( cos(phiSec-0.5*acos(-1.)), sin(phiSec-0.5*acos(-1.)), 0.);
    phiU = m_surfaces.size();
    m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * refX, trf.linear() * normal, 0, aux_phi ) );  surfaces.push_back(m_surfaces.back());       
  }

  std::vector<GeoTrf::Vector3D> vtx; int topOuter = m_surfaces.size(); int topInner = m_surfaces.size();
  int currOuter = -1; int currInner = -1;

  CurvedAuxiliary aux_top(std::pair<int,int>(indeC,0)); 
  m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0., zR.front().z), trf.linear() * GeoTrf::Vector3D(0.,0., 1.), 0, aux_top) );
  surfaces.push_back(m_surfaces.back());

  std::vector<size_t> sfT;
  std::vector<surfaceBoundsByIndex > adjacent;
  if (phiU>=0) sfU.push_back(topOuter);
  std::vector<size_t> sfO; std::vector<size_t> sfI;
  
  for ( unsigned int iz = 1; iz < zR.size() ; iz++ ) {

    double hz = 0.5*(zR[iz-1].z-zR[iz].z);
    double zPos = 0.5*(zR[iz-1].z+zR[iz].z);

    if ( std::abs(hz) < m_tolerance ) {      // plane surface(s)
      double dOut = zR[iz].rOut - zR[iz-1].rOut;
      if ( std::abs(dOut) > m_tolerance ) {
	currOuter = m_surfaces.size();
	m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0.,zPos), trf.linear() * GeoTrf::Vector3D(0.,0., dOut > 0.? +1. : -1.) ) );
	surfaces.push_back(m_surfaces.back());
      }
      double dInn = zR[iz-1].rInn - zR[iz].rInn;
      if ( std::abs(dInn) > m_tolerance ) {
	currInner = m_surfaces.size();
	m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0.,zPos), trf.linear() * GeoTrf::Vector3D(0.,0., dInn > 0.? +1. : -1.) ) );
	surfaces.push_back(m_surfaces.back());
      }
    } else {                                 // curved surface(s)
      // outer shell : make sure it differs from previous
      if ( std::abs( zR[iz-1].rOut - zR[iz].rOut ) < m_tolerance ) {
	if ( iz==1 || std::abs(zR[iz-2].rOut-zR[iz].rOut)>m_tolerance )  {
	  CurvedAuxiliary aux(1, zR[iz].rOut, sPhi,dPhi, trf.linear() );
	  currOuter = m_surfaces.size();
	  m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0.,zPos), trf.linear() * GeoTrf::Vector3D(0.,0.,+1.), 1, aux) );  // outer cylinder shell
	  surfaces.push_back(m_surfaces.back());
	}
      } else {
	double xRef = hz*(zR[iz-1].rOut + zR[iz].rOut) / (zR[iz].rOut - zR[iz-1].rOut);
	double dir = xRef<0 ? +1. : -1.;
	double angle = atan(zR[iz-1].rOut / std::abs(hz - xRef) );
	if ( m_surfaces[topOuter].type()!=2 || std::abs( angle - m_surfaces[topOuter].aux().angle ) > m_tolerance ) {
	  CurvedAuxiliary aux(2,angle,sPhi,dPhi, trf.linear());
	  currOuter = m_surfaces.size();
	  m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0., xRef+zPos), trf.linear() * GeoTrf::Vector3D(0.,0.,dir), 2, aux) );  // outer conical shell
	  surfaces.push_back(m_surfaces.back());
	}
      }
      // inner shell 
      if ( std::abs( zR[iz-1].rInn - zR[iz].rInn ) < m_tolerance ) {
	if ( iz==1 || std::abs(zR[iz-2].rInn-zR[iz].rInn)>m_tolerance ) {
	  CurvedAuxiliary aux(1, zR[iz].rInn ,sPhi,dPhi, trf.linear());
	  currInner = m_surfaces.size();
	  m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0.,zPos), trf.linear() * GeoTrf::Vector3D(0.,0.,+1.), 1, aux, true ) );  // inner cylinder shell
	  surfaces.push_back(m_surfaces.back());
	}
      } else {
	double xRef = hz*(zR[iz-1].rInn + zR[iz].rInn) / (zR[iz].rInn - zR[iz-1].rInn);
	double dir = xRef<0 ? +1. : -1.;
	double angle = atan( zR[iz-1].rInn/ std::abs(hz - xRef) );
	if ( m_surfaces[topInner].type()!=2 || std::abs( angle - m_surfaces[topInner].aux().angle ) > m_tolerance ) {	  
	  CurvedAuxiliary aux(2,angle,sPhi,dPhi, trf.linear());
	  currInner = m_surfaces.size();
	  m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0., xRef+zPos), trf.linear() * GeoTrf::Vector3D(0.,0.,dir), 2, aux, true ) );  // inner conical shell
	  surfaces.push_back(m_surfaces.back());  
	}
      }
    }   // new surfaces done

    if (iz==1) {  // add top boundary
      sfT.push_back(currOuter);
      if (phiU >=0) sfT.push_back(phiU);
      if ( currInner>=0 ) sfT.push_back(currInner);
      if (phiL >=0) sfT.push_back(phiL);
      adjacent.push_back(surfaceBoundsByIndex(topOuter,sfT));
    } else {
      if (currOuter != topOuter ) {
	sfO.push_back(currOuter);
	adjacent.push_back(surfaceBoundsByIndex(topOuter,sfO));
      }
      if (currInner>=0 && currInner != topInner ) {
	sfI.push_back(currInner);
	adjacent.push_back(surfaceBoundsByIndex(topInner,sfI));
      }
    }

    if (phiL>=0 && currInner != topInner) sfL.push_back(currInner);
    if (phiU>=0 && currOuter != topOuter) sfU.push_back(currOuter);

    // prepare boundary loops for next step
    if (currOuter != topOuter) {
      sfO.clear();
      if (phiU >=0) sfO.push_back(phiU);
      sfO.push_back(topOuter);
      if (phiL >=0) sfO.push_back(phiL);
      topOuter = currOuter;
    }
    if (currInner>=0 && currInner != topInner) {
      sfI.clear();
      if (phiL >=0) sfI.push_back(phiL);
      sfI.push_back(topInner);
      if (phiU >=0) sfI.push_back(phiU);
      topInner = currInner;
    }
    
  }  // end loop over z planes
    
  // bottom surface
  int bottom = m_surfaces.size();
  CurvedAuxiliary aux_bottom(std::pair<int,int>(bottom,1));
  m_surfaces.push_back( GeoSurfaceGeneric(m_surfaces.size(), trf * GeoTrf::Vector3D(0.,0., zR.back().z), trf.linear() * GeoTrf::Vector3D(0.,0.,-1.), 0, aux_bottom) );
  surfaces.push_back(m_surfaces.back());

  // add remaining definitions
  sfO.push_back(bottom);
  adjacent.push_back(surfaceBoundsByIndex(topOuter,sfO));
  if ( sfI.size() ) {
    sfI.push_back(bottom);
    adjacent.push_back(surfaceBoundsByIndex(topInner,sfI));
  }
  std::vector<size_t> sfB;
  sfB.push_back(topOuter);
  if (phiL >=0) sfB.push_back(phiL);
  if ( sfI.size() && topInner>=0 ) sfB.push_back(topInner);
  if (phiU >=0) sfB.push_back(phiU);
  adjacent.push_back(surfaceBoundsByIndex(bottom,sfB));
  // phi sectors
  if (phiU>=0) {
    sfU.push_back(bottom); for (int il = sfL.size()-1; il>=0; il--) sfU.push_back(sfL[il]);
    adjacent.push_back(surfaceBoundsByIndex(phiU,sfU));
  }
  if (phiL>=0) {
    sfL.clear(); for (int iu = 0; iu< sfU.size(); iu++) sfL.insert(sfL.begin(),sfU[iu]);
    adjacent.push_back(surfaceBoundsByIndex(phiL,sfL));
  }

  return GeoShapeGeneric( surfaces, adjacent );
    
} 

void GeoShapeTranslator::getShapeDefinition(const GeoShape* shape, double& hz, std::vector< GeoTrf::Vector3D>& vtx_top, std::vector< GeoTrf::Vector3D>& vtx_bottom ) {

  if (shape->type() == "Trd") {
    const GeoTrd* trd = dynamic_cast<const GeoTrd*> (shape); 
    double hx1 = trd->getXHalfLength1();
    double hx2 = trd->getXHalfLength2();
    double hy1 = trd->getYHalfLength1();
    double hy2 = trd->getYHalfLength2();
    hz = trd->getZHalfLength();
      
    vtx_top.push_back(GeoTrf::Vector3D(-hx2,-hy2, hz));
    vtx_top.push_back(GeoTrf::Vector3D(-hx2,+hy2, hz));
    vtx_top.push_back(GeoTrf::Vector3D(+hx2,+hy2, hz));
    vtx_top.push_back(GeoTrf::Vector3D(+hx2,-hy2, hz));
    vtx_bottom.push_back(GeoTrf::Vector3D(-hx1,-hy1,-hz));
    vtx_bottom.push_back(GeoTrf::Vector3D(-hx1,+hy1,-hz));
    vtx_bottom.push_back(GeoTrf::Vector3D(+hx1,+hy1,-hz));
    vtx_bottom.push_back(GeoTrf::Vector3D(+hx1,-hy1,-hz));
  }

  if (shape->type() == "Trap") {
    const GeoTrap* trap = dynamic_cast<const GeoTrap*> (shape);
    
    hz = trap->getZHalfLength();  // z half length
    double dy1 = trap->getDydzn();       // y half length at -z
    double dx1 = trap->getDxdyndzn();    // x half length at -z, -y 
    double dx2 = trap->getDxdypdzn();    // x half length at -z, +y
    double dy2 = trap->getDydzp();       // y half length at +z
    double dx3 = trap->getDxdyndzp();    // x half length at +z, -y 
    double dx4 = trap->getDxdypdzp();    // x half length at +z, +y
    double alpha1 = trap->getAngleydzn(); 
    double alpha2 = trap->getAngleydzp();
    double tanTheta = std::tan(trap->getTheta());
    double phi = trap->getPhi();
    
    double dzTthetaCphi = hz * tanTheta * std::cos(phi);
    double dzTthetaSphi = hz * tanTheta * std::sin(phi);
    double dy1Talpha1 = dy1 * std::tan(alpha1);
    double dy2Talpha2 = dy2 * std::tan(alpha2);
    
    double x1 =-dzTthetaCphi - dy1Talpha1 - dx1;
    double x2 =-dzTthetaCphi + dy1Talpha1 - dx2;
    double x3 = dzTthetaCphi - dy2Talpha2 - dx3;
    double x4 = dzTthetaCphi + dy2Talpha2 - dx4;
    double x5 =-dzTthetaCphi - dy1Talpha1 + dx1;
    double x6 =-dzTthetaCphi + dy1Talpha1 + dx2;
    double x7 = dzTthetaCphi - dy2Talpha2 + dx3;
    double x8 = dzTthetaCphi + dy2Talpha2 + dx4;
    
    double y1 =-dzTthetaSphi - dy1;
    double y2 = dzTthetaSphi - dy2;
    double y3 =-dzTthetaSphi + dy1;
    double y4 = dzTthetaSphi + dy2;
    
    vtx_top.push_back(GeoTrf::Vector3D( x3, y2, hz));
    vtx_top.push_back(GeoTrf::Vector3D( x4, y4, hz));
    vtx_top.push_back(GeoTrf::Vector3D( x8, y4, hz));
    vtx_top.push_back(GeoTrf::Vector3D( x7, y2, hz));
    vtx_bottom.push_back(GeoTrf::Vector3D( x1, y1,-hz));
    vtx_bottom.push_back(GeoTrf::Vector3D( x2, y3,-hz));
    vtx_bottom.push_back(GeoTrf::Vector3D( x6, y3,-hz));
    vtx_bottom.push_back(GeoTrf::Vector3D( x5, y1,-hz));
  }

  return;
  
}

bool GeoShapeTranslator::topSymBottom(const GeoShape* shape ) const {

  if (shape->type() == "Box")  return true;
  else if (shape->type() == "SimplePolygonBrep")  return true;

  return false;  
}

bool GeoShapeTranslator::curved(const GeoShape* shape ) const {

  if (shape->type() == "Tube")  return true;
  else if (shape->type() == "Tubs")  return true;
  else if (shape->type() == "Pcon")  return true;

  return false;
}

