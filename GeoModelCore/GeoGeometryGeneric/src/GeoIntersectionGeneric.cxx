/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#include "GeoGeometryGeneric/GeoIntersectionGeneric.h"
#include <sys/types.h>
#include <cmath>
#include <iostream>

GeoIntersectionGeneric::GeoIntersectionGeneric (const GeoSurfaceGeneric sa, const GeoSurfaceGeneric sb) {

  if ( sa.type() == 0 && sb.type() == 0 ) findLine(sa,sb);
  else m_validCalculation = findCurve(sa,sb);

}

GeoIntersectionGeneric::GeoIntersectionGeneric(const GeoSurfaceGeneric sa, const GeoSurfaceGeneric sb, const GeoSurfaceGeneric sc) {

  if ( sa.type() == 0 && sb.type() == 0 ) findVertex( GeoIntersectionGeneric(sa,sb), sc);
  else if ( sb.type() == 0 && sc.type() == 0 ) findVertex( GeoIntersectionGeneric(sb,sc), sa);
  else findVertex( GeoIntersectionGeneric(sc,sa), sb);

}

GeoIntersectionGeneric::GeoIntersectionGeneric( const GeoLineGeneric al, const GeoSurfaceGeneric b ) {

  GeoVertexGenericIndex index( al.index(), b.index() );

  if ( al.type() == 0 && b.type() == 0 ) {
    m_validCalculation = linePlaneIntersection(index, al.refPoint(), al.refVector(), b.refPoint(), b.normal()); 
  } else if ( al.type() == 0 && b.type() > 0 ) {
    m_validCalculation = lineCurvedIntersection(index, al.refPoint(), al.refVector(), b); 
  } else if ( al.type() > 0 && b.type() == 0 ) {
    m_validCalculation = curvedLinePlaneIntersection(index, al, b); 
  } else if ( al.type() > 0 && b.type() > 0 ) {
    m_validCalculation = curvedLineCurvedIntersection(index, al, b);      
  }
  
}

GeoIntersectionGeneric::GeoIntersectionGeneric( const GeoLineGeneric al, const GeoLineGeneric bl ) {

  GeoVertexGenericIndex index( al.index(), (bl.index().top == al.index().top || bl.index().top == al.index().adj) ? bl.index().adj : bl.index().top );

  if ( al.type() == 0 && bl.type() == 0 ) {
    lineLineIntersection(index, al.refPoint(), al.refVector(), bl.refPoint(), bl.refVector()); 
  } else if ( al.type() == 0 ) {
    lineCurvedLineIntersection(index, al.refPoint(), al.refVector(), bl); 
  } else if ( bl.type() == 0 ) {
    index = GeoVertexGenericIndex( bl.index(), (al.index().top == bl.index().top || al.index().top == bl.index().adj) ? al.index().adj : al.index().top );
    lineCurvedLineIntersection(index, bl.refPoint(), bl.refVector(), al); 
  } else {
    std::cout << " VALID INTERSECTION calculable not calculated: curved line vs.curved line "<< al.type() << "," << bl.type() << std::endl;
    al.dumpInfo();
    bl.dumpInfo();
    m_validCalculation = false;
  }
  
}

// navigation mode
GeoIntersectionGeneric::GeoIntersectionGeneric( GeoTrf::Vector3D refPoint, GeoTrf::Vector3D vec, const GeoSurfaceGeneric b ) {

  if ( b.type() == 0 ) {
    linePlaneIntersection(GeoVertexGenericIndex(-1,-1,b.index()), refPoint, vec, b.refPoint(), b.normal()); 
  }
  else {
    m_validCalculation = lineCurvedIntersection(GeoVertexGenericIndex(-1,-1,b.index()), refPoint, vec, b); 
  }
}

// navigation mode
GeoIntersectionGeneric::GeoIntersectionGeneric( GeoTrf::Vector3D refPoint, GeoTrf::Vector3D vec, const GeoEdgeGeneric be ) {

  if ( be.line().type() == 0 ) {
    lineLineIntersection(GeoVertexGenericIndex(be.line().index().top,-1,be.line().index().adj), refPoint, vec, be.line().refPoint(), be.line().refVector(),0,true,be);
  } else {
    m_validCalculation = lineCurvedLineIntersection(GeoVertexGenericIndex(be.line().index().top,-1,be.line().index().adj), refPoint, vec, be.line());
  }

}


