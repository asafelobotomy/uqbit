import QtQuick
import QtQuick.Controls
import Uqbit
import "results.js" as Results

// Where the results came from, best source first (the recommended one starred): a chip narrows
// the list to one source.
Flow {
    id: strip
    objectName: "sourceStrip"
    property var sources: []
    property string picked
    signal pick(string id)
    visible: sources.length > 1
    spacing: 6
    Repeater {
        model: [{ id: "", all: true }].concat(strip.sources)
        AbstractButton {
            id: chip
            required property var modelData
            readonly property bool picked: strip.picked === modelData.id
            hoverEnabled: true
            implicitHeight: 28
            implicitWidth: chipText.implicitWidth + 22
            Accessible.name: chipText.text
            onClicked: strip.pick(modelData.id)
            ToolTip.visible: hovered && !!modelData.recommended
            ToolTip.text: qsTr("Recommended: the best seeded results and the fewest dead ones")
            background: Rectangle {
                radius: height / 2
                color: chip.picked ? Theme.selectFill : chip.hovered ? Theme.hoverFill : Theme.surface
                border.color: chip.picked ? Theme.selectFrame : chip.hovered ? Theme.hoverFrame
                              : chip.modelData.recommended ? Qt.alpha(Theme.accent, 0.7) : Qt.alpha(Theme.border, 0.6)
            }
            contentItem: Label {
                id: chipText
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: chip.modelData.all ? qsTr("All sources (%1)").arg(App.searchResults.length)
                      : (chip.modelData.recommended ? "★ " : "") + Results.sourceLine(chip.modelData)
                textFormat: Text.PlainText
                color: chip.picked ? Theme.selectText : chip.modelData.recommended ? Theme.accent : Theme.text
                font.family: Theme.fontUi
                font.pointSize: Theme.smallSize
            }
        }
    }
}
