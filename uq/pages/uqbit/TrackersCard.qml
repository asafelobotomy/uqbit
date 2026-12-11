// The Trackers card of uQbit's uQ Settings page: the named public tracker lists, links to
// others (up to 10), and whether the torrents already in the list are kept in sync too.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.uq.settings
import "logic.js" as Logic

SettingsCard {
    id: card
    property var page
    title: "Tracker lists"
    iconName: "network-server"
    help: "uQbit downloads these lists every day and gives their trackers to your public torrents, so they find more peers. Private torrents keep only their own trackers."

    readonly property var sources: Logic.trackerSources(card.page.status)

    Repeater {
        model: card.sources
        delegate: SwitchRow {
            required property var modelData
            Layout.fillWidth: true
            settingId: "tracker_sources"
            label: modelData.title
            iconName: "network-server"
            help: modelData.about
            highlight: card.page.highlight
            value: modelData.on === true
            enabled: card.page.ready
            onChosen: v => card.page.setKey("tracker_sources", Logic.toggleTrackerSource(card.sources, modelData.id, v))
        }
    }
    SwitchRow {
        settingId: "trackers_existing"
        label: "Sync the torrents already in the list"
        iconName: "view-refresh"
        help: "They get the lists' trackers too, and lose the ones a list has dropped (unless that tracker is working for them)."
        highlight: card.page.highlight
        value: card.page.value("trackers_existing") === true
        enabled: card.page.ready
        onChosen: v => card.page.setKey("trackers_existing", Logic.boolArg(v))
    }

    readonly property string value: card.page.value("tracker_lists") || ""
    readonly property var typed: Logic.addTrackerList(card.value, field.text)

    Repeater {
        model: Logic.trackerUrls(card.value)
        delegate: SettingRow {
            required property string modelData
            Layout.fillWidth: true
            settingId: "tracker_lists"
            label: modelData
            iconName: "text-x-generic"
            highlight: card.page.highlight
            QQC2.Button {
                text: "Remove"
                enabled: card.page.workingKey === ""
                onClicked: card.page.setKey("tracker_lists", Logic.removeTrackerList(card.value, modelData))
            }
        }
    }
    SettingRow {
        settingId: "tracker_lists"
        label: "Add a list by its link"
        iconName: "list-add"
        highlight: card.page.highlight
        QQC2.TextField {
            id: field
            objectName: "tracker-list-field"
            placeholderText: "https://…/trackers_best.txt"
            Layout.preferredWidth: 260
            onAccepted: add.clicked()
        }
        QQC2.Button {
            id: add
            objectName: "tracker-list-add"
            text: "Add"
            enabled: card.page.workingKey === "" && card.typed !== null
            onClicked: {
                card.page.setKey("tracker_lists", card.typed);
                field.text = "";
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        UqLabel {
            text: Logic.trackersLine(card.page.status)
            color: card.page.mutedColor
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        QQC2.Button {
            text: "Update now"
            visible: Logic.trackerUrls(card.value).length > 0 || card.sources.some(s => s.on)
            enabled: card.page.workingKey === ""
            onClicked: card.page.action("trackers-update", "tracker_lists")
        }
    }
    UqLabel {
        visible: text !== ""
        text: card.page.notes["tracker_lists"] || ""
        color: card.page.errorColor
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
}
