# Copyright (C) 2002-2021 CERN for the benefit of the ATLAS collaboration

# Find the header and source files.
file( GLOB SOURCES src/*.cxx )
file( GLOB HEADERS GeoGeometryGeneric/*.h GeoGeometryGeneric/*.tpp )

# Create the library.
add_library( GeoGeometryGeneric SHARED ${HEADERS} ${SOURCES} )
target_link_libraries( GeoGeometryGeneric PUBLIC Eigen3::Eigen GeoGenericFunctions GeoModelKernel
   ${CMAKE_DL_LIBS} )
target_include_directories( GeoGeometryGeneric PUBLIC
   $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
   $<INSTALL_INTERFACE:include> )
source_group( "GeoGeometryGeneric" FILES ${HEADERS} )
source_group( "src" FILES ${SOURCES} )
set_target_properties( GeoGeometryGeneric PROPERTIES
   VERSION ${PROJECT_VERSION}
   SOVERSION ${PROJECT_VERSION_MAJOR} )

# Code in this file makes heavy use of eigen and runs orders of magnitude
# more slowly without optimization.  So force this to be optimized even
# in debug builds.  If you need to debug it you might want to change this.
# Specifying optimization via an attribute on the particular
# function didn't work, because that still didn't allow inlining.
if ( "${CMAKE_BUILD_TYPE}" STREQUAL "Debug" )
  set_source_files_properties(
     ${CMAKE_CURRENT_SOURCE_DIR}/src/GeoXF.cxx
     ${CMAKE_CURRENT_SOURCE_DIR}/src/GeoAlignableTransform.cxx
     PROPERTIES
     COMPILE_FLAGS "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}"
     COMPILE_DEFINITIONS "FLATTEN" )
endif()

# Set up an alias with the same name that you would get by "finding" a pre-built
# version of the library.
add_library( GeoModelCore::GeoGeometryGeneric ALIAS GeoGeometryGeneric )

# Install the library.
install(TARGETS GeoGeometryGeneric
    EXPORT ${PROJECT_NAME}-export
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            COMPONENT          Runtime
            NAMELINK_COMPONENT Development   # Requires CMake 3.12
)
install( FILES ${HEADERS}
   DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/GeoGeometryGeneric
   COMPONENT Development )


   file(GLOB_RECURSE files "tests/*.cxx")
foreach(_exeFile ${files})
  get_filename_component(_theExec ${_exeFile} NAME_WE)
  get_filename_component(_theLoc ${_exeFile} DIRECTORY)
  
  if(${_theLoc} MATCHES "DoNotBuild")
    continue()
  endif() 
  
  add_executable(${_theExec} ${_exeFile})
  target_link_libraries( ${_theExec} GeoGeometryGeneric)
  add_test(NAME ${_theExec}
           COMMAND ${_theExec})

endforeach()

