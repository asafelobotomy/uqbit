import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit
import "logic.js" as Logic

// One torrent's own limits: its download and upload speed, and when it stops seeding. What's
// left "As in Settings" follows Settings › Transfers.
Popup {
    id: dialog
    property string hash
    property string name
    property var limits: ({})

    function ask(h, n) {
        hash = h;
        name = n;
        limits = App.limitsOf(h);
        down.text = limits.download > 0 ? String(limits.download) : "";
        up.text = limits.upload > 0 ? String(limits.upload) : "";
        ratioMode.currentIndex = limits.ratio >= 0 ? 2 : limits.ratio === -1 ? 1 : 0;
        ratio.text = limits.ratio >= 0 ? String(Math.round(limits.ratio * 100) / 100) : "";
        timeMode.currentIndex = limits.minutes >= 0 ? 2 : limits.minutes === -1 ? 1 : 0;
        minutes.text = limits.minutes >= 0 ? String(limits.minutes) : "";
        action.currentIndex = Math.max(0, ["default", "stop", "remove"].indexOf(limits.action));
        open();
    }
    function number(text, max) {
        const n = parseFloat(String(text).trim());
        return isFinite(n) && n >= 0 ? Math.min(n, max) : 0;
    }
    readonly property bool ratioOk: ratioMode.currentIndex !== 2 || /^\d{1,3}(\.\d{1,2})?$/.test(ratio.text.trim())
    readonly property bool minutesOk: timeMode.currentIndex !== 2 || /^\d{1,6}$/.test(minutes.text.trim())

    modal: true
    focus: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(600, parent ? parent.width - 40 : 600)
    padding: 20
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius + 2
        border.color: Theme.border
    }

    component Caption: Label {
        Layout.preferredWidth: 150
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
        wrapMode: Text.Wrap
    }
    component Unit: Label {
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            text: qsTr("Limits for “%1”").arg(dialog.name)
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            color: Theme.text
            font.family: Theme.fontUi
            font.pointSize: Theme.bodySize + 2
            font.weight: Font.DemiBold
        }
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: qsTr("Empty speed fields mean no limit of its own; the limits in Settings still apply to all torrents together.")
            color: Theme.textMuted
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        RowLayout {
            spacing: 10
            Caption { text: qsTr("Download at most") }
            ThemedField {
                id: down
                objectName: "limitDown"
                Layout.preferredWidth: 110
                placeholderText: qsTr("No limit")
                validator: IntValidator { bottom: 0; top: 1000000 }
            }
            Unit { text: qsTr("KiB/s") }
        }
        RowLayout {
            spacing: 10
            Caption { text: qsTr("Upload at most") }
            ThemedField {
                id: up
                objectName: "limitUp"
                Layout.preferredWidth: 110
                placeholderText: qsTr("No limit")
                validator: IntValidator { bottom: 0; top: 1000000 }
            }
            Unit { text: qsTr("KiB/s") }
        }
        RowLayout {
            spacing: 10
            Caption { text: qsTr("Stop seeding at ratio") }
            UqCombo {
                id: ratioMode
                objectName: "ratioMode"
                Layout.preferredWidth: 160
                model: [qsTr("As in Settings"), qsTr("Never"), qsTr("This ratio")]
            }
            ThemedField {
                id: ratio
                objectName: "ratioField"
                visible: ratioMode.currentIndex === 2
                Layout.preferredWidth: 80
                placeholderText: "2"
            }
        }
        RowLayout {
            spacing: 10
            Caption { text: qsTr("Seed for at most") }
            UqCombo {
                id: timeMode
                objectName: "timeMode"
                Layout.preferredWidth: 160
                model: [qsTr("As in Settings"), qsTr("No limit"), qsTr("This long")]
            }
            ThemedField {
                id: minutes
                objectName: "minutesField"
                visible: timeMode.currentIndex === 2
                Layout.preferredWidth: 80
                placeholderText: "1440"
                validator: IntValidator { bottom: 0; top: 525600 }
            }
            Unit {
                visible: timeMode.currentIndex === 2
                text: minutes.text !== "" ? qsTr("min (%1)").arg(Logic.minutesWords(minutes.text)) : qsTr("min")
            }
        }
        RowLayout {
            spacing: 10
            Caption { text: qsTr("Then") }
            UqCombo {
                id: action
                objectName: "shareAction"
                Layout.preferredWidth: 260
                model: [qsTr("As in Settings"), qsTr("Stop it"), qsTr("Remove it from the list (keep files)")]
            }
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            PillButton {
                text: qsTr("Cancel")
                onClicked: dialog.close()
            }
            PillButton {
                objectName: "limitsSave"
                primary: true
                enabled: dialog.ratioOk && dialog.minutesOk
                text: qsTr("Save")
                onClicked: {
                    App.setLimits(dialog.hash, {
                        download: Math.round(dialog.number(down.text, 1000000)),
                        upload: Math.round(dialog.number(up.text, 1000000)),
                        ratio: ratioMode.currentIndex === 2 ? dialog.number(ratio.text, 999) : ratioMode.currentIndex === 1 ? -1 : -2,
                        minutes: timeMode.currentIndex === 2 ? Math.round(dialog.number(minutes.text, 525600)) : timeMode.currentIndex === 1 ? -1 : -2,
                        action: ["default", "stop", "remove"][action.currentIndex]
                    });
                    dialog.close();
                }
            }
        }
    }
}
