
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
endif()

setup_geode_mod(${PROJECT_NAME})

set_target_properties(GeodeBindings PROPERTIES
    UNITY_BUILD OFF
)

# Standard library and Geode constructor headers.
target_compile_options(GeodeBindings PRIVATE
    "SHELL:-include vector"
    "SHELL:-include Geode/DefaultInclude.hpp"
)

message(STATUS "Applied Geode include workarounds.")

# Generated binding headers.
set(EFFECT_GAME_OBJECT_HEADER
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/EffectGameObject.hpp"
)

set(LEVEL_EDITOR_LAYER_HEADER
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/LevelEditorLayer.hpp"
)

# Find generated binding source files.
file(GLOB_RECURSE DYNAMIC_OBJECT_SOURCES
    "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/DynamicObjectAction.cpp"
)

file(GLOB_RECURSE EDITOR_UI_SOURCES
    "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/EditorUI.cpp"
)

# DynamicObjectAction workaround.
if (DYNAMIC_OBJECT_SOURCES AND EXISTS "${EFFECT_GAME_OBJECT_HEADER}")
    foreach(SOURCE_FILE IN LISTS DYNAMIC_OBJECT_SOURCES)
        set_source_files_properties(
            "${SOURCE_FILE}"
            TARGET_DIRECTORY GeodeBindings
            PROPERTIES
            COMPILE_OPTIONS "-include;${EFFECT_GAME_OBJECT_HEADER}"
        )
    endforeach()

    message(STATUS "Applied DynamicObjectAction include workaround.")
endif()

# EditorUI workaround.
if (EDITOR_UI_SOURCES AND EXISTS "${LEVEL_EDITOR_LAYER_HEADER}")
    foreach(SOURCE_FILE IN LISTS EDITOR_UI_SOURCES)
        set_source_files_properties(
            "${SOURCE_FILE}"
            TARGET_DIRECTORY GeodeBindings
            PROPERTIES
            COMPILE_OPTIONS "-include;${LEVEL_EDITOR_LAYER_HEADER}"
        )
    endforeach()

    message(STATUS "Applied EditorUI include workaround.")
endif()

# Cocos2d sprite header.
set(CCSPRITE_HEADER
    "$ENV{GEODE_SDK}/loader/include/Geode/cocos/sprite_nodes/CCSprite.h"
)

# CCMenuItemToggler workaround.
file(GLOB_RECURSE TOGGLER_SOURCES
    "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CCMenuItemToggler.cpp"
)

set(CCMENU_ITEM_HEADER
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/CCMenuItemSpriteExtra.hpp"
)

if (TOGGLER_SOURCES AND
    EXISTS "${CCSPRITE_HEADER}" AND
    EXISTS "${CCMENU_ITEM_HEADER}")

    foreach(SOURCE_FILE IN LISTS TOGGLER_SOURCES)
        set_source_files_properties(
            "${SOURCE_FILE}"
            TARGET_DIRECTORY GeodeBindings
            PROPERTIES
            COMPILE_OPTIONS
            "-include;${CCSPRITE_HEADER};-include;${CCMENU_ITEM_HEADER}"
        )
    endforeach()

    message(STATUS "Applied CCMenuItemToggler include workaround.")
endif()

# CCMenuItemSpriteExtra workaround.
file(GLOB_RECURSE SPRITE_EXTRA_SOURCES
    "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CCMenuItemSpriteExtra.cpp"
)

if (SPRITE_EXTRA_SOURCES AND EXISTS "${CCSPRITE_HEADER}")
    foreach(SOURCE_FILE IN LISTS SPRITE_EXTRA_SOURCES)
        set_source_files_properties(
            "${SOURCE_FILE}"
            TARGET_DIRECTORY GeodeBindings
            PROPERTIES
            COMPILE_OPTIONS "-include;${CCSPRITE_HEADER}"
        )
    endforeach()

    message(STATUS "Applied CCMenuItemSpriteExtra include workaround.")
endif()

# CCTexturePVR workaround.
file(GLOB_RECURSE TEXTURE_PVR_SOURCES
    "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CCTexturePVR.cpp"
)

set(CC_TEXTURE_2D_HEADER
    "$ENV{GEODE_SDK}/loader/include/Geode/cocos/textures/CCTexture2D.h"
)

if (TEXTURE_PVR_SOURCES AND EXISTS "${CC_TEXTURE_2D_HEADER}")
    foreach(SOURCE_FILE IN LISTS TEXTURE_PVR_SOURCES)
        set_source_files_properties(
            "${SOURCE_FILE}"
            TARGET_DIRECTORY GeodeBindings
            PROPERTIES
            COMPILE_OPTIONS "-include;${CC_TEXTURE_2D_HEADER}"
        )
    endforeach()

    message(STATUS "Applied CCTexturePVR include workaround.")
endif()

# EnterEffectInstance incomplete-type workaround.
file(GLOB_RECURSE ENTER_EFFECT_SOURCES
    "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/EnterEffectInstance.cpp"
)

set(ENTER_EFFECT_ANIM_VALUE_HEADER
    "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/EnterEffectAnimValue.hpp"
)

if (ENTER_EFFECT_SOURCES AND EXISTS "${ENTER_EFFECT_ANIM_VALUE_HEADER}")
    foreach(SOURCE_FILE IN LISTS ENTER_EFFECT_SOURCES)
        set_source_files_properties(
            "${SOURCE_FILE}"
            TARGET_DIRECTORY GeodeBindings
            PROPERTIES
            COMPILE_OPTIONS "-include;${ENTER_EFFECT_ANIM_VALUE_HEADER}"
        )
    endforeach()

    message(STATUS "Applied EnterEffectInstance include workaround.")
else()
    message(WARNING
        "EnterEffectInstance workaround could not find its source or EnterEffectAnimValue.hpp."
    )
endif()

get_target_property(REPLAYBOT_UNITY_STATUS
    GeodeBindings UNITY_BUILD
)

message(STATUS
    "GeodeBindings Unity build status: ${REPLAYBOT_UNITY_STATUS}"
)
