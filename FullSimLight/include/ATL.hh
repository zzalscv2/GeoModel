// ATL.hh
#ifndef ATL_HH
#define ATL_HH

#include "G4FieldManager.hh"
#include <string>
#include "G4Types.hh"
#include "G4MagneticField.hh"
#include "G4UniformMagField.hh"
#include "G4PropagatorInField.hh"
#include "G4FieldManagerStore.hh"
#include "FSLDetectorConstruction.hh"
#include "G4TransportationManager.hh"
#include "G4FieldManager.hh"
#include "G4Track.hh"
#include "G4Region.hh"
#include "G4LogicalVolume.hh"
#include "G4VPhysicalVolume.hh"
#include "G4Material.hh"
#include "G4VSolid.hh"
#include "G4ThreeVector.hh"
#include "G4SystemOfUnits.hh"

class G4ChordFinder;
class G4PropagatorInField;
class G4Track;
class G4Region;
class G4FieldManager;
//class MagneticField;

class ATL : public G4FieldManager {
public:
  ATL();
  ~ATL();

  //void ConstructSDandField();
  void print();
  //void print(const G4Track *track);

  void ConfigureForTrack(const G4Track *track) override final; 

  bool isInsideBeampipe(const G4Track*);
  bool isInsideTracker(const G4Track*);

private:
  G4FieldManager* fieldMgr;
  double delta;
  G4Track* track;

  G4double bRmin;
  G4double bRmax;
  G4double bZmax;

  G4double maxAcceptedEpsilon;
  G4double lowEepsMin;
  G4double lowEepsMax;
  G4double lowDeltaIntersection;
  G4double lowDeltaOneStep;
  G4double lowDeltaChord;
  G4double lowMaxStep;

  G4double highEepsMin;
  G4double highEepsMax;
  G4double hiDeltaIntersection;
  G4double hiDeltaOneStep;
  G4double hiDeltaChord;
  G4double hiMaxStep;

  G4double defaultEepsMin;
  G4double defaultEepsMax;
  G4double defaultDeltaIntersection;
  G4double defaultDeltaOneStep;
  G4double defaultDeltaChord;
  G4double defaultMaxStep;
};
#endif // ATL_HH
