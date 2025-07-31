/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoModelKernel/GPGManipulator.h"
#include "GeoModelKernel/GeoShape.h"
#include "GeoModelKernel/GeoShapeShift.h"
#include "GeoModelKernel/GeoShapeUnion.h"
#include "GeoModelKernel/GeoShapeSubtraction.h"
#include "GeoModelKernel/GeoShapeIntersection.h"
#include "GeoModelKernel/GeoSimplePolygonBrep.h"
#include "GeoModelKernel/GeoTube.h"
#include "GeoModelKernel/GeoTubs.h"
#include "GeoModelKernel/GeoPcon.h"
#include <cmath>
#include <cstdint>
#include <utility>

GPGManipulator::GPGManipulator(const GeoPolyhedronGeneric* phA, const GeoPolyhedronGeneric* phB, bool debugMode) {
  // check inputs
  if ( !phA->isValid() || !phB->isValid()) {
    return;
  } else {
    m_phA = phA; m_phB = phB;
  }

  if (debugMode) std::cout << "GPGManipulator::input polyhedra valid" << std::endl;

  // collect all vertices 
  size_t nVA = phA->getNVertices(); size_t nPA = phA->getNFaces();
  for (unsigned int iv=0; iv < nVA; iv++) {
    PH_vertex phv(iv,0,phA->getVertex(iv));
    phv.shared = phB->contains( phv.pos, m_tolerance, debugMode );
    for (unsigned int jv=0; jv<m_vertices.size(); jv++) if ( (m_vertices[jv].pos-phv.pos).norm() < m_tolerance ){ phv.duplicated = jv; m_vertices[jv].duplicated = m_vertices.size(); }
    m_vertices.push_back( phv );    
  }
  // phB + overlapping vertices 
  for (unsigned int iv=0; iv < phB->getNVertices(); iv++) {
    PH_vertex phv(iv+nVA,1,phB->getVertex(iv));
    phv.shared = phA->contains( phv.pos, m_tolerance, debugMode );
    for (unsigned int jv=nVA; jv<m_vertices.size(); jv++) if ( (m_vertices[jv].pos-phv.pos).norm() < m_tolerance ){ phv.duplicated = jv; m_vertices[jv].duplicated = m_vertices.size(); }
    for (unsigned int jv=0; jv<nVA; jv++) if ( (m_vertices[jv].pos-phv.pos).norm() < m_tolerance ){ phv.index = jv; break; }
    m_vertices.push_back( phv);
  }

  if (debugMode) std::cout << "GPGManipulator::input vertices collected" << std::endl;

  // collect original edges
  std::vector<GPG_edge> edgA = phA->getEdges();
  for (unsigned int ip=0; ip < phA->getNFaces(); ip++) {
    GPG_face face = phA->getFace(ip);
    for (auto il : face.loops) {
      for (unsigned int ie = il.edge_loop.first; ie<= il.edge_loop.second; ie++) {
	GPG_edge iea = edgA[ie]; PH_edge new_edge(iea.endpoints); new_edge.eInit = m_vertices[iea.endpoints.first].pos; new_edge.eVec = m_vertices[iea.endpoints.second].pos - new_edge.eInit; 
	new_edge.plane_index = iea.face_index; new_edge.loop_index = iea.loop_index;
	new_edge.faces.first = iea.face_index; new_edge.faces.second = edgA[iea.edge_inverse].face_index;
	new_edge.edge_inverse = iea.edge_inverse;  new_edge.index_ph = 0;
	new_edge.intervals_ph0.push_back(std::pair<PH_intersection, PH_intersection> ( PH_intersection(iea.endpoints.first,0.), PH_intersection(iea.endpoints.second,1.) ) ); 
        m_edges.push_back(new_edge);
	int eprev = ie > il.edge_loop.first ? ie-1 : il.edge_loop.second;
	int enext = ie < il.edge_loop.second ? ie+1 : il.edge_loop.first;
	int hit_face_first = edgA[edgA[eprev].edge_inverse].face_index;
 	int hit_face_second = edgA[edgA[enext].edge_inverse].face_index;
	GeoTrf::Vector3D eVec = m_vertices[new_edge.endpoints.second].pos - m_vertices[new_edge.endpoints.first].pos;
        m_vertices[new_edge.endpoints.first].addLog(PH_vlog(ie,0,hit_face_first,0.,-1.,2));
        m_vertices[new_edge.endpoints.second].addLog(PH_vlog(ie,0,hit_face_second,1.,+1.,2));
	// keep trace of associated faces
	m_vertices[new_edge.endpoints.second].nativeFaces.push_back(hit_face_second);
      }
    }
  }

  int nEA = m_edges.size(); 
  std::vector<GPG_edge> edgB = phB->getEdges();
  for (unsigned int ip=0; ip < phB->getNFaces(); ip++) {
    GPG_face face = phB->getFace(ip);
    for (auto il : face.loops) {
      for (unsigned int ie = il.edge_loop.first; ie<= il.edge_loop.second; ie++) {
	GPG_edge ieb = edgB[ie]; PH_edge new_edge(std::pair<int,int>(ieb.endpoints.first+nVA,ieb.endpoints.second+nVA));
	new_edge.eInit = m_vertices[ieb.endpoints.first+nVA].pos; new_edge.eVec = m_vertices[ieb.endpoints.second+nVA].pos - new_edge.eInit;
	new_edge.plane_index = ieb.face_index + nPA; new_edge.loop_index = ieb.loop_index;
	if (m_vertices[new_edge.endpoints.first].index != new_edge.endpoints.first ) new_edge.endpoints.first = m_vertices[new_edge.endpoints.first].index;
	if (m_vertices[new_edge.endpoints.second].index != new_edge.endpoints.second ) new_edge.endpoints.second = m_vertices[new_edge.endpoints.second].index;
	new_edge.faces.first = ieb.face_index + nPA; new_edge.faces.second = edgB[ieb.edge_inverse].face_index + nPA;
	new_edge.edge_inverse = ieb.edge_inverse + nEA;  new_edge.index_ph = 1;
	new_edge.intervals_ph1.push_back(std::pair<PH_intersection, PH_intersection> ( PH_intersection(new_edge.endpoints.first,0.), PH_intersection(new_edge.endpoints.second,1.) ) ); 
        m_edges.push_back(new_edge);
	int eprev = ie > il.edge_loop.first ? ie-1 : il.edge_loop.second ;
	int enext = ie < il.edge_loop.second ? ie+1 : il.edge_loop.first ;
	int hit_face_first = edgB[edgB[eprev].edge_inverse].face_index + nPA;
 	int hit_face_second = edgB[edgB[enext].edge_inverse].face_index + nPA;
	GeoTrf::Vector3D eVec = m_vertices[new_edge.endpoints.second].pos - m_vertices[new_edge.endpoints.first].pos;
        m_vertices[new_edge.endpoints.first].addLog(PH_vlog(ie + nEA, 0, hit_face_first, 0., -1. , 2));
        m_vertices[new_edge.endpoints.second].addLog(PH_vlog(ie + nEA, 0, hit_face_second, 1., 1. , 2));
	// keep trace of associated faces
	m_vertices[new_edge.endpoints.second].nativeFaces.push_back(hit_face_second);
      }
    }
  }

  if ( debugMode ) {
    for (auto vx : m_vertices) if ( vx.vlog.size()!=6 ) std::cout << "incomplete vlog info:" << vx.index <<":vlog size:" << vx.vlog.size()
								  << ":NVA:" << nVA <<":origins:" << phA->getOrigin() <<":" << phB->getOrigin() << std::endl;
    for (unsigned int e=0; e<m_edges.size(); e++) if (m_edges[e].edge_inverse<0) std::cout << "missing inverse edge info:" << e <<":nEA:"<<nEA
											   << ":origins:" << phA->getOrigin() <<":" << phB->getOrigin() << std::endl;
    for (unsigned int e=0; e<m_edges.size(); e++) {
      if (m_edges[e].edge_inverse>=0 && ( m_edges[m_edges[e].edge_inverse].endpoints.first != m_edges[e].endpoints.second  ||
					  m_edges[m_edges[e].edge_inverse].endpoints.second != m_edges[e].endpoints.first ) ) 
	std::cout << "corrupted inverse edge info:" << e <<":nEA:"<<nEA << ":origins:" << phA->getOrigin() <<":" << phB->getOrigin() << std::endl;
    }
  }
    
  if (debugMode) std::cout << "GPGManipulator::input edges collected" << std::endl;
  std::cout << "number of input vertices, edges:" << m_vertices.size() << ":" << m_edges.size()
	    << ":origins:" << phA->getOrigin() <<":" << phB->getOrigin() << std::endl;
  
  // collect planes
  for (unsigned int ip=0; ip < phA->getNFaces(); ip++) {
    m_planes.push_back(PH_plane(m_planes.size(), 0));
    GPG_face face = phA->getFace(ip);
    for (auto il : face.loops) {
      for (auto iv : il.vertices) {
      	bool foundVx = false; for ( auto jv : m_planes.back().vtx_origin ) if ( m_vertices[iv].index==jv ) foundVx = true;
      	if (!foundVx) {
	  m_planes.back().vtx_origin.push_back(m_vertices[iv].index);
	  if (m_vertices[iv].shared) m_planes.back().vtx_shared.push_back(m_vertices[iv].index);
	}
      }
      m_planes.back().loop_origin.push_back(PH_loop(il));    // edge indexing preserved
      for (unsigned iv = 0; iv< m_planes.back().loop_origin.back().vertices.size(); iv++)
	m_planes.back().loop_origin.back().vertices[iv] = m_vertices[m_planes.back().loop_origin.back().vertices[iv]].index;  // correct overlapping vertices
    }
    m_planes.back().normal = phA->faceNormal(ip);
  }
  for (unsigned int ip=0; ip < phB->getNFaces(); ip++) {
    m_planes.push_back(PH_plane(m_planes.size(), 1));
    GPG_face face = phB->getFace(ip);
    for (auto il : face.loops) {
      for (auto iv : il.vertices) {
      	bool foundVx = false; for ( auto jv : m_planes.back().vtx_origin ) if ( m_vertices[iv+nVA].index==jv ) foundVx = true;
      	if (!foundVx) {
	  m_planes.back().vtx_origin.push_back(m_vertices[iv+nVA].index);
	  if (m_vertices[iv+nVA].shared) m_planes.back().vtx_shared.push_back(m_vertices[iv+nVA].index);
	}
      }
      m_planes.back().loop_origin.push_back(PH_loop(il,nVA,nEA));    // edge indexing preserved
      for (unsigned iv = 0; iv< m_planes.back().loop_origin.back().vertices.size(); iv++)
	m_planes.back().loop_origin.back().vertices[iv] = m_vertices[m_planes.back().loop_origin.back().vertices[iv]].index;  // correct overlapping vertices
    }
    m_planes.back().normal = phB->faceNormal(ip);
  }
  // overlapping planes
  if (m_planes.size()>= overlap_offset ) overlap_offset = (int(m_planes.size()/1000.)+1)*1000;
  for (unsigned int ip=0; ip < m_planes.size(); ip++) { PH_plane pl = m_planes[ip]; int iv = pl.vtx_origin[0];
    for (unsigned int jp=ip+1; jp < m_planes.size(); jp++) { PH_plane pr = m_planes[jp]; int ir = pr.vtx_origin[0]; if (ir==iv) ir = pr.vtx_origin[1]; 
      double nn =  pl.normal.dot(pr.normal);
      if (std::abs(std::abs( nn ) - 1.) < m_tolerance ) {
	if ( std::abs( (m_vertices[iv].pos-m_vertices[ir].pos).dot(pl.normal)) < m_tolerance ) {
	  if (pl.index_ph == pr.index_ph ) {
	    m_planes[ip].self_overlap.push_back(jp);
	    m_planes[jp].self_overlap.push_back(ip);
	  } else {
	    m_planes[ip].overlapping.push_back( nn>0 ? jp : jp + overlap_offset);
	    m_planes[jp].overlapping.push_back( nn>0 ? ip : ip + overlap_offset);
	  }
	}
      }
    }
  }
  // connecting edges
  for (unsigned int ie = 0; ie<m_edges.size(); ie++) {
    if ( m_vertices[m_edges[ie].endpoints.first].duplicated < 0  || m_vertices[m_edges[ie].endpoints.second].duplicated < 0 ) continue; 
    for (unsigned int je = ie+1; je<m_edges.size(); je++) {
      if (m_edges[ie].index_ph != m_edges[je].index_ph) continue;
      if ( m_vertices[m_edges[je].endpoints.first].duplicated < 0  || m_vertices[m_edges[je].endpoints.second].duplicated < 0 ) continue; 
      if ( m_vertices[m_edges[ie].endpoints.first].duplicated == m_edges[je].endpoints.second &&
	   m_vertices[m_edges[ie].endpoints.second].duplicated == m_edges[je].endpoints.first ) {
	m_edges[ie].connecting = je; m_edges[je].connecting = ie; 
      }	   
    }
  }

  std::cout << "enter collectFootprints" << std::endl;
  // this step resolves all intersections and new edges(lines); orientation partially resolved ( open for inner loops ) 
  collectFootprints(debugMode);
  
  std::cout << "enter mergeShared" << std::endl;
  // resolve shared intervals for all edges    
  mergeSharedIntervals(debugMode);
  std::cout << "exit mergeShared" << std::endl;
  
  // sanity check
  for ( auto vx : m_vertices ) for (auto vl : vx.vlog ) {
      if ( vl.hit_plane>=0 && insideFace(vl.hit_plane, vx.pos) && !(vl.shared_category==0 || vl.shared_category==2))
							  std::cout << "PROBLEM in shared category:" << vx.index <<":" << vl.edge_index << std::endl;
      if (vx.shared && vl.dist>-m_tolerance && vl.dist<1.+m_tolerance && m_edges[vl.edge_index].index_ph>=0 && !insideFace(m_edges[vl.edge_index].faces.second,vx.pos,1.e-5)) {
	std::cout << "PROBLEM in insideFace:"<<m_edges[vl.edge_index].faces.second<<":" << vx.index << std::endl;
	std::cout << "debug:" << insideFace(m_edges[vl.edge_index].faces.second,vx.pos,1.e-5,true) << std::endl;
      }
    }

  std::cout << "enter collectEdges" << std::endl;
  // split edges into pieces assigned to planes
  collectEdgesInPlane(false);

  std::cout << "enter processPlanes" << std::endl;
  // loop over planes to resolve loops
  processPlanes(true);
  
  std::cout << "enter processBooleans" << std::endl;
  // construct booleans
  processBooleans(debugMode);

  std::cout << "exit processBooleans" << std::endl;

}

void GPGManipulator::collectEdgesInPlane(bool debugMode) {

  // 
  for (unsigned int ip=0; ip<m_planes.size(); ip++) {
    // collect vertices in plane : native + shared
    for (auto iv : m_vertices) if (filterVLog(iv,ip) && ( iv.shared || iv.index_ph == m_planes[ip].index_ph ) ) m_planes[ip].plane_vtx.push_back( PL_vertex(iv.index,iv.shared) );
    if ( debugMode ) {
      std::cout << " vtx plane:"<<ip<<":"; for (auto iv : m_planes[ip].plane_vtx) std::cout <<iv.index<<"(shared:"<< m_vertices[iv.index].shared
		<<":edgeflow:"<< iv.edgeflow.size()<<":shared category:"<< m_vertices[iv.index].sharedCategory(ip) <<")"; std::cout <<"" <<std::endl;
      std::cout << " vtx plane intersections:"<<ip<<":"; for (auto iv : m_planes[ip].plane_vtx) if (m_vertices[iv.index].index_ph<0)
		   std::cout <<iv.index<<"(shared:"<< m_vertices[iv.index].shared<<":shared category:"<< m_vertices[iv.index].sharedCategory(ip) <<")"<<std::endl;
    }
  }
  // collect edges in plane : native + shared (lines)
  collectPlaneEdges(debugMode);    // along original contour
  collectPlaneLines(debugMode);
  
  if ( debugMode ) {
    for (unsigned int ip=0; ip<m_planes.size(); ip++) {
      std::cout << "shared PLE for plane:" << ip << std::endl;
      for (auto ple : m_planes[ip].plane_edges) if (ple.shared)  std::cout <<"("<< ple.endpoints.first<<","<< ple.endpoints.second<<":adj:"<<ple.adjacent_face
									 <<":gen:" << ple.generating_edge <<":gen ori:" << m_edges[ple.generating_edge].index_ph<<":gen faces:"
									 <<m_edges[ple.generating_edge].faces.first<<","<< m_edges[ple.generating_edge].faces.second <<")" <<std::endl;
    }
  }  
}
  
void GPGManipulator::processBooleans(bool debugMode) {
  
  std::vector<GeoTrf::Vector3D> vtxPos; for (auto vx : m_vertices) vtxPos.push_back(vx.pos);
  GeoPolyhedronGeneric intersection;
  intersection.addVertices(vtxPos);
  int nface = -1; size_t nPA = m_phA->getNFaces();
  for ( unsigned int ip=0; ip<m_planes.size(); ip++ ) {
    if (m_planes[ip].corrupted) return;

    std::vector<GPG_loop> nloops;
    for ( unsigned int il=0; il<m_planes[ip].loops_resolved.size(); il++) {
      //
      if ( !m_planes[ip].loops_resolved[il].shared ) continue;
      if ( m_planes[ip].loops_resolved[il].overlap>=0 && m_planes[ip].index_ph>0) continue;
      if ( m_planes[ip].loops_resolved[il].overlap>overlap_offset) continue;
      if ( m_planes[ip].loops_resolved[il].inverted>=0) continue;
      if ( m_planes[ip].loops_resolved[il].vtx.size()<3) continue;

      PL_ordered loop = m_planes[ip].loops_resolved[il];
      //std::vector<size_t> vx_loop;
      //for (auto edge : loop.edges) vx_loop.push_back(m_planes[ip].plane_edges[edge].endpoints.first);
      nloops.push_back(GPG_loop(loop.vtx) );
    }
    if (nloops.size()) {
      size_t nf = 0;
      if ( ip < nPA && m_phA->getFace(ip).gsg>0 ) {
	nf = m_phA->getFace(ip).gsg;
      }
      if (ip >= nPA && m_phB->getFace(ip-nPA).gsg>0 ) {
	nf = m_phB->getFace(ip-nPA).gsg+nPA;
      }
      intersection.addFace(GPG_face(nloops),nf);
      intersection.addNormal(m_planes[ip].normal);
      if ( debugMode ) { std::cout << "Intersection collects loops:"; for (auto  nl : nloops) std::cout << nl.vertices.size()<<"("<<nl.inverted<<")" << std::endl; }
    }

  }

  intersection.construct();

  bool isValidX = intersection.isValid();

  if (debugMode) {
    std::cout << "overview intersection:" << std::endl;
    for (unsigned int i=0; i<intersection.getNFaces(); i++) {
      GPG_face face = intersection.getFace(i); std::cout << "face:" << i << std::endl;
      for (auto l : face.loops) for (auto v : l.vertices) std::cout <<v<<","; std::cout <<"" <<std::endl;     
    }
  }

  std::cout <<"intersection:isValid:" << isValidX <<":ph ori:"<<m_phA->getOrigin()<<"," << m_phB->getOrigin()  << std::endl;
  intersection.setOrigin(11);
  std::cout << ":intersection before cleanup:" << intersection.volume() <<":number of vtx:" << intersection.getNVertices() << std::endl;
  intersection.cleanAfterBooleanOperation();
  bool isValidClean = intersection.isValid();
  std::cout << ":intersection after cleanup:" << intersection.volume() <<":number of vtx:" << intersection.getNVertices() << ":validClean:" << isValidClean << std::endl;
  m_booleans.push_back(intersection);

  // construct subtraction
  std::cout << "starting subtraction" << std::endl;
  GeoPolyhedronGeneric subtraction;
  subtraction.addVertices(vtxPos);
  int nOuter = 0;  
  for ( unsigned int ip=0; ip<m_planes.size(); ip++ ) { PH_plane plane = m_planes[ip];

    std::vector<GPG_loop> nloops;
    if ( plane.index_ph == 0 ) { // collect non-shared && inverted
      for ( unsigned int il=0; il<plane.loops_resolved.size(); il++) {

	PL_ordered loop = plane.loops_resolved[il];
	if (loop.shared && loop.overlap < overlap_offset && loop.inverted<0 ) continue;
	if ( loop.vtx.size()<3) continue;

	int inner = loop.inverted;
	nloops.push_back(GPG_loop(loop.vtx, inner) );
      }
      if (nloops.size()) {
	nOuter++;
	size_t nf = 0;
	if ( ip < nPA && m_phA->getFace(ip).gsg>0 ) {
	  nf = m_phA->getFace(ip).gsg;
	}
	if ( ip >= nPA && m_phB->getFace(ip-nPA).gsg>0 ) {
	  nf = m_phB->getFace(ip-nPA).gsg+nPA;
	}
        subtraction.addFace(GPG_face(nloops),nf);
        subtraction.addNormal(m_planes[ip].normal);
        if ( debugMode ) { std::cout << "Subtraction collects loops:"; for (auto  nl : nloops) std::cout << nl.vertices.size()<<"("<<nl.inverted<<")" << std::endl; }
      }
    } else {

      // invert shared ( no overlaps involved, merged with A planes )
      for ( unsigned int il=0; il<plane.loops_resolved.size(); il++) {
	PL_ordered loop = plane.loops_resolved[il];
	if (!loop.shared) continue;
	if (loop.overlap>=0 && loop.overlap<overlap_offset) continue;
	if ( loop.vtx.size()<3) continue;
	
	std::vector<size_t> vx_loop;
	for (auto edge : loop.edges) vx_loop.push_back(m_planes[ip].plane_edges[edge].endpoints.first);
	std::vector<size_t> lvtx; for (auto iv : vx_loop) lvtx.insert(lvtx.begin(),iv);   // inverting
	if (!loop.inverted) nloops.push_back(GPG_loop(lvtx,0) );   // TODO resolve the mother (englobing) loop
	else nloops.push_back(GPG_loop(lvtx) ); 
 
      }
      if (nloops.size()) {
	size_t nf = 0;
	if ( ip < nPA && m_phA->getFace(ip).gsg>0 ) {
	  nf = m_phA->getFace(ip).gsg;
	}
	if ( ip >= nPA && m_phB->getFace(ip-nPA).gsg>0 ) {
	  nf = m_phB->getFace(ip-nPA).gsg+nPA;
	}
	subtraction.addFace(GPG_face(nloops),nf);
	subtraction.addNormal((-1.)*m_planes[ip].normal);
	if ( debugMode ) { std::cout << "Subtraction collects inverted loops:"; for (auto  nl : nloops) std::cout << nl.vertices.size()<<"("<<nl.inverted<<")" << std::endl; }
      }
    }
    
  }
  std::cout << "constructing subtraction:" << std::endl;
  subtraction.construct();
  bool isValidSub = subtraction.isValid();
  std::cout << "subtraction:isValid:" << isValidSub <<":ph ori:"<<m_phA->getOrigin()<<"," << m_phB->getOrigin() << std::endl;
  subtraction.setOrigin(12);
  std::cout << ":subtraction before cleanup:" << subtraction.volume() <<":number of vtx:" << subtraction.getNVertices() << std::endl;
  subtraction.cleanAfterBooleanOperation();
  bool isValidSubClean = subtraction.isValid();
  std::cout << ":subtraction after cleanup:" << subtraction.volume() <<":number of vtx:" << subtraction.getNVertices() <<":isValidClean:" << isValidSubClean << std::endl;
  m_booleans.push_back(subtraction);

  //if ( debugMode ) {
  if ( !isValidSub ) {
    std::cout << "overview subtraction:" << std::endl;
    for (unsigned int i=0; i<subtraction.getNFaces(); i++) {
      GPG_face face = subtraction.getFace(i); std::cout << "face:" << i << std::endl;
      for (auto l : face.loops) for (auto v : l.vertices) std::cout <<v<<","; std::cout <<"" <<std::endl;
    }
    std::cout << "overview planes, resolved loop available:" << std::endl;
    for (unsigned int ip=0; ip<m_planes.size(); ip++) { 
      for (auto l : m_planes[ip].loops_resolved) {
	std::cout << "plane:" << ip <<":shared:" << l.shared <<":overlap:" << l.overlap << ":inverted:" << l.inverted <<":area:" << areaVec(l.vtx).dot(m_planes[ip].normal) << std::endl;
	for (auto v : l.vtx) std::cout <<v<<","; std::cout <<"" << std::endl;
      }
    }
  } 
 
  // construct union  : non-shared + half of overlaps 
  GeoPolyhedronGeneric uni; nface = -1;
  uni.addVertices(vtxPos);
  for ( unsigned int ip=0; ip<m_planes.size(); ip++ ) { PH_plane plane = m_planes[ip];
    //if (plane.overlapping.size()>0 && plane.index_ph>0) continue;
    //int nloop = -1;
    std::vector<GPG_loop> nloops;
    for ( unsigned int il=0; il<plane.loops_resolved.size(); il++) {
      PL_ordered loop = plane.loops_resolved[il];
      //std::cout << "processing uni plane:" << ip <<":loop:" << il <<":shared:"<< loop.shared<<":overlap" << loop.overlap <<":inverted:" << loop.inverted << std::endl;
      int inner = loop.inverted;
      if (!loop.shared || loop.inverted>=0 ) {
	nloops.push_back(GPG_loop(loop.vtx, inner) );
      } else {
        if ( plane.index_ph == 0 && loop.overlap>=0 && loop.overlap<overlap_offset ) {
	  nloops.push_back(GPG_loop(loop.vtx, inner) );
	}
      }
    }
    if (nloops.size()) {
      size_t nf = 0;
      if ( ip < nPA && m_phA->getFace(ip).gsg>0 ) {
	nf = m_phA->getFace(ip).gsg;
      }
      if ( ip >= nPA && m_phB->getFace(ip-nPA).gsg>0 ) {
	nf = m_phB->getFace(ip-nPA).gsg+nPA;
      }      
      uni.addFace(GPG_face(nloops),nf);
      uni.addNormal(plane.normal);
      //std::cout << "Uni collects loops:"; for (auto  nl : nloops) std::cout << nl.vertices.size()<<"("<<nl.inverted<<")" << std::endl;
      //GPG_face nface = uni.getFace(uni.getNFaces()-1); std::cout <<"Uni reads back:"; for (auto ul : nface.loops) std::cout << ul.vertices.size() <<"("<<ul.inverted<<")" << std::endl;
    }
  }

  uni.construct();
  bool uniValid = uni.isValid();
  std::cout <<"union:isValid:" << uniValid <<":ph ori:"<<m_phA->getOrigin()<<"," << m_phB->getOrigin()  << std::endl;
  uni.setOrigin(13);
  std::cout << ":union before cleanup:" << uni.volume() <<":number of vtx:" << uni.getNVertices() << std::endl;
  uni.cleanAfterBooleanOperation();
  bool uniValidClean = uni.isValid();
  std::cout << ":union after cleanup:" << uni.volume() <<":number of vtx:" << uni.getNVertices() <<":isValidClean:" << uniValidClean << std::endl;
  m_booleans.push_back(uni);
  
}

