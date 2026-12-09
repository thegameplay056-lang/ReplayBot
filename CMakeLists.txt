
cmake_minimum_required(VERSION 3.21)

project(ReplayBot VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

file(GLOB_RECURSE SOURCES
    src/*.cpp
)

add_library(${PROJECT_NAME} SHARED ${SOURCES})

# Find Geode SDK.
if(NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK environment variable is not set.")
endif()

set(GEODE_SDK "$ENV{GEODE_SDK}")

if(NOT EXISTS "${GEODE_SDK}/CMakeLists.txt")
    message(FATAL_ERROR "Geode SDK not found at: ${GEODE_SDK}")
endif()

message(STATUS "Using Geode SDK: ${GEODE_SDK}")

add_subdirectory(${GEODE_SDK} geode)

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

# ReplayBot API is built as a separate Geode mod. Its public header is
# checked out beside this repository by the CI workflow.
set(REPLAYBOT_API_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ReplayBot-API/include")
if(NOT EXISTS "${REPLAYBOT_API_INCLUDE_DIR}/ReplayBotAPI.hpp")
    message(FATAL_ERROR "ReplayBot API headers were not checked out.")
endif()

target_include_directories(${PROJECT_NAME} PRIVATE "${REPLAYBOT_API_INCLUDE_DIR}")

# Tell Geode CLI that the API dependency is supplied externally during this build.
setup_geode_mod(${PROJECT_NAME} EXTERNALS "dyce.replaybot-api:v0.1.0")

# Generated binding workarounds.
if(TARGET GeodeBindings)

    set_target_properties(GeodeBindings PROPERTIES
        UNITY_BUILD OFF
    )

    # Use SDK-relative include names. Absolute Windows paths passed through
    # SHELL: lose their drive separators when parsed by CMake's shell lexer.
    set(CC_PLATFORM_MACROS_HEADER "Geode/cocos/platform/CCPlatformMacros.h")
    set(CCOS2D_AGGREGATE_HEADER "Geode/cocos/include/cocos2d.h")

    set(GEODE_LOADER_INCLUDE_DIR "${GEODE_SDK}/loader/include")
    if(NOT EXISTS "${GEODE_LOADER_INCLUDE_DIR}/${CC_PLATFORM_MACROS_HEADER}")
        message(FATAL_ERROR "Missing Cocos platform macro header: ${GEODE_LOADER_INCLUDE_DIR}/${CC_PLATFORM_MACROS_HEADER}")
    endif()
    if(NOT EXISTS "${GEODE_LOADER_INCLUDE_DIR}/${CCOS2D_AGGREGATE_HEADER}")
        message(FATAL_ERROR "Missing Cocos aggregate header: ${GEODE_LOADER_INCLUDE_DIR}/${CCOS2D_AGGREGATE_HEADER}")
    endif()

    target_include_directories(GeodeBindings PRIVATE "${GEODE_LOADER_INCLUDE_DIR}")

    # SHELL: preserves each -include/header pair; CMake otherwise de-duplicates
    # repeated -include flags and accidentally passes later headers as source files.
    target_compile_options(GeodeBindings PRIVATE
        "SHELL:-include vector"
        "SHELL:-include Geode/DefaultInclude.hpp"
        "SHELL:-include ${CC_PLATFORM_MACROS_HEADER}"
        "SHELL:-include ${CCOS2D_AGGREGATE_HEADER}"
    )

    # TulipHook's AbstractType::from uses a conditional expression containing
    # sizeof(Type). Both branches are instantiated, which fails for reference
    # parameters whose class types are only forward-declared in generated bindings.
    # Use if constexpr so reference types never instantiate sizeof(Type).
    file(GLOB_RECURSE TULIP_ABSTRACT_TYPE_HEADERS
        "${CMAKE_CURRENT_SOURCE_DIR}/cpm-cache/tuliphook/*/include/tulip/AbstractType.hpp"
    )

    foreach(TULIP_HEADER IN LISTS TULIP_ABSTRACT_TYPE_HEADERS)
        file(READ "${TULIP_HEADER}" TULIP_CONTENT)
        string(REPLACE
            "type.m_size = std::is_reference_v<Type> ? sizeof(void*) : sizeof(Type);"
            "if constexpr (std::is_reference_v<Type>) { type.m_size = sizeof(void*); } else { type.m_size = sizeof(Type); }"
            TULIP_CONTENT
            "${TULIP_CONTENT}"
        )
        file(WRITE "${TULIP_HEADER}" "${TULIP_CONTENT}")
    endforeach()

    # DynamicObjectAction.cpp - EffectGameObject
    file(GLOB_RECURSE DYNAMIC_OBJECT_ACTION_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/DynamicObjectAction.cpp"
    )

    set(EFFECT_GAME_OBJECT_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/EffectGameObject.hpp"
    )

    if(DYNAMIC_OBJECT_ACTION_SOURCES AND EXISTS "${EFFECT_GAME_OBJECT_HEADER}")
        foreach(SOURCE_FILE IN LISTS DYNAMIC_OBJECT_ACTION_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${EFFECT_GAME_OBJECT_HEADER}"
            )
        endforeach()
        message(STATUS "Applied DynamicObjectAction workaround.")
    else()
        message(WARNING "DynamicObjectAction workaround could not find its header or source.")
    endif()

    # CCTextInputNode.cpp - CCTextInputMenu
    file(GLOB_RECURSE CC_TEXT_INPUT_NODE_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CCTextInputNode.cpp"
    )

    set(CC_TEXT_INPUT_MENU_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/CCTextInputMenu.hpp"
    )

    if(CC_TEXT_INPUT_NODE_SOURCES AND EXISTS "${CC_TEXT_INPUT_MENU_HEADER}")
        foreach(SOURCE_FILE IN LISTS CC_TEXT_INPUT_NODE_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${CC_TEXT_INPUT_MENU_HEADER}"
            )
        endforeach()
        message(STATUS "Applied CCTextInputNode CCTextInputMenu workaround.")
    else()
        message(WARNING "CCTextInputNode workaround could not find its source or header.")
    endif()

    # AchievementNotifier.cpp - AchievementBar
    file(GLOB_RECURSE ACHIEVEMENT_NOTIFIER_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/AchievementNotifier.cpp"
    )

    set(ACHIEVEMENT_BAR_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/AchievementBar.hpp"
    )

    if(ACHIEVEMENT_NOTIFIER_SOURCES AND EXISTS "${ACHIEVEMENT_BAR_HEADER}")
        foreach(SOURCE_FILE IN LISTS ACHIEVEMENT_NOTIFIER_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${ACHIEVEMENT_BAR_HEADER}"
            )
        endforeach()
        message(STATUS "Applied AchievementNotifier AchievementBar workaround.")
    else()
        message(WARNING "AchievementNotifier workaround could not find its source or header.")
    endif()

    # EditorUI.cpp - LevelEditorLayer
    file(GLOB_RECURSE EDITOR_UI_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/EditorUI.cpp"
    )

    set(LEVEL_EDITOR_LAYER_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/LevelEditorLayer.hpp"
    )

    if(EDITOR_UI_SOURCES AND EXISTS "${LEVEL_EDITOR_LAYER_HEADER}")
        foreach(SOURCE_FILE IN LISTS EDITOR_UI_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${LEVEL_EDITOR_LAYER_HEADER}"
            )
        endforeach()
        message(STATUS "Applied EditorUI workaround.")
    else()
        message(WARNING "EditorUI workaround could not find its header or source.")
    endif()

    # CCMenuItemToggler.cpp - CCSprite and CCMenuItemSpriteExtra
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
        AND EXISTS "${CCSPRITE_HEADER}"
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
        message(STATUS "Applied CCMenuItemToggler workarounds.")
    else()
        message(WARNING "CCMenuItemToggler workaround could not find its required files.")
    endif()

    # CCMenuItemSpriteExtra.cpp - CCSprite
    file(GLOB_RECURSE MENU_ITEM_SPRITE_EXTRA_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CCMenuItemSpriteExtra.cpp"
    )

    if(MENU_ITEM_SPRITE_EXTRA_SOURCES AND EXISTS "${CCSPRITE_HEADER}")
        foreach(SOURCE_FILE IN LISTS MENU_ITEM_SPRITE_EXTRA_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${CCSPRITE_HEADER}"
            )
        endforeach()
        message(STATUS "Applied CCMenuItemSpriteExtra workaround.")
    else()
        message(WARNING "CCMenuItemSpriteExtra workaround could not find its source or header.")
    endif()

    # CCTexturePVR.cpp - CCTexture2D
    file(GLOB_RECURSE TEXTURE_PVR_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CCTexturePVR.cpp"
    )

    if(TEXTURE_PVR_SOURCES AND EXISTS "${CCSPRITE_HEADER}")
        foreach(SOURCE_FILE IN LISTS TEXTURE_PVR_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${CCSPRITE_HEADER}"
            )
        endforeach()
        message(STATUS "Applied CCTexturePVR workaround.")
    else()
        message(WARNING "CCTexturePVR workaround could not find its source or header.")
    endif()

    # EnterEffectInstance.cpp - EnterEffectAnimValue
    file(GLOB_RECURSE ENTER_EFFECT_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/EnterEffectInstance.cpp"
    )

    set(ENTER_EFFECT_ANIM_VALUE_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/EnterEffectAnimValue.hpp"
    )

    if(ENTER_EFFECT_SOURCES AND EXISTS "${ENTER_EFFECT_ANIM_VALUE_HEADER}")
        foreach(SOURCE_FILE IN LISTS ENTER_EFFECT_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${ENTER_EFFECT_ANIM_VALUE_HEADER}"
            )
        endforeach()
        message(STATUS "Applied EnterEffectInstance workaround.")
    else()
        message(WARNING "EnterEffectInstance workaround could not find its source or header.")
    endif()

    # LevelEditorLayer.cpp - GameManager
    file(GLOB_RECURSE LEVEL_EDITOR_LAYER_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/LevelEditorLayer.cpp"
    )

    set(GAME_MANAGER_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/GameManager.hpp"
    )

    if(LEVEL_EDITOR_LAYER_SOURCES AND EXISTS "${GAME_MANAGER_HEADER}")
        foreach(SOURCE_FILE IN LISTS LEVEL_EDITOR_LAYER_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${GAME_MANAGER_HEADER}"
            )
        endforeach()
        message(STATUS "Applied LevelEditorLayer GameManager workaround.")
    else()
        message(WARNING "LevelEditorLayer workaround could not find its source or header.")
    endif()

    # PlayerObject.cpp - GJBaseGameLayer
    file(GLOB_RECURSE PLAYER_OBJECT_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/PlayerObject.cpp"
    )

    set(GJ_BASE_GAME_LAYER_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/GJBaseGameLayer.hpp"
    )

    if(PLAYER_OBJECT_SOURCES AND EXISTS "${GJ_BASE_GAME_LAYER_HEADER}")
        foreach(SOURCE_FILE IN LISTS PLAYER_OBJECT_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${GJ_BASE_GAME_LAYER_HEADER}"
            )
        endforeach()
        message(STATUS "Applied PlayerObject GJBaseGameLayer workaround.")
    else()
        message(WARNING
            "PlayerObject workaround could not find its source or GJBaseGameLayer.hpp."
        )
    endif()


    # xml_node.cpp - DestructorLock declaration
    # The generated bindings call geode::DestructorLock, which is declared in CCObject.h.
    # Force-include that declaration for this generated source file.
    file(GLOB_RECURSE XML_NODE_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/xml_node.cpp"
    )

    set(DESTRUCTOR_LOCK_HEADER
        "${GEODE_SDK}/loader/include/Geode/cocos/cocoa/CCObject.h"
    )

    if(XML_NODE_SOURCES AND EXISTS "${DESTRUCTOR_LOCK_HEADER}")
        foreach(SOURCE_FILE IN LISTS XML_NODE_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${DESTRUCTOR_LOCK_HEADER}"
            )
        endforeach()
        message(STATUS "Applied xml_node DestructorLock workaround.")
    else()
        message(WARNING "xml_node DestructorLock workaround could not find its source or header.")
    endif()


    # CharacterColorPage.cpp - CharacterColorDelegate
    file(GLOB_RECURSE CHARACTER_COLOR_PAGE_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CharacterColorPage.cpp"
    )

    set(CHARACTER_COLOR_DELEGATE_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/CharacterColorDelegate.hpp"
    )

    if(CHARACTER_COLOR_PAGE_SOURCES AND EXISTS "${CHARACTER_COLOR_DELEGATE_HEADER}")
        foreach(SOURCE_FILE IN LISTS CHARACTER_COLOR_PAGE_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${CHARACTER_COLOR_DELEGATE_HEADER}"
            )
        endforeach()
        message(STATUS "Applied CharacterColorPage CharacterColorDelegate workaround.")
    else()
        message(WARNING "CharacterColorPage workaround could not find its source or header.")
    endif()


    # ColorAction.cpp - CAState
    file(GLOB_RECURSE COLOR_ACTION_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/ColorAction.cpp"
    )

    set(CA_STATE_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/CAState.hpp"
    )

    if(COLOR_ACTION_SOURCES AND EXISTS "${CA_STATE_HEADER}")
        foreach(SOURCE_FILE IN LISTS COLOR_ACTION_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${CA_STATE_HEADER}"
            )
        endforeach()
        message(STATUS "Applied ColorAction CAState workaround.")
    else()
        message(WARNING "ColorAction workaround could not find its source or header.")
    endif()


    # ColorSelectPopup.cpp - EffectGameObject
    file(GLOB_RECURSE COLOR_SELECT_POPUP_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/ColorSelectPopup.cpp"
    )

    if(COLOR_SELECT_POPUP_SOURCES AND EXISTS "${EFFECT_GAME_OBJECT_HEADER}")
        foreach(SOURCE_FILE IN LISTS COLOR_SELECT_POPUP_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${EFFECT_GAME_OBJECT_HEADER}"
            )
        endforeach()
        message(STATUS "Applied ColorSelectPopup EffectGameObject workaround.")
    else()
        message(WARNING "ColorSelectPopup workaround could not find its source or header.")
    endif()


    # CreateParticlePopup.cpp - CCMenuItemSpriteExtra
    file(GLOB_RECURSE CREATE_PARTICLE_POPUP_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/CreateParticlePopup.cpp"
    )

    if(CREATE_PARTICLE_POPUP_SOURCES AND EXISTS "${MENU_ITEM_SPRITE_EXTRA_HEADER}")
        foreach(SOURCE_FILE IN LISTS CREATE_PARTICLE_POPUP_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${MENU_ITEM_SPRITE_EXTRA_HEADER}"
            )
        endforeach()
        message(STATUS "Applied CreateParticlePopup CCMenuItemSpriteExtra workaround.")
    else()
        message(WARNING "CreateParticlePopup workaround could not find its source or header.")
    endif()


    # DailyLevelPage.cpp - DailyLevelNode
    file(GLOB_RECURSE DAILY_LEVEL_PAGE_SOURCES
        "${CMAKE_BINARY_DIR}/_deps/bindings-src/bindings/*/inline/DailyLevelPage.cpp"
    )

    set(DAILY_LEVEL_NODE_HEADER
        "${CMAKE_BINARY_DIR}/bindings/bindings/Geode/binding/DailyLevelNode.hpp"
    )

    if(DAILY_LEVEL_PAGE_SOURCES AND EXISTS "${DAILY_LEVEL_NODE_HEADER}")
        foreach(SOURCE_FILE IN LISTS DAILY_LEVEL_PAGE_SOURCES)
            set_source_files_properties(
                "${SOURCE_FILE}"
                TARGET_DIRECTORY GeodeBindings
                PROPERTIES COMPILE_OPTIONS "-include;${DAILY_LEVEL_NODE_HEADER}"
            )
        endforeach()
        message(STATUS "Applied DailyLevelPage DailyLevelNode workaround.")
    else()
        message(WARNING "DailyLevelPage workaround could not find its source or header.")
    endif()

else()
    message(WARNING "GeodeBindings target was not found.")
endif()
