
#include "ATLFieldManager.hh"
#include "G4FieldManager.hh"
#include "G4Types.hh"

#include "FSLDetectorConstruction.hh"
#include "FSLDetectorMessenger.hh"
#include "RegionConfigurator.hh"
#include "FullSimLight/MagFieldPlugin.h"
#include "MassCalculator.hh"
#include "ClashDetector.hh"

// Geant4 includes
#include "G4Version.hh"
#include "globals.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"

#include "G4UniformMagField.hh"
#include "G4QuadrupoleMagField.hh"
#include "G4FieldManager.hh"
#include "G4TransportationManager.hh"
#include "G4VPhysicalVolume.hh"
#include "G4RunManager.hh"
#include "G4PVPlacement.hh"
#include "G4ChordFinder.hh"
#include "G4Mag_UsualEqRhs.hh"
#include "G4MagIntegratorStepper.hh"
#include "G4Version.hh"
#include "G4LogicalVolume.hh"
#include "G4UnitsTable.hh"
#include "G4GDMLParser.hh"
//#include "G4LogicalVolumeStore.hh"

//chord
//#include "G4MagneticField.hh"
//#include "G4IntegrationDriver.hh"
//#include "G4VIntegrationDriver.hh"
//#include "G4MagIntegratorStepper.hh"
#include "G4Field.hh"
#include "G4VIntegrationDriver.hh"
#include "G4VIntegrationDriver.hh"
#include "G4FSALIntegrationDriver.hh"
#include "G4VFSALIntegrationStepper.hh"
#include "G4RK547FEq1.hh"
// #include "G4RK547FEq2.hh"
// #include "G4RK547FEq3.hh"
#include "G4NystromRK4.hh"

// New FSAL type driver / steppers -----
#include "G4IntegrationDriver.hh"
#include "G4InterpolationDriver.hh"
// #include "G4FSALBogackiShampine45.hh"
// #include "G4FSALDormandPrince745.hh"
#include "G4HelixHeum.hh"
#include "G4BFieldIntegrationDriver.hh"

#include <cassert>

// Geant4 steppers
#if G4VERSION_NUMBER>=1040
#include "G4BogackiShampine23.hh"
#include "G4BogackiShampine45.hh"
#include "G4DoLoMcPriRK34.hh"
#include "G4DormandPrince745.hh"
#include "G4DormandPrinceRK56.hh"
#include "G4DormandPrinceRK78.hh"
#include "G4RK547FEq1.hh"
#include "G4RK547FEq2.hh"
#include "G4RK547FEq3.hh"
#include "G4TsitourasRK45.hh"
#include "G4VIntegrationDriver.hh"
#include "G4IntegrationDriver.hh"
#endif

#if G4VERSION_NUMBER>=1060
#include "G4InterpolationDriver.hh"
#endif

#include "G4CashKarpRKF45.hh"
#include "G4ClassicalRK4.hh"
#include "G4FieldManager.hh"
#include "G4HelixExplicitEuler.hh"
#include "G4HelixImplicitEuler.hh"
//#include "G4HelixBeampipeRunge.hh"
#include "G4NystromRK4.hh"
#include "G4RKG3_Stepper.hh"


// **** INCLUDES for GeoModel
#include "GeoModelRead/ReadGeoModel.h"
#include "GeoModel2G4/ExtParameterisedVolumeBuilder.h"
#include "GeoModelKernel/GeoBox.h"
#include "GeoModelKernel/GeoPhysVol.h"
#include "GeoModelKernel/GeoFullPhysVol.h"
#include "GeoModelKernel/GeoNameTag.h"
#include "GeoModelKernel/GeoVGeometryPlugin.h"
#include "GeoModelKernel/GeoGeometryPluginLoader.h"
#include "GeoModelKernel/GeoVolumeCursor.h"

// For Sensitive Detector plugins:
#include "FullSimLight/FSLSensitiveDetectorPlugin.h"
#include "FSLSDPluginLoader.h"
#include "G4VSensitiveDetector.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4LogicalVolume.hh"
#include "G4SDManager.hh"
#include "G4UIcommand.hh"
#include <iomanip>
//#include "G4ChordFinder.hh"
#include "G4SystemOfUnits.hh"
#include "G4MagneticField.hh"
#include "G4Mag_UsualEqRhs.hh"
#include "G4MagIntegratorDriver.hh"
#include "G4DormandPrince745.hh"