void GPGManipulator::processPlanes(bool debugMode) {

  for ( unsigned int ip = 0; ip < m_planes.size(); ip++) {

    // process loops associated with overlaps
    for (auto ov : m_planes[ip].overlapping) processSharedOverlaps(ip,ov,debugMode);

    // process shared loops
    processShared(ip,true,debugMode);

    // collect non-shared loops
    processShared(ip,false,debugMode);
    
  }

  if ( debugMode ) std::cout <<"RESOLVED PLANE overview:" << std::endl;
  for ( unsigned int ip = 0; ip < m_planes.size(); ip++) {
    // identify inversed overlap loops
    for (unsigned int l=0; l<m_planes[ip].loops_resolved.size(); l++) {
      if (m_planes[ip].loops_resolved[l].shared && m_planes[ip].loops_resolved[l].overlap<0) {
	for (unsigned int j=0; j<m_planes[ip].loops_resolved.size(); j++) {
	  if (j==l) continue; if (m_planes[ip].loops_resolved[j].overlap<0) continue;
	  if ( m_planes[ip].loops_resolved[j].vtx.size() != m_planes[ip].loops_resolved[l].vtx.size() ) continue;
	  bool vxCheck = true; for (auto v : m_planes[ip].loops_resolved[l].vtx)  { bool vc = false;
	    for (auto w : m_planes[ip].loops_resolved[j].vtx) if (v==w) vc = true;   if (!vc) { vxCheck =false; break; }
	  }
	  if (vxCheck) m_planes[ip].loops_resolved[l].inverted = j;
	}
      }
    }
    // identify inversed overlap loops
    for (unsigned int l=0; l<m_planes[ip].loops_resolved.size(); l++) {
      if (!m_planes[ip].loops_resolved[l].shared) {
	for (unsigned int j=0; j<m_planes[ip].loops_resolved.size(); j++) {
	  if (!m_planes[ip].loops_resolved[j].shared) continue;  if (m_planes[ip].loops_resolved[j].overlap>=0) continue; 
	  if ( m_planes[ip].loops_resolved[j].vtx.size() != m_planes[ip].loops_resolved[l].vtx.size() ) continue;
	  bool vxCheck = true; for (auto v : m_planes[ip].loops_resolved[l].vtx)  { bool vc = false;
	    for (auto w : m_planes[ip].loops_resolved[j].vtx) if (v==w) vc = true;   if (!vc) { vxCheck =false; break; }
	  }
	  if (vxCheck) m_planes[ip].loops_resolved[l].inverted = j;
	}
      }
    }
    if ( debugMode) {
      for (auto l : m_planes[ip].loops_resolved) {
	std::cout << "plane:" << ip <<":shared:" << l.shared <<":overlap:" << l.overlap << ":inverted:" << l.inverted <<":area:" << areaVec(l.vtx).dot(m_planes[ip].normal) << std::endl;
	for (auto v : l.vtx) std::cout <<v<<","; std::cout <<"" << std::endl;
      }
    }
  }

}

void GPGManipulator::processSharedOverlaps(int ip, int ov, bool debugMode) {

  // processing loops
  if ( debugMode ) { 
    std::cout << "processing overlap plane loop:" << ip << ":overlap:" << ov <<":self-overlaps:"; for (auto so : m_planes[ip].self_overlap) std::cout <<so<<",";
    std::cout << "original vertices:"; for ( auto vx : m_planes[ip].vtx_origin ) std::cout << vx <<","; std::cout <<"" << std::endl;
  }


  // select plane edges associated with overlap: treat edges in plane as lines (add symmetrized when used)
  // not all shared intervals translate into shared edges: do not accept those where endpoints native of the same input PH     
  std::vector<int> ples;

  for (unsigned int ie = 0; ie<m_planes[ip].plane_edges.size(); ie++) { PL_edge ple = m_planes[ip].plane_edges[ie];
    if (!ple.shared) continue;
    if (ple.overlap !=ov) continue;
    bool found = false; for (auto oe : ples) if (m_planes[ip].plane_edges[oe].endpoints.first == ple.endpoints.first && m_planes[ip].plane_edges[oe].endpoints.second == ple.endpoints.second) found = true;
    if (!found) ples.push_back(ie);
  }

  if ( debugMode ) {
    std::cout << "input overlap edge set:" << ples.size()<< std::endl;
    for (auto ple : ples) {
      std::cout <<ple<< ":ep:" << m_planes[ip].plane_edges[ple].endpoints.first<<"("<<m_vertices[m_planes[ip].plane_edges[ple].endpoints.first].index_ph <<":shared:"<<
	m_vertices[m_planes[ip].plane_edges[ple].endpoints.first].shared  <<"),"
		<< m_planes[ip].plane_edges[ple].endpoints.second<<"("<<m_vertices[m_planes[ip].plane_edges[ple].endpoints.second].index_ph <<":shared:"<<
	m_vertices[m_planes[ip].plane_edges[ple].endpoints.second].shared
		<< "):adj:" << m_planes[ip].plane_edges[ple].adjacent_face <<":gen:" << m_planes[ip].plane_edges[ple].generating_edge <<":gen ori:" <<
	m_edges[m_planes[ip].plane_edges[ple].generating_edge].index_ph<<":inPlane:";
      for (auto pp : m_edges[m_planes[ip].plane_edges[ple].generating_edge].inPlane) std::cout << pp <<","; std::cout <<":sym:"<< m_planes[ip].plane_edges[ple].symmetrized << std::endl;
    }
  }


  
 
  if (!ples.size() ) return;

  if (ples.size()==2 && m_planes[ip].plane_edges[ples[0]].endpoints.first==m_planes[ip].plane_edges[ples[1]].endpoints.second
      && m_planes[ip].plane_edges[ples[1]].endpoints.first==m_planes[ip].plane_edges[ples[0]].endpoints.second ) {
    PL_ordered loop; loop.vtx.push_back(m_planes[ip].plane_edges[ples[0]].endpoints.first); loop.vtx.push_back(m_planes[ip].plane_edges[ples[0]].endpoints.second);
    loop.edges.push_back(ples[0]); loop.edges.push_back(ples[1]);
    loop.overlap = ov; loop.shared = true;
    m_planes[ip].loops_resolved.push_back(loop);
    // cleanup
    m_planes[ip].plane_edges[ples[0]].used = true;
    m_planes[ip].plane_edges[ples[1]].used = true;
    int toSym = m_edges[m_planes[ip].plane_edges[ples[0]].generating_edge].index_ph == m_planes[ip].index_ph ? 1 : 0;
    PL_edge sym;
    if (m_planes[ip].plane_edges[ples[toSym]].symmetrized<0) {
      sym = m_planes[ip].plane_edges[ples[toSym]].symmetrize();
      sym.symmetrized = ples[toSym];
      m_planes[ip].plane_edges[ples[toSym]].symmetrized = m_planes[ip].plane_edges.size();
      m_planes[ip].plane_edges.push_back(sym);    
    }
    else sym = m_planes[ip].plane_edges[m_planes[ip].plane_edges[ples[toSym]].symmetrized];
    return;
  }
          
  bool ambiguity = false;
  for (auto ple : ples ) {
    int match=-1;
    for (auto plj : ples ) {
      if (ple == plj) continue;
      if (m_planes[ip].plane_edges[ple].symmetrized == plj) continue;
      if (m_planes[ip].plane_edges[ple].endpoints.second == m_planes[ip].plane_edges[plj].endpoints.first &&
	  faceFlowCheck( m_planes[ip].plane_edges[ple].endpoints.second, ip, m_planes[ip].plane_edges[ple].adjacent_face,  m_planes[ip].plane_edges[plj].adjacent_face)) {
	if (match<0) match = plj;
	else {
	  std::cout << "AMBIGUITY overlaps:multiple match:" << match <<"," << plj <<": at vertex:" << m_planes[ip].plane_edges[ple].endpoints.second<< std::endl;
	  std::cout << "self-overlaps:"; for (auto so : m_planes[m_planes[ip].plane_edges[ple].adjacent_face].self_overlap) std::cout << so <<","; std::cout << "" << std::endl;
								 std::cout << "matching so far:" << m_planes[ip].plane_edges[match].adjacent_face <<"," <<m_planes[ip].plane_edges[plj].adjacent_face << std::endl;
	}
	
      }
    }
    if (match<0) {  // take into account symmetrized edges
      for (auto plj : ples ) {
	if (ple == plj) continue;
	if (m_planes[ip].plane_edges[ple].symmetrized == plj) continue;
	if (m_edges[m_planes[ip].plane_edges[ple].generating_edge].index_ph != m_planes[ip].index_ph && m_planes[ip].plane_edges[plj].symmetrized<0
	    && m_planes[ip].plane_edges[ple].endpoints.second == m_planes[ip].plane_edges[plj].endpoints.second ) {
	  if ( faceFlowCheck( m_planes[ip].plane_edges[ple].endpoints.second, ip, m_planes[ip].plane_edges[plj].adjacent_face,  m_planes[ip].plane_edges[ple].adjacent_face)) {
	    PL_edge sym = m_planes[ip].plane_edges[plj].symmetrize();
	    m_planes[ip].plane_edges[plj].symmetrized = m_planes[ip].plane_edges.size();
	    sym.symmetrized = plj;
	    m_planes[ip].plane_edges.push_back(sym);
	    match = m_planes[ip].plane_edges.size()-1;    // reverse edgeflow
	  }	  
	}
      }
    }

    if (match<0) ambiguity = true;
    else m_planes[ip].plane_edges[ple].next_nple = match;
  }
  for (auto ple : ples ) {
    int match=-1;
    for (auto plj : ples ) {
      if (ple == plj) continue;
      if (m_planes[ip].plane_edges[ple].symmetrized == plj) continue;
      if (m_planes[ip].plane_edges[ple].endpoints.first == m_planes[ip].plane_edges[plj].endpoints.second
	  &&  faceFlowCheck( m_planes[ip].plane_edges[ple].endpoints.first, ip, m_planes[ip].plane_edges[plj].adjacent_face,  m_planes[ip].plane_edges[ple].adjacent_face)) {
	if (match<0) match = plj;
	else std::cout << "AMBIGUITY overlaps:multiple match:" << match <<"," << plj <<": at vertex:" << m_planes[ip].plane_edges[ple].endpoints.second<< std::endl;
      }
    }

    if (match<0) {  // take into account symmetrized edges
      for (auto plj : ples ) {
	if (ple == plj) continue;
	if (m_planes[ip].plane_edges[ple].symmetrized == plj) continue;
	if (m_edges[m_planes[ip].plane_edges[ple].generating_edge].index_ph != m_planes[ip].index_ph && m_planes[ip].plane_edges[plj].symmetrized<0
	    && m_planes[ip].plane_edges[ple].endpoints.first == m_planes[ip].plane_edges[plj].endpoints.first ) {
	  if ( faceFlowCheck( m_planes[ip].plane_edges[ple].endpoints.first, ip, m_planes[ip].plane_edges[plj].adjacent_face,  m_planes[ip].plane_edges[ple].adjacent_face)) {
	    PL_edge sym = m_planes[ip].plane_edges[plj].symmetrize();
	    m_planes[ip].plane_edges[plj].symmetrized = m_planes[ip].plane_edges.size();
	    sym.symmetrized = plj;
	    m_planes[ip].plane_edges.push_back(sym);
	    match = m_planes[ip].plane_edges.size()-1;    // reverse edgeflow
	  }	  
	}
	if ( m_edges[m_planes[ip].plane_edges[ple].generating_edge].index_ph != m_planes[ip].index_ph && m_planes[ip].plane_edges[plj].symmetrized>=0
	    && m_planes[ip].plane_edges[ple].endpoints.first == m_planes[ip].plane_edges[plj].endpoints.second ) {
	  if ( faceFlowCheck( m_planes[ip].plane_edges[ple].endpoints.first, ip, m_planes[ip].plane_edges[ple].adjacent_face,  m_planes[ip].plane_edges[plj].adjacent_face))
	    match = plj;
	}
      }
    }
   
    if (match<0) ambiguity = true;
    else m_planes[ip].plane_edges[ple].prev_nple = match;

  }
  if (ambiguity) {
    std::cout <<" AMBIGUITY in overlap !! " << ples.size()<< std::endl;
    if ( debugMode ) {
      std::cout << "overlap loop:"<< std::endl ;
      for (auto l : m_planes[ov%overlap_offset].loop_origin){
	for (unsigned int i=0; i<l.vertices.size(); i++) std::cout << l.vertices[i]<<"(sh"<< m_vertices[l.vertices[i]].shared<<":adj:"<<m_edges[l.edges[i]].faces.second<<")"; std::cout<<""<< std::endl;
      }
      std::cout << "overlap edges:" << std::endl;
      for (auto l : m_planes[ov%overlap_offset].loop_origin){
	for (unsigned int i=0; i<l.edges.size(); i++) printEdge(l.edges[i]);
      }
    }
        
  }
  // collect loop(s)
  collectResolvedLoop( ples, ip, true, ov);     //  success not guaranteed if ambiguity
  
}

void GPGManipulator::processShared(int ip, bool shared, bool debugMode) {

  // processing loops
  if ( debugMode ) { 
    std::cout << "processing plane loop:" << ip << ":shared:" << shared <<":self-overlaps:"; for (auto so : m_planes[ip].self_overlap) std::cout <<so<<",";
    std::cout <<":overlaps(already processed):"; for (auto ov : m_planes[ip].overlapping) std::cout << ov <<",";  std::cout <<"" << std::endl;
    std::cout << "original vertices:"; for ( auto vx : m_planes[ip].vtx_origin ) std::cout << vx <<","; std::cout <<"" << std::endl;
  }

  // reactivate unused edges
  for (unsigned int pl=0; pl<m_planes[ip].plane_edges.size(); pl++) if (!m_planes[ip].plane_edges[pl].active) m_planes[ip].plane_edges[pl].active = true ;

  // remove duplicates / TODO : figure out where they come from
  for (unsigned int i = 0; i<m_planes[ip].plane_edges.size(); i++)  {
    if ( m_planes[ip].plane_edges[i].used ) continue;
    for (unsigned int j = 0; j<m_planes[ip].plane_edges.size(); j++)  {
      if (i==j) continue;  if ( m_planes[ip].plane_edges[j].used ) continue;
      if ( m_planes[ip].plane_edges[i].endpoints.first ==  m_planes[ip].plane_edges[j].endpoints.first &&  m_planes[ip].plane_edges[i].endpoints.second ==  m_planes[ip].plane_edges[j].endpoints.second
	   &&  m_planes[ip].plane_edges[i].adjacent_face ==  m_planes[ip].plane_edges[j].adjacent_face && m_planes[ip].plane_edges[i].generating_edge ==  m_planes[ip].plane_edges[j].generating_edge )
	m_planes[ip].plane_edges[j].used = true;
     
      if ( m_edges[m_planes[ip].plane_edges[i].generating_edge].index_ph<0 &&  m_edges[m_planes[ip].plane_edges[j].generating_edge].index_ph >= 0 &&
	   ( m_planes[ip].plane_edges[i].endpoints.first == m_planes[ip].plane_edges[j].endpoints.first ||  m_planes[ip].plane_edges[i].endpoints.first == m_planes[ip].plane_edges[j].endpoints.second )
	   && ( m_planes[ip].plane_edges[i].endpoints.second == m_planes[ip].plane_edges[j].endpoints.first ||  m_planes[ip].plane_edges[i].endpoints.second == m_planes[ip].plane_edges[j].endpoints.second ) )
	{	m_planes[ip].plane_edges[i].ple_overlap = j; 	m_planes[ip].plane_edges[j].ple_overlap = i; }
      
      if ( m_planes[ip].plane_edges[i].endpoints.first ==  m_planes[ip].plane_edges[j].endpoints.second &&  m_planes[ip].plane_edges[i].endpoints.second ==  m_planes[ip].plane_edges[j].endpoints.first
	   &&  m_planes[ip].plane_edges[i].adjacent_face ==  m_planes[ip].plane_edges[j].adjacent_face && m_planes[ip].plane_edges[i].generating_edge ==  m_planes[ip].plane_edges[j].generating_edge ) {
	m_planes[ip].plane_edges[j].symmetrized = i; m_planes[ip].plane_edges[i].symmetrized = j;	
      }
      if ( m_edges[m_planes[ip].plane_edges[i].generating_edge].index_ph<0 &&  m_edges[m_planes[ip].plane_edges[j].generating_edge].index_ph < 0  &&
	   m_planes[ip].plane_edges[i].endpoints.first == m_planes[ip].plane_edges[j].endpoints.second &&  m_planes[ip].plane_edges[i].endpoints.second == m_planes[ip].plane_edges[j].endpoints.first
	   && m_planes[ip].plane_edges[i].symmetrized< 0  && m_planes[ip].plane_edges[j].symmetrized< 0 ) {
	         m_planes[ip].plane_edges[i].symmetrized = j;  m_planes[ip].plane_edges[j].symmetrized = i;
      }
    }
  }


  std::vector<int> ples;
  
  if ( debugMode) std::cout << "full set of plane edges, including used:" << std::endl;  
  for (unsigned int ie = 0; ie<m_planes[ip].plane_edges.size(); ie++) { PL_edge ple = m_planes[ip].plane_edges[ie];
    if ( debugMode )  std::cout << ie <<"ep:" << ple.endpoints.first <<"," << ple.endpoints.second << ":adj:" << ple.adjacent_face
		      <<":gen:" << ple.generating_edge <<":gen ori:" << m_edges[ple.generating_edge].index_ph
		      <<":shared:" << ple.shared <<":overlap:" << ple.overlap <<":sym:"<< m_planes[ip].plane_edges[ie].symmetrized <<	":active:" <<  m_planes[ip].plane_edges[ie].active
		      <<":used:" << m_planes[ip].plane_edges[ie].used << std::endl;
    if (shared && !m_planes[ip].plane_edges[ie].shared) continue;
    if (m_planes[ip].plane_edges[ie].used || !m_planes[ip].plane_edges[ie].active) continue;
    bool found = false; for (auto oe : ples) if (m_planes[ip].plane_edges[oe].endpoints.first == ple.endpoints.first && m_planes[ip].plane_edges[oe].endpoints.second == ple.endpoints.second) found = true;
    if (!found) ples.push_back(ie);
  }

  // check for obvious anomalies
  // edge-line overlap
  bool update = false;
  for (auto ple : ples) if ( m_edges[m_planes[ip].plane_edges[ple].generating_edge].index_ph<0 && m_planes[ip].plane_edges[ple].ple_overlap>=0) {
      std::pair<int,int> in(0,0); std::pair<int,int> out(0,0);
    for (auto plj : ples) {
      if (m_planes[ip].plane_edges[plj].endpoints.first == m_planes[ip].plane_edges[ple].endpoints.first) in.first++;
      if (m_planes[ip].plane_edges[plj].endpoints.second == m_planes[ip].plane_edges[ple].endpoints.first) in.second++;
      if (m_planes[ip].plane_edges[plj].endpoints.first == m_planes[ip].plane_edges[ple].endpoints.second) out.first++;
      if (m_planes[ip].plane_edges[plj].endpoints.second == m_planes[ip].plane_edges[ple].endpoints.second) out.second++;
    }
    if (in.first!=in.second && out.first!=out.second ) {m_planes[ip].plane_edges[ple].used = true; update = true;}
  }
  std::vector<int>::iterator iple =  ples.begin();
  while ( iple!= ples.end() ) {
    if (m_planes[ip].plane_edges[*iple].used) ples.erase(iple);
    else iple++;
  }
    
  if (ples.size()<2 ) return;

  if ( debugMode ) {
    std::cout << "input edge set:" << ples.size()<< std::endl;
    for (auto ple : ples) {
      std::cout <<ple<< ":ep:" << m_planes[ip].plane_edges[ple].endpoints.first<<"("<<m_vertices[m_planes[ip].plane_edges[ple].endpoints.first].index_ph <<":shared:"<<
	m_vertices[m_planes[ip].plane_edges[ple].endpoints.first].shared  <<"),"
		<< m_planes[ip].plane_edges[ple].endpoints.second<<"("<<m_vertices[m_planes[ip].plane_edges[ple].endpoints.second].index_ph <<":shared:"<<
	m_vertices[m_planes[ip].plane_edges[ple].endpoints.second].shared
		<< "):adj:" << m_planes[ip].plane_edges[ple].adjacent_face <<":gen:" << m_planes[ip].plane_edges[ple].generating_edge <<":gen ori:" <<
	m_edges[m_planes[ip].plane_edges[ple].generating_edge].index_ph<<":inPlane:";
      for (auto pp : m_edges[m_planes[ip].plane_edges[ple].generating_edge].inPlane) std::cout << pp <<","; std::cout <<":sym:"<< m_planes[ip].plane_edges[ple].symmetrized << std::endl;
    }
  }
    
  if ( shared && ples.size()<3 ) {
    if (  m_planes[ip].plane_edges[ples[0]].endpoints.first ==  m_planes[ip].plane_edges[ples[1]].endpoints.second
	  && m_planes[ip].plane_edges[ples[0]].endpoints.second ==  m_planes[ip].plane_edges[ples[1]].endpoints.first ) {
      PL_ordered loop;
      loop.vtx.push_back(m_planes[ip].plane_edges[ples[0]].endpoints.first);loop.vtx.push_back(m_planes[ip].plane_edges[ples[0]].endpoints.second);
      loop.edges = ples; loop.shared = shared;
      m_planes[ip].loops_resolved.push_back(loop);
      updateArrays(ip,loop);
    }
    return;
  }

  bool ambi = resolve_edge_flow(ip, ples, shared,true);
  if (ambi) std::cout << "AMBI RESOLVE EDGE PROBLEM"  << std::endl;
	 
  if (ambi) {
    printFace(ip);
    for (auto ple : ples ) {
      if (debugMode) {
	if (m_planes[ip].plane_edges[ple].prev_nple<0) printVLog(m_planes[ip].plane_edges[ple].endpoints.first);
	if (m_planes[ip].plane_edges[ple].next_nple<0) printVLog(m_planes[ip].plane_edges[ple].endpoints.second);
      }
      if (m_planes[ip].plane_edges[ple].prev_nple<0) m_planes[ip].plane_edges[ple].active = false;
      if (m_planes[ip].plane_edges[ple].next_nple<0) m_planes[ip].plane_edges[ple].active = false;
    }   
  }

  std::vector<int> plep; for (auto ple : ples) if ( m_planes[ip].plane_edges[ple].active ) plep.push_back(ple);
  if (plep.size()>2) collectResolvedLoop( plep, ip, shared, -1);
  
  return;
  
}

