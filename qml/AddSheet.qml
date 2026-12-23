import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import QtCore
import Uqbit
import "logic.js" as Logic
import "filetree.js" as Tree

// What's about to be added. Every torrent goes in by its magnet link (a .torrent's own, made
// from its hash). For each: its name, size, seeds and leeches when a search found it, and
// category; for the one picked, its files with a tick and a priority each (a magnet's files
// come from peers first). Then where it saves, the free space there, its place in the queue,
// how it downloads and whether it starts now. Opens by itself when links or files arrive
// (unless "ask before adding" is off).
Popup {
    id: sheet
    objectName: "addSheet"
    modal: true
    focus: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(820, parent ? parent.width - 40 : 820)
    height: Math.min(implicitHeight, parent ? parent.height - 40 : implicitHeight)
    padding: 20
    closePolicy: Popup.CloseOnEscape
    onClosed: App.clearPending()
    onOpened: {
        folder.text = App.prettyFolder(App.downloadFolder());
        start.checked = App.settings.start_added !== false;
        how.reset();
        current = 0;
        addButton.forceActiveFocus();
    }

    readonly property var items: App.pending
    /// The torrent whose files show below the list.
    property int current: 0
    readonly property var item: items.length > 0 ? items[Math.min(current, items.length - 1)] : ({})
    readonly property int good: items.filter(i => i.ok).length
    /// A torrent with every file skipped can't be added.
    readonly property bool nothingPicked: items.some(i => i.ok && i.meta === "ready" && (i.files || []).length > 0
                                                       && Tree.summary(i.files, i.priorities).chosen === 0)
    /// How much the picked files hold, and whether some of that is only what a site said.
    readonly property real total: items.filter(i => i.ok).reduce((a, i) => a + Math.max(0,
        i.meta === "ready" && (i.files || []).length > 0 ? Tree.summary(i.files, i.priorities).chosenSize : (Number(i.size) || 0)), 0)
    readonly property bool guess: items.some(i => i.ok && (i.size_guess || !(Number(i.size) > 0)))
    readonly property var disk: App.storage(folder.text)
    readonly property var room: Logic.storageLine(total, guess, disk)
    /// Automatic torrent management files these by category, unless another folder is picked.
    readonly property bool managed: App.settings.auto_management === true
                                    && folder.text.trim() === App.prettyFolder(App.downloadFolder())
    /// Seconds now, ticking while a magnet's files are on their way (for "no answer yet").
    property real now: Date.now() / 1000
    Timer {
        interval: 1000
        repeat: true
        running: sheet.opened && sheet.items.some(i => i.meta === "fetching")
        onTriggered: sheet.now = Date.now() / 1000
    }

    Settings {
        id: prefs
        // ~/.config/uqbit/window.conf: how the window was left, not a setting of uQbit's own.
        location: StandardPaths.writableLocation(StandardPaths.AppConfigLocation) + "/window.conf"
        category: "add"
        property string folders: "[]"
    }
    /// The folders torrents were last saved in, newest first.
    property var recent: {
        try { const l = JSON.parse(prefs.folders); return Array.isArray(l) ? l.filter(f => typeof f === "string") : []; }
        catch (e) { return []; }
    }
    /// Recent folders other than the one in the box.
    readonly property var otherFolders: recent.filter(f => f !== folder.text.trim())

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius + 2
        border.color: Theme.border
    }

    FolderDialog {
        id: picker
        title: qsTr("Save the files in")
        onAccepted: folder.text = App.prettyFolder(selectedFolder.toString())
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        Label {
            textFormat: Text.PlainText
            text: sheet.items.length === 1 ? qsTr("Add this torrent?") : qsTr("Add %1 torrents?").arg(sheet.items.length)
            color: Theme.text
            font.family: Theme.fontUi
            font.pointSize: Theme.bodySize + 3
            font.weight: Font.DemiBold
        }

        ListView {
            objectName: "addItems"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, sheet.items.length > 1 ? 190 : 120)
            clip: true
            spacing: 6
            model: sheet.items
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: UqScrollBar {}
            delegate: AddItemRow {
                current: sheet.items.length > 1 && index === Math.min(sheet.current, sheet.items.length - 1)
                now: sheet.now
                onPicked: sheet.current = index
            }
        }

        // The picked torrent: its magnet link, then its files, or where they are.
        RowLayout {
            objectName: "magnetLine"
            Layout.fillWidth: true
            visible: (sheet.item.magnet || "") !== "" && sheet.item.ok === true
            spacing: 6
            Impl.IconImage {
                source: "qrc:/qt/qml/Uqbit/icons/magnet.svg"
                sourceSize: Qt.size(14, 14)
                color: Theme.textMuted
            }
            Label {
                Layout.fillWidth: true
                text: (sheet.item.kind === "magnet" ? qsTr("Magnet link") : qsTr("Added by its magnet link"))
                      + " · " + (sheet.item.hash || "")
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                color: Theme.textMuted
                font.family: Theme.fontUi
                font.pointSize: Theme.smallSize
            }
            UqCopy {
                objectName: "magnetCopy"
                copyText: sheet.item.magnet || ""
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Copy the magnet link")
            }
        }
        ContentPicker {
            objectName: "contentPicker"
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: sheet.item.ok === true && sheet.item.meta === "ready" && (sheet.item.files || []).length > 0
            item: sheet.item
            itemIndex: Math.min(sheet.current, sheet.items.length - 1)
        }
        RowLayout {
            objectName: "contentWaiting"
            Layout.fillWidth: true
            visible: sheet.item.ok === true && (sheet.item.meta === "fetching" || sheet.item.meta === "failed")
            spacing: 10
            Spinner {
                implicitWidth: 22
                implicitHeight: 22
                running: sheet.item.meta === "fetching"
                visible: running
            }
            Label {
                textFormat: Text.PlainText
                Layout.fillWidth: true
                text: Tree.metaLine(sheet.item, sheet.now)
                wrapMode: Text.Wrap
                color: Theme.textMuted
                font.family: Theme.fontUi
                font.pointSize: Theme.smallSize
            }
            PillButton {
                objectName: "retryMeta"
                visible: sheet.item.meta === "failed" && sheet.item.kind !== "file"
                implicitHeight: 30
                iconName: "refresh"
                text: qsTr("Ask again")
                onClicked: App.retryMetadata(Math.min(sheet.current, sheet.items.length - 1))
            }
        }

        Label {
            textFormat: Text.PlainText
            text: sheet.managed ? qsTr("Save in (each category gets a folder of its own inside it)") : qsTr("Save in")
            color: Theme.textMuted
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        RowLayout {
            spacing: 8
            TextField {
                id: folder
                Layout.fillWidth: true
                color: Theme.text
                font.family: Theme.fontUi
                selectByMouse: true
                background: Rectangle {
                    implicitHeight: 36
                    color: Theme.bg
                    radius: Theme.radius
                    border.color: folder.activeFocus ? Theme.accent : Theme.border
                }
            }
            IconButton {
                id: recentButton
                objectName: "recentFolders"
                visible: sheet.otherFolders.length > 0
                size: 36
                iconName: "chevron"
                tip: qsTr("Folders used before")
                onClicked: recentMenu.popup(folder, 0, folder.height + 4)
            }
            PillButton {
                iconName: "folder"
                text: qsTr("Choose…")
                onClicked: picker.open()
            }
            Menu {
                id: recentMenu
                objectName: "recentMenu"
                width: folder.width
                Instantiator {
                    model: sheet.otherFolders
                    delegate: UqMenuItem {
                        required property string modelData
                        text: modelData
                        onTriggered: folder.text = modelData
                    }
                    onObjectAdded: (i, o) => recentMenu.insertItem(i, o)
                    onObjectRemoved: (i, o) => recentMenu.removeItem(o)
                }
            }
        }

        ColumnLayout {
            objectName: "storage"
            Layout.fillWidth: true
            spacing: 5
            Rectangle {
                // The disk: what's used, then what this download would take, then what's left.
                Layout.fillWidth: true
                visible: sheet.disk.ok === true && sheet.disk.total > 0
                implicitHeight: 6
                radius: 3
                color: Qt.alpha(Theme.border, 0.45)
                readonly property real used: sheet.disk.total > 0 ? 1 - sheet.disk.free / sheet.disk.total : 0
                Rectangle {
                    id: usedBar
                    width: parent.width * parent.used
                    height: parent.height
                    radius: 3
                    color: Theme.textMuted
                }
                Rectangle {
                    x: usedBar.width
                    width: Math.min(parent.width - x, parent.width * (sheet.total / Math.max(1, sheet.disk.total)))
                    height: parent.height
                    radius: 3
                    color: sheet.room.short ? Theme.error : Theme.accent
                }
            }
            Label {
                textFormat: Text.PlainText
                Layout.fillWidth: true
                text: sheet.room.text
                wrapMode: Text.Wrap
                color: sheet.room.short ? Theme.error : Theme.textMuted
                font.family: Theme.fontUi
                font.pointSize: Theme.smallSize
            }
        }

        AddHow {
            id: how
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.topMargin: 4
            ThemedSwitch {
                id: start
                text: qsTr("Start downloading now")
            }
            Item { Layout.fillWidth: true }
            PillButton {
                text: qsTr("Cancel")
                onClicked: sheet.close()
            }
            PillButton {
                id: addButton
                primary: true
                text: qsTr("Add")
                enabled: sheet.good > 0 && !sheet.nothingPicked && folder.text.trim() !== ""
                onClicked: {
                    sheet.recent = Tree.rememberFolder(sheet.recent, folder.text);
                    prefs.folders = JSON.stringify(sheet.recent);
                    App.addPending(folder.text.trim(), start.checked,
                                   { top: how.first, sequential: how.sequential, firstLast: how.firstLast, layout: how.layout });
                    sheet.close();
                }
                Keys.onReturnPressed: clicked()
            }
        }
    }
}
