
#ifndef RadMapsActionInitialization_h
#define RadMapsActionInitialization_h 1

#include "G4VUserActionInitialization.hh"
#include "G4String.hh"

class RadMapsActionInitialization : public G4VUserActionInitialization {
public:
  RadMapsActionInitialization(bool isperformance=false, bool createRadiationMaps=false, G4String radiationMapsFilename="radiationMaps.root");
  virtual ~RadMapsActionInitialization();

  virtual void BuildForMaster() const;
  virtual void Build() const;

  void SetPerformanceModeFlag(bool val) { fIsPerformance = val; }
  void SetCreateRadiationMaps (bool val) { fCreateRadiationMaps = val; }
  void SetCreateEtaPhiMaps   (bool val) { fCreateEtaPhiMaps = val; }
  void SetCreateDetectorsMaps(bool val) { fCreateDetectorsMaps = val; }
  void SetCreateMaterialsMaps(bool val) { fCreateMaterialsMaps = val; }
  void SetCreateElementsMaps (bool val) { fCreateElementsMaps = val; }
  void SetRlimit(G4double r) { fRlimit = r; }
  void SetZlimit(G4double z) { fZlimit = z; }
  void SetXlimit(G4double x) { fXlimit = x; }
  void SetYlimit(G4double y) { fYlimit = y; }

private:
  bool fIsPerformance;
  bool fCreateRadiationMaps;
  bool fCreateEtaPhiMaps;
  bool fCreateDetectorsMaps;
  bool fCreateMaterialsMaps;
  bool fCreateElementsMaps;
  G4String fRadiationMapsFilename;
  G4double fRlimit;
  G4double fZlimit;
  G4double fXlimit;
  G4double fYlimit;

};

#endif