bool GPGManipulator::resolve_edge_flow( int ip, std::vector<int> ples, bool shared, bool debugMode ) {
  // input arguments : face index, vector of plane edges
  // succes defined as flawless input to loop collection ( edge chain wo ambiguities ) ( stored in PL_edge::next_nple, PL_edge::prev_nple )

  bool ambiguity = false;

  // first step : endpoint matching
  for ( auto ple : ples ) {
    m_planes[ip].plane_edges[ple].prev_nple = -1;
    m_planes[ip].plane_edges[ple].next_nple = -1;
    std::vector<int> match_next;
    std::vector<int> match_prev;
    if (m_planes[ip].plane_edges[ple].used || !m_planes[ip].plane_edges[ple].active) continue;
    for ( auto plm : ples ) {
      if (ple == plm) continue;
      if (m_planes[ip].plane_edges[plm].used || !m_planes[ip].plane_edges[plm].active) continue;
      if (m_planes[ip].plane_edges[ple].endpoints.first == m_planes[ip].plane_edges[plm].endpoints.second) match_prev.push_back(plm);
      if (m_planes[ip].plane_edges[ple].endpoints.second == m_planes[ip].plane_edges[plm].endpoints.first) match_next.push_back(plm);      
    }
    
    // single connection : check that conform to face flow expectation
    if (match_prev.size()==1) {
      bool ef = edgeFlowCheck(m_planes[ip].plane_edges[ple].endpoints.first,ip, match_prev.front(),ple,-1,shared) ;
      if ( debugMode ) {
	if ( !ef && m_planes[ip].plane_edges[ple].ple_overlap!= match_prev.front()  && m_planes[ip].plane_edges[ple].ple_overlap<0 && m_planes[ip].plane_edges[match_prev.front()].ple_overlap<0 ) {
	  std::cout << shared << ":RESOLVE EDGE FLOW: prev single false:" << ple <<":prev:"<<match_prev.front()<<":vtx:" << m_planes[ip].plane_edges[ple].endpoints.first << std::endl;
	  printVLog(m_planes[ip].plane_edges[ple].endpoints.first,m_planes[ip].plane_edges[match_prev.front()].generating_edge);
	  //ambiguity = true;        // TODO find a way to make this clean but do not break the loop
	}
      }
      m_planes[ip].plane_edges[ple].prev_nple = match_prev.front();
    }
    if (match_next.size()==1) {
      bool ef = edgeFlowCheck(m_planes[ip].plane_edges[ple].endpoints.second,ip, ple, match_next.front(),-1,shared);
      if ( debugMode ) {
	if ( !ef && m_planes[ip].plane_edges[ple].ple_overlap!= match_next.front() && m_planes[ip].plane_edges[ple].ple_overlap<0 && m_planes[ip].plane_edges[match_next.front()].ple_overlap<0 ) {
	  std::cout << shared << ":RESOLVE EDGE FLOW: next single false:" << ple <<":next:"<<match_next.front()<<":vtx:" << m_planes[ip].plane_edges[ple].endpoints.second << std::endl;
	  printVLog(m_planes[ip].plane_edges[ple].endpoints.second, m_planes[ip].plane_edges[ple].generating_edge );
	  // ambiguity = true;      // TODO find a way to make this clean but do not break the loop
	}
      }
      m_planes[ip].plane_edges[ple].next_nple = match_next.front();	
    }
    // no connection
    if (!match_prev.size()) {
      if ( debugMode ) {
	std::cout << "RESOLVE EDGE FLOW: no prev match:" << ple <<":vtx:" <<  m_planes[ip].plane_edges[ple].endpoints.first <<":desactivating, sym:"<<  m_planes[ip].plane_edges[ple].symmetrized << std::endl;
	std::cout << "check next connections:" << m_planes[ip].plane_edges[ple].next_nple <<":options?" << match_next.size() << std::endl;
	//if (m_planes[ip].plane_edges[ple].symmetrized<0)  printVLog(m_planes[ip].plane_edges[ple].endpoints.first );
      }

      m_planes[ip].plane_edges[ple].active = false;
    }
    if (!match_next.size()) {
      if ( debugMode ) {
	std::cout << "RESOLVE EDGE FLOW: no next match:" << ple <<":vtx:" <<  m_planes[ip].plane_edges[ple].endpoints.second <<":desactivating, sym:"<<  m_planes[ip].plane_edges[ple].symmetrized << std::endl;
	std::cout << "check previous connections:" << m_planes[ip].plane_edges[ple].prev_nple <<":options?" << match_prev.size() << std::endl;
	//if (m_planes[ip].plane_edges[ple].symmetrized<0) printVLog(m_planes[ip].plane_edges[ple].endpoints.second );
      }
      m_planes[ip].plane_edges[ple].active = false;
    }
    // multiple connection
    if ( match_prev.size()>1) {
      // when edge overlaps involved, by-pass the recorded face flow
      bool plov = false;
      if ( m_planes[ip].plane_edges[ple].ple_overlap >= 0) plov = true;
      for (auto mp : match_prev) if ( m_planes[ip].plane_edges[mp].ple_overlap >= 0) plov = true;
           
      std::vector<int> mp_valid_ef;

      std::cout <<"plov for ple:" << ple<<":" <<plov << std::endl;

      if (plov) {
	for (auto mp : match_prev) {
	  if ( m_planes[ip].plane_edges[ple].ple_overlap < 0 &&  m_planes[ip].plane_edges[mp].ple_overlap < 0 ) continue;
	  if ( m_planes[ip].plane_edges[ple].ple_overlap >= 0 &&  m_planes[ip].plane_edges[mp].ple_overlap >=0 ) continue;
	  mp_valid_ef.push_back(mp);
	}
      } else {
	for (auto mp : match_prev) {
	  if ( edgeFlowCheck(m_planes[ip].plane_edges[ple].endpoints.first,ip, mp, ple, -1, shared ) ) mp_valid_ef.push_back(mp);
	}
      }

      if (mp_valid_ef.size()==1) m_planes[ip].plane_edges[ple].prev_nple = mp_valid_ef.front();
      else  m_planes[ip].plane_edges[ple].prev_ples = mp_valid_ef;

     }
    if ( match_next.size()>1) {
      // when edge overlaps involved, by-pass the recorded face flow
      bool plov = false;
      if ( m_planes[ip].plane_edges[ple].ple_overlap >= 0) plov = true;
      for (auto mn : match_next) if ( m_planes[ip].plane_edges[mn].ple_overlap >= 0) plov = true;

      std::vector<int> mn_valid_ef;

      if ( plov) {
	for (auto mn : match_next) {
	  if ( m_planes[ip].plane_edges[ple].ple_overlap < 0 &&  m_planes[ip].plane_edges[mn].ple_overlap < 0 ) continue;
	  if ( m_planes[ip].plane_edges[ple].ple_overlap >= 0 &&  m_planes[ip].plane_edges[mn].ple_overlap >=0 ) continue;
	  mn_valid_ef.push_back(mn);
	}

      } else {
	for (auto mn : match_next) {
	  if ( edgeFlowCheck(m_planes[ip].plane_edges[ple].endpoints.second,ip, ple, mn, -1, shared ) ) mn_valid_ef.push_back(mn);
	  else printVLog(m_planes[ip].plane_edges[ple].endpoints.second, m_planes[ip].plane_edges[ple].generating_edge );
	}
      }

      if (mn_valid_ef.size()==1) m_planes[ip].plane_edges[ple].next_nple = mn_valid_ef.front();
      else m_planes[ip].plane_edges[ple].next_ples = mn_valid_ef;

    }
           
  }

  if ( debugMode ) {
    std::cout << "resolve edge flow, initial:" << std::endl;
    for (auto ple : ples) {
      std::cout << m_planes[ip].plane_edges[ple].prev_nple <<"->" << ple << "->" << m_planes[ip].plane_edges[ple].next_nple<<":";
      std::cout << "prev_ples:"; for (auto p : m_planes[ip].plane_edges[ple].prev_ples ) {
	std::cout <<p<<"(next:"<< m_planes[ip].plane_edges[p].next_nple <<")";
	if ( m_planes[ip].plane_edges[p].next_nple == ple ) m_planes[ip].plane_edges[ple].prev_nple = p;
      }
      std::cout << "next_ples:"; for (auto n : m_planes[ip].plane_edges[ple].next_ples ) {
	std::cout <<n<<"(prev:"<< m_planes[ip].plane_edges[n].prev_nple  << ")";
	if ( m_planes[ip].plane_edges[n].prev_nple == ple ) m_planes[ip].plane_edges[ple].next_nple = n;
      }
      std::cout <<""<< std::endl;
    }
  }

  // combine information
  ambiguity = combineEFinputs(ip, ples, debugMode);

  return ambiguity;    
}

bool GPGManipulator::combineEFinputs(int ip, std::vector<int> ples, bool debugMode) {

  // keep trace of number of unresolved connections
  int unresolved = 0; int unresUpd = 0;  int nIteration = 0; 
  
  for (auto ple : ples ) {
    if ( m_planes[ip].plane_edges[ple].active && m_planes[ip].plane_edges[ple].prev_nple<0 ) unresolved++;
    if ( m_planes[ip].plane_edges[ple].active && m_planes[ip].plane_edges[ple].next_nple<0 ) unresolved++;
  }

  int diffIteration = unresolved;

  while ( unresolved>0 && diffIteration > 0 ) {     // break out when full connectivity reached or no improvement achieved

    for (auto ple : ples ) {
      int nple = m_planes[ip].plane_edges[ple].next_nple;
      if ( nple >= 0 && m_planes[ip].plane_edges[nple].prev_nple<0 ) {
	m_planes[ip].plane_edges[nple].prev_nple = ple;
	std::cout << "a:setting prev:" << ple <<"->" << nple << std::endl;
      }
      if ( nple >= 0 && m_planes[ip].plane_edges[nple].prev_nple>=0 && m_planes[ip].plane_edges[nple].prev_nple != ple ) {
        std::cout << " :RESOLVE EDGE FLOW multiple mismatch next:"<< ple <<"->" << nple <<":" << m_planes[ip].plane_edges[nple].prev_nple <<  std::endl;
        return true;
      }
      if (nple<0 && m_planes[ip].plane_edges[ple].next_ples.size()>0) {     //  try symmetrized links first
	//std::vector<int> options;
	for (auto ne : m_planes[ip].plane_edges[ple].next_ples) {
	  if (m_planes[ip].plane_edges[ple].symmetrized<0 && m_planes[ip].plane_edges[ne].symmetrized>=0) {
	    //options.push_back(ne);
	    m_planes[ip].plane_edges[ple].next_nple = ne;
	    std::cout << "b: setting next:" << ple <<"->" << ne << std::endl;
	  }
	  if (m_planes[ip].plane_edges[ple].symmetrized>=0 && m_planes[ip].plane_edges[ne].symmetrized<0) {
	    //options.push_back(ne);
	    m_planes[ip].plane_edges[ple].next_nple = ne;
	    std::cout << "c: setting next:" << ple <<"->" << ne << std::endl;
	  }
	}
      }
      //if (m_planes[ip].plane_edges[ple].next_nple>=0 &&  m_planes[ip].plane_edges[m_planes[ip].plane_edges[ple].next_nple].prev_nple<0 ) {
      //	m_planes[ip].plane_edges[m_planes[ip].plane_edges[ple].next_nple].prev_nple = ple;
      //	std::cout << "d: setting prev:" << ple <<"->" << m_planes[ip].plane_edges[ple].next_nple << std::endl;
      //}
      
      if (nple<0 && m_planes[ip].plane_edges[ple].next_ples.size()>0 && m_planes[ip].plane_edges[ple].prev_nple >=0 ) {     //  probably just double loop
	int prev = m_planes[ip].plane_edges[ple].prev_nple; int nc = 0;
	while (m_planes[ip].plane_edges[prev].prev_nple>=0 && nc< ples.size() ) { prev = m_planes[ip].plane_edges[prev].prev_nple; nc++; }
	if (m_planes[ip].plane_edges[prev].endpoints.first == m_planes[ip].plane_edges[ple].endpoints.second) {
	  m_planes[ip].plane_edges[ple].next_nple = prev; m_planes[ip].plane_edges[prev].prev_nple = ple;
	}
      }
      for (auto plj : ples) { if (plj==ple) continue;
	if ( m_planes[ip].plane_edges[plj].next_nple<0 && m_planes[ip].plane_edges[plj].next_ples.size()==2 ) {
	  if ( m_planes[ip].plane_edges[plj].next_ples[0] == nple )  m_planes[ip].plane_edges[plj].next_nple = m_planes[ip].plane_edges[plj].next_ples[1];
	  if ( m_planes[ip].plane_edges[plj].next_ples[1] == nple )  m_planes[ip].plane_edges[plj].next_nple = m_planes[ip].plane_edges[plj].next_ples[0];
	}
      }
      int pple = m_planes[ip].plane_edges[ple].prev_nple;
      if ( pple >= 0 && m_planes[ip].plane_edges[pple].next_nple<0 ) {
	m_planes[ip].plane_edges[pple].next_nple = ple;
	std::cout << "e: setting next:" << pple <<"->" << ple << std::endl;
      }
      if ( pple >= 0 && m_planes[ip].plane_edges[pple].next_nple>=0 && m_planes[ip].plane_edges[pple].next_nple != ple ) {
	std::cout << " :RESOLVE EDGE FLOW multiple mismatch prev:"<< pple <<"->" << ple <<"!=" << m_planes[ip].plane_edges[pple].next_nple << std::endl;
	return true;
      }
      
    }
    unresUpd = 0;
    for (auto ple : ples ) {
      if ( m_planes[ip].plane_edges[ple].next_nple < 0 ) unresUpd++; 
      if ( m_planes[ip].plane_edges[ple].prev_nple < 0 ) unresUpd++;
    }
    diffIteration = unresolved - unresUpd;
    unresolved = unresUpd;
    nIteration++;
    std::cout << "combinedEF:iteration:" << nIteration << std::endl;
  }  // end of conditional loop

  std::cout << "post-iteration edge flow:" << unresolved << std::endl;
  for (auto ple : ples ) {
    std::cout << m_planes[ip].plane_edges[ple].prev_nple <<"->" << ple << "->" << m_planes[ip].plane_edges[ple].next_nple<<":";
    std::cout << "prev_ples:"; for (auto p : m_planes[ip].plane_edges[ple].prev_ples ) {
      std::cout <<p<<"(next:"<< m_planes[ip].plane_edges[p].next_nple <<")";
      if ( m_planes[ip].plane_edges[p].next_nple == ple ) m_planes[ip].plane_edges[ple].prev_nple = p;
    }
    std::cout << "next_ples:"; for (auto n : m_planes[ip].plane_edges[ple].next_ples ) {
      std::cout <<n<<"(prev:"<< m_planes[ip].plane_edges[n].prev_nple  << ")";
      if ( m_planes[ip].plane_edges[n].prev_nple == ple ) m_planes[ip].plane_edges[ple].next_nple = n;
    }
    std::cout <<""<< std::endl;
  }

  return ( ( unresolved > 0 ) ? true : false ) ;

}

bool GPGManipulator::faceFlowCheck( int ivx, int iplane, int adj, int next, int overlap, bool shared ) {

  // check validity of face flow at given vertex
  std::pair<int,int> flow(-1,-1);
  for (auto vl : m_vertices[ivx].vlog) {
    if (vl.hit_plane != iplane && !m_planes[iplane].overlap(vl.hit_plane, overlap_offset) ) continue;
    flow = m_edges[vl.edge_index].faces;
    if (vl.orientation<0 && shared) flow = std::pair<int,int>(flow.second,flow.first);
    if (flow.first == adj && flow.second == next) return true;
  }

  if (shared) {
    for (auto vl : m_vertices[ivx].vlog) {
      if (m_edges[vl.edge_index].faces.first != iplane && !m_planes[iplane].overlap( m_edges[vl.edge_index].faces.first, overlap_offset) ) continue;
      flow = std::pair<int, int>(m_edges[vl.edge_index].faces.second, vl.hit_plane);
      if (vl.orientation<0 && shared) flow = std::pair<int,int>(flow.second,flow.first);
      if (flow.first == adj && flow.second == next) return true;
    }
  } else {
    for (auto vl : m_vertices[ivx].vlog) {
      if (m_edges[vl.edge_index].faces.second != iplane && !m_planes[iplane].overlap( m_edges[vl.edge_index].faces.second, overlap_offset) ) continue;
      flow = std::pair<int, int>(vl.hit_plane, m_edges[vl.edge_index].faces.first);
      if (vl.orientation<0 && shared) flow = std::pair<int,int>(flow.second,flow.first);
      if (flow.first == adj && flow.second == next) return true;
    }
  }

  return false;
}

bool GPGManipulator::edgeFlowCheck( int ivx, int iplane, int incoming, int outgoing, int overlap, bool shared ) {
  // incoming and outgoing contain indices of plane edges in iplane; overlap def =-1; shared def = true;
  std::vector<int> mapX;
  for (auto vl : m_vertices[ivx].vlog) if (vl.edge_index == m_planes[iplane].plane_edges[incoming].generating_edge) {
      if ( vl.hit_plane == m_planes[iplane].plane_edges[outgoing].adjacent_face ) return true;
      mapX.push_back( vl.orientation > m_tolerance ? vl.hit_plane :  -vl.hit_plane);
    }

  // non-shared after double passage
  if (!shared && m_planes[iplane].plane_edges[incoming].adjacent_face == m_planes[iplane].plane_edges[outgoing].adjacent_face) {
    if (mapX.size() == 2) return true;
    if (mapX.size() == 1 &&  m_planes[iplane].plane_edges[incoming].shared != m_planes[iplane].plane_edges[outgoing].shared ) return true;
  }

  return false;
}

void GPGManipulator::collectResolvedLoop(std::vector<int> ples, int iface, bool shared, int overlap) {

  // assuming resolved edgeflow information in PL_edge::next_nple
  PL_ordered loop;
  int nextEdge = ples[0];
  for (auto pl : ples ) if (m_planes[iface].plane_edges[pl].next_nple<0) nextEdge = pl; 
  
  while ( nextEdge>=0 && loop.edges.size() < ples.size() ) {
    
    PL_edge ple = m_planes[iface].plane_edges[nextEdge];
    if (ple.used) { std::cout << "DOUBLE call to overlap edge, exiting:" << ple.endpoints.first <<"," << ple.endpoints.second << std::endl; break; }
    loop.vtx.push_back(ple.endpoints.first);
    loop.edges.push_back(nextEdge);
    nextEdge = ple.next_nple;
    std::cout << "loop status:vtx:";for (auto vv : loop.vtx) std::cout << vv <<","; std::cout << "" << std::endl; 
    std::cout << "loop status:edg:";for (auto ee : loop.edges) std::cout << ee <<","; std::cout << ":next:"<< nextEdge << std::endl; 
    if (nextEdge<0 ) for (auto ne : ple.next_ples ) if ( !m_planes[iface].plane_edges[ne].used ) { nextEdge = ne; break; }
    if (ple.endpoints.second == loop.vtx.front() && nextEdge == loop.edges.front() ) {  // close loop
      loop.overlap = overlap; loop.shared = shared;
      m_planes[iface].loops_resolved.push_back(loop);
      std::cout <<"collected:" << loop.vtx.size() << ":shared:" << shared <<":ov:" << overlap << std::endl;
      updateArrays(iface,loop);
      loop = PL_ordered();
      nextEdge = -1; for (auto le : ples) if (!m_planes[iface].plane_edges[le].used) nextEdge = le;
    } 
  }
  
  for (auto le : ples ) if (!m_planes[iface].plane_edges[le].used) std::cout << "UNUSED overlap edge:" << le<<":" << m_planes[iface].plane_edges[le].endpoints.first
									     <<"," << m_planes[iface].plane_edges[le].endpoints.second <<":adj" << m_planes[iface].plane_edges[le].adjacent_face
									     <<":generating edge:" <<m_planes[iface].plane_edges[le].generating_edge
									     <<":gen ori:" << m_edges[m_planes[iface].plane_edges[le].generating_edge].index_ph
								             <<":symmetrized:" <<  m_planes[iface].plane_edges[le].symmetrized
									     <<":link:" <<m_planes[iface].plane_edges[le].next_nple
									     <<":parm link:" << m_planes[iface].plane_edges[m_planes[iface].plane_edges[le].next_nple].endpoints.first
									     <<":ph origin:"<< m_phA->getOrigin() <<":" << m_phB->getOrigin()<<":shared loop:" << shared <<":overlap loop:" << overlap << std::endl;
  return; 
}

