add_executable(lacrima_simulation_tests
    test_main.cpp
    test_needs.cpp
    test_interaction_queue.cpp
    test_autonomy.cpp
    test_animation.cpp
    test_simulation_world.cpp
    test_spatial.cpp
    test_serialization.cpp
    test_genetics.cpp
    test_relationships.cpp
    test_lod.cpp
    test_raycast.cpp
    test_hitbox.cpp
    test_grid.cpp
    test_save_game.cpp
    test_spring_arm.cpp
    test_world_streaming.cpp
)

add_executable(lacrima_inventory_autosave_tests
    ../core/test_main.cpp
    test_inventory_autosave.cpp
    test_equipment_customization.cpp
    test_phase2.cpp
)
target_link_libraries(lacrima_inventory_autosave_tests PRIVATE lacrima_simulation lacrima_runtime lacrima_audio)
target_include_directories(lacrima_inventory_autosave_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../core)
target_compile_features(lacrima_inventory_autosave_tests PRIVATE cxx_std_20)
add_test(NAME lacrima_inventory_autosave_tests COMMAND lacrima_inventory_autosave_tests)
set_target_properties(lacrima_inventory_autosave_tests PROPERTIES FOLDER "tests")

target_link_libraries(lacrima_simulation_tests PRIVATE lacrima_simulation lacrima_runtime)
target_include_directories(lacrima_simulation_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../core)
target_compile_features(lacrima_simulation_tests PRIVATE cxx_std_20)

add_test(NAME lacrima_simulation_tests COMMAND lacrima_simulation_tests)

set_target_properties(lacrima_simulation_tests PROPERTIES FOLDER "tests")




