import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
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
    width: Math.min(780, parent ? parent.width - 40 : 780)
    height: Math.min(implicitHeight, parent ? parent.height - 40 : implicitHeight)
    padding: 20
    closePolicy: Popup.CloseOnEscape
    onClosed: App.clearPending()
    onOpened: {
        folder.text = App.prettyFolder(App.downloadFolder());
        start.checked = App.settings.start_added !== false;
        queue.currentIndex = 0;
        sequential.checked = false;
        firstLast.checked = false;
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
            PillButton {
                iconName: "folder"
                text: qsTr("Choose…")
                onClicked: picker.open()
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

        // How they download: their place in the queue, pieces in order, first and last first.
        Flow {
            objectName: "addOptions"
            Layout.fillWidth: true
            spacing: 14
            RowLayout {
                spacing: 8
                Label {
                    textFormat: Text.PlainText
                    text: qsTr("Queue")
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
                UqCombo {
                    id: queue
                    objectName: "queueBox"
                    implicitHeight: 30
                    Layout.preferredWidth: 170
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                    model: [qsTr("After the others"), qsTr("First in line")]
                    Accessible.name: qsTr("Place in the download queue")
                    background: Rectangle {
                        color: Theme.bg
                        radius: Theme.radius
                        border.color: queue.visualFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
                    }
                    contentItem: Label {
                        textFormat: Text.PlainText
                        leftPadding: 10
                        text: queue.displayText
                        color: Theme.text
                        font: queue.font
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
            ThemedCheck {
                id: sequential
                objectName: "sequential"
                text: qsTr("In order, to play while it downloads")
                font.pointSize: Theme.smallSize
            }
            ThemedCheck {
                id: firstLast
                objectName: "firstLast"
                text: qsTr("First and last pieces first")
                font.pointSize: Theme.smallSize
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Lets most players show a video's length and a preview early")
            }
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
                    App.addPending(folder.text.trim(), start.checked,
                                   { top: queue.currentIndex === 1, sequential: sequential.checked, firstLast: firstLast.checked });
                    sheet.close();
                }
                Keys.onReturnPressed: clicked()
            }
        }
    }
}
