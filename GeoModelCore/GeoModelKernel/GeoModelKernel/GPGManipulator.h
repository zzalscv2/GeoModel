/*
  Copyright (C) 2002-2024 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOMODELKERNEL_GPGMANIPULATOR_H
#define GEOMODELKERNEL_GPGMANIPULATOR_H

/**
 * @class GPGManipulator
 *
 * @brief This helper class collects methods for analytical and numerical processing of boolean shapes involving polyhedra.
 *
 */

#include <GeoModelKernel/GeoDefinitions.h>
#include "GeoModelKernel/GeoPolyhedronGeneric.h"
#include <string>
#include <iostream>

struct PL_vlog{
  int ambiguity{0};
  int overlap{-1};
  bool shared{true};
  int incoming{-1};
  int outgoing{-1};
  std::vector<int> lines;
  PL_vlog() {}
  PL_vlog( int ov, bool sh, int in, int out, std::vector<int> ll, int amb) { overlap = ov; shared = sh; incoming = in; outgoing = out; lines = ll; ambiguity = amb; }
};

struct PL_edgeflow{
  bool oriented{false};
  int incoming{-1};     // plane edge index
  int outgoing{-1};     // plane edge index
  std::pair<int,int> adj_face_flow{std::pair<int,int>(-1,-1)};
  std::pair<int,int> gen_edge_flow{std::pair<int,int>(-1,-1)};
  bool active{true};
  PL_edgeflow() {}
  PL_edgeflow(std::pair<int,int> face_flow) { adj_face_flow = face_flow; }
  PL_edgeflow(int in, int out) { incoming = in; outgoing = out;}
};

struct PL_vertex{
  int index; int loop_index{-1};
  bool shared{false};  // -1 not set, 0 not shared, 1 shared, 2 dummy share 
  int onEdge{-1};  // generating edge 
  bool oriented{false};
  int integrity{-1};
  std::vector<int> overlapping; 
  std::vector<int> active_lines;
  std::vector<int> active_linedges;
  std::vector<PL_vlog> edge_flow;
  std::vector<PL_edgeflow> edgeflow;
  PL_vertex(int id, bool share) { index = id; shared = share; edgeflow = std::vector<PL_edgeflow>(); }
  PL_vlog get_vlog(int ov, bool shared) {
    for (auto vlog : edge_flow) if ( vlog.overlap == ov && vlog.shared == shared ) return vlog;
    return PL_vlog();
  }
  int ascore( int ov, bool shared ) {
    for (auto vlog : edge_flow) if ( vlog.overlap == ov && vlog.shared == shared ) return vlog.ambiguity;
    return -1;
  }
  bool active() { bool activeEF = false; std::cout << "call to active:" << edgeflow.size() << std::endl; for (auto ef : edgeflow) if (ef.active) activeEF = true; return activeEF; } 
};

struct PL_edge{
  std::pair<int,int>  endpoints{std::make_pair<int>(-1,-1)};
  std::pair<int,int>  endpoint_faces{std::make_pair<int>(-1,-1)};
  std::pair<int,int>  endpoint_hitvx{std::make_pair<int>(-1,-1)};
  int adjacent_face{-1}; int overlap{-1}; int ple_overlap{-1};
  int generating_edge{-1}; int generating_line{-1};
  int next_nple{-1}; int prev_nple{-1};
  std::vector<int> next_ples; std::vector<int> prev_ples;
  bool used{false}; bool shared{false}; int symmetrized{-1}; int loop_index{-1}; bool oriented{true};    // oriented : true for plane edges, false for plane cut lines
  bool active{true};  // to help to handle symmetrization
  //int resolved_loop_index{-1};
  // defoult constructor
  PL_edge(){}
  // copy constructor ( assume copying from one plane to another, skip links relying on local vectors
  PL_edge(const PL_edge& ple){
    endpoints = ple.endpoints;
    endpoint_faces = ple.endpoint_faces;
    endpoint_hitvx = ple.endpoint_hitvx;
    adjacent_face = ple.adjacent_face;
    overlap = ple.overlap;
    generating_edge = ple.generating_edge;
    generating_line = ple.generating_line;
    shared = ple.shared;
    loop_index = ple.loop_index;
    oriented = ple.oriented;
    next_nple = ple.next_nple;
    prev_nple = ple.prev_nple;
    next_ples = ple.next_ples;
    prev_ples = ple.prev_ples;
    ple_overlap = ple.ple_overlap;
    used = ple.used;
    active = ple.active;
    symmetrized = ple.symmetrized;
  }
  // constructor 
  PL_edge(std::pair<int,int> ep, int adjacent){ endpoints = ep; adjacent_face = adjacent; }
  // split for chainage
  PL_edge symmetrize(int ep1=-1, int ep2=-1) {
    if ( (ep1>=0 && ep1==endpoints.second) || (ep2>=0 && ep2==endpoints.first) ) {  // swap orientation before symmetrizing
      endpoints = std::pair<int,int>(endpoints.second,endpoints.first);
      endpoint_faces = std::pair<int,int>(endpoint_faces.second,endpoint_faces.first);
      endpoint_hitvx = std::pair<int,int>(endpoint_hitvx.second,endpoint_hitvx.first);
    }
    PL_edge sym(std::pair<int,int>(endpoints.second,endpoints.first),adjacent_face);
    sym.endpoint_faces.first = endpoint_faces.second;
    sym.endpoint_faces.second = endpoint_faces.first;
    sym.endpoint_hitvx.first = endpoint_hitvx.second;
    sym.endpoint_hitvx.second = endpoint_hitvx.first;
    sym.overlap = overlap;
    sym.shared = shared;
    sym.generating_edge = generating_edge;
    sym.ple_overlap = ple_overlap;
    sym.oriented = true;
    oriented = true;
    return sym;   
  }
  void setUsed(bool use) {used = use;}

};

