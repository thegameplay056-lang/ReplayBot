
cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(ReplayBot VERSION 1.0.0)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    src/*.cpp
)

add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK!")
endif()

message(STATUS "Found Geode SDK: $ENV{GEODE_SDK}")

add_subdirectory(
    $ENV{GEODE_SDK}
    ${CMAKE_CURRENT_BINARY_DIR}/geode
)

# Disable Unity compilation for generated Geode bindings.
if (TARGET GeodeBindings)
    set_target_properties(GeodeBindings PROPERTIES
        UNITY_BUILD OFF
    )
else()
    message(FATAL_ERROR "GeodeBindings target was not created!")
endif()

# Work around fmt compatibility.
file(GLOB FMT_BASE_HEADERS
    "${CMAKE_SOURCE_DIR}/cpm-cache/fmt/*/include/fmt/base.h"
)

if (FMT_BASE_HEADERS)
    foreach(FMT_HEADER IN LISTS FMT_BASE_HEADERS)
        file(READ "${FMT_HEADER}" FMT_CONTENT)

        string(REGEX REPLACE
            "#[ \t]*define[ \t]+FMT_USE_CONSTEVAL[ \t]+1"
            "#define FMT_USE_CONSTEVAL 0"
            FMT_CONTENT
            "${FMT_CONTENT}"
        )

        file(WRITE "${FMT_HEADER}" "${FMT_CONTENT}")
    endforeach()

    message(STATUS "Applied fmt compatibility workaround.")
else()
    message(FATAL_ERROR "Could not locate fmt/base.h!")
endif()

setup_geode_mod(${PROJECT_NAME})

# Reapply Unity build setting after Geode mod setup.
set_target_properties(GeodeBindings PROPERTIES
    UNITY_BUILD OFF
)

# Fix missing class definitions in generated binding sources.
set_source_files_properties(
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/source/DynamicObjectAction.cpp"
    PROPERTIES
    COMPILE_OPTIONS "-include;Geode/binding/EffectGameObject.hpp"
)

set_source_files_properties(
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/source/EditorUI.cpp"
    PROPERTIES
    COMPILE_OPTIONS "-include;Geode/binding/LevelEditorLayer.hpp"
)

message(STATUS "Applied generated binding header workarounds.")

get_target_property(REPLAYBOT_UNITY_STATUS GeodeBindings UNITY_BUILD)

message(STATUS "GeodeBindings Unity build status: ${REPLAYBOT_UNITY_STATUS}")
