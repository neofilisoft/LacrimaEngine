# ---------------------------------------------------------------------------
# Third party dependencies.
#
# Policy: everything here is vendored as source, never a system-installed
# package. This guarantees every developer builds against byte-identical
# dependency versions with zero package manager setup.
# `git submodule update --init --recursive` (or xcopy from Desktop/ThirdParty)
# is the entire setup step.
#
# Layout expected under thirdparty/:
#   thirdparty/lua/        -> Lua 5.4.8+ source
#   thirdparty/sol2/       -> ThePhD/sol2 (header-only)
#   thirdparty/sdl/        -> libsdl-org/SDL, branch release-3.x
#   thirdparty/imgui/      -> ocornut/imgui, docking branch
#   thirdparty/imguizmo/   -> CedricGuillemet/ImGuizmo
# ---------------------------------------------------------------------------

set(lacrima_THIRDPARTY_DIR ${CMAKE_CURRENT_SOURCE_DIR})

# ---------------------------------------------------------------------------
# Lua 5.4.8+
# Built as a plain C static library. Compiled as C, not C++, and isolated in
# its own translation units so Lua's setjmp/longjmp-based error handling
# never interacts with C++ exception unwinding across the boundary. All
# engine-side error handling from Lua goes through sol2's protected_function
# call wrappers, which convert Lua errors into C++ exceptions at the
# boundary in a controlled, single location.
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/lua/CMakeLists.txt)
    add_subdirectory(lua)
else()
    message(WARNING
        "thirdparty/lua submodule not present. Run: "
        "git submodule update --init thirdparty/lua"
    )
endif()

# ---------------------------------------------------------------------------
# sol2 (header-only)
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/sol2/include/sol/sol.hpp)
    add_library(lacrima_sol2 INTERFACE)
    target_include_directories(lacrima_sol2 INTERFACE ${lacrima_THIRDPARTY_DIR}/sol2/include)
    target_compile_features(lacrima_sol2 INTERFACE cxx_std_20)
    # sol2 exceptions must be enabled; this is how Lua runtime errors surface
    # to C++ call sites (e.g. a bad Lua interaction script indexing nil).
    target_compile_definitions(lacrima_sol2 INTERFACE
        SOL_ALL_SAFETIES_ON=1
        SOL_USING_CXX_LUA=0
    )
else()
    message(WARNING
        "thirdparty/sol2 submodule not present. Run: "
        "git submodule update --init thirdparty/sol2"
    )
endif()

# ---------------------------------------------------------------------------
# SDL3
# Provides: platform window, Vulkan surface creation, event pump, input.
# SDL3's own CMakeLists creates the SDL3::SDL3 target. We wrap it with an
# alias lacrima_sdl3 to stay consistent with this project's lacrima_* naming.
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/sdl/CMakeLists.txt)
    # Disable SDL subsystems the engine does not use, keeping build times
    # and binary size minimal.
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON  CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF  CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
    # Audio/Haptic/Joystick/Sensor are owned by engine subsystems
    # (miniaudio for audio). Disable SDL's own implementations.
    set(SDL_AUDIO OFF CACHE BOOL "" FORCE)

    add_subdirectory(sdl EXCLUDE_FROM_ALL)

    # Alias so engine code links lacrima_sdl3, not SDL3::SDL3 directly.
    add_library(lacrima_sdl3 INTERFACE)
    target_link_libraries(lacrima_sdl3 INTERFACE SDL3::SDL3-static)
    set_target_properties(SDL3-static PROPERTIES FOLDER "thirdparty/SDL3")
else()
    message(WARNING
        "thirdparty/sdl not present. "
        "Copy Desktop/ThirdParty/SDL3 -> thirdparty/sdl"
    )
    # Stub so dependent targets still parse even if SDL3 is absent.
    add_library(lacrima_sdl3 INTERFACE)
endif()

