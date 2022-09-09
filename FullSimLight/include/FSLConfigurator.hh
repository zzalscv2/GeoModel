#ifndef FSLConfigurator_h
#define FSLConfigurator_h 1

#include "G4Types.hh"
#include "G4String.hh"
#include "G4LogicalVolume.hh"
#include "G4VPhysicalVolume.hh"
#include "G4Material.hh"
#include "G4VSolid.hh"
#include "GeoModelKernel/GeoPhysVol.h"

// Units
#include "GeoModelKernel/Units.h"
#define SYSTEM_OF_UNITS GeoModelKernelUnits

#include <vector>
#include <nlohmann/json.hpp>
#include <fstream>


using json = nlohmann::json;

/**
 * @file    FSLConfigurator.hh
 * @author  Marilena Bandieramonte
 * @date   13.05.2022
 *
 */

namespace simConfig {



struct regionConfig {
    std::string   regionName;
    std::vector<G4String> rootLVNames;
    double  gammaCut;
    double  electronCut;
    double  positronCut;
    double  protonCut;
};

struct fslConfig{
    
    std::string geometry;
    std::string physicsList;
    int nEvents;
    
    std::string eventGeneratorName;
    std::string eventInputFile;
    std::string typeOfEvent;
    
    std::vector<std::string> sensitiveDetectors;
    std::string outputHitsFile;
    std::string outputHistoFile;
    
    std::vector<regionConfig> regionsData;
    
    std::string magFieldType;
    std::string magFieldIntensity;
    std::string magFieldMap;
    std::string magFieldPlugin;
    
    std::vector<std::string> userActions;


    std::vector<std::string> g4UiCommands;
};

extern fslConfig fsl;
extern regionConfig rc;
extern json jf;

void to_json(json& j, const fslConfig& p);

void to_json(json& j, const regionConfig& r);

void from_json(const json& j, fslConfig& p);

void from_json(const json& j, regionConfig& r);

void parse_json_file(std::string config_file_name);


} // namespace simConfig



//class FSLConfigurator {
//
//public:
//
//    FSLConfigurator(){};
//    ~FSLConfigurator(){};
//    FSLConfigurator(const FSLConfigurator&) = delete;
//    FSLConfigurator& operator=(const FSLConfigurator&) = delete;
//
//
//
//private:
//
//    simConfig::fslConfig fSimConfigurator;
//}; // FSLConfigurator

#endif // FSLConfigurator_h 1