void GPGManipulator::updateArrays(int ip, PL_ordered loop ) {
  
  for ( auto ee : loop.edges ) { 
    m_planes[ip].plane_edges[ee].used = true;
    if (m_edges[m_planes[ip].plane_edges[ee].generating_edge].index_ph != m_planes[ip].index_ph ) {
      int invFound = -1; for (unsigned int pl=0; pl<m_planes[ip].plane_edges.size(); pl++) if ( m_planes[ip].plane_edges[pl].endpoints.first == m_planes[ip].plane_edges[ee].endpoints.second
						       &&  m_planes[ip].plane_edges[pl].endpoints.second == m_planes[ip].plane_edges[ee].endpoints.first
						       &&  m_planes[ip].plane_edges[pl].adjacent_face == m_planes[ip].plane_edges[ee].adjacent_face ) invFound = pl;
      if (m_planes[ip].plane_edges[ee].symmetrized<0 && invFound<0 ) {                                  // not only lines
	PL_edge sym = m_planes[ip].plane_edges[ee].symmetrize();
	sym.generating_edge = m_edges[sym.generating_edge].edge_inverse;
	sym.symmetrized = ee;
	m_planes[ip].plane_edges[ee].symmetrized = m_planes[ip].plane_edges.size();
	m_planes[ip].plane_edges.push_back(sym);
      } else if (invFound>=0) {
	m_planes[ip].plane_edges[invFound].generating_edge = m_edges[m_planes[ip].plane_edges[ee].generating_edge].edge_inverse;
	m_planes[ip].plane_edges[invFound].symmetrized = ee; 	m_planes[ip].plane_edges[ee].symmetrized = invFound;
      }
    }
  }

}

void GPGManipulator::collectPlaneEdges(bool debugMode) {

  for (unsigned int ip=0; ip<m_planes.size(); ip++) {
    // plane edges
    std::vector<PL_edge> plane_edges;
    // consider multiple input loops
    for (unsigned int ll = 0; ll < m_planes[ip].loop_origin.size(); ll++) {
      
      PH_loop loop = m_planes[ip].loop_origin[ll];
      std::vector<size_t> edge_inputs = loop.edges;
      
      int nple_in = plane_edges.size();
      
      for (unsigned int ie = 0; ie < edge_inputs.size() ; ie++) {
	PH_edge edge = m_edges[edge_inputs[ie]];
	int ihit = -1; int ihit_start = -1; double dist =  0.; 
	int vin = edge.endpoints.first;
	
	for (unsigned int ivl = 0; ivl < m_planes[ip].plane_vtx.size(); ivl++) {
	  if ( vin == m_planes[ip].plane_vtx[ivl].index ) {
	    m_planes[ip].plane_vtx[ivl].loop_index = ll; break;
	  }
	}
	
	for (unsigned int iv = 0; iv < edge.evtx.size() ; iv++) {
	  //std::cout << "looping over evtx:in plane:"<<ip <<":"<< edge.evtx[iv] <<":shared:" << m_vertices[edge.evtx[iv]].shared <<":shared category:" <<  m_vertices[edge.evtx[iv]].sharedCategory(ip) << std::endl;
	  if (m_vertices[edge.evtx[iv]].index_ph<0 && !m_vertices[edge.evtx[iv]].shared) continue;        // dummy intersection ( footprint )
	  if (m_vertices[edge.evtx[iv]].index_ph<0 && m_vertices[edge.evtx[iv]].sharedCategory(ip)<2) continue;        // dummy intersection ( navigation )
	  double edist = distanceAlongEdge( m_vertices[edge.evtx[iv]],edge_inputs[ie]);
	  if (edist < m_tolerance || edist > 1.-m_tolerance ) continue;
	  int ivx_hit = -1;
	  for (unsigned int ivl = 0; ivl < m_planes[ip].plane_vtx.size(); ivl++) {
	    if ( edge.evtx[iv] == m_planes[ip].plane_vtx[ivl].index ) {
	      if ( m_vertices[edge.evtx[iv]].index_ph<0) m_planes[ip].plane_vtx[ivl].onEdge = edge_inputs[ie];
	      m_planes[ip].plane_vtx[ivl].loop_index = ll; ivx_hit = ivl; break; 
	    }
	  }
	  // collect edge piece
	  PL_edge ple( std::pair<int,int>(vin,edge.evtx[iv]),edge.faces.second); ple.generating_edge = edge_inputs[ie];	    
	  if (m_vertices[ple.endpoints.first].shared && m_vertices[ple.endpoints.second].shared ) {
	    ple.shared = false;
	    if (edge.sharedInterval(ple.endpoints.first,ple.endpoints.second)) ple.shared = true;
	    GeoTrf::Vector3D tp = 0.5*(m_vertices[ple.endpoints.first].pos + m_vertices[ple.endpoints.second].pos );
	    if ( !ple.shared && m_phA->contains(tp) && m_phB->contains(tp) ) {
	      std::cout << "MISSING SHARED INTERVAL:" << ple.endpoints.first <<":" << ple.endpoints.second << std::endl;
	      std::cout << "edge shared overview:" << edge_inputs[ie] <<":" << edge.faces.first << ":" << edge.faces.second << std::endl;
	      for (auto ix : edge.xx) std::cout << ix.index <<"(0:" <<ix.in[0]<<"," << ix.out[0]<<":1:" << ix.in[1]<<"," << ix.out[1]<<")"; std::cout <<""<<std::endl;
	      std::cout << "int0"; for (auto so : edge.intervals_ph0) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
	      std::cout << "int1"; for (auto so : edge.intervals_ph1) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
	      std::cout << "shared"; for (auto so : edge.intervals_shared) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
	      std::cout << "edge overlap:" << edge.edgeOverlap.size() << std::endl;
	      printVLog(ple.endpoints.first);
	      printVLog(ple.endpoints.second);
	    }
	  }
	  if (ivx_hit>-1) ple.endpoint_hitvx.second = ivx_hit;
	  ple.prev_nple = plane_edges.size()-1;
	  ple.next_nple = plane_edges.size()+1;
	  ple.loop_index = ll;
	  // resolve overlaps
	  for (auto ov : m_planes[ip].overlapping) {
	    if ( inFace(ov%overlap_offset,ple.endpoints.first) && inFace(ov%overlap_offset,ple.endpoints.second) ) {
	      // find line with faces matching ov,ple.adj
	      for (unsigned int j=0; j< m_edges.size(); j++ ) {
		PH_edge el = m_edges[j];
		if ( el.faces.first == ov%overlap_offset || el.faces.second == ov%overlap_offset ) {
		  if ( m_planes[ov%overlap_offset].index_ph==0 && m_edges[j].sharedInterval( ple.endpoints.first, ple.endpoints.second, 0) ) {
		    if (!ple.shared) {
		      std::cout << "MISSING SHARED info!!!:" << ple.endpoints.first <<"," << ple.endpoints.second << std::endl;
		      ple.shared = true;
		    }
		    ple.overlap = ov;
		  }
		  if ( m_planes[ov%overlap_offset].index_ph==1 && m_edges[j].sharedInterval( ple.endpoints.first, ple.endpoints.second, 1) ) {
		    if (!ple.shared) {
		      std::cout << "MISSING SHARED info!!!:" << ple.endpoints.first <<"," << ple.endpoints.second << std::endl;
		      ple.shared = true;
		    }
		    ple.overlap = ov;
		  }
		}
	      }
	      /*
	      int lineFound = -1;
	      for (unsigned int j=0; j< m_edges.size(); j++ ) {
		PH_edge el = m_edges[j];
		if ( ( el.faces.first == ov%overlap_offset && el.faces.second == ple.adjacent_face )  ||
					     ( el.faces.second == ov%overlap_offset && el.faces.first == ple.adjacent_face ) ) {
		  lineFound = j;
		  if ( el.sharedInterval(ple.endpoints.first, ple.endpoints.second) ) {
		    if (ple.overlap>=0 && ov!=ple.overlap ) std::cout << "ANOMALY: multiple PLE overlaps:overwriting:" << ple.overlap <<":" << ov << std::endl;
		    ple.overlap = ov;
		    if (!ple.shared) {
		      std::cout << "MISSING SHARED info!!!:" << ple.endpoints.first <<"," << ple.endpoints.second << std::endl;
		      ple.shared = true;
		    }
		  }
		}
	      }
	      if ( lineFound>=0 && ple.overlap!=ov) {
		std::cout << "VERIFY overlap:" << ov <<":edge:" << lineFound << ":suspected shared interval:" << ple.endpoints.first << "," << ple.endpoints.second << std::endl;
		std::cout << "int0"; for (auto so : m_edges[lineFound].intervals_ph0) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
		std::cout << "int1"; for (auto so : m_edges[lineFound].intervals_ph1) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
		std::cout << "shared"; for (auto so : m_edges[lineFound].intervals_shared) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
	      }
	      */
	    }
	  }
	  plane_edges.push_back(ple);
	  // prepare next piece
	  vin = edge.evtx[iv];
	}
	// collect last
	if (vin != edge.endpoints.second) {
	  PL_edge ple( std::pair<int,int>(vin,edge.endpoints.second),edge.faces.second); 
	  if (m_vertices[ple.endpoints.first].shared && m_vertices[ple.endpoints.second].shared ) {
	    ple.shared = false;
	    if (edge.sharedInterval(ple.endpoints.first,ple.endpoints.second)) ple.shared = true;
	  }
	  //if (ple.shared) m_edges[edge_inputs[ie]].shared_intervals.push_back(std::pair<double,double>(distanceAlongEdge(m_vertices[ple.endpoints.first], edge_inputs[ie]),
	  //											       distanceAlongEdge(m_vertices[ple.endpoints.second], edge_inputs[ie]) ) );	// duplicata, to be removed
	  int ivx_hit = -1;
	  for (unsigned int ivl = 0; ivl < m_planes[ip].plane_vtx.size(); ivl++) {
	    if ( edge.endpoints.second == m_planes[ip].plane_vtx[ivl].index ) {
	      m_planes[ip].plane_vtx[ivl].loop_index = ll; ivx_hit = ivl; break;
	    }
	  }
	  ple.endpoint_hitvx.second = ivx_hit;
	  // }       
	  ple.generating_edge = edge_inputs[ie];
	  ple.prev_nple = plane_edges.size()-1;
	  ple.next_nple = plane_edges.size()+1;
	  ple.loop_index = ll;
	  // resolve overlaps
	  for (auto ov : m_planes[ip].overlapping) {
	    if ( inFace(ov%overlap_offset,ple.endpoints.first) && inFace(ov%overlap_offset,ple.endpoints.second) ) {
	      // any line with ov attached will do here
	      for (unsigned int j=0; j< m_edges.size(); j++ ) {
		PH_edge el = m_edges[j];
		if ( el.faces.first == ov%overlap_offset || el.faces.second == ov%overlap_offset ) {
		  if ( m_planes[ov%overlap_offset].index_ph==0 && m_edges[j].sharedInterval( ple.endpoints.first, ple.endpoints.second, 0) ) {
		    if (!ple.shared) {
		      std::cout << "MISSING SHARED info!!!:" << ple.endpoints.first <<"," << ple.endpoints.second << std::endl;
		      ple.shared = true;
		    }
		    ple.overlap = ov;
		  }
		  if ( m_planes[ov%overlap_offset].index_ph==1 && m_edges[j].sharedInterval( ple.endpoints.first, ple.endpoints.second, 1) ) {
		    if (!ple.shared) {
		      std::cout << "MISSING SHARED info!!!:" << ple.endpoints.first <<"," << ple.endpoints.second << std::endl;
		      ple.shared = true;
		    }
		    ple.overlap = ov;
		  }
		}
	      }
	    }
	  }
	  // collect
	  plane_edges.push_back(ple);
	}
      }
      
    }   // multiple input loops
    
    m_planes[ip].plane_edges = plane_edges;

    if ( debugMode ) {
      std::cout <<"initial plane edge collection:" << ip << std::endl; 
      for (auto ple : m_planes[ip].plane_edges) {
	std::cout << ple.endpoints.first <<"," << ple.endpoints.second<<":adj:"<<ple.adjacent_face <<":shared:" << ple.shared << std::endl;
	if (m_vertices[ple.endpoints.first].index_ph<0 && m_vertices[ple.endpoints.first].sharedCategory(ip) < 2) {
	  std::cout << " INITIAL loop contains low level shared category:" << ple.endpoints.first<<std::endl; printVLog(ple.endpoints.first);
	}
	if (m_vertices[ple.endpoints.second].index_ph<0 && m_vertices[ple.endpoints.second].sharedCategory(ip) < 2) {
	  std::cout << " INITIAL loop contains low level shared category:" << ple.endpoints.second<<std::endl; printVLog(ple.endpoints.second);
	}
      }
    }
    
  }

  
  for (unsigned int ip=0; ip<m_planes.size(); ip++) {
    // add shared edges from overlaps
    for ( auto ov : m_planes[ip].overlapping ) {
      for (unsigned int lo=0; lo<m_planes[ov%overlap_offset].plane_edges.size(); lo++ ) { PL_edge plo = m_planes[ov%overlap_offset].plane_edges[lo];
	if (plo.shared && plo.overlap%overlap_offset == ip) {
	  if (ov>=overlap_offset){
	    PL_edge toPLE = plo.symmetrized>=0 ?  PL_edge(m_planes[ov%overlap_offset].plane_edges[plo.symmetrized]) : plo.symmetrize();
	    int found = -1; for (unsigned int pl=0; pl<m_planes[ip].plane_edges.size(); pl++) 
		      if (m_planes[ip].plane_edges[pl].endpoints.first == toPLE.endpoints.first && m_planes[ip].plane_edges[pl].endpoints.second == toPLE.endpoints.second ) found = pl;  	      
	    toPLE.overlap = ov;
	    if (found<0) m_planes[ip].plane_edges.push_back( toPLE );
	    else m_planes[ip].plane_edges[found].overlap = ov;
	  } else {
	    PL_edge toPLE(plo); 
	    int found = -1; for (unsigned int pl=0; pl<m_planes[ip].plane_edges.size(); pl++)
		      if ( m_planes[ip].plane_edges[pl].endpoints.first == plo.endpoints.first && m_planes[ip].plane_edges[pl].endpoints.second == plo.endpoints.second ) found = pl;  
	    toPLE.overlap = ov;
	    if (found<0) m_planes[ip].plane_edges.push_back( toPLE );
	    else m_planes[ip].plane_edges[found].overlap = ov;
	  } 
	}
      }
    }
  }
    
}

void GPGManipulator::collectPlaneLines(bool debugMode) {    

   for (unsigned int ip=0; ip<m_planes.size(); ip++) {
     for (unsigned int l=0; l<m_edges.size(); l++) {
       if ( m_edges[l].index_ph>=0) continue;
       if ( m_edges[l].faces.first != ip ) continue;
       for (unsigned int ix=0; ix<m_edges[l].xx.size()-1; ix++) {
	 if (!inFace(ip,m_edges[l].xx[ix].index) || !inFace(ip,m_edges[l].xx[ix+1].index) ) {
           if (m_edges[l].sharedInterval(m_edges[l].xx[ix].index, m_edges[l].xx[ix+1].index)) {
              std::cout << "SHARED LINE interval discarded:" << ":" << m_edges[l].xx[ix].index<<"," << m_edges[l].xx[ix+1].index << std::endl;
              std::cout << "not in top face?:" << inFace(ip,m_edges[l].xx[ix].index) <<"," << inFace(ip,m_edges[l].xx[ix+1].index) <<"?" <<
                      insideFace(ip,m_vertices[m_edges[l].xx[ix].index].pos) <<"," << insideFace(ip,m_vertices[m_edges[l].xx[ix+1].index].pos) << std::endl;
	   }
           continue;
         }
	 if (!inFace(m_edges[l].faces.second,m_edges[l].xx[ix].index) || !inFace(m_edges[l].faces.second,m_edges[l].xx[ix+1].index) ) {
           if (m_edges[l].sharedInterval(m_edges[l].xx[ix].index, m_edges[l].xx[ix+1].index)) {
              std::cout << "SHARED LINE interval discarded:" << ":" << m_edges[l].xx[ix].index<<"," << m_edges[l].xx[ix+1].index << std::endl;
              std::cout << "not in adj face?:" << inFace(m_edges[l].faces.second,m_edges[l].xx[ix].index) <<"," << inFace(m_edges[l].faces.second,m_edges[l].xx[ix+1].index) <<"?" <<
                      insideFace(m_edges[l].faces.second,m_vertices[m_edges[l].xx[ix].index].pos) <<"," << insideFace(m_edges[l].faces.second,m_vertices[m_edges[l].xx[ix+1].index].pos) << std::endl;
	   }
	   continue;
	 }
	 if ( m_edges[l].sharedInterval(m_edges[l].xx[ix].index, m_edges[l].xx[ix+1].index) ) {	   
	   int sc1 = m_vertices[m_edges[l].xx[ix].index].sharedCategory(ip);
	   if (sc1<0) for (auto ov: m_planes[ip].overlapping) {
	     int osc1 =  m_vertices[m_edges[l].xx[ix].index].sharedCategory(ov%overlap_offset);
	     if (osc1 >sc1 ) sc1 = osc1 ;
	   }
	   int sc2 = m_vertices[m_edges[l].xx[ix+1].index].sharedCategory(ip);
	   if (sc2<0) for (auto ov: m_planes[ip].overlapping) {
	     int osc2 =  m_vertices[m_edges[l].xx[ix+1].index].sharedCategory(ov%overlap_offset);
	     if (osc2 >sc2 ) sc2 = osc2 ;
	   }
	   if (sc1<0 || sc2<0) std::cout << "PROBLEM unresolved shared category:" << sc1 << "," << sc2  << std::endl;

	   PL_edge ple( std::pair<int,int>(m_edges[l].xx[ix].index, m_edges[l].xx[ix+1].index),m_edges[l].faces.second);
	   ple.shared = true; ple.generating_edge = l;
	   bool found = false; for (auto pp : m_planes[ip].plane_edges) if (pp.endpoints.first == ple.endpoints.first && pp.endpoints.second == ple.endpoints.second) found = true;
	   if ( found ) continue;

       	   // resolve overlaps
           for (auto ov : m_planes[ip].overlapping) {
	     if ( inFace(ov%overlap_offset,ple.endpoints.first) && inFace(ov%overlap_offset,ple.endpoints.second) ) {

	       // any line with ov attached will do here
	       int lFound = -1;
	       for (unsigned int j=0; j< m_edges.size(); j++ ) {
		 PH_edge el = m_edges[j];
		 if ( el.faces.first == ov%overlap_offset || el.faces.second == ov%overlap_offset ) {
		   if ( m_planes[ov%overlap_offset].index_ph==0 && m_edges[j].sharedInterval( ple.endpoints.first, ple.endpoints.second, 0) ) {
		     ple.overlap = ov;
		   }
		   if ( m_planes[ov%overlap_offset].index_ph==1 && m_edges[j].sharedInterval( ple.endpoints.first, ple.endpoints.second, 1) ) {
		     ple.overlap = ov;
		   }
		 }
	       }
	       
	     }
	   } 
            
	   m_planes[ip].plane_edges.push_back(ple);
	   
	 }
       }
     }
   }
   
   for (unsigned int ip=0; ip<m_planes.size(); ip++) {

     if (debugMode ) {
       std::cout << ip <<":plane edge overview:" << std::endl;
       for (auto ple : m_planes[ip].plane_edges)
	 std::cout << "plane edge:ep:" << ple.endpoints.first <<"," << ple.endpoints.second << ":adj:" << ple.adjacent_face <<":gen ori:" << m_edges[ple.generating_edge].index_ph
		   <<":shared:" << ple.shared <<":" << ple.overlap << std::endl;
     }
   }

}

bool GPGManipulator::filterVLog( PH_vertex iv, int ip) const {

  for (auto vl : iv.vlog) {
    if ( m_edges[vl.edge_index].faces.first == ip || m_edges[vl.edge_index].faces.second == ip || vl.hit_plane == ip
	 || ( vl.hit_edge>=0 && ( m_edges[vl.hit_edge].faces.first == ip ||  m_edges[vl.hit_edge].faces.second == ip ) ) ) {
      return true;
    }
  }
  return false;
}

