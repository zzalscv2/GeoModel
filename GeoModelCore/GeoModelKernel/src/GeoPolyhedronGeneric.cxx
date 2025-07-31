/*
  Copyright (C) 2002-2017 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoModelKernel/GeoPolyhedronGeneric.h"
#include "GeoModelKernel/GeoShapeAction.h"
#include "GeoModelKernel/GeoBox.h"
#include "GeoModelKernel/GeoTrd.h"
#include "GeoModelKernel/GeoTrap.h"
#include "GeoModelKernel/GeoTube.h"
#include "GeoModelKernel/GeoTubs.h"
#include "GeoModelKernel/GeoPcon.h"
#include "GeoModelKernel/GeoSimplePolygonBrep.h"
#include "GeoModelKernel/GeoShapeShift.h"
#include <cmath>
#include <stdexcept>
#include <iostream>
#include <map>


const std::string GeoPolyhedronGeneric::s_classType = "PolyhedronGeneric";
const ShapeType GeoPolyhedronGeneric::s_classTypeID = 0x25;

GeoPolyhedronGeneric::GeoPolyhedronGeneric(const GeoShape* shape, const GeoTrf::Transform3D& transform, int polyhedrize) {

  std::vector<GeoTrf::Vector3D> vtx;
  m_transform = transform;

  if (shape->type() == "Box") {
    const GeoBox* box = dynamic_cast<const GeoBox*> (shape); 
    double hx = box->getXHalfLength();
    double hy = box->getYHalfLength();
    double hz = box->getZHalfLength();
      
    vtx.push_back(GeoTrf::Vector3D(-hx,-hy, hz));
    vtx.push_back(GeoTrf::Vector3D(-hx,+hy, hz));
    vtx.push_back(GeoTrf::Vector3D(+hx,+hy, hz));
    vtx.push_back(GeoTrf::Vector3D(+hx,-hy, hz));
    vtx.push_back(GeoTrf::Vector3D(+hx,-hy,-hz));
    vtx.push_back(GeoTrf::Vector3D(+hx,+hy,-hz));
    vtx.push_back(GeoTrf::Vector3D(-hx,+hy,-hz));
    vtx.push_back(GeoTrf::Vector3D(-hx,-hy,-hz));

    m_origin = 1;
  }

  if (shape->type() == "Trd") {
    const GeoTrd* trd = dynamic_cast<const GeoTrd*> (shape); 
    double hx1 = trd->getXHalfLength1();
    double hx2 = trd->getXHalfLength2();
    double hy1 = trd->getYHalfLength1();
    double hy2 = trd->getYHalfLength2();
    double hz = trd->getZHalfLength();
      
    vtx.push_back(GeoTrf::Vector3D(-hx2,-hy2, hz));
    vtx.push_back(GeoTrf::Vector3D(-hx2,+hy2, hz));
    vtx.push_back(GeoTrf::Vector3D(+hx2,+hy2, hz));
    vtx.push_back(GeoTrf::Vector3D(+hx2,-hy2, hz));
    vtx.push_back(GeoTrf::Vector3D(+hx1,-hy1,-hz));
    vtx.push_back(GeoTrf::Vector3D(+hx1,+hy1,-hz));
    vtx.push_back(GeoTrf::Vector3D(-hx1,+hy1,-hz));
    vtx.push_back(GeoTrf::Vector3D(-hx1,-hy1,-hz));

    m_origin = 2;
  }

  if (shape->type() == "Trap") {
    const GeoTrap* trap = dynamic_cast<const GeoTrap*> (shape);
    
    double dz = trap->getZHalfLength();  // z half length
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
    
    double dzTthetaCphi = dz * tanTheta * std::cos(phi);
    double dzTthetaSphi = dz * tanTheta * std::sin(phi);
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
    
    vtx.push_back(GeoTrf::Vector3D( x3, y2, dz));
    vtx.push_back(GeoTrf::Vector3D( x4, y4, dz));
    vtx.push_back(GeoTrf::Vector3D( x8, y4, dz));
    vtx.push_back(GeoTrf::Vector3D( x7, y2, dz));
    vtx.push_back(GeoTrf::Vector3D( x5, y1,-dz));
    vtx.push_back(GeoTrf::Vector3D( x6, y3,-dz));
    vtx.push_back(GeoTrf::Vector3D( x2, y3,-dz));
    vtx.push_back(GeoTrf::Vector3D( x1, y1,-dz));

    m_origin = 2;   // TODO : distinguish from Trd for debugging
  }

  if (shape->type() == "Box" || shape->type() == "Trd" || shape->type() == "Trap" ) {

    addVertices(vtx, transform);
    std::vector<size_t> f0 = {0,1,2,3};
    addFace(f0);
    std::vector<size_t> f1 = {4,5,6,7};
    addFace(f1);
    std::vector<size_t> f2 = {0,7,6,1};
    addFace(f2);
    std::vector<size_t> f3 = {3,4,7,0};
    addFace(f3);
    std::vector<size_t> f4 = {2,5,4,3};
    addFace(f4);
    std::vector<size_t> f5 = {1,6,5,2};
    addFace(f5);

    for (unsigned int i=0; i<getNFaces(); i++) {
      vtx_loop lv = m_Faces[i].loops[0].vertices;
      m_Normals.push_back(((m_Vertices[lv[0]]-m_Vertices[lv[1]]).cross(m_Vertices[lv[2]]-m_Vertices[lv[1]])).normalized() );
    }

    construct();

    std::cout << " GeoPolyhedronGeneric constructor from Box/Trd status:" << getStatus() << std::endl;
    if (isValid() ) std::cout << " Box/Trd transcript: volume gpg, ori:" << volume() << "," <<  shape->volume() << std::endl;

  } else if (shape->type() == "SimplePolygonBrep") {

    const GeoSimplePolygonBrep* spb = dynamic_cast<const GeoSimplePolygonBrep*> (shape); 
    double hz = spb->getDZ();
    unsigned int nvtx = spb->getNVertices();
      
    for (unsigned int i=0; i < nvtx; i++) vtx.push_back(GeoTrf::Vector3D(spb->getXVertex(i),spb->getYVertex(i),hz));  
    for (unsigned int i=0; i < nvtx; i++) vtx.push_back(GeoTrf::Vector3D(spb->getXVertex(i),spb->getYVertex(i),-hz));

    // consistent coding requires points to be ordered clockwise
    double clockwise = 0.;
    for (unsigned int iv = 0; iv < nvtx; iv++) {
      unsigned int iv1 = iv < nvtx-1 ? iv + 1 : iv + 1 - nvtx;
      unsigned int iv2 = iv < nvtx-2 ? iv + 2 : iv + 2 - nvtx;
      double pn = ( (vtx[iv]-vtx[iv1]).cross(vtx[iv2]-vtx[iv1]).normalized() ).z();
      if ( std::abs(pn) > 1.e-3 )  clockwise += pn;
    }

    addVertices(vtx,transform);
        
    std::vector<size_t> f0; std::vector<size_t> f1;
    if (clockwise>0) {
      for (unsigned int i=0; i < nvtx; i++) f0.push_back(i);
      for (unsigned int i=2*nvtx-1; i >= nvtx; i--) f1.push_back(i);
    } else {
      for (int i=nvtx-1; i >= 0; i--) f0.push_back(i);
      for (int i=nvtx; i < 2*nvtx; i++) f1.push_back(i);
    }
    addFace(f0); addNormal(GeoTrf::Vector3D(0.,0.,1.),transform);
    addFace(f1); addNormal(GeoTrf::Vector3D(0.,0.,-1.),transform);
    
    for (unsigned int i=0; i<nvtx; i++) {
      std::vector<size_t> f; f.clear();
      if (clockwise>0) {
	f.push_back( i == nvtx-1 ? 0 : i+1); f.push_back(i); f.push_back(nvtx+i); f.push_back( i == nvtx-1 ? nvtx : nvtx+i+1);
      } else {
	f.push_back( i == nvtx-1 ? nvtx : nvtx+i+1); f.push_back(nvtx+i); f.push_back(i); f.push_back( i == nvtx-1 ? 0 : i+1); 
      }
      addFace(f); addNormal( (m_Vertices[f[0]]-m_Vertices[f[1]]).cross(m_Vertices[f[2]]-m_Vertices[f[1]]).normalized() );  
    }

    construct();

    // double-check normals and consistent ordering of faces
    for (unsigned int ip=2; ip<getNFaces(); ip++) {
      if (m_Normals[ip].norm()!=1) {
	vtx_loop lv = m_Faces[ip].loops[0].vertices;
	for (unsigned int iv=1; iv<lv.size()-2; iv++) {
	  // recalculate normal using other vertices
	  GeoTrf::Vector3D tn = ((m_Vertices[lv[iv]]-m_Vertices[lv[iv+1]]).cross(m_Vertices[lv[iv+2]]-m_Vertices[lv[iv+1]])).normalized();
	  if (tn.norm()>0) { m_Normals[ip] = tn; break; }
	}
      }
    }

    m_origin = 3;

    if (isValid() ) std::cout << " SimplePolygonBrep transcript: volume gpg, ori:" << volume() << "," <<  shape->volume() << std::endl;
    else std::cout << "  SimplePolygonBrep transcript into GeoPolyhedronGeneric fails " << std::endl;
    
  }
  else if ( (shape->type() == "Tube" || shape->type() == "Tubs") ) {   

    m_origin = 4;

    if (polyhedrize == 0) {
      m_status = 1; return;      
    }

    // for booking purposes, the curved surfaces get virtual indices 0 (outer) and 1 (inner) 

    const GeoTube* tube = (shape->type() == "Tube") ? dynamic_cast<const GeoTube*> (shape) : nullptr;
    const GeoTubs* tubs = (shape->type() == "Tubs") ? dynamic_cast<const GeoTubs*> (shape) : nullptr;
    
    double hz = tube ? tube->getZHalfLength() : tubs->getZHalfLength();
    double rmin = tube ? tube->getRMin() : tubs->getRMin();
    double rmax = tube ? tube->getRMax() : tubs->getRMax();
    double sPhi = tubs ? tubs->getSPhi() : 0.;
    double dPhi = tubs ? tubs->getDPhi() : 2*acos(-1.);
    bool sector = dPhi < 2*acos(-1.);
    
    int nsplit = dPhi>acos(-1.) ? polyhedrize : int(0.5*polyhedrize);
    if ( nsplit < 2 ) nsplit = 2;
   
    // build outer shell
    double ff = 0.5*dPhi/nsplit;
    double rx = rmax * sqrt( ff / sin(ff) / cos(ff) ); 
    for (unsigned int i=0; i < nsplit; i++) vtx.push_back(GeoTrf::Vector3D(rx*cos(sPhi+dPhi-i*2*ff),rx*sin(sPhi+dPhi-i*2*ff),hz));  
    
    std::vector<size_t> f0;  std::vector<size_t> f0_inner;  
    for (unsigned int i=0; i < nsplit; i++) f0.push_back(i);
    
    // sector needs the closing vertex,too
    if ( sector || rmin>0 ) {
      if (sector || (rmin>0 && !m_allowInnerLoops) ) f0.push_back(vtx.size()); vtx.push_back(GeoTrf::Vector3D(rx*cos(sPhi),rx*sin(sPhi),hz)); 
      if (!(rmin>0) ) {  // need the central point
	f0.push_back(vtx.size()); vtx.push_back(GeoTrf::Vector3D(0.,0.,hz)); 
      }
    }
    // add cutout / extension
    if (rmin>0) {
      // add inner ring mirrored 
      int nv = vtx.size();   // outer ring vertex count
      double rn = rmin * sqrt( ff / sin(ff) / cos(ff) );
      for (int i = nv-1; i >= 0; i--) {
	vtx.push_back(GeoTrf::Vector3D(rn/rx*vtx[i].x(),rn/rx*vtx[i].y(),hz));
      }
      if ( sector ) {    // as part of a single loop if not full angle
        for (unsigned int i = nv; i< 2*nv; i++) f0.push_back(i);
	addFace(f0);
      } else {
	if (!m_allowInnerLoops) {    // adding extension - duplicating some vertices !
	  for (unsigned int i = nv; i< 2*nv; i++) f0.push_back(i);
	  addFace(f0);
	} else {
          for (unsigned int i = nv; i< 2*nv; i++) f0_inner.push_back(i);
	  addFace(m_Faces.size()-1,f0_inner, m_Faces.back().loops.size()-1 );   // additional inner loop
	}
      }	
    } else addFace(f0);
	  
    addNormal(GeoTrf::Vector3D(0.,0.,1.),transform);

    int mv = vtx.size();
    for (unsigned int i=0; i<mv; i++) {
      vtx.push_back(GeoTrf::Vector3D(vtx[i].x(),vtx[i].y(),-hz));
    }

    // mirror the outer loop
    int ntop = f0.size();
    std::vector<size_t> f1;
    for (int i=ntop-1; i>=0; i--) f1.push_back(f0[i]+mv); 
    addFace(f1); addNormal(GeoTrf::Vector3D(0.,0.,-1.),transform);

    // mirror the inner loop
    int ntopin = f0_inner.size();
    if (ntopin>0) {
      std::vector<size_t> f1_inner;
      for (int i=ntopin-1; i>=0; i--) f1_inner.push_back(f0_inner[i]+mv); 
      addFace( m_Faces.size()-1, f1_inner, m_Faces.back().loops.size()-1);   // additional inner loop
    }
    //
    addVertices(vtx,transform);

    // lateral faces for the outer loop
    for (unsigned int i=0; i<ntop; i++) {
      std::vector<size_t> f; f.clear();
      f.push_back( i == ntop-1 ? f0[0] : f0[i+1]); f.push_back(f0[i]); f.push_back(f0[i]+mv); f.push_back( i == ntop-1 ? f0[0]+mv : f0[i+1]+mv);
      addFace(f,-1,1); addNormal( (m_Vertices[f[0]]-m_Vertices[f[1]]).cross(m_Vertices[f[2]]-m_Vertices[f[1]]).normalized() );
    }

    // lateral faces for the inner loop
    for (unsigned int i=0; i<ntopin; i++) {
      std::vector<size_t> f; f.clear();
      f.push_back( i == ntopin-1 ? f0_inner[0] : f0_inner[i+1]); f.push_back(f0_inner[i]);
      f.push_back(f0_inner[i]+mv); f.push_back( i == ntopin-1 ? f0_inner[0]+mv : f0_inner[i+1]+mv);
      addFace(f,0,2); addNormal( (m_Vertices[f[0]]-m_Vertices[f[1]]).cross(m_Vertices[f[2]]-m_Vertices[f[1]]).normalized() );
    }

    construct();

    if (!isValid() ) std::cout << " GeoPolyhedronGeneric constructor from Tube/Tubs not valid" << std::endl;
    else std::cout << " Tub transcript: volume gpg, ori:" << volume() << "," <<  shape->volume() <<":nfaces:" << getNFaces() <<":unph:" << getNFacesUnpolyhedrized()<< std::endl;

  }
  else if ( shape->type() == "Pcon") {   
   
    m_origin = 5;

    if ( polyhedrize == 0 ) {
      m_status = 1; return;
    }
    
    const GeoPcon* pcon = dynamic_cast<const GeoPcon*> (shape);

    double sPhi = pcon->getSPhi();
    double dPhi = pcon->getDPhi();
    bool sector = dPhi < 2*acos(-1.);
    unsigned int nplanes = pcon->getNPlanes();
    double pord = ( pcon->getZPlane(0) < pcon->getZPlane(nplanes-1) ) ? -1. : 1.;
    int nsplit = dPhi>acos(-1.) ? polyhedrize : int(0.5*polyhedrize);
    
    if ( nsplit < 2 ) nsplit = 2;

    double ff = 0.5*dPhi/nsplit;

    std::vector<size_t> f; std::vector<size_t> f_inner; int nv = 0; int ntop = 0; int ntopin = 0; int mv = 0;

    double z=1.e5; double rmin=1.e5; double rmax=1.e5;

    for ( unsigned int iz = 0; iz < nplanes; iz++) {

      // sanity check
      if ( std::abs(z - pcon->getZPlane(iz)) < 1.e-5 && std::abs(rmin - pcon->getRMinPlane(iz)) < 1.e-5 && std::abs(rmax - pcon->getRMaxPlane(iz)) < 1.e-5 ) {
	std::cout << "VERIFY Pcon definition: duplicated planes:"<< z << std::endl;
	continue;
      }
      
      z = pcon->getZPlane(iz);
      rmin = pcon->getRMinPlane(iz);
      rmax = pcon->getRMaxPlane(iz);
    
      // build outer shell
      double rx = rmax * sqrt( ff / sin(ff) / cos(ff) );       // to preserve the face area 
      if (pord>0) 
	for (unsigned int i=0; i < nsplit; i++) vtx.push_back(GeoTrf::Vector3D(rx*cos(sPhi+dPhi-i*2*ff),rx*sin(sPhi+dPhi-i*2*ff),z));
      else 
	for (unsigned int i=0; i < nsplit; i++) vtx.push_back(GeoTrf::Vector3D(rx*cos(sPhi+i*2*ff),rx*sin(sPhi+i*2*ff),z));

      if (sector || rmin>0) {     
	if (sector || (rmin>0 && !m_allowInnerLoops) ) { // sector needs the closing vertex,too
	  if (pord>0) vtx.push_back(GeoTrf::Vector3D(rx*cos(sPhi),rx*sin(sPhi),z));  
	  else  vtx.push_back(GeoTrf::Vector3D(rx*cos(sPhi+dPhi),rx*sin(sPhi+dPhi),z)); 
	}
	if (!(rmin>0) )  vtx.push_back(GeoTrf::Vector3D(0.,0.,z));   //  the central point needed
      }

      if (iz==0) nv = vtx.size();   // outer ring vertex count
      if (iz==0 || iz== nplanes-1) {
	f.clear(); f_inner.clear();
	if (iz==0) for (unsigned int i= vtx.size()-nv; i < vtx.size(); i++) f.push_back(i);
	else for (unsigned int i= vtx.size()-1; i >= vtx.size()-nv; i--) f.push_back(i);
      }
      
      // add cutout / extension
      if (rmin>0) {
	// add inner ring mirrored 
	double rn = rmin * sqrt( ff / sin(ff) / cos(ff) );
	for (int i = nv-1; i >= 0; i--) {
	  vtx.push_back(GeoTrf::Vector3D(rn/rx*vtx[i].x(),rn/rx*vtx[i].y(),z));
	}
	if (iz==0 || iz== nplanes-1) {
	  if ( sector ) {    // as part of a single loop if not full angle
	    for (unsigned int i = vtx.size()-nv; i< vtx.size(); i++) f.push_back(i);
	    addFace(f);
	  } else {
	    if (!m_allowInnerLoops) {    // adding extension - duplicating some vertices !
	      for (unsigned int i = vtx.size()-nv; i< vtx.size(); i++) f.push_back(i);
	      addFace(f);
	    } else {
	      for (unsigned int i = vtx.size()-nv; i< vtx.size(); i++) f_inner.push_back(i);
	      addFace(m_Faces.size()-1,f_inner, m_Faces.back().loops.size()-1 );   // additional inner loop
	    }
	  }
	}	
      } else if (iz==0 || iz== nplanes-1) {
	addFace(f);
      }

      if (iz==0) addNormal(GeoTrf::Vector3D(0.,0.,+1.*pord),transform);
      if (iz==nplanes-1) addNormal(GeoTrf::Vector3D(0.,0.,-1.*pord),transform);
      
      if (iz==0) {
	ntop = f.size();
	ntopin = f_inner.size();
	mv = vtx.size();
      }
      
      if ( iz>0 ) {
	vtx_loop fl; 
	int nvx = vtx.size();
	for (unsigned int i=0; i<ntop; i++) {
	  fl.clear();
	  fl.push_back( i == ntop-1 ? nvx-2*mv : nvx-2*mv+i+1);
	  fl.push_back(nvx-2*mv+i);
	  fl.push_back(nvx-mv+i);
	  fl.push_back( i == ntop-1 ? nvx-mv : nvx-mv+i+1); 
	  addFace(fl,-1,iz+1); addNormal( (vtx[fl[0]]-vtx[fl[1]]).cross(vtx[fl[2]]-vtx[fl[1]]).normalized(), transform );
	}
	for (unsigned int i=0; i<ntopin; i++) { 
	  fl.clear();   
	  fl.push_back( i == ntop-1 ? f_inner[0] : f_inner[i+1]); fl.push_back(f_inner[i]);
		       fl.push_back(f_inner[i]-mv); f.push_back( i == ntop-1 ? f_inner[0]-mv : f_inner[i+1]-mv);
		       addFace(fl,0,10+iz+1); addNormal( (vtx[fl[0]]-vtx[fl[1]]).cross(vtx[fl[2]]-vtx[fl[1]]).normalized(), transform);
	}
      }
    }

    addVertices(vtx,transform);

    construct();

    std::cout << "checking Pcon transcript" << std::endl;
    
    if (!isValid() ) std::cout << " GeoPolyhedronGeneric constructor from Pcon not valid" << std::endl;
    if (isValid() ) std::cout << " Pcon transcript: volume gpg, ori:" << volume() << "," <<  shape->volume() << std::endl;

  } else if  ( shape->type() == "PolyhedronGeneric" ) {

    std::cout << "GPG to GPG conversion : not implemented yet " << std::endl; 

  } else m_status = 1;
  

}

GeoPolyhedronGeneric::GeoPolyhedronGeneric(const GeoPolyhedronGeneric& gpg) {
  
  m_Vertices = gpg.m_Vertices;
  m_Faces = gpg.m_Faces;
  m_Normals = gpg.m_Normals;
  m_origin = gpg.m_origin;   // only used for debugging of initial conversion from GeoShape
  construct();
  m_status = isValid() ? 0 : 2;
  
  // m_edges = gpg.m_edges;
  // m_missing_inverted_edges = gpg.m_missing_inverted_edges;
  
  // if (isValid()) fillSpans();
  
}

double GeoPolyhedronGeneric::volume () const {
  if (!isValid()) {
    std::cout <<"WARNING : volume requested for incomplete polyhedron" << std::endl;
    return 0.;
  }
  //
  GeoTrf::Vector3D refVtx = m_Vertices[0];  // reference point
  double vol = 0.;
  
  for (unsigned int i=0; i< getNFaces(); i++) {
    
    GeoTrf::Vector3D normal = faceNormal(i);
    std::vector<int> edge_index_loop = getEdges(i);
    if (!edge_index_loop.size()) continue;
    
    GeoTrf::Vector3D area(0.,0.,0.);
    for (auto edge_index : edge_index_loop) {
      area += m_Vertices[m_edges[edge_index].endpoints.second].cross(m_Vertices[m_edges[edge_index].endpoints.first]);
    }
    vol += 0.5 * area.norm() * (m_Vertices[m_edges[edge_index_loop[0]].endpoints.second]-refVtx).dot(normal) / 3.;
    
  }
  
  return std::abs(vol);
}

void GeoPolyhedronGeneric::extent (double& xmin, double& ymin, double& zmin,
				   double& xmax, double& ymax, double& zmax) const
{
  if (!isValid())
    throw std::runtime_error ("Extent requested for incomplete polyhedron");
  xmin = xmax = m_Vertices[0].x();
  ymin = ymax = m_Vertices[0].y();
  zmin = zmax = m_Vertices[0].z();
  for (size_t k = 1; k < m_Vertices.size(); ++k)
    {
      double x = m_Vertices[k].x();
      double y = m_Vertices[k].y();
      double z = m_Vertices[k].z();
      xmin = std::min(xmin, x);
      xmax = std::max(xmax, x);
      ymin = std::min(ymin, y);
      ymax = std::max(ymax, y);
      zmin = std::min(zmin, z);
      zmax = std::max(zmax, z);
    }
}

bool GeoPolyhedronGeneric::contains (double x, double y, double z) const
{
  return this->contains( GeoTrf::Vector3D(x,y,z) );
}

bool GeoPolyhedronGeneric::contains ( GeoTrf::Vector3D point, double precision,  bool debugMode ) const
{
  // TODO : make the method independent from the direction of normals ( so that it can be used for their validation )
  if (debugMode) std::cout <<"test inside for point:" << point.x()<<"," <<point.y()<<"," << point.z()
			   <<":distance from ref:"<< ( point - getRefPoint() ).norm() <<" compare with span:" << getRefSpan() <<  std::endl;
  
  // compare with object extent
  if ( ( point - getRefPoint() ).norm() > getRefSpan() ) {
    if (debugMode) std::cout << " distance from ref point exceeds span " << std::endl;
    return false;
  }
  
  // algorithm : count intersection with faces along probe line : point+(0,0,1)*t
  // odd/even number of intersections : inside/outside
  
  bool ineg = false; bool ipos = false;
  GeoTrf::Vector3D probeDir(0.,0.,1.);
  std::vector<GeoTrf::Vector3D> intersections;     // keep trace of intersections to intervene when an edge is hit
  
  for (auto vi : m_Vertices) if ( (vi - point).norm() < precision) return true;
  
  if (debugMode) for (auto vi : m_Vertices) std::cout <<"input vertices:" << vi.x() <<"," << vi.y() <<"," << vi.z() << std::endl;  
  
  double h,pn,dist;
  for (size_t i=0; i< getNFaces() ; i++) {
    GPG_face face= getFace(i);
    if (!face.loops.size() || face.loops[0].vertices.size() < 3) continue;
    // check if point lays within the face
    GeoTrf::Vector3D n = this->faceNormal(i);
    
    h = ( m_Vertices[face.loops[0].vertices[0]] - point).dot(n);    // nearest distance point - plane
    
    if (  std::abs(h) < precision ) {
      if ( insideFace(i, point, precision, debugMode) ) {
	if (debugMode) std::cout << "point at face:"<< i << std::endl;
	return true;
      }
    }
    
    pn = probeDir.dot(n);                       // dot product normal*probe direction
    if ( std::abs(pn) > 1.e-9 ) {
      dist = h / pn;
      GeoTrf::Vector3D ix = point + dist*probeDir ;
      if ( insideFace(i, GeoTrf::Vector3D( ix ), precision, debugMode ) ) {
	if ( std::abs(dist) < precision ) {
	  if (debugMode) std::cout << "point at face:"<< i << std::endl;
	  return true;
	}
	bool edgeHit = false;
	for ( auto px : intersections ) if ((ix - px).norm() < precision ) edgeHit = true;
	if (!edgeHit) {
	  if (dist > precision) ipos ^= true;
	  else if (dist < -precision) ineg ^= true;
	  if (debugMode) std::cout << "valid intersection with face:" << i << ":at distance:" << dist <<":pos:" << ipos <<":neg:" << ineg << std::endl;
	  intersections.push_back(ix);
	}
      }
    }
  }

  if (debugMode) std::cout <<"test inside for point returns:" << (ipos && ineg) << std::endl;
  
  return ipos && ineg;   // TODO check if not compatible
}

/*
std::vector<std::pair<int,double> > GeoPolyhedronGeneric::intersectionWithLine( GeoTrf::Vector3D point, GeoTrf::Vector3D probe, double precision,  bool debugMode ) const
{
  
  // algorithm : count intersection with faces along probe line : point+probe*t
  std::vector<std::pair<int,double> > intersections;     // keep trace of intersections to intervene when an edge is hit
    
  double h,pn,dist;
  for (size_t i=0; i< getNFaces() ; i++) {
    GPG_face face= getFace(i);
    if (!face.loops.size() || face.loops[0].vertices.size() < 3) continue;
    // check if point lays within the face
    GeoTrf::Vector3D n = this->faceNormal(i);
    
    h = ( m_Vertices[face.loops[0].vertices[0]] - point).dot(n);    // nearest distance point - plane

    pn = probe.dot(n);                       // dot product normal*probe direction
    if ( std::abs(pn) > 1.e-9 ) {
      dist = h / pn;
      GeoTrf::Vector3D ix = point + dist*probe ;
      
      if ( insideFace(i, GeoTrf::Vector3D( ix ), precision, debugMode ) ) {
	if (debugMode) std::cout << "point at face:"<< i << std::endl;
	std::pair<int,double> x(i,dist);
	std::vector<std::pair<int,double> >::iterator it = intersections.begin();
	while (it!=intersections.end() && (*it).second<x.second) it++;
	intersections.insert(it,x);
      }
    }
  }
  
  return intersections;  
}
*/

