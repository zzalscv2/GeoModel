/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GEOGEOMETRYGENERIC_GEOSHAPETRANSLATOR_H
#define GEOGEOMETRYGENERIC_GEOSHAPETRANSLATOR_H

#include "GeoGeometryGeneric/GeoShapeGeneric.h"
#include "GeoModelKernel/GeoDefinitions.h"
#include "GeoModelKernel/GeoShape.h"

struct zR_input{
  double z;
  double rOut;
  double rInn;
  zR_input( double zIn, double rmax, double rmin ) {
    z = zIn; rOut = rmax; rInn = rmin;
  }
};

class GeoShapeTranslator 
{
 public:
  //    Helper class for the GEO/GENERIC SHAPE conversion
  //    controls global indexing of surfaces / edges / vertices 
  //     
  GeoShapeTranslator(){}

  const GeoShapeGeneric  translateToGeneric(const GeoShape* gs, const GeoTrf::Transform3D& trf = GeoTrf::Transform3D::Identity(), int polyhedrize = -1 );
  
 private:

  const GeoShapeGeneric translatePrimaryNumbers(const GeoShape* gs, const GeoTrf::Transform3D& trf, int polyhedrize);
  const GeoShapeGeneric translateCurved(const GeoShape* gs, const GeoTrf::Transform3D& trf, int polyhedrize );
  const GeoShapeGeneric translateCurvedElement(std::vector<zR_input> zR, double sPhi, double dPhi, const GeoTrf::Transform3D& trf, int polyhedrize );
  const GeoShapeGeneric boolean( const GeoShapeGeneric gsga, const GeoShapeGeneric gsgb, int mode ) { return GeoShapeGeneric(); }    // TODO
  void getShapeDefinition(const GeoShape* shape, double& hz, std::vector< GeoTrf::Vector3D>& vtx_top );
  void getShapeDefinition(const GeoShape* shape, double& hz, std::vector< GeoTrf::Vector3D>& vtx_top, std::vector< GeoTrf::Vector3D>& vtx_bottom );
  bool topSymBottom(const GeoShape* gs ) const;
  bool curved(const GeoShape* gs ) const;

 protected:

  std::vector< GeoSurfaceGeneric >        m_surfaces;     // global indexing
  std::vector< GeoVertexGeneric >              m_vertices;     // global indexing

  double m_tolerance{1.e-5};

};

#endif