void GeoIntersectionGeneric::findVertex( GeoIntersectionGeneric xg, const GeoSurfaceGeneric sf) {
  
  if ( xg.line() && xg.line().get()->radius()<0 && sf.type()==0 ) {   // line intersecting plane
    GeoVertexGenericIndex index(xg.line().get()->index(), sf.index());
    linePlaneIntersection(index, xg.line().get()->refPoint(), xg.line().get()->refVector(), sf.refPoint(), sf.normal(), 0); 
  }

  if ( xg.lineBis() && xg.lineBis().get()->radius()<0 && sf.type()==0 ) {   // second line intersecting plane
    GeoVertexGenericIndex index(xg.lineBis().get()->index(), sf.index());
    linePlaneIntersection(index, xg.lineBis().get()->refPoint(), xg.lineBis().get()->refVector(), sf.refPoint(), sf.normal(), 1); 
  }

}

void GeoIntersectionGeneric::findLine(const GeoSurfaceGeneric sa, const GeoSurfaceGeneric sb) {

  if ( sa.type()==0 && sb.type()==0 ) {    // plane intersecting plane

    GeoTrf::Vector3D a = sa.normal();  GeoTrf::Vector3D A = sa.refPoint();
    GeoTrf::Vector3D b = sb.normal();  GeoTrf::Vector3D B = sb.refPoint();
    
    GeoTrf::Vector3D D = a.cross(b);   // line direction
    
    if ( D.norm() < m_tolerance )  {   // parallel planes ( a,b normalized )
    
      if ( std::abs((A-B).dot(a)) > m_tolerance ) return;     // no intersection
      m_surface = std::make_shared< GeoSurfaceGeneric > ( GeoSurfaceGeneric( sa ) );  // overlap : copies surface parameters internally
      return;
    }
    
    GeoTrf::Vector3D Dca = D.cross(a); //  (a x b) x a
    double Dcab = Dca.dot(b);
    
     GeoTrf::Vector3D point = A - (A-B).dot(b) / Dcab * Dca;   // intersection line defined as : tmp_point + z * D
    m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(sa.index(),sb.index()), point, D) ); 
    return;
  }
    
}

