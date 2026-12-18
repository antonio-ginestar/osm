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
        anchors.fill: parent
        spacing: 0

        RowLayout {
            spacing: 0

            HzAxisSpinBoxes {
                dataObject: chartProperties.dataObject
            }

            SelectableSpinBox {
                id: rotate
                value: dataObject.rotate
                onValueChanged: {
                    if (Math.abs(value) > 180) {
                        value -= Math.abs(value) / value * 360;
                    }
                    dataObject.rotate = value;
                }

                from: -360
                to: 360
                wrap: true
                editable: true
                Layout.fillWidth: true

                ToolTip.visible: hovered
                ToolTip.text: qsTr("rotate")

                textFromValue: function(value, locale) {
                    if (positivePeriod.currentIndex && value < 0) {
                        value += 360;
                    }
                    return Number(value) + "º"
                }

                valueFromText: function(text, locale) {
                    return parseInt(text)
                }

                Connections {
                    target: dataObject
                    function onPositivePeriodChanged() {
                        let v = dataObject.rotate;
                        rotate.value = v + 0.1;
                        rotate.value = v;
                    }
                }
            }

            SelectableSpinBox {
                value: dataObject.range
                onValueChanged: dataObject.range = value;
                from: 0
                to: 360
                editable: true
                Layout.fillWidth: true

                ToolTip.visible: hovered
                ToolTip.text: qsTr("range")

                textFromValue: function(value, locale) {
                    return Number(value) + "º"
                }

                valueFromText: function(text, locale) {
                    return parseInt(text)
                }
            }

            PlotSaveImageButton {
                dataObject: chartProperties.dataObject
            }
        }
        RowLayout {
            PpoCombo {
                dataObject: chartProperties.dataObject
                Layout.fillWidth: true
            }

            ComboBox {
                id: positivePeriod
                model: ["±180º", "0..360º"]
                Layout.fillWidth: true
                onCurrentTextChanged: {
                    dataObject.positivePeriod = currentIndex == 1;
                }
                currentIndex: dataObject.positivePeriod
            }

            CoherenceControls {
                dataObject: chartProperties.dataObject
                Layout.fillWidth: true
                fadeThreshold: true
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
