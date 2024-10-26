#include "TrksROOTFactory.h"
#include "G4UnitsTable.hh"

// Singleton instance and static variables
TrksROOTFactory* TrksROOTFactory::fgInstance = nullptr;
TFile* TrksROOTFactory::fgFile = nullptr;
std::mutex TrksROOTFactory::gWriteFileMutex;

TrksROOTFactory::TrksROOTFactory()
{
    fgInstance = this;
}

TrksROOTFactory::~TrksROOTFactory()
{
    // Close and delete the ROOT file if open
    CloseFile();
    fgInstance = nullptr;
}

TrksROOTFactory* TrksROOTFactory::GetInstance()
{
    if (!fgInstance)
        fgInstance = new TrksROOTFactory;
    return fgInstance;
}

void TrksROOTFactory::OpenFile(const char* name)
{
    fgFile = new TFile(name, "RECREATE");
    G4cout << "ROOT file " << name << " opened for writing." << G4endl;
}

void TrksROOTFactory::CloseFile()
{
    if (fgFile)
    {
        fgFile->Write();  // Write all data to the file before closing
        fgFile->Close();
        delete fgFile;
        fgFile = nullptr;
        G4cout << "ROOT file closed successfully." << G4endl;
    }
}
