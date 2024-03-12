// ATLFieldManager.h

#ifndef ATLFieldManager_h
#define ATLFieldManager_h 1

#include "G4FieldManager.hh"

#include <string>
#include <unordered_map>
#include <memory>  // Add this include for std::unique_ptr
#include "G4Types.hh"
#include "G4MagneticField.hh"
#include "G4UniformMagField.hh"
#include "G4PropagatorInField.hh"
#include "G4FieldManagerStore.hh"
#include <vector>
#include <sstream>
#include <iterator>

#include "G4Track.hh"
#include "G4Region.hh"
#include "G4LogicalVolume.hh"
#include "G4VPhysicalVolume.hh"
#include "G4Material.hh"
#include "G4VSolid.hh"
//#include "G4bool.hh"   // Include this for G4bool
#include "G4ThreeVector.hh"
#include "G4SystemOfUnits.hh"

class G4ChordFinder;
class G4PropagatorInField;
class G4Track;
class G4Region;
class G4FieldManager;
//class MagneticField;

    
namespace atl {
    class G4Field : public G4MagneticField {
    public:
        // Constructor
        G4Field(const G4MagneticField* f, double d);

        // Destructor
        ~G4Field() override;

        void GetFieldValue(const G4double* pos, G4double* B) const override;

    private:
        const G4MagneticField* theATLMagneticField;
        double theDelta;
    };
}	


class ParameterSet {
public:
    ParameterSet(const std::unordered_map<std::string, double>& params)
        : parameters(params) {}

    void setDoubleParameter(const std::string& key, double value) {
        parameters[key] = value;
    }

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


template <typename T>
T ParameterSet::getParameter(const std::string& key) const {
    auto it = parameters.find(key);
    return (it != parameters.end()) ? static_cast<T>(it->second) : T{};
}


//class ATLFieldManager 
class ATLFieldManager : public G4FieldManager{
public:
    ATLFieldManager();
    ATLFieldManager(const ATLFieldManager&) = delete;
    ATLFieldManager(ATLFieldManager&&) = delete;
    ATLFieldManager& operator=(const ATLFieldManager&) = delete;
    //ATLFieldManager &operator=(ATLFieldManager &&) =delete;
    ~ATLFieldManager();

    void ConfigureForTrack(const G4Track*) override;
        
    void InitialiseForVolume( ParameterSet& params,
                             atl::G4Field* field,
                             G4ChordFinder* cfDefault,
                             G4ChordFinder *cfTracker,  
                             G4ChordFinder *cfBeamPipe,
                             const std::string& vol,
                            // const std::string& fieldType,
                            // const std::string& stepperName,
                            // double delta,
                             G4PropagatorInField* );


  
  // G4PropagatorInField* GetPropagatorInField();
  // void SetPropagatorInField(G4PropagatorInField* pFieldPropagator);
//  G4PropagatorInField* m_propagator = G4TransportationManager::GetTransportationManager()->GetPropagatorInField();
  
      inline G4ChordFinder* GetChordFinder();
     
     // inline G4PropagatorInField* GetPropagatorInField();
     // void SetPropagatorInField(G4PropagatorInField* pFieldPropagator);
      
     // inline void     SetLargestAcceptableStep( G4double newDist );
     // inline G4double GetLargestAcceptableStep();
      
  //  inline void SetDeltaChord(G4double newval) { m_dChordDefault = newval; } ///there are 3 Chord
    //inline G4double GetDeltaChord() const { return m_dChordDefault; }    
                             
    // void SetMinimumEpsilonStep(G4double MinimumEpsilonStep);
    // void SetMaximumEpsilonStep(G4double MaximumEpsilonStep);
    
private:
    bool isInsideBeampipe(const G4Track*);
    bool isInsideTracker(const G4Track*);
    void setDefaultChordFinder();
    void setChordFinderForTracker();
    void setChordFinderForBeampipe();

  //  void ConfigureForTrack(const G4Track*) ;

   // void printParameters(const std::string& region);


    void printParameters(const std::string& regionName);
    void printParametersForBeampipe(const std::string& regionName);


//  G4PropagatorInField* fFieldPropagator;
// inline void G4TransportationManager::SetPropagatorInField(G4PropagatorInField* pFieldPropagator) {
//  fFieldPropagator = pFieldPropagator;
// }
    std::unique_ptr<atl::G4Field> theField;
    G4ChordFinder* m_currChordFinder;
    G4ChordFinder* m_chordFinder;

    G4ChordFinder* m_chordFinderTracker;
    G4ChordFinder* m_chordFinderBeamPipe;
    G4PropagatorInField* m_propagator;
    //G4PropagatorInField* pFieldPropagator
    std::vector<const G4Region*> m_regions;

    double maxEpsStep; 
    double minEpsStep; 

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
};  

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
inline G4double ParameterSet::getParameter<G4double>(const std::string& key) const {
    return getDoubleParameter(key);
}

*/

