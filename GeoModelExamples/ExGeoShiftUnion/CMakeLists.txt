# Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration

################################################################################
# Package: GeoShiftUnion
# author: Riccardo Maria BIANCHI @ CERN - Nov, 2018
# updated: Riccardo Maria BIANCHI @ CERN - Aug, 2025
################################################################################


#project(ExGeoShiftUnion)


# Compile with C++17
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# Find the needed dependencies, when building individually
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR) 
  find_package( GeoModelCore REQUIRED  ) 
  find_package( GeoModelIO REQUIRED ) 
endif()

# Find includes in current dir
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Populate a CMake variable with the sources
set(SRCS example_geoshiftunion.cpp )

# Tell CMake to create the helloworld executable
add_executable( example_GeoShiftUnion ${SRCS} )

# Link all needed libraries
target_link_libraries( example_GeoShiftUnion GeoModelCore::GeoModelKernel GeoModelIO::GeoModelWrite )
