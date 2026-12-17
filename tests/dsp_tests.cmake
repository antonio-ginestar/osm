qt_add_executable(circular_test "${CMAKE_CURRENT_LIST_DIR}/circular_test.cpp")
target_include_directories(circular_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(circular_test PRIVATE osm_compile_options Qt6::Core Qt6::Test)
add_test(NAME circular_test COMMAND circular_test)

qt_add_executable(meter_test
    "${CMAKE_CURRENT_LIST_DIR}/meter_test.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/meter.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/weighting.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/biquad.cpp"
)
target_include_directories(meter_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(meter_test PRIVATE osm_compile_options Qt6::Core Qt6::Test)
add_test(NAME meter_test COMMAND meter_test)

set(osm_dsp_simd_sources)
string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" osm_dsp_processor)
if(osm_dsp_processor MATCHES "^(aarch64|arm64|arm)")
    list(APPEND osm_dsp_simd_sources "${PROJECT_SOURCE_DIR}/src/armmath.h")
else()
    list(APPEND osm_dsp_simd_sources
        "${PROJECT_SOURCE_DIR}/src/math/ssemath.cpp"
        "${PROJECT_SOURCE_DIR}/src/math/ssemath.h"
    )
endif()

qt_add_executable(fft_dsp_test
    "${CMAKE_CURRENT_LIST_DIR}/fft_dsp_test.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/fouriertransform.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/coherence.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/deconvolution.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/windowfunction.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/complex.cpp"
    ${osm_dsp_simd_sources}
)
target_include_directories(fft_dsp_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(fft_dsp_test PRIVATE osm_compile_options Qt6::Core Qt6::Test)
add_test(NAME fft_dsp_test COMMAND fft_dsp_test)

qt_add_executable(averaging_test
    "${CMAKE_CURRENT_LIST_DIR}/averaging_test.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/averaging.cpp"
    "${PROJECT_SOURCE_DIR}/src/math/complex.cpp"
)
target_include_directories(averaging_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(averaging_test PRIVATE osm_compile_options Qt6::Core Qt6::Test)
add_test(NAME averaging_test COMMAND averaging_test)

qt_add_executable(wavfile_test
    "${CMAKE_CURRENT_LIST_DIR}/wavfile_test.cpp"
    "${PROJECT_SOURCE_DIR}/src/common/wavfile.cpp"
    "${PROJECT_SOURCE_DIR}/src/common/wavfile.h"
)
target_include_directories(wavfile_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(wavfile_test PRIVATE osm_compile_options Qt6::Core Qt6::Test)
add_test(NAME wavfile_test COMMAND wavfile_test)