void GPGManipulator::collectFootprints(bool debugMode) {

   for (unsigned int ip=0; ip<m_planes.size(); ip++) {
    for (auto ov : m_planes[ip].overlapping){
      bool inverted = (ov >= overlap_offset) ? true : false;
      for (auto ol : m_planes[ov%overlap_offset].loop_origin) for (unsigned int ie=0; ie<ol.edges.size(); ie++) {
	  int ienext = ie==ol.edges.size()-1 ? 0 : ie+1;
	  int expected =  inverted ? m_edges[ol.edges[ienext]].edge_inverse : ol.edges[ie];
	  int expnext =  inverted ? m_edges[ol.edges[ie]].edge_inverse : ol.edges[ienext];
	  // save information about edge presence and edgeflow
	  bool foundEdge = false; for (auto ee : m_planes[ip].footprint.edges) if (ee==expected) foundEdge = true;
	  if (!foundEdge)    {
	    m_planes[ip].footprint.edges.push_back(expected);
	    // add edgeflow info for (second) endpoint vertex
	    std::pair<int,int> face_flow = inverted ? std::pair<int,int>(m_edges[expected].faces.first, m_edges[expnext].faces.first) :
	      std::pair<int,int>(m_edges[expected].faces.second, m_edges[expnext].faces.second);
	    PL_edgeflow ef( face_flow ); ef.gen_edge_flow = std::pair<int,int>(expected,expnext);
	    addEdgeflowToFootprint(ip, m_edges[expected].endpoints.second, ef); 
	  }
	}
    } // end loop planes
  }

  for (unsigned int ie=0; ie<m_edges.size(); ie++) {
    GeoTrf::Vector3D eInit = m_vertices[m_edges[ie].endpoints.first].pos;
    GeoTrf::Vector3D edge = m_vertices[m_edges[ie].endpoints.second].pos - eInit;
    double en = edge.norm();
    GeoTrf::Vector3D point;
    // collect endpoints and native shared interval
    std::vector<PH_intersection> x_ep; GeoTrf::Vector3D normal;
    PH_intersection entry(m_edges[ie].endpoints.first, 0.); x_ep.push_back(entry);
    PH_intersection exiti(m_edges[ie].endpoints.second, 1.); x_ep.push_back(exiti);  

    // collect all edge-plane intersections, including self-hits
    for (unsigned int ip = 0; ip < m_planes.size() ; ip++) {
      //if (m_edges[ie].index_ph>=0 && m_edges[ie].index_ph == m_planes[ip].index_ph ) continue;
      if (m_edges[ie].index_ph<0) continue;
      std::vector<size_t> pvx = m_planes[ip].vtx_origin;
      for (auto vx : pvx) if ( std::abs(edge.cross(m_vertices[vx].pos - eInit).norm()) > m_tolerance ) {
	  point = m_vertices[vx].pos;  break; 
	}
      normal = m_planes[ip].normal;
      if (std::abs(edge.dot(normal)) > m_tolerance) {  // intersection with plane exists
	double d = edgeFaceIntersection(eInit, edge, point, normal);
	GeoTrf::Vector3D xyz = eInit + edge * d;
	bool inFace = insideFace(ip,xyz,m_tolerance);
	if ( (d > -m_tolerance && d < 1.+m_tolerance) || inFace ) {   // accept if in phA or phB
	  int index = -1;
	  for (auto iv : m_vertices) if ( (xyz - iv.pos).norm()<m_tolerance ) index = iv.index;
	  if (index<0) {
	    index = m_vertices.size();
	    PH_vertex nvx(index,-1,xyz);
	    m_vertices.push_back(nvx);
	  }
	  if (m_edges[ie].index_ph != m_planes[ip].index_ph && inFace && d > -m_tolerance && d < 1.+m_tolerance ) m_vertices[index].shared = true;
	  else if (m_phA->contains(m_vertices[index].pos) && m_phB->contains(m_vertices[index].pos)) m_vertices[index].shared = true;  // TODO find a better way to identify shared vertices
	  if (m_vertices[index].shared && m_vertices[index].category<0 ) m_vertices[index].category=1;  // valid face intersection
	  PH_vlog vl(ie,1,ip,d,edge.dot(normal)/en);
          if (inFace && d > -m_tolerance && d < 1.+m_tolerance ) vl.shared_category = 2;
	  else if (d > -m_tolerance && d < 1.+m_tolerance) vl.shared_category = 1;
	  else if (inFace) vl.shared_category = 0;
	  vl.fp_category =  (m_edges[ie].index_ph != m_planes[ip].index_ph && d > -m_tolerance && d < 1.+m_tolerance) ? 1 : 0;
	  m_vertices[index].addLog(vl);
	  // order along edge
	  bool found = false; for (auto vx : x_ep) if ( vx.index == index ) found = true;
	  if (!found) { 
	    std::vector<PH_intersection>::iterator vIt = x_ep.begin();
	    while ( vIt != x_ep.end()) {
	      if ( (*vIt).dist > d ) break;
	      vIt++;
	    }
	    x_ep.insert(vIt,PH_intersection(index,d));
	  }
	  if ( m_edges[ie].index_ph != m_planes[ip].index_ph && d > -m_tolerance && d < 1.+m_tolerance ) {
	    addVxToFootprint(ip,index,ie);
	  }  
	}
      } else {
	if (m_edges[ie].index_ph != m_planes[ip].index_ph) {
	  if ((m_planes[ip].overlap(m_edges[ie].faces.first,overlap_offset) || m_planes[ip].overlap(m_edges[ie].faces.second,overlap_offset)) &&
	      std::abs((point-eInit).dot(normal)) >= m_tolerance)
	    std::cout <<"ANOMALY: edge from overlap:" <<ie << ":ep" <<m_edges[ie].endpoints.first<<","<<m_edges[ie].endpoints.second
		      <<":faces:"<<m_edges[ie].faces.first<<"," <<m_edges[ie].faces.second <<", should be in plane:" << ip <<":dist:" << std::abs((point-eInit).dot(normal)) <<":tolerance:" << m_tolerance << std::endl;
	  if (std::abs((point-eInit).dot(normal)) < m_tolerance)  addEdgeToFootprint(ip,ie); // edge in plane
	}
      }
    }  // end loop over planes   
    for (auto ix : x_ep) {
      if (ix.index != m_edges[ie].endpoints.first && ix.index != m_edges[ie].endpoints.second)  m_edges[ie].evtx.push_back(ix.index);  // collect intersections along edge
      m_edges[ie].xx.push_back(ix);
    }
  }  // end loop over edges : at the end of this loop, all intersections are found, but need further classification

  // shared intervals
  for (unsigned int ie=0; ie<m_edges.size(); ie++) {
    resolveSharedNative(ie,1-m_edges[ie].index_ph);
  }

  std::cout << "enter processFootprint" << std::endl;

  for (unsigned int ip =0; ip<m_planes.size(); ip++) processFootprint(ip);            // creates new edges
  std::cout << "exit processFootprint" << std::endl;

}

void GPGManipulator::mergeSharedIntervals( bool debugMode ) {

  std::cout << "check inverse:" << std::endl;
  // make sure the inverse line exists
  for (unsigned int ie=0; ie < m_edges.size(); ie++) {
    if (m_edges[ie].index_ph<0) {
      if ( m_edges[ie].edge_inverse < 0 ) {
	for (unsigned int je=0; je < m_edges.size(); je++) if (m_edges[ie].faces.first == m_edges[je].faces.second && m_edges[je].faces.first == m_edges[ie].faces.second )  {
	    m_edges[ie].edge_inverse = je; m_edges[je].edge_inverse = ie; break;
	}
	if ( m_edges[ie].edge_inverse < 0 ) {
	  PH_edge linv = m_edges[ie].symmetrize();
	  m_edges[ie].edge_inverse = m_edges.size();
	  linv.edge_inverse = ie;
	  m_edges.push_back(linv);
	} 
      }
    }
  }

  std::cout << "sanity 0:" << std::endl;
  // sanity check
  for (auto e : m_edges)  for (auto x : e.xx) if ( ((m_vertices[x.index].pos - m_vertices[e.endpoints.first].pos).cross(e.eVec) ).norm()/e.eVec.dot(e.eVec) > m_tolerance )
						std::cout <<"BIG PROBLEM vx not on edge merge 0?" << e.index_ph <<":" << x.index <<":" << x.dist << ":" <<
						  (m_vertices[x.index].pos - m_vertices[e.endpoints.first].pos).dot(e.eVec)/e.eVec.dot(e.eVec)
						   <<":eVec size:" << e.eVec.norm() <<":cross:" <<
						   ((m_vertices[x.index].pos - m_vertices[e.endpoints.first].pos).cross(e.eVec) ).norm()
						     		      << ":origins:" << m_phA->getOrigin() <<":" << m_phB->getOrigin()  << std::endl;


  std::cout << "line intersection:" << std::endl;
  for (unsigned int ie=0; ie < m_edges.size(); ie++) {
    if (m_edges[ie].index_ph<0) collectLineIntersections(ie);
  }

  std::cout << "sanity 1:" << std::endl;
  // sanity check
  for (auto e : m_edges)  for (auto x : e.xx) if ( ((m_vertices[x.index].pos - m_vertices[e.endpoints.first].pos).cross(e.eVec) ).norm()/e.eVec.dot(e.eVec) > m_tolerance )
						std::cout <<"BIG PROBLEM vx not on edge merge 1?" << e.index_ph <<":" << x.index <<":" << x.dist
							  << ":origins:" << m_phA->getOrigin() <<":" << m_phB->getOrigin()  << std::endl;

  std::cout << "merge:" << std::endl;
  
  // merge information
  for (unsigned int ie=0; ie < m_edges.size(); ie++) if (m_edges[ie].index_ph<0) {
      mergeLineSharedInfo(ie);

      if ( debugMode ) {
            std::cout << "line shared overview:" << ie <<":" << m_edges[ie].faces.first << ":" << m_edges[ie].faces.second << std::endl;
	    for (auto ix : m_edges[ie].xx) std::cout << ix.index <<"(0:" <<ix.in[0]<<"," << ix.out[0]<<":1:" << ix.in[1]<<"," << ix.out[1]<<")"; std::cout <<""<<std::endl;
	    std::cout << "int0"; for (auto so : m_edges[ie].intervals_ph0) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
	    std::cout << "int1"; for (auto so : m_edges[ie].intervals_ph1) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
	    std::cout << "shared"; for (auto so : m_edges[ie].intervals_shared) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
      }	    
    }

  std::cout << "sanity 2:" << std::endl;
    // sanity check
  for (auto e : m_edges)  for (auto x : e.xx) if ( ((m_vertices[x.index].pos - m_vertices[e.endpoints.first].pos).cross(e.eVec) ).norm()/e.eVec.dot(e.eVec) > m_tolerance )
						std::cout <<"BIG PROBLEM vx not on edge merge 2?" << e.index_ph <<":" << x.index <<":" << x.dist
							   << ":origins:" << m_phA->getOrigin() <<":" << m_phB->getOrigin() << std::endl;

  std::cout << "final:" << std::endl;
  // 
  for (unsigned int ie=0; ie < m_edges.size(); ie++) {
        
    for (auto s0 : m_edges[ie].intervals_ph0 ) {
      for (auto s1 : m_edges[ie].intervals_ph1 ) if ( s0.first.dist >= s1.first.dist && s0.first.dist <= s1.second.dist ) {
	  bool found = false; for (auto so : m_edges[ie].intervals_shared) if ( std::abs(so.first.dist-s0.first.dist)<m_tolerance ) found=true;
	  if (!found) {
	      if (s0.second.dist <= s1.second.dist) m_edges[ie].intervals_shared.push_back(s0);
	      else if ( s0.first.index!=s1.second.index) m_edges[ie].intervals_shared.push_back(std::pair<PH_intersection,PH_intersection>(s0.first,s1.second));
	  }
	}
    }
    for (auto s1 : m_edges[ie].intervals_ph1 ) {
      for (auto s0 : m_edges[ie].intervals_ph0 ) if ( s1.first.dist >= s0.first.dist && s1.first.dist <= s0.second.dist ) {
	  bool found = false; for (auto so : m_edges[ie].intervals_shared) if ( std::abs(so.first.dist-s1.first.dist)<m_tolerance) found=true;
	  if (!found) {
	    if (s1.second.dist <= s0.second.dist) m_edges[ie].intervals_shared.push_back(s1);
	    else if ( s1.first.index!=s0.second.index) m_edges[ie].intervals_shared.push_back(std::pair<PH_intersection,PH_intersection>(s1.first,s0.second));
	  }
	}
    }

    if (debugMode ) {
      std::cout << "line/edge shared overview:" << ie <<":" << m_edges[ie].faces.first << ":" << m_edges[ie].faces.second << std::endl;
      for (auto ix : m_edges[ie].xx) std::cout << ix.index <<"(0:" <<ix.in[0]<<"," << ix.out[0]<<":1:" << ix.in[1]<<"," << ix.out[1]<<")"; std::cout <<""<<std::endl;
      std::cout << "int0"; for (auto so : m_edges[ie].intervals_ph0) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
      std::cout << "int1"; for (auto so : m_edges[ie].intervals_ph1) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
      std::cout << "shared"; for (auto so : m_edges[ie].intervals_shared) {
	std::cout <<"("<<so.first.index<<"["<<m_vertices[so.first.index].index_ph<<","<<m_vertices[so.first.index].sharedCategory(m_edges[ie].faces.first)<<"],"
		  << so.second.index<<"["<<m_vertices[so.second.index].index_ph<<","<<m_vertices[so.second.index].sharedCategory(m_edges[ie].faces.first)<<"])";	
	if ( m_vertices[so.first.index].index_ph < 0 && m_vertices[so.first.index].sharedCategory(m_edges[ie].faces.first)<2) {
	  std::cout << "glitch in shared category ?" << m_edges[ie].faces.first<<":overlaps:"; for (auto ov : m_planes[m_edges[ie].faces.first].overlapping) std::cout << ov <<","; std::cout <<"" <<std::endl;
	  printVLog(so.first.index);
	}
	if ( m_vertices[so.second.index].index_ph < 0 && m_vertices[so.second.index].sharedCategory(m_edges[ie].faces.first)<2) {
	  std::cout << "glitch in shared category ?" << m_edges[ie].faces.first<<":overlaps:"; for (auto ov : m_planes[m_edges[ie].faces.first].overlapping) std::cout << ov <<","; std::cout <<""<< std::endl;
	  printVLog(so.second.index);
	}
	if (!m_vertices[so.first.index].shared ) std::cout<<"PROBLEM: endpoints of shared interval not shared:" <<  so.first.index << ":" << m_phA->contains(m_vertices[so.first.index].pos)
							    <<":" << m_phB->contains(m_vertices[so.first.index].pos)  << std::endl;
	if (!m_vertices[so.second.index].shared ) std::cout<<"PROBLEM: endpoints of shared interval not shared:" <<  so.second.index << ":" << m_phA->contains(m_vertices[so.second.index].pos)
							    <<":" << m_phB->contains(m_vertices[so.second.index].pos)  << std::endl;
        if ( !m_vertices[so.first.index].shared	|| !m_vertices[so.second.index].shared ) for (auto x : m_edges[ie].xx) printVLog(x.index);		  
      }
      std::cout <<""<<std::endl;
    }      
  }

  // additional checks
  for (unsigned int ie=0; ie < m_edges.size(); ie++) {
    for (auto x : m_edges[ie].xx) if (  (m_vertices[x.index].pos - (m_edges[ie].eInit+m_edges[ie].eVec*x.dist)).norm() > m_tolerance ) {
	std::cout <<"ANOMALY in saved distance:" << x.index <<":"<< (m_vertices[x.index].pos - (m_edges[ie].eInit+m_edges[ie].eVec*x.dist)).norm() << std::endl;
	std::cout << "edge:" << ie << ":ep:" << m_edges[ie].endpoints.first <<":" << m_edges[ie].endpoints.second << std::endl;
	int inv = m_edges[ie].edge_inverse; if (inv>=0) std::cout << "edge inv:" << inv << ":ep:" << m_edges[inv].endpoints.first <<":" << m_edges[inv].endpoints.second << std::endl;
      }
  }

  return;
}

void GPGManipulator::mergeLineSharedInfo( int il) {

   int li = m_edges[il].edge_inverse;

   if (li>=0) {

     //  std::cout << "test eVec inverse lines " << il <<"("<<m_edges[il].faces.first <<"," <<m_edges[il].faces.second <<")"<< ":" << li <<"("<<m_edges[li].faces.first <<"," <<m_edges[li].faces.second<<")" << m_edges[il].eVec.cross(m_edges[li].eVec).norm()<<":"<<m_edges[il].eVec.dot(m_edges[li].eVec)/m_edges[il].eVec.norm()/m_edges[li].eVec.norm()<<std::endl;

     if (m_edges[il].eVec.cross(m_edges[li].eVec).norm()>m_tolerance) {
        std::cout << "BIG PROBLEM inverse lines " << il <<"("<<m_edges[il].faces.first <<"," <<m_edges[il].faces.second <<")"<< ":" << li <<"("<<m_edges[li].faces.first <<"," <<m_edges[li].faces.second<<")"
<< m_edges[il].eVec.cross(m_edges[li].eVec).norm()<<":"<<m_edges[il].eVec.dot(m_edges[li].eVec)/m_edges[il].eVec.norm()/m_edges[li].eVec.norm()<<":ph_ori:" << m_phA->getOrigin() <<"," << m_phB->getOrigin() << std::endl;
          for (auto ov : m_planes[m_edges[il].faces.first].overlapping) std::cout << "overlap:" << ov <<",";for (auto ov : m_planes[m_edges[il].faces.first].self_overlap) std::cout << "self-overlap:" << ov <<",";
          std::cout <<"" << std::endl;
        std::cout << il<<":" << m_edges[il].endpoints.first <<"," << m_edges[il].endpoints.second<<":"; for (auto x : m_edges[il].xx) std::cout << x.index <<"("<<x.dist<<")"; std::cout <<""<<std::endl; 
        std::cout << li<<":" << m_edges[li].endpoints.first <<"," << m_edges[li].endpoints.second<<":"; for (auto x : m_edges[li].xx) std::cout << x.index <<"("<<x.dist<<")"; std::cout <<""<<std::endl; 
     }

     if ( m_edges[li].xx.size() != m_edges[il].xx.size() ) {   // collects missing intersections

       for (auto ix : m_edges[li].xx) {
	 bool found = false;   for (auto jx : m_edges[il].xx) if ( ix.index == jx.index ) found = true;
	 if (!found) { 
	   int hp = -1; for (auto vl : m_vertices[ix.index].vlog) if (vl.edge_index == li ) hp = vl.hit_plane;
	   std::cout << "addVertex2Line 1:" << std::endl; addVertex2Line(ix.index, il,  hp);
	 }
       }
       for (auto ix : m_edges[il].xx) {
	 bool found = false;   for (auto jx : m_edges[li].xx) if ( ix.index == jx.index ) found = true;
	 if (!found) {
	    int hp = -1; for (auto vl : m_vertices[ix.index].vlog) if (vl.edge_index == il ) hp = vl.hit_plane;
	    std::cout << "addVertex2Line 2:"<< std::endl; addVertex2Line(ix.index, li,  hp);
	 }
       }       
     }
     for (auto so : m_edges[li].intervals_ph0) m_edges[il].addSharedInterval(so.second.index, so.first.index,0);
     for (auto so : m_edges[li].intervals_ph1) m_edges[il].addSharedInterval(so.second.index, so.first.index,1);
   } else std::cout <<"MISSING INVERSE LINE for:" << il << std::endl;

 
   for (unsigned int ix=0; ix < m_edges[il].xx.size(); ix++) {
      if (li>=0) {
        for (auto jx : m_edges[li].xx) if ( jx.index == m_edges[il].xx[ix].index ) {
          if (jx.in[0] >=0 )  m_edges[il].xx[ix].out[0] = jx.in[0];
          if (jx.in[1] >=0 )  m_edges[il].xx[ix].out[1] = jx.in[1];
          if (jx.out[0] >=0 )  m_edges[il].xx[ix].in[0] = jx.out[0];
          if (jx.out[1] >=0 )  m_edges[il].xx[ix].in[1] = jx.out[1];
          for (auto vl : m_vertices[jx.index].vlog) {
            if ( vl.edge_index == li  && vl.hit_plane>=0 ) {
              if (vl.orientation > m_tolerance ) m_edges[il].xx[ix].in[m_planes[vl.hit_plane].index_ph] = 1;
              else if (vl.orientation < -m_tolerance ) m_edges[il].xx[ix].out[m_planes[vl.hit_plane].index_ph] = 1;
            }
          }
        }
      }
      for (auto vl : m_vertices[m_edges[il].xx[ix].index].vlog) {
        if ( vl.edge_index == il  && vl.hit_plane>=0 ) {
          if (vl.orientation > m_tolerance ) m_edges[il].xx[ix].out[m_planes[vl.hit_plane].index_ph] = 1;
          else if (vl.orientation < -m_tolerance ) m_edges[il].xx[ix].in[m_planes[vl.hit_plane].index_ph] = 1;
        }
      }
   }

   int in0 =-1; int in1 = -1; int out0 = -1; int out1=-1;
   for (unsigned int ix=0; ix < m_edges[il].xx.size(); ix++) {
     std::vector<bool> inPH{ m_phA->contains( m_vertices[m_edges[il].xx[ix].index].pos), m_phB->contains( m_vertices[m_edges[il].xx[ix].index].pos)};
     
     if (inPH[0] ) {    
       if ( m_edges[il].xx[ix].out[0]>=0 ) {
	 if (in0<0) {}
	 else { out0 = ix; }
       }
       if ( m_edges[il].xx[ix].in[0]>=0 ) {
	 if (in0 < 0) in0 = ix;
	 else if (in0 >=0 && out0 >=0 ) {
	   m_edges[il].addSharedInterval( m_edges[il].xx[in0].index, m_edges[il].xx[out0].index ,0); in0 = ix; out0 = -1;
	 }
       }
     }
     if (inPH[1] ) {  
       if ( m_edges[il].xx[ix].out[1]>=0 ) {
	 if (in1<0) {}
	 else { out1 = ix; } 
       }
       if ( m_edges[il].xx[ix].in[1]>=0 ) {
	 if (in1 < 0) in1 = ix;
	 else if (in1 >=0 && out1 >=0 ) {
	   m_edges[il].addSharedInterval( m_edges[il].xx[in1].index, m_edges[il].xx[out1].index ,1); in1 = ix; out1 = -1;
	 }
       }
     }
   }

   if (in0>=0 && out0 >=0) m_edges[il].addSharedInterval( m_edges[il].xx[in0].index, m_edges[il].xx[out0].index ,0);
   if (in1>=0 && out1 >=0) m_edges[il].addSharedInterval( m_edges[il].xx[in1].index, m_edges[il].xx[out1].index ,1);

   // remove holes which are not ( orientation not reliable : find a better way to do this )
   if ( m_edges[il].intervals_ph0.size() > 1) {
     int out =-1; int in=-1;
      for (unsigned int ix=0; ix < m_edges[il].xx.size(); ix++) {
	if (m_edges[il].xx[ix].out[0]>0) out = ix;
	for (unsigned int jx=ix+1; jx < m_edges[il].xx.size(); jx++) {
	  if (m_edges[il].xx[jx].in[0]>0) {  in = jx;
	    if ( out>=0 && m_phA->contains( 0.5*(m_vertices[m_edges[il].xx[out].index].pos + m_vertices[m_edges[il].xx[in].index].pos) )  )
	      m_edges[il].addSharedInterval( m_edges[il].xx[out].index, m_edges[il].xx[in].index, 0);
	    out = -1; in = -1; break;
	  }
	}	
      }
   }
   if ( m_edges[il].intervals_ph1.size() > 1) {
     int out =-1; int in=-1;
      for (unsigned int ix=0; ix < m_edges[il].xx.size(); ix++) {
	if (m_edges[il].xx[ix].out[1]>0) out = ix;
	for (unsigned int jx=ix+1; jx < m_edges[il].xx.size(); jx++) {
	  if (m_edges[il].xx[jx].in[1]>0) {  in = jx;
	    if ( out>=0 && m_phB->contains( 0.5*(m_vertices[m_edges[il].xx[out].index].pos + m_vertices[m_edges[il].xx[in].index].pos) )  )
	      m_edges[il].addSharedInterval( m_edges[il].xx[out].index, m_edges[il].xx[in].index, 1);
	    out = -1; in = -1; break;
	  }
	}	
      }
   }
}