void GeoPolyhedronGeneric::addVertices(std::vector<GeoTrf::Vector3D> vertices, GeoTrf::Transform3D transform)
{
  m_Vertices = vertices;
  
  bool isIdentity = true;
  if (transform.translation().norm() > std::numeric_limits<float>::epsilon() ) isIdentity = false;
  if (isIdentity) {
    const GeoTrf::RotationMatrix3D& rot = transform.linear();
    for (int i=0; i<3; i++) if ( std::abs(GeoTrf::Vector3D::Unit(i).dot(rot*GeoTrf::Vector3D::Unit(i)) - 1 ) > std::numeric_limits<float>::epsilon() ) isIdentity = false;
  }
  
  if (!isIdentity) for ( int i = 0; i < m_Vertices.size(); i++) m_Vertices[i] = transform * m_Vertices[i]; 
}

void GeoPolyhedronGeneric::addFace(std::vector<size_t> vx, int inner, size_t id ) {   // converted into single-loop new face
  
  GPG_loop loop(vx,inner);
  GPG_face new_face; new_face.loops.push_back(loop); new_face.gsg = id;
  m_Faces.push_back(new_face);
  
}

void GeoPolyhedronGeneric::addFace(unsigned int index, std::vector<size_t> vx, int inner) {   // adding a loop to existing face
  
  GPG_loop loop(vx,inner);
  m_Faces[index].loops.push_back(loop);
  
}

