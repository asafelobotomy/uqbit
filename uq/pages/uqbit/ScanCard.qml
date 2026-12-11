// The Virus scan card of uQbit's uQ Settings page: finished downloads are scanned with
// oysterAV, or with ClamAV when oysterAV isn't installed.
import QtQuick
import QtQuick.Layouts
import org.uq.settings
import "logic.js" as Logic

SettingsCard {
    id: card
    property var page
    title: "Virus scan"
    iconName: "security-high"
    help: "uQbit only looks: it never deletes or moves a file. What to do with a threat is chosen in oysterAV."

    SwitchRow {
        settingId: "scan_downloads"
        label: "Scan finished downloads for viruses"
        iconName: "security-high"
        help: "With oysterAV, or with ClamAV when oysterAV isn't installed. Each download is scanned when it completes, even with uQbit's window closed."
        highlight: card.page.highlight
        value: card.page.value("scan_downloads") === true
        enabled: card.page.ready
        onChosen: v => card.page.setKey("scan_downloads", Logic.boolArg(v))
    }
    SwitchRow {
        settingId: "when_threat"
        label: "Stop a torrent with a threat"
        iconName: "media-playback-stop"
        help: "So an infected download isn't shared on. Off: uQbit only tells you."
        highlight: card.page.highlight
        value: card.page.value("when_threat") === "stop"
        enabled: card.page.ready && card.page.value("scan_downloads") === true
        onChosen: v => card.page.setKey("when_threat", v ? "stop" : "warn")
    }
    UqLabel {
        visible: text !== ""
        text: Logic.scanLine(card.page.status)
        color: card.page.mutedColor
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
}