// New FSAL type driver / steppers -----
#include "G4FSALIntegrationDriver.hh"
#include "G4VFSALIntegrationStepper.hh"
#include "G4RK547FEq1.hh"
#include "G4NystromRK4.hh"

// New FSAL type driver / steppers -----
#include "G4IntegrationDriver.hh"
#include "G4InterpolationDriver.hh"
// #include "G4FSALBogackiShampine45.hh"
// #include "G4FSALDormandPrince745.hh"
#include "G4HelixHeum.hh"
#include "G4BFieldIntegrationDriver.hh"

#include "G4PropagatorInField.hh"
#include "G4UserLimits.hh"
#include "G4StepLimiter.hh"
//#include "StepMax.hh"
#include <cassert>

#include "G4RegionStore.hh"
#include "G4Region.hh"
#include "G4Track.hh"
#include "G4ParticleDefinition.hh"
#include "G4DynamicParticle.hh"
#include "G4SteppingManager.hh"
#include "G4Track.hh"
#include "G4Step.hh"
#include "G4ThreeVector.hh"
////////

#include "G4ChordFinder.hh"
#include "G4MagIntegratorStepper.hh"
#include "G4PropagatorInField.hh"
#include "G4Region.hh"
#include "G4RegionStore.hh"
#include "G4Track.hh"

#include "G4Types.hh"
#include "G4ThreeVector.hh"
#include "G4Region.hh"

ATLFieldManager::ATLFieldManager() 	
    : G4FieldManager(),  // G4FieldManager is the base class 
      m_currChordFinder(nullptr),
      m_chordFinder(nullptr),
      m_propagator(nullptr),
      m_dChordDefault(0.25),	//Default
      m_dIntersectionDefault(0.002),
      m_dOneStepDefault(0.01),
      m_stepMaxDefault(1000.), ////limit
      m_dChordTracker(0.0001),	//Tracker					
      m_dIntersectionTracker(0.0004),					
      m_dOneStepTracker(0.001),
      m_stepMaxTracker(100.),

      m_Rmax2(1.e+4),
      m_Zmax(3.e+2),


      m_energyThTracker(0.0),					
      m_energyThreshold(0.0),

      m_dChordBeampipe(0.002),	//Beampipe
      m_dIntersectionBeampipe(0.003),
      m_dOneStepBeampipe(0.02),
      m_stepMaxBeampipe(1000.0),
      
      m_cfTracker(false),					
      m_cfBeampipe(false) {
       
  if (m_chordFinder != m_currChordFinder) {
    delete m_chordFinder;
  }
}
 