void GeoPolyhedronGeneric::addFace(GPG_face face, size_t id) { // new multi-loop face
  face.gsg = id;
  m_Faces.push_back(face);
}
  
void GeoPolyhedronGeneric::addNormal(GeoTrf::Vector3D n, GeoTrf::Transform3D transform )
{
  m_Normals.push_back(transform.linear()*n);
}


GeoTrf::Vector3D GeoPolyhedronGeneric::faceNormal(unsigned int i) const
{

  if (!m_Normals.size() ) {   // recalculate normals
    for (unsigned int i=0; i<getNFaces(); i++) {
      int loop_index=0 ; GPG_face face = getFace(i);
      if (face.loops.size()>1) for (unsigned int il = 0; il<face.loops.size(); il++) if (face.loops[il].inverted<0) { loop_index=il; break;}
      std::vector<size_t> lv=face.loops[loop_index].vertices;
      m_Normals.push_back(
        ( (m_Vertices[lv[0]]-m_Vertices[lv[1]]).cross(m_Vertices[lv[2]]-m_Vertices[lv[1]])).normalized() ) ;
      // check orientation 
      for (unsigned int iv=0; iv<lv.size()-2; iv++) {
	GeoTrf::Vector3D ref = 0.5*(m_Vertices[lv[iv]] + 0.5*(m_Vertices[lv[iv+1]]+m_Vertices[lv[iv+2]]));
	if (insideFace(i,ref)) {
	  bool cn = contains( ref+1.e-3*m_Normals.back());
	  if ( cn != contains( ref-1.e-3*m_Normals.back()) ) {   // valid test point
	    if (cn) m_Normals.back() = -1.* m_Normals.back(); 
	    break;
	  }
	}
      }
    }    
  }
  
  return m_Normals[i];
}



