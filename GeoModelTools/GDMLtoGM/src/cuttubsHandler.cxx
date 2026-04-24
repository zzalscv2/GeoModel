#include "GDMLInterface/cuttubsHandler.h"
#include "GDMLInterface/GDMLHandler.h"
#include <iostream>

#include "GeoModelKernel/GeoCutTubs.h"



cuttubsHandler::cuttubsHandler(std::string s,GDMLController* g):GDMLHandler(s,g)
{
   std::cout<<"constructing cuttubsHandler!"<<std::endl;
}

void cuttubsHandler::ElementHandle()
{

  std::string name=getAttributeAsString("name");

  std::cout << "handling for cuttubs: name" << name << std::endl;

  double rmin=getAttributeAsDouble("rmin");
  double rmax=getAttributeAsDouble("rmax");
  double z=getAttributeAsDouble("z");
  double startphi=getAttributeAsDouble("startphi");
  double deltaphi=getAttributeAsDouble("deltaphi");
  double lowNormX=getAttributeAsDouble("lowNormX");
  double lowNormY=getAttributeAsDouble("lowNormY");
  double lowNormZ=getAttributeAsDouble("lowNormZ");
  double highNormX=getAttributeAsDouble("highNormX");
  double highNormY=getAttributeAsDouble("highNormY");
  double highNormZ=getAttributeAsDouble("highNormZ");
  double lunit=getAttributeAsDouble("lunit");
  double aunit=getAttributeAsDouble("aunit");
  GeoTrf::Vector3D lowNorm={lowNormX*lunit, lowNormY*lunit, lowNormZ*lunit};
  GeoTrf::Vector3D highNorm={highNormX*lunit, highNormY*lunit, highNormZ*lunit};
    std::cout << "handling for cuttubs: name 1" << name << std::endl;
  GeoShape* cuttubs=new GeoCutTubs(lunit*rmin,lunit*rmax,lunit*z/2.,aunit*startphi,aunit*deltaphi, lowNorm, highNorm);
    std::cout << "handling for cuttubs: name 2" << name << std::endl;
  theController->saveSolid(name,cuttubs);
}
