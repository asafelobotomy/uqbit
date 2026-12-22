import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit

// Settings › Downloads: what happens when a torrent is added, and when it finishes.
ColumnLayout {
    id: page
    signal changed(string key, var value)
    spacing: 16

    SettingRow {
        key: "ask_before_adding"
        title: qsTr("Ask before adding")
        detail: qsTr("Show each torrent, its category and its folder first.")
        ThemedSwitch {
            checked: App.settings.ask_before_adding === true
            Accessible.name: qsTr("Ask before adding")
            onToggled: page.changed("ask_before_adding", checked)
        }
    }
    SettingRow {
        key: "start_added"
        title: qsTr("Start downloading at once")
        detail: qsTr("Off: a new torrent waits until you start it.")
        ThemedSwitch {
            checked: App.settings.start_added === true
            Accessible.name: qsTr("Start downloading at once")
            onToggled: page.changed("start_added", checked)
        }
    }
    SettingRow {
        key: "auto_category"
        title: qsTr("Category from the torrent itself")
        detail: qsTr("uQbit looks at a new torrent's files (or a magnet link's name) and files it under Films, TV, Music, Books, Games, Software or Pictures. You can still pick another when adding.")
        ThemedSwitch {
            checked: App.settings.auto_category === true
            Accessible.name: qsTr("Category from the torrent itself")
            onToggled: page.changed("auto_category", checked)
        }
    }
    SettingRow {
        key: "auto_management"
        title: qsTr("Automatic torrent management")
        detail: qsTr("The category decides the folder: a torrent saves to its category's folder (%1/Films and so on, unless the category has a folder of its own) and moves there when you change its category.").arg(App.prettyFolder(App.downloadFolder()))
        ThemedSwitch {
            checked: App.settings.auto_management === true
            Accessible.name: qsTr("Automatic torrent management")
            onToggled: page.changed("auto_management", checked)
        }
    }
    SettingRow {
        key: "notify_finished"
        title: qsTr("Say when a download finishes")
        detail: qsTr("A desktop notification, even with this window closed.")
        ThemedSwitch {
            checked: App.settings.notify_finished === true
            Accessible.name: qsTr("Say when a download finishes")
            onToggled: page.changed("notify_finished", checked)
        }
    }
    SettingRow {
        key: "skip_files"
        title: qsTr("Skip risky files")
        detail: qsTr("Files whose names match the skip list are set to Skip when a torrent is added: Windows shortcuts and scripts, web shortcuts and .desktop launchers that pose as videos. You can still tick one in the add sheet.")
        ThemedSwitch {
            objectName: "skipFiles"
            checked: App.settings.skip_files === true
            Accessible.name: qsTr("Skip risky files")
            onToggled: page.changed("skip_files", checked)
        }
    }
    RowLayout {
        Layout.fillWidth: true
        visible: App.settings.skip_files === true
        spacing: 8
        ThemedField {
            id: patterns
            objectName: "skipPatterns"
            Layout.fillWidth: true
            text: App.settings.skip_patterns || ""
            placeholderText: "*.lnk, *.scr, *sample*"
            font.pointSize: Theme.smallSize
            onAccepted: page.changed("skip_patterns", text)
            Accessible.name: qsTr("Skip list")
        }
        UqChangedMark {
            on: Theme.tokens.highlightChanged !== false
            changed: (App.settings.skip_patterns || "") !== (App.defaults.skip_patterns || "")
            defaultText: App.defaults.skip_patterns
            settingName: qsTr("Skip list")
            accent: Theme.accent
            radius: Theme.radius
            onPutBack: page.changed("skip_patterns", App.defaults.skip_patterns || "")
        }
        PillButton {
            objectName: "skipSave"
            text: qsTr("Save")
            enabled: patterns.text !== (App.settings.skip_patterns || "")
            onClicked: page.changed("skip_patterns", patterns.text)
        }
    }
    Label {
        textFormat: Text.PlainText
        Layout.fillWidth: true
        visible: App.settings.skip_files === true
        text: qsTr("Names separated by commas; * matches anything and ? one character. A folder that matches is skipped whole.")
        wrapMode: Text.Wrap
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }
    Label {
        textFormat: Text.PlainText
        Layout.fillWidth: true
        Layout.topMargin: 4
        text: qsTr("Folders, speed limits, slow mode, the queue, seeding and startup are on the Torrents page of uQ Settings.")
        wrapMode: Text.Wrap
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }
}
