import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit

// The list of keyboard shortcuts (F1, or Keyboard shortcuts in the settings). The window's
// Shortcuts in Main.qml are checked against it by tests/gui/keys.test.mjs.
Dialog {
    id: dlg
    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    width: Math.min(560, Overlay.overlay ? Overlay.overlay.width - 40 : 560)
    height: Math.min(640, Overlay.overlay ? Overlay.overlay.height - 40 : 640)
    padding: 0
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    header: RowLayout {
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            Layout.margins: 18
            text: qsTr("Keyboard shortcuts")
            font.pointSize: Theme.bodySize + 3
            font.weight: Font.DemiBold
            color: Theme.text
        }
        IconButton { Layout.rightMargin: 10; iconName: "close"; tip: qsTr("Close"); size: 32; onClicked: dlg.close() }
    }
    onOpened: view.forceActiveFocus()

    /// Each group: a title and rows of [keys, what they do]. Keys are separated by two spaces.
    readonly property var groups: [
        { title: qsTr("Adding"), rows: [
            ["Ctrl+O", qsTr("Add a torrent file")],
            ["Ctrl+L", qsTr("Add a link")],
            ["Ctrl+V", qsTr("Add the link that was copied")],
            ["Ctrl+K", qsTr("Search for torrents")]] },
        { title: qsTr("The list"), rows: [
            ["Ctrl+F", qsTr("Find in the list")],
            ["Ctrl+1  Ctrl+2  Ctrl+3  Ctrl+4", qsTr("All, downloading, seeding, finished")],
            ["Up  Down  Home  End", qsTr("Move through the torrents")]] },
        { title: qsTr("The torrent picked"), rows: [
            ["Space", qsTr("Pause or resume")],
            ["Return", qsTr("Open its folder")],
            ["Delete", qsTr("Remove it (asks first)")],
            ["Menu  Shift+F10", qsTr("Its menu")],
            ["Escape", qsTr("Let go of it")]] },
        { title: qsTr("Window"), rows: [
            ["Ctrl+,", qsTr("Settings")],
            ["F1", qsTr("This list")],
            ["Ctrl+Q", qsTr("Quit")]] }
    ]

    contentItem: UqScrollView {
        id: view
        clip: true
        contentWidth: availableWidth
        Keys.onUpPressed: ScrollBar.vertical.decrease()
        Keys.onDownPressed: ScrollBar.vertical.increase()
        ColumnLayout {
            width: parent.width
            spacing: 2
            Repeater {
                model: dlg.groups
                delegate: ColumnLayout {
                    id: group
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.leftMargin: 18
                    Layout.rightMargin: 18
                    spacing: 2
                    Label {
                        textFormat: Text.PlainText
                        Layout.topMargin: 12
                        Layout.bottomMargin: 4
                        text: group.modelData.title
                        color: Theme.accent
                        font.weight: Font.DemiBold
                    }
                    Repeater {
                        model: group.modelData.rows
                        delegate: RowLayout {
                            id: line
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 6
                            Accessible.role: Accessible.StaticText
                            Accessible.name: line.modelData[1] + ": " + line.modelData[0].replace(/  /g, ", ")
                            Label {
                                textFormat: Text.PlainText
                                Layout.fillWidth: true
                                text: line.modelData[1]
                                color: Theme.text
                                elide: Text.ElideRight
                            }
                            Repeater {
                                model: line.modelData[0].split("  ")
                                delegate: Rectangle {
                                    id: chip
                                    required property string modelData
                                    implicitWidth: key.implicitWidth + 14
                                    implicitHeight: key.implicitHeight + 6
                                    radius: 5
                                    color: Theme.surfaceAlt
                                    border.color: Theme.border
                                    Label {
                                        textFormat: Text.PlainText
                                        id: key
                                        anchors.centerIn: parent
                                        text: chip.modelData
                                        color: Theme.text
                                        font.family: Theme.fontMono
                                        font.pointSize: Theme.bodySize - 1
                                    }
                                }
                            }
                        }
                    }
                }
            }
            Item { implicitHeight: 14 }
        }
    }
}
