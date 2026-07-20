# Copyright (C) 2002-2020 CERN for the benefit of the ATLAS collaboration

file( GLOB MANPAGES man/man1/* )

configure_file(
   scripts/gmex-copy-vis-attributes.in
   ${CMAKE_CURRENT_BINARY_DIR}/gmex-copy-vis-attributes
   @ONLY )

# Add the executable.
add_executable( gmex src/main.cxx )

add_definitions (-DGXPLUGINDIR="${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}/gxplugins" )

target_link_libraries( gmex PRIVATE GXGui Qt${QT_VERSION}::Core )
target_compile_definitions( gmex PRIVATE
   GEOMODEL_INSTALL_PREFIX="${CMAKE_INSTALL_PREFIX}" )
source_group( "src" FILES "src/main.cxx" )

# Install the executable.
install( TARGETS gmex
   EXPORT ${PROJECT_NAME}-export
   LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR}
   COMPONENT Runtime )

install( PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/gmex-copy-vis-attributes
   DESTINATION ${CMAKE_INSTALL_BINDIR}
   COMPONENT Runtime )
   
install( FILES ${MANPAGES}
   DESTINATION ${CMAKE_INSTALL_PREFIX}/share/man/man1
   COMPONENT Runtime )
