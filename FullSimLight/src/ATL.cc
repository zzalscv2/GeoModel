// File: ATL.src
// Description: Implementation file for ATL class containing methods related to particle tracking within the ATLAS detector for task: Tuning of parameters for the tracking in field. 
// The purpose of this code is to optimize tracking field parameters, ensuring a balance between CPU efficiency and physics accuracy. It targets parameters such as DeltaIntersection, EpsMax/min., DeltaOneStep, DeltaChord, and MaxStep, tuning them for different detector regions and particle energies.
// Written and finalized by Nitika Nitika and Marilena Bandieramonte.
#include "ATL.hh"
#include "G4FieldManager.hh"
#include "G4Track.hh"

// Constructor for ATL class
ATL::ATL() {
// Retrieve field manager
      G4FieldManager* fieldMgr = G4TransportationManager::GetTransportationManager()->GetFieldManager();
      G4cout << " PRINTING from ATL (Default values) \nDeltaIntersection:  " << fieldMgr->GetDeltaIntersection() / mm << " mm" << G4endl;
      G4cout << "DeltaOneStep " << fieldMgr->GetDeltaOneStep() / mm << " mm" << G4endl;
      G4cout << "EpsilonMin: " << fieldMgr->GetMinimumEpsilonStep() / mm << " mm" << G4endl;
      G4cout << "EpsilonMax: " << fieldMgr->GetMaximumEpsilonStep() / mm << " mm" << G4endl;

// Access the propagator through G4TransportationManager
      G4double largestStep = G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetLargestAcceptableStep();
      G4cout << "Largest Acceptable Step: " << largestStep / mm << " mm" << G4endl;  
     // G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->SetLargestAcceptableStep(); 
      //fieldMgr->SetVerboseLevel(0);
}
ATL::~ATL() {}
//if used G4Region to access the region name then no need to rely on R and Z...but no regions defined
bool ATL::isInsideBeampipe(const G4Track *track) {
     const G4ThreeVector &pos = track->GetPosition();
     const double x = pos.x();
     const double y = pos.y();
     const double z = pos.z();

// Define the boundary pairs for the beampipe region (R, Z)
    std::vector<std::pair<G4double, G4double>> beamPipeBoundaries = {
        {34.3, 3475.0},
        {120.0, 3475.0},
        {120.0, 4185.0},
        {41.0, 4185.0},
        {41.0, 6783.0},
        {70.0, 6783.0},
        {70.0, 12900.0},
        {279.0, 12900.0},
        {279.0, 18650.0},
        {436.0, 18650.0},
        {436.0, 22030.0},
        {1050.0, 22030.0},
        {1050.0, 26046.0},
        {0.0, 26046.0}
    };
    // Iterate through each boundary pair
    for (const auto &boundary : beamPipeBoundaries) {
        G4double bRmax = boundary.first; // Radial boundary
        G4double bZmax = boundary.second; // Z-coordinate boundary

     if ((x * x + y * y < bRmax * bRmax) && (std::abs(pos.z()) < bZmax)) {
           G4Region *reg = track->GetVolume()->GetLogicalVolume()->GetRegion();
          // G4cout << "From isInsideBeampipe: Track is in the Beampipe region. \n"<< reg->GetName()<<" at X: "<<pos.x()<<" Y: "<<pos.y()<< "& Z : " <<pos.z() << G4endl;
           return true;
     } 
    }
           //G4cout << "Track is NOT in the Beampipe region. X: " << pos.x() << "Y: " << pos.y() << " Z: " << pos.z() << " \n";
            return false;    
}
bool ATL::isInsideTracker(const G4Track *track) {
     const G4ThreeVector &pos = track->GetPosition();
     const double x = pos.x();
     const double y = pos.y();
     const double z = pos.z();
     const G4double bRmin = 34.3, bRmax = 1148.0, bZmax = 3475.0; //Rin and Rout

     if ((x * x + y * y >= bRmin * bRmin) && (x * x + y * y <= bRmax * bRmax) && (std::abs(pos.z()) < bZmax)) {
           G4Region *reg = track->GetVolume()->GetLogicalVolume()->GetRegion();
           //G4cout << "From isInsideTracker: Track is in the Tracker region. \n"<< reg->GetName()<<" at X: "<<pos.x()<<" Y: "<<pos.y()<< "& Z : " <<pos.z() << G4endl;
           return true;
     } 
     else {
            //G4cout << "Track is NOT in the Tracker region. X: " << pos.x() << " Y: " << pos.y() << " Z: " << pos.z() << " \n";
        return false;
     }
}
bool ATL::isInsideMuonCalo(const G4Track *track) {
      const G4ThreeVector &pos = track->GetPosition();
      const double R = std::sqrt(pos.x() * pos.x() + pos.y() * pos.y());
      const double Z = pos.z();

      std::vector<std::pair<G4double, G4double>> muonBoundaries = {
        {4255.0, 4000.0},
        {4255.0, 6550.0},
        {3800.0, 6550.0},
        {3800.0, 6736.0},
        {420.0, 6736.0},
        {420.0, 6783.0},
        {70.0, 6783.0},
        {70.0, 12900.0},
        {279.0, 12900.0},
        {279.0, 18650.0},
        {436.7, 18650.0},
        {436.7, 22030.0},

    };
    std::vector<std::pair<G4double, G4double>> caloBoundaries = {
        {1148.0, 3475.0},
        {120.0, 3475.0},
        {120.0, 4185.0},
        {41.0, 4185.0},
        {41.0, 6783.0},
        {420.0, 6783.0},
        {420.0, 6736.0},
        {3800.0, 6736.0},
        {3800.0, 6550.0},
        {4255.0, 6550.0},
     
    };
    // Check if the position is inside either Muon or Calo volume
    for (const auto &boundary : muonBoundaries) {
        G4double bRmax = boundary.first;
        G4double bZmax = boundary.second;
        if ((R < bRmax) && (std::abs(Z) < bZmax)) {
            // Inside Muon volume
            return true;
        }
    }

    for (const auto &boundary : caloBoundaries) {
        G4double bRmax = boundary.first;
        G4double bZmax = boundary.second;
        if ((R < bRmax) && (std::abs(Z) < bZmax)) {
            // Inside Calo volume
            return true;
        }
    }
    // Not inside either Muon or Calo volume
    return false;
}   
//}

