
#ifndef RadiationMapsRunAction_h
#define RadiationMapsRunAction_h 1

#include "G4UserRunAction.hh"
#include "G4String.hh"

//G4AnalysisMananager
#include "MyAnalysis.hh"

class MyRun;
class G4Timer;


class RadiationMapsRunAction: public G4UserRunAction {

public:

  RadiationMapsRunAction(bool isGeantino, G4String radiationMapsFileName="radiationMaps.root");
  virtual ~RadiationMapsRunAction();

  virtual G4Run* GenerateRun();
  virtual void BeginOfRunAction(const G4Run* aRun);
  virtual void EndOfRunAction(const G4Run* aRun);

  void    SetPerformanceFlag(G4bool val) { fIsPerformance=val;   }

private:
  G4bool       fIsPerformance;
  G4bool       fIsGeantino;
  MyRun*       fRun;
  G4Timer*     fTimer;
  G4String     fRadiationMapsFilename;
  

    //TO DO: make private and add Get methods
public:
    
    static G4AnalysisManager* fMasterAnalysisManager;
    // ID of the RadLen 2D Profile
    int fRadName_id;
    // ID of the IntLen 2D Profile
    int fIntName_id;
    // ID of the Eta RadLen 1D Profile
    int fEtaRad_id;
    // ID of the Eta IntLen 1D Profile
    int fEtaInt_id;
};

#endif