bool GeoIntersectionGeneric::findCurve(const GeoSurfaceGeneric sa, const GeoSurfaceGeneric sb) {

  // may not have an "easy" analytical solution - mark surfaces as candidates for subsequent polyhedrization
  if ( sa.type()>0 && sb.type()>0 ) {
    
    if (sa.normal().cross(sb.normal()).norm() < m_tolerance) {    // parallel
      double d0 = (sa.refPoint() - sb.refPoint()).cross(sb.normal()).norm();    // distance between axes
      if ( sa.type() == 1 && sb.type() == 1 ) {
	if ( d0 < m_tolerance && std::abs(sa.aux().radius - sb.aux().radius) < m_tolerance ) {
          m_surface = std::make_shared< GeoSurfaceGeneric >( GeoSurfaceGeneric( sa.index(), sa.refPoint(), sa.normal(), sa.type(), sa.aux(), sa.inverted() ) );
	  return true;
	} else if ( std::abs(sa.aux().radius - sb.aux().radius) > d0 ) return true;     // no intersection, valid solution
	else if ( sa.aux().radius + sb.aux().radius < d0 ) return true;     // no intersection, valid solution
        else {
	  std::cout << " VALID INTERSECTION calculable not calculated: parallel CYLINDER vs. CYLINDER " << std::endl;
	  sa.dumpInfo();
	  sb.dumpInfo();
	  return false;
	}
      } else if ( sa.type() == 1 || sb.type() == 1 ) {
        if (d0 < m_tolerance ) {
	  double rad = sa.type() == 1 ? sa.aux().radius : sb.aux().radius;
	  bool inverted = sa.inverted() || sb.inverted();
	  GeoTrf::Vector3D refLine = ( sa.type() == 2 ? sa.refPoint() : sb.refPoint() ) +
	    ( sa.type() == 2 ? sa.normal() : sb.normal() ) * rad / tan(  sa.type() == 2 ? sa.aux().angle : sb.aux().angle );
	  m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(sa.index(),sb.index()), refLine, sa.normal(),1, rad, inverted ) );
	  return true;
	}
      }
      std::cout << " VALID INTERSECTION calculable not calculated: parallel CURVED vs.CURVED "<< sa.type() << "," << sb.type() << std::endl;
      sa.dumpInfo();
      sb.dumpInfo();
      return false;

    } else {     // non parallel surfaces 

      // minimal distance between axes
      double d0 = (sa.refPoint() - sb.refPoint()).dot((sa.normal().cross(sb.normal())).normalized());
      if (sa.type() == 1 && sb.type() == 1) {
        if ( sa.aux().radius + sb.aux().radius < d0 ) return true;     // no intersection, valid solution
      } 
      std::cout << " VALID INTERSECTION calculable not calculated: CURVED vs.CURVED " << sa.type() << "," << sb.type() << std::endl;
      sa.dumpInfo();
      sb.dumpInfo();
      return false;
    }
    
  }

  const GeoSurfaceGeneric sc = sa.type()>0 ? sa : sb;
  const GeoSurfaceGeneric sp = sa.type()>0 ? sb : sa;

  double nn = sa.normal().dot(sb.normal() );

  if ( std::abs(nn) > 1.- m_tolerance ) {   //  top & bottom planes
    
    if ( sc.type() == 1 ) {
      m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(sa.index(),sb.index()), sp.refPoint().dot(sc.normal())*sc.normal(), sp.normal(),1, sc.radius(), sc.inverted() ) );
    }
    
    if ( sc.type() == 2 ) {
      double pref = sp.refPoint().dot(sc.normal());
      double cref = sc.refPoint().dot(sc.normal());
      double radius = (pref-cref)*tan(sc.angle());
      m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(sa.index(),sb.index()), sp.refPoint().dot(sc.normal())*sc.normal(), sp.normal(),1, radius, sc.inverted() ) );
    }

    m_line->dumpInfo();
    
    return true;
    
  } else if ( std::abs(nn) < m_tolerance ) { 

    double d0 = (sc.refPoint() - sp.refPoint()).dot(sp.normal());    // distance of curved axis from the plane

    if ( std::abs(d0) < m_tolerance) {   // phi sector bounds

      if ( sc.type() == 1) {
	GeoTrf::Vector3D rp1 = sc.refPoint() + sc.aux().radius * sc.normal().cross(sp.normal());
   	m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(sa.index(),sb.index()), rp1, sc.normal() ) );
	GeoTrf::Vector3D rp2 = sc.refPoint() - sc.aux().radius * sc.normal().cross(sp.normal());
   	m_double_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(sa.index(),sb.index()), rp2, sc.normal() ) );
      }
      if ( sc.type() == 2) {
	GeoTrf::Vector3D dir1 = cos(sc.aux().angle)*sc.normal() + sin(sc.aux().angle) * sc.normal().cross(sp.normal());
	GeoTrf::Vector3D rp1 = sc.refPoint() + dir1;    // any point beyond axis
   	m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(sa.index(),sb.index()), rp1, dir1 ) );

	GeoTrf::Vector3D dir2 = cos(sc.aux().angle)*sc.normal() - sin(sc.aux().angle) * sc.normal().cross(sp.normal());
	GeoTrf::Vector3D rp2 = sc.refPoint() + dir2;    // any point beyond axis
   	m_double_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(sa.index(),sb.index()), rp2, dir2 ) );
      }

      return true;
    }

    std::cout << " VALID INTERSECTION calculable not calculated: phi sector bounds " << sc.type() << "," << sp.type() << ":d0:" << d0 << std::endl;
    sc.dumpInfo();
    sp.dumpInfo();
    return false;

  } else {

    std::cout << " intersection of curved surfaces beyond simple case : to be replaced by polyhedrization " << std::endl;

    std::cout << " VALID INTERSECTION calculable ??? arbitrary orientation " << sa.type() << "," << sb.type() << std::endl;
    sa.dumpInfo(); sb.dumpInfo();
    return false;

  }

  std::cout << " VALID INTERSECTION of surfaces: why am I here? " << sa.type() << "," << sb.type() << std::endl;
  sa.dumpInfo(); sb.dumpInfo();
  return false;
	         
}