void GPGManipulator::addVxToFootprint(int iplane, int ivertex, int iedge) {

  // add FP vertex;  save face flow information  

  int foundVx = -1; for (unsigned int iv = 0; iv < m_planes[iplane].footprint.fp_vtx.size(); iv++)  if ( m_planes[iplane].footprint.fp_vtx[iv].index == ivertex) foundVx = iv;
  if ( foundVx < 0 ) {
    PHF_vertex nv(ivertex); m_planes[iplane].footprint.fp_vtx.push_back(nv);
    foundVx = m_planes[iplane].footprint.fp_vtx.size()-1;
  }
  
  if ( insideFace(m_edges[iedge].faces.first, m_vertices[ivertex].pos) && insideFace(m_edges[iedge].faces.second, m_vertices[ivertex].pos) )
    m_planes[iplane].footprint.fp_vtx[foundVx].addFaceflow( m_edges[iedge].eVec.dot(m_planes[iplane].normal) > 0 ? m_edges[iedge].faces : m_edges[m_edges[iedge].edge_inverse].faces );

}

void GPGManipulator::addEdgeflowToFootprint(int iplane, int ivertex, PL_edgeflow ef) {

  // add FP vertex;  save face flow information  

  int foundVx = -1; for (unsigned int iv = 0; iv < m_planes[iplane].footprint.fp_vtx.size(); iv++)  if ( m_planes[iplane].footprint.fp_vtx[iv].index == ivertex) foundVx = iv;
  if ( foundVx < 0 ) {
    PHF_vertex nv(ivertex); m_planes[iplane].footprint.fp_vtx.push_back(nv);
    foundVx = m_planes[iplane].footprint.fp_vtx.size()-1;
  }

  // this method is to be called early on - there should be no duplicates : just collect the information
  m_planes[iplane].footprint.fp_vtx[foundVx].edgeflow.push_back(ef);

}

void GPGManipulator::addEdgeToFootprint(int iplane, int iedge) {

  m_edges[iedge].inPlane.push_back(iplane);

  // resolve orientation
  int ieres = -1;

  // retrieve expected edges from the buffer ( leave open the possibility to collect the inverse edge, too
  for (auto ie : m_planes[iplane].footprint.edges)  if (ie == iedge ) ieres = ie;
  
  if (ieres<0)  for (auto vl : m_vertices[m_edges[iedge].endpoints.first].vlog )
    if ( m_edges[vl.edge_index].index_ph != m_planes[iplane].index_ph && (vl.hit_plane == iplane || m_planes[vl.hit_plane].overlap(iplane,overlap_offset))) {
      std::pair<int,int> face_flow =  m_edges[vl.edge_index].faces;
      if (m_edges[vl.edge_index].eVec.dot(m_planes[iplane].normal)<-m_tolerance) face_flow =  m_edges[m_edges[vl.edge_index].edge_inverse].faces;
      
      if (face_flow.second == m_edges[iedge].faces.second || face_flow.second == m_edges[iedge].faces.first) ieres = iedge;
      else if (face_flow.first == m_edges[iedge].faces.first || face_flow.first == m_edges[iedge].faces.second) ieres = m_edges[iedge].edge_inverse;
      
    }

  if (ieres<0) for (auto vl : m_vertices[m_edges[iedge].endpoints.second].vlog )
    if ( m_edges[vl.edge_index].index_ph != m_planes[iplane].index_ph && (vl.hit_plane == iplane || m_planes[vl.hit_plane].overlap(iplane,overlap_offset))) {
      std::pair<int,int> face_flow =  m_edges[vl.edge_index].faces;
      if (m_edges[vl.edge_index].eVec.dot(m_planes[iplane].normal)<-m_tolerance) face_flow =  m_edges[m_edges[vl.edge_index].edge_inverse].faces;
      
      if (face_flow.first == m_edges[iedge].faces.first || face_flow.first == m_edges[iedge].faces.second) ieres = iedge;
      else if (face_flow.second == m_edges[iedge].faces.first || face_flow.second == m_edges[iedge].faces.second) ieres = m_edges[iedge].edge_inverse;
    }

 
  if (ieres<0) {

    int foundVx1 = -1; for (unsigned int iv = 0; iv < m_planes[iplane].footprint.fp_vtx.size(); iv++)  if ( m_planes[iplane].footprint.fp_vtx[iv].index == m_edges[iedge].endpoints.first) foundVx1 = iv;
    if ( foundVx1 < 0 ) { PHF_vertex nv(m_edges[iedge].endpoints.first);
      m_planes[iplane].footprint.fp_vtx.push_back(nv); }
    int foundVx2 = -1; for (unsigned int iv = 0; iv < m_planes[iplane].footprint.fp_vtx.size(); iv++)  if ( m_planes[iplane].footprint.fp_vtx[iv].index == m_edges[iedge].endpoints.second) foundVx2 = iv;
    if ( foundVx2 < 0 ) { PHF_vertex nv(m_edges[iedge].endpoints.second);
      m_planes[iplane].footprint.fp_vtx.push_back(nv); }
    m_planes[iplane].footprint.non_oriented_edges.push_back(iedge);
    return;
  }
  
  int foundVx1 = -1; for (unsigned int iv = 0; iv < m_planes[iplane].footprint.fp_vtx.size(); iv++)  if ( m_planes[iplane].footprint.fp_vtx[iv].index == m_edges[ieres].endpoints.first) foundVx1 = iv;
  if ( foundVx1 < 0 ) {
    PHF_vertex nv(m_edges[ieres].endpoints.first); nv.adj_edges.push_back(ieres);
    m_planes[iplane].footprint.fp_vtx.push_back(nv);
  } else { bool foundEdge = false; for (auto ae : m_planes[iplane].footprint.fp_vtx[foundVx1].adj_edges) if (ae == ieres) foundEdge=true;
    if (!foundEdge) m_planes[iplane].footprint.fp_vtx[foundVx1].adj_edges.push_back(ieres); //std::cout << ":number adj edg:" << m_planes[iplane].footprint.fp_vtx[foundVx1].adj_edges.size() << std::endl;
  }
  
  int foundVx2 = -1; for (unsigned int iv = 0; iv < m_planes[iplane].footprint.fp_vtx.size(); iv++)  if ( m_planes[iplane].footprint.fp_vtx[iv].index == m_edges[ieres].endpoints.second) foundVx2 = iv;
  if ( foundVx2 < 0 ) {
    PHF_vertex nv(m_edges[ieres].endpoints.second); nv.adj_edges.push_back(ieres);
    m_planes[iplane].footprint.fp_vtx.push_back(nv);
  } else { bool foundEdge = false; for (auto ae : m_planes[iplane].footprint.fp_vtx[foundVx2].adj_edges) if (ae == ieres) foundEdge=true;
    if (!foundEdge) m_planes[iplane].footprint.fp_vtx[foundVx2].adj_edges.push_back(ieres);
  }

}

void GPGManipulator::processFootprint(int ip, bool debugMode ) {

  std::vector<std::pair<size_t, std::vector<size_t> > > lines;

  std::vector<int> duplicated_planes;
  for (auto ov : m_planes[ip].overlapping){
     if (ov < overlap_offset && m_planes[ov].self_overlap.size()>0) for (auto so :  m_planes[ov].self_overlap) duplicated_planes.push_back(so); 
  }

  if (duplicated_planes.size()) {  // prune connections 
     for (auto so : duplicated_planes) {
       // create duplicated loop
       std::vector<int> dupl_edges; for (auto exp : m_planes[ip].footprint.edges) if (so == m_edges[exp].faces.second ) {
	   dupl_edges.push_back(exp);
	   for (unsigned int iv = 0; iv < m_planes[ip].footprint.fp_vtx.size(); iv++) {
	     if ( m_planes[ip].footprint.fp_vtx[iv].index == m_edges[exp].endpoints.first )  m_planes[ip].footprint.fp_vtx[iv].duplicate = true;
	     }
	 }
     }
  } 

  if (!m_planes[ip].footprint.fp_vtx.size()) return;

  // cross check

  for (unsigned int iv =0; iv<m_planes[ip].footprint.fp_vtx.size(); iv++) {  PHF_vertex vf = m_planes[ip].footprint.fp_vtx[iv];
    if (!vf.edgeflow.size() && m_vertices[vf.index].duplicated>=0) m_planes[ip].footprint.fp_vtx[iv].duplicate = true;        // TODO resolve properly into duplicated loop ?
    if (vf.duplicate) continue;
    int in = -1; int out = -1;
    if (!vf.edgeflow.size() && vf.adj_edges.size()==2) for (auto ae : vf.adj_edges) {
	int adj_face = (m_edges[ae].faces.first == ip || m_planes[ip].overlap(m_edges[ae].faces.first,overlap_offset)) ? m_edges[ae].faces.second : m_edges[ae].faces.first;
	if (m_edges[ae].endpoints.first == vf.index) out = adj_face;
	else in = adj_face;   
      }
    if (in>=0 && out>=0) m_planes[ip].footprint.fp_vtx[iv].edgeflow.push_back(std::pair<int,int>(in,out) );
  }

  if ( debugMode ) {
    std::cout << "footprint info plane:"<< ip <<":edges:"<<std::endl;
    for (auto ie : m_planes[ip].footprint.fp_edges) std::cout <<"(ph,ep:"<< m_edges[ie.generating_edge].index_ph <<":"<< ie.endpoints.first <<"," << ie.endpoints.second
	    <<":faces:"<<m_edges[ie.generating_edge].faces.first <<"," << m_edges[ie.generating_edge].faces.second<<":hit planes:"
	    << m_vertices[ie.endpoints.first].hit_plane(m_edges[ie.generating_edge].edge_inverse)<<"," <<
	       m_vertices[ie.endpoints.second].hit_plane(ie.generating_edge) <<")"<< std::endl; 
    std::cout << ":vertices:"<<std::endl;
    for (auto ix : m_planes[ip].footprint.fp_vtx) {
      std::cout << ix.index<<":category:"<<m_vertices[ix.index].category<<":id_ph:"<<m_vertices[ix.index].index_ph<< ":duplicate:"<< m_vertices[ix.index].duplicated <<":face flow size:" << ix.edgeflow.size() ;
      std::cout << "edgeflow saved:"; for (auto sf : ix.edgeflow) if (sf.active) std::cout<<"("<< sf.adj_face_flow.first <<"," << sf.adj_face_flow.second<<":in:"<< sf.incoming
		<<":out:"<<sf.outgoing<<")"; std::cout <<"" << std::endl; 

      std::cout <<":adjacent edges:"<< ix.adj_edges.size() <<":"; for (auto ae : ix.adj_edges) std::cout << ae <<","; 
      std::cout <<"" << std::endl; 
    }
  }

  // process adjacent edges
  std::vector<int> edgesInPlane;
  for (auto ix : m_planes[ip].footprint.fp_vtx) {
    if (ix.duplicate) continue;
    for ( auto ie : ix.adj_edges ) { bool foundEdge = false; for (auto ea : edgesInPlane) if (ea == ie) foundEdge=true; if (!foundEdge && ie>=0) edgesInPlane.push_back(ie); }
  }
  //
  for (auto ie : edgesInPlane ) {
    int top_plane = -1; int adj_plane = m_edges[ie].faces.second;
    if (m_planes[ip].overlap(m_edges[ie].faces.first,overlap_offset)) {top_plane = m_edges[ie].faces.first; adj_plane=m_edges[ie].faces.second; }
    if (m_planes[ip].overlap(m_edges[ie].faces.second, overlap_offset)) {top_plane = m_edges[ie].faces.second; adj_plane=m_edges[ie].faces.first; }
    //for (auto ov : m_planes[ip].overlapping) if (ov == overlap_offset+m_edges[ie].faces.second) { top_plane = m_edges[ie].faces.second; adj_plane = m_edges[ie].faces.first; }
    // edges have not been assigned yet because theere is a possibility they need to be split into subsections
    // the logic goes like : i) find all FP vertices with generating edge assigned
    //                       ii) create one or multiple PHF_edges
    //                       iii) match with existing face flow information
    std::vector<PHF_vertex> vxOnEdge;  // vertices on edge
    for (unsigned int iv=0; iv<m_planes[ip].footprint.fp_vtx.size(); iv++) for ( auto av : m_planes[ip].footprint.fp_vtx[iv].adj_edges) if ( av == ie ) {
	  // desactive face flow associated with the top plane
	  for ( unsigned int ff=0; ff< m_planes[ip].footprint.fp_vtx[iv].edgeflow.size(); ff++)
	    if (m_planes[ip].footprint.fp_vtx[iv].edgeflow[ff].adj_face_flow.first ==  top_plane || m_planes[ip].footprint.fp_vtx[iv].edgeflow[ff].adj_face_flow.second == top_plane ) {
	      m_planes[ip].footprint.fp_vtx[iv].edgeflow[ff].active = false;
	    }
	  // order PHF vtx along edge
	  std::vector<PHF_vertex>::iterator vIt = vxOnEdge.begin(); double d = distanceAlongEdge(m_vertices[m_planes[ip].footprint.fp_vtx[iv].index],ie); 
	  while (vIt != vxOnEdge.end() && distanceAlongEdge(m_vertices[(*vIt).index],ie) < d) vIt++;    
	  vxOnEdge.insert(vIt,m_planes[ip].footprint.fp_vtx[iv]);
	}   // end (i)
    for (unsigned int iph = 0; iph < vxOnEdge.size()-1; iph++) {
      PHF_edge phf_edge(std::pair<int,int>( vxOnEdge[iph].index,  vxOnEdge[iph+1].index) ,ie);
      for (unsigned int iv = 0; iv < m_planes[ip].footprint.fp_vtx.size(); iv++) {
	if (phf_edge.endpoints.second == m_planes[ip].footprint.fp_vtx[iv].index) {
	  for ( unsigned int ff=0; ff< m_planes[ip].footprint.fp_vtx[iv].edgeflow.size(); ff++) if (m_planes[ip].footprint.fp_vtx[iv].edgeflow[ff].active) {
	      if (m_planes[ip].footprint.fp_vtx[iv].edgeflow[ff].adj_face_flow.first == adj_plane)
		m_planes[ip].footprint.fp_vtx[iv].edgeflow[ff].incoming = m_planes[ip].footprint.fp_edges.size();
	    }
	  
	}
        if (phf_edge.endpoints.first == m_planes[ip].footprint.fp_vtx[iv].index) { 
	  for ( unsigned int ff=0; ff< m_planes[ip].footprint.fp_vtx[iv].edgeflow.size(); ff++) if (m_planes[ip].footprint.fp_vtx[iv].edgeflow[ff].active) {
	      if (m_planes[ip].footprint.fp_vtx[iv].edgeflow[ff].adj_face_flow.second == adj_plane)
		m_planes[ip].footprint.fp_vtx[iv].edgeflow[ff].outgoing = m_planes[ip].footprint.fp_edges.size();
	    }
	}
      }
      m_planes[ip].footprint.fp_edges.push_back(phf_edge);
    } // end (ii)+(iii)
    
  }

  if ( debugMode ) {
    std::cout << "edges done:" << m_planes[ip].footprint.fp_edges.size() <<", now lines" << std::endl;
    for (unsigned int iphf = 0; iphf<m_planes[ip].footprint.fp_vtx.size(); iphf++) 
      for (unsigned int ef=0; ef<m_planes[ip].footprint.fp_vtx[iphf].edgeflow.size(); ef++) 
	std::cout << "PHF edgeflow overview after edges:vx:" << m_planes[ip].footprint.fp_vtx[iphf].index
		  <<":face flow:" << m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].adj_face_flow.first
		  <<"," << m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].adj_face_flow.second
		  <<":gen edge flow:" << m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].gen_edge_flow.first<<","<<
	  m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].gen_edge_flow.second <<":incoming:" << m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].incoming
		  <<":outgoing:" <<   m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].outgoing<< std::endl;
  }

  // prepare lines
  for (unsigned int jp=0; jp<m_planes.size(); jp++) {
    if (m_planes[jp].index_ph == m_planes[ip].index_ph) continue;
    bool overlap = false; for (auto ov : m_planes[ip].overlapping) if ( jp == ov%overlap_offset ) overlap = true;
    if (overlap) continue;   
   
    std::vector<PHF_vertex> vxOnLine;  // vertices on ip-jp line, inside jp only, and not already assigned to an edge 
    std::vector<PHF_vertex> vxOnLineOnEdge;  // vertices on ip-jp line, inside jp only, assigned to an edge
    // logic of algorithm : plane intersection if at least 2 vertices
    //                      line fully overlapping with FP edges created but not used in footprint construction ( duplicate )
    //                      line orientation resolved 
    //                      multiple vertices generate multiple (oriented) PHF edges
    //                      match with pre-established face flow
    for (auto iv : m_planes[ip].footprint.fp_vtx) {
      if (iv.duplicate) continue;
      if (filterVLog(m_vertices[iv.index],jp) && !insideFace(jp,m_vertices[iv.index].pos)) {
	bool selfOverlap = true; for (auto so : m_planes[jp].self_overlap) if ( insideFace(so,m_vertices[iv.index].pos) ) selfOverlap = true;
	if (!selfOverlap) std::cout << "vertex:" << iv.index <<" outside face & self_overlaps:" << jp << std::endl;
	if (!selfOverlap) continue;
      }
      if (filterVLog(m_vertices[iv.index],jp)) {
	int onEdge = false; for ( auto av : iv.adj_edges) if (av>=0 && jp==m_edges[av].faces.first || jp==m_edges[av].faces.second ) onEdge = true;
	if (onEdge) vxOnLineOnEdge.push_back(iv);
	vxOnLine.push_back(iv);
      }
    }

    for (auto so : m_planes[ip].self_overlap) {
      for (auto iv : m_planes[so].footprint.fp_vtx) {
	if (iv.duplicate) continue;
	if (filterVLog(m_vertices[iv.index],jp) && !insideFace(jp,m_vertices[iv.index].pos)) std::cout << "vertex:" << iv.index <<" outside face:" << jp << std::endl;
	if (filterVLog(m_vertices[iv.index],jp) && insideFace(jp,m_vertices[iv.index].pos)) {
	  int onEdge = false; for ( auto av : iv.adj_edges) if (av>=0 && jp==m_edges[av].faces.first || jp==m_edges[av].faces.second ) onEdge = true;
	  if (onEdge) { bool found = false; for (auto vle : vxOnLineOnEdge) if (vle.index==iv.index) found = true; if (!found) vxOnLineOnEdge.push_back(iv); }
	  bool found = false; for (auto vle : vxOnLine) if (vle.index==iv.index) found = true; if (!found) vxOnLine.push_back(iv); 
	}
      }
    }

    if (vxOnLine.size()>1) {    
      if (debugMode) std::cout << "filtered vertices:"<<vxOnLine.size()<<":adj:"<<jp<<std::endl;
      for (unsigned int jv=0; jv<vxOnLine.size(); jv++) {
	if (vxOnLine[jv].index > m_vertices.size() ) std::cout << "PROBLEM in footprint line, index out of range:"<<  vxOnLine[jv].index << std::endl;
        if (debugMode ) { for (auto ef : vxOnLine[jv].edgeflow) if (ef.active) std::cout <<"(ff:"<<ef.adj_face_flow.first<<"," << ef.adj_face_flow.second<<")"; std::cout <<""<< std::endl; }
	if (!vxOnLine[jv].edgeflow.size()) {
          if ( debugMode ) {
            std::cout << "absence of face flow info:revisit vlog:" << std::endl;
	    printVLog(vxOnLine[jv].index);
          }
	  for (unsigned int iv =0; iv<m_planes[ip].footprint.fp_vtx.size(); iv++) if (m_planes[ip].footprint.fp_vtx[iv].index == vxOnLine[jv].index) {
	      for (auto vl : m_vertices[vxOnLine[jv].index].vlog)
                  if (vl.hit_plane == ip && m_edges[vl.edge_index].index_ph!= m_planes[ip].index_ph && m_edges[vl.edge_index].eVec.dot(m_planes[ip].normal)> m_tolerance)
							  m_planes[ip].footprint.fp_vtx[iv].edgeflow.push_back(PL_edgeflow(m_edges[vl.edge_index].faces) );
	      vxOnLine[jv] = m_planes[ip].footprint.fp_vtx[iv];
	    }
	}
      }
      if (debugMode) std::cout << "making line:" << ip <<"," << jp << ":" << vxOnLine.size() << std::endl;
      // define line using footprint vertices: face flow defines orientation
      makeLinePHF(ip,jp,vxOnLine);

      if (vxOnLine.size()==2 && vxOnLineOnEdge.size()==2) continue;
      // 
      for (unsigned int iph = 0; iph < vxOnLine.size()-1; iph++) {
        PHF_edge phf_edge(std::pair<int,int>( vxOnLine[iph].index,  vxOnLine[iph+1].index), m_edges.size()-1);
        bool foundPHE = false; for (auto fpe : m_planes[ip].footprint.fp_edges) if (phf_edge.endpoints.first == fpe.endpoints.first && phf_edge.endpoints.second == fpe.endpoints.second) foundPHE=true;
        if (!foundPHE) {
           PH_intersection xin(-1,0.); PH_intersection xout(-1,0.);
           for (unsigned int jv = 0; jv < m_planes[ip].footprint.fp_vtx.size(); jv++) {
	      if (phf_edge.endpoints.second == m_planes[ip].footprint.fp_vtx[jv].index) {
	        for ( unsigned int ff=0; ff< m_planes[ip].footprint.fp_vtx[jv].edgeflow.size(); ff++) if (m_planes[ip].footprint.fp_vtx[jv].edgeflow[ff].active) {
		    if (m_planes[ip].footprint.fp_vtx[jv].edgeflow[ff].adj_face_flow.first == jp ) {
		      m_planes[ip].footprint.fp_vtx[jv].edgeflow[ff].incoming = m_planes[ip].footprint.fp_edges.size(); xout = m_edges.back().xx[iph+1];
                   }
	        }
	      }  
              if (phf_edge.endpoints.first == m_planes[ip].footprint.fp_vtx[jv].index) { 
	        for ( unsigned int ff=0; ff< m_planes[ip].footprint.fp_vtx[jv].edgeflow.size(); ff++) if (m_planes[ip].footprint.fp_vtx[jv].edgeflow[ff].active) {
		    if (m_planes[ip].footprint.fp_vtx[jv].edgeflow[ff].adj_face_flow.second == jp ) {
		      m_planes[ip].footprint.fp_vtx[jv].edgeflow[ff].outgoing = m_planes[ip].footprint.fp_edges.size(); xin = m_edges.back().xx[iph];
                   }
		}
	      }
           }
	   m_planes[ip].footprint.fp_edges.push_back(phf_edge);
        } // end new PHF_edge
      }  // end loop over vxOnLine
    }  // at least 2 vertices
  }  // loop over planes

  // complete edge association & eliminate incomplete 
  for (unsigned int iphf = 0; iphf<m_planes[ip].footprint.fp_vtx.size(); iphf++) {
    if ( m_planes[ip].footprint.fp_vtx[iphf].duplicate ) continue;
    // few very specific cases : self-overlapping with dummy hit
    if ( m_planes[ip].footprint.fp_vtx[iphf].edgeflow.size()==2 && m_planes[ip].footprint.fp_vtx[iphf].edgeflow[0].adj_face_flow.first ==  m_planes[ip].footprint.fp_vtx[iphf].edgeflow[1].adj_face_flow.second
	 && !insideFace(m_planes[ip].footprint.fp_vtx[iphf].edgeflow[0].adj_face_flow.first, m_vertices[m_planes[ip].footprint.fp_vtx[iphf].index].pos) ) {
	   m_planes[ip].footprint.fp_vtx[iphf].edgeflow[0].adj_face_flow.first =  m_planes[ip].footprint.fp_vtx[iphf].edgeflow[1].adj_face_flow.first;
	   m_planes[ip].footprint.fp_vtx[iphf].edgeflow[0].incoming = m_planes[ip].footprint.fp_vtx[iphf].edgeflow[1].incoming;
	   m_planes[ip].footprint.fp_vtx[iphf].edgeflow[1].active = false;	   
	 }
    if ( m_planes[ip].footprint.fp_vtx[iphf].edgeflow.size()==2 && m_planes[ip].footprint.fp_vtx[iphf].edgeflow[1].adj_face_flow.first ==  m_planes[ip].footprint.fp_vtx[iphf].edgeflow[0].adj_face_flow.second
	 && !insideFace(m_planes[ip].footprint.fp_vtx[iphf].edgeflow[1].adj_face_flow.first, m_vertices[m_planes[ip].footprint.fp_vtx[iphf].index].pos) ) {
	   m_planes[ip].footprint.fp_vtx[iphf].edgeflow[1].adj_face_flow.first =  m_planes[ip].footprint.fp_vtx[iphf].edgeflow[0].adj_face_flow.first;
	   m_planes[ip].footprint.fp_vtx[iphf].edgeflow[1].incoming = m_planes[ip].footprint.fp_vtx[iphf].edgeflow[0].incoming;
	   m_planes[ip].footprint.fp_vtx[iphf].edgeflow[0].active = false;	   
	 }
    for (unsigned int ef=0; ef<m_planes[ip].footprint.fp_vtx[iphf].edgeflow.size(); ef++) {
      if (m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].incoming<0 || m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].outgoing<0 )
	for (unsigned int fpe=0; fpe< m_planes[ip].footprint.fp_edges.size(); fpe++) {
	  if (m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].incoming<0 &&  m_planes[ip].footprint.fp_edges[fpe].endpoints.second == m_planes[ip].footprint.fp_vtx[iphf].index
	      && m_edges[m_planes[ip].footprint.fp_edges[fpe].generating_edge].faces.second == m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].adj_face_flow.first )
	    m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].incoming = fpe;
	  if (m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].outgoing<0 && m_planes[ip].footprint.fp_edges[fpe].endpoints.first == m_planes[ip].footprint.fp_vtx[iphf].index
	      && m_edges[m_planes[ip].footprint.fp_edges[fpe].generating_edge].faces.second == m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].adj_face_flow.second )
	    m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].outgoing = fpe;
	}
      if (m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].incoming<0 || m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].outgoing<0 )
	m_planes[ip].footprint.fp_vtx[iphf].edgeflow[ef].active = false;
    }
  }

  if ( debugMode ) {
    std::cout << "fp vx, edges:" << m_planes[ip].footprint.fp_vtx.size() << ":" << m_planes[ip].footprint.fp_edges.size() << std::endl;
    for (unsigned int  ie=0; ie<m_planes[ip].footprint.fp_edges.size(); ie++) std::cout <<"fp edge:" << ie << ":"<< m_planes[ip].footprint.fp_edges[ie].endpoints.first
										       <<","<< m_planes[ip].footprint.fp_edges[ie].endpoints.second
										      <<":gen edge faces:" << m_edges[m_planes[ip].footprint.fp_edges[ie].generating_edge].faces.first <<
									      "(ori" << m_planes[m_edges[m_planes[ip].footprint.fp_edges[ie].generating_edge].faces.first].index_ph <<")"
									      "," << m_edges[m_planes[ip].footprint.fp_edges[ie].generating_edge].faces.second <<
									       "(ori" << m_planes[m_edges[m_planes[ip].footprint.fp_edges[ie].generating_edge].faces.second].index_ph <<")"
										      <<std::endl;
  }

  for (unsigned int iv=0; iv<m_planes[ip].footprint.fp_vtx.size(); iv++ ) {      // loop over incomplete assignement
    if ( m_planes[ip].footprint.fp_vtx[iv].duplicate ) continue;
    if ( debugMode) {
      std::cout << "PHF vertex:" << m_planes[ip].footprint.fp_vtx[iv].index <<":adj.edges:";
      for ( auto ae : m_planes[ip].footprint.fp_vtx[iv].adj_edges) std::cout << ae <<","; std::cout <<""<<std::endl;
    }

    for (unsigned int jf=0; jf<m_planes[ip].footprint.fp_vtx[iv].edgeflow.size(); jf++)
      { if (!m_planes[ip].footprint.fp_vtx[iv].edgeflow[jf].active) continue; PL_edgeflow ef = m_planes[ip].footprint.fp_vtx[iv].edgeflow[jf];
	if (debugMode) {std::cout <<"(" << ef.adj_face_flow.first <<"," << ef.adj_face_flow.second<<":in:" << ef.incoming <<":out:" << ef.outgoing <<")"; std::cout <<""<< std::endl; }
      if (ef.incoming<0 && ef.outgoing>=0 )  {
	for (unsigned int gf=0; gf<m_planes[ip].footprint.fp_vtx[iv].edgeflow.size(); gf++) { if (gf==jf) continue; if (!m_planes[ip].footprint.fp_vtx[iv].edgeflow[gf].active) continue;
	  PL_edgeflow ff = m_planes[ip].footprint.fp_vtx[iv].edgeflow[gf];
	  if ( ff.incoming>=0 && ff.outgoing<0 && m_planes[ef.adj_face_flow.second].selfOverlap(ff.adj_face_flow.first) ) {
	    m_planes[ip].footprint.fp_vtx[iv].edgeflow[jf].incoming = ff.incoming; m_planes[ip].footprint.fp_vtx[iv].edgeflow[gf].outgoing = ef.outgoing;
	  }
	}
	if (debugMode) std::cout <<"->(merged:" <<":in:" << m_planes[ip].footprint.fp_vtx[iv].edgeflow[jf].incoming <<":out:" <<m_planes[ip].footprint.fp_vtx[iv].edgeflow[jf].outgoing <<")"; 
      }
    }
  }

  // footprint
  // find vertex with active connection ( and no ambiguity if possible )
  int vertex = -1;       // index in fp_vtx array
  for (unsigned int vx=0; vx<m_planes[ip].footprint.fp_vtx.size(); vx++) {
    if ( m_planes[ip].footprint.fp_vtx[vx].duplicate ) continue;
    for ( auto ef : m_planes[ip].footprint.fp_vtx[vx].edgeflow ) if (ef.active) vertex = vx;
    if (vertex>=0 && m_planes[ip].footprint.fp_vtx[vx].edgeflow.size()<2) break;
  }
  
  PH_loop fpn; int first_edge = -1;

  if ( m_planes[ip].footprint.fp_vtx.size() == 2) {

    fpn.vertices.push_back(0); fpn.vertices.push_back(1);
    // TODO finalize fp_edges;
    m_planes[ip].footprint.loops.push_back(fpn);
    return;
  }

  while ( vertex>=0 ) {    // footprint not complete 
    fpn.vertices.push_back(vertex);  // latest vertex ~ next edge/line outgoing
    // next edge
    int next_edge = -1;
    for (auto ff : m_planes[ip].footprint.fp_vtx[vertex].edgeflow) {
      if (!ff.active) continue;
      if (!fpn.edges.size()) { next_edge = ff.outgoing; first_edge = ff.incoming;
      } else if ( ff.incoming == fpn.edges.back() ) next_edge = ff.outgoing; 
      if (next_edge>=0) for (unsigned int iv = 0; iv<m_planes[ip].footprint.fp_vtx.size(); iv++)
	  if (m_planes[ip].footprint.fp_vtx[iv].index == m_planes[ip].footprint.fp_edges[next_edge].endpoints.second) vertex = iv;
    }
    if (next_edge<0) break;
    fpn.edges.push_back(next_edge);
    if (fpn.edges.size() &&  m_planes[ip].footprint.fp_vtx.size()==2) {   // single line/edge loop
      m_planes[ip].footprint.loops.push_back(fpn); vertex = -1;  // this is just to prevent warning message
      break;
    }
    if ( vertex == fpn.vertices.front() && fpn.edges.back()==first_edge ) {
      m_planes[ip].footprint.loops.push_back(fpn);
      fpn = PH_loop(); vertex=-1;
      // find unused vertex
      for (unsigned int vx=0; vx<m_planes[ip].footprint.fp_vtx.size(); vx++) { if (m_planes[ip].footprint.fp_vtx[vx].duplicate) continue;
	bool foundVx = false;
	for (auto loop :  m_planes[ip].footprint.loops ) for ( auto vv : loop.vertices ) if (vv==vx) { foundVx=true; break; }
	if (!foundVx) { vertex = vx; break; }
      }
    }    
    if (fpn.vertices.size() > 2*m_planes[ip].footprint.fp_vtx.size()) {
      std::cout << " PROBLEM : runaway footprint:"; for (auto iv : fpn.vertices) std::cout << m_planes[ip].footprint.fp_vtx[iv].index<<","; std::cout <<""<< std::endl; 
      break;
    }
  }

  if (vertex>=0)  std::cout << " PROBLEM : unclosed footprint?"<< ip <<":"<< fpn.vertices.size() <<":" << fpn.edges.size() <<":origin:" << m_phA->getOrigin() <<"," << m_phB->getOrigin()<<":volumes initial:" <<
		    m_phA->volume()<<":" << m_phB->volume()<< std::endl; 
  
  return;

}

