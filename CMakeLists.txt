
cmake_minimum_required(VERSION 3.21)

project(ReplayBot VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

# Find all source files.
file(GLOB_RECURSE SOURCES
    src/*.cpp
)

# Create the mod library.
add_library(${PROJECT_NAME} SHARED ${SOURCES})

# Find the Geode SDK.
if(NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR
        "GEODE_SDK environment variable is not set."
    )
endif()

set(GEODE_SDK "$ENV{GEODE_SDK}")

if(NOT EXISTS "${GEODE_SDK}/CMakeLists.txt")
    message(FATAL_ERROR
        "Geode SDK not found at: ${GEODE_SDK}"
    )
endif()

message(STATUS "Using Geode SDK: ${GEODE_SDK}")

# Add the Geode SDK.
add_subdirectory(${GEODE_SDK} geode)

# Disable Unity builds for generated bindings.
if(TARGET GeodeBindings)
    set_target_properties(GeodeBindings PROPERTIES
        UNITY_BUILD OFF
    )
    message(STATUS "Disabled Unity builds for GeodeBindings.")
endif()

# fmt compatibility workaround.
file(GLOB_RECURSE FMT_BASE_HEADERS
    "${CMAKE_BINARY_DIR}/cpm-cache/fmt/*/include/fmt/base.h"
)

foreach(FMT_HEADER IN LISTS FMT_BASE_HEADERS)
    file(READ "${FMT_HEADER}" FMT_CONTENT)

    string(REGEX REPLACE
        "#define FMT_USE_CONSTEVAL 1"
        "#define FMT_USE_CONSTEVAL 0"
        FMT_CONTENT
        "${FMT_CONTENT}"
    )

    file(WRITE "${FMT_HEADER}" "${FMT_CONTENT}")
endforeach()

# Configure the Geode mod.
setup_geode_mod(${PROJECT_NAME})

# Ensure Unity builds remain disabled after setup.
if(TARGET GeodeBindings)
    set_target_properties(GeodeBindings PROPERTIES
        UNITY_BUILD OFF
    )

    get_target_property(
        REPLAYBOT_UNITY_STATUS
        GeodeBindings
        UNITY_BUILD
    )

    message(STATUS
        "GeodeBindings Unity build status: ${REPLAYBOT_UNITY_STATUS}"
    )

    # Common generated binding include options.
    target_compile_options(GeodeBindings PRIVATE
        "SHELL:-include vector"
        "SHELL:-include Geode/DefaultInclude.hpp"
    )

    # ---------------------------------------------------------
    # DynamicObjectAction.cpp - EffectGameObject workaround
    # ---------------------------------------------------------

    file(GLOB_RECURSE DYNAMIC_OBJECT_ACTION_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/DynamicObjectAction.cpp"
    )

    set(EFFECT_GAME_OBJECT_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/EffectGameObject.hpp"
    )

    if(DYNAMIC_OBJECT_ACTION_SOURCES
        AND EXISTS "${EFFECT_GAME_OBJECT_HEADER}")

        foreach(SOURCE_FILE IN LISTS DYNAMIC_OBJECT_ACTION_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES
                COMPILE_OPTIONS "-include;${EFFECT_GAME_OBJECT_HEADER}"
            )
        endforeach()

        message(STATUS
            "Applied DynamicObjectAction EffectGameObject include workaround."
        )
    else()
        message(WARNING
            "DynamicObjectAction workaround could not find its source or EffectGameObject.hpp."
        )
    endif()

    # ---------------------------------------------------------
    # EditorUI.cpp - LevelEditorLayer workaround
    # ---------------------------------------------------------

    file(GLOB_RECURSE EDITOR_UI_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/EditorUI.cpp"
    )

    set(LEVEL_EDITOR_LAYER_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/LevelEditorLayer.hpp"
    )

    if(EDITOR_UI_SOURCES
        AND EXISTS "${LEVEL_EDITOR_LAYER_HEADER}")

        foreach(SOURCE_FILE IN LISTS EDITOR_UI_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES
                COMPILE_OPTIONS "-include;${LEVEL_EDITOR_LAYER_HEADER}"
            )
        endforeach()

        message(STATUS
            "Applied EditorUI LevelEditorLayer include workaround."
        )
    else()
        message(WARNING
            "EditorUI workaround could not find its source or LevelEditorLayer.hpp."
        )
    endif()

    # ---------------------------------------------------------
    # CCMenuItemToggler.cpp - CCSprite and
    # CCMenuItemSpriteExtra workarounds
    # ---------------------------------------------------------

    file(GLOB_RECURSE MENU_ITEM_TOGGLER_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CCMenuItemToggler.cpp"
    )

    set(CCSPRITE_HEADER
        "${GEODE_SDK}/loader/include/Geode/cocos/include/cocos2d.h"
    )

    set(MENU_ITEM_SPRITE_EXTRA_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/CCMenuItemSpriteExtra.hpp"
    )

    if(MENU_ITEM_TOGGLER_SOURCES
        AND EXISTS "${MENU_ITEM_SPRITE_EXTRA_HEADER}")

        foreach(SOURCE_FILE IN LISTS MENU_ITEM_TOGGLER_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES
                COMPILE_OPTIONS
                "-include;${CCSPRITE_HEADER};-include;${MENU_ITEM_SPRITE_EXTRA_HEADER}"
            )
        endforeach()

        message(STATUS
            "Applied CCMenuItemToggler include workarounds."
        )
    else()
        message(WARNING
            "CCMenuItemToggler workaround could not find its source or CCMenuItemSpriteExtra.hpp."
        )
    endif()

    # ---------------------------------------------------------
    # CCMenuItemSpriteExtra.cpp - CCSprite workaround
    # ---------------------------------------------------------

    file(GLOB_RECURSE MENU_ITEM_SPRITE_EXTRA_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CCMenuItemSpriteExtra.cpp"
    )

    if(MENU_ITEM_SPRITE_EXTRA_SOURCES
        AND EXISTS "${CCSPRITE_HEADER}")

        foreach(SOURCE_FILE IN LISTS MENU_ITEM_SPRITE_EXTRA_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES
                COMPILE_OPTIONS "-include;${CCSPRITE_HEADER}"
            )
        endforeach()

        message(STATUS
            "Applied CCMenuItemSpriteExtra CCSprite include workaround."
        )
    else()
        message(WARNING
            "CCMenuItemSpriteExtra workaround could not find its source or Cocos header."
        )
    endif()

    # ---------------------------------------------------------
    # CCTexturePVR.cpp - CCTexture2D workaround
    # ---------------------------------------------------------

    file(GLOB_RECURSE TEXTURE_PVR_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CCTexturePVR.cpp"
    )

    set(CC_TEXTURE_2D_HEADER
        "${GEODE_SDK}/loader/include/Geode/cocos/include/cocos2d.h"
    )

    if(TEXTURE_PVR_SOURCES
        AND EXISTS "${CC_TEXTURE_2D_HEADER}")

        foreach(SOURCE_FILE IN LISTS TEXTURE_PVR_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES
                COMPILE_OPTIONS "-include;${CC_TEXTURE_2D_HEADER}"
            )
        endforeach()

        message(STATUS
            "Applied CCTexturePVR CCTexture2D include workaround."
        )
    else()
        message(WARNING
            "CCTexturePVR workaround could not find its source or Cocos header."
        )
    endif()

    # ---------------------------------------------------------
    # EnterEffectInstance.cpp - EnterEffectAnimValue workaround
    # ---------------------------------------------------------

    file(GLOB_RECURSE ENTER_EFFECT_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/EnterEffectInstance.cpp"
    )

    set(ENTER_EFFECT_ANIM_VALUE_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/EnterEffectAnimValue.hpp"
    )

    if(ENTER_EFFECT_SOURCES
        AND EXISTS "${ENTER_EFFECT_ANIM_VALUE_HEADER}")

        foreach(SOURCE_FILE IN LISTS ENTER_EFFECT_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES
                COMPILE_OPTIONS "-include;${ENTER_EFFECT_ANIM_VALUE_HEADER}"
            )
        endforeach()

        message(STATUS
            "Applied EnterEffectInstance include workaround."
        )
    else()
        message(WARNING
            "EnterEffectInstance workaround could not find its source or EnterEffectAnimValue.hpp."
        )
    endif()

    # ---------------------------------------------------------
    # LevelEditorLayer.cpp - GameManager workaround
    # ---------------------------------------------------------

    file(GLOB_RECURSE LEVEL_EDITOR_LAYER_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/LevelEditorLayer.cpp"
    )

    set(GAME_MANAGER_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/GameManager.hpp"
    )

    if(LEVEL_EDITOR_LAYER_SOURCES
        AND EXISTS "${GAME_MANAGER_HEADER}")

        foreach(SOURCE_FILE IN LISTS LEVEL_EDITOR_LAYER_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES
                COMPILE_OPTIONS "-include;${GAME_MANAGER_HEADER}"
            )
        endforeach()

        message(STATUS
            "Applied LevelEditorLayer GameManager include workaround."
        )
    else()
        message(WARNING
            "LevelEditorLayer workaround could not find its source or GameManager.hpp."
        )
    endif()

else()
    message(WARNING
        "GeodeBindings target was not found."
    )
endif()
