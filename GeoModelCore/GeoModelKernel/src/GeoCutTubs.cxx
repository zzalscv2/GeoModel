/*
 Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#include "GeoModelKernel/GeoCutTubs.h"
#include "GeoModelKernel/GeoShapeAction.h"
#include "GeoModelKernel/Units.h"
#include <cmath>

const std::string GeoCutTubs::s_classType = "CutTubs";
const ShapeType GeoCutTubs::s_classTypeID = 0x25;

GeoCutTubs::GeoCutTubs (double RMin, double RMax, double ZHalfLength, double SPhi, double DPhi, GeoTrf::Vector3D PLowNorm, GeoTrf::Vector3D PHighNorm)
: m_rMin (RMin)
, m_rMax (RMax)
, m_zHalfLength (ZHalfLength)
, m_sPhi (SPhi)
, m_dPhi (DPhi)
, m_pLowNorm (PLowNorm)
, m_pHighNorm (PHighNorm)
{}


double GeoCutTubs::volume (int) const
{
    constexpr int nphi = 200, nrho = 100;
    
    // get parameters
    double rmin = getRMin();
    double rmax = getRMax();
    double dz   = getZHalfLength();
    double sphi = getSPhi();
    double dphi = getDPhi();
    
    // calculate volume
    double volume = dz*dphi*(rmax*rmax - rmin*rmin);
    if (dphi < GeoModelKernelUnits::twopi) // make recalculation
    {
        // set values for calculation of h - distance between
        // opposite points on bases
        GeoTrf::Vector3D nbot = getLowNorm();
        GeoTrf::Vector3D ntop = getHighNorm();
        double nx = nbot.x()/nbot.z() - ntop.x()/ntop.z();
        double ny = nbot.y()/nbot.z() - ntop.y()/ntop.z();
        
        // compute volume by integration
        double delrho = (rmax - rmin)/nrho;
        double delphi = dphi/nphi;
        volume = 0.;
        for (int irho=0; irho<nrho; ++irho)
        {
            double r1  = rmin + delrho*irho;
            double r2  = rmin + delrho*(irho + 1);
            double rho = 0.5*(r1 + r2);
            double sector = 0.5*delphi*(r2*r2 - r1*r1);
            for (int iphi=0; iphi<nphi; ++iphi)
            {
                double phi = sphi + delphi*(iphi + 0.5);
                double h = nx*rho*std::cos(phi) + ny*rho*std::sin(phi) + 2.*dz;
                volume += sector*h;
            }
        }
    }
    return volume;
}

void GeoCutTubs::extent (double& xmin, double& ymin, double& zmin,
                         double& xmax, double& ymax, double& zmax) const
{
    GeoShape::diskExtent(m_rMin, m_rMax, m_sPhi, m_dPhi, xmin, ymin, xmax, ymax);
    zmin =-m_zHalfLength;
    zmax = m_zHalfLength;
}

bool GeoCutTubs::contains (double x, double y, double z) const
{
    GeoTrf::Vector3D point = GeoTrf::Vector3D(x,y,z);
    GeoTrf::Vector3D vZ = GeoTrf::Vector3D(0,0,m_zHalfLength);
    bool kInside=true;
    bool kSurface=true; //TODO: Is a point on the surface to be considered inside?
    bool kOutside=false;
    
    bool in = kInside;

    // Check the lower cut plane
    //
    double zinLow =(point+vZ).dot(m_pLowNorm);
    if (zinLow > GeoModelKernelUnits::m_CarTolerance)  { return kOutside; }

    // Check the higher cut plane
    //
    double zinHigh = (point-vZ).dot(m_pHighNorm);
    if (zinHigh > GeoModelKernelUnits::m_CarTolerance)  { return kOutside; }

    // Check radius
    //
    double r2 = point.x()*point.x() + point.y()*point.y() ;

    double tolRMin = m_rMin - GeoModelKernelUnits::m_RadTolerance;
    double tolRMax = m_rMax + GeoModelKernelUnits::m_RadTolerance;
    if ( tolRMin < 0 )  { tolRMin = 0; }

    if (r2 < tolRMin*tolRMin || r2 > tolRMax*tolRMax) { return kOutside; }

    // Check Phi cut
    //
    //if(!fPhiFullCutTube)
    //{
      if ((tolRMin == 0) && (std::fabs(point.x()) <= GeoModelKernelUnits::m_CarTolerance)
                         && (std::fabs(point.y()) <= GeoModelKernelUnits::m_CarTolerance))
      {
        return kSurface;
      }

        double phi0 = std::atan2(point.y(),point.x());
        double phi1 = phi0 - GeoModelKernelUnits::twopi;
        double phi2 = phi0 + GeoModelKernelUnits::twopi;

      in = kOutside;
        double sphi = m_sPhi - GeoModelKernelUnits::m_AngTolerance;
        double ephi = sphi + m_dPhi + GeoModelKernelUnits::m_AngTolerance;;
      if ((phi0  >= sphi && phi0  <= ephi) ||
          (phi1  >= sphi && phi1  <= ephi) ||
          (phi2  >= sphi && phi2  <= ephi)) in = kSurface;
      if (in == kOutside)  { return kOutside; }

      sphi += GeoModelKernelUnits::m_AngTolerance;
      ephi -= GeoModelKernelUnits::m_AngTolerance;
      if ((phi0  >= sphi && phi0  <= ephi) ||
          (phi1  >= sphi && phi1  <= ephi) ||
          (phi2  >= sphi && phi2  <= ephi)) in = kInside;
      if (in == kSurface)  { return kOutside; }
    //}

    // Check on the Surface for Z
    //
    if ((zinLow >= -GeoModelKernelUnits::m_CarTolerance) || (zinHigh >= -GeoModelKernelUnits::m_CarTolerance))
    {
      return kSurface;
    }

    // Check on the Surface for R
    //
    if (m_rMin != 0.0) { tolRMin = m_rMin + GeoModelKernelUnits::m_RadTolerance; }
    else       { tolRMin = 0; }
    tolRMax = m_rMax - GeoModelKernelUnits::m_RadTolerance;
    if (((r2 <= tolRMin*tolRMin) || (r2 >= tolRMax*tolRMax)) &&
         (r2 >= GeoModelKernelUnits::m_RadTolerance*GeoModelKernelUnits::m_RadTolerance))
    {
      return kSurface;
    }

    return in;
}

void GeoCutTubs::exec (GeoShapeAction *action) const
{
    action->handleCutTubs(this);
}
