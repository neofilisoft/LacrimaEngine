file(GLOB_RECURSE LACRIMA_AUDIO_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
file(GLOB_RECURSE LACRIMA_AUDIO_HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/*.h)

add_library(lacrima_audio STATIC ${LACRIMA_AUDIO_SOURCES} ${LACRIMA_AUDIO_HEADERS})

target_include_directories(lacrima_audio PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(lacrima_audio PUBLIC
    lacrima_core
    lacrima_miniaudio
    lacrima_ogg
)

if(DEFINED LACRIMA_FMOD_SDK_DIR AND EXISTS "${LACRIMA_FMOD_SDK_DIR}/api/studio/inc")
    target_compile_definitions(lacrima_audio PUBLIC LACRIMA_HAS_FMOD=1)
    target_include_directories(lacrima_audio PUBLIC
        "${LACRIMA_FMOD_SDK_DIR}/api/core/inc"
        "${LACRIMA_FMOD_SDK_DIR}/api/studio/inc"
    )
endif()

if(DEFINED LACRIMA_CRIWARE_SDK_DIR AND EXISTS "${LACRIMA_CRIWARE_SDK_DIR}/include")
    target_compile_definitions(lacrima_audio PUBLIC LACRIMA_HAS_CRIWARE=1)
    target_include_directories(lacrima_audio PUBLIC
        "${LACRIMA_CRIWARE_SDK_DIR}/include"
    )
endif()

target_compile_features(lacrima_audio PUBLIC cxx_std_20)
set_target_properties(lacrima_audio PROPERTIES FOLDER "engine")
