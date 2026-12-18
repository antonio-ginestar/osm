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
import QtCore
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Window
import QtQuick.Dialogs
import SourceModel 1.0
import OpenSoundMeter 1.0

import "menu" as Menu

ApplicationWindow {
    id:applicationWindow

    property alias properiesbar: bottomtab
    property alias charts: charts
    property alias dataSourceList : righttab
    property alias message : message
    property alias dialog : modalDialog
    property alias sideMenu: sideMenu
    property color backgroundColor: Material.backgroundColor
    property color accentColor: Material.accent
    property color foregroundColor: Material.foreground
    readonly property bool narrowWindow: width < 1024

    visible: true
    flags: Qt.Window
    title: "Open Sound Meter"
    Component.onCompleted: {
        if (applicationAppearance.visibility === Appearance.FullScreen) {
            return ;
        }

        var mainwindowSettings = applicationSettings.getGroup("mainwindow");

        width   = mainwindowSettings.value("width", minimumWidth);
        height  = mainwindowSettings.value("height", minimumHeight);
        x       = mainwindowSettings.value("x", (Screen.width  - width)  / 2);
        y       = mainwindowSettings.value("y", (Screen.height - height) / 2);

        applicationWindow.widthChanged.connect(function() {applicationSettings.setValue("mainwindow/width", width)});
        applicationWindow.heightChanged.connect(function() {applicationSettings.setValue("mainwindow/height", height)});
        applicationWindow.xChanged.connect(function() {applicationSettings.setValue("mainwindow/x", x)});
        applicationWindow.yChanged.connect(function() {applicationSettings.setValue("mainwindow/y", y)});
    }
    minimumWidth: 768
    minimumHeight: 540
    visibility: applicationAppearance.visibility
    color: applicationAppearance.darkMode ? Material.backgroundColor : "#FFFFFF"
    Material.theme: applicationAppearance.darkMode ? Material.Dark : Material.Light
    Material.accent: Material.Indigo

    Rectangle {
        color: applicationAppearance.darkMode ? Material.backgroundColor : "#ECECEC"
        height: applicationWindow.height
        anchors.fill: parent
        z: -1
    }

    property bool askBeforeClose : true
    onClosing: function (close) {
        if (!askBeforeClose) {
            return;
        }

        modalDialog.title = qsTr("Close Open Sound Meter?")
        modalDialog.accepted.connect(closeAccepted);
        modalDialog.rejected.connect(closeRejected);
        close.accepted = false;
        modalDialog.open();
    }
    function closeAccepted() {
        askBeforeClose = false;
        autoSaver.stop();
        autoSaver.save();
        close();
    }
    function closeRejected() {
        modalDialog.accepted.disconnect(closeAccepted);
        modalDialog.rejected.disconnect(closeRejected);
    }

    Menu.Side {
        id:sideMenu
        interactive: applicationAppearance.showMenuBar ? false : true
    }
    Menu.Top {
        id: topMenu;
    }

    menuBar: (applicationAppearance.showMenuBar ? topMenu : null)

    GridLayout {
        anchors.fill: parent
        flow: Qt.LeftToRight
        columns: 2
        columnSpacing: 0
        rowSpacing: 0

        //Charts area
        Charts {
            id: charts
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        SideBar {
            id: righttab
            Layout.fillHeight: true
            Layout.rowSpan: applicationWindow.narrowWindow ? 1 : 2
            Layout.preferredWidth: Math.max(200, implicitWidth)
        }

        //Properties area
        PropertiesBar {
            id: bottomtab
            Layout.preferredHeight: implicitHeight
            Layout.fillWidth: true
            Layout.columnSpan: applicationWindow.narrowWindow ? 2 : 1
        }

    }

    About {
        id: aboutpopup
        x: 100
        y: 100
        width: applicationWindow.width - 200
        height: applicationWindow.height - 200
        visible: applicationAppearance.showAboutOnStartup
    }

    Updater {
        id: update
    }

    Message {
        id: message

        Connections {
            target: notifier
            function onNewMessage(title, text) {
                message.showError(title + "<br/>" + text);
            }
        }
    }

    ModalDialog {
        id: modalDialog
    }

    Shortcuts {
        id:shortcutsPopup
        anchors.centerIn: parent
    }

    FileDialog {
        id: saveDialog
        fileMode: FileDialog.SaveFile
        title: qsTr("Please choose a file's name")
        currentFolder: StandardPaths.standardLocations(StandardPaths.HomeLocation)[0]
        defaultSuffix: "osm"
        nameFilters: ["Open Sound Meter (*.osm)"]
        onAccepted: sourceList.save(saveDialog.selectedFile);
    }

    FileDialog {
        id: openDialog
        fileMode: FileDialog.OpenFile
        title: qsTr("Please choose a file's name")
        currentFolder: StandardPaths.standardLocations(StandardPaths.HomeLocation)[0]
        defaultSuffix: "osm"
        nameFilters: ["Open Sound Meter (*.osm)"]
        onAccepted: function() {
            applicationWindow.properiesbar.clear();
            if (!sourceList.load(openDialog.selectedFile)) {
                message.showError(qsTr("could not open the file"));
            }
        }
    }

    FileDialog {
        id: importDialog
        fileMode: FileDialog.OpenFile
        title: qsTr("Please choose a file's name")
        currentFolder: StandardPaths.standardLocations(StandardPaths.HomeLocation)[0]
        defaultSuffix: "txt"
        nameFilters: [
            "txt transfer data file (*.txt *.cal)",
            "csv transfer data file (*.csv)",
            "txt impulse data file (*.txt)",
            "csv impulse data file (*.csv)",
            "wav impulse data file (*.wav)"
        ]
        onAccepted: function() {
            applicationWindow.properiesbar.clear();
            if (!sourceList.import(importDialog.selectedFile, selectedNameFilter.index)) {
                message.showError(qsTr("could not open the file"));
            }
        }
    }
}