struct PL_ordered{
  std::vector<size_t> vtx;
  std::vector<int> edges;
  int overlap{-1}; bool shared{false}; bool oriented{false}; bool active{true};
  int inverted{-1}; double area{0.};
  //int origin{-1}; bool inner{false}; bool inverted{false};
  PL_ordered(){}; 
};

struct PH_vlog{
  int edge_index{-1};
  int hit_plane{-1};
  int hit_edge{-1};
  int hit_category{-1}; // 0: edge-plane native, 1: edge-plane shared, 2: edge-edge shared, 3: edge-vertex shared
  int hit_index{-1};
  int fp_category{-1};
  int shared_category{-1};   // -1: not defined/not within neither of input PH, 0: outside edge but in hit face, 1: within edge but outside hit face, 2: shared intersection  
  double orientation{0.};
  double dist{1.};  // relative distance along oriented edge ( default for incoming edge )
  PH_vlog(){} 
  //PH_vlog( int ei, int ip, int eh, double d = 1. ) { edge_index = ei; hit_plane = ip; hit_edge = eh; dist = d; }
  PH_vlog( int ei, int cat, int index, double d = 1., double ori = 0., int shared_cat = -1) {
    edge_index = ei; hit_category = cat; hit_index = index; dist = d; orientation = ori; shared_category = shared_cat;
    if (cat<2) hit_plane = index;
    if (cat==2) hit_edge = index;
  }
};

struct PH_edge_overlap{
  int edge_index;
  std::pair<int,double> in;
  std::pair<int,double> out;
  int category{-1};    // 0: edge-edge, 1: edge-plane, 2: edge-polyhedron 
  int ov_index{-1};    // index of overlapping object :edge in m_edges / plane in m_planes / polyhedron (0/1) ) 
  std::pair<double,double> range;
  PH_edge_overlap( int ei, std::pair<double,double> d) { edge_index = ei; range = d; }
};

struct PH_vertex{
  int index{-1};
  int index_ph{-1};
  bool shared{false};
  int duplicated{-1};  // within each of input polyhedra
  int category{-1};
  std::vector<int> nativeFaces;
  GeoTrf::Vector3D pos;
  std::vector<PH_vlog> vlog;
  //int onDoublEdge{-1}; //int hitDoublEdge{-1};
  //std::pair<int,int> hit_edge_edge;
  //std::vector<std::pair<int,int> > edges;
  PH_vertex(){};
  PH_vertex(int iv, int iv_ph, GeoTrf::Vector3D position) { index = iv; index_ph = iv_ph; pos = position;}
  int hit_plane(int ie) {
    for (auto vl : vlog ) if (vl.edge_index == ie ) return vl.hit_plane;
    return -1;
  }
  void addLog(PH_vlog vl) {
    std::vector<PH_vlog>::iterator it=vlog.begin();
    bool found = false;
    while ( it!=vlog.end() ) {
      if (vl.orientation > (*it).orientation) break;
      if (vl.edge_index == (*it).edge_index && vl.hit_plane == (*it).hit_plane) found = true;
      it++;
    }  
    if (!found) vlog.insert(it,vl);
    //std::cout << "update vlog:" << index << ":" << vl.edge_index <<":vlog size:" << vlog.size() << std::endl;
  }
  
