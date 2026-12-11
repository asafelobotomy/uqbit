// The Speed card of uQbit's uQ Settings page: the usual limits, slow mode's limits (the
// engine's alternative speed limits) and when slow mode turns on by itself.
import QtQuick
import QtQuick.Layouts
import org.uq.settings
import "logic.js" as Logic

SettingsCard {
    id: card
    property var page
    title: "Speed"
    iconName: "speedometer"
    help: "0 means no limit. Slow mode is uQbit's speed button: it swaps these limits for the slow ones."

    NumberRow {
        page: card.page
        key: "download_limit"
        label: "Download limit (KiB/s)"
        iconName: "go-down"
        after: Logic.limitLabel(card.page.value("download_limit"))
    }
    NumberRow {
        page: card.page
        key: "upload_limit"
        label: "Upload limit (KiB/s)"
        iconName: "go-up"
        after: Logic.limitLabel(card.page.value("upload_limit"))
    }
    NumberRow {
        page: card.page
        key: "slow_download_limit"
        label: "Slow mode download (KiB/s)"
        iconName: "go-down"
        after: Logic.limitLabel(card.page.value("slow_download_limit"))
    }
    NumberRow {
        page: card.page
        key: "slow_upload_limit"
        label: "Slow mode upload (KiB/s)"
        iconName: "go-up"
        after: Logic.limitLabel(card.page.value("slow_upload_limit"))
    }
    SwitchRow {
        settingId: "slow_schedule"
        label: "Turn on slow mode by itself"
        iconName: "chronometer"
        highlight: card.page.highlight
        value: card.page.value("slow_schedule") === true
        enabled: card.page.ready
        onChosen: v => card.page.setKey("slow_schedule", Logic.boolArg(v))
        HelpTip { tip: "For example slow during the working day, full speed at night." }
    }
    TextRow {
        visible: card.page.value("slow_schedule") === true
        page: card.page
        key: "slow_from"
        label: "From"
        iconName: "appointment-new"
        placeholder: "08:00"
        fieldWidth: 90
        clean: Logic.cleanClock
    }
    TextRow {
        visible: card.page.value("slow_schedule") === true
        page: card.page
        key: "slow_to"
        label: "Until"
        iconName: "chronometer-pause"
        placeholder: "20:00"
        fieldWidth: 90
        clean: Logic.cleanClock
    }
    SettingRow {
        visible: card.page.value("slow_schedule") === true
        settingId: "slow_days"
        label: "On"
        iconName: "view-calendar"
        highlight: card.page.highlight
        UqComboBox {
            objectName: "slow_days-combo"
            readonly property var values: ["every_day", "weekdays", "weekends", "monday", "tuesday",
                                           "wednesday", "thursday", "friday", "saturday", "sunday"]
            model: ["Every day", "Weekdays", "Weekends", "Mondays", "Tuesdays", "Wednesdays",
                    "Thursdays", "Fridays", "Saturdays", "Sundays"]
            currentIndex: Math.max(0, values.indexOf(card.page.value("slow_days") || "every_day"))
            enabled: card.page.ready
            onActivated: i => {
                if (values[i] !== card.page.value("slow_days"))
                    card.page.setKey("slow_days", values[i]);
            }
        }
    }
    UqLabel {
        text: Logic.slowLine(card.page.config)
        color: card.page.mutedColor
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
}
