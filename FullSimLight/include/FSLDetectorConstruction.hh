/*
  Copyright (C) 2002-2023 CERN for the benefit of the ATLAS collaboration
*/
#ifndef FSLDetectorConstruction_h
#define FSLDetectorConstruction_h 1

#include "GeoModelKernel/GeoVPhysVol.h"
#include "G4VUserDetectorConstruction.hh"

#include "G4GDMLParser.hh"
#include "G4String.hh"
#include "G4Timer.hh"
#include <nlohmann/json.hpp>

#include "G4Cache.hh"
#include "G4MagneticField.hh"

#include "G4ChordFinder.hh"
#include "G4UIdirectory.hh"
//G4AnalysisMananager
#include "FSLAnalysis.hh"
//
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4FieldManager.hh"
//
#include <iomanip>

#include "G4SystemOfUnits.hh"
#include "G4Field.hh"
#include "G4Mag_UsualEqRhs.hh"
#include "G4MagIntegratorDriver.hh"
// #include "G4ClassicalRK4.hh"
// #include "G4CashKarpRKF45.hh"
// #include "G4BogackiShampine23.hh"
// #include "G4BogackiShampine45.hh"
#include "G4DormandPrince745.hh"

// New FSAL type driver / steppers -----
#include "G4FSALIntegrationDriver.hh"
#include "G4VFSALIntegrationStepper.hh"
#include "G4RK547FEq1.hh"
// #include "G4RK547FEq2.hh"
// #include "G4RK547FEq3.hh"
#include "G4NystromRK4.hh"

// New FSAL type driver / steppers -----
#include "G4IntegrationDriver.hh"
#include "G4InterpolationDriver.hh"
// #include "G4FSALBogackiShampine45.hh"
// #include "G4FSALDormandPrince745.hh"
#include "G4HelixHeum.hh"
#include "G4BFieldIntegrationDriver.hh"
#include "G4UserLimits.hh"
#include "G4StepLimiter.hh"
//#include "StepMax.hh"
#include <cassert>
#include "G4Track.hh"
#include "G4SteppingManager.hh"
//#include "ATLFieldManager.hh"
#include "ATL.hh"
#include "G4PropagatorInField.hh"
//

// Units
#include "GeoModelKernel/Units.h"
#define SYSTEM_OF_UNITS GeoModelKernelUnits
//
using json = nlohmann::json;

class G4VPhysicalVolume;
class G4FieldManager;
class G4UniformMagField;
class G4MagneticField;
class G4VIntegrationDriver;
class G4MagIntegratorStepper;
class FSLDetectorMessenger;
class GeoPhysVol;
class G4PropagatorInField;
class ParameterSet;
class G4FieldManager;
class G4ChordFinder;
class G4UserLimits;
//class ATLFieldManager;	//ATLFieldManagar
class FSLDetectorConstruction : public G4VUserDetectorConstruction {

public:
  FSLDetectorConstruction();
  ~FSLDetectorConstruction();

  G4VPhysicalVolume *Construct();
  void ConstructSDandField();

  void SetGDMLFileName  (const G4String &gdmlfile)   { fGeometryFileName = gdmlfile;}
  void SetRunOverlapCheck(const bool runOvCheck)     { fRunOverlapCheck = runOvCheck; }
  void SetAddRegions(const bool addRegions)          { fAddRegions = addRegions; }     
  void SetRunMassCalculator(const bool runMassCalc)  { fRunMassCalculator = runMassCalc; }
  void SetVerbosity(const int verbosity)            { fVerbosityFlag = verbosity; }
  void SetGeometryFileName(const G4String &geometryFileName) { fGeometryFileName = geometryFileName; }
  void SetPrefixLogicalVolume(const G4String &prefixLV) { fPrefixLogicalVolume = prefixLV; }
  void SetMaterial(const G4String &material) { fMaterial = material; }
  void SetReportFileName(const G4String &reportFileName)     { fReportFileName = reportFileName; }
  void SetGMClashVerbosity(const G4bool flag)     { fGmclashVerbosity = flag; }
  void SetTolerance (const G4double tolerance){fTolerance=tolerance;}
  void SetOutputGDMLFileName(const G4String &outputGDMLFileName)     { fOutputGDMLFileName = outputGDMLFileName; }
  void SetDumpGDML(const bool dumpGDML)              {fDumpGDML=dumpGDML;}
  void SetDeltaChord(const G4double &parDeltaChord) {fDeltaChord=parDeltaChord;} //////////added
  void SetStepMax(G4double theStepMax) { fStepMax = theStepMax; }//////////added
  void TrackAndPrintParticleDetails(const G4Track* track);//////added
  void UserSteppingAction(const G4Step* step);
 /////////Changes///////////
 //void SetDeltaChord(const std::string DeltaChord);
 
// void SetPropagatorInField() {}	!!!!!
  /// Common method to construct a driver with a stepper of requested type.
  G4VIntegrationDriver*
  createDriverAndStepper(std::string stepperType) const;
  G4MagIntegratorStepper* CreateStepper(std::string name, G4MagneticField* field) const;
  
