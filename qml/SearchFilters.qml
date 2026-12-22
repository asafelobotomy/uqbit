import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit
import "results.js" as Results

// Narrowing the results that are already here, without asking the sites again: words the name
// must have (or, with a minus, must not), the fewest seeds, and a size range. The seeds and
// size stay for the next search; the words are for this one.
RowLayout {
    id: bar
    spacing: 8
    /// The words box's text (SearchView clears it for a new search).
    property alias text: words.text
    property int minSeeds: 0
    property string minSize: ""
    property string maxSize: ""
    /// A source is picked in the strip below: Clear lifts that too.
    property bool sourcePicked: false
    signal seedsEdited(int value)
    signal sizeEdited(string min, string max)
    signal cleared()
    function focusWords() { words.forceActiveFocus(); }

    component Small: ThemedField {
        implicitWidth: 58
        font.pointSize: Theme.smallSize
        horizontalAlignment: Text.AlignHCenter
        background: Rectangle {
            implicitHeight: 32
            color: Theme.surface
            radius: Theme.radius
            border.color: parent.activeFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
        }
    }
    component Word: Label {
        textFormat: Text.PlainText
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }

    ThemedField {
        id: words
        objectName: "filterWords"
        Layout.fillWidth: true
        font.pointSize: Theme.smallSize
        placeholderText: qsTr("Filter these results: 1080p -cam \"season 2\"")
        Accessible.name: qsTr("Filter these results")
        Keys.onEscapePressed: text = ""
        background: Rectangle {
            implicitHeight: 32
            color: Theme.surface
            radius: Theme.radius
            border.color: words.activeFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
        }
        ToolTip.visible: hovered && text === ""
        ToolTip.delay: 600
        ToolTip.text: qsTr("Every word must be in the name. A minus in front leaves names with that word out. Quotes keep words together.")
    }
    Word { text: qsTr("Seeds at least") }
    Small {
        objectName: "minSeeds"
        text: bar.minSeeds > 0 ? String(bar.minSeeds) : ""
        placeholderText: qsTr("any")
        Accessible.name: qsTr("Fewest seeds")
        validator: IntValidator { bottom: 0; top: 999999 }
        onTextEdited: bar.seedsEdited(Number(text) || 0)
    }
    Word { text: qsTr("Size") }
    Small {
        id: from
        objectName: "minSize"
        text: bar.minSize
        placeholderText: qsTr("any")
        Accessible.name: qsTr("Smallest size in GB")
        validator: RegularExpressionValidator { regularExpression: /[0-9]{0,4}([.,][0-9]{0,2})?/ }
        onTextEdited: bar.sizeEdited(text, to.text)
    }
    Word { text: qsTr("to") }
    Small {
        id: to
        objectName: "maxSize"
        text: bar.maxSize
        placeholderText: qsTr("any")
        Accessible.name: qsTr("Largest size in GB")
        validator: RegularExpressionValidator { regularExpression: /[0-9]{0,4}([.,][0-9]{0,2})?/ }
        onTextEdited: bar.sizeEdited(from.text, text)
    }
    Word { text: qsTr("GB") }
    IconButton {
        objectName: "clearFilters"
        size: 32
        iconName: "close"
        tip: qsTr("Clear the filters")
        visible: Results.filtersOn({ filter: words.text, minSeeds: bar.minSeeds, minSize: Results.gigabytes(bar.minSize),
                                     maxSize: Results.gigabytes(bar.maxSize), source: bar.sourcePicked ? "x" : "" }) > 0
        onClicked: { words.text = ""; bar.cleared(); }
    }
}
