add_executable(lacrima_core_tests
    test_main.cpp
    test_memory.cpp
    test_handle.cpp
    test_jobs.cpp
    test_reflection_serialization.cpp
    test_config.cpp
    test_filesystem.cpp
    test_uuid.cpp
    test_containers.cpp
    test_procedural.cpp
    test_sprite_asset.cpp
    test_animation_core.cpp
    test_customization.cpp
    test_settings.cpp
    test_pak_archive.cpp
)

target_link_libraries(lacrima_core_tests PRIVATE lacrima_core)
target_compile_features(lacrima_core_tests PRIVATE cxx_std_20)

add_test(NAME lacrima_core_tests COMMAND lacrima_core_tests)

set_target_properties(lacrima_core_tests PROPERTIES FOLDER "tests")


