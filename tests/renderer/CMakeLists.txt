add_executable(lacrima_renderer_tests
    test_main.cpp
    test_renderer_smoke.cpp
    test_triangle.cpp
    test_lighting.cpp
    test_csm_shadows.cpp
)

target_include_directories(lacrima_renderer_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../core)

target_link_libraries(lacrima_renderer_tests PRIVATE
    lacrima_renderer
    lacrima_runtime
    lacrima_core
)

target_compile_features(lacrima_renderer_tests PRIVATE cxx_std_20)

add_test(NAME lacrima_renderer_tests COMMAND lacrima_renderer_tests)

set_target_properties(lacrima_renderer_tests PROPERTIES FOLDER "tests")

add_executable(cornell
    cornell_viewer.cpp
)

target_include_directories(cornell PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../core
    ${CMAKE_SOURCE_DIR}/source/engine
    ${CMAKE_SOURCE_DIR}/thirdparty
    ${CMAKE_SOURCE_DIR}/thirdparty/stb
)

target_link_libraries(cornell PRIVATE
    lacrima_renderer
    lacrima_runtime
    lacrima_core
    lacrima_sdl3
    lacrima_vulkan
)

target_compile_features(cornell PRIVATE cxx_std_20)
set_target_properties(cornell PROPERTIES FOLDER "tests")