void ATLFieldManager::InitialiseForVolume(const ParameterSet &params,
                                          atl::Field* field,
                                          G4ChordFinder* cfDefault,
                                          G4ChordFinder *cfTracker,  
                                          G4ChordFinder *cfBeamPipe,
                                          const std::string& vol,
                                          const std::string& fieldType,
                                          const std::string& stepperName,
                                          double delta,
                                          G4PropagatorInField* pf) {

   double minstep = params.getDoubleParameter("Minstep") * CLHEP::mm;		//define or intilize in 1st section with other parameters
   double minEpsStep = params.getDoubleParameter("MinimumEpsilonStep") * CLHEP::mm;
   double maxEpsStep = params.getDoubleParameter("MaximumEpsilonStep") * CLHEP::mm;
   //int maxLC = static_cast<int>(params.getDoubleParameter("MaximumLoopCounts", 1000));
   int maxLC = static_cast<int>(params.getDoubleParameter("MaximumLoopCounts"));  // Assuming "MaximumLoopCounts" is the parameter name

   // Tracker
   m_dChordTracker = params.getDoubleParameter("DeltaChordTracker") * CLHEP::mm;					
   m_dIntersectionTracker = params.getDoubleParameter("DeltaIntersectionTracker") * CLHEP::mm;		
   m_dOneStepTracker = params.getDoubleParameter("DeltaOneStepTracker") * CLHEP::mm;					
   m_stepMaxTracker = params.getDoubleParameter("MaxStepTracker") * CLHEP::cm;

   //Beampipe
   m_dChordBeampipe = params.getDoubleParameter("DeltaChordBeampipe") * CLHEP::mm;
   m_dIntersectionBeampipe = params.getDoubleParameter("DeltaIntersectionBeampipe") * CLHEP::mm;
   m_dOneStepBeampipe = params.getDoubleParameter("DeltaOneStepBeampipe") * CLHEP::mm;
   m_stepMaxBeampipe = params.getDoubleParameter("MaxStepBeampipe") * CLHEP::cm; 
   //Default
   m_dChordDefault = params.getDoubleParameter("DeltaChordDefault") * CLHEP::mm;	
   m_dIntersectionDefault = params.getDoubleParameter("DeltaIntersectionDefault") * CLHEP::mm;
   m_dOneStepDefault = params.getDoubleParameter("DeltaOneStepDefault") * CLHEP::mm;
   m_stepMaxDefault = params.getDoubleParameter("MaxStepDefault") * CLHEP::cm;
  
   m_energyThreshold = params.getDoubleParameter("EnergyThBeampipe") * CLHEP::GeV;	//...check if ....
   m_energyThTracker = params.getDoubleParameter("EnergyThTracker") * CLHEP::GeV;					
 
   double rmax = params.getDoubleParameter("Rmax") * CLHEP::mm;					
   m_Rmax2 = rmax * rmax;
   m_Zmax = params.getDoubleParameter("Zmax") * CLHEP::mm;
 
   std::cout << "is it workinggggggggg!" ">\n"
   //edm::LogVerbatim("")
    //G4cout
       << " New ATLFieldManager: LogicalVolume:      <" << vol << ">\n"
       << "               Stepper                   <" << stepperName << ">\n"	//define
       << "               Field type                 <" << fieldType << ">\n"	//define
       << "               Field const delta           " << delta << " mm\n"
       << "               MaximumLoopCounts           " << maxLC << "\n"
       << "               MinimumEpsilonStep          " << minEpsStep << "\n"
       << "               MaximumEpsilonStep          " << maxEpsStep << "\n"
       << "               MinStep                     " << minstep << " mm\n"
       << "               MaxStepDefault             " << m_stepMaxDefault / CLHEP::cm << " cm\n"
       << "               MaxStepTracker             " << m_stepMaxTracker / CLHEP::cm << " cm\n"
       << "               DeltaChordDefault          " << m_dChordDefault << " mm\n"
       << "               DeltaOneStepDefault        " << m_dOneStepDefault << " mm\n"
       << "               DeltaIntersectionDefault   " << m_dIntersectionDefault << " mm\n"
       << "               DeltaInterTracker           " << m_dIntersectionTracker << " mm\n"					
       << "               EnergyThresholdBeampipe       " << m_energyThreshold / CLHEP::MeV << " MeV\n"
       << "               EnergyThresholdTracker      " << m_energyThTracker / CLHEP::MeV << " MeV\n"					
       << "               DeltaChordBeampipe            " << m_dChordBeampipe << " mm\n"
       << "               DeltaOneStepBeampipe          " << m_dOneStepBeampipe << " mm\n"
       << "               DeltaIntersectionBeampipe     " << m_dIntersectionBeampipe << " mm\n"
       << "               MaxStepInVacuum             " << m_stepMaxBeampipe / CLHEP::cm << " cm";					
 
   // initialisation of chord finders
   m_chordFinder = cfDefault;
   m_chordFinderTracker = cfTracker;
   m_chordFinderBeamPipe = cfBeamPipe;
   m_chordFinder->SetDeltaChord(m_dChordDefault); 	//check replacement of m_dChord

    // initialisation of field manager
   theField.reset(field);
   SetDetectorField(field);  //here

   SetMinimumEpsilonStep(minEpsStep);
   SetMaximumEpsilonStep(maxEpsStep);
 
   // propagater in field
   m_propagator = pf;
   pf->SetMaxLoopCount(maxLC);
   pf->SetMinimumEpsilonStep(minEpsStep);
   pf->SetMaximumEpsilonStep(maxEpsStep);
 
   // define regions
   std::vector<std::string> rnames = params.getParameter<std::vector<std::string>>("VacRegions");
   //std::vector<std::string> rnames = params.getStringParameter("VacRegions");

   if (!rnames.empty()) {
     std::stringstream ss;
     std::vector<G4Region *> *rs = G4RegionStore::GetInstance();
     for (auto &regnam : rnames) {
       for (auto &reg : *rs) {
         if (regnam == reg->GetName()) {
           m_regions.push_back(reg);
           ss << "  " << regnam;
         }
       }
     }
  //    std::cout << "Beampipe field integration in G4Regions....is it workinggggggggg!" << std::endl;
      std::cout << "Beampipe field integration in G4Regions:\n" << ss.str() << "\n";
//edm::LogVerbatim("SimG4CoreApplication") << "Beampipe field integration in G4Regions:\n" << ss.str() << "\n";// edm is for CMS, modify it
   }
 }

 /*
>>>>>>> dedbbe927cafde8861ebe5968921156c3093037c
 void ATLFieldManager::ConfigureForTrack(const G4Track *track) {
   // run time parameters per track
   if (track->GetKineticEnergy() > m_energyThTracker && isInsideTracker(track)) {					//tracker* !!?
     if (!m_cfTracker) {					
       setChordFinderForTracker();					
     }
 
<<<<<<< HEAD
   } else if (track->GetKineticEnergy() <= m_energyThreshold || isInsideVacuum(track)) {					//beampipe*
=======
   } else if (track->GetKineticEnergy() <= m_energyThreshold || isInsideBeampipe(track)) {					//beampipe*
>>>>>>> dedbbe927cafde8861ebe5968921156c3093037c
     if (!m_cfBeampipe) {					//beampipe*
       setChordFinderForBeampipe();					//beampipe*
     }
 
   } else if (m_cfTracker || m_cfBeampipe) {				//tracker* !!?		//beampipe*
     // restore defaults
     setDefaultChordFinder();
   }
 }
<<<<<<< HEAD
 
 bool ATLFieldManager::isInsideVacuum(const G4Track *track) {					//beampipe*
=======
*/
  void ATLFieldManager::ConfigureForTrack(const G4Track *track) {
   // run time parameters per track
   if (track->GetKineticEnergy() > m_energyThTracker && isInsideTracker(track)) {
      if (!m_cfTracker) {
         setChordFinderForTracker();
         std::cout << "Track is in the Tracker region with the following parameters:\n";
         printParameters("Tracker");
      }
   } else if (track->GetKineticEnergy() <= m_energyThreshold || isInsideBeampipe(track)) {
      if (!m_cfBeampipe) {
         setChordFinderForBeampipe();
         std::cout << "Track is in the Beampipe region with the following parameters:\n";
         printParameters("Beampipe");
      }
   } else if (m_cfTracker || m_cfBeampipe) {
      // restore defaults
      setDefaultChordFinder();
   }
}
 /*
 bool ATLFieldManager::isInsideBeampipe(const G4Track *track) {					//beampipe*
>>>>>>> dedbbe927cafde8861ebe5968921156c3093037c
   if (!m_regions.empty()) {
     const G4Region *reg = track->GetVolume()->GetLogicalVolume()->GetRegion();
     for (auto &areg : m_regions) {
       if (reg == areg) {
         return true;
       }
     }
   }
   return false;
 }
<<<<<<< HEAD
 
=======
 */
 bool ATLFieldManager::isInsideBeampipe(const G4Track *track) {
   if (!m_regions.empty()) {
      const G4Region *reg = track->GetVolume()->GetLogicalVolume()->GetRegion();

      // Check if the track is in any of the specified beam pipe regions
      for (auto &areg : m_regions) {
         if (reg == areg) {
            std::string regionName = areg->GetName();
            if (regionName == "BeamPipeCentral" || regionName == "BeamPipeFwd" || regionName == "BeamPipe") {
               return true;
            }
         }
      }
   }
   return false;
}

