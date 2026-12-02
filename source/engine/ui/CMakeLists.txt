set(LACRIMA_UI_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(LACRIMA_ENGINE_ROOT ${LACRIMA_UI_ROOT}/..)

file(GLOB_RECURSE LACRIMA_UI_SOURCES
    ${LACRIMA_UI_ROOT}/*.cpp
)
file(GLOB_RECURSE LACRIMA_UI_HEADERS
    ${LACRIMA_UI_ROOT}/*.h
)

add_library(lacrima_ui STATIC ${LACRIMA_UI_SOURCES} ${LACRIMA_UI_HEADERS})

target_include_directories(lacrima_ui PUBLIC
    ${LACRIMA_ENGINE_ROOT}
    ${CMAKE_SOURCE_DIR}/thirdparty/jolt/Jolt/TestFramework/External
)

target_compile_features(lacrima_ui PUBLIC cxx_std_20)

target_link_libraries(lacrima_ui PUBLIC
    lacrima_core
    lacrima_renderer
    lacrima_sdl3
    lacrima_vulkan
)

set_target_properties(lacrima_ui PROPERTIES FOLDER "engine")