void GPGManipulator::addVertex2Line(int iv, int il, int hitPlane) {

  double orientation = 0; double dist;
  if (hitPlane>=0) {
    orientation = m_edges[il].eVec.dot(m_planes[hitPlane].normal)/m_edges[il].eVec.norm();
  }
  
  bool foundOnEdge = false; for (auto index : m_edges[il].evtx) if ( iv == index ) foundOnEdge = true;
  if ( iv == m_edges[il].endpoints.first || iv == m_edges[il].endpoints.second ) foundOnEdge = true;
  bool foundXX = false;  for (unsigned int ix=0; ix<m_edges[il].xx.size(); ix++) if (iv == m_edges[il].xx[ix].index) {
      foundXX = true; dist = m_edges[il].xx[ix].dist;
      if (!foundOnEdge) {
	std::cout << "MISSING evtx point?" <<iv<<":on line:" <<il <<":" << m_edges[il].xx.size() <<":"<< m_edges[il].evtx.size() << std::endl;
      }
      if (orientation > m_tolerance)  m_edges[il].xx[ix].out[m_planes[hitPlane].index_ph] = 1;
      else if  (orientation < -m_tolerance)  m_edges[il].xx[ix].in[m_planes[hitPlane].index_ph] = 1;
      PH_vlog vl(il,1,hitPlane,dist,orientation);
      vl.shared_category = (inFace( m_edges[il].faces.first, iv) && inFace( m_edges[il].faces.second, iv)) ? 2 : 0;
      m_vertices[iv].addLog(vl);
      
      if (  (m_vertices[iv].pos - (m_edges[il].eInit + m_edges[il].eVec*dist)).norm() > m_tolerance ) {
	std::cout <<"ANOMALY in saved distance on line in addVx found:" << m_edges[il].xx[ix].index <<":"<< (m_vertices[iv].pos - (m_edges[il].eInit + m_edges[il].eVec*dist)).norm() << std::endl;
	std::cout << "line in addVx:" << il << ":ep:" << m_edges[il].endpoints.first <<":" << m_edges[il].endpoints.second << std::endl;
      }
      
      return;
    }

  if ( foundOnEdge && !foundXX) {
    std::cout << "PROBLEM MISSING in xx array:vertex found within evtx only:" << iv << std::endl;
  }
  if (foundOnEdge) {     
    return;
  }
  
  GeoTrf::Vector3D edge =  m_vertices[m_edges[il].endpoints.second].pos - m_vertices[m_edges[il].endpoints.first].pos;
  dist = (m_vertices[iv].pos - m_vertices[m_edges[il].endpoints.first].pos).dot(edge)/edge.norm()/edge.norm();
  
  std::vector<int>::iterator vIt = m_edges[il].evtx.begin();
  while ( vIt != m_edges[il].evtx.end()) {
    if ( distanceAlongEdge(m_vertices[*vIt],il) < dist ) vIt++;
    else break;
  }
  m_edges[il].evtx.insert(vIt,iv);
  
  std::vector<PH_intersection>::iterator xit = m_edges[il].xx.begin();
  while ( xit != m_edges[il].xx.end() && (*xit).dist< dist) xit++;
  PH_intersection newX(iv,dist);
  if (orientation > m_tolerance)  newX.out[m_planes[hitPlane].index_ph] = 1;
  else if  (orientation < -m_tolerance)  newX.in[m_planes[hitPlane].index_ph] = 1;

  m_edges[il].xx.insert(xit,newX);

  PH_vlog vl(il,1,hitPlane,dist,orientation);
  vl.shared_category = (insideFace( m_edges[il].faces.first, m_vertices[iv].pos) && insideFace( m_edges[il].faces.second, m_vertices[iv].pos)) ? 2 : 0;
  m_vertices[iv].addLog(vl);    // save distance info for further processing   TODO check category
			 
 if (  (m_vertices[iv].pos - (m_edges[il].eInit + m_edges[il].eVec*dist)).norm() > m_tolerance ) {
   std::cout <<"ANOMALY in saved distance on line in addVx new:" << newX.index <<"," << newX.dist <<":"<< (m_vertices[newX.index].pos - (m_edges[il].eInit + m_edges[il].eVec*newX.dist)).norm() <<":edge norm:" <<edge.dot(edge)/edge.norm()/edge.norm()<<":vx on line?" << ((m_vertices[iv].pos - m_vertices[m_edges[il].endpoints.first].pos).cross(edge)).norm() << std::endl;
     std::cout << "line in addVx new:" << il << ":ep:" << m_edges[il].endpoints.first <<":" << m_edges[il].endpoints.second <<"eVec test?" << (edge-m_edges[il].eVec).norm() <<":" << edge.norm() <<":eInit test?"
	       << (m_vertices[m_edges[il].endpoints.first].pos-m_edges[il].eInit).norm()    << std::endl;
			 }
			 

}

void GPGManipulator::resolveSharedNative( int ie, int index_ph, bool debugMode) {

  PH_edge edge = m_edges[ie];
  // resolve entry/exit for all (inFace) vertices along edgeline ( shared category 2 or 0 )
  PH_intersection xin(-1,0.); PH_intersection xout(-1,0.); std::pair<PH_intersection,PH_vlog> xlast(PH_intersection(-1,0.),PH_vlog());
  for (unsigned int i=0;  i<edge.xx.size(); i++ ) { PH_intersection ix = edge.xx[i];
    if (edge.index_ph>=0) {
      if (ix.index == edge.endpoints.first)  m_edges[ie].xx[i].in[edge.index_ph] = 1;
      if (ix.index == edge.endpoints.second)  m_edges[ie].xx[i].out[edge.index_ph] = 1;
    }
    for (auto vl : m_vertices[ix.index].vlog ) {
      if (vl.edge_index == ie && (vl.shared_category==0 || vl.shared_category==2) ) {
	if (vl.orientation > m_tolerance) m_edges[ie].xx[i].out[m_planes[vl.hit_plane].index_ph] = 1;
	if (vl.orientation < -m_tolerance)  m_edges[ie].xx[i].in[m_planes[vl.hit_plane].index_ph] = 1;
      }
    }
  }

  int in0 =-1; int in1 = -1; int out0 = -1; int out1=-1;
  for (unsigned int ix=0; ix < m_edges[ie].xx.size(); ix++) {

    if ( m_edges[ie].xx[ix].out[0]>=0 ) {
      if (in0<0 &&  m_edges[ie].xx[ix].in[0]<0 ) { }
      else { out0 = ix; }
    }
    
    if ( m_edges[ie].xx[ix].in[0]>=0 ) {
      if (in0 < 0) in0 = ix;
      else if (in0 >=0 && out0 >=0 ) {
	m_edges[ie].addSharedInterval( m_edges[ie].xx[in0].index, m_edges[ie].xx[out0].index ,0); in0 = ix; out0 = -1;
      }
    }
     
    if ( m_edges[ie].xx[ix].out[1]>=0 ) {
      if (in1<0 &&  m_edges[ie].xx[ix].in[1]<0 ) {}
      else { out1 = ix; } 
    }
    if ( m_edges[ie].xx[ix].in[1]>=0 ) {
      if (in1 < 0) in1 = ix;
      else if (in1 >=0 && out1 >=0 ) {
	m_edges[ie].addSharedInterval( m_edges[ie].xx[in1].index, m_edges[ie].xx[out1].index ,1); in1 = ix; out1 = -1;
      }
    }
     
  }
  
  if (in0>=0 && out0 >=0) m_edges[ie].addSharedInterval( m_edges[ie].xx[in0].index, m_edges[ie].xx[out0].index ,0);
  if (in1>=0 && out1 >=0) m_edges[ie].addSharedInterval( m_edges[ie].xx[in1].index, m_edges[ie].xx[out1].index ,1);

  // merge shared info
  for (auto s0 : m_edges[ie].intervals_ph0 ) {
    for (auto s1 : m_edges[ie].intervals_ph1 ) if ( s0.first.dist >= s1.first.dist && s0.first.dist <= s1.second.dist ) {
	bool found = false; for (auto so : m_edges[ie].intervals_shared) if ( std::abs(so.first.dist-s0.first.dist)<m_tolerance ) found=true;
	if (!found) {
	  if (s0.second.dist <= s1.second.dist) m_edges[ie].intervals_shared.push_back(s0);
	  else if ( s0.first.index!=s1.second.index) m_edges[ie].intervals_shared.push_back(std::pair<PH_intersection,PH_intersection>(s0.first,s1.second));
	}
      }
  }
  for (auto s1 : m_edges[ie].intervals_ph1 ) {
    for (auto s0 : m_edges[ie].intervals_ph0 ) if ( s1.first.dist >= s0.first.dist && s1.first.dist <= s0.second.dist ) {
	  bool found = false; for (auto so : m_edges[ie].intervals_shared) if ( std::abs(so.first.dist-s1.first.dist)<m_tolerance) found=true;
	  if (!found) {
	    if (s1.second.dist <= s0.second.dist) m_edges[ie].intervals_shared.push_back(s1);
	    else if ( s1.first.index!=s0.second.index) m_edges[ie].intervals_shared.push_back(std::pair<PH_intersection,PH_intersection>(s1.first,s0.second));
	  }
      }
  }

  if ( debugMode ) {
    std::cout << "resolved shared native for edge:" << ie << std::endl;
    std::cout << "int0"; for (auto so : m_edges[ie].intervals_ph0) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
    std::cout << "int1"; for (auto so : m_edges[ie].intervals_ph1) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
    std::cout << "shared"; for (auto so : m_edges[ie].intervals_shared) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
  }
  
}

bool GPGManipulator::intersectLines(GeoTrf::Vector3D A, GeoTrf::Vector3D a, GeoTrf::Vector3D B, GeoTrf::Vector3D b, double& da, double& db, double& d) const
{
  // lines parametrization : A + a*da , B + b*db ; a,b define "units" of distances da, db
  // return value : closest distance between lines in native [mm] units
  
  // scalars
  double ab = a.dot(b); double a2 = a.dot(a); double b2 = b.dot(b);
  double ABa = (A-B).dot(a);
  double ABb = (A-B).dot(b);

  //std::cout << "intersect lines:ab,a2,b2:" << ab << "," << a2 << "," << b2 << ":ABa,ABb:" << ABa <<"," << ABb <<":a2b2-ab2:" << a2*b2-ab*ab <<std::endl;
  // special cases
  //if ( !ab ) {
  if (std::abs(ab)/sqrt(a2*b2) < 1.e-9 ) {   // to ensure sufficient precision
    da = -ABa / a2;
    db = ABb / b2;
    d = (A + da*a -B - db*b).norm() ;
    return true;
  }

  if ( std::abs(a2*b2 - ab*ab) < 1.e-9 ) {     // parallel lines
    da = 0; db = 0;
    d = ((A-B).cross(b)).norm()/b.norm();
    return false;
  }
 
  da = (ABb*ab -b2*ABa) / (a2*b2 - ab*ab);
  db = (ABa + a2*da) / ab;
  d = (A + da*a -B - db*b).norm() ;
  return true;
  
}

// method to find intersection of a (polyhedron) edge with (another) polyhedron face plane
// arguments : edge: (1) starting point, (2) endpoint-starting point, plane: (3) point , (4) normal
double GPGManipulator::edgeFaceIntersection( GeoTrf::Vector3D eInit, GeoTrf::Vector3D edge, GeoTrf::Vector3D facePoint, GeoTrf::Vector3D faceNormal ) const
{
  if (!edge.dot(faceNormal)) {
    std::cout << "ERROR, edgeFace intersection called for edge parallel to plane" << std::endl;
    return 1.e10;
  }

  // scalars
  double en = edge.dot(faceNormal);
  double pen = ( facePoint - eInit ).dot(faceNormal);

  return pen / en ;
}

void GPGManipulator::lineCutFace( int il, int ip, bool debugMode) 
{
  GeoTrf::Vector3D pinit = m_edges[il].eInit ;
  GeoTrf::Vector3D probe = m_edges[il].eVec ;
  double pl = probe.norm();

  double l,t,d;
   
  for (auto e : m_edges) {
    if ( e.index_ph != m_planes[ip].index_ph ) continue;
    if ( e.faces.first != ip ) continue;
    
    GeoTrf::Vector3D einit = e.eInit;
    GeoTrf::Vector3D edge = e.eVec;
    double ee = edge.norm();
    
    // l and t in units (probe, edge)
    bool lineIntersect = intersectLines( pinit, probe, einit, edge, l, t, d);
    if (!lineIntersect && std::abs(d) > m_tolerance ) continue;
      
    if (!lineIntersect) { // edge on line, collect endpoints
    
      double d1 = distanceAlongEdge(m_vertices[e.endpoints.first],il);
      double d2 = distanceAlongEdge(m_vertices[e.endpoints.second],il);
    
      if (d1 > d2) std::cout << "ANOMALY in orientation of line:" << il <<":ep:" <<e.endpoints.first <<":" << e.endpoints.second <<   std::endl;

      std::cout << "lineCutFace detects edge overlap:" << il <<":interval:" << e.endpoints.first <<":" << e.endpoints.second <<":ori:" << e.index_ph << std::endl;
    }
  }

}

