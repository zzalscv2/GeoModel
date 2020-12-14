/*
  Copyright (C) 2002-2020 CERN for the benefit of the ATLAS collaboration
*/

#include "G4ThreeVector.hh"
#include "G4Field.hh"

#include "SwitchingFieldManager.hh"
#include "G4ChordFinder.hh"

#include "G4Track.hh"
#include "G4MuonPlus.hh"
#include "G4MuonMinus.hh"

SwitchingFieldManager::SwitchingFieldManager( G4Field* detectorField )
   :  G4FieldManager( detectorField ),
      m_savedField( detectorField )
{}

SwitchingFieldManager::~SwitchingFieldManager()
{
    std::cout<<"Destructor SwitchingFieldManager. \nStatistics:"<<std::endl;
    std::cout<<"N. of times turned field OFF: "<<counterOFF<<std::endl;
    std::cout<<"N. of times turned field ON: "<<counterON<<std::endl;
    std::cout<<"N. of times field exists: "<<counterFieldExist<<std::endl;
    std::cout<<"N. of times field does not exist: "<<counterFieldNotExist<<std::endl;
    std::cout<<"============== "<<std::endl;
}

//  Inside Calo area switch off the B-field.
//
void SwitchingFieldManager::ConfigureForTrack(const G4Track * track)
{
   assert(  GetDetectorField() == m_savedField
         || GetDetectorField() == nullptr );
   // Must ensure that SetDetectorField() has NOT been called to establish
   //   a different field by an inside entity
   //   ... it would invalidate our assumptions !

   const bool isMuonTrack = (track->GetDefinition()==G4MuonPlus::Definition() ||
                             track->GetDefinition()==G4MuonMinus::Definition() );

   const G4ThreeVector position = track->GetPosition();

   // const G4double  rXY = position.rho(); // or .perp() sqrt(x*x + y*y)
   const G4double  rXY = sqrt(position.x()*position.x() + position.y()*position.y()); // according to JA this should be faster
   const G4double  Z = position.z();
   const G4double  dOffset = 100.0; // 'zero field area' dOffset mm away of the Calo boudaries

   // const bool outSide = rXY > m_radiusXYmax; outSide -> inSide
   const bool inSide = (rXY > m_radiusXYmin + dOffset) && (rXY < m_radiusXYmax - dOffset) && (abs(Z) < m_Zmax - dOffset);
   if(DoesFieldExist()) counterFieldExist++;
   else counterFieldNotExist++;
   
   if( inSide && DoesFieldExist() && !isMuonTrack) // GetDetectorField() != nullptr
   {
      ProposeDetectorField( nullptr );
      //G4cout.setf( std::ios_base::fmtflags(0), std::ios_base::floatfield );
      //G4cout << "Switching field OFF at Rxy= " << rXY << " and Z=" << Z << G4endl;
      counterOFF++;
   }
   else if ( !inSide && !DoesFieldExist() )
   {
      ProposeDetectorField( m_savedField );
      //G4cout.setf( std::ios_base::fmtflags(0), std::ios_base::floatfield );
      //G4cout << "Switching field ON at Rxy= " << rXY << " and Z=" << Z << G4endl;
      counterON++;
   }
}


G4FieldManager* SwitchingFieldManager::Clone() const
{
   G4Field* cloneField = m_savedField->Clone();
   auto clone= new SwitchingFieldManager( cloneField );

   clone->SetMinimumEpsilonStep( this->GetMinimumEpsilonStep() );
   clone->SetMaximumEpsilonStep( this->GetMaximumEpsilonStep() );
   clone->SetDeltaOneStep(       this->GetDeltaOneStep() );
   clone->SetDeltaIntersection(  this->GetDeltaIntersection()  );

   clone->GetChordFinder()->SetDeltaChord( this->GetChordFinder()->GetDeltaChord() );
   // This lives in our chord finder ...
   
   return clone;
}