  int sharedCategory(int iplane) {
    int scat = -1;
    std::vector<PH_vlog>::iterator it=vlog.begin();
    while ( it!=vlog.end() ) {
      if ((*it).hit_plane == iplane) scat = std::max(scat, (*it).shared_category);
      it++;
    }  
    return scat;
  }
};

struct PH_intersection{
  int index{-1};    // vertex index
  double dist;      // distance along edge/line in relative coordinates (0,1 for endpoints)
  std::vector<int> in{-1,-1};
  std::vector<int> out{-1,-1};
  PH_intersection(int id, double d) { index = id; dist = d; }
};

struct PH_edge{
  int plane_index{-1}; int loop_index{-1};   // origin
  int index_ph{-1}; int edge_inverse{-1};
  int connecting{-1};           // indicates overlaps within input polyhedra -> duplicated vertices and edges
  bool mixed{false};   // intersection of planes belonging to both input polyhedra : not oriented, no inverse edge created
  std::pair<int,int>  endpoints;
  std::pair<int,int>  faces;
  std::vector<int> inPlane;
  std::vector<PH_edge_overlap> edgeOverlap;
  std::vector<int> evtx;   // vector of vertices along edge, to be phased out
  std::vector<PH_intersection> xx;
  std::vector<std::pair<PH_intersection, PH_intersection> > intervals_ph0;
  std::vector<std::pair<PH_intersection, PH_intersection> > intervals_ph1;
  std::vector<std::pair<PH_intersection, PH_intersection> > intervals_shared;
  std::vector<PH_vertex> evtx_aux;  // vector of intersections outside edge range - for deduction of shared intervals
  std::vector<std::pair<double,double> > shared_intervals;
  GeoTrf::Vector3D eVec; GeoTrf::Vector3D eInit;
  // default constructor
  PH_edge() { endpoints = std::make_pair<int>(-1,-1); faces = std::make_pair<int>(-1,-1); edge_inverse = -1; } 
  // constructor 
  PH_edge(std::pair<int,int> ep){ endpoints = ep; faces = std::make_pair<int>(-1,-1); edge_inverse = -1; }
  // copy constructor
  PH_edge(const PH_edge& edge) {
    endpoints = edge.endpoints; faces = edge.faces;
    plane_index = edge.plane_index; loop_index = edge.loop_index;
    edge_inverse = edge.edge_inverse;
    index_ph = edge.index_ph; connecting = edge.connecting; mixed = edge.mixed;  // TODO remove last 2 ?
    inPlane = edge.inPlane; edgeOverlap = edge.edgeOverlap;
    evtx = edge.evtx; xx = edge.xx;
    intervals_ph0 = edge.intervals_ph0; intervals_ph1 = edge.intervals_ph1; intervals_shared = edge.intervals_shared; 
    eVec = edge.eVec; eInit = edge.eInit;  
  }
  // inverse
  PH_edge symmetrize() {
    PH_edge sym(std::pair<int,int>(endpoints.second,endpoints.first));
    sym.faces = std::pair<int,int>(faces.second,faces.first);
    sym.plane_index = plane_index; sym.loop_index = loop_index;
    sym.index_ph = index_ph; sym.connecting = connecting; sym.mixed = mixed;  // TODO remove last 2 ?
    sym.inPlane = inPlane; sym.edgeOverlap = edgeOverlap;
    for (auto vx : evtx) sym.evtx.insert(sym.evtx.begin(),vx); 
    for (auto vx : xx) sym.xx.insert(sym.xx.begin(),PH_intersection(vx.index,1.-vx.dist));
    for (auto so : intervals_ph0) sym.intervals_ph0.insert(sym.intervals_ph0.begin(),
							   std::pair<PH_intersection, PH_intersection>(PH_intersection(so.second.index,1.-so.second.dist),
												       PH_intersection(so.first.index,1.-so.first.dist)));
    for (auto so : intervals_ph1) sym.intervals_ph1.insert(sym.intervals_ph1.begin(),
							   std::pair<PH_intersection, PH_intersection>(PH_intersection(so.second.index,1.-so.second.dist),
												       PH_intersection(so.first.index,1.-so.first.dist)));
    for (auto so : intervals_shared) sym.intervals_shared.insert(sym.intervals_shared.begin(),
							   std::pair<PH_intersection, PH_intersection>(PH_intersection(so.second.index,1.-so.second.dist),
												       PH_intersection(so.first.index,1.-so.first.dist)));
    sym.eVec = -1.*eVec; sym.eInit = eInit + eVec;
    // not imported: evtx_aux, shared_intervals - to be phased out
    return sym;   
  }

