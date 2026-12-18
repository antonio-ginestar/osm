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
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root
    required property var dataObject
    property bool fillWidth: true
    property real thresholdPreferredWidth: -1
    property bool fadeThreshold: false

    spacing: 0

    CheckBox {
        id: coherence
        text: qsTr("use coherence")
        Layout.fillWidth: root.fillWidth
        checked: root.dataObject.coherence
        onCheckStateChanged: root.dataObject.coherence = checked

        ToolTip.visible: hovered
        ToolTip.text: qsTr("use coherence as alpha channel")
    }

    FloatSpinBox {
        min: 0.0
        max: 1.0
        step: 0.05
        value: root.dataObject.coherenceThreshold
        tooltiptext: qsTr("coherence threshold")
        onValueChanged: root.dataObject.coherenceThreshold = value
        Layout.fillWidth: root.fillWidth && root.thresholdPreferredWidth < 0
        Layout.preferredWidth: root.thresholdPreferredWidth >= 0 ? root.thresholdPreferredWidth : implicitWidth
        visible: root.fadeThreshold ? true : coherence.checked
        opacity: root.fadeThreshold ? (coherence.checked ? 1.0 : 0.0) : 1.0
        enabled: coherence.checked
    }
}
