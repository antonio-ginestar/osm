qt_add_executable(circular_test "${CMAKE_CURRENT_LIST_DIR}/circular_test.cpp")
target_link_libraries(circular_test PRIVATE osm_core Qt6::Test)
add_test(NAME circular_test COMMAND circular_test)

qt_add_executable(meter_test "${CMAKE_CURRENT_LIST_DIR}/meter_test.cpp")
target_link_libraries(meter_test PRIVATE osm_core Qt6::Test)
add_test(NAME meter_test COMMAND meter_test)

qt_add_executable(fft_dsp_test "${CMAKE_CURRENT_LIST_DIR}/fft_dsp_test.cpp")
target_link_libraries(fft_dsp_test PRIVATE osm_core Qt6::Test)
add_test(NAME fft_dsp_test COMMAND fft_dsp_test)

qt_add_executable(averaging_test "${CMAKE_CURRENT_LIST_DIR}/averaging_test.cpp")
target_link_libraries(averaging_test PRIVATE osm_core Qt6::Test)
add_test(NAME averaging_test COMMAND averaging_test)

qt_add_executable(wavfile_test "${CMAKE_CURRENT_LIST_DIR}/wavfile_test.cpp")
target_link_libraries(wavfile_test PRIVATE osm_core Qt6::Test)
add_test(NAME wavfile_test COMMAND wavfile_test)

qt_add_executable(weighting_test "${CMAKE_CURRENT_LIST_DIR}/weighting_test.cpp")
target_link_libraries(weighting_test PRIVATE osm_core Qt6::Test)
add_test(NAME weighting_test COMMAND weighting_test)

qt_add_executable(project_io_test "${CMAKE_CURRENT_LIST_DIR}/project_io_test.cpp")
target_link_libraries(project_io_test PRIVATE osm_core Qt6::Gui Qt6::Qml Qt6::Test)
add_test(NAME project_io_test COMMAND project_io_test)
