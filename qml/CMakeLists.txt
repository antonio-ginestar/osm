# Define OpenSoundMeter in qml/ so qmlimportscanner only scans qml/ instead of the repo root.
qt_add_executable(OpenSoundMeter
    "${PROJECT_SOURCE_DIR}/src/main.cpp"
    "${PROJECT_SOURCE_DIR}/src/qmltypes.h"
)

set_target_properties(OpenSoundMeter PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

target_sources(OpenSoundMeter PRIVATE
    "${PROJECT_SOURCE_DIR}/audio/noises.qrc"
    "${PROJECT_SOURCE_DIR}/fonts/fonts.qrc"
    "${PROJECT_SOURCE_DIR}/images.qrc"
    "${PROJECT_SOURCE_DIR}/shaders/shaders.qrc"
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

set(OSM_QML_FILES
    main.qml
    About.qml
    Calculator.qml
    Chart.qml
    Charts.qml
    EQPoints.qml
    Generator.qml
    GeneratorProperties.qml
    Message.qml
    Meter.qml
    ModalDialog.qml
    MulticolorCheckBox.qml
    PropertiesOpener.qml
    PropertiesBar.qml
    RemoteProperties.qml
    Shortcuts.qml
    SideBar.qml
    SourceLayout.qml
    TargetTrace.qml
    TargetTraceProperties.qml
    Updater.qml
    Plot/CoherenceProperties.qml
    Plot/CrestFactorProperties.qml
    Plot/GroupDelayProperties.qml
    Plot/ImpulseProperties.qml
    Plot/LevelProperties.qml
    Plot/MagnitudeProperties.qml
    Plot/NyquistProperties.qml
    Plot/PhaseDelayProperties.qml
    Plot/PhaseProperties.qml
    Plot/RTAProperties.qml
    Plot/SpectrogramProperties.qml
    Plot/StepProperties.qml
    SPL/Grid.qml
    SPL/Meter.qml
    SPL/MeterProperties.qml
    elements/ColorPicker.qml
    elements/ColoredMenuItem.qml
    elements/CoherenceControls.qml
    elements/DropDown.qml
    elements/FloatAxisSpinBoxes.qml
    elements/FloatSpinBox.qml
    elements/GeneratorChannelSelect.qml
    elements/HzAxisSpinBoxes.qml
    elements/NameField.qml
    elements/PlotSaveImageButton.qml
    elements/PpoCombo.qml
    elements/Select.qml
    elements/SelectableSpinBox.qml
    elements/SourceColorName.qml
    elements/TitledCombo.qml
    menu/Side.qml
    menu/Top.qml
    source/Equalizer.qml
    source/EqualizerProperties.qml
    source/Filter.qml
    source/FilterProperties.qml
    source/Group.qml
    source/GroupProperties.qml
    source/Measurement.qml
    source/MeasurementProperties.qml
    source/RemoteItem.qml
    source/RemoteItemProperties.qml
    source/Source.qml
    source/StandardLine.qml
    source/StandardLineProperties.qml
    source/Stored.qml
    source/StoredProperties.qml
    source/Union.qml
    source/UnionProperties.qml
    source/Windowing.qml
    source/WindowingProperties.qml
)

set_source_files_properties(Meter.qml PROPERTIES
    QT_QML_SOURCE_TYPENAME LevelMeter
)

set_source_files_properties(source/Windowing.qml PROPERTIES
    QT_QML_SOURCE_TYPENAME WindowingDelegate
)

qt_add_qml_module(OpenSoundMeter
    URI OpenSoundMeterModule
    VERSION 1.0
    RESOURCE_PREFIX /
    NO_RESOURCE_TARGET_PATH
    QML_FILES
        ${OSM_QML_FILES}
)

include("${PROJECT_SOURCE_DIR}/cmake/Deployment.cmake")
osm_configure_deployment(OpenSoundMeter)
