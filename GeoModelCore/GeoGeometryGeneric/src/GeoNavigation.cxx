/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoGeometryGeneric/GeoNavigation.h"
#include <sys/types.h>
#include <cmath>
#include <iostream>

GeoBoundInterval::GeoBoundInterval( std::pair< GeoNavigationPoint, GeoNavigationPoint > endpoints, GeoEdgeGenericIndex index )
  : m_endpoints( endpoints )
   ,m_index( index )
{}

void GeoNavigationLine::resolveIntervals() {


  // loop over points and known intervals to identify bound points 
  bool toAssign = false;         // if true, there are loose points to integrate
  for (unsigned int ix = 0; ix < m_points.size(); ix++) { GeoNavigationPoint x = m_points[ix];
    double d = x.distance(); 
    int matching = 0;
    if ( x.orientation() < -m_tolerance ) matching = -1;
    else if ( x.orientation() > m_tolerance ) matching = +1;
    for ( auto iv : m_intervals ) {
      if ( std::abs(iv.endpoints().first.distance() - d) < m_tolerance ) matching = 2;
      else if ( std::abs(iv.endpoints().second.distance() - d) < m_tolerance ) matching = 3;
    }
    m_points[ix].setFlow(matching);
    if (matching<2)  toAssign = true;
  }
  
  if (!toAssign ) { // TODO: merge overlapping intersections to update vertex log
    
    return;
  }
  
  // loop over intervals to complete the sequence of points
  for (unsigned int ii=0; ii < m_intervals.size(); ii++)  { GeoBoundInterval iv = m_intervals[ii]; 
    bool in = false; bool out = false;
    for ( auto x : m_points ) {
      double d = x.distance();
      if ( std::abs(iv.endpoints().first.distance() - d) < m_tolerance ) in = true;
      else if ( std::abs(iv.endpoints().second.distance() - d) < m_tolerance ) out = true;
    }
    if (!in ) { GeoNavigationPoint p1 = m_intervals[ii].endpoints().first; p1.setFlow(2); addPoint(p1); }
    if (!out ) { GeoNavigationPoint p2 = m_intervals[ii].endpoints().second; p2.setFlow(3); addPoint(p2); }      
  }

  // loop again to check ordering
  std::vector<GeoNavigationPoint>::iterator it = m_points.begin();
  int flowCurr = (*it).flow();
  double dCurr = (*it).distance();
  if ( flowCurr > 0 && m_points.size()>1 ) {
    if ( std::abs((*it).distance()-(*(it+1)).distance()) < m_tolerance && (*(it+1)).flow() < 0 )  {     // swap needed
      GeoNavigationPoint tmp = *it; (*it) = (*(it+1)); (*(it+1)) = tmp;
      (*it) = GeoNavigationPoint((*it).position(),(*it).distance(),(*(it+1)).orientation(),(*(it+1)).index());
      (*(it+1)) = GeoNavigationPoint((*(it+1)).position(),(*(it+1)).distance(),tmp.orientation(),tmp.index());
    }
  }
  it++;
  while (it != m_points.end() ) {
    if ( (*it).distance() > dCurr + m_tolerance && (*it).flow() == flowCurr  ) {     // mismatch in ordering
      if ( it+1 != m_points.end() && std::abs((*it).distance()-(*(it+1)).distance()) < m_tolerance && (*(it+1)).flow() != flowCurr )  {     // swap needed
	GeoNavigationPoint tmp = *it; (*it) = (*(it+1)); (*(it+1)) = tmp;
	(*it) = GeoNavigationPoint((*it).position(),(*it).distance(),(*(it+1)).orientation(),(*(it+1)).index());
	(*(it+1)) = GeoNavigationPoint((*(it+1)).position(),(*(it+1)).distance(),tmp.orientation(),tmp.index());
      }
    }
    dCurr = (*it).distance();
    flowCurr = (*it).flow();
    it++;
  }

  if ( std::abs(m_points.front().distance()-m_points.back().distance()) < m_tolerance ) {
    addInterval( std::pair<GeoNavigationPoint, GeoNavigationPoint> (m_points[0],m_points[0]), GeoEdgeGenericIndex(index(),-1) );
    for (unsigned int i=0; i< m_points.size(); i++) m_points[i].setFlow(4);     // single point interval
  }

  // loop to remove overlaps
  it = m_points.begin();
  while (it != m_points.end() ) {
    if ( it == m_points.begin() ) it++;
    else if ( std::abs((*it).distance()-(*(it-1)).distance()) < m_tolerance && (*it).flow()==(*(it-1)).flow() ) {
      m_points.erase(it); it = m_points.begin();
    } else it++;
  }
  
  // match remaining points
  std::pair<int,int> openInterval(-1,-1);
  for (unsigned int ix = 0; ix < m_points.size(); ix++) {
    if ( m_points[ix].flow()>3) continue;
    if ( m_points[ix].flow() >= 0 ) {
      if ( openInterval.first >= 0  ) {
      	openInterval.second = ix;
      }
    } else if ( m_points[ix].flow() < 0 ) {
      
      if ( openInterval.first < 0 )  openInterval.first = ix;
      else if ( openInterval.second >= 0 ) {
	if ( m_points[openInterval.first].flow()<2) m_points[openInterval.first].setFlow(2);
	if ( m_points[openInterval.second].flow()<2) m_points[openInterval.second].setFlow(3);

	std::vector<GeoBoundInterval>::iterator iti = m_intervals.begin();
	while (iti != m_intervals.end() && m_points[openInterval.first].distance() > (*iti).endpoints().first.distance() ) iti++;
	GeoBoundInterval gbi(std::pair<GeoNavigationPoint, GeoNavigationPoint> (m_points[openInterval.first],m_points[openInterval.second]),
			     GeoEdgeGenericIndex(index(),-1) );
	m_intervals.insert(iti,gbi);
	openInterval= std::pair<int,int>(ix,-1);
      } 
    }    
  }
  if ( openInterval.first>=0 && openInterval.second>=0 ) {
    if ( m_points[openInterval.first].flow()<2) m_points[openInterval.first].setFlow(2);
    if ( m_points[openInterval.second].flow()<2) m_points[openInterval.second].setFlow(3);
    std::vector<GeoBoundInterval>::iterator iti = m_intervals.begin();
    while (iti != m_intervals.end() && m_points[openInterval.first].distance() > (*iti).endpoints().first.distance() ) iti++;
    GeoBoundInterval gbi(std::pair<GeoNavigationPoint, GeoNavigationPoint> (m_points[openInterval.first],m_points[openInterval.second]),
			 GeoEdgeGenericIndex(index(),-1) );
    m_intervals.insert(iti,gbi);
    openInterval= std::pair<int,int>(-1,-1);
  }
  
  // verify result
  bool isProblematic = false;
  for ( auto x : m_points ) if ( x.flow() < 2) isProblematic = true;
  if (openInterval.first >= 0 && openInterval.second<0 ) isProblematic = true;
  
  if (isProblematic) {
    std::cout << "PROBLEM: resolve intervals:dump points:" << std::endl;
    for ( auto p : m_points) p.dumpInfo();
  }
  
}    

