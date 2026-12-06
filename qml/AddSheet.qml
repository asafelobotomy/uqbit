import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqbit
import "logic.js" as Logic

// What's about to be added: each torrent's name, size and category, where it saves, the free
// space there, and whether it starts now. Opens by itself when links or files arrive (unless "ask before adding" is off).
Popup {
    id: sheet
    modal: true
    focus: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(560, parent ? parent.width - 40 : 560)
    padding: 20
    closePolicy: Popup.CloseOnEscape
    onClosed: App.clearPending()
    onOpened: {
        folder.text = App.prettyFolder(App.downloadFolder());
        start.checked = App.settings.start_added !== false;
        addButton.forceActiveFocus();
    }

    readonly property var items: App.pending
    readonly property int good: items.filter(i => i.ok).length
    /// How much the torrents hold, and whether some of that is only what a site said.
    readonly property real total: items.filter(i => i.ok).reduce((a, i) => a + Math.max(0, Number(i.size) || 0), 0)
    readonly property bool guess: items.some(i => i.ok && (i.size_guess || !(Number(i.size) > 0)))
    readonly property var disk: App.storage(folder.text)
    readonly property var room: Logic.storageLine(total, guess, disk)
    /// Automatic torrent management files these by category, unless another folder is picked.
    readonly property bool managed: App.settings.auto_management === true
                                    && folder.text.trim() === App.prettyFolder(App.downloadFolder())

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
            text: sheet.items.length === 1 ? qsTr("Add this torrent?") : qsTr("Add %1 torrents?").arg(sheet.items.length)
            color: Theme.text
            font.family: Theme.fontUi
            font.pointSize: Theme.bodySize + 3
            font.weight: Font.DemiBold
        }

        ListView {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 240)
            clip: true
            spacing: 6
            model: sheet.items
            boundsBehavior: Flickable.StopAtBounds
            delegate: Rectangle {
                required property var modelData
                required property int index
                width: ListView.view.width
                height: itemRow.implicitHeight + 16
                radius: Theme.radius
                color: Theme.surfaceAlt
                RowLayout {
                    id: itemRow
                    anchors.fill: parent
                    anchors.margins: 8
                    anchors.leftMargin: 12
                    spacing: 10
                    Impl.IconImage {
                        source: "qrc:/qt/qml/Uqbit/icons/" + (modelData.ok ? (modelData.kind === "file" ? "file" : "magnet") : "error") + ".svg"
                        sourceSize: Qt.size(20, 20)
                        color: modelData.ok ? Theme.accent : Theme.error
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: modelData.name || (modelData.kind === "magnet" ? qsTr("Magnet link") : modelData.input)
                            elide: Text.ElideMiddle
                            color: Theme.text
                            font.family: Theme.fontUi
                            font.pointSize: Theme.bodySize
                        }
                        Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: !modelData.ok ? modelData.error
                                  : modelData.kind === "file"
                                    ? (Logic.bytes(modelData.size) + " · " + (modelData.file_count === 1 ? qsTr("1 file") : qsTr("%1 files").arg(modelData.file_count))
                                       + (modelData.source ? " · " + qsTr("from %1").arg(modelData.source) : ""))
                                  : modelData.kind === "magnet"
                                    ? (Number(modelData.size) > 0 ? qsTr("Magnet link · about %1, as %2 lists it").arg(Logic.bytes(modelData.size)).arg(modelData.source || qsTr("the site"))
                                                                  : qsTr("Magnet link: its files show once peers send its details"))
                                  : modelData.input
                            color: modelData.ok ? Theme.textMuted : Theme.error
                            font.family: Theme.fontUi
                            font.pointSize: Theme.smallSize
                        }
                    }
                    UqCopy {
                        objectName: "itemCopy"
                        copyText: modelData.ok ? "" : (modelData.name || modelData.input || "") + ": " + modelData.error
                    }
                    CategoryPicker {
                        visible: modelData.ok
                        implicitWidth: 140
                        category: modelData.category || ""
                        onPicked: c => App.setPendingCategory(index, c)
                    }
                    IconButton {
                        size: 30
                        iconName: "close"
                        tip: qsTr("Leave this one out")
                        onClicked: App.dropPending(index)
                    }
                }
            }
        }

        Label {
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
                Layout.fillWidth: true
                text: sheet.room.text
                wrapMode: Text.Wrap
                color: sheet.room.short ? Theme.error : Theme.textMuted
                font.family: Theme.fontUi
                font.pointSize: Theme.smallSize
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
                enabled: sheet.good > 0 && folder.text.trim() !== ""
                onClicked: {
                    App.addPending(folder.text.trim(), start.checked);
                    sheet.close();
                }
                Keys.onReturnPressed: clicked()
            }
        }
    }
}
