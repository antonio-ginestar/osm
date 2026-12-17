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
