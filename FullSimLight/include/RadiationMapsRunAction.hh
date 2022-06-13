
#ifndef RadiationMapsRunAction_h
#define RadiationMapsRunAction_h 1

#include "G4UserRunAction.hh"
#include "G4String.hh"
#include "RadiationMapsMaker.hh"

//G4AnalysisMananager
#include "FSLAnalysis.hh"

class FSLRun;
class G4Timer;

class RadiationMapsRunAction: public G4UserRunAction {

public:

    RadiationMapsRunAction(bool isGeantino, const G4UA::RadiationMapsMaker::Config& config, G4String radiationMapsFileName="radiationMaps.root");
  virtual ~RadiationMapsRunAction();

  virtual G4Run* GenerateRun();
  virtual void BeginOfRunAction(const G4Run* aRun);
  virtual void EndOfRunAction(const G4Run* aRun);

  void    SetPerformanceFlag(G4bool val) { fIsPerformance=val;   }
  //G4UA::RadiationMapsMaker::Report* GetMaps(){return m_radMapsMaker.getReport();}
  G4UA::RadiationMapsMaker* GetRadMapsMaker(){return &m_radMapsMaker;}
private:
  G4bool       fIsPerformance;
  G4bool       fIsGeantino;
  FSLRun*       fRun;
  G4Timer*     fTimer;
  G4String     fRadiationMapsFilename;
  G4UA::RadiationMapsMaker::Config m_config;
  G4UA::RadiationMapsMaker::Report maps;
  G4UA::RadiationMapsMaker m_radMapsMaker;
    
    // vector of pointers to vectors of double to save space
    std::vector<std::vector<double> *> pVal;
    std::vector<std::vector<double> *> pVal3d;
    std::vector<std::vector<double> *> pValSpec;
    std::vector<int> nBinslogE;
    std::vector<std::vector<double> *> pValThetaSpec;
    std::vector<int> nBinsThetalogE;
    std::vector<const char *> h2dNames;
    std::vector<const char *> h2dZTitles;
    std::vector<double> zMin;
    std::vector<double> zMax;
    std::vector<double> rMin;
    std::vector<double> rMax;
  

    //TO DO: make private and add Get methods
public:
    
    static G4AnalysisManager* fMasterAnalysisManager;
    // ID of the RadLen 2D Profile
    //int fRadName_id;
    
//    // ID of the IntLen 2D Profile
//    int fIntName_id;
//    // ID of the Eta RadLen 1D Profile
//    int fEtaRad_id;
//    // ID of the Eta IntLen 1D Profile
//    int fEtaInt_id;
    
    int h_rz_vol[11];
    int h_rz_norm[11];
    int h_full_rz_vol[11];
    int h_full_rz_norm[11];
    int h2d[11]; //just for now
 };

#endif
