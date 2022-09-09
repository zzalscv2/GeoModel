#include "FSLConfigurator.hh"

simConfig::fslConfig simConfig::fsl;
simConfig::regionConfig simConfig::rc;
json simConfig::jf;

void simConfig::to_json(json& j, const fslConfig& p) {
    j = json{{"Geometry", p.geometry},{"Physics list name", p.physicsList},{"Number of events", p.nEvents},{"Magnetic Field Intensity", p.magFieldIntensity},{"Generator", p.eventGeneratorName},{"Event input file", p.eventInputFile},{"Type of event", p.typeOfEvent},{"Sensitive Detector Extensions", p.sensitiveDetectors},{"Output Hits file", p.outputHitsFile},{"Output Histo file", p.outputHistoFile},{"Magnetic Field Type", p.magFieldType},{"Magnetic Field Map", p.magFieldMap},{"Magnetic Field Plugin", p.magFieldPlugin},{"User Action Extensions", p.userActions},{"g4ui_commands", p.g4UiCommands}};
}

void simConfig::to_json(json& j, const regionConfig& r) {
    j = json{{"RegionName", r.regionName},{"RootLVNames", r.rootLVNames},{"GammaCut", r.gammaCut},{"ElectronCut", r.electronCut},{"PositronCut", r.positronCut},{"ProtonCut", r.protonCut}};
}

void simConfig::from_json(const json& j, fslConfig& p) {
    p.geometry=j.at("Geometry").get<std::string>();
    p.physicsList=j.at("Physics list name").get<std::string>();
    p.nEvents=j.at("Number of events").get<int>();
    p.magFieldType=j.at("Magnetic Field Type").get<std::string>();
    p.magFieldIntensity=j.at("Magnetic Field Intensity").get<std::string>();
    p.eventGeneratorName=j.at("Generator").get<std::string>();
    p.eventInputFile=j.at("Event input file").get<std::string>();
    p.typeOfEvent=j.at("Type of event").get<std::string>();
    p.sensitiveDetectors=j.at("Sensitive Detector Extensions").get<std::vector<std::string>>();
    p.outputHitsFile=j.at("Output Hits file").get<std::string>();
    p.outputHistoFile=j.at("Output Histo file").get<std::string>();
    p.magFieldMap=j.at("Magnetic Field Map").get<std::string>();
    p.magFieldPlugin=j.at("Magnetic Field Plugin").get<std::string>();
    p.userActions=j.at("User Action Extensions").get<std::vector<std::string>>();

    p.g4UiCommands=j.at("g4ui_commands").get<std::vector<std::string>>();
    
}

void simConfig::from_json(const json& j, regionConfig& r) {
    r.regionName=j.at("RegionName").get<std::string>();
    r.rootLVNames=j.at("RootLVNames").get<std::vector<G4String>>();
    r.gammaCut=j.at("GammaCut").get<double>();
    r.electronCut=j.at("ElectronCut").get<double>();
    r.positronCut=j.at("PositronCut").get<double>();
    r.protonCut=j.at("ProtonCut").get<double>();

}

void simConfig::parse_json_file(std::string config_file_name)
{
    using simConfig::fsl;
    using simConfig::jf;

    std::ifstream ifs(config_file_name);
    jf=json::parse(ifs);
    
    //read and store the configuration into the fslConfig struct
    simConfig::from_json(jf, fsl);

}