// ATLFieldManager.h

#ifndef ATLFieldManager_h
#define ATLFieldManager_h 1

#include "G4FieldManager.hh"

#include <string>
#include <unordered_map>
#include <memory>  // Add this include for std::unique_ptr
#include "G4Types.hh"
#include "G4MagneticField.hh"

#include <vector>
#include <sstream>
#include <iterator>


//#include "G4bool.hh"   // Include this for G4bool
#include "G4ThreeVector.hh"
#include "G4SystemOfUnits.hh"

class G4ChordFinder;
class G4PropagatorInField;
class G4Track;
class G4Region;
class MagneticField;


namespace atl {
    class Field : public G4MagneticField {
    public:
        // Constructor
        Field(const MagneticField* f, double d);

        // Destructor
        ~Field() override;

        void GetFieldValue(const G4double* pos, G4double* B) const override;

    private:
        const MagneticField* theATLMagneticField;
        double theDelta;
    };
}

// Class ParameterSet
/*
class ParameterSet {
public:
    ParameterSet(const std::unordered_map<std::string, double>& params)
        : parameters(params) {}

    double getDoubleParameter(const std::string& key) const {
        auto it = parameters.find(key);
        return (it != parameters.end()) ? it->second : 0.0;
    }

private:
    std::unordered_map<std::string, double> parameters;
};  */


class ParameterSet {
public:
    ParameterSet(const std::unordered_map<std::string, double>& params)
        : parameters(params) {}

    double getDoubleParameter(const std::string& key) const {
    auto it = parameters.find(key);
    return (it != parameters.end()) ? it->second : 0.0;
}
    std::string getStringParameter(const std::string& key) const {
        return parameters.count(key) ? std::to_string(parameters.at(key)) : "";
    }

    template <typename T>
    T getParameter(const std::string& key) const;
    
private:
    std::unordered_map<std::string, double> parameters;
};

template <>
std::vector<std::string> ParameterSet::getParameter<std::vector<std::string>>(const std::string& key) const {
    std::vector<std::string> result;
    if (parameters.count(key)) {
        std::istringstream iss(getStringParameter(key));
        std::copy(
            std::istream_iterator<std::string>(iss),
            std::istream_iterator<std::string>(),
            std::back_inserter(result)
        );
    }
    return result;
};

// Define ParameterSet class
/*
class ParameterSet {
public:
    ParameterSet(const std::unordered_map<std::string, double>& params,
                  const std::unordered_map<std::string, std::string>& params_str)
        : parameters(params), parameters_str(params_str) {}

    double getDoubleParameter(const std::string& key) const {
        auto it = parameters.find(key);
        return (it != parameters.end()) ? it->second : 0.0;
    }

    std::string getStringParameter(const std::string& key) const {
        auto it = parameters_str.find(key);
        return (it != parameters_str.end()) ? it->second : "";
    }

private:
    std::unordered_map<std::string, double> parameters;
    std::unordered_map<std::string, std::string> parameters_str;
};  */

//class ATLFieldManager 
class ATLFieldManager : public G4FieldManager{
public:
    ATLFieldManager();
    ATLFieldManager(const ATLFieldManager&) = delete;
    ATLFieldManager(ATLFieldManager&&) = default;
    ATLFieldManager& operator=(const ATLFieldManager&) = delete;
    ATLFieldManager& operator=(ATLFieldManager&&) = default;
    virtual ~ATLFieldManager() = default;

    void InitialiseForVolume(const ParameterSet& params,
                             atl::Field* field,
                             G4ChordFinder* cfDefault,
                            // G4ChordFinder* cfMonopole,
                             const std::string& vol,
                             const std::string& fieldType,
                             const std::string& stepperName,
                             double delta,
                             G4PropagatorInField*);

    void setMonopoleTracking(G4bool);

private:
    bool isInsideVacuum(const G4Track*);
    bool isInsideTracker(const G4Track*);
    void setDefaultChordFinder();
    void setChordFinderForTracker();
    void setChordFinderForBeampipe();
    void ConfigureForTrack(const G4Track*) ;
  //  void InitialiseForVolume();

    std::unique_ptr<atl::Field> theField;
    G4ChordFinder* m_currChordFinder;
    G4ChordFinder* m_chordFinder;
    G4ChordFinder* m_chordFinderMonopole;
    G4PropagatorInField* m_propagator;
    std::vector<const G4Region*> m_regions;

    double m_dChordDefault;
    double m_dIntersectionDefault;
    double m_dOneStepDefault;
    double m_stepMaxDefault;

    double m_dChordTracker;
    double m_dIntersectionTracker;
    double m_dOneStepTracker;
    double m_stepMaxTracker;

    double m_Rmax2;
    double m_Zmax;
    double m_energyThTracker;
    double m_energyThreshold;
    
    double m_dChordBeampipe;
    double m_dIntersectionBeampipe;
    double m_dOneStepBeampipe;
    double m_stepMaxBeampipe;

    bool m_cfTracker;
    bool m_cfBeampipe;
};

#endif  // ATLFieldManager_h

