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
import QtQuick.Controls.Material
import QtQuick.Controls.Material.impl

/**
 * Rewriting of QtQuick Controls 2 CheckBox
 * It puts colored rectangular under the original checkbox and check image
 * Also ripple effect is changed
 */
CheckBox {
    id: root

    property color checkedColor;
    property bool error : false;

    //colored rectangular
    Rectangle {
        x: text ? (root.mirrored ? root.width - width - root.rightPadding : root.leftPadding) : root.leftPadding + (root.availableWidth - width) / 2
        y: root.topPadding + (root.availableHeight - height) / 2
        z: 2

        width: 18
        height: 18
        opacity: root.checked ? 1 : 0
        color: root.checkedColor
    }

    //From source code. Only z value are changed
    Image {
        id: checkImage
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2
        z: 3
        width: 14
        height: 14
        source: "qrc:/qt-project.org/imports/QtQuick/Controls/Material/images/check.png"
        fillMode: Image.PreserveAspectFit

        scale: root.checkState === Qt.Checked ? 1 : 0
        Behavior on scale { NumberAnimation { duration: 100 } }
    }

    Label {
        x: checkImage.x + 3
        y: checkImage.y
        z: checkImage.z
        font.pixelSize: checkImage.height - 2
        text: "X"
        color: Material.color(Material.Red)
        visible: root.error
    }

    //From source code
    indicator: CheckIndicator {
        x: text ? (root.mirrored ? root.width - width - root.rightPadding : root.leftPadding) : root.leftPadding + (root.availableWidth - width) / 2
        y: root.topPadding + (root.availableHeight - height) / 2
        control: root

        Ripple {
            id: ripple
             x: (parent.width - width) / 2
             y: (parent.height - height) / 2
             width: 28; height: 28

             z: -1
             anchor: root
             pressed: root.pressed
             active: root.down || root.visualFocus || root.hovered
         }
    }

    //Update Ripple color by checked state or color are changed
    function rippleColor() {
        var rippleCheckedColor = Qt.rgba(
                    root.checkedColor.r,
                    root.checkedColor.g,
                    root.checkedColor.b,
                    0.1
                    );
        ripple.color = root.checked ? rippleCheckedColor : root.Material.rippleColor
    }

    onCheckStateChanged: rippleColor()
    Component.onCompleted: rippleColor()
    onCheckedColorChanged: rippleColor()
}