bool GeoPolyhedronGeneric::insideFace(unsigned int i, GeoTrf::Vector3D point, double precision, bool debugMode) const
{
  std::vector<int> edge_index_loop = getEdges(i);
  if (!edge_index_loop.size()) return false;

  if ( std::abs(( point - m_Vertices[m_edges[edge_index_loop[0]].endpoints.first]).dot(faceNormal(i) ) ) > precision ) {
    if (debugMode) std::cout << "insideFace called for point not on plane" << std::endl;
    return false;
  }

  GeoTrf::Vector3D probe = getRefPoint(i) - point ;   

  // check span
  if ( probe.norm() > getRefSpan(i)+1. ) {
    if (debugMode) std::cout << "insideFace called for point outside span:probe" << probe.norm() <<" span for face:" <<getRefSpan(i)<<":overall span:"<< getRefSpan() <<  std::endl;
    if (!debugMode) return false;
  }

  // vertex
  for (auto ie : edge_index_loop) if ( (m_Vertices[m_edges[ie].endpoints.first] - point).norm()< precision ) {
    if (debugMode) std::cout << "insideFace vertex hit" << std::endl;
    return true;
  }

  // save valid intersections in order to handle case when probe hits a vertex ( double intersection )
  std::vector<GeoTrf::Vector3D> valid_intersections;
   
  if ( probe.norm() < precision) return true;  // on edge

  bool in = false;
  double d,dist,t;

  if (debugMode) {
    std::cout << "insideFace:" << i <<":test point:" << point.x() <<"," << point.y() <<"," << point.z() << std::endl;
    std::cout << "insideFace:probe:" << probe.x() <<"," << probe.y() <<"," << probe.z() <<":norm:" << probe.norm()<< std::endl;
    for ( auto ie : edge_index_loop ) {
      GeoTrf::Vector3D iv = m_Vertices[m_edges[ie].endpoints.first];
      std::cout << "face vertices:" << iv.x() <<"," << iv.y() <<"," << iv.z() << std::endl;
    }
  }
  
  for (auto ie : edge_index_loop) {

    GeoTrf::Vector3D einit = m_Vertices[m_edges[ie].endpoints.first];
    GeoTrf::Vector3D edge = m_Vertices[m_edges[ie].endpoints.second] - einit;
    double ee = edge.norm();
    if (debugMode) std::cout << "insideFace:edge:" << edge.x() <<"," << edge.y() <<"," << edge.z() <<":norm:" << ee<< std::endl;

    // dist and t in units (probe, edge)
    bool lineIntersect = intersectLines( point, probe, einit, edge, dist, t, d);
    
    // on edge
    if ( (point-einit).cross(edge).norm()/ee/ee < precision ) {
      double td = ( point - einit ).dot(edge)/ee/ee;
      if (td*ee > -precision && (td-1.)*ee < precision) {
	if (debugMode) std::cout << "insideFace: point on edge" << std::endl;  
	return true;
      }
    }
    
    if (!lineIntersect && std::abs(d) > precision ) continue;

    if (!lineIntersect) { // point on edge line
      double td = ( point - einit ).dot(edge)/ee/ee;
      if (td*ee > -precision && (td-1.)*ee < precision) return true;  // does not count as intersection otherwise
    }
    if (!lineIntersect) continue;
    //
    if (debugMode) std::cout << "insideFace:intersecting line:" << m_edges[ie].endpoints.first <<"->" <<m_edges[ie].endpoints.second <<":d:"<<  d << ":dist:" << dist <<":t:" << t << std::endl;
    if ( std::abs(d)< 1.e-3 && t*ee >- precision && (t-1.)*ee < precision ) {     // TODO calculate error on d to remove hardcoded tolerance
      //
      if (fabs(dist*probe.norm()) < precision ) return true;
      // check if not found already
      GeoTrf::Vector3D xn = einit+t*edge;
      bool known = false; for ( auto x : valid_intersections ) if ( (xn -x).norm() < precision ) known = true;
      if (!known) {
	in ^= dist>0;
	valid_intersections.push_back(xn);
	if (debugMode) std::cout <<"insideFace:collecting valid intersection:" << xn.x() <<"," << xn.y() <<"," << xn.z()<< ":insideFace current:" << in  << std::endl;
      }
      if ( (xn-point).norm() < precision ) return true;  // point on edge 
    }

  }

  if (debugMode) std::cout << "insideFace returns:" << in << std::endl;

  return in;
  
}

