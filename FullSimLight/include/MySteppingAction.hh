
#ifndef MySteppingAction_h
#define MySteppingAction_h 1

#include "globals.hh"
#include "G4UserSteppingAction.hh"

//G4AnalysisManager
#include "MyAnalysis.hh"

class MyEventAction;
class MyRunAction;
class G4Step;

class MySteppingAction : public G4UserSteppingAction {

public:

  MySteppingAction(MyEventAction* evtact, MyRunAction* runact);
  virtual ~MySteppingAction();

  virtual void UserSteppingAction(const G4Step*);

private:
  MyEventAction*	fEventAction;
  MyRunAction*		fRunAction;
  int				fTrackID;
  int				fBoundXings;
  int				fNSteps;
  G4double			fInitStepKinetic;
};

#endif
