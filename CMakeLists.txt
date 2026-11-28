cmake_minimum_required(VERSION 3.21)
project(ReplayBot VERSION 1.0.0)

# The Geode build action / local Geode SDK provides this directory.
add_subdirectory(geode)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
setup_geode_mod(${PROJECT_NAME} SOURCES ${SOURCES})