bool GeoIntersectionGeneric::curvedLineCurvedIntersection(GeoVertexGenericIndex index, const GeoLineGeneric cl , const GeoSurfaceGeneric sf) {

  // may not have an "easy" analytical solution - mark surfaces as candidates for subsequent polyhedrization
  
  if (cl.refVector().cross(sf.normal()).norm() < m_tolerance) {    // parallel
    double d0 = (cl.refPoint() - sf.refPoint()).cross(sf.normal()).norm();    // distance between axes
    if ( sf.type() == 1) {
      if ( d0 < m_tolerance && std::abs(cl.radius() - sf.aux().radius) < m_tolerance ) {
	m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(index.top,index.adj), cl.refPoint(), cl.refVector(), cl.type(), cl.radius(), cl.inverted()) );
	return true;
      }
      else if ( std::abs(cl.radius() - sf.aux().radius) > d0 ) return true;     // no intersection, valid solution
      else if ( cl.radius() + sf.aux().radius < d0 ) return true;     // no intersection, valid solution
      else {
	std::cout << " VALID INTERSECTION calculable not calculated: parallel curved line vs. CYLINDER " << std::endl;
	cl.dumpInfo(); sf.dumpInfo();
	return false;
      }
    }
    if ( sf.type() == 2) {
      if ( d0 < m_tolerance && std::abs(cl.radius() - tan(sf.aux().angle)*( cl.refPoint() - sf.refPoint()).dot(sf.normal())) < m_tolerance ) {
	m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(index.top,index.adj), cl.refPoint(), cl.refVector(), cl.type(), cl.radius(), cl.inverted()) );
	return true;
      } else return true;  // no intersection, valid solution
    }
  } else {
    // minimal distance between axes
    double d0 = (cl.refPoint() - sf.refPoint()).dot((cl.refVector().cross(sf.normal())).normalized());
    if (sf.type() == 1) {
      if ( cl.radius() + sf.aux().radius < d0 ) return true;     // no intersection, valid solution
      else {
	std::cout << " VALID INTERSECTION calculable not calculated: curved line vs. CYLINDER " << std::endl;
	cl.dumpInfo();
	sf.dumpInfo();
	return false;
      }
    }
    if ( sf.type() == 2) {
      std::cout << " VALID INTERSECTION calculable not calculated: curved line vs. CONE " << std::endl;
      cl.dumpInfo(); sf.dumpInfo();
      return false;
    }
  }
  return true;
}

bool GeoIntersectionGeneric::curvedLinePlaneIntersection(GeoVertexGenericIndex index, const GeoLineGeneric cl , const GeoSurfaceGeneric sf) {
  
  if (cl.refVector().cross(sf.normal()).norm() < m_tolerance) {    // parallel planes

    double d0 = (cl.refPoint() - sf.refPoint()).dot(sf.normal());    // distance between plane and ref point of the curve
    if ( std::abs(d0) < m_tolerance ) {
      m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(index.top,index.adj), cl.refPoint(), cl.refVector(), cl.type(), cl.radius(), cl.inverted()) );
      return true;
    }
    return true;   // no intersection, valid solution

  } else {
    double d0 = (cl.refPoint() - sf.refPoint()).dot(sf.normal());    // distance between plane and ref.point of the curve

    double ca = d0 / (cl.refPoint() - sf.refPoint()).norm(); 
    if (  cl.radius() < d0/sqrt(1.-ca*ca) ) return true;    // no intersection, valid calculation

    // use permutation to convert to PPC -> LC case
    
    std::cout << " VALID INTERSECTION calculable not calculated: curved line vs. PLANE " << std::endl;
    cl.dumpInfo();
    sf.dumpInfo();
    return false;
  }
  std::cout << "SHOULD not BE HERE: curved line vs. PLANE" << std::endl;
  return false;
}


