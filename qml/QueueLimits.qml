import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit
import "logic.js" as Logic

// Details: the torrent's place in the queue (move it, or start it now) and its own limits.
ColumnLayout {
    id: box
    property var t: ({})
    property var limits: ({})
    signal limitsRequested()
    spacing: 6

    RowLayout {
        objectName: "queueRow"
        Layout.fillWidth: true
        spacing: 4
        visible: box.t.queue > 0 || box.t.forced
        Label {
            textFormat: Text.PlainText
            Layout.preferredWidth: 96
            text: qsTr("Queue")
            color: Theme.textMuted
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            text: box.t.forced ? qsTr("Skips the queue") : qsTr("#%1 in line").arg(box.t.queue)
            color: Theme.text
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        IconButton { size: 26; iconName: "top"; tip: qsTr("First in the queue"); visible: !box.t.forced; onClicked: App.moveInQueue([App.selected], "top") }
        IconButton { size: 26; iconName: "up"; tip: qsTr("Up in the queue"); visible: !box.t.forced; onClicked: App.moveInQueue([App.selected], "up") }
        IconButton { size: 26; iconName: "down"; tip: qsTr("Down in the queue"); visible: !box.t.forced; onClicked: App.moveInQueue([App.selected], "down") }
        IconButton { size: 26; iconName: "bottom"; tip: qsTr("Last in the queue"); visible: !box.t.forced; onClicked: App.moveInQueue([App.selected], "bottom") }
        IconButton {
            objectName: "forceStart"
            size: 26
            iconName: box.t.forced ? "stop" : "play"
            active: box.t.forced
            tip: box.t.forced ? qsTr("Back in the queue") : qsTr("Start now, skip the queue")
            onClicked: App.setForceStart([App.selected], !box.t.forced)
        }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        Label {
            textFormat: Text.PlainText
            Layout.preferredWidth: 96
            text: qsTr("Limits")
            color: Theme.textMuted
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        Label {
            textFormat: Text.PlainText
            objectName: "limitsLine"
            Layout.fillWidth: true
            text: Logic.limitsLine(box.limits)
            wrapMode: Text.Wrap
            color: Theme.text
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        IconButton {
            objectName: "limitsButton"
            size: 26
            iconName: "slow"
            tip: qsTr("Change its limits")
            onClicked: box.limitsRequested()
        }
    }
}