  bool shared(double x, int index_ph=-1, double tolerance=1.e-5) {
    if (index_ph<0) {
      for (auto so : intervals_shared) {
	if ( x > so.first.dist-tolerance && x< so.second.dist+tolerance ) return true;
      }
    } else if (index_ph==0) {
      for (auto so : intervals_ph0) {
	if ( x > so.first.dist-tolerance && x< so.second.dist+tolerance ) return true;
      }
    } else if (index_ph==1) {
      for (auto so : intervals_ph1) {
	if ( x > so.first.dist-tolerance && x< so.second.dist+tolerance ) return true;
      }
    }
    return false;
  }
  bool sharedInterval( int i1, int i2, int ph=-1) {
    float d1, d2; int id1 =-1; int id2 = -1;
    for (auto vx : xx) {
      if (vx.index==i1) { id1 = i1; d1 = vx.dist; }
      if (vx.index==i2) { id2 = i2; d2 = vx.dist; }
    }
    if (id1 <0 || id2 < 0 ) return false;
    if ( d1 > d2 ) { float tmp = d1; d1 = d2; d2 = tmp; }
    if (ph==0) { for (auto si : intervals_ph0) if (d1 > si.first.dist-1.e-5 && d2< si.second.dist+1.e-5) return true; }
    else if (ph==1) { for (auto si : intervals_ph1) if (d1 > si.first.dist-1.e-5 && d2< si.second.dist+1.e-5) return true; }
    else { for (auto si : intervals_shared) if (d1 > si.first.dist-1.e-5 && d2< si.second.dist+1.e-5) return true; }
    return false;
  }
  void addSharedInterval( int v1, int v2, int ori = -1) {
    PH_intersection in(-1,0); PH_intersection out(-1,0);
    for (auto x : xx ) { if ( v1 == x.index ) in = x; if (v2 == x.index) out = x; }
    if (in.index<0 || out.index<0 ) { std::cout << "WARNING:something wrong with addSharedInterval" << std::endl; return; }
    if (ori == 0 ) {
      bool found = false; for (auto so : intervals_ph0) if (in.index==so.first.index && out.index==so.second.index) found = true;
      if (!found) intervals_ph0.push_back(std::pair<PH_intersection,PH_intersection>(in,out));
    }
    if (ori == 1 ) {
      bool found = false; for (auto so : intervals_ph1) if (in.index==so.first.index && out.index==so.second.index) found = true;
      if (!found) intervals_ph1.push_back(std::pair<PH_intersection,PH_intersection>(in,out));
    }
    if (ori < 0) {
      bool found = false; for (auto so : intervals_shared) if (in.index==so.first.index && out.index==so.second.index) found = true;
      if (!found) intervals_shared.push_back(std::pair<PH_intersection,PH_intersection>(in,out));
    }      
  }
  void printIntervals( int i1, int i2) {
    double d1, d2; int id1=-1; int id2 =-1;
    for (auto x : xx){
      if (x.index == i1) {id1 =i1; d1 = x.dist; }
      if (x.index == i2) {id2 =i2; d2 = x.dist; }
    }
    if (id1<0 || id2 <0) return;
    if (d1>d2) { id1 = i2; double tmp = d1; d1 = d2; id2 = i1; d2 = tmp; }    
    std::cout <<"intervals ph0:"; for (auto so : intervals_ph0) if ( so.first.dist >= d1 && so.first.dist <= d2
								     && so.second.dist >= d1 && so.second.dist <= d2)  std::cout <<"(" << so.first.index << "," <<so.second.index<<")";
    std::cout <<"intervals ph1:"; for (auto so : intervals_ph1) if ( so.first.dist >= d1 && so.first.dist <= d2
								     && so.second.dist >= d1 && so.second.dist <= d2)  std::cout <<"(" << so.first.index << "," <<so.second.index<<")";
    std::cout <<"intervals shared:"; for (auto so : intervals_shared) if ( so.first.dist >= d1 && so.first.dist <= d2
								     && so.second.dist >= d1 && so.second.dist <= d2)  std::cout <<"(" << so.first.index << "," <<so.second.index<<")";
  }
};

