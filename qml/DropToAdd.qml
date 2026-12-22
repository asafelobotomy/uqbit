import QtQuick
import QtQuick.Controls
import Uqbit
import "logic.js" as Logic

// Torrent files and magnet links dropped on the window are added.
DropArea {
    id: area
    signal refused()

    function inputs(drag) {
        return Logic.torrentInputs(drag.urls.map(u => u.toString()).concat([drag.text || ""]));
    }

    keys: ["text/uri-list", "text/plain"]
    onEntered: drag => { hint.visible = area.inputs(drag).length > 0; }
    onExited: hint.visible = false
    onDropped: drop => {
        hint.visible = false;
        const items = area.inputs(drop);
        if (items.length > 0)
            App.openInputs(items);
        else
            area.refused();
    }

    Rectangle {
        id: hint
        anchors.fill: parent
        anchors.margins: 10
        visible: false
        radius: Theme.radius + 4
        color: Qt.alpha(Theme.accent, 0.08)
        border.color: Theme.accent
        border.width: 2
        Label {
            textFormat: Text.PlainText
            anchors.centerIn: parent
            text: qsTr("Drop to add")
            color: Theme.accent
            font.family: Theme.fontUi
            font.pointSize: Theme.headingSize
        }
    }
}
