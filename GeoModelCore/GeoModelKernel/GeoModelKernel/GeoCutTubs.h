/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOMODELKERNEL_GEOCUTTUBS_H
#define GEOMODELKERNEL_GEOCUTTUBS_H

#include "GeoModelKernel/GeoShape.h"
#include "GeoModelKernel/GeoTubs.h"

class GeoCutTubs : public GeoShape
{
 public:
    GeoCutTubs (double RMin, double RMax, double ZHalfLength, double SPhi, double DPhi, GeoTrf::Vector3D PLowNorm, GeoTrf::Vector3D PHighNorm);

  //    Returns the volume of the shape, for mass inventory.
  virtual double volume (int npoints = 0) const;

  //    Returns the bonding box of the shape.
  virtual void extent (double& xmin, double& ymin, double& zmin,
                       double& xmax, double& ymax, double& zmax) const;

  //    Returns true if the shape contains the point, false otherwise.
  virtual bool contains (double x, double y, double z) const;

  //    Returns the CUTTUBS shape type, as a string.
  virtual const std::string & type () const {
     return getClassType();
  }

  //    Returns the CUTTUBS shape type, as a coded integer.
  virtual ShapeType typeID () const {
     return getClassTypeID();
  }

  //    Returns false as TUBS is not a polyhedron.
  virtual bool isPolyhedron () const {
    return false;
  }

  //    Executes a GeoShapeAction.
  virtual void exec (GeoShapeAction *action) const;

  //    For type identification.
  static const std::string& getClassType () {
     return s_classType;
  }

  //    For type identification.
  static ShapeType getClassTypeID () {
     return s_classTypeID;
  }

  //    Minimum (inner) tube section radius.
  double  getRMin() const {
     return m_rMin;
  }

  //    Maximum (outer) tube section radius.
  double  getRMax () const {
     return m_rMax;
  }

  //    Tube section half-length in the z direction.
  double  getZHalfLength () const {
     return m_zHalfLength;
  }

  //    Starting angle of the tube section in radians.
  double  getSPhi () const{
     return m_sPhi;
  }

  //    Delta angle of the tube section in radians.
  double  getDPhi () const {
     return m_dPhi;
  }
    
  //    Delta angle of the tube section in radians.
  GeoTrf::Vector3D   getLowNorm () const {
        return m_pLowNorm;
  }
    
  //    Delta angle of the tube section in radians.
  GeoTrf::Vector3D  getHighNorm () const {
       return m_pHighNorm;
    }


 protected:
  virtual ~GeoCutTubs() = default;

 private:

  static const std::string s_classType;
  static const ShapeType s_classTypeID;

  double m_rMin{0.};
  double m_rMax{0.};
  double m_zHalfLength{0.};
  double m_sPhi{0.};
  double m_dPhi{0.};
  GeoTrf::Vector3D  m_pLowNorm{0., 0., 0.};
  GeoTrf::Vector3D  m_pHighNorm{0., 0., 0.};

};

#endif
