/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/
#include "GeoModelKernel/GeoBox.h"
#include "GeoModelKernel/GeoVGeometryPlugin.h"
#include "GeoModelKernel/GeoDefinitions.h"
#include "GeoModelKernel/GeoMaterial.h"
#include "GeoModelKernel/GeoBox.h"
#include "GeoModelKernel/GeoTrd.h"
#include "GeoModelKernel/GeoTube.h"
#include "GeoModelKernel/GeoShapeSubtraction.h"
#include "GeoModelKernel/GeoNameTag.h"
#include "GeoModelKernel/GeoLogVol.h"
#include "GeoModelKernel/GeoPhysVol.h"
#include "GeoModelKernel/GeoTransform.h"

// Class Declaration

class SHiPDetectorMinimalPlugin : public GeoVGeometryPlugin  {

 public:

  // Constructor:
  SHiPDetectorMinimalPlugin();

  // Destructor:
  ~SHiPDetectorMinimalPlugin();

  // Creation of geometry:
  virtual void create(GeoVPhysVol *world, bool publish = false);

 private:

  // Illegal operations:
  const SHiPDetectorMinimalPlugin & operator=(const SHiPDetectorMinimalPlugin &right)=delete;
  SHiPDetectorMinimalPlugin(const SHiPDetectorMinimalPlugin &right) = delete;

  GeoMaterial *vacuum, *iron, *scint;

    void buildMaterials() {
        GeoElement *Fe = new GeoElement("Iron","Fe",26.,55.85);
        GeoElement *C  = new GeoElement("Carbon","C",6.,12.01);

        vacuum = new GeoMaterial("Vacuum",1e-9);
        vacuum->add(C,1.0);

        iron = new GeoMaterial("Iron",7.87);
        iron->add(Fe,1.0);

        scint = new GeoMaterial("Scintillator",1.03);
        scint->add(C,1.0);
    }

    void placeTube(GeoVPhysVol *mother,
                   const std::string &name,
                   double r, double dz,
                   GeoMaterial *mat,
                   double zpos) {

        GeoTube *shape = new GeoTube(0, r, dz/2.);
        GeoLogVol *log = new GeoLogVol(name, shape, mat);
        GeoPhysVol *phys = new GeoPhysVol(log);

        mother->add(new GeoNameTag(name));
        mother->add(new GeoTransform(GeoTrf::Translate3D(0,0,zpos)));
        mother->add(phys);
    }

