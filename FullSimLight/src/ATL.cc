#include "ATL.hh"
#include "G4FieldManager.hh"
#include "G4Track.hh"

ATL::ATL() {
      G4FieldManager* fieldMgr = G4TransportationManager::GetTransportationManager()->GetFieldManager();
      G4cout << " PRINTING from ATL (Default values) \nDeltaIntersection:  " << fieldMgr->GetDeltaIntersection() / mm << " mm" << G4endl;
      G4cout << "DeltaOneStep " << fieldMgr->GetDeltaOneStep() / mm << " mm" << G4endl;
      G4cout << "EpsilonMin: " << fieldMgr->GetMinimumEpsilonStep() / mm << " mm" << G4endl;
      G4cout << "EpsilonMax: " << fieldMgr->GetMaximumEpsilonStep() / mm << " mm" << G4endl;
      //fieldMgr->SetVerboseLevel(0);
}
ATL::~ATL() {}
//if used G4Region to access the region name then no need to ely on R and Z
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
           G4cout << "From isInsideBeampipe: Track is in the Beampipe region. \n"<< reg->GetName()<<" at X: "<<pos.x()<<" Y: "<<pos.y()<< "& Z : " <<pos.z() << G4endl;
           return true;
     } 
    }
           G4cout << "Track is NOT in the Beampipe region. X: " << pos.x() << "Y: " << pos.y() << " Z: " << pos.z() << " \n";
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
           G4cout << "From isInsideTracker: Track is in the Tracker region. \n"<< reg->GetName()<<" at X: "<<pos.x()<<" Y: "<<pos.y()<< "& Z : " <<pos.z() << G4endl;
           return true;
     } 
     else {
            G4cout << "Track is NOT in the Tracker region. X: " << pos.x() << " Y: " << pos.y() << " Z: " << pos.z() << " \n";
        return false;
     }
}
void ATL::ConfigureForTrack(const G4Track *track) {
      isInsideBeampipe(track);
      isInsideTracker(track);
      //BeamPipe
      const G4double lowEepsMin= 1.0e-5, lowEepsMax= 1.0e-4;  //Below energy threshold values//////low-Beampipe, hi-Tracker and default for others
      const G4double lowDeltaIntersection= 0.0004, lowDeltaOneStep= 0.001;
      const G4double lowDeltaChord= 0.001, lowMaxStep=200;
      //Tracker
      const G4double hiEepsMin= 2.5e-6, hiEepsMax= 1.0e-5;    //Above energy threshold values
      const G4double hiDeltaIntersection= 0.0008, hiDeltaOneStep= 0.002;
      const G4double hiDeltaChord= 0.25, hiMaxStep=1000;
      //Others-default  
      const G4double defaultEepsMin= 1.0e-5, defaultEepsMax= 1.0e-4;
      const G4double defaultDeltaIntersection= 0.0004, defaultDeltaOneStep= 0.001;
      const G4double defaultDeltaChord= 0.001, defaultMaxStep=200;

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
      G4cout << "\nTrack parameters (ConfigureForTrack) \nDeltaIntersection: " << GetDeltaIntersection() / mm << " mm" << G4endl;
      G4cout << "DeltaOneStep: " << GetDeltaOneStep() / mm << " mm" << G4endl;
      G4cout << "EpsilonMin: " << GetMinimumEpsilonStep() / mm << " mm" << G4endl;
      G4cout << "EpsilonMax: " << GetMaximumEpsilonStep() / mm << " mm" << G4endl;
      G4cout << "DeltaChord: " << G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetChordFinder()->GetDeltaChord() / mm << " mm" << G4endl;
      G4cout << "MaxStep / LargestAcceptableStep: " << G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetLargestAcceptableStep() / mm << " mm" << G4endl;
}  
void ATL::print()
//void ATL::ConstructSDandField()
{ //In case if we want to print the additional information in future 
	//G4FieldManager* fieldMgr = G4TransportationManager::GetTransportationManager()->GetFieldManager();
}