
#include "MyRun.hh"

#include "MyEventDataPerPrimary.hh"
#include "MyPrimaryGeneratorAction.hh"
#include "G4SystemOfUnits.hh"

#include <iomanip>


MyRun::MyRun() : G4Run() {
  fNumPrimaryTypes = MyPrimaryGeneratorAction::GetNumberOfPrimaryTypes();
  fRunDataPerPrimary.resize(fNumPrimaryTypes);
  for (G4int ipt=0; ipt<fNumPrimaryTypes; ++ipt) {
    fRunDataPerPrimary[ipt].Clear();
  }
}


MyRun::~MyRun() {
  fRunDataPerPrimary.clear();
}


void MyRun::FillPerEvent(const MyEventDataPerPrimary& data, G4int primtypeindx) {
  MyRunDataPerPrimary& runData = fRunDataPerPrimary[primtypeindx];
  runData.fEdep        += data.fEdep;         runData.fEdep2        += data.fEdep*data.fEdep;
  runData.fTrackLCh    += data.fTrackLCh;     runData.fTrackLCh2    += data.fTrackLCh*data.fTrackLCh;
  runData.fTrackLNe    += data.fTrackLNe;     runData.fTrackLNe2    += data.fTrackLNe*data.fTrackLNe;
  runData.fChargedStep += data.fChargedStep;  runData.fChargedStep2 += data.fChargedStep*data.fChargedStep;
  runData.fNeutralStep += data.fNeutralStep;  runData.fNeutralStep2 += data.fNeutralStep*data.fNeutralStep;
  runData.fNGamma      += data.fNGamma;       runData.fNGamma2      += data.fNGamma*data.fNGamma;
  runData.fNElec       += data.fNElec;        runData.fNElec2       += data.fNElec*data.fNElec;
  runData.fNPosit      += data.fNPosit;       runData.fNPosit2      += data.fNPosit*data.fNPosit;
  runData.fNTauMinus   += data.fNTauMinus;    runData.fNTauMinus2   += data.fNTauMinus*data.fNTauMinus;
  runData.fNPionMinus  += data.fNPionMinus;   runData.fNPionMinus2  += data.fNPionMinus*data.fNPionMinus;
  runData.fNPionPlus   += data.fNPionPlus;    runData.fNPionPlus2   += data.fNPionPlus*data.fNPionPlus;
  runData.fNPionZero   += data.fNPionZero;    runData.fNPionZero2   += data.fNPionZero*data.fNPionZero;
  runData.fNNuTau      += data.fNNuTau;       runData.fNNuTau2      += data.fNNuTau*data.fNNuTau;
  runData.fNMuMinus    += data.fNMuMinus;     runData.fNMuMinus2    += data.fNMuMinus*data.fNMuMinus;
  runData.fNAntiNuMu   += data.fNAntiNuMu;    runData.fNAntiNuMu2   += data.fNAntiNuMu*data.fNAntiNuMu;
}


void MyRun::Merge(const G4Run* run) {
  const MyRun* localRun = static_cast<const MyRun*>(run);
  if (localRun) {
    for (G4int ipt=0; ipt<fNumPrimaryTypes; ++ipt) {
      fRunDataPerPrimary[ipt] += localRun->GetRunDataPerPrimary(ipt);
    }
  }
  G4Run::Merge(run);
}