    void placeBox(GeoVPhysVol *mother,
              const std::string &name,
              double dx,double dy,double dz,
              GeoMaterial *mat,
              double z)
{
    GeoBox *shape = new GeoBox(dx/2.,dy/2.,dz/2.);
    GeoLogVol *log = new GeoLogVol(name,shape,mat);
    // log->setVisAttributes(vis);
    GeoPhysVol *phys = new GeoPhysVol(log);

    mother->add(new GeoNameTag(name));
    mother->add(new GeoTransform(GeoTrf::Translate3D(0,0,z)));
    mother->add(phys);
}

// Z–only placement (simple)
void placeBoxZ(GeoVPhysVol *mother,
               const std::string &name,
               double dx,double dy,double dz,
               GeoMaterial *mat,
               double z)
{
    GeoBox *shape = new GeoBox(dx/2.,dy/2.,dz/2.);
    GeoLogVol *log = new GeoLogVol(name,shape,mat);
    // log->setVisAttributes(vis);
    GeoPhysVol *phys = new GeoPhysVol(log);

    mother->add(new GeoNameTag(name));
    mother->add(new GeoTransform(GeoTrf::Translate3D(0,0,z)));
    mother->add(phys);
}

// Full transform placement (general)
void placeBoxT(GeoVPhysVol *mother,
               const std::string &name,
               double dx,double dy,double dz,
               GeoMaterial *mat,
               const GeoTrf::Transform3D &tr)
{
    GeoBox *shape = new GeoBox(dx/2.,dy/2.,dz/2.);
    GeoLogVol *log = new GeoLogVol(name,shape,mat);
    // log->setVisAttributes(vis);
    GeoPhysVol *phys = new GeoPhysVol(log);

    mother->add(new GeoNameTag(name));
    mother->add(new GeoTransform(tr));
    mother->add(phys);
}

void placeTubeDisk(GeoVPhysVol *mother,
                   const std::string &name,
                   double r,double dz,
                   GeoMaterial *mat,
                   double z)
{
    GeoTube *shape = new GeoTube(0,r,dz/2.);
    GeoLogVol *log = new GeoLogVol(name,shape,mat);
    // log->setVisAttributes(vis);
    GeoPhysVol *phys = new GeoPhysVol(log);

    mother->add(new GeoNameTag(name));
    mother->add(new GeoTransform(GeoTrf::Translate3D(0,0,z)));
    mother->add(phys);
}

// Helper for trapezoidal wedge blocks
void placeTrd(GeoVPhysVol *mother,
              const std::string &name,
              double x1,double x2,
              double y1,double y2,
              double dz,
              GeoMaterial *mat,
              const GeoTrf::Transform3D &tr)
              // GeoVisAttributes *vis)
{
    GeoTrd *shape = new GeoTrd(x1,x2,y1,y2,dz/2.);
    GeoLogVol *log = new GeoLogVol(name,shape,mat);
    // log->setVisAttributes(vis);
    GeoPhysVol *phys = new GeoPhysVol(log);

    mother->add(new GeoNameTag(name));
    mother->add(new GeoTransform(tr));
    mother->add(phys);
}

// Helper: one jaw quadrant
void placeJaw(GeoVPhysVol *mother,
              const std::string &name,
              double x1,double x2,
              double y1,double y2,
              double dz,
              GeoMaterial *mat,
              const GeoTrf::Transform3D &tr)
              // GeoVisAttributes *vis)
{
    GeoTrd *shape = new GeoTrd(x1,x2,y1,y2,dz/2.);
    GeoLogVol *log = new GeoLogVol(name,shape,mat);
    // log->setVisAttributes(vis);

    GeoPhysVol *phys = new GeoPhysVol(log);
    mother->add(new GeoNameTag(name));
    mother->add(new GeoTransform(tr));
    mother->add(phys);
}

// Helper: One shield stage with 4 jaws
void buildShieldStage(GeoVPhysVol *world,
                      const std::string &tag,
                      double x1,double x2,
                      double y1,double y2,
                      double dz,
                      double zpos,
                      GeoMaterial *iron)
                      // GeoVisAttributes *vis)
{
    // +X
    placeJaw(world,tag+"_PX",x1,x2,y1,y2,dz,
             iron,
             GeoTrf::Translate3D(+x2,0,zpos));
            //  vis);

    // -X
    placeJaw(world,tag+"_MX",x1,x2,y1,y2,dz,
             iron,
             rotZ(M_PI)*GeoTrf::Translate3D(+x2,0,zpos));
            //  vis);

    // +Y
    placeJaw(world,tag+"_PY",y1,y2,x1,x2,dz,
             iron,
             rotZ(+M_PI/2)*GeoTrf::Translate3D(+y2,0,zpos));
            //  vis);

    // -Y
    placeJaw(world,tag+"_MY",y1,y2,x1,x2,dz,
             iron,
             rotZ(-M_PI/2)*GeoTrf::Translate3D(+y2,0,zpos));
            //  vis);
}

GeoTrf::Transform3D rotZ(double a)
{
    return GeoTrf::Transform3D(Eigen::AngleAxisd(a, Eigen::Vector3d::UnitZ()));
}



// Helper: Trapezoid with forward/backward taper
// We add a flag flipZ to reverse the trapezoid:
void placeZigZagTrd(GeoVPhysVol *mother,
                    const std::string &name,
                    double xSmall,double xLarge,
                    double ySmall,double yLarge,
                    double dz,
                    double zpos,
                    bool flipZ,
                    GeoMaterial *mat)
                    // GeoVisAttributes *vis)
{
    GeoTrd *shape = flipZ
        ? new GeoTrd(xLarge,xSmall, yLarge,ySmall, dz/2.)
        : new GeoTrd(xSmall,xLarge, ySmall,yLarge, dz/2.);

    GeoLogVol *log = new GeoLogVol(name,shape,mat);
    // log->setVisAttributes(vis);
    GeoPhysVol *phys = new GeoPhysVol(log);

    mother->add(new GeoNameTag(name));
    mother->add(new GeoTransform(GeoTrf::Translate3D(0,0,zpos)));
    mother->add(phys);
}





