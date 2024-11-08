#include "TrksROOTFactory.h"
#include <iostream>
#include "TH1F.h"
#include "TH2F.h"

// Static member initializations
TrksROOTFactory* TrksROOTFactory::fgInstance = nullptr;
TFile* TrksROOTFactory::fgFile = nullptr;
std::mutex TrksROOTFactory::gWriteFileMutex;

// Static histogram pointers
TH1F* TrksROOTFactory::hX = nullptr;
TH1F* TrksROOTFactory::hPx = nullptr;
TH2F* TrksROOTFactory::hXvsPx = nullptr;

TrksROOTFactory::TrksROOTFactory() {
    fgInstance = this;
}

TrksROOTFactory::~TrksROOTFactory() {
    CloseFile();
    fgInstance = nullptr;
}

TrksROOTFactory* TrksROOTFactory::GetInstance() {
    if (!fgInstance) {
        fgInstance = new TrksROOTFactory();
    }
    return fgInstance;
}

void TrksROOTFactory::OpenFile(const char* name) {
    gWriteFileMutex.lock();
    fgFile = new TFile(name, "RECREATE");
    if (fgFile && !fgFile->IsZombie()) {
        std::cout << "ROOT file " << name << " opened for writing." << std::endl;
        CreateHistograms();  // Initialize histograms when file is opened
    } else {
        std::cerr << "Error opening ROOT file " << name << std::endl;
    }
    gWriteFileMutex.unlock();
}

void TrksROOTFactory::CloseFile() {
    gWriteFileMutex.lock();
    if (fgFile) {
        fgFile->Write();  // Write all data to the file before closing
        fgFile->Close();
        delete fgFile;
        fgFile = nullptr;
        std::cout << "ROOT file closed successfully." << std::endl;
    }
    gWriteFileMutex.unlock();
}

void TrksROOTFactory::CreateHistograms() {
    // Initialize histograms only if they haven't been created yet
    if (!hX && !hPx && !hXvsPx) {
        hX = new TH1F("hX", "X Position Distribution; X [units]; Counts", 100, -10, 10);
        hPx = new TH1F("hPx", "Px Momentum Distribution; Px [units]; Counts", 100, -5, 5);
        hXvsPx = new TH2F("hXvsPx", "X vs Px; X [units]; Px [units]", 100, -10, 10, 100, -5, 5);
    }
}

void TrksROOTFactory::FillHistograms(float x, float px) {
    std::lock_guard<std::mutex> lock(gWriteFileMutex);  

    if (hX && hPx && hXvsPx) {
        hX->Fill(x);
        hPx->Fill(px);
        hXvsPx->Fill(x, px);
    } else {
        std::cerr << "Histograms not initialized. Call OpenFile() first." << std::endl;
    }
}