void MyRun::EndOfRun() {
  G4int  numEvents    = GetNumberOfEvent();
  G4int  numPrimaries = 0;
  for (G4int ipt=0; ipt<fNumPrimaryTypes; ++ipt) {
    numPrimaries += fRunDataPerPrimary[ipt].fNumPrimaries;
  }
  std::ios::fmtflags mode = G4cout.flags();
  G4int  prec = G4cout.precision(2);
  G4cout<< " \n ==================================   Run summary   ===================================== \n" << G4endl;
  G4cout<< std::setprecision(4);
  G4cout<< "    Number of events        = " << numEvents                                                     << G4endl;
  G4cout<< "    Total number of primary = " << numPrimaries                                                  << G4endl;
  G4cout<< " \n ---------------------------------------------------------------------------------------- \n" << G4endl;
  // compute and print run statistics per primary type per primary
  for (G4int ipt=0; ipt<fNumPrimaryTypes; ++ipt) {
    MyRunDataPerPrimary& runData = fRunDataPerPrimary[ipt];
    G4int     nPrimaries = runData.fNumPrimaries;
    G4double  norm = static_cast<G4double>(nPrimaries);
    if (norm>0.) {
      norm = 1./norm;
    } else {
      continue;
    }
    //compute and print statistic
    //
    G4String primName   = MyPrimaryGeneratorAction::GetPrimaryName(ipt);
    G4double meanEdep   = runData.fEdep*norm;
    G4double rmsEdep    = std::sqrt(std::abs(runData.fEdep2*norm-meanEdep*meanEdep));
    G4double meanLCh    = runData.fTrackLCh*norm;
    G4double rmsLCh     = std::sqrt(std::abs(runData.fTrackLCh2*norm-meanLCh*meanLCh));
    G4double meanLNe    = runData.fTrackLNe*norm;
    G4double rmsLNe     = std::sqrt(std::abs(runData.fTrackLNe2*norm-meanLNe*meanLNe));
    G4double meanStpCh  = runData.fChargedStep*norm;
    G4double rmsStpCh   = std::sqrt(std::abs(runData.fChargedStep2*norm-meanStpCh*meanStpCh));
    G4double meanStpNe  = runData.fNeutralStep*norm;
    G4double rmsStpNe   = std::sqrt(std::abs(runData.fNeutralStep2*norm-meanStpNe*meanStpNe));
    G4double meanNGam   = runData.fNGamma*norm;
    G4double rmsNGam    = std::sqrt(std::abs(runData.fNGamma2*norm-meanNGam*meanNGam));
    G4double meanNElec  = runData.fNElec*norm;
    G4double rmsNElec   = std::sqrt(std::abs(runData.fNElec2*norm-meanNElec*meanNElec));
    G4double meanNPos   = runData.fNPosit*norm;
    G4double rmsNPos    = std::sqrt(std::abs(runData.fNPosit2*norm-meanNPos*meanNPos));
    G4double meanNTauMinus   = runData.fNTauMinus*norm;
    G4double rmsNTauMinus    = std::sqrt(std::abs(runData.fNTauMinus2*norm-meanNTauMinus*meanNTauMinus));
    G4double meanNPionMinus  = runData.fNPionMinus*norm;
    G4double rmsNPionMinus   = std::sqrt(std::abs(runData.fNPionMinus2*norm-meanNPionMinus*meanNPionMinus));
    G4double meanNPionPlus   = runData.fNPionPlus*norm;
    G4double rmsNPionPlus    = std::sqrt(std::abs(runData.fNPionPlus2*norm-meanNPionPlus*meanNPionPlus));
    G4double meanNPionZero   = runData.fNPionZero*norm;
    G4double rmsNPionZero    = std::sqrt(std::abs(runData.fNPionZero2*norm-meanNPionZero*meanNPionZero));
    G4double meanNNuTau      = runData.fNNuTau*norm;
    G4double rmsNNuTau       = std::sqrt(std::abs(runData.fNNuTau2*norm-meanNNuTau*meanNNuTau));
    G4double meanNMuMinus    = runData.fNMuMinus*norm;
    G4double rmsNMuMinus     = std::sqrt(std::abs(runData.fNMuMinus2*norm-meanNMuMinus*meanNMuMinus));
    G4double meanNAntiNuMu   = runData.fNAntiNuMu*norm;
    G4double rmsNAntiNuMu    = std::sqrt(std::abs(runData.fNAntiNuMu2*norm-meanNAntiNuMu*meanNAntiNuMu));
    G4cout<< "  Number of primaries        = " << nPrimaries  << "  " << primName                             <<G4endl;
    G4cout<< "  Total energy deposit per primary = " << meanEdep/GeV <<  " +- " << rmsEdep/GeV << " [GeV]"    <<G4endl;
    G4cout<< G4endl;
    G4cout<< "  Total track length (charged) per primary = " << meanLCh/cm << " +- " << rmsLCh/cm <<  " [cm]" <<G4endl;
    G4cout<< "  Total track length (neutral) per primary = " << meanLNe/cm << " +- " << rmsLNe/cm <<  " [cm]" <<G4endl;
    G4cout<< G4endl;
    G4cout<< "  Number of steps (charged) per primary = " << meanStpCh << " +- " << rmsStpCh << G4endl;
    G4cout<< "  Number of steps (neutral) per primary = " << meanStpNe << " +- " << rmsStpNe << G4endl;
    G4cout<< G4endl;
    G4cout<< "  Number of secondaries per primary : " << G4endl
          << "     Gammas    =  " << meanNGam      <<  " +- " << rmsNGam  << G4endl
          << "     Electrons =  " << meanNElec     <<  " +- " << rmsNElec << G4endl
          << "     Positrons =  " << meanNPos      <<  " +- " << rmsNPos  << G4endl
          << "     Tau-      =  " << meanNTauMinus  <<  " +- " << rmsNTauMinus  << G4endl
          << "     Pion-     =  " << meanNPionMinus <<  " +- " << rmsNPionMinus << G4endl
          << "     Pion+     =  " << meanNPionPlus  <<  " +- " << rmsNPionPlus  << G4endl
          << "     Pion0     =  " << meanNPionZero  <<  " +- " << rmsNPionZero  << G4endl
          << "     NuTau     =  " << meanNNuTau     <<  " +- " << rmsNNuTau     << G4endl
          << "     Mu-       =  " << meanNMuMinus   <<  " +- " << rmsNMuMinus   << G4endl
          << "     AntiNuMu- =  " << meanNAntiNuMu  <<  " +- " << rmsNAntiNuMu  << G4endl;
    G4cout<< " ......................................................................................... \n" << G4endl;
  }
  G4cout<< " \n ======================================================================================== \n" << G4endl;

  G4cout.setf(mode,std::ios::floatfield);
  G4cout.precision(prec);
}
