/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOMODELKERNEL_GEOMODELKERNEL_H
#define GEOMODELKERNEL_GEOMODELKERNEL_H

/**
 * @class: GeoPolyhedronGeneric
 *
 * @brief This shape represents a generic polyhedron, described by an array of vertices
 *  and faces defined by a set of ordered vertices
 */

#include <vector>
#include "GeoModelKernel/GeoShape.h"

typedef std::vector<size_t> vtx_loop;
typedef std::pair<int,int> vtx_pair;
typedef std::pair<int,int> face_pair;

struct GPG_edge{
  vtx_pair  endpoints{std::make_pair<int>(-1,-1)};
  int       face_index{-1};   // adjacent face where vertex ordering respected : access to the other face through edge_inverse
  int       edge_inverse{-1};   // mirrored
  int       loop_index{0};      // loop info
  // constructor 
  GPG_edge(vtx_pair ep, int plane_index, int loop_id = 0){ endpoints = ep; face_index = plane_index; loop_index = loop_id; } 
};

struct GPG_loop{
  vtx_loop vertices;
  int     inverted{-1};   // inverted orientation ( positive value indicates index of outer loop )
  std::pair<int,int> edge_loop;  // stores the index range of (ordered) associated edges in edge vector
  GPG_loop( vtx_loop vtx, int inner = -1 ){ vertices = vtx; inverted = inner; } 
};

struct GPG_face{
  std::vector<GPG_loop> loops;
  size_t gsg{0};    // to follow primary surface count in the (de)polyhedrization
  GPG_face(){}
  GPG_face(std::vector<GPG_loop> ll) { loops = ll; }
};

class GeoPolyhedronGeneric : public GeoShape {
 public:
  // Default constructor 
  GeoPolyhedronGeneric(){};

  // Constructor 
  GeoPolyhedronGeneric(const GeoShape*, const GeoTrf::Transform3D& trf = GeoTrf::Transform3D::Identity(), int polyhedrize = 0);

  // Copy constructor
  GeoPolyhedronGeneric(const GeoPolyhedronGeneric& gpg); 

  //    Returns the volume of the shape, for mass inventory
  virtual double volume() const;

  //    Returns the bounding box of the shape
  virtual void extent (double& xmin, double& ymin, double& zmin,
                       double& xmax, double& ymax, double& zmax) const;

  //    Returns true if the shape contains the point, false otherwise.
  virtual bool contains (double x, double y, double z) const;

  //    Returns true if the shape contains the point, false otherwise.
  virtual bool contains (GeoTrf::Vector3D point, double precision = 1.e-6, bool debugMode = false) const;

  //std::vector<std::pair<int,double> > intersectionWithLine( GeoTrf::Vector3D point, GeoTrf::Vector3D probe, double precision = 1.e-6,  bool debugMode = false ) const;

  //    Returns the shape type, as a string
  virtual const std::string& type() const {
    return getClassType();
  }

  //    Returns the shape type, as a coded integer
  virtual ShapeType typeID() const{
    return getClassTypeID();
  }

  //    For type identification
  static const std::string& getClassType() {
    return s_classType;
  }

  //    For type identification
  static ShapeType getClassTypeID() {
    return s_classTypeID;
  }

  //    Executes a GeoShapeAction
  virtual void exec(GeoShapeAction *action) const;

  // Define vertices 
  void addVertices(std::vector<GeoTrf::Vector3D> vertices, GeoTrf::Transform3D transform = GeoTrf::Transform3D::Identity());

  //    Add another facet to the polyhedron. A minimum of four
  //    faces are required to create a valid solid.
  void addFace(std::vector<size_t> face, int inner = -1, size_t index = 0);   // to be converted into single-loop new face
  void addFace(unsigned int index, std::vector<size_t> face, int inner = -1);   // adding a loop to existing face
  void addFace(GPG_face, size_t index = 0);     // new multi-loop face  

  // operation needed for dummy intersections  
  void removeFace(unsigned int i); 
    
