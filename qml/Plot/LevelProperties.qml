/**
 *  OSM
 *  Copyright (C) 2022  Pavel Smokotnin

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
import QtQuick.Controls.Material

import "../elements"
import SourceModel 1.0
import OpenSoundMeter 1.0

Item {
    id: chartProperties
    property var dataObject

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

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
                syncLimits: true
            }

            PlotSaveImageButton {
                dataObject: chartProperties.dataObject
            }
        }
        RowLayout {
            DropDown {
                Layout.preferredWidth: 100

                model: dataObject.availableTypes
                currentIndex: model.indexOf(dataObject.type)

                onCurrentValueChanged: dataObject.type = currentValue

                ToolTip.visible: hovered
                ToolTip.text: qsTr("type")
            }

            TitledCombo {
                id: type
                Layout.preferredWidth: 100
                model: ["dBFs", "SPL"]
                enabled: dataObject.type === "RMS"
                currentIndex: dataObject.mode
                onCurrentIndexChanged: {
                    dataObject.mode = currentIndex;
                }

                ToolTip.visible: hovered
                ToolTip.text: qsTr("scale")
            }

            DropDown {
                Layout.preferredWidth: 100
                model: dataObject.availableCurves
                currentIndex: model.indexOf(dataObject.curve)
                onCurrentValueChanged: dataObject.curve = currentValue

                ToolTip.visible: hovered
                ToolTip.text: qsTr("weighting")
            }

            DropDown {
                Layout.preferredWidth: 100

                model: dataObject.availableTimes
                currentIndex: model.indexOf(dataObject ? dataObject.time : "")
                onCurrentValueChanged: if (dataObject && currentValue) { dataObject.time = currentValue; }

                ToolTip.visible: hovered
                ToolTip.text: qsTr("time")
            }

            Button {
                text: "pause"
                checkable: true
                checked: dataObject.pause
                onCheckedChanged: dataObject.pause = checked
                Material.background: parent.Material.background

                ToolTip.visible: hovered
                ToolTip.text: qsTr("pause updating")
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
