#include "ATL.hh"
#include "G4FieldManager.hh"
#include "G4Track.hh"

ATL::ATL() {
      G4FieldManager* fieldMgr = G4TransportationManager::GetTransportationManager()->GetFieldManager();
      G4cout << " PRINTING from ATL \nDeltaIntersection:  " << fieldMgr->GetDeltaIntersection() / mm << " mm" << G4endl;
      G4cout << "DeltaOneStep " << fieldMgr->GetDeltaOneStep() / mm << " mm" << G4endl;
      G4cout << "EpsilonMin: " << fieldMgr->GetMinimumEpsilonStep() / mm << " mm" << G4endl;
      G4cout << "EpsilonMax: " << fieldMgr->GetMaximumEpsilonStep() / mm << " mm" << G4endl;
      //fieldMgr->SetVerboseLevel(0);
}
ATL::~ATL() {}

void ATL::ConfigureForTrack(const G4Track *track) {
     
      const G4double lowEepsMin= 1.0e-5, lowEepsMax= 1.0e-4;  //Below energy threshold values- dummy energy threshold 2.5 MeV
      const G4double hiEepsMin= 2.5e-6, hiEepsMax= 1.0e-5;    //Above energy threshold values
      const G4double lowDeltaIntersection= 0.0004, lowDeltaOneStep= 0.001;
      const G4double lowDeltaChord= 0.001, lowMaxStep=200;
      const G4double hiDeltaIntersection= 0.0008, hiDeltaOneStep= 0.002;
      const G4double hiDeltaChord= 0.25, hiMaxStep=1000;

      //Energy Threshold and position  - All 4 parameters (Eps min./max. additional)
      if( track->GetKineticEnergy() < 2.5 * MeV ) {   
      SetMinimumEpsilonStep( lowEepsMin );
      SetMaximumEpsilonStep( lowEepsMax ); 
      SetDeltaIntersection(lowDeltaIntersection);
      SetDeltaOneStep(lowDeltaOneStep);
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetChordFinder()->SetDeltaChord(lowDeltaChord); 
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->SetLargestAcceptableStep(lowMaxStep); 
      
      //SetDeltaChord(lowDeltaChord); //chord finder
      //SetLargestAcceptableStep(lowMaxStep); //propagator
      //track->GetStep()->GetTrack()->GetStep()->GetPreStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetRegion()->GetNavigatorForTracking()->SetMaxAllowedStep(lowMaxStep); // propagator
      /*G4ChordFinder* chordFinder = G4TransportationManager::GetTransportationManager()->GetPropagatorInField()-> GetChordFinder();
        if (chordFinder) {
            chordFinder->SetDeltaChord(hiDeltaChord);
        } */
      // For DeltaChord and StepMax parameter

      } else {
      SetMinimumEpsilonStep( hiEepsMin );
      SetMaximumEpsilonStep( hiEepsMax );
      SetDeltaIntersection(hiDeltaIntersection);
      SetDeltaOneStep(hiDeltaOneStep);
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->GetChordFinder()->SetDeltaChord(lowDeltaChord); 
      G4TransportationManager::GetTransportationManager()->GetPropagatorInField()->SetLargestAcceptableStep(hiMaxStep); 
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
 	//fieldMgr->ConfigureForTrack(track);
  //G4cout << " ATL ATL ATL ATL ATL ATL ATL ATL ATL ATL ATL ATL ATL ATL " << fieldMgr->GetDeltaIntersection() / mm << " mm" << G4endl;
}


/*void ATL::print(const G4Track *track) {
     // ConfigureForTrack(track);
      G4FieldManager* fieldMgr = G4TransportationManager::GetTransportationManager()->GetFieldManager();
    //  fieldMgr->ConfigureForTrack(track);
      G4cout << "\n Print fxn trackkkkkkkkkkkkk: " << GetDeltaIntersection() / mm << " mm" << G4endl;
}     */