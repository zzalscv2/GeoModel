# Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration

################################################################################
# Package: GeoActions
# author: Riccardo Maria BIANCHI @ CERN - Nov, 2018
# updated: Riccardo Maria BIANCHI, Aug 2025
################################################################################


#project(GeoActions)

# Compile with C++17
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR) # when building individually
  find_package( GeoModelCore REQUIRED  ) 
  find_package( GeoModelIO REQUIRED ) 
endif()

# Find includes in current dir
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Populate a CMake variable with the sources
set(SRCS example_geoaction.cpp MyVolAction.cxx MyVolActionFilter.cxx )

# Tell CMake to create the helloworld executable
add_executable( example_GeoAction ${SRCS} )

# Link all needed libraries
target_link_libraries( example_GeoAction GeoModelCore::GeoModelKernel GeoModelCore::GeoModelHelpers )
