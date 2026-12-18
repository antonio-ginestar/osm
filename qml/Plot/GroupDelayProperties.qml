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
import QtQuick.Layouts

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

            HzAxisSpinBoxes {
                dataObject: chartProperties.dataObject
            }

            FloatAxisSpinBoxes {
                dataObject: chartProperties.dataObject
                axis: "y"
                step: 1.0
                decimals: 0
                valueScale: chartProperties.dataObject.yScale
                units: chartProperties.dataObject.yLabel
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

            CoherenceControls {
                dataObject: chartProperties.dataObject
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