  void SetMagFieldValue(const G4double fieldValue)
  {
    fFieldValue = fieldValue;
    gFieldValue = fFieldValue;
    fFieldConstant = true;
  }

  void AddSensitiveDetectorPlugin(const std::string & SDPluginName) { sensitiveDetectorPluginName.push_back(SDPluginName);}
  void SetMagFieldPluginPath(const std::string &MFPluginName) {mag_field_plugin_path = MFPluginName;}
    
  void ConfigureRegionsFSL(std::vector<std::string> reg,
                           std::vector<std::vector<G4String>> root_lv_names,
                           std::vector<double> ele_cut,
                           std::vector<double> pro_cut,
                           std::vector<double> pos_cut,
                           std::vector<double> gam_cut)
  {
      Regions = reg;
      RootLVNames = root_lv_names;
      electron_cut = ele_cut;
      proton_cut = pro_cut;
      positron_cut =  pos_cut;
      gamma_cut = gam_cut;
  }

  
  static G4double GetFieldValue() { return gFieldValue; }
  G4double GetTolerance (){return fTolerance;}


  /// Clean the geometry  from Unidentified volumes before dumping it in GDML format
  void PullUnidentifiedVolumes( G4LogicalVolume* v );
  static G4AnalysisManager* fAnalysisManager;

protected:
  G4Timer fTimer;

private:
  // this static member is for the print out
  static G4double gFieldValue;
  G4bool   fRunOverlapCheck;
  G4bool   fRunMassCalculator;
  G4bool   fAddRegions;
  G4int    fVerbosityFlag;
  G4bool   fDumpGDML;
  G4double fMinStep;
  G4String fGeometryFileName;
  G4String fPrefixLogicalVolume;
  G4String fMaterial;
  G4String fReportFileName;
  G4String fOutputGDMLFileName;
  G4double fFieldValue;
  G4bool   fFieldConstant;
  G4bool   fGmclashVerbosity;
  G4double fTolerance; //tolerance value for gmclash
  G4GDMLParser fParser;
  G4VPhysicalVolume *fWorld;
  FSLDetectorMessenger *fDetectorMessenger;
  G4Cache<G4MagneticField*> fField; //pointer to the thread-local fields
///////////////STEPMAX//////NITIKA//////
//G4double fStepMax;
 G4double fStepMax;
    G4UserLimits* fStepLimit;            // pointer to user step limits
//////////////////////////////////////////
  G4FieldManager* fieldMgr = nullptr;
 // ATLFieldManager* atlFieldMgr = nullptr;

  //static ATLFieldManager* fieldMgr;
  //G4FieldManager *fFieldManager; // <-- Added field manager variable
 // G4ChordFinder *fChordFinder;   
G4double fDeltaChord;  ////////chord  fDeltaChord  parDeltaChord !!!!!!!!!!!!!!!!!!!!!
/////////////////////////////////////////////////////////
  std::vector<std::string> sensitiveDetectorPluginName;
  std::string mag_field_plugin_path;
  
  //Regions Data
    std::vector<std::string> Regions;
    std::vector<std::vector<G4String>> RootLVNames;
    std::vector<double> electron_cut;
    std::vector<double> proton_cut;
    std::vector<double> positron_cut;
    std::vector<double> gamma_cut;
///addedd....Nitika
//void SetDeltaChord(G4MagneticField *field);
};

#endif