# ---------------------------------------------------------------------------
# Vulkan (system-installed Vulkan SDK - the one exception to the
# "vendored source only" policy because Vulkan loaders are inherently
# platform/driver infrastructure, not user-space source code we can vendor).
# Requires Vulkan SDK installed (https://vulkan.lunarg.com/).
# ---------------------------------------------------------------------------
find_package(Vulkan REQUIRED)

add_library(lacrima_vulkan INTERFACE)
target_link_libraries(lacrima_vulkan INTERFACE Vulkan::Vulkan)

# ---------------------------------------------------------------------------
# Dear ImGui
# Builds the core ImGui library plus the SDL3 platform backend and the
# Vulkan renderer backend. Only these two backends are compiled - the
# backends/ directory contains backends for many other platforms/APIs that
# we simply do not include.
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/imgui/imgui.h)
    set(IMGUI_DIR ${lacrima_THIRDPARTY_DIR}/imgui)

    add_library(lacrima_imgui STATIC
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        # SDL3 platform backend
        ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
        # Vulkan renderer backend
        ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
    )

    target_include_directories(lacrima_imgui PUBLIC
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
    )

    target_link_libraries(lacrima_imgui PUBLIC
        lacrima_sdl3
        lacrima_vulkan
    )

    target_compile_features(lacrima_imgui PUBLIC cxx_std_17)

    # ImGui's Vulkan backend requires this to use dynamic loader
    # (avoids needing to pass function pointers manually).
    target_compile_definitions(lacrima_imgui PUBLIC
        IMGUI_IMPL_VULKAN_NO_PROTOTYPES=0
    )

    set_target_properties(lacrima_imgui PROPERTIES FOLDER "thirdparty/ImGui")
else()
    message(WARNING
        "thirdparty/imgui not present. "
        "Copy Desktop/ThirdParty/ImGui -> thirdparty/imgui"
    )
    add_library(lacrima_imgui INTERFACE)
endif()

# ---------------------------------------------------------------------------
# ImGuizmo
# Header + source widget library layered on top of ImGui. Used by the
# editor (Phase 5) for transform gizmos in the scene/lot editor.
# Included here (not in editor/) because it may also be useful in
# in-game debug overlays that render before the full editor is built.
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/imguizmo/ImGuizmo.h)
    set(IMGUIZMO_DIR ${lacrima_THIRDPARTY_DIR}/imguizmo)

    add_library(lacrima_imguizmo STATIC
        ${IMGUIZMO_DIR}/ImGuizmo.cpp
    )

    target_include_directories(lacrima_imguizmo PUBLIC ${IMGUIZMO_DIR})
    target_link_libraries(lacrima_imguizmo PUBLIC lacrima_imgui)
    target_compile_features(lacrima_imguizmo PUBLIC cxx_std_17)
    set_target_properties(lacrima_imguizmo PROPERTIES FOLDER "thirdparty/ImGuizmo")
else()
    message(WARNING
        "thirdparty/imguizmo not present. "
        "Copy Desktop/ThirdParty/ImGuizmo -> thirdparty/imguizmo"
    )
    add_library(lacrima_imguizmo INTERFACE)
endif()

# ---------------------------------------------------------------------------
# stb (header-only)
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/stb/stb_image.h)
    add_library(lacrima_stb INTERFACE)
    target_include_directories(lacrima_stb INTERFACE ${lacrima_THIRDPARTY_DIR})
else()
    add_library(lacrima_stb INTERFACE)
endif()

# ---------------------------------------------------------------------------
# tinygltf (header-only)
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/tinygltf/tiny_gltf.h)
    add_library(lacrima_tinygltf INTERFACE)
    target_include_directories(lacrima_tinygltf INTERFACE ${lacrima_THIRDPARTY_DIR} ${lacrima_THIRDPARTY_DIR}/stb)
else()
    add_library(lacrima_tinygltf INTERFACE)
endif()

