cmake_minimum_required(VERSION 3.24)

project(LacrimaEngine VERSION 0.6.0 LANGUAGES CXX C)

# ---------------------------------------------------------------------------
# Global configuration
# ---------------------------------------------------------------------------

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()

# Shipping is a fourth configuration on top of the standard three: it strips
# MemoryTracker instrumentation, the Profiler capture buffers, and all
# REFLECT_* debug-name strings down to hashed IDs only. Debug/RelWithDebInfo
# keep full instrumentation; Release keeps instrumentation but optimizes
# codegen, since internal QA builds still need profiling.
set(CMAKE_CONFIGURATION_TYPES "Debug;Release;RelWithDebInfo;Shipping" CACHE STRING "" FORCE)

set(CMAKE_CXX_FLAGS_SHIPPING "${CMAKE_CXX_FLAGS_RELEASE}")
set(CMAKE_EXE_LINKER_FLAGS_SHIPPING "${CMAKE_EXE_LINKER_FLAGS_RELEASE}")
set(CMAKE_SHARED_LINKER_FLAGS_SHIPPING "${CMAKE_SHARED_LINKER_FLAGS_RELEASE}")

option(LACRIMA_BUILD_TESTS "Build Lacrima Engine unit/integration tests" ON)
option(LACRIMA_BUILD_EDITOR "Build the standalone LacrimaEditor application" ON)
option(LACRIMA_BUILD_SIMULATION "Build the dense simulation module" ON)
option(LACRIMA_BUILD_PROJECT_MAGUS "Build the Project Magus game target" OFF)

# ---------------------------------------------------------------------------
# Platform detection (compile-time defines consumed by core/platform)
# ---------------------------------------------------------------------------

if(WIN32)
    add_compile_definitions(LACRIMA_PLATFORM_WINDOWS=1)
elseif(UNIX AND NOT APPLE)
    add_compile_definitions(LACRIMA_PLATFORM_LINUX=1)
else()
    message(FATAL_ERROR "LacrimaEngine: unsupported platform. Windows and Linux are the only supported targets.")
endif()

# Config-specific defines. LACRIMA_SHIPPING strips all dev-only instrumentation
# at compile time (see core/config/BuildConfig.h for the consuming code).
add_compile_definitions(
    $<$<CONFIG:Debug>:LACRIMA_DEBUG=1>
    $<$<CONFIG:Release>:LACRIMA_RELEASE=1>
    $<$<CONFIG:RelWithDebInfo>:LACRIMA_RELEASE=1>
    $<$<CONFIG:Shipping>:LACRIMA_SHIPPING=1>
)

# ---------------------------------------------------------------------------
# Third party (git submodules, vendored under thirdparty/)
# ---------------------------------------------------------------------------

add_subdirectory(thirdparty)

# ---------------------------------------------------------------------------
# Engine modules
# ---------------------------------------------------------------------------

add_subdirectory(source/engine/core)
add_subdirectory(source/engine/physics)
add_subdirectory(source/engine/audio)
add_subdirectory(source/engine/renderer)
add_subdirectory(source/engine/ui)
add_subdirectory(source/engine/runtime)
add_subdirectory(source/engine/scripting)
if(LACRIMA_BUILD_SIMULATION)
    add_subdirectory(source/engine/simulation)
endif()

if(LACRIMA_BUILD_EDITOR AND LACRIMA_BUILD_SIMULATION)
    add_subdirectory(source/modules/lifesim)
    add_subdirectory(source/engine/editor)
endif()

# Project Magus is separate from the legacy DT sample targets.
if(LACRIMA_BUILD_PROJECT_MAGUS)
    add_subdirectory(source/project_magus)
endif()

# ---------------------------------------------------------------------------
# Tools
# ---------------------------------------------------------------------------
add_executable(LacrimaCooker source/tools/cooker/main.cpp)
target_include_directories(LacrimaCooker PRIVATE "${CMAKE_SOURCE_DIR}/thirdparty" "${CMAKE_SOURCE_DIR}/thirdparty/stb")
target_link_libraries(LacrimaCooker PRIVATE lacrima_tinygltf lacrima_stb lacrima_zlib)
set_target_properties(LacrimaCooker PROPERTIES FOLDER "tools")

# ---------------------------------------------------------------------------
# LacrimaEditor standalone executable
# ---------------------------------------------------------------------------
if(LACRIMA_BUILD_EDITOR AND LACRIMA_BUILD_SIMULATION)
    add_executable(LacrimaEditor source/tools/editor/main.cpp)
target_include_directories(LacrimaEditor PRIVATE "${CMAKE_SOURCE_DIR}/source/engine")
target_link_libraries(LacrimaEditor PRIVATE lacrima_editor lacrima_simulation lacrima_renderer lacrima_core lacrima_lifesim)
    set_target_properties(LacrimaEditor PROPERTIES FOLDER "tools")
    if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
        set_target_properties(LacrimaEditor PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()
endif()

if(LACRIMA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests/core)
    if(LACRIMA_BUILD_SIMULATION)
        add_subdirectory(tests/simulation)
    endif()
    add_subdirectory(tests/renderer)
    add_subdirectory(tests/ui)
    add_subdirectory(tests/physics)
endif()