struct PH_loop{
  std::vector<size_t> vertices;
  std::vector<size_t> edges;
  int inner{-1}; int orientation{0}; bool duplicate{false};
  PH_loop(){};
  PH_loop(GPG_loop gpg_loop, int vertex_offset = 0, int edge_offset = 0 ) {
    for (auto iv : gpg_loop.vertices) vertices.push_back(iv+vertex_offset);
    for (unsigned int ie = gpg_loop.edge_loop.first; ie<= gpg_loop.edge_loop.second; ie++) edges.push_back(ie+edge_offset);
    orientation = 1;
  } 
};

struct PHF_vertex{
  int index{-1}; bool duplicate{false};
  std::vector<int> adj_edges;
  std::vector<PL_edgeflow> edgeflow;
  PHF_vertex(int id){ index=id; };
  void addFaceflow( std::pair<int,int> fflow ) {
    bool found = false; for ( auto ef : edgeflow ) if (fflow.first == ef.adj_face_flow.first && fflow.second == ef.adj_face_flow.second) found = true;
    if (!found) edgeflow.push_back(PL_edgeflow(fflow));   
  }
  void addEdgeflow( int f1, int f2 ) {
    bool found = false; for ( auto ef : edgeflow ) if ((f1==ef.incoming || f1 == ef.outgoing) && (f2==ef.incoming || f2==ef.outgoing)) found = true;
    if (!found) edgeflow.push_back(PL_edgeflow(f1,f2));   
  }
};

struct PHF_edge{
  std::pair<int,int>  endpoints{std::make_pair<int>(-1,-1)};   // index in m_vertices
  std::pair<int,int>  fp_ep{std::make_pair<int>(-1,-1)};       // index in fp_vtx;
  int generating_edge{-1};
  PHF_edge(std::pair<int,int> ep, int generating){ endpoints = ep; generating_edge = generating; }
};

struct PH_footprint{
  //std::vector<size_t> vertices;
  std::vector<PHF_vertex> fp_vtx;
  std::vector<PHF_edge> fp_edges;
  //std::vector<PHF_vertex> fp_vtx_so;    // vertices associated with self-overlap
  std::vector<size_t> edges;
  std::vector<size_t> non_oriented_edges;
  //std::vector<size_t> lines;
  std::vector<PH_loop> loops;
  PH_footprint(){};
  bool validate() {  // TODO resolve self-overlapping extension
    bool valid = true;
    for (auto iv : fp_vtx) {
      bool found = false; for (auto l : loops) { for (auto lv : l.vertices) if (lv == iv.index) found=true; }
      if (!found) { std::cout << "footprint failure: does not integrate vertex:" << iv.index<<std::endl; valid = false; }      
    }
    return valid;
  }
};

struct PH_plane{
  int index{-1};
  int index_ph{-1};
  bool merged{false};
  PH_footprint footprint;
  bool corrupted{false};
  std::vector<size_t> vtx_origin;
  std::vector<PH_loop> loop_origin;
  GeoTrf::Vector3D normal;
  std::vector<size_t> overlapping;
  std::vector<size_t> self_overlap;
  std::vector<size_t> vtx_shared;
  std::vector<PL_vertex> plane_vtx;
  std::vector<PL_edge> plane_edges;
  std::vector<PL_edge> plane_edges_overlap;
  std::vector<PL_ordered> loops_resolved;

  PH_plane(int ip, int ip_ph) { index = ip; index_ph = ip_ph;}
  bool selfOverlap(size_t ip) {
    for (auto jp : self_overlap) if (ip==jp) return true;
    return false;
  }
  bool overlap(size_t ip, size_t offset) {
    for (auto jp : overlapping) if (ip==jp%offset) return true;
    return false;
  }

};

class GPGManipulator
{
 public:
  // Constructor
  GPGManipulator(const GeoPolyhedronGeneric* phA, const GeoPolyhedronGeneric* phB, bool debugMode = false );

  GeoPolyhedronGeneric getBoolean(int modeBoolean) const;
  
 private:

  // mutable unsigned int m_counterNumerical = 0;
  double m_tolerance{1.e-5};
  // overlap offset
  int overlap_offset{1000};
  // cache input polyhedra
  const GeoPolyhedronGeneric* m_phA{nullptr};
  const GeoPolyhedronGeneric* m_phB{nullptr};
  // vertices
  std::vector<PH_vertex> m_vertices;
  // planes
  std::vector<PH_plane> m_planes;
  // edges
  std::vector<PH_edge> m_edges;
  // boolean operations ( intersection / subtraction / union )
  std::vector<GeoPolyhedronGeneric> m_booleans;

