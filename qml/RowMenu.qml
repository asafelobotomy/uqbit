import QtQuick
import QtQuick.Controls
import Uqbit
import "logic.js" as Logic

/// What the selected torrent can do: right-click a row, or the Menu key.
Menu {
    id: rowMenu
    signal limitsRequested()
    signal removeRequested()
    delegate: UqMenuItem {}
    // Read when it opens: its place in the queue may have changed since it was selected.
    property var t: ({})
    onAboutToShow: t = App.torrents.get(App.selected)
    readonly property bool running: Logic.isRunning(t.group)
    // In the engine's queue (it has a place there): it can be moved or forced to start.
    readonly property bool queued: (t.priority || 0) > 0
    UqMenuItem {
        text: rowMenu.running ? qsTr("Stop") : qsTr("Start")
        onTriggered: App.setRunning([App.selected], !rowMenu.running)
    }
    UqMenuItem { text: qsTr("Open folder"); onTriggered: App.openFolder(App.selected) }
    UqMenuItem { text: qsTr("Copy magnet link"); onTriggered: App.copyMagnet(App.selected) }
    UqMenuItem { text: qsTr("Check the files again"); onTriggered: App.recheck(App.selected) }
    UqMenuItem { text: qsTr("Ask for more peers"); onTriggered: App.reannounce(App.selected) }
    UqMenuItem { text: qsTr("Limits…"); onTriggered: rowMenu.limitsRequested() }
    MenuSeparator { visible: rowMenu.queued }
    UqMenuItem { text: qsTr("First in the queue"); visible: rowMenu.queued; height: visible ? implicitHeight : 0; onTriggered: App.moveInQueue([App.selected], "top") }
    UqMenuItem { text: qsTr("Up in the queue"); visible: rowMenu.queued; height: visible ? implicitHeight : 0; onTriggered: App.moveInQueue([App.selected], "up") }
    UqMenuItem { text: qsTr("Down in the queue"); visible: rowMenu.queued; height: visible ? implicitHeight : 0; onTriggered: App.moveInQueue([App.selected], "down") }
    UqMenuItem { text: qsTr("Last in the queue"); visible: rowMenu.queued; height: visible ? implicitHeight : 0; onTriggered: App.moveInQueue([App.selected], "bottom") }
    UqMenuItem {
        text: rowMenu.t.force_start ? qsTr("Back in the queue") : qsTr("Start now, skip the queue")
        visible: rowMenu.queued || rowMenu.t.force_start === true
        height: visible ? implicitHeight : 0
        onTriggered: App.setForceStart([App.selected], !rowMenu.t.force_start)
    }
    UqMenuItem {
        text: qsTr("Scan for viruses")
        enabled: (App.scanner.kind || "") !== ""
        onTriggered: App.scanTorrent(App.selected)
    }
    MenuSeparator {}
    UqMenuItem { text: qsTr("Remove…"); onTriggered: rowMenu.removeRequested() }
}
