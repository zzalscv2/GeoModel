#ifndef MyPrimaryGenerator_h
#define MyPrimaryGenerator_h 1

#include "G4VPrimaryGenerator.hh"
#include "G4ParticleDefinition.hh"

class G4Event;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class MyPrimaryGenerator : public G4VPrimaryGenerator
{
public:
    MyPrimaryGenerator();
    ~MyPrimaryGenerator();
    
public:
    virtual void GeneratePrimaryVertex(G4Event*);
    void SetParticleDefinition       (G4ParticleDefinition * pDef){fParticleDefinition = pDef;}
    void SetParticleEnergy           (double energy   ) {fPrimaryEnergy = energy;}
    void SetParticlePosition         (G4ThreeVector position ){fPrimaryPosition = position;}
    void SetParticleMomentumDirection(G4ThreeVector direction) {fPrimaryDirection = direction; }
    void SetParticleTime (double time){fPrimaryTime= time;}
    void SetParticleLifetime (double lifetime){fPrimaryLifetime= lifetime;}
    
private:
    double fPrimaryEnergy;
    double fPrimaryTime;
    double fPrimaryLifetime;
    G4ThreeVector fPrimaryPosition;
    G4ThreeVector fPrimaryDirection;
    G4ParticleDefinition* fParticleDefinition;
    
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif
