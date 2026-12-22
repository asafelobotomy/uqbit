import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqbit

// Settings › Virus scan: what scans finished downloads, and what happens on a threat.
ColumnLayout {
    id: page
    signal changed(string key, var value)
    spacing: 16

    readonly property string kind: App.scanner.kind || ""
    readonly property int threats: Object.values(App.scans).filter(s => s.verdict === "threat").length

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: status.implicitHeight + 20
        radius: Theme.radius
        readonly property color tone: page.kind === "" ? Theme.warning : page.threats > 0 ? Theme.error
                                      : App.settings.scan_downloads === true ? Theme.success : Theme.textMuted
        color: Qt.alpha(tone, 0.1)
        border.color: Qt.alpha(tone, 0.4)
        RowLayout {
            id: status
            anchors.fill: parent
            anchors.margins: 10
            anchors.leftMargin: 14
            spacing: 12
            Impl.IconImage {
                source: "qrc:/qt/qml/Uqbit/icons/" + (page.kind === "" || App.settings.scan_downloads !== true ? "shield-off" : "shield") + ".svg"
                sourceSize: Qt.size(26, 26)
                color: parent.parent.tone
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    textFormat: Text.PlainText
                    Layout.fillWidth: true
                    text: page.kind === "" ? qsTr("No virus scanner is installed")
                          : page.kind === "oysterav" ? qsTr("Scanned by oysterAV")
                          : qsTr("Scanned by ClamAV")
                    wrapMode: Text.Wrap
                    color: Theme.text
                    font.family: Theme.fontUi
                    font.pointSize: Theme.bodySize
                    font.weight: Font.DemiBold
                }
                Label {
                    textFormat: Text.PlainText
                    Layout.fillWidth: true
                    text: page.kind === "" ? qsTr("Install oysterAV (or ClamAV) and finished downloads are scanned.")
                          : page.threats > 0 ? (page.threats === 1 ? qsTr("1 download has a threat. Its torrent says which.") : qsTr("%1 downloads have a threat. Each torrent says which.").arg(page.threats))
                          : page.kind === "clamav" ? qsTr("oysterAV isn't installed, so uQbit uses ClamAV by itself.")
                          : qsTr("uQ's antivirus. What to do with a threat is chosen in oysterAV.")
                    wrapMode: Text.Wrap
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
            }
        }
    }

    SettingRow {
        key: "scan_downloads"
        title: qsTr("Scan finished downloads")
        detail: qsTr("Each download is scanned when it completes, even with this window closed. uQbit only looks: it never deletes or moves a file.")
        ThemedSwitch {
            checked: App.settings.scan_downloads === true
            Accessible.name: qsTr("Scan finished downloads")
            onToggled: page.changed("scan_downloads", checked)
        }
    }
    SettingRow {
        key: "when_threat"
        defaultText: qsTr("On")
        title: qsTr("Stop a torrent with a threat")
        detail: qsTr("So an infected download isn't shared on. Off: uQbit only tells you.")
        enabled: App.settings.scan_downloads === true
        opacity: enabled ? 1 : 0.5
        ThemedSwitch {
            checked: App.settings.when_threat === "stop"
            Accessible.name: qsTr("Stop a torrent with a threat")
            onToggled: page.changed("when_threat", checked ? "stop" : "warn")
        }
    }
    Label {
        textFormat: Text.PlainText
        Layout.fillWidth: true
        text: qsTr("A torrent's panel shows what its scan said and can scan it again.")
        wrapMode: Text.Wrap
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }
}
