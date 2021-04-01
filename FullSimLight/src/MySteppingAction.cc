
#include "MySteppingAction.hh"

#include "MyEventAction.hh"
#include "MyRunAction.hh"
#include "MyTrackInformation.hh"
#include "G4Step.hh"
#include "G4ParticleDefinition.hh"
#include "G4FieldManager.hh"
#include "G4Field.hh"
#include <cmath>


MySteppingAction::MySteppingAction(MyEventAction* evtact, MyRunAction* runact) : G4UserSteppingAction(), fEventAction(evtact), fRunAction(runact) {}


MySteppingAction::~MySteppingAction() {}


void MySteppingAction::UserSteppingAction(const G4Step* theStep) {
  G4double edep      = theStep->GetTotalEnergyDeposit();
  G4double stepl     = theStep->GetStepLength();
  G4Track* theTrack  = theStep->GetTrack();
  G4bool   isCharged = (theTrack->GetDefinition()->GetPDGCharge()!=0.);
  G4int primTrackID  = static_cast<MyTrackInformation*>(theTrack->GetUserInformation())->GetPrimaryTrackID();
  fEventAction->AddData(edep, stepl, isCharged, primTrackID-1);

  /* read and print field

  const G4int stepNumber = theTrack->GetCurrentStepNumber();
  std::cout<<"CurrentStepNumber is: "<<stepNumber<<std::endl;

  auto preStepPoint = theStep->GetPreStepPoint();
  auto position = preStepPoint->GetPosition();
  const double point[3] = {position.getX(), position.getY(), position.getZ()};

  auto volume = preStepPoint->GetPhysicalVolume()->GetLogicalVolume();
  auto fieldManager = volume->GetFieldManager();
  if (fieldManager) {
  	const G4Field* field = fieldManager->GetDetectorField();
  	if (field) {
  		std::cout<<"Field DOES exist!"<<std::endl;
  		double fieldValue[3];
  		field->GetFieldValue(point, fieldValue);
  		std::cout<<"Field value is: "<<fieldValue[0]<<", "<<fieldValue[1]<<", "<<fieldValue[2]<<std::endl;
  	}
  	else 
  		std::cout<<"Field does NOT exist!"<<std::endl;
  }
  else 
  	std::cout<<"Field manager does NOT exist!"<<std::endl;
  
  */

  // Collect step statistics
  G4bool doStepStats = fRunAction->getIsStepStats();
  if (doStepStats) {
    
    // pre-step point
    const G4StepPoint* PreStepPoint = theStep->GetPreStepPoint();
    // post-step point
    const G4StepPoint* PostStepPoint = theStep->GetPostStepPoint();
    // pre-step position
    const G4ThreeVector position = PreStepPoint->GetPosition();
    const G4double rXY = position.rho();
    const G4double Z = position.z();
    // pre-step kinetic energy
    const G4double stepKinetic = PreStepPoint->GetKineticEnergy();

    // Fill histograms
    auto analysisManager = G4AnalysisManager::Instance();
    {
      // Protect concurrent histo filling
      static std::mutex mutex_instance;
      std::lock_guard<std::mutex> lock(mutex_instance);

      analysisManager->FillH2(fRunAction->fStepHeatMap_id, Z, rXY);
      analysisManager->FillH1(fRunAction->fStepKinetic_id, log10(stepKinetic));
    }
  }

}