set(lacrima_TEST_PHYSICS_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

file(GLOB_RECURSE lacrima_TEST_PHYSICS_SOURCES
    ${lacrima_TEST_PHYSICS_ROOT}/*.cpp
)

add_executable(lacrima_physics_tests ${lacrima_TEST_PHYSICS_SOURCES})

target_include_directories(lacrima_physics_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/tests
    ${CMAKE_SOURCE_DIR}/tests/core
)

target_link_libraries(lacrima_physics_tests PRIVATE
    lacrima_physics
    lacrima_simulation
)

set_target_properties(lacrima_physics_tests PROPERTIES FOLDER "tests")



