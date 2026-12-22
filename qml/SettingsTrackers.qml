import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit
import "logic.js" as Logic

// Settings › Trackers: which public tracker lists uQbit keeps torrents in sync with.
ColumnLayout {
    id: page
    signal changed(string key, var value)
    spacing: 10

    readonly property var t: App.trackers

    Label {
        textFormat: Text.PlainText
        Layout.fillWidth: true
        text: qsTr("Public torrents find more peers with more trackers. uQbit downloads the lists you pick every day and gives their trackers to your public torrents. Private torrents keep only their own.")
        wrapMode: Text.Wrap
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }

    SettingRow {
        title: qsTr("Tracker lists")
        warn: !!page.t.error && !page.t.updating
        detail: Logic.trackersLine(page.t, page.t.updated ? Logic.date(Date.parse(page.t.updated) / 1000) : "")
        PillButton {
            iconName: "refresh"
            text: qsTr("Update now")
            enabled: !page.t.updating && App.status === "ready"
            onClicked: App.updateTrackers()
        }
    }

    Repeater {
        model: page.t.sources
        delegate: Rectangle {
            id: src
            required property var modelData
            Layout.fillWidth: true
            implicitHeight: srcRow.implicitHeight + 16
            radius: Theme.radius
            color: Theme.surfaceAlt
            RowLayout {
                id: srcRow
                anchors.fill: parent
                anchors.margins: 8
                anchors.leftMargin: 12
                spacing: 12
                ThemedCheck {
                    checked: src.modelData.on
                    Accessible.name: src.modelData.title
                    onToggled: App.setTrackerSource(src.modelData.id, checked)
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Label {
                        textFormat: Text.PlainText
                        text: src.modelData.title
                        color: Theme.text
                        font.family: Theme.fontUi
                        font.pointSize: Theme.bodySize
                    }
                    Label {
                        textFormat: Text.PlainText
                        Layout.fillWidth: true
                        text: src.modelData.about
                        wrapMode: Text.Wrap
                        color: Theme.textMuted
                        font.family: Theme.fontUi
                        font.pointSize: Theme.smallSize
                    }
                }
            }
        }
    }

    Label {
        textFormat: Text.PlainText
        Layout.topMargin: 6
        text: qsTr("Other lists")
        color: Theme.text
        font.family: Theme.fontUi
        font.pointSize: Theme.bodySize
        font.weight: Font.DemiBold
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        ThemedField {
            id: custom
            Layout.fillWidth: true
            text: App.settings.tracker_lists || ""
            placeholderText: qsTr("https:// links to more lists, separated by spaces")
            Accessible.name: qsTr("Other tracker lists")
            onEditingFinished: if (text.trim() !== (App.settings.tracker_lists || "")) page.changed("tracker_lists", text.trim())
        }
        UqChangedMark {
            on: Theme.tokens.highlightChanged !== false
            changed: (App.settings.tracker_lists || "") !== (App.defaults.tracker_lists || "")
            defaultText: qsTr("None")
            settingName: qsTr("Other tracker lists")
            accent: Theme.accent
            radius: Theme.radius
            onPutBack: page.changed("tracker_lists", App.defaults.tracker_lists || "")
        }
    }

    SettingRow {
        key: "trackers_existing"
        Layout.topMargin: 6
        title: qsTr("Sync the torrents already in the list")
        detail: qsTr("They get the lists' trackers too, and lose the ones a list has dropped (unless that tracker is working for them). Off: only new torrents get them.")
        ThemedSwitch {
            checked: App.settings.trackers_existing === true
            Accessible.name: qsTr("Sync the torrents already in the list")
            onToggled: page.changed("trackers_existing", checked)
        }
    }
}
