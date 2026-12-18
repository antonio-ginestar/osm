/**
 *  OSM
 *  Copyright (C) 2019  Pavel Smokotnin

 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.

 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.

 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../elements"
import SourceModel 1.0
import OpenSoundMeter 1.0

Item {
    id: chartProperties
    property var dataObject

    ColumnLayout {
        spacing: 0
        anchors.fill: parent

        RowLayout {
            spacing: 0

            FloatAxisSpinBoxes {
                dataObject: chartProperties.dataObject
                axis: "x"
                units: chartProperties.dataObject.xLabel
            }

            FloatAxisSpinBoxes {
                dataObject: chartProperties.dataObject
                axis: "y"
                units: chartProperties.dataObject.yLabel
                step: 1
                syncLimits: true
                refreshOnModeChange: true
            }

            CheckBox {
                id: inverse
                text: qsTr("invert")
                checked: dataObject.invert
                onCheckStateChanged: dataObject.invert = checked
                implicitWidth: 80
                ToolTip.visible: hovered
                ToolTip.text: qsTr("invert Y axis")
            }

            PlotSaveImageButton {
                dataObject: chartProperties.dataObject
            }
        }
        RowLayout {
            spacing: 0

            TitledCombo {
                id: mode
                tooltip: qsTr("Y axis mode")
                model: ["dB", "Linear", "Impedance"]

                currentIndex: dataObject.mode
                onCurrentIndexChanged: {
                    dataObject.mode = currentIndex;
                }
                Layout.preferredWidth: 140
            }

            Item {
                Layout.preferredWidth: 5
            }

            PpoCombo {
                dataObject: chartProperties.dataObject
                Layout.preferredWidth: 140
            }

            CoherenceControls {
                dataObject: chartProperties.dataObject
                fillWidth: false
                thresholdPreferredWidth: 200
            }

            FloatSpinBox {
                min: 0.0
                max: 1000.0
                step: 1.0
                value: dataObject.sensor
                tooltiptext: qsTr("Sensor resistance")
                onValueChanged: dataObject.sensor = value
                Layout.preferredWidth: 200
                visible: mode.currentText == "Impedance"
                units: "Ohm"
            }

            Item {
                Layout.fillWidth: true
            }

            Select {
                id: selectFilter
                tooltip: qsTr("show only selected sources")
                sources: sourceList
                dataObject: chartProperties.dataObject
                Layout.preferredWidth: 200
            }
        }
    }
}