    void buildGeometry(GeoVPhysVol *world) {

        double z = 0;

        // // Active Muon Shield (tapered)
        // GeoTrd *muonShieldShape =
        //     new GeoTrd(1.5 * GeoModelKernelUnits::m, 
        //       4.0 * GeoModelKernelUnits::m, // X small → large
        //       1.5 * GeoModelKernelUnits::m, 
        //       4.0 * GeoModelKernelUnits::m, // Y small → large         
        //       7.0 * GeoModelKernelUnits::m);// half Z
        // GeoLogVol *muonShieldLog =
        //     new GeoLogVol("MuonShield", muonShieldShape, iron);
        // // muonShieldLog->setVisAttributes(color(.4, .4, .4));
        // world->add(new GeoNameTag("MuonShield"));
        // world->add(new GeoTransform(GeoTrf::Translate3D(0, 0, 
        //   -7 * GeoModelKernelUnits::m)));
        // world->add(new GeoPhysVol(muonShieldLog));



// Active Muon Shield as alternating wedges
// Approximate the real three-module zig-zag:
// GeoVisAttributes *ironVis = color(0.2,0.3,0.9);

z = -10*GeoModelKernelUnits::m;

// Module 1: expands forward
placeZigZagTrd(world,"Shield1",
               1.2*GeoModelKernelUnits::m,2.5*GeoModelKernelUnits::m,
               1.2*GeoModelKernelUnits::m,2.5*GeoModelKernelUnits::m,
               4.0*GeoModelKernelUnits::m,
               z,
               false,
               iron);
              //  ironVis);

z += 4.5*GeoModelKernelUnits::m;

// Module 2: expands backward (flipped)
placeZigZagTrd(world,"Shield2",
               1.2*GeoModelKernelUnits::m,2.5*GeoModelKernelUnits::m,
               1.2*GeoModelKernelUnits::m,2.5*GeoModelKernelUnits::m,
               4.0*GeoModelKernelUnits::m,
               z,
               true,
               iron);
              //  ironVis);

z += 4.5*GeoModelKernelUnits::m;

// Module 3: expands forward again
placeZigZagTrd(world,"Shield3",
               2.5*GeoModelKernelUnits::m,4.5*GeoModelKernelUnits::m,
               2.5*GeoModelKernelUnits::m,4.5*GeoModelKernelUnits::m,
               6.0*GeoModelKernelUnits::m,
               z,
               false,
               iron);
              //  ironVis);




        // *** Active Muon Shield ***
        //Central beam corridor (orange)
placeBoxT(world,"MuonGap",
         0.8*GeoModelKernelUnits::m,0.8*GeoModelKernelUnits::m,18*GeoModelKernelUnits::m,
         vacuum,
         GeoTrf::Translate3D(0,0,5*GeoModelKernelUnits::m));

        // Section A: entrance block
placeTrd(world,"ShieldA_Iron",
         1.5*GeoModelKernelUnits::m, 2.2*GeoModelKernelUnits::m,
         1.5*GeoModelKernelUnits::m, 2.2*GeoModelKernelUnits::m,
         2.5*GeoModelKernelUnits::m,
         iron,
         GeoTrf::Translate3D(0,0,-6*GeoModelKernelUnits::m));
placeTrd(world,"ShieldA_Pole",
         0.4*GeoModelKernelUnits::m, 0.8*GeoModelKernelUnits::m,
         0.4*GeoModelKernelUnits::m, 0.8*GeoModelKernelUnits::m,
         2.5*GeoModelKernelUnits::m,
         iron,
         GeoTrf::Translate3D(0,0,-6*GeoModelKernelUnits::m));


         // Section B: long channel jaws
placeTrd(world,"ShieldB_Iron",
         2.2*GeoModelKernelUnits::m, 3.5*GeoModelKernelUnits::m,
         2.2*GeoModelKernelUnits::m, 3.5*GeoModelKernelUnits::m,
         7.0*GeoModelKernelUnits::m,
         iron,
         GeoTrf::Translate3D(0,0,0*GeoModelKernelUnits::m));
placeTrd(world,"ShieldB_Pole",
         0.8*GeoModelKernelUnits::m, 1.5*GeoModelKernelUnits::m,
         0.8*GeoModelKernelUnits::m, 1.5*GeoModelKernelUnits::m,
         7.0*GeoModelKernelUnits::m,
         iron,
         GeoTrf::Translate3D(0,0,0*GeoModelKernelUnits::m));


        // Section C: final fan-out
placeTrd(world,"ShieldC_Iron",
         3.5*GeoModelKernelUnits::m, 6.0*GeoModelKernelUnits::m,
         3.5*GeoModelKernelUnits::m, 6.0*GeoModelKernelUnits::m,
         5.0*GeoModelKernelUnits::m,
         iron,
         GeoTrf::Translate3D(0,0,9*GeoModelKernelUnits::m));
placeTrd(world,"ShieldC_Pole",
         1.5*GeoModelKernelUnits::m, 3.0*GeoModelKernelUnits::m,
         1.5*GeoModelKernelUnits::m, 3.0*GeoModelKernelUnits::m,
         5.0*GeoModelKernelUnits::m,
         iron,
         GeoTrf::Translate3D(0,0,9*GeoModelKernelUnits::m));



        // Target + Emulsion
        placeTubeDisk(world, "Target", 0.4 * GeoModelKernelUnits::m, 1.0 * GeoModelKernelUnits::m, iron, -14 * GeoModelKernelUnits::m);
        placeBox(world, "EmulsionTarget", 1.0 * GeoModelKernelUnits::m, 1.0 * GeoModelKernelUnits::m, 1.5 * GeoModelKernelUnits::m, scint, -12 * GeoModelKernelUnits::m);

        // Goliath Magnet (yoke + hole)
        GeoBox *outer = new GeoBox(3 * GeoModelKernelUnits::m, 3 * GeoModelKernelUnits::m, 1.5 * GeoModelKernelUnits::m);
        GeoBox *inner = new GeoBox(1.0 * GeoModelKernelUnits::m, 1.0 * GeoModelKernelUnits::m, 1.6 * GeoModelKernelUnits::m);
        GeoShape *yoke = new GeoShapeSubtraction(outer, inner);

        GeoLogVol *goliathLog = new GeoLogVol("Goliath", yoke, iron);
        // goliathLog->setVisAttributes(color(.6, .2, .2));

        world->add(new GeoNameTag("Goliath"));
        world->add(new GeoTransform(GeoTrf::Translate3D(0, 0, -4 * GeoModelKernelUnits::m)));
        world->add(new GeoPhysVol(goliathLog));


//Three real shield stages (matching Fig. 14 proportions)
// GeoVisAttributes *jawVis = color(0.4,0.8,0.4);
// small entrance
buildShieldStage(world,"ShieldA",
                 0.3*GeoModelKernelUnits::m,0.8*GeoModelKernelUnits::m,
                 0.3*GeoModelKernelUnits::m,0.8*GeoModelKernelUnits::m,
                 2.5*GeoModelKernelUnits::m,
                 -6*GeoModelKernelUnits::m,
                 iron);
                //  jawVis);

// mid channel
buildShieldStage(world,"ShieldB",
                 0.8*GeoModelKernelUnits::m,1.6*GeoModelKernelUnits::m,
                 0.8*GeoModelKernelUnits::m,1.6*GeoModelKernelUnits::m,
                 7.0*GeoModelKernelUnits::m,
                 0*GeoModelKernelUnits::m,
                 iron);
                //  jawVis);

// final fan
buildShieldStage(world,"ShieldC",
                 1.6*GeoModelKernelUnits::m,3.5*GeoModelKernelUnits::m,
                 1.6*GeoModelKernelUnits::m,3.5*GeoModelKernelUnits::m,
                 5.0*GeoModelKernelUnits::m,
                 9*GeoModelKernelUnits::m,
                 iron);
                //  jawVis);


                // Optional central beam corridor
placeBoxZ(world,"MuonGap",
          0.6*GeoModelKernelUnits::m,0.6*GeoModelKernelUnits::m,20*GeoModelKernelUnits::m,
          vacuum,
          1*GeoModelKernelUnits::m);
          // color(1,0.6,0.2));


// Tracking Stations (thin disks)
placeTubeDisk(world,"UpstreamVeto",2.2*GeoModelKernelUnits::m,0.15*GeoModelKernelUnits::m,scint,2*GeoModelKernelUnits::m);
placeTubeDisk(world,"DriftTracker",2.2*GeoModelKernelUnits::m,0.2*GeoModelKernelUnits::m,scint,3*GeoModelKernelUnits::m);
placeTubeDisk(world,"StrawVeto",2.2*GeoModelKernelUnits::m,0.15*GeoModelKernelUnits::m,scint,4*GeoModelKernelUnits::m);



// Spectrometer Magnet (rectangular)
placeBox(world,"SpectrometerMagnet",6*GeoModelKernelUnits::m,6*GeoModelKernelUnits::m,2.0*GeoModelKernelUnits::m,iron,60*GeoModelKernelUnits::m);



// Calorimeter + Muon ID (stack)
double z2 = 63*GeoModelKernelUnits::m;
for(int i=0;i<5;i++) {
    placeBox(world,"ECAL",4*GeoModelKernelUnits::m,4*GeoModelKernelUnits::m,0.3*GeoModelKernelUnits::m,scint,z2);
    z2 += 0.35*GeoModelKernelUnits::m;
}
for(int i=0;i<6;i++) {
    placeBox(world,"MuonID",4*GeoModelKernelUnits::m,4*GeoModelKernelUnits::m,0.4*GeoModelKernelUnits::m,scint,z2);
    z2 += 0.45*GeoModelKernelUnits::m;
}




        // Vacuum vessel (fiducial volume)
        placeTube(world,"VacuumVessel",
          2.5*GeoModelKernelUnits::m,
          50*GeoModelKernelUnits::m,
          vacuum,
          z+25*GeoModelKernelUnits::m);

        // Veto station
        placeTube(world,"VetoStation",
          2.0*GeoModelKernelUnits::m,
          1.0*GeoModelKernelUnits::m,
          scint,
          z+2*GeoModelKernelUnits::m);

        // Tracking chambers (2.5 + 5 + 2.5)
        placeTube(world,"Tracker1",
          2.0*GeoModelKernelUnits::m,
          2.5*GeoModelKernelUnits::m,
          scint,
          z+10*GeoModelKernelUnits::m);
        placeTube(world,"Tracker2",
          2.0*GeoModelKernelUnits::m,
          5.0*GeoModelKernelUnits::m,
          scint,
          z+13.75*GeoModelKernelUnits::m);
        placeTube(world,"Tracker3",
          2.0*GeoModelKernelUnits::m,
          2.5*GeoModelKernelUnits::m,
          scint,
          z+18.75*GeoModelKernelUnits::m);

        z += 50*GeoModelKernelUnits::m;

        // Dipole magnet
        placeTube(world,"Dipole",
          2.5*GeoModelKernelUnits::m,
          2*GeoModelKernelUnits::m,
          iron,
          z+1*GeoModelKernelUnits::m);
        z += 2*GeoModelKernelUnits::m;

        // Calorimeter
        placeTube(world,"Calorimeter",
          2.0*GeoModelKernelUnits::m,
          1.5*GeoModelKernelUnits::m,
          scint,
          z+0.75*GeoModelKernelUnits::m);
        z += 1.5*GeoModelKernelUnits::m;

        // Muon ID
        placeTube(world,"MuonID",
          2.0*GeoModelKernelUnits::m,
          2.0*GeoModelKernelUnits::m,
          scint,
          z+1.0*GeoModelKernelUnits::m);
        z += 2*GeoModelKernelUnits::m;

        // Spectrometer vacuum
        placeTube(world,"SpectrometerVessel",
          2.5*GeoModelKernelUnits::m,
          40*GeoModelKernelUnits::m,
          vacuum,
          z+20*GeoModelKernelUnits::m);
    }


};


