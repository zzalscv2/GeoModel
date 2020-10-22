#include "MyPrimaryGenerator.hh"

#include "G4Event.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4PrimaryParticle.hh"
#include "G4PrimaryVertex.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"
#include "G4LorentzVector.hh"

#define SYSTEM_OF_UNITS GeoModelKernelUnits
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

MyPrimaryGenerator::MyPrimaryGenerator()
: G4VPrimaryGenerator()
{ }

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

MyPrimaryGenerator::~MyPrimaryGenerator()
{ }

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void MyPrimaryGenerator::GeneratePrimaryVertex(G4Event* event)
{
    fPrimaryTime = 0.;
    G4PrimaryVertex* vertex = new G4PrimaryVertex(fPrimaryPosition, fPrimaryTime);
    //
    G4PrimaryParticle* particle = new G4PrimaryParticle(fParticleDefinition);
    particle->SetMomentumDirection(fPrimaryDirection);
    particle->SetKineticEnergy(fPrimaryEnergy);
    
//    G4LorentzVector lv0 ( 0., 0., 0., 0. );
//    G4LorentzVector lv1 ( +1.12e+01,-1.21e+02,-1.30e+02,+1.75e+02);
//    double lifetime = ( (lv1-lv0).mag()/SYSTEM_OF_UNITS::c_light );
    
    particle->SetProperTime(fPrimaryLifetime);
    G4cout<<"Primary particle lifetime has been changed in: "<<particle->GetProperTime()/ns<< " nanoseconds" <<G4endl;
    //
    vertex->SetPrimary(particle);
    event->AddPrimaryVertex(vertex);
    
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