void GeoPolyhedronGeneric::exec(GeoShapeAction *action) const
{
  action->handleShape(this);
}


bool GeoPolyhedronGeneric::intersectLines(GeoTrf::Vector3D A, GeoTrf::Vector3D a, GeoTrf::Vector3D B, GeoTrf::Vector3D b, double& da, double& db, double& dx) const
{
  // lines parametrization : A + a*da , B + b*db ; a,b define "units" of distances da, db
  // return value : closest distance between lines in native [mm] units
  
  // scalars
  double ab = a.dot(b); double a2 = a.dot(a); double b2 = b.dot(b);
  double ABa = (A-B).dot(a);
  double ABb = (A-B).dot(b);


  // special cases
  if ( std::abs(ab)/sqrt(a2*b2)<1.e-9 ) {     // to ensure sufficient precision
    da = -ABa / a2;
    db = ABb / b2;
    dx = (A + da*a -B - db*b).norm();
    return true;
  }

  if ( a2*b2 == ab*ab ) {     // parallel lines
    da = 0; db = 0;
    dx = ((A-B).cross(b)).norm()/b.norm();
    return false;       
  }

  da = (ABb*ab -b2*ABa) / (a2*b2 - ab*ab);
  db = (ABa + a2*da) / ab;
  dx = (A + da*a -B - db*b).norm();
  return true;
  
}