bool GeoNavigationLine::inside( double dist) {      // the method relies on input value being expressed in units of probe vector

  // first call triggers interval resolution
  if (!m_resolved) resolveIntervals();

  for ( auto xint : m_intervals ) {
    if ( dist >= xint.endpoints().first.distance() && dist <= xint.endpoints().second.distance() ) return true;
  }
  
  return false; 

}

void GeoNavigationLine::addPoint( GeoNavigationPoint x ) {

  std::vector<GeoNavigationPoint>::iterator it = m_points.begin();
  while ( it != m_points.end() && x.distance() > (*it).distance() ) it++;

  if ( it != m_points.end() && (x.position() - (*it).position()).norm() < m_tolerance) {
    if ( x.index().top == (*it).index().top && x.index().adj == (*it).index().adj && x.index().hit == (*it).index().hit ) return;
  }
  
  m_points.insert(it,x);

  m_resolved = false;

}

void GeoNavigationLine::addInterval( std::pair<GeoNavigationPoint, GeoNavigationPoint> xx , GeoEdgeGenericIndex index ) {

  std::vector<GeoBoundInterval>::iterator it = m_intervals.begin();
  while ( it != m_intervals.end() && xx.first.distance() >= (*it).endpoints().second.distance() ) it++;

  // todo : double insert possible ?
  addPoint( xx.first); addPoint( xx.second);
  m_intervals.insert(it,GeoBoundInterval(xx,index));
  
  m_resolved = false;

}

void GeoNavigationLine::addInterval( GeoBoundInterval gbi ) {

  std::vector<GeoBoundInterval>::iterator it = m_intervals.begin();
  while ( it != m_intervals.end() && gbi.endpoints().first.distance() >= (*it).endpoints().second.distance() ) it++;

  // todo : double insert possible ?
  m_intervals.insert(it, gbi);
  
  m_resolved = false;

}

void GeoNavigationLine::addLine( GeoNavigationLine l ) {

  for ( auto bi : l.intervals() ) addInterval( bi );
  for ( auto np : l.points() ) addPoint( np );

  m_resolved = false;

}

 void GeoNavigationPoint::dumpInfo() const {
   std::cout <<"GeoNavigationPoint distance,orientation,flow:" << m_distance <<"," << m_orientation <<"," << m_flow << std::endl;
 }
