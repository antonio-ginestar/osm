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

            HzAxisSpinBoxes {
                dataObject: chartProperties.dataObject
            }

            FloatAxisSpinBoxes {
                dataObject: chartProperties.dataObject
                axis: "y"
                units: chartProperties.dataObject.yLabel
            }

            Connections {
                target: dataObject
                function onThresholdChanged() {
                    threshold.value = dataObject.threshold;
                }
            }

            PlotSaveImageButton {
                dataObject: chartProperties.dataObject
            }
        }
        RowLayout {
            spacing: 0

            PpoCombo {
                dataObject: chartProperties.dataObject
                Layout.fillWidth: true
            }

            Rectangle {
                Layout.preferredWidth: 5
            }

            DropDown {
                id: type
                Layout.fillWidth: true
                model: ["normal", "squared", "SNR"]
                currentIndex: dataObject.type
                ToolTip.visible: hovered
                ToolTip.text: qsTr("value type")
                onCurrentIndexChanged: dataObject.type = currentIndex;
            }

            CheckBox {
                Layout.margins: 5
                Layout.leftMargin: 25
                Layout.bottomMargin: 10
                Layout.preferredWidth: 25
                Layout.preferredHeight: 25
                checked: dataObject.showThreshold
                onCheckStateChanged: dataObject.showThreshold = checked

                ToolTip.visible: hovered
                ToolTip.text: qsTr("show help line")
            }

            ColorPicker {
                id: colorPicker

                Layout.preferredWidth: 25
                Layout.preferredHeight: 25
                Layout.margins: 5

                onColorChanged: {
                    dataObject.thresholdColor = color
                }
                Component.onCompleted: {
                    colorPicker.color = dataObject.thresholdColor
                }
            }

            FloatSpinBox {
                id: threshold
                min: 0.0
                max: dataObject.ymax
                step: 0.05
                value: dataObject.threshold
                tooltiptext: qsTr("coherence threshold")
                onValueChanged: dataObject.threshold = value
                Layout.fillWidth: true
            }

            RowLayout {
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