bool ATLFieldManager::isInsideTracker(const G4Track *track) {
   const G4Region *reg = track->GetVolume()->GetLogicalVolume()->GetRegion();
   std::string regionName = reg->GetName();

   // if the track is inside any of the specified tracker regions
   if (regionName == "TrackerSupportRailBarrelPart1" ||
       regionName == "TrackerSupportRailBarrelPart2" ||
       regionName == "TrackerSupportRailBarrelPart3" ||
       regionName == "TrackerSupportRailEndPart1" ||
       regionName == "TrackerSupportRailEndPart2" ||
       regionName == "TrackerSupportRailEndPart3") {
      return true;
   }

   return false;
}
/*
bool ATLFieldManager::isInsideTracker(const G4Track *track) {
   const G4ThreeVector &pos = track->GetPosition();
   const double x = pos.x();
   const double y = pos.y();

   // Check if the track is within the specified tracker regions
   if ((x * x + y * y < m_Rmax2) && (std::abs(pos.z()) < m_Zmax)) {
      const G4Region *reg = track->GetVolume()->GetLogicalVolume()->GetRegion();
      std::string regionName = reg->GetName();

      if (regionName == "TrackerSupportRailBarrelPart1" ||
          regionName == "TrackerSupportRailBarrelPart2" ||
          regionName == "TrackerSupportRailBarrelPart3" ||
          regionName == "TrackerSupportRailEndPart1" ||
          regionName == "TrackerSupportRailEndPart2" ||
          regionName == "TrackerSupportRailEndPart3") {
         return true;
      }
   }
   return false;
}
*/
 /*
>>>>>>> dedbbe927cafde8861ebe5968921156c3093037c
 bool ATLFieldManager::isInsideTracker(const G4Track *track) {					//tracker* !!?
   const G4ThreeVector &pos = track->GetPosition();
   const double x = pos.x();
   const double y = pos.y();
   return (x * x + y * y < m_Rmax2 && std::abs(pos.z()) < m_Zmax);
 }

 */

 void ATLFieldManager::setDefaultChordFinder() {
   if (m_currChordFinder != m_chordFinder) {
     m_currChordFinder = m_chordFinder;
     SetChordFinder(m_currChordFinder);
   }
   m_currChordFinder->SetDeltaChord(m_dChordDefault);
   SetDeltaOneStep(m_dOneStepDefault);
   SetDeltaIntersection(m_dIntersectionDefault);
   m_propagator->SetLargestAcceptableStep(m_stepMaxDefault);
   m_cfBeampipe = m_cfTracker = false;					
 }
 
 void ATLFieldManager::setChordFinderForTracker() {
   if (m_currChordFinder != m_chordFinder) {
     m_currChordFinder = m_chordFinder;
     SetChordFinder(m_currChordFinder);
   }
   m_currChordFinder->SetDeltaChord(m_dChordTracker);					
   SetDeltaOneStep(m_dOneStepTracker);					
   SetDeltaIntersection(m_dIntersectionTracker);					
   m_propagator->SetLargestAcceptableStep(m_stepMaxTracker);
   m_cfBeampipe = false;					
   m_cfTracker = true;					
 }
 
 void ATLFieldManager::setChordFinderForBeampipe() {
   if (m_currChordFinder != m_chordFinder) {
     m_currChordFinder = m_chordFinder;
     SetChordFinder(m_currChordFinder);
   }
   m_currChordFinder->SetDeltaChord(m_dChordBeampipe);
   SetDeltaOneStep(m_dOneStepBeampipe);
   SetDeltaIntersection(m_dIntersectionBeampipe);
   m_propagator->SetLargestAcceptableStep(m_stepMaxBeampipe);
   m_cfBeampipe = true;
   m_cfTracker = false;					
 }

void ATLFieldManager::printParameters(const std::string& region) {
   std::cout << "DeltaChord: " << (region == "Tracker" ? m_dChordTracker : m_dChordBeampipe) << " mm\n";
   std::cout << "DeltaOneStep: " << (region == "Tracker" ? m_dOneStepTracker : m_dOneStepBeampipe) << " mm\n";
   std::cout << "DeltaIntersection: " << (region == "Tracker" ? m_dIntersectionTracker : m_dIntersectionBeampipe) << " mm\n";
   std::cout << "MaxStep: " << (region == "Tracker" ? m_stepMaxTracker : m_stepMaxBeampipe) / CLHEP::cm << " cm\n";
   
}

