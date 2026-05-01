# =============================================================================
# Power Quality Waveform Analyser - build configuration
# =============================================================================
cmake_minimum_required(VERSION 3.10)

project(analyser
        VERSION 1.0
        DESCRIPTION "Power Quality Waveform Analyser"
        LANGUAGES C)

# -----------------------------------------------------------------------------
# Language standard
# -----------------------------------------------------------------------------
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# -----------------------------------------------------------------------------
# Default build type: Release if the user did not specify one.
# -----------------------------------------------------------------------------
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING
        "Build type (Debug, Release, RelWithDebInfo, MinSizeRel)" FORCE)
endif()

# -----------------------------------------------------------------------------
# Executable
# -----------------------------------------------------------------------------
add_executable(analyser
    main.c
    io.c
    waveform.c
)

target_include_directories(analyser PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# -----------------------------------------------------------------------------
# Warnings
# -----------------------------------------------------------------------------
if(CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
    target_compile_options(analyser PRIVATE
        -Wall -Wextra -Wpedantic
    )
elseif(MSVC)
    target_compile_options(analyser PRIVATE /W4)
endif()

# -----------------------------------------------------------------------------
# libm on Unix (sqrt, fabs).
# -----------------------------------------------------------------------------
if(UNIX)
    target_link_libraries(analyser PRIVATE m)
endif()
