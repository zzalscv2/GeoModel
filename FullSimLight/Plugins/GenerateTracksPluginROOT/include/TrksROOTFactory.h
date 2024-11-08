#ifndef __TrksROOTFactory_hh__
#define __TrksROOTFactory_hh__

#include "TFile.h"
#include "TTree.h"
#include "TH1F.h"
#include "TH2F.h"
#include <mutex>
#include <vector>

class TrksROOTFactory
{
public:
    static std::mutex gWriteFileMutex;

    static TrksROOTFactory* GetInstance();
    static void OpenFile(const char* name);
    static void CloseFile();
    static TFile* GetFile() { return fgFile; }

    static void CreateHistograms();  // Method to initialize histograms
    static void FillHistograms(float x, float px);  // Method to fill histograms

private:
    TrksROOTFactory();
    ~TrksROOTFactory();

    static TrksROOTFactory* fgInstance;
    static TFile* fgFile;

    // Static histograms for x, px, and x vs. px
    static TH1F* hX;
    static TH1F* hPx;
    static TH2F* hXvsPx;
};

#endif // __TrksROOTFactory_hh__
