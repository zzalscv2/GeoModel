#include "GDMLInterface/cuttubsHandler.h"
#include "GDMLInterface/GDMLHandler.h"
#include <iostream>

#include "GeoModelKernel/GeoCutTubs.h"



cuttubsHandler::cuttubsHandler(std::string s,GDMLController* g):GDMLHandler(s,g)
{
  // std::cout<<"constructing cuttubsHandler!"<<std::endl;
}

void cuttubsHandler::ElementHandle()
{

  std::string name=getAttributeAsString("name");

  //  std::cout << "handling for cuttubs: name" << name << '\n';

  double rmin=getAttributeAsDouble("rmin");
  double rmax=getAttributeAsDouble("rmax");
  double z=getAttributeAsDouble("z");
  double startphi=getAttributeAsDouble("startphi");
  double deltaphi=getAttributeAsDouble("deltaphi");
  double lowNorm_x=getAttributeAsDouble("lowNorm_x");
  double lowNorm_y=getAttributeAsDouble("lowNorm_y");
  double lowNorm_z=getAttributeAsDouble("lowNorm_z");
  double highNorm_x=getAttributeAsDouble("highNorm_x");
  double highNorm_y=getAttributeAsDouble("highNorm_y");
  double highNorm_z=getAttributeAsDouble("highNorm_z");
  double lunit=getAttributeAsDouble("lunit");
  double aunit=getAttributeAsDouble("aunit");
  GeoTrf::Vector3D lowNorm={lunit*lowNorm_x, lunit*lowNorm_y, lunit*lowNorm_z};
  GeoTrf::Vector3D highNorm={lunit*highNorm_x, lunit*highNorm_y, lunit*highNorm_z};
  GeoShape* cuttubs=new GeoCutTubs(lunit*rmin,lunit*rmax,lunit*z/2.,aunit*startphi,aunit*deltaphi,lowNorm, highNorm);
  theController->saveSolid(name,tube);
}
