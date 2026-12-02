add_executable(lacrima_ui_tests
    ../core/test_main.cpp
    test_ui.cpp
)

target_link_libraries(lacrima_ui_tests PRIVATE lacrima_ui)
target_include_directories(lacrima_ui_tests PRIVATE ${CMAKE_SOURCE_DIR}/tests/core)
target_compile_features(lacrima_ui_tests PRIVATE cxx_std_20)

add_test(NAME lacrima_ui_tests COMMAND lacrima_ui_tests)

set_target_properties(lacrima_ui_tests PROPERTIES FOLDER "tests")
