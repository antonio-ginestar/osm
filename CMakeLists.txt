cmake_minimum_required(VERSION 3.25)

if(CMAKE_HOST_APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "14.4" CACHE STRING "Minimum macOS version")
endif()

project(OpenSoundMeter LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(QT_QML_GENERATE_QMLLS_INI ON)

option(OSM_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)" OFF)

add_library(osm_compile_options INTERFACE)
target_compile_definitions(osm_compile_options INTERFACE QT_DEPRECATED_WARNINGS)
if(MSVC)
    target_compile_options(osm_compile_options INTERFACE
        /MP
        /W4
        /external:anglebrackets
        /external:W0
        /utf-8
        /permissive-
        /Zc:__cplusplus
    )
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(osm_compile_options INTERFACE
        -Wall
        -Wextra
    )
    if(OSM_ENABLE_SANITIZERS)
        target_compile_options(osm_compile_options INTERFACE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
        target_link_options(osm_compile_options INTERFACE
            -fsanitize=address,undefined
        )
    endif()
endif()

find_package(Qt6 6.12.0 REQUIRED COMPONENTS
    Core
    Gui
    Network
    OpenGL
    Qml
    Quick
    QuickControls2
    QuickDialogs2
    Widgets
)

qt_standard_project_setup(REQUIRES 6.12)

include(cmake/ApplicationSources.cmake)

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" osm_processor)
if(osm_processor MATCHES "^(aarch64|arm64|arm)")
    list(APPEND OSM_CORE_SOURCES src/armmath.h)
else()
    list(APPEND OSM_CORE_SOURCES
        src/math/ssemath.cpp
        src/math/ssemath.h
    )
endif()

add_library(osm_core STATIC
    ${OSM_CORE_SOURCES}
)

include(cmake/AudioBackends.cmake)
osm_configure_audio_backend(osm_core)
include(cmake/RenderBackends.cmake)
osm_configure_render_backend(osm_core)

execute_process(
    COMMAND git describe --tags --always
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE OSM_GIT_VERSION
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
if(NOT OSM_GIT_VERSION)
    set(OSM_GIT_VERSION "unknown")
endif()

target_compile_definitions(osm_core PUBLIC
    APP_GIT_VERSION="${OSM_GIT_VERSION}"
    QT_MESSAGELOGCONTEXT
)

target_include_directories(osm_core PUBLIC
    src
    src/chart
    src/common
    src/generator
    src/meta
    src/model
    src/remote
    src/source
)

target_link_libraries(osm_core
    PUBLIC
        osm_compile_options
        Qt6::Core
    PRIVATE
        Qt6::Gui
        Qt6::Network
        Qt6::OpenGL
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickDialogs2
        Qt6::Widgets
)

qt_extract_metatypes(osm_core)

qt_add_executable(OpenSoundMeter
    src/main.cpp
    src/qmltypes.h
)

target_sources(OpenSoundMeter PRIVATE
    audio/noises.qrc
    fonts/fonts.qrc
    images.qrc
    shaders/shaders.qrc
)

target_link_libraries(OpenSoundMeter PRIVATE
    osm_core
    Qt6::Gui
    Qt6::Network
    Qt6::OpenGL
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
    Qt6::Widgets
)

get_target_property(osm_metal_library osm_core OSM_METAL_LIBRARY)
if(osm_metal_library)
    set_property(TARGET OpenSoundMeter PROPERTY OSM_METAL_LIBRARY "${osm_metal_library}")
endif()

include(qml/CMakeLists.txt)

if(BUILD_TESTING)
    find_package(Qt6 6.12.0 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()

include(cmake/Deployment.cmake)
osm_configure_deployment(OpenSoundMeter)