void ATL::ConfigureForTrack(const G4Track *track) {
      isInsideBeampipe(track);
      isInsideTracker(track);
      isInsideMuonCalo(track);     
            //BeamPipe	--ATHENA & GEANT4
 /*     const G4double lowEepsMin= 1.0e-5, lowEepsMax= 1.0e-3;  //Below energy threshold values//////low-Beampipe, hi-Tracker and default for others
      const G4double lowDeltaIntersection= 1.0e-5, lowDeltaOneStep= 1.0e-4;
      const G4double lowDeltaChord= 0.25, lowMaxStep=1000;
      //Tracker		--ATHENA & GEANT4
      const G4double hiEepsMin= 1.0e-5, hiEepsMax= 1.0e-3;    //Above energy threshold values
      const G4double hiDeltaIntersection= 1.0e-5, hiDeltaOneStep= 1.0e-4;
      const G4double hiDeltaChord= 0.25, hiMaxStep=1000;
      //Others-default   --ATHENA & GEANT4
      const G4double defaultEepsMin= 5.0e-5, defaultEepsMax= 1.0e-3;    //G4default
      const G4double defaultDeltaIntersection= 1.0e-3, defaultDeltaOneStep= 1.0e-2;
      const G4double defaultDeltaChord= 0.25, defaultMaxStep=1000; // kwargs.setdefault("MaximumStep", 1000.),athena/Simulation/G4Atlas/G4AtlasTools/python/G4FieldConfig.py
     
     //ADDITIONAL SET OF PARAMETERS- 1 ////////////
      const G4double lowEepsMin= 1.0e-5, lowEepsMax= 1.0e-2;  //No values defined for Epsilon so keeping same 
      const G4double lowDeltaIntersection= 0.001, lowDeltaOneStep= 0.01;
      const G4double lowDeltaChord= 0.01, lowMaxStep=200;    
         //CMS Parameters for Tracker
      const G4double hiEepsMin= 1.0e-5, hiEepsMax= 1.0e-2;    //one value defined for all not defined seperately... Epsilon so keeping same 
      const G4double hiDeltaIntersection= 1.0e-7, hiDeltaOneStep= 1.0e-5;
      const G4double hiDeltaChord= 1.0e-4, hiMaxStep=200;   
      //CMS -Others-default 
      const G4double defaultEepsMin= 1.0e-5, defaultEepsMax= 1.0e-2;    //G4default
      const G4double defaultDeltaIntersection= 1.0e-5, defaultDeltaOneStep= 1.0e-4;
      const G4double defaultDeltaChord= 2.0e-4, defaultMaxStep=100;     
    */
     ///////////////////////////////////////////
        //CMS Parameters for Beampipe
      const G4double lowEepsMin= 1.0e-5, lowEepsMax= 1.0e-2;  //No values defined for Epsilon so keeping same 
      const G4double lowDeltaIntersection= 0.01, lowDeltaOneStep= 0.1;
      const G4double lowDeltaChord= 0.1, lowMaxStep=150;    
         //CMS Parameters for Tracker
      const G4double hiEepsMin= 1.0e-5, hiEepsMax= 1.0e-2;    //one value defined for all not defined seperately... Epsilon so keeping same 
      const G4double hiDeltaIntersection= 1.0e-6, hiDeltaOneStep= 1.0e-4;
      const G4double hiDeltaChord= 1.0e-3, hiMaxStep=150;   
      //CMS -Others-default 
      const G4double defaultEepsMin= 1.0e-5, defaultEepsMax= 1.0e-2;    //G4default
      const G4double defaultDeltaIntersection= 1.0e-4, defaultDeltaOneStep= 1.0e-3;
      const G4double defaultDeltaChord= 2.0e-3, defaultMaxStep=50;
       
       
      //MUONCALO PARAMETERS FOR DEFAULT///////////
      const G4double defaultMuonCaloEepsMin= 1.0e-6, defaultMuonCaloEepsMax= 9.0e-7;    //G4default
      const G4double defaultMuonCaloDeltaIntersection= 2.0e-8, defaultMuonCaloDeltaOneStep= 1.0e-6;
      const G4double defaultMuonCaloDeltaChord= 0.25, defaultMuonCaloMaxStep=1000; //

      //Energy Threshold and position  - All 4 parameters (Eps min./max. additional)
      //3 energy ranges, 1. E<15MeV, 2. E>15MeV-200 MeV, 3. E>200MeV///////// Threshold Energy 15 MeV & 200 MeV
      //3 Set of Parameters according to accuracy, 1st Set goood for E>200MeV, 2nd low accuracy for E<15MeV, 3rd for medium accuracy 
      if( track->GetKineticEnergy() <=15.0 * MeV || isInsideBeampipe(track)) {   
      SetMinimumEpsilonStep( lowEepsMin );
      SetMaximumEpsilonStep( lowEepsMax ); 
      SetDeltaIntersection(lowDeltaIntersection);
      SetDeltaOneStep(lowDeltaOneStep);
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetChordFinder()->SetDeltaChord(lowDeltaChord); 
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->SetLargestAcceptableStep(lowMaxStep); 
      } 
      else if (track->GetKineticEnergy() > 200.0 * MeV && isInsideTracker(track)) {
      SetMinimumEpsilonStep( hiEepsMin );
      SetMaximumEpsilonStep( hiEepsMax );
      SetDeltaIntersection(hiDeltaIntersection);
      SetDeltaOneStep(hiDeltaOneStep);
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetChordFinder()->SetDeltaChord(hiDeltaChord); 
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->SetLargestAcceptableStep(hiMaxStep); 
      }
  /*    else if (isInsideMuonCalo(track)) { // Check for MuonCalo
        SetMinimumEpsilonStep( defaultMuonCaloEepsMin );
        SetMaximumEpsilonStep( defaultMuonCaloEepsMax );
        SetDeltaIntersection(defaultMuonCaloDeltaIntersection);
        SetDeltaOneStep(defaultMuonCaloDeltaOneStep);
        G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetChordFinder()->SetDeltaChord(defaultMuonCaloDeltaChord);
        G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->SetLargestAcceptableStep(defaultMuonCaloMaxStep);
      }	*/
      else {
      SetMinimumEpsilonStep( defaultEepsMin );
      SetMaximumEpsilonStep( defaultEepsMax );
      SetDeltaIntersection( defaultDeltaIntersection);
      SetDeltaOneStep(defaultDeltaOneStep);
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetChordFinder()->SetDeltaChord(defaultDeltaChord); 
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->SetLargestAcceptableStep(defaultMaxStep); 
}
	G4FieldManager* fieldMgr = G4TransportationManager::GetTransportationManager()->GetFieldManager();
     // G4TransportationManager::GetTransportationManager()->GetPropagatorInField()
    //  G4cout << "\nTrack parameters (ConfigureForTrack) \nDeltaIntersection: " << GetDeltaIntersection() / mm << " mm" << G4endl;
    //  G4cout << "DeltaOneStep: " << GetDeltaOneStep() / mm << " mm" << G4endl;
    //  G4cout << "EpsilonMin: " << GetMinimumEpsilonStep() / mm << " mm" << G4endl;
    //  G4cout << "EpsilonMax: " << GetMaximumEpsilonStep() / mm << " mm" << G4endl;
    //  G4cout << "DeltaChord: " << G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetChordFinder()->GetDeltaChord() / mm << " mm" << G4endl;
    //  G4cout << "MaxStep / LargestAcceptableStep: " << G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetLargestAcceptableStep() / mm << " mm" << G4endl;
}  
void ATL::print()
//void ATL::ConstructSDandField()
{ //In case if we want to print the additional information in future 
	//G4FieldManager* fieldMgr = G4TransportationManager::GetTransportationManager()->GetFieldManager();
}
