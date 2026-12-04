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

if (NOT TARGET GeodeBindings)
    message(FATAL_ERROR "GeodeBindings target was not created!")
endif()

set_target_properties(GeodeBindings PROPERTIES
    UNITY_BUILD OFF
)

# fmt compatibility workaround.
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

# Keep generated bindings out of Unity builds.
set_target_properties(GeodeBindings PROPERTIES
    UNITY_BUILD OFF
)

# Generated binding source files.
set(DYNAMIC_OBJECT_SOURCE
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/source/DynamicObjectAction.cpp"
)

set(EDITOR_UI_SOURCE
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/source/EditorUI.cpp"
)

# Generated class definition headers.
set(EFFECT_GAME_OBJECT_HEADER
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/EffectGameObject.hpp"
)

set(LEVEL_EDITOR_LAYER_HEADER
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/LevelEditorLayer.hpp"
)

if (NOT EXISTS "${EFFECT_GAME_OBJECT_HEADER}")
    message(FATAL_ERROR "EffectGameObject.hpp was not generated!")
endif()

if (NOT EXISTS "${LEVEL_EDITOR_LAYER_HEADER}")
    message(FATAL_ERROR "LevelEditorLayer.hpp was not generated!")
endif()

# Apply source properties in the directory where GeodeBindings was created.
set_source_files_properties(
    "${DYNAMIC_OBJECT_SOURCE}"
    TARGET_DIRECTORY GeodeBindings
    PROPERTIES
    COMPILE_OPTIONS "-include;${EFFECT_GAME_OBJECT_HEADER}"
)

set_source_files_properties(
    "${EDITOR_UI_SOURCE}"
    TARGET_DIRECTORY GeodeBindings
    PROPERTIES
    COMPILE_OPTIONS "-include;${LEVEL_EDITOR_LAYER_HEADER}"
)

# Verify that CMake actually registered the options.
get_source_file_property(
    DYNAMIC_OBJECT_OPTIONS
    "${DYNAMIC_OBJECT_SOURCE}"
    TARGET_DIRECTORY GeodeBindings
    COMPILE_OPTIONS
)

get_source_file_property(
    EDITOR_UI_OPTIONS
    "${EDITOR_UI_SOURCE}"
    TARGET_DIRECTORY GeodeBindings
    COMPILE_OPTIONS
)

message(STATUS "DynamicObjectAction options: ${DYNAMIC_OBJECT_OPTIONS}")
message(STATUS "EditorUI options: ${EDITOR_UI_OPTIONS}")

message(STATUS "GeodeBindings Unity build status: OFF")