bool GeoIntersectionGeneric::lineCurvedIntersection(GeoVertexGenericIndex index, GeoTrf::Vector3D eInit, GeoTrf::Vector3D eVec, const GeoSurfaceGeneric sf) {

  GeoTrf::Vector3D acn = eVec.cross(sf.normal());
  GeoTrf::Vector3D AO  = eInit - sf.refPoint();

  if (acn.norm() < m_tolerance ) {    // line parallel to surface axis
    double perp = sqrt( AO.dot(AO) - pow(AO.dot(sf.normal()),2));
    if ( sf.type() == 1) {
      if (std::abs( perp - sf.aux().radius) < m_tolerance )
	m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(index.top,index.adj), eInit, eVec) );
    }
    if ( sf.type() == 2) {
      double hz = perp / tan(sf.aux().angle);
      double dz = AO.dot(sf.normal());
      m_point = std::make_shared< GeoVertexGeneric>( GeoVertexGeneric( index, eInit + ( hz - dz ) * sf.normal() ) );
    }
    return true;
  }
  // closest approach to surface axis
  double d0 = AO.dot(acn.normalized());
  if (sf.type()==1 && d0 > sf.aux().radius ) return true;

  // one or two solutions
  GeoTrf::Vector3D an = eVec.dot(sf.normal()) * sf.normal();
  GeoTrf::Vector3D at = eVec - eVec.dot(sf.normal()) * sf.normal();
  GeoTrf::Vector3D AOt = AO - AO.dot(sf.normal()) * sf.normal();
  GeoTrf::Vector3D AOn = AO.dot(sf.normal()) * sf.normal();
  double atAO = AOt.dot(at);
  double anAO = AOn.dot(an);

  double p0; double p1; double p2;
  if (sf.type()==1 ) {
    p0 = AOt.dot(AOt) - pow(sf.aux().radius,2);
    p1 = 2*atAO;
    p2 = at.dot(at);
  }

  if (sf.type()==2) {
    if (std::abs( AO.dot(eVec) ) > AO.norm()*eVec.norm() - m_tolerance) {
      m_line = std::make_shared< GeoLineGeneric >( GeoLineGeneric( GeoEdgeGenericIndex(index.top,index.adj), eInit, eVec) );
      return true;
    }
    double tg2 = pow( tan(sf.aux().angle) , 2);
    p0 = AOt.dot(AOt) - tg2*AOn.dot(AOn);
    p1 = 2*(atAO - tg2*anAO);
    p2 = at.dot(at) - tg2*an.dot(an);
  }

  double D = p1 - 4*p2*p0;  if ( D < 0.) return true;

  if (index.dummy()) {   // navigation mode

    if ( std::abs(D)< m_tolerance ) m_navigationPoints.push_back( GeoNavigationPoint( eInit - 0.5*p1 / p2 * eVec , -0.5*p1/p2 , 0. , index ) );
    else {
      if ( 0.5 / p2 *(-p1 + sqrt(D)) < 0.5 / p2 *(-p1 - sqrt(D)) ) {
	m_navigationPoints.push_back( GeoNavigationPoint( eInit + 0.5 / p2 *(-p1 + sqrt(D)) * eVec , 0.5 / p2 *(-p1 + sqrt(D)) , sf.inverted() ? 1. : -1. , index ) );
	m_navigationPoints.push_back( GeoNavigationPoint( eInit + 0.5 / p2 *(-p1 - sqrt(D)) * eVec , 0.5 / p2 *(-p1 - sqrt(D)) , sf.inverted() ? -1. : 1. , index ) );
      } else {
	m_navigationPoints.push_back( GeoNavigationPoint( eInit + 0.5 / p2 *(-p1 + sqrt(D)) * eVec , 0.5 / p2 *(-p1 + sqrt(D)) , sf.inverted() ? -1. : 1. , index ) );
	m_navigationPoints.push_back( GeoNavigationPoint( eInit + 0.5 / p2 *(-p1 - sqrt(D)) * eVec , 0.5 / p2 *(-p1 - sqrt(D)) , sf.inverted() ? 1. : -1. , index ) );
      }
    }
    return true;
  }
  
  if ( std::abs(D)< m_tolerance)  m_point = std::make_shared< GeoVertexGeneric>( GeoVertexGeneric( index, eInit - 0.5*p1 / p2 * eVec  ) );
  else {
    m_point = std::make_shared< GeoVertexGeneric>( GeoVertexGeneric( index, eInit + 0.5 / p2 *(-p1 + sqrt(D)) * eVec  ) );
    m_double_point = std::make_shared< GeoVertexGeneric>( GeoVertexGeneric( index, eInit + 0.5 / p2 *(-p1 - sqrt(D)) * eVec  ) );
  }
 
  return true;
 
}

