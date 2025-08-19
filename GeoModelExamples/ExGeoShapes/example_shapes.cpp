// Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration

/*
 *  shapes_examples.cpp
 *
 *  Author:     Riccardo Maria BIANCHI @ CERN
 *  Created on: Aug, 2019
 *  Updated on: Aug, 2025
 *
 */

// GeoShape nodes
#include "GeoModelKernel/GeoBox.h"
#include "GeoModelKernel/GeoCons.h"
#include "GeoModelKernel/GeoTorus.h"
#include "GeoModelKernel/GeoTessellatedSolid.h"
#include "GeoModelKernel/GeoTube.h"
#include "GeoModelKernel/GeoTubs.h"

// Geo core classes
#include "GeoModelKernel/GeoLogVol.h"
#include "GeoModelKernel/GeoPhysVol.h"
#include "GeoModelKernel/GeoNameTag.h"
#include "GeoModelKernel/GeoTransform.h"

// Geo I/O
#include "GeoModelDBManager/GMDBManager.h"
#include "GeoModelWrite/WriteGeoModel.h"

// C++
#include <iostream>
#include <fstream>
#include <cstdlib> // EXIT_FAILURE


// Units
#include "GeoModelKernel/Units.h"
#define SYSTEM_OF_UNITS GeoModelKernelUnits // so we will get, e.g., 'GeoModelKernelUnits::cm'


// Define the units
#define gr   SYSTEM_OF_UNITS::gram
#define mole SYSTEM_OF_UNITS::mole
#define cm3  SYSTEM_OF_UNITS::cm3


