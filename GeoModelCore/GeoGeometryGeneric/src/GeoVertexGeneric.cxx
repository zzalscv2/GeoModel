/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoGeometryGeneric/GeoVertexGeneric.h"
#include <sys/types.h>
#include <cmath>

GeoVertexGeneric::GeoVertexGeneric( GeoVertexGenericIndex index, GeoTrf::Vector3D position)
  : m_index (index),
    m_position ( position )
{}    

GS_vertex::GS_vertex( GeoVertexGeneric vx )
  : GeoVertexGeneric( vx.index(), vx.position() )
{}    