  // method to find (distance to) the intersection of a (polyhedron) edge with (another) polyhedron face plane
  // arguments : edge: (1) starting point, (2) endpoint-starting point, plane: (3) point , (4) normal
  double edgeFaceIntersection( GeoTrf::Vector3D eInit, GeoTrf::Vector3D edge, GeoTrf::Vector3D facePoint, GeoTrf::Vector3D faceNormal ) const;  

  // auxiliary method : input edges
  //std::vector<NPH_edge> collectEdges(std::vector<NPH_plane>& planes, std::vector<NPH_vertex>& vlog, bool debugMode = false ) const;

  // auxiliary method : intersections
  //void collectIntersections( bool debugMode );
  // auxiliary method : intersections
  //void collectEdgeIntersections(int ie, bool debugMode );

  //std::vector<NPL_line> evaluateVertexLogic(int plane_index, std::vector<NPH_vertex> vlog, std::vector<NPH_edge> edges,
  //					    std::vector<NPH_plane>& planes, std::vector<GeoTrf::Vector3D> vtx) const;

  bool insideFace(unsigned int plane_index, GeoTrf::Vector3D point, double precision = 1.e-5, bool debugMode = false) const {
    unsigned int nPA = m_phA->getNFaces();
    return (   plane_index < m_phA->getNFaces() ? m_phA->insideFace(plane_index,point, precision, debugMode) :
	       m_phB->insideFace(plane_index-nPA, point, precision, debugMode)  ) ;
  }

  bool inFace( unsigned int plane_index, unsigned int ivertex );
 
  bool intersectLines(GeoTrf::Vector3D A, GeoTrf::Vector3D a, GeoTrf::Vector3D B, GeoTrf::Vector3D b, double& da, double& db, double& d) const;
  
  GeoTrf::Vector3D areaVec( std::vector<size_t> loop ) const;

  bool plane_overlap( int ip1, int ip2) const;

  void collectEdgesInPlane(bool debugMode);

  void processPlanes(bool debugMode = false);

  void processBooleans(bool debugMode = false);

  bool filterVLog( PH_vertex iv, int ip) const;
  //PL_vertex filterActive( PH_vertex iv, int ip) const;

  void collectFootprints(bool debugMode);
  void addVxToFootprint(int iplane, int ivertex, int iedge);
  void addEdgeToFootprint(int iplane, int iedge);
  void processFootprint(int ip, bool debugMode = false);
  void collectPlaneEdges(bool debugMode);
  void collectPlaneLines(bool debugMode);
  PL_edge symmetrize( PL_edge line );
  PH_vlog vLogOnEdge(PH_vertex pv, int ie, bool shared=true);
  std::vector<int> filterLines(int ip, int ix ) const;
  void resolveSharedNative(int ie, int index_ph, bool debugMode = false);
  void addVertex2Line(int vertex, int line, int hitPlane);
  void mergeSharedIntervals(bool debugMode = false);
  void collectLineIntersections(int il);
  double distanceAlongEdge(PH_vertex iv, int ie);
  void makeLinePHF(int ip,int jp, std::vector<PHF_vertex>& vxOnLine);
  void addEdgeflowToFootprint(int iplane, int ivertex, PL_edgeflow ef);
  void mergeLineSharedInfo( int il);
  void processSharedOverlaps(int ip, int ov, bool debugMode = false);
  void processShared(int ip, bool shared, bool debugMode = false);
  void collectResolvedLoop(std::vector<int> ples, int iface, bool shared, int overlap);
  bool faceFlowCheck( int ivx, int iplane, int adj, int next, int overlap=-1, bool shared=true );
  bool edgeFlowCheck( int ivx, int iplane, int incoming, int outgoing, int overlap=-1, bool shared=true );
  void updateArrays(int ip, PL_ordered loop );
  bool resolve_edge_flow( int ip, std::vector<int> ples, bool shared, bool debugMode = false );
    
  std::vector<std::pair<int,PL_vlog> > tmp_vxloop;
  std::vector<PL_vertex> temp_vxloop;

  void printFace(int ip) const;
  void printFootprint(int ip) ;
  void printLoops(int ip) const;
  void printVLog( int iv, int ie=-1 ) const;
  void printEdgeFlow(int tmp_vtx, int iface) const;
  void printEdge(int ie) const;

};

#endif