bool GeoIntersectionGeneric::linePlaneIntersection(GeoVertexGenericIndex index, GeoTrf::Vector3D eInit, GeoTrf::Vector3D eVec, GeoTrf::Vector3D point, GeoTrf::Vector3D normal, size_t num) {
    
  // scalars
  double en = eVec.dot(normal);
  double pen = ( point - eInit ).dot(normal);
  
  if (std::abs(en)/eVec.norm() < m_tolerance ) {   // line parallel to plane

    if ( std::abs(pen) < m_tolerance ) {    // line lies in plane
      if ( index.dummy() ) {
	m_navigationLines.push_back( GeoNavigationLine( index.hit ) );
	return true;
      }
      GeoEdgeGenericIndex lid( index.top, index.adj );
      std::shared_ptr<GeoLineGeneric> line = std::make_shared<GeoLineGeneric>( lid, eInit, eVec ); 
	if (num==1) m_double_line = line;
        else m_line = line;
    }
    return true;
  }

  double d = pen / en;  
  GeoTrf::Vector3D xyz = eInit + eVec * d;

  if ( index.dummy() ) {
    m_navigationPoints.push_back( GeoNavigationPoint( xyz, d, en, index ) );
    return true;
  }
  
  std::shared_ptr<GeoVertexGeneric> vtx = std::make_shared<GeoVertexGeneric>( index, xyz );
  if (num==1) m_double_point = vtx;
  else m_point = vtx;
  
  return true;
}

void GeoIntersectionGeneric::lineLineIntersection(GeoVertexGenericIndex index, GeoTrf::Vector3D aInit,
						  GeoTrf::Vector3D aVec, GeoTrf::Vector3D bInit, GeoTrf::Vector3D bVec,
						  size_t num, bool bound, const GeoEdgeGeneric edge) 
{
  // lines parametrization : aInit + aVec*da , bInit + bVec*db ; aVec,bVec define "units" of distances da, db
  // dab stands for the closest distance between lines in native [mm] units
  // edge carries the information needed to resolve flow (inside/outside) in the navigation mode

  // vectors
  GeoTrf::Vector3D nab = aVec.cross(bVec);

  if ( nab.norm() < m_tolerance ) {   // parallel lines

    GeoTrf::Vector3D vl = ( aInit - bInit ).cross(aVec);

    if (vl.norm() < m_tolerance ) {  // overlapping lines

      if ( index.dummy() ) {
	m_navigationLines.push_back( GeoNavigationLine( index.hit ) );
	return;
      }

      GeoEdgeGenericIndex lid( index.top, index.adj );
      std::shared_ptr<GeoLineGeneric> line = std::make_shared<GeoLineGeneric>( lid, aInit, aVec ); 
	if (num==1) m_double_line = line;
        else m_line = line;
    }
    return;      
  }
   
  // scalars
  double pab = ( aInit - bInit ).dot(nab);

  if ( std::abs( pab / nab.norm() ) > m_tolerance ) return;              // no intersection

  // crossing lines

  double ab = aVec.dot(bVec); double a2 = aVec.dot(aVec); double b2 = bVec.dot(bVec);
  double ABa = (aInit-bInit).dot(aVec);
  double ABb = (aInit-bInit).dot(bVec);

  double da, db;
  
  if (std::abs(ab)/sqrt(a2*b2) < 1.e-9 ) {   // to ensure sufficient precision
    da = -ABa / a2;
    db = ABb / b2;
  } else {
    da = (ABb*ab -b2*ABa) / (a2*b2 - ab*ab);
    db = (ABa + a2*da) / ab;
  }

  // sanity check 
  double dab = (aInit + da*aVec - bInit - db*bVec).norm() ;
  if ( std::abs(dab)  > m_tolerance ) std::cout << ":PROBLEM in LINE LINE intersection : mismatch in calculations" << std::endl;

  GeoTrf::Vector3D xyz = aInit + aVec * da;

  if ( index.dummy() ) {
    if ( bound && (db < -m_tolerance || db > 1.+m_tolerance ) ) return;
    double orientation = aVec.dot(edge.adjacentSf().normal());     // plane surface
    if ( edge.adjacentSf().type() == 1 ) {
      if ( (xyz + aVec - edge.adjacentSf().refPoint()).cross(edge.adjacentSf().normal()).norm() > edge.adjacentSf().aux().radius) orientation = +1.;
      else orientation = -1.;
      if (edge.adjacentSf().inverted()) orientation *= -1;
    } else if ( edge.adjacentSf().type() == 2 ) {
      orientation *= -1;   
      if (edge.adjacentSf().inverted()) orientation *= -1;
    }
    
    m_navigationPoints.push_back( GeoNavigationPoint( xyz, da , orientation , index ) );  
  }
  
  std::shared_ptr<GeoVertexGeneric> vtx = std::make_shared<GeoVertexGeneric>( index, xyz );

  if (num==1) m_double_point = vtx;
  else m_point = vtx;
  
}

