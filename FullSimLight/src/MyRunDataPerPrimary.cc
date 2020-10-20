
#include "MyRunDataPerPrimary.hh"


MyRunDataPerPrimary::MyRunDataPerPrimary() {
  Clear();
}


MyRunDataPerPrimary::~MyRunDataPerPrimary() {}


void MyRunDataPerPrimary::Clear() {
  fNumPrimaries = 0.;
  fEdep         = 0.;
  fEdep2        = 0.;
  fTrackLCh     = 0.;
  fTrackLCh2    = 0.;
  fTrackLNe     = 0.;
  fTrackLNe2    = 0.;

  fChargedStep  = 0.;
  fChargedStep2 = 0.;
  fNeutralStep  = 0.;
  fNeutralStep2 = 0.;

  fNGamma       = 0.;
  fNGamma2      = 0.;
  fNElec        = 0.;
  fNElec2       = 0.;
  fNPosit       = 0.;
  fNPosit2      = 0.;

  fNTauMinus    = 0.;
  fNTauMinus2   = 0.;
  fNPionMinus   = 0.;
  fNPionMinus2  = 0.;
  fNPionPlus    = 0.;
  fNPionPlus2   = 0.;
  fNPionZero    = 0.;
  fNPionZero2   = 0.;
  fNNuTau       = 0.;
  fNNuTau2      = 0.;
  fNMuMinus     = 0.;
  fNMuMinus2    = 0.;
  fNAntiNuMu    = 0.;
  fNAntiNuMu2   = 0.;
}


MyRunDataPerPrimary& MyRunDataPerPrimary::operator+=(const MyRunDataPerPrimary& right) {
  fNumPrimaries += right.fNumPrimaries;
  fEdep         += right.fEdep;
  fEdep2        += right.fEdep2;
  fTrackLCh     += right.fTrackLCh;
  fTrackLCh2    += right.fTrackLCh2;
  fTrackLNe     += right.fTrackLNe;
  fTrackLNe2    += right.fTrackLNe2;

  fChargedStep  += right.fChargedStep;
  fChargedStep2 += right.fChargedStep2;
  fNeutralStep  += right.fNeutralStep;
  fNeutralStep2 += right.fNeutralStep2;

  fNGamma       += right.fNGamma;
  fNGamma2      += right.fNGamma2;
  fNElec        += right.fNElec;
  fNElec2       += right.fNElec2;
  fNPosit       += right.fNPosit;
  fNPosit2      += right.fNPosit2;
    
  fNTauMinus    += right.fNTauMinus;
  fNTauMinus2   += right.fNTauMinus2;
  fNPionMinus   += right.fNPionMinus;
  fNPionMinus2  += right.fNPionMinus2;
  fNPionPlus    += right.fNPionPlus;
  fNPionPlus2   += right.fNPionPlus2;
  fNPionZero    += right.fNPionZero;
  fNPionZero2   += right.fNPionZero2;
  fNNuTau       += right.fNNuTau;
  fNNuTau2      += right.fNNuTau2;
  fNMuMinus     += right.fNMuMinus;
  fNMuMinus2    += right.fNMuMinus2;
  fNAntiNuMu    += right.fNAntiNuMu;
  fNAntiNuMu2   += right.fNAntiNuMu2;

  return *this;
}
