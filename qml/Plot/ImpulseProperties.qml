/**
 *  OSM
 *  Copyright (C) 2018  Pavel Smokotnin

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
        spacing: 0
        anchors.fill: parent

        RowLayout {
            spacing: 0

            FloatAxisSpinBoxes {
                dataObject: chartProperties.dataObject
                axis: "x"
                units: "ms"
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
            spacing: 5

            TitledCombo {
                tooltip: qsTr("Y axis mode")
                model: ["Linear", "Log"]

                currentIndex: dataObject.mode
                onCurrentIndexChanged: {
                    dataObject.mode = currentIndex;
                }
            }

            Button {
                text: "normalize"
                checkable: true
                checked: dataObject.normalized
                onCheckedChanged: dataObject.normalized = checked

                Material.background: parent.Material.background

                ToolTip.visible: hovered
                ToolTip.text: qsTr("normalize data")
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
