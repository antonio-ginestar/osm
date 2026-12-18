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
import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

Button {
    id: root
    required property var dataObject

    font.family: "Osm"
    text: "\ue804"
    implicitWidth: 60
    onClicked: fileDialog.open()
    ToolTip.visible: hovered
    ToolTip.text: qsTr("save chart as an image")

    FileDialog {
        id: fileDialog
        fileMode: FileDialog.SaveFile
        title: "Please choose a file's name"
        currentFolder: StandardPaths.standardLocations(StandardPaths.HomeLocation)[0]
        nameFilters: ["PNG image (*.png)"]
        defaultSuffix: "png"
        onAccepted: {
            root.dataObject.parent.grabToImage(function(result) {
                result.saveToFile(root.dataObject.parent.urlForGrab(fileDialog.selectedFile));
            });
        }
    }
}