GeoTrf::Vector3D GeoPolyhedronGeneric::areaLoop(vtx_loop loop) const {

  int n = loop.size(); if ( n < 3 ) return GeoTrf::Vector3D(0.,0.,0.);
  
  GeoTrf::Vector3D area = m_Vertices[loop[0]].cross(m_Vertices[loop[n - 1]]);
  for (int k = 1; k < n; ++k) area += m_Vertices[loop[k]].cross(m_Vertices[loop[k-1]]);

  return area;

}

bool GeoPolyhedronGeneric::isValid( bool debugMode) const
{

  for (unsigned int iv=0; iv<m_Vertices.size(); iv++) {
    GeoTrf::Vector3D pi = m_Vertices[iv];
    for (unsigned int jv=0; jv<m_Vertices.size(); jv++) {
      if (jv==iv) continue;
      GeoTrf::Vector3D pj = m_Vertices[jv];
  }}

  bool edge_corrupt = false;
  for (unsigned int ie=0; ie<m_edges.size(); ie++) { GPG_edge edge = m_edges[ie];
    if (edge.edge_inverse < 0 ) edge_corrupt = true;
    else if (m_edges[edge.edge_inverse].edge_inverse != ie ) edge_corrupt = true;
    if (edge.edge_inverse < 0 )  std::cout << " GPG corrupted, no inverted edge found for :face:" << edge.face_index<<":endpoints:" << edge.endpoints.first
						    <<"," << edge.endpoints.second <<":PHP origin:" << getOrigin() << std::endl;
    else if (m_edges[edge.edge_inverse].edge_inverse != ie ) std::cout << " GPG corrupted, inconsistent inverted edge :face:" << edge.face_index<<":endpoints:" << edge.endpoints.first
						    <<"," << edge.endpoints.second <<":PHP origin:" << getOrigin() << std::endl;
  }

  
  for ( unsigned int ip=0; ip < getNFaces(); ip++) {
    GPG_face face = getFace(ip);
    for (auto il : face.loops) {
      /*
      if ( areaLoop(il.vertices).dot(faceNormal(ip)) < 0 && il.inverted<0 ) std::cout << "ANOMALY : negative area for outer loop in face:"<< ip <<":PHP origin:" << getOrigin()<< std::endl;
      else if ( areaLoop(il.vertices).dot(faceNormal(ip)) > 0 && il.inverted>=0 ) std::cout << "ANOMALY : positive area for inner loop in face:"<< ip <<":PHP origin:" << getOrigin() << std::endl;
      */
    }
  }

  // vertex outside plane
  for ( unsigned int ip=0; ip < getNFaces(); ip++) {
    GPG_face face = getFace(ip);
    GeoTrf::Vector3D ref = getRefPoint(ip);
    GeoTrf::Vector3D normal = faceNormal(ip);
    for (auto il : face.loops) {
      for (auto iv : il.vertices ) {
	GeoTrf::Vector3D pi = m_Vertices[iv];
	if ( ( pi-ref ).dot(normal) > 1.e-5)  std::cout << "ANOMALY : vertex out of plane:"<< ip <<":" << iv <<":"<<   ( pi-ref ).dot(normal) << ":PHP origin:" << getOrigin() << std::endl;
	if ( ( pi-ref ).dot(normal) > 1.e-5)  printFace(ip);
	if ( ( pi-ref ).dot(normal) > 1.e-5)  throw std::runtime_error ("ABORT vertex out of plane");
      }
    }
  }
  
  //if (edge_corrupt) throw std::runtime_error ("ABORT inconsistent edge definition:");

  if ( m_status > 0 ) return false;

  return true;   
}

