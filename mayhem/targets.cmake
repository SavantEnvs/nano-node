# Injected into upstream's top-level project with -DCMAKE_PROJECT_nano-node_INCLUDE=<this file>
# (no upstream file is edited). Upstream's targets are defined after project(), so the definitions
# are deferred to the end of the top-level directory.
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL include ${CMAKE_SOURCE_DIR}/mayhem/targets_body.cmake)

# gtest for the test build (upstream only adds it with NANO_TEST=ON, which pulls in every test suite).
# Subdirectories cannot be added from deferred code, so it is added here.
if(MAYHEM_MODE STREQUAL "test")
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  set(GOOGLETEST_VERSION 1.11.0) # as upstream does before adding gtest
  add_subdirectory(${CMAKE_SOURCE_DIR}/submodules/gtest/googletest ${CMAKE_BINARY_DIR}/mayhem_gtest EXCLUDE_FROM_ALL)
endif()
