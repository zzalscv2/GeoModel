/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOGEOMETRYGENERIC_GEOSURFACEGENERIC_H
#define GEOGEOMETRYGENERIC_GEOSURFACEGENERIC_H

#include "GeoModelKernel/GeoDefinitions.h"

struct GeoEdgeGenericIndex{
  int top;
  int adj;
  GeoEdgeGenericIndex( int i1, int i2) {
    top = i1;
    adj = i2;
  }
};

struct GeoVertexGenericIndex{
  int top;
  int adj;
  int hit; 
  GeoVertexGenericIndex( int i1, int i2, int i3) {
    top = i1;
    adj = i2;
    hit = i3;
  }
  GeoVertexGenericIndex( GeoEdgeGenericIndex gegi, int i3) {
    top = gegi.top;
    adj = gegi.adj;
    hit = i3;
  }
  GeoVertexGenericIndex() { top = -1; adj = -1; hit = -1; }
  
  bool dummy() {
    if ( top < 0 || adj < 0 ) return true; // still carries info about hit surface
    return false;
  }
};

struct CurvedAuxiliary{
  double radius{-1.};
  double angle{-1.};
  double sPhi{0.};
  double dPhi{2*acos(-1.)};
  GeoTrf::Vector3D refPhi{GeoTrf::Vector3D(1.,0.,0.)};
  std::pair<int,int> planeBoundInfo{std::pair<int,int>(-1,-1)};     // to facilitate identification of boundary surfaces : index of curved surface + 0(top)/1(bottom)/2(low)/3(up) phi sector
  CurvedAuxiliary( size_t type, double par, double sphi, double dphi, GeoTrf::Transform3D::ConstLinearPart rot ) {
    if (type==1) radius = par;
    else if (type==2) angle = par;
    sPhi = sphi;
    dPhi = dphi;
    refPhi = rot * refPhi;
  }
  CurvedAuxiliary( size_t type, double par) {
    if (type==1) radius = par;
    else if (type==2) angle = par;
  }
  CurvedAuxiliary(std::pair<int,int> pb) {
    planeBoundInfo = pb;
  }
  CurvedAuxiliary() {}
};
  
class GeoSurfaceGeneric 
{
 public:
  //    Constructor for the GENERIC SURFACE
  //    type : 0 (plane), 1 (cylinder:aux=radius), 2 (cone:aux=angle[rad])
  GeoSurfaceGeneric ( int index, GeoTrf::Vector3D point, GeoTrf::Vector3D direction, size_t type = 0, CurvedAuxiliary = CurvedAuxiliary(), bool inverted = false);

  // default constructor
  GeoSurfaceGeneric(){}

  // onSurface method
  bool onSurface( GeoTrf::Vector3D xyz ) const;
  
  // inside ( on negative side w.r.t. normal, on Surface included )
  bool insideSurface( GeoTrf::Vector3D xyz ) const; 

  //    Returns the surface index
  size_t index() const { return m_index; }

  //    Sets the surface index
  void index( int i) { m_index = i; }

  //    Returns the surface type
  size_t type() const { return m_surfaceType; }

  //    Returns the surface normal / axis direction for curved
  GeoTrf::Vector3D normal() const { return m_direction; }

  //    Returns the ref.point / centre for curved
  GeoTrf::Vector3D refPoint() const { return m_point; }

  //   Return auxiliary information for curved surfaces
  CurvedAuxiliary aux() const { return m_aux; } 

  //    Returns the radius ( meaningful for cylinder only )
  double radius() const { return m_aux.radius; }

  //    Returns the opening angle ( meaningful for cone only )
  double angle() const { return m_aux.angle; }

  //    Returns the orientation ( true if curved inwards )
  double inverted() const { return m_inverted; }

  //    Print info
  void   dumpInfo() const;

  virtual ~GeoSurfaceGeneric() = default;
  
 protected:

  size_t m_index{0};
  size_t m_surfaceType{0};
  GeoTrf::Vector3D m_point{GeoTrf::Vector3D(0.,0.,0.)};
  GeoTrf::Vector3D m_direction{GeoTrf::Vector3D(0.,0.,1.)};
  CurvedAuxiliary m_aux;
  bool   m_inverted{false};

  double m_tolerance{1.e-5};
};

#endif