void GeoPolyhedronGeneric::fillEdges() {

  m_edges.clear();

  // first loop to collect edges
  for ( unsigned int ip = 0; ip < m_Faces.size(); ip++) { GPG_face face = m_Faces[ip]; 
    for ( unsigned int il = 0; il < face.loops.size(); il++ ) { vtx_loop vl = face.loops[il].vertices;
      m_Faces[ip].loops[il].edge_loop.first = m_edges.size();
      for ( unsigned int iv = 0; iv < vl.size(); iv++) { 
	vtx_pair ep = vtx_pair( vl[iv], iv != vl.size()-1 ? vl[iv+1] : vl[0] );
	m_edges.push_back( GPG_edge(ep,ip,il) );
      }
      m_Faces[ip].loops[il].edge_loop.second = m_edges.size()-1;
    }
  }
  // second loop to find adjacent faces / inverted edges
  for (unsigned int ie = 0; ie < m_edges.size(); ie++) { GPG_edge eprob = m_edges[ie];
    if ( eprob.edge_inverse >=0 && m_edges[eprob.edge_inverse].edge_inverse == ie ) continue;
    for (unsigned int je = 0; je < m_edges.size(); je++) { GPG_edge einv = m_edges[je];
      if ( einv.endpoints.first == eprob.endpoints.second && einv.endpoints.second == eprob.endpoints.first
	   && (einv.face_index!=eprob.face_index || einv.loop_index!=eprob.loop_index) ) {
	m_edges[ie].edge_inverse = je; m_edges[je].edge_inverse = ie; break;
      }
    }
    if ( m_edges[ie].edge_inverse < 0 ) {
      //std::cout << " GPG corrupted, no inverted edge found for :face:" << eprob.face_index<<":endpoints:" << eprob.endpoints.first
      //						    <<"," << eprob.endpoints.second << std::endl;
      m_missing_inverted_edges.push_back(ie);
      m_status = 2;
    }
  }

}


void GeoPolyhedronGeneric::fillSpans() {

  // calculate reference points and span for volumes
  m_cog = m_Vertices.size() ? m_Vertices[0] : GeoTrf::Vector3D(0.,0.,0.);
  for (unsigned int iv = 1; iv < m_Vertices.size(); iv++) m_cog = m_cog + m_Vertices[iv];
  if (m_Vertices.size()) m_cog = 1./m_Vertices.size()*m_cog;
  m_span = 0.;
  for ( auto vx : m_Vertices ) m_span = std::max( m_span, (vx - m_cog).norm() );

  // and faces
  m_face_cog.clear(); m_face_span.clear(); 
  for ( auto fi : m_Faces ) {
    GeoTrf::Vector3D fc= GeoTrf::Vector3D(0.,0.,0.);     // defoult initialization 
    if (!fi.loops.size()) continue;
    if (!fi.loops[0].vertices.size()) continue; 
    fc=m_Vertices[fi.loops[0].vertices[0]]; double fs=0.;       // fix : this one is double counted
    // consider all loops
    int nv = 0 ;
    for ( auto il : fi.loops ) {
      for ( auto vi : il.vertices ) {
	nv++; 
	fc = fc + m_Vertices[vi];	
      }
    }
    if (nv>0) fc = 1./(nv+1) * fc;

    for ( auto il : fi.loops )  for ( auto vi : il.vertices ) fs = std::max( fs, (m_Vertices[vi] - fc).norm() );

    m_face_cog.push_back(fc); m_face_span.push_back(fs);
  }

}

