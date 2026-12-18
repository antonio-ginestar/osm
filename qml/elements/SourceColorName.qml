/**
 *  OSM
 *  Copyright (C) 2024  Pavel Smokotnin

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
    property int pickerMargin: 0
    property real namePreferredWidth: -1
    property real nameMinimumWidth: -1
    property real nameImplicitWidth: -1
    property bool disableAutoNameOnEdit: false

    ColorPicker {
        id: colorPicker
        Layout.preferredWidth: 25
        Layout.preferredHeight: 25
        Layout.margins: root.pickerMargin

        onColorChanged: {
            root.dataObject.data.color = color;
        }
        Component.onCompleted: {
            color = root.dataObject.data.color;
        }
        ToolTip.visible: hovered
        ToolTip.text: qsTr("series color")
    }

    NameField {
        target: root.dataObject
        implicitWidth: root.nameImplicitWidth >= 0 ? root.nameImplicitWidth : 100
        Layout.preferredWidth: root.namePreferredWidth >= 0 ? root.namePreferredWidth : implicitWidth
        Layout.minimumWidth: root.nameMinimumWidth >= 0 ? root.nameMinimumWidth : -1
        Layout.alignment: Qt.AlignVCenter
        onTextEdited: {
            if (root.disableAutoNameOnEdit) {
                root.dataObject.data.autoName = false;
            }
        }
    }
}
