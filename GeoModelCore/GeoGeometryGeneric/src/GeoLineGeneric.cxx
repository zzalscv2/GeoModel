/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoGeometryGeneric/GeoLineGeneric.h"
#include <sys/types.h>
#include <cmath>
#include <iostream>

GeoLineGeneric::GeoLineGeneric(GeoEdgeGenericIndex index, GeoTrf::Vector3D point, GeoTrf::Vector3D vect, size_t type, double rad, bool inv )
 : m_index(index),
   m_point(point),
   m_vector(vect),
   m_lineType(type),
   m_radius(rad),
   m_inverted(inv)
{}

void GeoLineGeneric::dumpInfo() const {
  std::cout << "GeoLineGeneric info: index:" << m_index.top <<"," << m_index.adj << std::endl;
  std::cout << "      type,radius,inverted:" << m_lineType <<"," << m_radius <<"," << m_inverted << std::endl;
  std::cout << "                  refPoint:" << m_point.x() <<"," << m_point.y() << "," << m_point.z() << std::endl;
  std::cout << "                 refVector:" << m_vector.x() <<"," << m_vector.y() << "," << m_vector.z() << std::endl;
}






