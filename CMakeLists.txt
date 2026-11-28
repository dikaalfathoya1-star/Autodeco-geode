cmake_minimum_required(VERSION 3.21)
project(AutoDeco VERSION 1.0.0)

# Geode SDK is supplied by the Geode CLI / SDK installation.
if (NOT DEFINED GEODE_SDK)
    message(FATAL_ERROR "GEODE_SDK is not set. Install Geode SDK and build with: geode build -p android64")
endif()
add_subdirectory(${GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})
setup_geode_mod(${PROJECT_NAME})
