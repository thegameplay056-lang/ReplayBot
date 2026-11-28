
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

# Work around fmt 11.0.2 consteval errors with Clang 21.
file(GLOB FMT_BASE_HEADERS
    "${CMAKE_BINARY_DIR}/cpm-cache/fmt/*/include/fmt/base.h"
    "${CMAKE_BINARY_DIR}/_deps/fmt-src/include/fmt/base.h"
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

    message(STATUS "Applied fmt Clang 21 compatibility workaround.")
else()
    message(WARNING "Could not locate fmt/base.h for compatibility patch.")
endif()

setup_geode_mod(${PROJECT_NAME})
