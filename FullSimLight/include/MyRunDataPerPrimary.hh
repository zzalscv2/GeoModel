
#ifndef MyRunDataPerPrimary_h
#define MyRunDataPerPrimary_h 1

#include "globals.hh"

class MyRunDataPerPrimary {
public:
  MyRunDataPerPrimary();
  ~MyRunDataPerPrimary();

  void Clear();

  MyRunDataPerPrimary& operator+=(const MyRunDataPerPrimary& other);

  G4double fNumPrimaries;   // total number of primary particles
  G4double fEdep;           // sum of energy deposit (per event)
  G4double fEdep2;          // sum of energy deposit square
  G4double fTrackLCh;       // sum of charged step length (per event)
  G4double fTrackLCh2;      // sum of charged step length square
  G4double fTrackLNe;       // sum of neutral step length (per event)
  G4double fTrackLNe2;      // sum of neutral step length square

  G4double fChargedStep;    // sum of number of charged steps (per event)
  G4double fChargedStep2;   // sum of number of charged steps square
  G4double fNeutralStep;    // sum of number of neutral steps (per event)
  G4double fNeutralStep2;   // sum of number of neutral steps  square

  G4double fNGamma;         // sum of number of secondary gamma (per event)
  G4double fNGamma2;        // sum of number of secondary gamma square
  G4double fNElec;          // sum of number of secondary e- (per event)
  G4double fNElec2;         // sum of number of secondary e- square
  G4double fNPosit;         // sum of number of secondary e+ (per event)
  G4double fNPosit2;        // sum of number of secondary e+ square

  G4double fNTauMinus;      // sum of number of secondary TauMinus (per event)
  G4double fNTauMinus2;     // sum of number of secondary TauMinus square
  G4double fNPionMinus;     // sum of number of secondary PionMinus (per event)
  G4double fNPionMinus2;    // sum of number of secondary PionMinus square
  G4double fNPionPlus;      // sum of number of secondary PionPlus (per event)
  G4double fNPionPlus2;     // sum of number of secondary PionPlus square
  G4double fNPionZero;      // sum of number of secondary PionZero (per event)
  G4double fNPionZero2;     // sum of number of secondary PionZero square
  G4double fNNuTau;         // sum of number of secondary NuTau (per event)
  G4double fNNuTau2;        // sum of number of secondary NuTau square
  G4double fNMuMinus;       // sum of number of secondary MuMinus (per event)
  G4double fNMuMinus2;      // sum of number of secondary MuMinus square
  G4double fNAntiNuMu;      // sum of number of secondary AntiNeutrino_Muon (per event)
  G4double fNAntiNuMu2;     // sum of number of secondary AntiNeutrino_Muon square
};

#endif