  // normals can be uploaded or calculated 
  void addNormal(GeoTrf::Vector3D n, GeoTrf::Transform3D transform = GeoTrf::Transform3D::Identity());

  // finalize GPG 
  void construct(bool debugMode = false);

  //    Returns the number of vertices of the polyhedron
  unsigned int getNVertices() const { return m_Vertices.size(); }

  //    Returns the number of (boundary) faces of the polyhedron
  unsigned int getNFaces() const { return m_Faces.size(); }

  //    Returns the number of (boundary) faces of the polyhedron
  unsigned int getNFacesUnpolyhedrized() const {
    unsigned int nup = 0;
    for (unsigned int i = 0; i< m_Faces.size(); i++) {
      if (m_Faces[i].gsg < 1) nup++;
      else {
	bool found = false; for (unsigned int j = 0; j<i; j++) if (m_Faces[j].gsg == m_Faces[i].gsg) found = true;
	if (!found) nup++;
      }
    }
    return nup;
  }

  //  check of the hermeticity of the polyhedron (all edge need to be mirrored), plus at least four faces required, false otherwise
  bool isValid ( bool debugMode = false) const;

  void setStatus( int status) { m_status = status;}
  int getStatus() const { return m_status; }  

  //    Returns coordinates of the specified vertex
  GeoTrf::Vector3D getVertex(unsigned int i) const {
    return m_Vertices.at(i);
  }

  //    Returns definition of the specified face
  GPG_face getFace(unsigned int i) const {
    return m_Faces.at(i);
  }

  //    Returns all edges with information about associated faces
  std::vector<GPG_edge> getEdges() const {
    return m_edges;
  }

  //    Returns set of edges belonging to face ( may contain multiple loops ) 
  std::vector<int> getEdges(unsigned int ip) const;
  
  // for debugging
  std::vector<GPG_edge> getMissingEdges() const;

  //  return normal ( pointing outwards )
  GeoTrf::Vector3D faceNormal(unsigned int i) const;

  //  true for point laying on the face
  bool insideFace(unsigned int i, GeoTrf::Vector3D point, double precision = 1.e-6, bool debugMode = false) const;

  GeoTrf::Vector3D getRefPoint(int face = -1) const;

  int getOrigin() const;
  void setOrigin( int );

  void cleanAfterBooleanOperation();

  void debugPH() const;
  void printFace(unsigned int ip) const;
  
  virtual ~GeoPolyhedronGeneric() = default;
protected:

 private:
  static const std::string s_classType;
  static const ShapeType s_classTypeID;
  GeoTrf::Transform3D m_transform{GeoTrf::Transform3D::Identity()};
  // mandatory inputs
  std::vector<GeoTrf::Vector3D> m_Vertices{};
  std::vector<GPG_face> m_Faces{};
  // derived information
  std::vector<GPG_edge> m_edges{};
  GeoTrf::Vector3D m_cog{GeoTrf::Vector3D(0.,0.,0.)};
  double m_span{0.};
  std::vector<GeoTrf::Vector3D> m_face_cog;
  std::vector<double> m_face_span;
  mutable std::vector<GeoTrf::Vector3D> m_Normals{};
  // for debugging
  std::vector<int> m_missing_inverted_edges{};

  bool intersectLines(GeoTrf::Vector3D A, GeoTrf::Vector3D a, GeoTrf::Vector3D B, GeoTrf::Vector3D b, double& da, double& db, double& dx) const;

  // fill edges and check validity
  void fillEdges();

  // fill reference span for volume and face : run automatically for transcript from GeoShape
  void fillSpans();

  // retrieve cached span value
  double getRefSpan(int face = -1) const;

  // for validation purpose
  GeoTrf::Vector3D areaLoop(vtx_loop loop) const;

  // for debugging purposes
  int m_origin{-1};
  bool m_allowInnerLoops{false};

  // status : -1 unchecked, 0 valid (may be empty), 1 non-polyhedrized component, 2 failure to construct
  int m_status{-1};
  
};

#endif
