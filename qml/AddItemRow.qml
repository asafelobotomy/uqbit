import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqbit
import "logic.js" as Logic
import "filetree.js" as Tree

// One torrent in the add sheet: its name, what's known of it (size, files, seeds and leeches,
// whether its files are still coming from peers), its category, and a button to leave it out.
// Clicking it shows its contents below the list.
Rectangle {
    id: entry
    required property var modelData
    required property int index
    /// Picked: its contents show below the list. `now`: seconds, ticking while files arrive.
    property bool current: false
    property real now: 0
    signal picked()

    readonly property var sum: Tree.summary(modelData.files || [], modelData.priorities || [])
    readonly property string metaText: Tree.metaLine(modelData, now)
    readonly property string swarm: Tree.swarmLine(modelData)

    width: ListView.view ? ListView.view.width - ListView.view.ScrollBar.vertical.room : 400
    height: itemRow.implicitHeight + 16
    radius: Theme.radius
    color: current ? Theme.selectFill : hover.hovered ? Theme.hoverFill : Theme.surfaceAlt
    border.color: current ? Theme.selectFrame : "transparent"
    HoverHandler { id: hover }
    UqTapArea {
        objectName: "addItemTap"
        anchors.fill: parent
        name: entry.modelData.name || qsTr("Torrent")
        onActivated: entry.picked()
    }

    RowLayout {
        id: itemRow
        anchors.fill: parent
        anchors.margins: 8
        anchors.leftMargin: 12
        spacing: 10
        Item {
            implicitWidth: 20
            implicitHeight: 20
            Impl.IconImage {
                anchors.fill: parent
                visible: !busy.running
                source: "qrc:/qt/qml/Uqbit/icons/" + (entry.modelData.ok ? "magnet" : "error") + ".svg"
                sourceSize: Qt.size(20, 20)
                color: !entry.modelData.ok ? Theme.error : entry.current ? Theme.selectText : Theme.accent
            }
            Spinner {
                id: busy
                anchors.fill: parent
                running: entry.modelData.ok && entry.modelData.meta === "fetching"
                tone: entry.current ? Theme.selectText : Theme.accent
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Label {
                Layout.fillWidth: true
                visible: !rename.visible
                text: entry.modelData.rename || entry.modelData.name || (entry.modelData.kind === "magnet" ? qsTr("Magnet link") : entry.modelData.input)
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                color: entry.current ? Theme.selectText : Theme.text
                font.family: Theme.fontUi
                font.pointSize: Theme.bodySize
            }
            ThemedField {
                id: rename
                objectName: "renameField"
                Layout.fillWidth: true
                visible: false
                Accessible.name: qsTr("Name in your list")
                function done(keep) {
                    if (keep)
                        App.setPendingName(entry.index, text);
                    visible = false;
                }
                onAccepted: done(true)
                Keys.onEscapePressed: done(false)
                onActiveFocusChanged: if (!activeFocus && visible) done(true)
            }
            Label {
                objectName: "itemLine"
                Layout.fillWidth: true
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: !entry.modelData.ok ? entry.modelData.error
                      : entry.metaText !== "" && entry.modelData.meta === "fetching" ? entry.metaText
                      : entry.modelData.meta === "ready" && (entry.modelData.files || []).length > 0
                        ? (Logic.bytes(entry.sum.chosenSize) + (entry.sum.chosen < entry.sum.count ? " " + qsTr("of %1").arg(Logic.bytes(entry.sum.size)) : "")
                           + " · " + (entry.sum.chosen < entry.sum.count ? qsTr("%1 of %2 files").arg(entry.sum.chosen).arg(entry.sum.count)
                                      : entry.sum.count === 1 ? qsTr("1 file") : qsTr("%1 files").arg(entry.sum.count))
                           + (entry.modelData.private ? " · " + qsTr("private") : ""))
                      : Number(entry.modelData.size) > 0 ? qsTr("About %1, as %2 lists it").arg(Logic.bytes(entry.modelData.size)).arg(entry.modelData.source || qsTr("the link"))
                      : entry.metaText
                color: entry.modelData.ok ? (entry.current ? Theme.selectText : Theme.textMuted) : Theme.error
                font.family: Theme.fontUi
                font.pointSize: Theme.smallSize
            }
            Label {
                objectName: "swarmLine"
                Layout.fillWidth: true
                visible: entry.swarm !== "" && entry.modelData.ok
                text: entry.swarm
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: Number(entry.modelData.seeds) > 0 ? Theme.success : Theme.warning
                font.family: Theme.fontUi
                font.pointSize: Theme.smallSize
            }
        }
        UqCopy {
            objectName: "itemCopy"
            copyText: entry.modelData.ok ? "" : (entry.modelData.name || entry.modelData.input || "") + ": " + entry.modelData.error
        }
        IconButton {
            objectName: "renameItem"
            tint: entry.current ? Theme.selectText : Theme.text
            ring: entry.current ? Theme.selectText : Theme.accent
            visible: entry.modelData.ok && !rename.visible
            size: 30
            iconName: "edit"
            tip: qsTr("Call it something else in your list (its files keep their names)")
            onClicked: {
                rename.text = entry.modelData.rename || entry.modelData.name || "";
                rename.visible = true;
                rename.forceActiveFocus();
                rename.selectAll();
            }
        }
        CategoryPicker {
            visible: entry.modelData.ok
            implicitWidth: 140
            category: entry.modelData.category || ""
            onPicked: c => App.setPendingCategory(entry.index, c)
        }
        IconButton {
            objectName: "dropItem"
            tint: entry.current ? Theme.selectText : Theme.text
            ring: entry.current ? Theme.selectText : Theme.accent
            size: 30
            iconName: "close"
            tip: qsTr("Leave this one out")
            onClicked: App.dropPending(entry.index)
        }
    }
}
