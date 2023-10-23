
#ifndef FSLDetectorMessenger_h
#define FSLDetectorMessenger_h 1

#include "globals.hh"
#include "G4UImessenger.hh"
#include "G4FieldManager.hh"
#include "G4ChordFinder.hh"
#include "G4Field.hh"
#include "G4MagneticField.hh"
#include "G4StepLimiter.hh"
#include "G4UserLimits.hh"

class FSLDetectorConstruction;
class G4UIdirectory;
class G4UIcmdWithADoubleAndUnit;
class G4UIcmdWithAString;
class G4UIcmdWithoutParameter;
class G4UIcmdWithADouble;
class G4ChordFinder;
class G4UserLimits;
class FSLDetectorMessenger: public G4UImessenger {

public:

  FSLDetectorMessenger( FSLDetectorConstruction* );
  ~FSLDetectorMessenger();

  void SetNewValue( G4UIcommand*, G4String );

private:
  G4Field* theField; // Member variable to hold the G4Field object
  FSLDetectorConstruction*    theDetector;
  G4UIdirectory*             theDetectorDir;
  G4UIcmdWithADoubleAndUnit* theFieldCommand;
  G4UIcmdWithAString*        theGDMLCommand;
  G4UIcmdWithoutParameter*   theRegionCommand;
  G4UIcmdWithADoubleAndUnit* theDeltaIntersectionCommand;
  G4UIcmdWithADoubleAndUnit* theDeltaOneStepCommand;
  G4UIcmdWithADoubleAndUnit* theEpsilonMinCommand;
  G4UIcmdWithADoubleAndUnit* theEpsilonMaxCommand;
  G4UIcmdWithADoubleAndUnit* theDeltaChordCommand; // New command for chord length
  G4UIcmdWithADoubleAndUnit* theStepMaxCommand;
};

#endif
