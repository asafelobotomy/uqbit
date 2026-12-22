import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import Uqbit
import "logic.js" as Logic

// Picks a torrent's category: none, one of the engine's, or one uQbit can work out (the
// engine makes it on first use).
ComboBox {
    id: box
    /// The category shown ("" = none).
    property string category: ""
    signal picked(string category)

    readonly property var names: Logic.categoryChoices(App.categories, App.guessable, category)
    model: [qsTr("No category")].concat(names)
    currentIndex: Math.max(0, names.indexOf(category) + 1)
    onActivated: i => box.picked(i === 0 ? "" : names[i - 1])
    implicitHeight: 32
    implicitWidth: 150
    font.family: Theme.fontUi
    font.pointSize: Theme.smallSize
    Accessible.name: qsTr("Category")

    indicator: Impl.IconImage {
        x: box.width - width - 8
        y: (box.height - height) / 2
        source: "qrc:/qt/qml/Uqbit/icons/chevron.svg"
        sourceSize: Qt.size(16, 16)
        color: Theme.textMuted
    }
    contentItem: Label {
        textFormat: Text.PlainText
        leftPadding: 10
        rightPadding: 28
        text: box.displayText
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        color: box.currentIndex === 0 ? Theme.textMuted : Theme.text
        font: box.font
    }
    background: Rectangle {
        color: Theme.bg
        radius: Theme.radius
        border.color: box.visualFocus || box.popup.visible ? Theme.accent : Qt.alpha(Theme.border, 0.6)
    }
    delegate: ItemDelegate {
        id: item
        required property string modelData
        required property int index
        width: ListView.view.width - ListView.view.ScrollBar.vertical.room
        height: 32
        highlighted: box.highlightedIndex === index
        contentItem: Label {
            textFormat: Text.PlainText
            text: item.modelData
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
            color: item.index === 0 ? pick.inkMuted : pick.ink
            font: box.font
        }
        background: UqPick {
            id: pick
            radius: Theme.radius - 2
            selected: box.currentIndex === item.index
            hovered: item.highlighted
        }
    }
    popup: Popup {
        y: box.height + 4
        width: Math.max(box.width, 170)
        padding: 4
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 300)
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: box.delegateModel
            currentIndex: box.highlightedIndex
            ScrollBar.vertical: UqScrollBar {}
        }
        background: Rectangle {
            color: Theme.overlay
            radius: Theme.radius
            border.color: Theme.border
        }
    }
}
