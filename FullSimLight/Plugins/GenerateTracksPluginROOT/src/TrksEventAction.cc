#include "TrksEventAction.h"
#include "TrksROOTFactory.h"  // Replace HDF5 factory with ROOT factory
#include "G4Event.hh"
#include "TrksRunAction.h"
#include <string>
#include "TH1F.h"
#include "TH2F.h"

using namespace std;


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4ThreadLocal std::map<int, int> TrksEventAction::gPDGs;
G4ThreadLocal std::map<int, std::vector<stepData>> TrksEventAction::trksInfoMap;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

TrksEventAction::TrksEventAction() {
    // Ensure the ROOT file is opened at the start
    TrksROOTFactory::OpenFile("output.root");
}

TrksEventAction::~TrksEventAction() {
    // Ensure the ROOT file is saved and closed at the end
    TrksROOTFactory::CloseFile();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void TrksEventAction::BeginOfEventAction(const G4Event*) {
    // This can be used to initialize event-specific data if needed
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void TrksEventAction::EndOfEventAction(const G4Event* anEvent)
{
    G4int eventNum = anEvent->GetEventID();
    TrksROOTFactory* rootFactory = TrksROOTFactory::GetInstance();

    // Lock the file for thread safety
    rootFactory->gWriteFileMutex.lock();

    // Get the ROOT file and TTree
    TFile* file = rootFactory->GetFile();
    if (!file) {
        G4cerr << "ROOT file not opened." << G4endl;
        rootFactory->gWriteFileMutex.unlock();
        return;
    }

    TTree* tree = static_cast<TTree*>(file->Get("EventTree"));
    if (!tree) {
        tree = new TTree("EventTree", "Track and event data");
        file->cd();
    }

    // Collect data for PDGs
    std::vector<int> gPDGsVec;
    for (const auto& el : gPDGs)
        gPDGsVec.push_back(el.second);

    // Collect track step data
    std::vector<float> xCoords, yCoords, zCoords;     // Position
    std::vector<float> pxCoords, pyCoords, pzCoords;  // Momentum components
    std::vector<float> energies;                      // Kinetic energy
    
    for (const auto& trkInfo : trksInfoMap) {
        const std::vector<stepData>& steps = trkInfo.second;
        for (const auto& step : steps) {
            xCoords.push_back(step.x);
            yCoords.push_back(step.y);
            zCoords.push_back(step.z);
            pxCoords.push_back(step.px);
            pyCoords.push_back(step.py);
            pzCoords.push_back(step.pz);
            energies.push_back(step.energy);
            
            // Fill histograms for x and px using TrksROOTFactory
            //TrksROOTFactory::FillHistograms(step.x, step.px);
        }
    }

    // Create branches if they don't already exist
    if (!tree->GetBranch("eventNum")) tree->Branch("eventNum", &eventNum, "eventNum/I");
    if (!tree->GetBranch("pdgCodes")) tree->Branch("pdgCodes", &gPDGsVec);
    if (!tree->GetBranch("x")) tree->Branch("x", &xCoords);
    if (!tree->GetBranch("y")) tree->Branch("y", &yCoords);
    if (!tree->GetBranch("z")) tree->Branch("z", &zCoords);
    if (!tree->GetBranch("px")) tree->Branch("px", &pxCoords);
    if (!tree->GetBranch("py")) tree->Branch("py", &pyCoords);
    if (!tree->GetBranch("pz")) tree->Branch("pz", &pzCoords);
    if (!tree->GetBranch("energy")) tree->Branch("energy", &energies);

    // Fill the tree with collected data
    tree->Fill();

    // Unlock the file and clear data
    rootFactory->gWriteFileMutex.unlock();
    gPDGs.clear();
    trksInfoMap.clear();

    // Track event data count in RunAction
    TrksRunAction::fgTrkNumsMutex.lock();
    TrksRunAction::fgTrkNums[eventNum] = gPDGsVec.size();
    TrksRunAction::fgTrkNumsMutex.unlock();
}

