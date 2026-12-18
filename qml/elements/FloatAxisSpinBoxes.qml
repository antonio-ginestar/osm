/**
 *  OSM
 *  Copyright (C) 2021  Pavel Smokotnin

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

RowLayout {
    id: root
    required property var dataObject
    property string axis: "y"
    property string units: ""
    property real step: 0.1
    property int decimals: 2
    property real valueScale: 1.0
    property bool syncLimits: false
    property bool refreshOnModeChange: false
    readonly property alias minBoxWidth: minFloatBox.width

    readonly property bool isX: axis === "x"

    spacing: 0
    Layout.fillWidth: true

    FloatSpinBox {
        id: minFloatBox
        min: root.isX ? root.dataObject.xLowLimit : root.dataObject.yLowLimit
        max: root.isX ? root.dataObject.xHighLimit : root.dataObject.yHighLimit
        value: root.isX ? root.dataObject.xmin : root.dataObject.ymin
        step: root.step
        decimals: root.decimals
        valueScale: root.valueScale
        tooltiptext: root.isX ? qsTr("x from") : qsTr("y from")
        onValueChanged: {
            if (root.isX) {
                root.dataObject.xmin = value;
            } else {
                root.dataObject.ymin = value;
            }
        }
        implicitWidth: 170
        Layout.fillWidth: true
        units: root.units
    }

    FloatSpinBox {
        id: maxFloatBox
        min: root.isX ? root.dataObject.xLowLimit : root.dataObject.yLowLimit
        max: root.isX ? root.dataObject.xHighLimit : root.dataObject.yHighLimit
        value: root.isX ? root.dataObject.xmax : root.dataObject.ymax
        step: root.step
        decimals: root.decimals
        valueScale: root.valueScale
        tooltiptext: root.isX ? qsTr("x to") : qsTr("y to")
        onValueChanged: {
            if (root.isX) {
                root.dataObject.xmax = value;
            } else {
                root.dataObject.ymax = value;
            }
        }
        implicitWidth: 170
        Layout.fillWidth: true
        units: root.units
    }

    Connections {
        target: root.dataObject
        ignoreUnknownSignals: true
        function onXminChanged() {
            if (root.isX) {
                minFloatBox.value = root.dataObject.xmin;
            }
        }
        function onXmaxChanged() {
            if (root.isX) {
                maxFloatBox.value = root.dataObject.xmax;
            }
        }
        function onYminChanged() {
            if (!root.isX) {
                if (root.syncLimits) {
                    minFloatBox.min = root.dataObject.yLowLimit;
                    minFloatBox.max = root.dataObject.yHighLimit;
                    maxFloatBox.min = root.dataObject.yLowLimit;
                    maxFloatBox.max = root.dataObject.yHighLimit;
                }
                minFloatBox.value = root.dataObject.ymin;
            }
        }
        function onYmaxChanged() {
            if (!root.isX) {
                if (root.syncLimits) {
                    minFloatBox.min = root.dataObject.yLowLimit;
                    minFloatBox.max = root.dataObject.yHighLimit;
                    maxFloatBox.min = root.dataObject.yLowLimit;
                    maxFloatBox.max = root.dataObject.yHighLimit;
                }
                maxFloatBox.value = root.dataObject.ymax;
            }
        }
        function onModeChanged() {
            if (!root.isX && root.refreshOnModeChange) {
                minFloatBox.value += 0.1;
                minFloatBox.value -= 0.1;
                maxFloatBox.value += 0.1;
                maxFloatBox.value -= 0.1;
            }
        }
    }
}
