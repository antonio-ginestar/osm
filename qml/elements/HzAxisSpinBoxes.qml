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
    property int boxImplicitWidth: 170

    spacing: 0
    Layout.fillWidth: true

    SelectableSpinBox {
        value: root.dataObject.xmin
        onValueChanged: root.dataObject.xmin = value
        from: root.dataObject.xLowLimit
        to: root.dataObject.xHighLimit
        editable: true
        implicitWidth: root.boxImplicitWidth
        Layout.fillWidth: true

        ToolTip.visible: hovered
        ToolTip.text: qsTr("x from")

        textFromValue: function(value, locale) {
            return Number(value) + "Hz";
        }
        valueFromText: function(text, locale) {
            return parseInt(text);
        }
    }

    SelectableSpinBox {
        value: root.dataObject.xmax
        onValueChanged: root.dataObject.xmax = value
        from: root.dataObject.xLowLimit
        to: root.dataObject.xHighLimit
        editable: true
        implicitWidth: root.boxImplicitWidth
        Layout.fillWidth: true

        ToolTip.visible: hovered
        ToolTip.text: qsTr("x to")

        textFromValue: function(value, locale) {
            return Number(value) + "Hz";
        }
        valueFromText: function(text, locale) {
            return parseInt(text);
        }
    }
}