# ---------------------------------------------------------------------------
# miniaudio
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/miniaudio/miniaudio.h)
    add_library(lacrima_miniaudio STATIC
        ${lacrima_THIRDPARTY_DIR}/miniaudio/miniaudio.c
    )
    target_include_directories(lacrima_miniaudio PUBLIC ${lacrima_THIRDPARTY_DIR}/miniaudio)
else()
    add_library(lacrima_miniaudio INTERFACE)
endif()

# ---------------------------------------------------------------------------
# RecastNavigation
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/recastnavigation/CMakeLists.txt)
    set(RECASTNAVIGATION_DEMO OFF CACHE BOOL "" FORCE)
    set(RECASTNAVIGATION_TESTS OFF CACHE BOOL "" FORCE)
    set(RECASTNAVIGATION_EXAMPLES OFF CACHE BOOL "" FORCE)
    add_subdirectory(recastnavigation EXCLUDE_FROM_ALL)

    add_library(lacrima_recast INTERFACE)
    # The actual targets created by recast are Recast, Detour, etc.
    target_link_libraries(lacrima_recast INTERFACE Recast Detour)
    target_include_directories(lacrima_recast INTERFACE 
        ${lacrima_THIRDPARTY_DIR}/recastnavigation/Recast/Include
        ${lacrima_THIRDPARTY_DIR}/recastnavigation/Detour/Include
    )
    # Suppress warnings from recastnavigation
    if(MSVC)
        target_compile_options(Recast PRIVATE /w)
        target_compile_options(Detour PRIVATE /w)
    endif()
else()
    message(WARNING
        "thirdparty/recastnavigation submodule not present."
    )
    add_library(lacrima_recast INTERFACE)
endif()

# ---------------------------------------------------------------------------
# zlib
# Provides: compress() / uncompress() used by DTCooker (asset cooking) and
# the engine loader (GpuTexture, GpuMesh) to deflate/inflate .asset payloads.
# We compile only the minimal source set needed for compress/uncompress - no
# gzip file I/O, no example programs.
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/zlib/zlib.h)
    set(ZLIB_DIR ${lacrima_THIRDPARTY_DIR}/zlib)

    add_library(lacrima_zlib STATIC
        ${ZLIB_DIR}/adler32.c
        ${ZLIB_DIR}/compress.c
        ${ZLIB_DIR}/crc32.c
        ${ZLIB_DIR}/deflate.c
        ${ZLIB_DIR}/infback.c
        ${ZLIB_DIR}/inffast.c
        ${ZLIB_DIR}/inflate.c
        ${ZLIB_DIR}/inftrees.c
        ${ZLIB_DIR}/trees.c
        ${ZLIB_DIR}/uncompr.c
        ${ZLIB_DIR}/zutil.c
    )

    target_include_directories(lacrima_zlib PUBLIC ${ZLIB_DIR})
    set_target_properties(lacrima_zlib PROPERTIES FOLDER "thirdparty/zlib")

    # Suppress warnings from vendored zlib source (not our code to fix).
    if(MSVC)
        target_compile_options(lacrima_zlib PRIVATE /w)
    else()
        target_compile_options(lacrima_zlib PRIVATE -w)
    endif()
else()
    message(WARNING
        "thirdparty/zlib not present. "
        "Copy zlib source -> thirdparty/zlib"
    )
    add_library(lacrima_zlib INTERFACE)
endif()