GeoTrf::Vector3D GeoPolyhedronGeneric::getRefPoint(int face) const {

  // first check that info available
  if ( m_face_cog.size() < m_Faces.size() ) {
    std::cout << "WARNING: GeoPolyhedronGeneric object not constructed: run ::construct() first"<< std::endl;
    return GeoTrf::Vector3D(1.e5,1.e5,1.e5);  // dummy return value
  }

  if (face<0) return m_cog;
  else if ( face < m_face_cog.size() ) return m_face_cog[face];
  else return GeoTrf::Vector3D(1.e5,1.e5,1.e5);    // return dummy

}

double GeoPolyhedronGeneric::getRefSpan(int face) const {

  // first check that info available
  if ( m_face_span.size() < m_Faces.size() ) {
    std::cout << "WARNING: GeoPolyhedronGeneric object not constructed: run ::construct() first"<< std::endl;
    return 1.e5;  // dummy return value
  }

  if (face<0) return m_span;
  else if ( face < m_face_span.size() ) return m_face_span[face];
  else return 1.e5;    // return dummy

}

int GeoPolyhedronGeneric::getOrigin() const { return m_origin; }

void GeoPolyhedronGeneric::setOrigin( int ori ) { m_origin = ori; }

void GeoPolyhedronGeneric::cleanAfterBooleanOperation() {

  // remove dummy faces ( less than 3 vertices )
  std::vector<GPG_face> nfaces;
  std::vector< GeoTrf::Vector3D  > normals;
  for (unsigned ip = 0; ip < m_Faces.size(); ip++) { GPG_face face = m_Faces[ip];
    GPG_face clean;
    for ( auto il : face.loops ) if (il.vertices.size()>2) clean.loops.push_back(il);
    if (clean.loops.size()) {
      clean.gsg = face.gsg;
      nfaces.push_back(clean);
      normals.push_back(m_Normals[ip]);
    }
  }
      
  // removing unused vertices  
  std::vector<GeoTrf::Vector3D> nvtx;
  std::map<size_t,size_t> m;
  for (unsigned ip = 0; ip < nfaces.size(); ip++) { 
    for (unsigned il = 0; il < nfaces[ip].loops.size(); il++) { 
      for (unsigned iv = 0; iv < nfaces[ip].loops[il].vertices.size(); iv++ ) {
	auto const& pair = m.try_emplace(nfaces[ip].loops[il].vertices[iv], nvtx.size());
        if (pair.second) nvtx.push_back(m_Vertices[nfaces[ip].loops[il].vertices[iv]]);
        nfaces[ip].loops[il].vertices[iv] = (*pair.first).second;
      }
    }
  }

  m_Vertices = nvtx;
  m_Faces = nfaces;
  m_Normals = normals;

  fillEdges();
  fillSpans();
}

void GeoPolyhedronGeneric::construct(bool debugMode) {

  if (debugMode) std::cout << "GPG construct call:edge size:"<< m_edges.size() <<":number of faces:" << m_Faces.size() << std::endl;

  fillEdges();
  fillSpans();

  m_status = isValid(debugMode) ? 0 : 2;

  if (debugMode) std::cout << "GPG construct result:edge size:"<< m_edges.size() <<":status:" << m_status << std::endl;
  
}

std::vector<GPG_edge> GeoPolyhedronGeneric::getMissingEdges() const {

  std::vector<GPG_edge> missing;
  for (auto ie : m_missing_inverted_edges) missing.push_back(m_edges[ie]);
  return missing;
  
}

//    Returns indices of ordered edges belonging to face ( which may contain multiple loops ) 
std::vector<int> GeoPolyhedronGeneric::getEdges(unsigned int ip) const {
  std::vector<int> edges;
  if (!m_Faces[ip].loops.size()) return edges;

  for (auto il : m_Faces[ip].loops) {
    for (unsigned int ie = il.edge_loop.first; ie <=  il.edge_loop.second; ie++) edges.push_back(ie);
  }
  return edges;
}

void GeoPolyhedronGeneric::removeFace(unsigned int ip)  {

  std::vector<GPG_face>::iterator p = m_Faces.begin(); 
  m_Faces.erase(p+ip);
  std::vector<GeoTrf::Vector3D>::iterator v = m_Normals.begin(); 
  m_Normals.erase(v+ip);
  
  construct();

}

void GeoPolyhedronGeneric::printFace(unsigned int ip) const {

  GPG_face face = getFace(ip);
  GeoTrf::Vector3D ref = getRefPoint(ip);
  GeoTrf::Vector3D normal = faceNormal(ip);
  std::cout << "face:" << ip <<":normal:" << normal.x() <<"," << normal.y() << "," << normal.z() << std::endl;
  for (auto il : face.loops) {
    std::cout << "loop:" << std::endl;
    for (auto iv : il.vertices ) {
      GeoTrf::Vector3D pp = m_Vertices[iv];
      std::cout <<"vertex:" << iv <<":" << pp.x() << "," << pp.y() <<"," << pp.z() << std::endl;
    }
  }
  std::cout <<"refPoint:" << ref.x() << "," << ref.y() <<"," << ref.z() << std::endl;
}

void GeoPolyhedronGeneric::debugPH() const {

  std::cout << "debugging GPG of origin:" << getOrigin() << std::endl;

  int iv = 0;
  std::cout << "input vertices:" << std::endl;
  for (auto vx : m_Vertices) { std::cout <<iv<<"[" << vx.x()<<"," << vx.y() <<"," << vx.z()<<"]" << std::endl; iv++; }
  for (unsigned int f=0; f<m_Faces.size(); f++) {
    GPG_face ff=m_Faces[f];
    std::cout <<f<< ":normal:"<<m_Normals[f].x()<<","<< m_Normals[f].y() <<"," << m_Normals[f].z() << std::endl;
    for (auto l : ff.loops) { std::cout <<"loop:area:"<< areaLoop(l.vertices).dot(m_Normals[f])<<":"; for (auto vv : l.vertices) std::cout << vv <<","; std::cout <<"" << std::endl; }
  }
}
