/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoGeometryGeneric/GeoSurfaceGeneric.h"
#include <sys/types.h>
#include <cmath>
#include <iostream>


GeoSurfaceGeneric::GeoSurfaceGeneric ( int index, GeoTrf::Vector3D point, GeoTrf::Vector3D direction, size_t type, CurvedAuxiliary aux, bool inverted )
  : m_index (index)
  , m_point (point)
  , m_direction (direction)
  , m_surfaceType (type)
  , m_aux(aux) 
  , m_inverted (inverted)
{
  if (m_direction.norm() != 1 ) m_direction = m_direction / m_direction.norm();
}

// on surface
bool GeoSurfaceGeneric::onSurface( GeoTrf::Vector3D xyz ) const {
  
  if ( m_surfaceType == 0 ) {
    if ( std::abs(( xyz - m_point ).dot(m_direction)) < m_tolerance ) return true;
  }

  if ( m_surfaceType == 1 ) {
    if ( std::abs(( xyz - m_point ).cross(m_direction).norm() - m_aux.radius) < m_tolerance ) return true;
  }

  if ( m_surfaceType == 2 ) {
    if ( std::abs(( xyz - m_point ).cross(m_direction).norm()/( xyz - m_point ).norm() - std::sin(m_aux.angle)) < m_tolerance ) return true;
  }

  return false;
}
  
// inside ( on negative side w.r.t. normal, on Surface included )
bool GeoSurfaceGeneric::insideSurface( GeoTrf::Vector3D xyz )  const {

  if ( m_surfaceType == 0 ) {
    if ( ( xyz - m_point ).dot(m_direction) < -m_tolerance ) return true;
  }

  if ( m_surfaceType == 1 ) {
    if ( ( xyz - m_point ).cross(m_direction).norm() <= m_aux.radius+m_tolerance ) return true;
  }

  if ( m_surfaceType == 2 ) {
    if ( ( xyz - m_point ).cross(m_direction).norm()/( xyz - m_point ).norm() <= std::sin(m_aux.angle) ) return true;
  }

  return false;
}

// dump info 
void GeoSurfaceGeneric::dumpInfo() const {

  std::cout << "GeoGenericSurface info: index:" << index() <<" :type:" << type() << std::endl;
  std::cout << "                    :refPoint(" << m_point.x()<<"," <<m_point.y() <<"," << m_point.z()
	    <<"): normal(" << m_direction.x()<<"," << m_direction.y() <<"," << m_direction.z()<<")" << std::endl;
  if (type()==0 && aux().planeBoundInfo.first>=0 )
                 std::cout << "               aux: planeBound:" << aux().planeBoundInfo.first << ":bound type:" << aux().planeBoundInfo.second << std::endl; 
  if (type()==1) std::cout << "                  aux:  radius:" << radius() << ":inverted:" << inverted() << std::endl; 
  if (type()==2) std::cout << "                   aux:  angle:" << angle() << ":inverted:" << inverted() << std::endl; 

}


