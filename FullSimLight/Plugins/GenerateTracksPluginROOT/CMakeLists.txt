cmake_minimum_required(VERSION 3.16...3.26)

set(CMAKE_CXX_STANDARD 17)

project("GenerateTracksPluginROOT")

# Set up the project. Check if we build it with GeoModel or individually
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    list(APPEND CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake)
    project("GenerateTracksPluginROOT" VERSION 1.0 LANGUAGES CXX)
    include(cmake_colors_defs)
    include(GNUInstallDirs)
    include(BuildType)
    include(configure_cpp_options)
    include(PrintBuildInfo)
    message(STATUS "${BoldGreen}Building ${PROJECT_NAME} individually, as a top-level project.${ColourReset}")
    include(configure_cpp_options)
    set(CMAKE_FIND_FRAMEWORK "LAST" CACHE STRING "Framework finding behaviour on macOS")
    find_package(GeoModelCore REQUIRED)
    find_package(FullSimLight REQUIRED)
else()
    message(STATUS "Building ${PROJECT_NAME} as part of the root project.")
    project("GenerateTracksPluginROOT" VERSION 1.0 LANGUAGES CXX)
endif()

# Find the header and source files.
file(GLOB HEADERS include/*.hh)
file(GLOB SOURCES src/*.cc)

set(PROJECT_SOURCES ${HEADERS} ${SOURCES} TracksPlugin.cc)

# Set up the library.
add_library(GenerateTracksPluginROOT SHARED ${PROJECT_SOURCES})

# Find and configure Geant4
find_package(Geant4 REQUIRED)
message(STATUS "Found Geant4: ${Geant4_INCLUDE_DIR}")

# Find HDF5
#find_package(HDF5 REQUIRED COMPONENTS CXX)

# Find ROOT. Use root-config to get include paths and libraries
find_package(ROOT REQUIRED COMPONENTS RIO)

# Use ROOT's provided macros and settings
include(${ROOT_USE_FILE})

# Add include directories
include_directories(${ROOT_INCLUDE_DIRS} ${Geant4_INCLUDE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Link the libraries
target_link_libraries(GenerateTracksPluginROOT PUBLIC 
    FullSimLight::FullSimLight 
    ${Geant4_LIBRARIES} 
    #${HDF5_CXX_LIBRARIES} 
    ${ROOT_LIBRARIES}
    ${CMAKE_DL_LIBS}
)

set_target_properties(GenerateTracksPluginROOT PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)

# Install the target
install(TARGETS GenerateTracksPluginROOT
    LIBRARY DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/FullSimLight/UserActionPlugins
    COMPONENT Runtime
    NAMELINK_COMPONENT Development
)

