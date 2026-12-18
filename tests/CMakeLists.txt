add_test(
    NAME qml_resource_manifest
    COMMAND "${CMAKE_COMMAND}"
        -DQML_RESOURCE_MANIFEST=${CMAKE_BINARY_DIR}/qml/.qt/rcc/OpenSoundMeter_raw_qml_0.qrc
        -DQML_MODULE_DIRECTORY=${CMAKE_BINARY_DIR}/qml/OpenSoundMeterModule
        -DQML_SOURCE_DIRECTORY=${PROJECT_SOURCE_DIR}/qml
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_qml_resources.cmake"
)

qt_add_executable(remote_variant_test
    remote_variant_test.cpp
)
target_link_libraries(remote_variant_test PRIVATE osm_core Qt6::Gui Qt6::Test)
add_test(NAME remote_variant_test COMMAND remote_variant_test)

qt_add_executable(settings_test
    settings_test.cpp
)
target_link_libraries(settings_test PRIVATE osm_core Qt6::Test)
add_test(NAME settings_test COMMAND settings_test)

qt_add_executable(remote_network_test
    remote_network_test.cpp
)
target_link_libraries(remote_network_test PRIVATE osm_core Qt6::Network Qt6::Test)
add_test(NAME remote_network_test COMMAND remote_network_test)
set_tests_properties(remote_network_test PROPERTIES TIMEOUT 20)

qt_add_executable(charts_layout_test
    charts_layout_test.cpp
)
target_compile_definitions(charts_layout_test PRIVATE
    OSM_CHARTS_QML_FILE="${PROJECT_SOURCE_DIR}/qml/Charts.qml"
)
target_link_libraries(charts_layout_test PRIVATE osm_core Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME charts_layout_test COMMAND charts_layout_test)
# Layout/pointer tests use inert chart items and do not require a GPU.
set_tests_properties(charts_layout_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=Basic"
    TIMEOUT 30
)

qt_add_executable(about_layout_test
    about_layout_test.cpp
    "${PROJECT_SOURCE_DIR}/images.qrc"
)
target_compile_definitions(about_layout_test PRIVATE
    OSM_ABOUT_QML_FILE="${PROJECT_SOURCE_DIR}/qml/About.qml"
)
target_link_libraries(about_layout_test PRIVATE osm_compile_options Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME about_layout_test COMMAND about_layout_test)
set_tests_properties(about_layout_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=Basic"
    TIMEOUT 20
)

if(WIN32)
    qt_add_executable(wasapi_lifecycle_test
        wasapi_lifecycle_test.cpp
    )
    target_link_libraries(wasapi_lifecycle_test PRIVATE osm_core Qt6::Test)
    add_test(NAME wasapi_lifecycle_test COMMAND wasapi_lifecycle_test)
    set_tests_properties(wasapi_lifecycle_test PROPERTIES TIMEOUT 20)

    # Run explicitly on a desktop with audio devices; keep CTest hardware-free.
    qt_add_executable(wasapi_shutdown_test
        wasapi_shutdown_test.cpp
    )
    target_link_libraries(wasapi_shutdown_test PRIVATE osm_core Qt6::Test)
endif()

string(TOUPPER "${OSM_GRAPH_BACKEND}" osm_test_graph_backend)
if(osm_test_graph_backend STREQUAL "OPENGL")
    qt_add_executable(series_buffers_test
        series_buffers_test.cpp
    )
    target_link_libraries(series_buffers_test PRIVATE osm_core Qt6::Gui Qt6::OpenGL Qt6::Test)
    add_test(NAME series_buffers_test COMMAND series_buffers_test)
    # Use offscreen QPA (matching QML layout tests) and disable LSan for GL driver globals.
    set_tests_properties(series_buffers_test PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;ASAN_OPTIONS=detect_leaks=0"
        TIMEOUT 20
    )
endif()

add_test(
    NAME main_qml_smoke_test
    COMMAND $<TARGET_FILE:OpenSoundMeter> --smoke-test
)
set_tests_properties(main_qml_smoke_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;ASAN_OPTIONS=detect_leaks=0;UBSAN_OPTIONS=halt_on_error=1"
    TIMEOUT 20
)

include(dsp_tests.cmake)
