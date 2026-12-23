import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit

// How the add sheet's torrents download: their place in the queue, whether each gets a folder
// of its own, pieces in order, first and last pieces first. `reset()` when the sheet opens.
Flow {
    id: how
    objectName: "addOptions"
    spacing: 14
    readonly property bool first: queue.currentIndex === 1
    /// "" as the torrent has it, "folder" always its own folder, "loose" never one.
    readonly property string layout: ["", "folder", "loose"][Math.max(0, folders.currentIndex)]
    readonly property alias sequential: sequential.checked
    readonly property alias firstLast: firstLast.checked
    function reset() {
        queue.currentIndex = 0;
        folders.currentIndex = 0;
        sequential.checked = false;
        firstLast.checked = false;
    }

    component Box: UqCombo {
        id: box
        implicitHeight: 30
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
        background: Rectangle {
            color: Theme.bg
            radius: Theme.radius
            border.color: box.visualFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
        }
        contentItem: Label {
            textFormat: Text.PlainText
            leftPadding: 10
            text: box.displayText
            color: Theme.text
            font: box.font
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
    }
    component Caption: Label {
        textFormat: Text.PlainText
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }

    RowLayout {
        spacing: 8
        Caption { text: qsTr("Queue") }
        Box {
            id: queue
            objectName: "queueBox"
            Layout.preferredWidth: 170
            model: [qsTr("After the others"), qsTr("First in line")]
            Accessible.name: qsTr("Place in the download queue")
        }
    }
    RowLayout {
        spacing: 8
        Caption { text: qsTr("Folder") }
        Box {
            id: folders
            objectName: "layoutBox"
            Layout.preferredWidth: 210
            model: [qsTr("As the torrent has it"), qsTr("Always a folder of its own"), qsTr("No folder, files loose")]
            Accessible.name: qsTr("Whether the files get a folder of their own")
            ToolTip.visible: hovered && !popup.visible
            ToolTip.delay: 600
            ToolTip.text: qsTr("A torrent of one loose file can get a folder named after it, and a torrent's own folder can be left out")
        }
    }
    ThemedCheck {
        id: sequential
        objectName: "sequential"
        text: qsTr("In order, to play while it downloads")
        font.pointSize: Theme.smallSize
    }
    ThemedCheck {
        id: firstLast
        objectName: "firstLast"
        text: qsTr("First and last pieces first")
        font.pointSize: Theme.smallSize
        ToolTip.visible: hovered
        ToolTip.delay: 600
        ToolTip.text: qsTr("Lets most players show a video's length and a preview early")
    }
}
