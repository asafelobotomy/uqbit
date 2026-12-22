import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqbit
import "logic.js" as Logic

// The left column: add buttons, the filters with their counts, and the totals at the bottom.
Rectangle {
    id: side
    signal addFiles()
    signal addLink()
    signal privacyRequested()
    signal settingsRequested()
    /// "torrents" or "search": which one the main area shows.
    property string view: "torrents"
    signal viewRequested(string view)
    color: Theme.surface

    readonly property var server: App.torrents.server
    readonly property var counts: App.torrents.counts

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 6

        RowLayout {
            Layout.bottomMargin: 10
            spacing: 10
            Image {
                source: "qrc:/qt/qml/Uqbit/icons/uqbit.svg"
                sourceSize: Qt.size(30, 30)
            }
            Label {
                textFormat: Text.PlainText
                text: "uQbit"
                color: Theme.text
                font.family: Theme.fontUi
                font.pointSize: Theme.bodySize + 4
                font.weight: Font.DemiBold
            }
        }

        PillButton {
            Layout.fillWidth: true
            primary: true
            iconName: "add"
            text: qsTr("Open torrent")
            enabled: App.status === "ready"
            onClicked: side.addFiles()
        }
        PillButton {
            Layout.fillWidth: true
            iconName: "magnet"
            text: qsTr("Add magnet link")
            enabled: App.status === "ready"
            onClicked: side.addLink()
        }

        Item { Layout.preferredHeight: 10 }

        Repeater {
            model: Logic.filters
            delegate: AbstractButton {
                id: f
                required property var modelData
                readonly property bool current: side.view === "torrents" && App.torrents.filter === modelData.id
                readonly property int n: side.counts[modelData.id] || 0
                Layout.fillWidth: true
                implicitHeight: 36
                hoverEnabled: true
                focusPolicy: Qt.TabFocus
                Accessible.name: modelData.label
                onClicked: { App.torrents.filter = modelData.id; side.viewRequested("torrents"); }
                background: UqPick {
                    id: pick
                    radius: Theme.radius
                    selected: f.current
                    hovered: f.hovered
                    focused: f.visualFocus
                }
                contentItem: RowLayout {
                    spacing: 10
                    Impl.IconImage {
                        Layout.leftMargin: 8
                        source: "qrc:/qt/qml/Uqbit/icons/" + f.modelData.icon + ".svg"
                        sourceSize: Qt.size(18, 18)
                        color: pick.inkMuted
                    }
                    Label {
                        textFormat: Text.PlainText
                        Layout.fillWidth: true
                        text: f.modelData.label
                        color: f.current ? pick.ink : Theme.textMuted
                        font.family: Theme.fontUi
                        font.pointSize: Theme.bodySize
                        font.weight: f.current ? Font.DemiBold : Font.Normal
                    }
                    Label {
                        textFormat: Text.PlainText
                        Layout.rightMargin: 10
                        visible: f.n > 0
                        text: f.n
                        color: f.current ? pick.inkMuted : f.modelData.id === "error" ? Theme.error : Theme.textMuted
                        font.family: Theme.fontUi
                        font.pointSize: Theme.smallSize
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 6
            Layout.bottomMargin: 6
            implicitHeight: 1
            color: Qt.alpha(Theme.border, 0.5)
        }

        NavButton {
            current: side.view === "search"
            iconName: "search"
            text: qsTr("Search")
            busy: App.searchState === "running"
            onClicked: side.viewRequested("search")
        }
        NavButton {
            iconName: "settings"
            text: qsTr("Settings")
            onClicked: side.settingsRequested()
        }

        Item { Layout.fillHeight: true }

        // Privacy: is the VPN protecting the torrents?
        AbstractButton {
            id: shield
            readonly property var said: Logic.protection(App.protection)
            readonly property color tone: said.level === "ok" ? Theme.success : said.level === "warn" ? Theme.warning : Theme.textMuted
            Layout.fillWidth: true
            implicitHeight: shieldRow.implicitHeight + 16
            hoverEnabled: true
            focusPolicy: Qt.TabFocus
            Accessible.name: said.title
            onClicked: side.privacyRequested()
            background: Rectangle {
                radius: Theme.radius
                color: shield.hovered ? Qt.alpha(shield.tone, 0.16) : Qt.alpha(shield.tone, 0.08)
                Behavior on color { ColorAnimation { duration: Theme.motionFast } }
                border.color: shield.visualFocus ? Theme.accent : Qt.alpha(shield.tone, 0.35)
            }
            contentItem: RowLayout {
                id: shieldRow
                spacing: 8
                Impl.IconImage {
                    Layout.leftMargin: 8
                    source: "qrc:/qt/qml/Uqbit/icons/" + shield.said.icon + ".svg"
                    sourceSize: Qt.size(18, 18)
                    color: shield.tone
                }
                Label {
                    textFormat: Text.PlainText
                    Layout.fillWidth: true
                    Layout.rightMargin: 8
                    text: shield.said.title
                    elide: Text.ElideRight
                    color: Theme.text
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
            }
        }

        // Totals
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: totals.implicitHeight + 20
            radius: Theme.radius
            color: Theme.surfaceAlt
            visible: App.status === "ready"
            ColumnLayout {
                id: totals
                anchors.fill: parent
                anchors.margins: 10
                spacing: 4
                RowLayout {
                    spacing: 6
                    Impl.IconImage { source: "qrc:/qt/qml/Uqbit/icons/down.svg"; sourceSize: Qt.size(14, 14); color: Theme.accent }
                    Label {
                        textFormat: Text.PlainText
                        Layout.fillWidth: true
                        text: Logic.speed(side.server.dl_info_speed) || "0 B/s"
                        color: Theme.text
                        font.family: Theme.fontUi
                        font.pointSize: Theme.smallSize
                    }
                    Impl.IconImage { source: "qrc:/qt/qml/Uqbit/icons/up.svg"; sourceSize: Qt.size(14, 14); color: Theme.success }
                    Label {
                        textFormat: Text.PlainText
                        Layout.fillWidth: true
                        text: Logic.speed(side.server.up_info_speed) || "0 B/s"
                        color: Theme.text
                        font.family: Theme.fontUi
                        font.pointSize: Theme.smallSize
                    }
                    IconButton {
                        objectName: "slowMode"
                        size: 26
                        iconName: "slow"
                        active: side.server.use_alt_speed_limits === true
                        tint: Theme.textMuted
                        tip: active ? qsTr("Slow mode is on: click for full speed")
                                    : qsTr("Slow mode: download and upload at the slow limits in Settings")
                        onClicked: App.setSlowMode(!active)
                    }
                }
                Label {
                    textFormat: Text.PlainText
                    objectName: "slowLine"
                    visible: side.server.use_alt_speed_limits === true
                    text: qsTr("Slow mode: at most %1 down, %2 up").arg(Logic.speed(side.server.dl_rate_limit) || qsTr("any"))
                                                                     .arg(Logic.speed(side.server.up_rate_limit) || qsTr("any"))
                    color: Theme.accent
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                Label {
                    textFormat: Text.PlainText
                    visible: side.server.free_space_on_disk !== undefined
                    text: qsTr("%1 free").arg(Logic.bytes(side.server.free_space_on_disk))
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
                Label {
                    textFormat: Text.PlainText
                    text: side.server.connection_status === "firewalled" ? qsTr("Firewalled: fewer peers can reach you")
                          : side.server.connection_status === "disconnected" ? qsTr("Not connected")
                          : qsTr("qBittorrent %1").arg(App.engineVersion.replace(/^v/, ""))
                    color: side.server.connection_status === "connected" ? Theme.textMuted : Theme.warning
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
            }
        }
    }
}
