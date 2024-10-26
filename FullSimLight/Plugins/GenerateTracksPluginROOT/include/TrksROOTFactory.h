#ifndef __TrksROOTFactory_hh__
#define __TrksROOTFactory_hh__

#include "TFile.h"
#include "TTree.h"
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

private:
    TrksROOTFactory();
    ~TrksROOTFactory();

    static TrksROOTFactory* fgInstance;
    static TFile* fgFile;
};

#endif // __TrksROOTFactory_hh__