bool GeoIntersectionGeneric::lineCurvedLineIntersection(GeoVertexGenericIndex index, GeoTrf::Vector3D aInit,
							GeoTrf::Vector3D aVec, const GeoLineGeneric lg) 
{
  GeoTrf::Vector3D acn = aVec.cross(lg.refVector());
  GeoTrf::Vector3D AO = aInit - lg.refPoint();
  
  if ( acn.norm() < m_tolerance ) { // line parallel to curve plane

    if ( std::abs(AO.dot(lg.refVector())) < m_tolerance ) {  // line laying in the plane

      if (lg.type()>1 )  {
	std::cout << " VALID intersection of line with curved line of type:" << lg.type() << " not coded" << std::endl;
	lg.dumpInfo();
	return false;
      }

      // closest approach to ref.point
      double d0 = AO.dot(acn.normalized());
      if ( d0 > lg.radius() ) return true;

      // distance to the point of closest approach
      double d = - AO.dot(aVec);

      // +- distance to curve intersection
      double rd = sqrt( pow(lg.radius(),2) - d0*d0 );

      if (index.dummy()) {   // navigation mode
	if ( rd < m_tolerance ) m_navigationPoints.push_back( GeoNavigationPoint( aInit + d * aVec , d , 0. , index ) );
	else {
	  // orientation to be derived from the context (curved surface inverted - or not) 
	  m_navigationPoints.push_back( GeoNavigationPoint( aInit + d * aVec - rd * aVec.normalized() , d - rd/aVec.norm() , lg.inverted() ? 1. : -1. , index ) );
	  m_navigationPoints.push_back( GeoNavigationPoint( aInit + d * aVec + rd * aVec.normalized() , d + rd/aVec.norm() , lg.inverted() ? -1. : 1. , index ) );
	}
        return true;
      }

      if ( rd < m_tolerance ) {
	m_point = std::make_shared< GeoVertexGeneric>( GeoVertexGeneric( index, aInit + d * aVec  ) );
      } else {
	m_point = std::make_shared< GeoVertexGeneric>( GeoVertexGeneric( index, aInit + d * aVec - rd * aVec.normalized() ) );
	m_double_point = std::make_shared< GeoVertexGeneric>( GeoVertexGeneric( index, aInit + d * aVec + rd * aVec.normalized() ) );
      }
      
    }
    
    return true;     // no intersection, valid calculation 

  } else {
    
    m_validCalculation = linePlaneIntersection( index, aInit, aVec, lg.refPoint(), lg.refVector() );
    
    if ( m_point ) {
      
      if (index.dummy()) {   // navigation mode
	if ( std::abs( ( m_point.get()->position() - lg.refPoint()).norm() - lg.radius() ) < m_tolerance )
	  m_navigationPoints.push_back( GeoNavigationPoint( m_point.get()->position() ,  (m_point.get()->position() - aInit).norm()/aVec.norm() , aVec.dot(lg.refVector()) , index ) );
	m_point = nullptr;  return m_validCalculation;
      }
      
      if ( std::abs( ( m_point.get()->position() - lg.refPoint()).norm() - lg.radius() ) > m_tolerance ) m_point = nullptr;
      
    }

    return m_validCalculation;

  }

}