GeoTrf::Vector3D GPGManipulator::areaVec(std::vector<size_t> loop) const {

  int n = loop.size();
  GeoTrf::Vector3D area = m_vertices[loop[0]].pos.cross(m_vertices[loop[n - 1]].pos);
  for (int k = 1; k < n; ++k) area += m_vertices[loop[k]].pos.cross(m_vertices[loop[k-1]].pos);

  return area;

}


bool GPGManipulator::plane_overlap( int ip1, int ip2) const {

  bool overlap = false;

  for (auto ov : m_planes[ip2].overlapping ) if ( ov%overlap_offset == ip1 ) overlap = true;

  return overlap; 
    
}

PH_vlog GPGManipulator::vLogOnEdge(PH_vertex pv, int ie, bool shared) {
  for (auto vl : pv.vlog ) if (vl.edge_index == ie ) {
      if (vl.hit_plane>=0) {
	if (shared && m_planes[vl.hit_plane].index_ph != m_edges[ie].index_ph ) return vl;
	else if (!shared && m_planes[vl.hit_plane].index_ph == m_edges[ie].index_ph ) return vl;
      }
      if (vl.hit_edge>=0) {
	if (shared && m_edges[vl.hit_edge].index_ph != m_edges[ie].index_ph ) return vl;
	else if (!shared && m_edges[vl.hit_edge].index_ph == m_edges[ie].index_ph ) return vl;
      }
    }
    return PH_vlog(ie,-1,-1);
  }

PL_edge GPGManipulator::symmetrize( PL_edge line ) {

  PL_edge sym(std::pair<int,int>(line.endpoints.second,line.endpoints.first), line.adjacent_face);
  sym.endpoint_faces.first = line.endpoint_faces.second;
  sym.endpoint_faces.second = line.endpoint_faces.first;
  sym.endpoint_hitvx.first = line.endpoint_hitvx.second;
  sym.endpoint_hitvx.second = line.endpoint_hitvx.first;
  sym.overlap = line.overlap;
  sym.shared = line.shared;
  sym.generating_edge = line.generating_edge;
  sym.oriented = line.oriented;  
  return sym;   
}

void GPGManipulator::printFace(int ip) const {

  for (auto il : m_planes[ip].loop_origin) {
    std::cout << "face:"<<ip <<":ori loops:" <<std::endl;
    for (unsigned int iv=0; iv< il.vertices.size(); iv++) {
      std::cout << il.vertices[iv]<<"("<<il.edges[iv]<<":" <<m_edges[il.edges[iv]].endpoints.first <<"," << m_edges[il.edges[iv]].endpoints.second
		<<":adj:" <<m_edges[il.edges[iv]].faces.second <<")";
    }
    std::cout << "plane edges:"<<std::endl;
    for (auto ple :  m_planes[ip].plane_edges) {
      std::cout << "origin,oriented,shared,symm:"<<m_edges[ple.generating_edge].index_ph<<","<< ple.oriented <<"," << ple.shared <<"," << ple.symmetrized <<":ep:"
		<< ple.endpoints.first <<"," << ple.endpoints.second  <<":adj" << ple.adjacent_face<<":shared int generating:";
      for (auto si : m_edges[ple.generating_edge].intervals_shared) std::cout<<"("<<si.first.index<<":ph,shared:"<< m_vertices[si.first.index].index_ph<<","<<m_vertices[si.first.index].shared<<"/"<<si.first.dist<<"/"
									     <<si.second.index<<":ph,shared:"<< m_vertices[si.second.index].index_ph<<","<<m_vertices[si.second.index].shared<<"/"<<si.second.dist<<")"; 
      std::cout<<""<<std::endl;
    }
    std::cout << "lines/edges:" << std::endl;
    for (unsigned int ie=0; ie<m_edges.size(); ie++) { if ( m_edges[ie].faces.first != ip ) continue;
      std::cout << "line/edge shared overview:" << ie <<":" << m_edges[ie].faces.first << ":" << m_edges[ie].faces.second << std::endl;
      int inF1 = 0; int inF2 = 0;
      for (auto ix : m_edges[ie].xx) {
	if (inFace(ip,ix.index)) inF1++;
	if (inFace(m_edges[ie].faces.second,ix.index)) inF2++;
	std::cout << ix.index <<"(shared:" << m_vertices[ix.index].shared<<":inFace:" << inFace(ip,ix.index)  <<"/"<<inFace(m_edges[ie].faces.second,ix.index) 
		  <<":0:" <<ix.in[0]<<"," << ix.out[0]<<":1:" << ix.in[1]<<"," << ix.out[1]<<")"; std::cout <<""<<std::endl;
	if (m_edges[ie].index_ph<0 && inFace(ip,ix.index) && inFace(m_edges[ie].faces.second,ix.index) && !m_vertices[ix.index].shared) {
	  std::cout << "ANOMALY shared vertex?" << std::endl;
	  printVLog(ix.index);
	}
      }
      if (inF1<2) std::cout << "MISSING info for top line face:"<<ip << ":count:" << inF1 << std::endl;	
      if (inF2<2) std::cout << "MISSING info for adj line face:"<< m_edges[ie].faces.second << ":count:" << inF2 << std::endl;	
      std::cout << "int0"; for (auto so : m_edges[ie].intervals_ph0) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
      std::cout << "int1"; for (auto so : m_edges[ie].intervals_ph1) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;
      std::cout << "shared"; for (auto so : m_edges[ie].intervals_shared) std::cout <<"("<<so.first.index<<"," << so.second.index<<")"; std::cout <<""<<std::endl;      
    }
  }
}

void GPGManipulator::printLoops(int ip) const {

  for (auto il : m_planes[ip].loops_resolved) {
    std::cout << "face:"<<ip <<":resolved loops:overlap,shared,oriented:"<<il.overlap<<"," <<il.shared<<"," << il.oriented <<":area:" << areaVec(il.vtx).dot(m_planes[ip].normal) <<std::endl;
    for (auto ie : il.edges) std::cout <<"gen.edge/ori:" <<m_planes[ip].plane_edges[ie].generating_edge<<"/"<<m_edges[m_planes[ip].plane_edges[ie].generating_edge].index_ph
				       <<":shared:" <<m_planes[ip].plane_edges[ie].shared <<
			       "("<<m_planes[ip].plane_edges[ie].endpoints.first <<","<<m_planes[ip].plane_edges[ie].endpoints.second <<")";
    std::cout<<""<<std::endl;
  }
}

GeoPolyhedronGeneric GPGManipulator::getBoolean(int mode) const {
  // return resolved intersection (0), subtraction (1), union (2) 
  if (m_booleans.size() > mode ) return m_booleans[mode];
  else return GeoPolyhedronGeneric();

}

void  GPGManipulator::printVLog( int iv , int ie) const {

  std::cout << "printing vLog for vertex:" << iv <<":shared:" << m_vertices[iv].shared<< ":inside phA,B:"<<
    m_phA->contains(m_vertices[iv].pos) <<"," <<  m_phB->contains(m_vertices[iv].pos) <<":pos[" << m_vertices[iv].pos.x()<<","<<  m_vertices[iv].pos.y()<<","<< m_vertices[iv].pos.z()<<"]" <<  std::endl;
  PH_vertex phv = m_vertices[iv]; 
  for (auto vl : phv.vlog) {
    if (ie>=0 && vl.edge_index!=ie) continue;
    std::cout << "vlog:edge(inv):" << vl.edge_index <<"("<<m_edges[vl.edge_index].edge_inverse<<")[ori:"<<m_edges[vl.edge_index].index_ph<<"]:faces:"
				      <<m_edges[vl.edge_index].faces.first <<"," << m_edges[vl.edge_index].faces.second<<":evtx:" << m_edges[vl.edge_index].evtx.size()
					<< ":connecting:" << m_edges[vl.edge_index].connecting
					 <<":ep:" << m_edges[vl.edge_index].endpoints.first <<"," << m_edges[vl.edge_index].endpoints.second  <<":duplicated:"
					<< m_vertices[m_edges[vl.edge_index].endpoints.first].duplicated<<"," <<  m_vertices[m_edges[vl.edge_index].endpoints.second].duplicated
	      <<":hit plane:" << vl.hit_plane << "["<< m_planes[vl.hit_plane].index_ph<<"]" <<":hit_edge:" << vl.hit_edge<<":hit category:" << vl.hit_category;
              if (vl.hit_plane>=0) std::cout <<":inside hit face:" << insideFace(m_edges[vl.hit_plane].faces.second,m_vertices[iv].pos);
	      std::cout <<":inside edge faces:" <<insideFace(m_edges[vl.edge_index].faces.first,m_vertices[iv].pos) <<"," << insideFace(m_edges[vl.edge_index].faces.second,m_vertices[iv].pos) << std::endl;

    if (vl.hit_edge>=0) std::cout <<":faces:" <<m_edges[vl.hit_edge].faces.first <<"," << m_edges[vl.hit_edge].faces.second<<"[ori:"<<m_edges[vl.hit_edge].index_ph<<"]";
    if (vl.hit_plane>=0) std::cout << ":orientation(loc calc):" <<m_edges[vl.edge_index].eVec.dot(m_planes[vl.hit_plane].normal); 
    if (vl.hit_plane>=0) std::cout << ":orientation:" << vl.orientation; 
    std::cout <<":dist:" << vl.dist <<":shared category:"<< vl.shared_category << std::endl;
  }

}

void GPGManipulator::printEdgeFlow(int tmp_vtx, int iface) const {
  
  for (unsigned int jf=0; jf < temp_vxloop[tmp_vtx].edgeflow.size(); jf++) { PL_vertex vl = temp_vxloop[tmp_vtx];
    std::cout << "edgeflow:" << vl.edgeflow[jf].oriented <<":in:" << vl.edgeflow[jf].incoming <<"(oriented:" << m_planes[iface].plane_edges[vl.edgeflow[jf].incoming].oriented<<
      ":ep:" << m_planes[iface].plane_edges[vl.edgeflow[jf].incoming].endpoints.first <<"," <<  m_planes[iface].plane_edges[vl.edgeflow[jf].incoming].endpoints.second <<":adj:"<<
      m_planes[iface].plane_edges[vl.edgeflow[jf].incoming].adjacent_face <<":used:"<< m_planes[iface].plane_edges[vl.edgeflow[jf].incoming].used <<
      ":active:" << m_planes[iface].plane_edges[vl.edgeflow[jf].incoming].active <<")"<<
      ":out:" <<  vl.edgeflow[jf].outgoing <<"(oriented:" << m_planes[iface].plane_edges[vl.edgeflow[jf].outgoing].oriented <<
      ":ep:" << m_planes[iface].plane_edges[vl.edgeflow[jf].outgoing].endpoints.first <<"," <<  m_planes[iface].plane_edges[vl.edgeflow[jf].outgoing].endpoints.second <<":adj:"<<
      m_planes[iface].plane_edges[vl.edgeflow[jf].outgoing].adjacent_face <<":used:"<< m_planes[iface].plane_edges[vl.edgeflow[jf].outgoing].used <<
	":active:" << m_planes[iface].plane_edges[vl.edgeflow[jf].outgoing].active << ")"<<std::endl;
  }

}

double GPGManipulator::distanceAlongEdge(PH_vertex iv, int ie) {
  for (auto vl : iv.vlog ) if (vl.edge_index == ie ) return vl.dist;

  for (auto ix : m_edges[ie].xx) if (ix.index == iv.index) return ix.dist;
  GeoTrf::Vector3D edge = (m_vertices[m_edges[ie].endpoints.second].pos - m_vertices[m_edges[ie].endpoints.first].pos);
  double dist =  (iv.pos - m_vertices[m_edges[ie].endpoints.first].pos).dot(edge) / edge.dot(edge);
  return dist;
}

void GPGManipulator::collectLineIntersections(int il) {

  GeoTrf::Vector3D eInit = m_vertices[m_edges[il].endpoints.first].pos;
  GeoTrf::Vector3D edge = m_vertices[m_edges[il].endpoints.second].pos - eInit;
  double en = edge.norm();
  GeoTrf::Vector3D point;
  // collect all edge-plane intersections
  std::vector<PH_vertex> x_ep; GeoTrf::Vector3D normal;
  for (unsigned int ip = 0; ip < m_planes.size() ; ip++) {
    if ( ip == m_edges[il].faces.first || ip == m_edges[il].faces.second ) continue;
    std::vector<size_t> pvx = m_planes[ip].vtx_origin;
    for (auto vx : pvx) if ( std::abs(edge.cross(m_vertices[vx].pos - eInit).norm()) > m_tolerance ) {
	point = m_vertices[vx].pos;  break; 
      }
    normal = m_planes[ip].normal;
    if (std::abs(edge.dot(normal)) > m_tolerance) {  // intersection with plane exists
      double d = edgeFaceIntersection(eInit, edge, point, normal);
      GeoTrf::Vector3D xyz = eInit + edge * d;
      bool inPlane = insideFace(ip,xyz,m_tolerance);
      
      if ( inPlane ) {  
	int index = -1;
	for (auto iv : m_vertices) if ( (xyz - iv.pos).norm()<m_tolerance ) index = iv.index;
	bool toCollect = true;
	if (index>=0) {
	  if (index == m_edges[il].endpoints.first || index == m_edges[il].endpoints.second )  toCollect = false;
	  for (auto vx : m_edges[il].evtx) if (vx == index) toCollect = false; 
        }
	if (toCollect) {
	  if (index<0) {
	    index = m_vertices.size();
	    PH_vertex nvx(index,-1,xyz);
	    m_vertices.push_back(nvx);
	  }	
	  if ( m_vertices[index].index_ph<0 && m_phB->contains(xyz) && m_phA->contains(xyz) ) m_vertices[index].shared = true;
	  //std::cout << "adding vertex on line step 0:"<< index <<"," << il <<":" << m_edges[il].xx.size()<< std::endl;
	  addVertex2Line(index,il,ip);
	} else if (index>=0) {
	  double orientation = edge.dot(normal)/en;
	  PH_vlog vl(il,1,ip,d,orientation);
          vl.shared_category = (inFace( m_edges[il].faces.first, index) && inFace( m_edges[il].faces.second, index) ) ? 2 : 0;
	  m_vertices[index].addLog(vl);    // save distance info for further processing   TODO check category
	  for (unsigned int ix =0; ix<m_edges[il].xx.size(); ix++) if ( m_edges[il].xx[ix].index == index) {
	      if (orientation > m_tolerance)  m_edges[il].xx[ix].out[m_planes[ip].index_ph] = 1;
	      else if  (orientation < -m_tolerance)  m_edges[il].xx[ix].in[m_planes[ip].index_ph] = 1;
	    }
	}
      } 
    }  else if ( std::abs((eInit-point).dot(normal))<m_tolerance ) lineCutFace(il,ip);
  } // end loop over planes   
  
}

void GPGManipulator::printFootprint(int ip)  {

  std::cout << "printing footprint on plane:" << ip << std::endl;

  bool isValid = m_planes[ip].footprint.validate();
  
  std::cout << "valid footprint:" << isValid << std::endl;  
  std::cout << "number of loops:" << m_planes[ip].footprint.loops.size() << std::endl;

  for (auto l : m_planes[ip].footprint.loops) {

    std::cout << "footprint area:" << areaVec(l.vertices).dot(m_planes[ip].normal) << std::endl;

    for (unsigned int iv=0; iv<l.vertices.size(); iv++) {
      int ivnext = iv<l.vertices.size()-1 ? iv+1 : 0;
      std::cout << l.vertices[iv] <<"->" << l.vertices[ivnext] << std::endl;
      int ie = l.edges[iv];
      printEdge(ie);
    }
  }

}

void GPGManipulator::printEdge(int ie) const {

  std::cout << "edge:" <<ie <<":ori:"<<m_edges[ie].index_ph <<":ep:" << m_edges[ie].endpoints.first <<"," << m_edges[ie].endpoints.second
	    <<":faces:" << m_edges[ie].faces.first <<"," << m_edges[ie].faces.second << std::endl;
  std::cout << "vtx on edge:"; for (auto x : m_edges[ie].xx) std::cout << x.index<<"("<<x.dist<<"/sh:"<< m_vertices[x.index].shared<<"),"; std::cout<<"" << std::endl;
  std::cout << "ph0 intervals:"; for (auto si : m_edges[ie].intervals_ph0) std::cout << "("<<si.first.index<<"/"<<si.first.dist<<"/,"
	                         << si.second.index<<"/"<<si.second.dist <<"/),"; std::cout<<"" << std::endl;
  std::cout << "ph1 intervals:"; for (auto si : m_edges[ie].intervals_ph1) std::cout << "("<<si.first.index<<"/"<<si.first.dist<<"/,"
	                         << si.second.index<<"/"<<si.second.dist <<"/),"; std::cout<<"" << std::endl;
  std::cout << "shared intervals:"; for (auto si : m_edges[ie].intervals_shared) std::cout << "("<<si.first.index<<"/"<<si.first.dist<<"/,"
	                         << si.second.index<<"/"<<si.second.dist <<"/),"; std::cout<<"" << std::endl;

}

void GPGManipulator::makeLinePHF(int ip,int jp, std::vector<PHF_vertex>& vxOnLine) {

  // pairs with largest distance define endpoints
  std::pair<PHF_vertex,PHF_vertex> ep(vxOnLine.front(),vxOnLine.back());

  // find outgoing with min/max distance
  

  if ( vxOnLine.size()>2) {
    double dmax = ( m_vertices[ep.first.index].pos - m_vertices[ep.second.index].pos ).norm() ;
    for (unsigned int i1 = 0; i1 < vxOnLine.size()-1 ; i1++) {
      for (unsigned int i2 = i1+1; i2 < vxOnLine.size() ; i2++) {
	double d =  ( m_vertices[vxOnLine[i1].index].pos - m_vertices[vxOnLine[i2].index].pos ).norm();
	if (d > dmax) { dmax = d;
	  ep = std::pair<PHF_vertex,PHF_vertex> (vxOnLine[i1],vxOnLine[i2]);
	}
      }
    }
  }

  // face flow defines orientation and endpoints
  std::pair<PHF_vertex,PHF_vertex> epo(vxOnLine.front(),vxOnLine.back());
  for ( auto x : vxOnLine ) for (auto ef : x.edgeflow){
      if (ef.active && ef.adj_face_flow.second == jp) epo.first = x;
      if (ef.active && ef.adj_face_flow.first  == jp) epo.second = x;
    }      
  
  std::pair<int,int> ff(-1,-1); for (auto ef : ep.first.edgeflow) if (ef.active && ( ef.adj_face_flow.first == jp || ef.adj_face_flow.second == jp )) ff = ef.adj_face_flow;
  if ( ff.first<0 || ff.second<0 ) {
    if (epo.first.index != epo.second.index) ep = epo;
    else std::cout << "ANOMALY in line ordering:"<< ip <<"," << jp << std::endl;
  }
  if ( ff.first == jp ) ep = std::pair<PHF_vertex,PHF_vertex> (ep.second,ep.first);

  PH_edge line( std::pair<int,int>(ep.first.index, ep.second.index)); line.faces = std::pair<int,int> (ip,jp);
  line.eInit = m_vertices[ep.first.index].pos; line.eVec =  m_vertices[ep.second.index].pos - line.eInit;

  std::vector<PH_intersection> x; x.push_back(PH_intersection(ep.first.index,0.)); x.push_back(PH_intersection(ep.second.index,1.) );
  std::vector<PH_intersection>::iterator it = x.begin();
  for ( auto v : vxOnLine ) {
    if (v.index == ep.first.index ) continue; if (v.index == ep.second.index ) continue;
    PH_intersection px(v.index, (m_vertices[v.index].pos - line.eInit).dot(line.eVec)/line.eVec.dot(line.eVec) );
    it = x.begin();
    while (it!=x.end() && (*it).dist<px.dist ) it++;
    x.insert(it,px);
  }

  if (x.size()!= vxOnLine.size()) std::cout << "ANOMALY line creation:" << vxOnLine.size() << ":" << x.size() <<std::endl;
  line.xx = x;
  for (unsigned int iv = 0; iv < x.size(); iv++) line.evtx.push_back( x[iv].index );

  for (auto x : line.xx) if (  (m_vertices[x.index].pos - (line.eInit + line.eVec*x.dist)).norm() > m_tolerance ) {
      std::cout <<"ANOMALY in saved distance on line:" << x.index <<":"<< (m_vertices[x.index].pos - (line.eInit + line.eVec*x.dist)).norm() << std::endl;
		  std::cout << "line:" << m_edges.size() << ":ep:" << line.endpoints.first <<":" << line.endpoints.second << std::endl;
    }


  // order PHF vertices to facilitate reading of intervals
  // save face-flow info ( partial at this point )
  std::vector<PHF_vertex> orderedPHF;
  for (auto vx : x) for (auto phf : vxOnLine) {
      if (phf.index == vx.index) {
	orderedPHF.push_back(phf);
    
	for (auto ef : phf.edgeflow ) {
	  int hp = ef.adj_face_flow.first == line.faces.second ? ef.adj_face_flow.second : ef.adj_face_flow.first;
	  double orientation = line.eVec.dot(m_planes[hp].normal)/line.eVec.norm();
     
	  int sharedCat = inFace(hp, vx.index) ? 0 : -1;
	  if ( inFace(line.faces.first,vx.index) && inFace(line.faces.second,vx.index) ) sharedCat +=2;
	  m_vertices[vx.index].addLog(PH_vlog(m_edges.size(),1,hp,vx.dist,orientation, sharedCat));
	}
      }
  }
  vxOnLine = orderedPHF;

  m_edges.push_back(line);

  return;
  
}

bool GPGManipulator::inFace(unsigned int iplane, unsigned int ivertex)  const {

  bool in = false;
  
  std::vector<PH_vlog>::const_iterator it = m_vertices[ivertex].vlog.begin();
  bool native =  m_vertices[ivertex].index_ph >= 0 ;
  
  while ( it != m_vertices[ivertex].vlog.end() ) {

    if ((*it).hit_plane == iplane && ((*it).shared_category==0 || (*it).shared_category==2) ) { in = true; break; }
    
    if (m_edges[(*it).edge_index].faces.first == iplane) {
      if ( native && (*it).shared_category > 0 ) { in = true; break; }
      if (!native && insideFace(iplane,m_vertices[ivertex].pos) ) { in = true; break; }       // TODO : find a way to save (inFace) info on the vertex : shared_category 0 - 4 ?  
    }
    if (m_edges[(*it).edge_index].faces.second == iplane) {
      if ( native && (*it).shared_category > 0 ) { in = true; break; }
      if (!native && insideFace(iplane,m_vertices[ivertex].pos) ) { in = true; break; }       // TODO : find a way to save (inFace) info on the vertex : shared_category 0 - 4 ?  
    }
    
    it++;
  }
  
  return in;
}