int main(int argc, char *argv[])
{
        // Define the materials that we shall use.                                              //

        // Define the chemical elements
        GeoElement*  el_Sillicon = new GeoElement ("Silicon"  ,"Si" , 14.0 ,  28.085  *gr/mole);

        // Define the materials
        GeoMaterial* mat_Silicon = new GeoMaterial("Silicon", 2.329 *gr/cm3);
        mat_Silicon->add(el_Sillicon, 1.0);
        mat_Silicon->lock();


       //-----------------------------------------------------------------------------------//
        // create the world volume container and
        // get the 'world' volume, i.e. the root volume of the GeoModel tree
        std::cout << "Creating the 'world' volume, i.e. the root volume of the GeoModel tree..." << std::endl;
        const GeoBox* worldBox = new GeoBox(1000*SYSTEM_OF_UNITS::cm, 1000*SYSTEM_OF_UNITS::cm, 1000*SYSTEM_OF_UNITS::cm);
        const GeoLogVol* worldLog = new GeoLogVol("WorldLog", worldBox, mat_Silicon);
        GeoPhysVol* world = new GeoPhysVol(worldLog);



	//-----------------------------------------------------------------------------------//
	// Create the shapes:

	// Box
	GeoBox* box = new GeoBox(50.*SYSTEM_OF_UNITS::cm, 50.*SYSTEM_OF_UNITS::cm, 50.*SYSTEM_OF_UNITS::cm);

	// Cone
	GeoCons* cons = new GeoCons(10.*SYSTEM_OF_UNITS::cm, 20.*SYSTEM_OF_UNITS::cm, 30.*SYSTEM_OF_UNITS::cm, 40.*SYSTEM_OF_UNITS::cm, 25.*SYSTEM_OF_UNITS::cm, 0.*SYSTEM_OF_UNITS::degree, 270.*SYSTEM_OF_UNITS::degree);

	// Torus
	GeoTorus* torus = new GeoTorus(10*SYSTEM_OF_UNITS::cm /*Rmin*/,  20*SYSTEM_OF_UNITS::cm /*Rmax*/, 50*SYSTEM_OF_UNITS::cm /*Rtor*/,  0*SYSTEM_OF_UNITS::degree/*SPhi*/,  270*SYSTEM_OF_UNITS::degree/*DPhi*/);

	// Tessellated Solid :
	// --> a triangle pyramid made out of 4 triangles
	// Front facet
	GeoFacetVertex v1P = GeoFacetVertex( 0.0f, 1.0f, 0.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoFacetVertex v2P = GeoFacetVertex(-1.0f, -1.0f, 1.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoFacetVertex v3P = GeoFacetVertex(1.0f, -1.0f, 1.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoTriangularFacet* triFacet1Pyr = new GeoTriangularFacet(v1P, v2P, v3P, GeoFacet::ABSOLUTE);
	// Right facet
	GeoFacetVertex v4P = GeoFacetVertex(0.0f, 1.0f, 0.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoFacetVertex v5P = GeoFacetVertex(1.0f, -1.0f, 1.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoFacetVertex v6P = GeoFacetVertex(1.0f, -1.0f, -1.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoTriangularFacet* triFacet2Pyr = new GeoTriangularFacet(v4P, v5P, v6P, GeoFacet::ABSOLUTE);
	// Back facet
	GeoFacetVertex v7P = GeoFacetVertex(0.0f, 1.0f, 0.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoFacetVertex v8P = GeoFacetVertex(1.0f, -1.0f, -1.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoFacetVertex v9P = GeoFacetVertex(-1.0f, -1.0f, -1.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoTriangularFacet* triFacet3Pyr = new GeoTriangularFacet(v7P, v8P, v9P, GeoFacet::ABSOLUTE);
	// Left facet
	GeoFacetVertex v10P = GeoFacetVertex( 0.0f, 1.0f, 0.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoFacetVertex v11P = GeoFacetVertex(-1.0f,-1.0f,-1.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoFacetVertex v12P = GeoFacetVertex(-1.0f,-1.0f, 1.0f)*(50*SYSTEM_OF_UNITS::cm);
	GeoTriangularFacet* triFacet4Pyr = new GeoTriangularFacet(v10P, v11P, v12P, GeoFacet::ABSOLUTE);
	// build the tessellated solid
	GeoTessellatedSolid* tessPyramid = new GeoTessellatedSolid();
	tessPyramid->addFacet(triFacet1Pyr);
	tessPyramid->addFacet(triFacet2Pyr);
	tessPyramid->addFacet(triFacet3Pyr);
	tessPyramid->addFacet(triFacet4Pyr);

	// Tubs
	const GeoTubs* tubs = new GeoTubs(18*SYSTEM_OF_UNITS::mm, 18*SYSTEM_OF_UNITS::mm, 420.1*SYSTEM_OF_UNITS::mm, 0*SYSTEM_OF_UNITS::deg, 90*SYSTEM_OF_UNITS::deg);


	//------------------------------------//
	// Define the space transforms to place the shapes in the 3D world:
	GeoTrf::Translate3D Tr1(-75*SYSTEM_OF_UNITS::cm, 0, 0); // box
	GeoTrf::Translate3D Tr2( 75*SYSTEM_OF_UNITS::cm, 0, 0); // torus
	GeoTrf::Translate3D Tr3( -75*SYSTEM_OF_UNITS::cm, -150*SYSTEM_OF_UNITS::cm, 0); // cons
	GeoTrf::Translate3D Tr4( 75*SYSTEM_OF_UNITS::cm, -150*SYSTEM_OF_UNITS::cm, 0); // tessellated solid
	GeoTrf::Translate3D Tr5( -75*SYSTEM_OF_UNITS::cm, -225*SYSTEM_OF_UNITS::cm, 0); // tubs 

	GeoTransform* boxTr = new GeoTransform(Tr1);
	GeoTransform* torusTr = new GeoTransform(Tr2);
	GeoTransform* consTr = new GeoTransform(Tr3);
	GeoTransform* tessTr = new GeoTransform(Tr4);
	GeoTransform* tubsTr = new GeoTransform(Tr5);

	// Bundle the shape with a material into a logical volume, 
    // then create a physical volume with that:
	GeoLogVol* boxLog = new GeoLogVol("Box", box, mat_Silicon);
	GeoPhysVol* boxPhys = new GeoPhysVol(boxLog);

	GeoLogVol* torusLog = new GeoLogVol("Torus", torus, mat_Silicon);
	GeoPhysVol* torusPhys = new GeoPhysVol(torusLog);

	GeoLogVol* consLog = new GeoLogVol("Cons", cons, mat_Silicon);
	GeoPhysVol* consPhys = new GeoPhysVol(consLog);

	GeoLogVol* tessLog = new GeoLogVol("Tessellated Pyramid", tessPyramid, mat_Silicon);
	GeoPhysVol* tessPhys = new GeoPhysVol(tessLog);

	GeoLogVol* tubsLog = new GeoLogVol("Tubs", tubs, mat_Silicon);
	GeoPhysVol* tubsPhys = new GeoPhysVol(tubsLog);

	// Now insert each shape's physical volume into the 3D world,
    // preceded by its transformation
	
	world->add(boxTr);
	world->add(boxPhys);
	
	world->add(torusTr);
	world->add(torusPhys);
	
	world->add(consTr);
	world->add(consPhys);
	
	world->add(tessTr);
	world->add(tessPhys);

	world->add(tubsTr);
	world->add(tubsPhys);

	//------------------------------------//
	// Writing the geometry to file
	
    // declare the database's file name
    std::string path = "geometry.db";

	// open the DB connection
	GMDBManager db(path);

	// Dump the tree volumes into a DB
	std::cout << "Dumping the GeoModel geometry to the DB file..." << std::endl;
	GeoModelIO::WriteGeoModel dumpGeoModelGraph(db); // init the GeoModel node action
	world->exec(&dumpGeoModelGraph); // visit all nodes in the GeoModel tree
	dumpGeoModelGraph.saveToDB(); // save to the local SQlite DB file
	std::cout << "DONE. Geometry saved." <<std::endl;

	std::cout << "\nTest - list of all the GeoMaterial nodes in the persistified geometry:" << std::endl;
	db.printAllMaterials();
	std::cout << "\nTest - list of all the GeoShape nodes in the persistified geometry:" << std::endl;
	db.printAllShapes();

	return 0;
}
