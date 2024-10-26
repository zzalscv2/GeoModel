#include "TrksRunAction.h"
#include "TrksROOTFactory.h"  // ROOT factory instead of HDF5
#include <string>
#include <filesystem>
#include <set>


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

std::map<G4int, G4int> TrksRunAction::fgTrkNums;
std::mutex TrksRunAction::fgTrkNumsMutex;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

TrksRunAction::TrksRunAction()
{

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

TrksRunAction::~TrksRunAction()
{
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void TrksRunAction::BeginOfRunAction(const G4Run* /*aRun*/)
{
    if  (IsMaster())
    {
        using namespace std;
        namespace fs = std::filesystem;

        set<string> fileNames;
        string outputFileName; 

        // Check for an available file name
        fs::path pwdPath = fs::current_path();
        for (const auto & entry : fs::directory_iterator(pwdPath))
        {
            fileNames.insert(entry.path());
        }

        for (int i=0; true; ++i)
        {
            outputFileName = "Tracks_data";
            outputFileName += i == 0 ? "" : string("_") + to_string(i);
            outputFileName += ".root";  // Using .root extension instead of .h5

            if (fileNames.find( string(pwdPath) + "/" + outputFileName) == fileNames.end())
            {

                break;
            }

            cout << "A file...look here********" << outputFileName << " already exists in the working directory. " 
                 << "Looking for another file name....a good file name.\n";
        }

        // Open ROOT file using the ROOT factory
        TrksROOTFactory* rootFactory = TrksROOTFactory::GetInstance();
        rootFactory->OpenFile(outputFileName.c_str());

        G4cout << "ROOT file...*if you see this..means we are almost there*" << outputFileName << " opened for writing." << G4endl;
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void TrksRunAction::EndOfRunAction(const G4Run* /*aRun*/)
{
    if (IsMaster())
    {
        TrksROOTFactory* rootFactory = TrksROOTFactory::GetInstance();

        // Collect track numbers into a vector for storage
        std::vector<int> trkNumsVec;
        for (auto el : fgTrkNums)
        {
            trkNumsVec.push_back(el.second);
        }

        // Attention signor.. data handling is diff. in ROOT and hdf5
        // Call to save track numbers in ROOT file, if needed
        // This assumes `TrksROOTFactory` handles `trkNumsVec` appropriately.
        // For example, you could add a method to `TrksROOTFactory` to manage
        // this type of data if it’s not part of `Fill`.

        // Close the ROOT file
        rootFactory->CloseFile();

        G4cout << "The ROOT file has been created and closed successfully." << G4endl;
    }
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