# ---------------------------------------------------------------------------
# Jolt Physics
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/jolt/Jolt/Build/CMakeLists.txt)
    set(USE_ASSERTS OFF CACHE BOOL "" FORCE)
    set(CROSS_PLATFORM_DETERMINISTIC ON CACHE BOOL "" FORCE)
    set(JPH_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)
    set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
    set(DEBUG_RENDERER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
    set(JPH_USE_DX12 OFF CACHE BOOL "" FORCE)
    set(JPH_USE_VK OFF CACHE BOOL "" FORCE)
    set(JPH_USE_DXC OFF CACHE BOOL "" FORCE)
    add_subdirectory(${lacrima_THIRDPARTY_DIR}/jolt/Jolt/Build EXCLUDE_FROM_ALL)
endif()

# ---------------------------------------------------------------------------
# Box2D
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/box2d/CMakeLists.txt)
    set(BOX2D_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
    set(BOX2D_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(BOX2D_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    add_subdirectory(${lacrima_THIRDPARTY_DIR}/box2d EXCLUDE_FROM_ALL)
endif()

# ---------------------------------------------------------------------------
# xxHash
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/xxHash/xxhash.c)
    add_library(lacrima_xxhash STATIC
        ${lacrima_THIRDPARTY_DIR}/xxHash/xxhash.c
    )
    target_include_directories(lacrima_xxhash PUBLIC ${lacrima_THIRDPARTY_DIR}/xxHash)
    set_target_properties(lacrima_xxhash PROPERTIES FOLDER "thirdparty/xxHash")
else()
    add_library(lacrima_xxhash INTERFACE)
endif()

# ---------------------------------------------------------------------------
# zstd
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/zstd/CMakeLists.txt)
    set(ZSTD_BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
    set(ZSTD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(ZSTD_BUILD_STATIC ON CACHE BOOL "" FORCE)
    set(ZSTD_BUILD_SHARED OFF CACHE BOOL "" FORCE)
    add_subdirectory(${lacrima_THIRDPARTY_DIR}/zstd/build/cmake EXCLUDE_FROM_ALL)
    
    add_library(lacrima_zstd INTERFACE)
    target_link_libraries(lacrima_zstd INTERFACE libzstd_static)
    target_include_directories(lacrima_zstd INTERFACE ${lacrima_THIRDPARTY_DIR}/zstd/lib)
else()
    add_library(lacrima_zstd INTERFACE)
endif()

# ---------------------------------------------------------------------------
# Ogg
# ---------------------------------------------------------------------------
file(GLOB_RECURSE OGG_SOURCES ${lacrima_THIRDPARTY_DIR}/Ogg/src/*.c)
if(OGG_SOURCES)
    add_library(lacrima_ogg STATIC ${OGG_SOURCES})
    target_include_directories(lacrima_ogg PUBLIC ${lacrima_THIRDPARTY_DIR}/Ogg/include)
    set_target_properties(lacrima_ogg PROPERTIES FOLDER "thirdparty/Ogg")
    if(MSVC)
        target_compile_options(lacrima_ogg PRIVATE /w)
    else()
        target_compile_options(lacrima_ogg PRIVATE -w)
    endif()
else()
    add_library(lacrima_ogg INTERFACE)
endif()

# ---------------------------------------------------------------------------
# Assimp (3D model importer - obj, fbx, dae, gltf, etc.)
# Used by ModelLoader to import source art into CookedModel.
# Zero engine overhead when ModelLoader is not called.
# ---------------------------------------------------------------------------
if(EXISTS ${lacrima_THIRDPARTY_DIR}/assimp/CMakeLists.txt)
    set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
    set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
    set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    add_subdirectory(${lacrima_THIRDPARTY_DIR}/assimp EXCLUDE_FROM_ALL)

    add_library(lacrima_assimp INTERFACE)
    target_link_libraries(lacrima_assimp INTERFACE assimp)
    target_include_directories(lacrima_assimp INTERFACE
        ${lacrima_THIRDPARTY_DIR}/assimp/include
        ${CMAKE_BINARY_DIR}/thirdparty/assimp/include
    )
    set_target_properties(assimp PROPERTIES FOLDER "thirdparty/assimp")
    if(MSVC)
        target_compile_options(assimp PRIVATE /w)
    else()
        target_compile_options(assimp PRIVATE -w)
    endif()
else()
    message(WARNING "thirdparty/assimp submodule not present.")
    add_library(lacrima_assimp INTERFACE)
endif()
