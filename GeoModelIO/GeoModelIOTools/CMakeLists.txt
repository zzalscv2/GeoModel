# Copyright (C) 2002-2024 CERN for the benefit of the ATLAS collaboration

################################################################################
# Package: GeoModelIOTools
# author: Riccardo Maria BIANCHI @ CERN - Nov, 2024
################################################################################

cmake_minimum_required(VERSION 3.16...3.26)

project(GeoModelIOTools)

# Compile with C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# Find the needed dependencies, when building individually
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR) 
  find_package( GeoModelCore REQUIRED ) 
  find_package( GeoModelIO REQUIRED )
  find_package( GeoModelIOHelpers REQUIRED )
endif()

# Find includes in current dir
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Populate a CMake variable with the sources
set(SRC_PRINTTREE printTree.cpp )

# Tell CMake to create the helloworld executable
add_executable( printTree ${SRC_PRINTTREE} )

# Link all needed libraries
target_link_libraries( printTree GeoModelCore::GeoModelKernel GeoModelIO::GeoModelIOHelpers)