// Class definition:

// Constructor
SHiPDetectorMinimalPlugin::SHiPDetectorMinimalPlugin()
{
}

// Destructor
SHiPDetectorMinimalPlugin::~SHiPDetectorMinimalPlugin()
{
}

// The create algorithm creates a tree of physical volumes rooted under the
// "world" physical volume. The optional flag publish is not used in this
// example (normally one may "publish" a list of FullPhysVol's and Alignable
// transforms, but this example has none such).
//
void SHiPDetectorMinimalPlugin::create(GeoVPhysVol *world, bool /*publish*/) {
  const double degree = M_PI / 180.0;

  // Define elements used in this example:
  GeoElement  *aluminium     = new GeoElement("Aluminium", "Al", 13,  26 * GeoModelKernelUnits::g/GeoModelKernelUnits::mole);

  // Define materials:
  // Define Aluminium
  double densityOfAluminium=2.7;                  // g/cm^3
  GeoMaterial *Aluminium     = new GeoMaterial("Aluminium", densityOfAluminium);
  Aluminium->add(aluminium,1.0);
  Aluminium->lock();

  //  // Add the four legs of the kitchen sink:
  // {
  //   const GeoBox       *b1        = new GeoBox(2,2,2);
  //   const GeoBox       *b2        = new GeoBox(.35,.35,.35);
  //   const GeoLogVol    *t1        = new GeoLogVol("B1",b1,Aluminium);
  //   const GeoLogVol    *t2        = new GeoLogVol("B2",b2,Aluminium);
  //   GeoPhysVol   *p1        = new GeoPhysVol(t1);
  //   GeoPhysVol   *p2        = new GeoPhysVol(t2);
  //   GeoTransform *x1     =new GeoTransform(GeoTrf::Translate3D(-0.5, 0, 0) );
  //   GeoTransform *x2     =new GeoTransform(GeoTrf::Translate3D(+0.5, 0, 0) );
  //   GeoTransform *X1      =new GeoTransform(GeoTrf::Translate3D(-4, 0, 0) );
  //   GeoTransform *X2      =new GeoTransform(GeoTrf::Translate3D(+4, 0, 0) );
  //   world->add(X1);
  //   world->add(p1);
  //   p1->add(x1);
  //   p1->add(p2);
  //   p1->add(x2);
  //   p1->add(p2);
  //   world->add(X2);
  //   world->add(p1);
  // }


  // GeoBox *worldBox = new GeoBox(10*GeoModelKernelUnits::m,10*GeoModelKernelUnits::m,200*GeoModelKernelUnits::m);
  //   GeoMaterial *air = new GeoMaterial("Air",0.0012);
  //   air->add(new GeoElement("N","N",7,14),1);

    // GeoLogVol *worldLog = new GeoLogVol("World",worldBox,air);
    // GeoPhysVol *world = new GeoPhysVol(worldLog);

    buildMaterials();
    buildGeometry(world);

    // SHiPFactory factory;
    // factory.create(world);

    return;

  //--------------------------------------//
}

// The name of this routine must correspond to the name of the class,
// and also to the name of the source code file (this file)

extern "C" SHiPDetectorMinimalPlugin *createSHiPDetectorMinimalPlugin() {
  return new SHiPDetectorMinimalPlugin;
}
