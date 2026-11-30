import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqbit

// Settings: how torrents are added and filed, the virus scan and the tracker lists. The rest
// (folders, limits, startup) is on uQ Settings' Torrents page.
Popup {
    id: sheet
    modal: true
    focus: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(680, parent ? parent.width - 40 : 680)
    height: Math.min(620, parent ? parent.height - 40 : 620)
    padding: 20
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onOpened: App.findScanner()

    /// "downloads", "categories", "scanning" or "trackers".
    property string tab: "downloads"
    readonly property var tabs: [
        { id: "downloads", label: qsTr("Downloads"), icon: "down" },
        { id: "categories", label: qsTr("Categories"), icon: "tag" },
        { id: "scanning", label: qsTr("Virus scan"), icon: "shield" },
        { id: "trackers", label: qsTr("Trackers"), icon: "globe" }
    ]

    function set(key, value) {
        const e = App.setSetting(key, String(value));
        if (e !== "")
            App.notice(e);
    }

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius + 2
        border.color: Theme.border
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 14

        RowLayout {
            Label {
                Layout.fillWidth: true
                text: qsTr("Settings")
                color: Theme.text
                font.family: Theme.fontUi
                font.pointSize: Theme.bodySize + 3
                font.weight: Font.DemiBold
            }
            IconButton {
                size: 32
                iconName: "close"
                tip: qsTr("Close")
                onClicked: sheet.close()
            }
        }

        // ---- tabs
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 44
            radius: Theme.radius
            color: Theme.surfaceAlt
            RowLayout {
                anchors.fill: parent
                anchors.margins: 4
                spacing: 4
                Repeater {
                    model: sheet.tabs
                    delegate: AbstractButton {
                        id: tabButton
                        required property var modelData
                        readonly property bool current: sheet.tab === modelData.id
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        hoverEnabled: true
                        focusPolicy: Qt.TabFocus
                        Accessible.name: modelData.label
                        onClicked: sheet.tab = modelData.id
                        background: Rectangle {
                            radius: Theme.radius - 2
                            color: tabButton.current ? Theme.surface : tabButton.hovered ? Qt.alpha(Theme.text, 0.06) : "transparent"
                            Behavior on color { ColorAnimation { duration: Theme.motionFast } }
                            border.color: tabButton.visualFocus ? Theme.accent : tabButton.current ? Qt.alpha(Theme.border, 0.6) : "transparent"
                        }
                        contentItem: Item {
                            Row {
                                anchors.centerIn: parent
                                spacing: 8
                                Impl.IconImage {
                                    anchors.verticalCenter: parent.verticalCenter
                                    source: "qrc:/qt/qml/Uqbit/icons/" + tabButton.modelData.icon + ".svg"
                                    sourceSize: Qt.size(16, 16)
                                    color: tabButton.current ? Theme.accent : Theme.textMuted
                                }
                                Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: tabButton.modelData.label
                                    color: tabButton.current ? Theme.text : Theme.textMuted
                                    font.family: Theme.fontUi
                                    font.pointSize: Theme.bodySize
                                    font.weight: tabButton.current ? Font.DemiBold : Font.Normal
                                }
                            }
                        }
                    }
                }
            }
        }

        Flickable {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            // Only the open tab decides how far it scrolls.
            contentHeight: pages.children[pages.currentIndex] ? pages.children[pages.currentIndex].implicitHeight : 0
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: scroll.contentHeight > scroll.height + 1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }

            StackLayout {
                id: pages
                width: scroll.width - 12
                currentIndex: sheet.tabs.findIndex(t => t.id === sheet.tab)
                onCurrentIndexChanged: scroll.contentY = 0
                SettingsDownloads { onChanged: (key, value) => sheet.set(key, value) }
                SettingsCategories {}
                SettingsScan { onChanged: (key, value) => sheet.set(key, value) }
                SettingsTrackers { onChanged: (key, value) => sheet.set(key, value) }
            }
        }
    }
}
