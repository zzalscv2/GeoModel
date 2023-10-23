########################################################################
##  SET ALL VERBOSE LEVELS TO 0
## ---------------------------------------------------------------------
/control/verbose 0
/run/verbose 0
/event/verbose 0
/tracking/verbose 0
########################################################################
##  SET NUMBER OF THREADS (will be ignored in case of sequential Geant4)
## ---------------------------------------------------------------------
/run/numberOfThreads 1
/control/cout/prefixString G4Worker_
/FSLdet/StepMax 2.0 m
########################################################################
##  DETECTOR AND MAGNETIC FIELD
## ---------------------------------------------------------------------
###/FSLdet/setGdmlFile  atlas2018.gdml
## ---------------------------------------------------------------------
## To Switch off the field set it to 0 tesla
#/FSLdet/setDeltaIntersection 0.000001 mm
#/FSLdet/setDeltaIntersection 0.01 mm
/FSLdet/setDeltaIntersection 0.0001 mm
#/FSLdet/setDeltaOneStep 0.01 mm
#######################Epsilon########################################
/FSLdet/setEpsilonMin 0.3e-8 mm
#/FSLdet/setEpsilonMin 0.3e-7 mm
#/FSLdet/setEpsilonMin 0.3e-6 mm
#
/FSLdet/setEpsilonMax 1.0e-8 mm
#/FSLdet/setEpsilonMax 1.0e-7 mm
#/FSLdet/setEpsilonMax 1.0e-6 mm
#
#/FSLdet/setDeltaChord 0.5 mm
#/FSLdet/setDeltaChord 0.5 mm
#

#/FSLdet/StepMax
/FSLdet/setField 4.0 tesla
########################################################################
##  INIT
## ---------------------------------------------------------------------
/run/initialize
########################################################################
##  PRIMARY GENERATOR
## ---------------------------------------------------------------------
/FSLgun/primaryPerEvt 2
## ---------------------------------------------------------------------
/FSLgun/particle e-
## ---------------------------------------------------------------------
/FSLgun/energy  10 GeV
## ---------------------------------------------------------------------
####/FSLgun/direction  0 1 0
########################################################################
##  EXECUTE with 10 events and print the list of processes at the end
## ---------------------------------------------------------------------
#/run/beamOn 1
/run/beamOn 2
#/run/printProgress 1
## ---------------------------------------------------------------------
/process/list
