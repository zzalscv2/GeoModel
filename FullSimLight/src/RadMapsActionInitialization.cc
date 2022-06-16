
#include "FSLPrimaryGeneratorAction.hh"
#include "FSLRunAction.hh"
#include "RadiationMapsMaker.hh"
#include "RadiationMapsRunAction.hh"
#include "RadMapsActionInitialization.hh"
#include "FSLEventAction.hh"
#include "FSLSteppingAction.hh"
#include "FSLTrackingAction.hh"

#include "PythiaPrimaryGeneratorAction.hh"

#include "G4MultiRunAction.hh"
#include "G4MultiEventAction.hh"
#include "G4MultiTrackingAction.hh"
#include "G4MultiSteppingAction.hh"


//const G4AnalysisManager* RadMapsActionInitialization::fMasterAnalysisManager = nullptr;

RadMapsActionInitialization::RadMapsActionInitialization(bool isperformance, bool createRadiationMaps, G4String radiationMapsFilename)
: G4VUserActionInitialization(), fIsPerformance(isperformance), fCreateRadiationMaps(createRadiationMaps),fRadiationMapsFilename(radiationMapsFilename){}


RadMapsActionInitialization::~RadMapsActionInitialization() {}

// called in case of MT
void RadMapsActionInitialization::BuildForMaster() const {
    G4UA::RadiationMapsMaker::Config config;
    RadiationMapsRunAction* masterRunAct = new RadiationMapsRunAction(true, config, "radiationMaps.root");
    SetUserAction(masterRunAct);
}


void RadMapsActionInitialization::Build() const {

#if !USE_PYTHIA
  SetUserAction(new FSLPrimaryGeneratorAction());
#else
  if (use_pythia())
    SetUserAction(new PythiaPrimaryGeneratorAction());
  else
    SetUserAction(new FSLPrimaryGeneratorAction());
#endif
    
#ifndef G4MULTITHREADED
    // in sequential mode the BuildForMaster method is not called:
    // - create the only one run action with perfomance flag true i.e. only time is measured
    if (fIsPerformance) {
        FSLRunAction* masterRunAct = new FSLRunAction(fCreateRadiationMaps, fRadiationMapsFilename);
        masterRunAct->SetPerformanceFlag(fIsPerformance);
        SetUserAction(masterRunAct);
    }
#endif
    
    const G4UA::RadiationMapsMaker::Config config;
    RadiationMapsRunAction* runAct = new RadiationMapsRunAction(true, config, fRadiationMapsFilename);
    SetUserAction(runAct);
    //G4UA::RadiationMapsMaker::Config config;
    //Stepping action
    G4UserSteppingAction* steppingAction = runAct->GetRadMapsMaker(); //new G4UA::RadiationMapsMaker(config);
    SetUserAction(steppingAction);

}
