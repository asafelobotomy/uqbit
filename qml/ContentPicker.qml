import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqbit
import "logic.js" as Logic
import "filetree.js" as Tree

// What's in a torrent waiting in the add sheet: its folders and files with their sizes, a tick
// for each (folders tick everything in them) and a priority (Skip, Normal, High, Maximum).
// Changes go to App.setPendingPriority; nothing downloads until the sheet's Add.
ColumnLayout {
    id: picker
    /// The waiting torrent (an App.pending entry) and its place in App.pending.
    property var item: ({})
    property int itemIndex: -1
    /// Folders opened or closed by hand, by path.
    property var open: ({})
    onItemIndexChanged: { open = {}; filter.text = ""; }
    spacing: 8

    readonly property var files: item.files || []
    readonly property var prios: item.priorities || []
    readonly property var sum: Tree.summary(files, prios)
    readonly property var rows: Tree.rows(files, prios, open, filter.text, bySize)
    readonly property var kinds: Tree.kindList(files, prios)
    /// The largest first (else by name).
    property bool bySize: false

    function setPrio(list, value) { App.setPendingPriority(itemIndex, list, value); }
    function toggleOpen(path, now) {
        const o = Object.assign({}, open);
        o[path] = !now;
        open = o;
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        Label {
            textFormat: Text.PlainText
            objectName: "contentSummary"
            Layout.fillWidth: true
            text: (picker.sum.chosen === picker.sum.count
                   ? (picker.sum.count === 1 ? qsTr("1 file") : qsTr("All %1 files").arg(picker.sum.count))
                   : qsTr("%1 of %2 files").arg(picker.sum.chosen).arg(picker.sum.count))
                  + " · " + (picker.sum.chosen === picker.sum.count ? Logic.bytes(picker.sum.size)
                             : qsTr("%1 of %2").arg(Logic.bytes(picker.sum.chosenSize)).arg(Logic.bytes(picker.sum.size)))
                  + (picker.item.files_complete === false ? " · " + qsTr("too many files to pick from here") : "")
            color: picker.sum.chosen === 0 ? Theme.error : Theme.text
            elide: Text.ElideRight
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        ThemedField {
            id: filter
            objectName: "contentFilter"
            visible: picker.files.length > 8
            Layout.preferredWidth: 170
            placeholderText: qsTr("Find a file")
            font.pointSize: Theme.smallSize
        }
        PillButton {
            objectName: "sortFiles"
            visible: picker.files.length > 2
            implicitHeight: 30
            text: picker.bySize ? qsTr("Largest first") : qsTr("By name")
            ToolTip.visible: hovered
            ToolTip.delay: 600
            ToolTip.text: qsTr("The order of the files: by name, or the largest first")
            onClicked: picker.bySize = !picker.bySize
        }
        PillButton {
            objectName: "pickAll"
            implicitHeight: 30
            text: qsTr("All")
            enabled: picker.item.files_complete !== false
            onClicked: picker.setPrio(picker.files.map(f => f.index), 1)
        }
        PillButton {
            objectName: "pickNone"
            implicitHeight: 30
            text: qsTr("None")
            enabled: picker.item.files_complete !== false
            onClicked: picker.setPrio(picker.files.map(f => f.index), 0)
        }
    }

    // One chip per kind of file: a click ticks or unticks all of that kind.
    Flow {
        objectName: "kindChips"
        Layout.fillWidth: true
        visible: picker.kinds.length > 1 && picker.item.files_complete !== false
        spacing: 6
        Repeater {
            model: picker.kinds
            AbstractButton {
                id: chip
                required property var modelData
                readonly property bool all: modelData.state === 2
                hoverEnabled: true
                implicitHeight: 26
                implicitWidth: chipText.implicitWidth + 22
                Accessible.name: chipText.text
                Accessible.checkable: true
                Accessible.checked: modelData.state === 2
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: chip.all ? qsTr("Skip these") : qsTr("Download these")
                onClicked: picker.setPrio(modelData.state === 2 ? modelData.files
                                          : modelData.files.filter(i => Tree.prioOf(picker.prios, i) === 0),
                                          modelData.state === 2 ? 0 : 1)
                background: Rectangle {
                    radius: height / 2
                    color: chip.modelData.state === 2 ? Theme.selectFill : chip.hovered ? Theme.hoverFill : Theme.surfaceAlt
                    border.color: chip.modelData.state > 0 ? Theme.selectFrame : Qt.alpha(Theme.border, 0.6)
                }
                contentItem: Label {
                    id: chipText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    textFormat: Text.PlainText
                    text: qsTr(chip.modelData.label) + " · " + chip.modelData.count + " · " + Logic.bytes(chip.modelData.size)
                    color: chip.modelData.state === 2 ? Theme.selectText : chip.modelData.state === 1 ? Theme.text : Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
            }
        }
    }

    Label {
        textFormat: Text.PlainText
        objectName: "skipNote"
        Layout.fillWidth: true
        visible: (picker.item.skipped_names || 0) > 0
        text: (picker.item.skipped_names === 1 ? qsTr("1 file is set to Skip by your skip list")
                                                : qsTr("%1 files are set to Skip by your skip list").arg(picker.item.skipped_names))
              + qsTr(" (Settings › Downloads). Tick one to download it anyway.")
        wrapMode: Text.Wrap
        color: Theme.warning
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }

    ListView {
        id: list
        objectName: "contentList"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: Math.min(contentHeight, 110)
        Layout.preferredHeight: Math.min(contentHeight, 480)
        Layout.maximumHeight: Math.min(contentHeight, 480)
        clip: true
        model: picker.rows
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: UqScrollBar {}
        delegate: Rectangle {
            id: row
            required property var modelData
            width: ListView.view.width - Math.max(6, ListView.view.ScrollBar.vertical.room)
            height: 34
            radius: Theme.radius
            color: rowHover.hovered ? Theme.hoverFill : "transparent"
            HoverHandler { id: rowHover }
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 6 + row.modelData.depth * 18
                anchors.rightMargin: 4
                spacing: 6
                IconButton {
                    size: 22
                    iconName: "chevron"
                    tip: row.modelData.open ? qsTr("Close the folder") : qsTr("Open the folder")
                    visible: row.modelData.dir
                    rotation: row.modelData.open ? 0 : -90
                    onClicked: picker.toggleOpen(row.modelData.path, row.modelData.open)
                }
                Item { implicitWidth: 22; visible: !row.modelData.dir && filter.text === "" && row.modelData.depth >= 0 }
                ThemedCheck {
                    objectName: "fileCheck"
                    enabled: picker.item.files_complete !== false
                    checkState: row.modelData.state === 2 ? Qt.Checked : row.modelData.state === 1 ? Qt.PartiallyChecked : Qt.Unchecked
                    nextCheckState: () => checkState
                    onClicked: picker.setPrio(row.modelData.files, row.modelData.state === 2 ? 0 : 1)
                    Accessible.name: row.modelData.name
                }
                Impl.IconImage {
                    source: "qrc:/qt/qml/Uqbit/icons/" + (row.modelData.dir ? "folder" : "file") + ".svg"
                    sourceSize: Qt.size(16, 16)
                    color: row.modelData.state > 0 ? Theme.accent : Theme.textMuted
                }
                Label {
                    Layout.fillWidth: true
                    text: row.modelData.name
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    color: row.modelData.state > 0 ? Theme.text : Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
                Label {
                    textFormat: Text.PlainText
                    text: row.modelData.state === 1 ? qsTr("%1 of %2").arg(Logic.bytes(row.modelData.chosenSize)).arg(Logic.bytes(row.modelData.size))
                                                    : Logic.bytes(row.modelData.size)
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
                UqCombo {
                    id: prio
                    objectName: "filePriority"
                    enabled: picker.item.files_complete !== false
                    implicitHeight: 28
                    Layout.preferredWidth: 112
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                    model: Tree.priorities.map(p => qsTr(p.label))
                    currentIndex: Tree.priorities.findIndex(p => p.value === row.modelData.prio)
                    displayText: currentIndex < 0 ? qsTr("Mixed") : currentText
                    onActivated: i => picker.setPrio(row.modelData.files, Tree.priorities[i].value)
                    Accessible.name: qsTr("Priority of %1").arg(row.modelData.name)
                    background: Rectangle {
                        color: Theme.bg
                        radius: Theme.radius
                        border.color: prio.visualFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
                    }
                    contentItem: Label {
                        textFormat: Text.PlainText
                        leftPadding: 10
                        text: prio.displayText
                        color: row.modelData.prio === 0 ? Theme.textMuted : row.modelData.prio >= 6 ? Theme.accent : Theme.text
                        font: prio.font
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
        }
    }
}
