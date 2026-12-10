import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import Uqbit

// A drop-down in the theme: a chevron, a themed list that marks a choice as uQ does (the current
// entry solid, the one under the pointer or the keyboard seen through). Its box (background and
// contentItem) can be set where it is used.
ComboBox {
    id: combo
    font.family: Theme.fontUi
    indicator: Impl.IconImage {
        x: combo.width - width - 8
        y: (combo.height - height) / 2
        source: "qrc:/qt/qml/Uqbit/icons/chevron.svg"
        sourceSize: Qt.size(16, 16)
        color: Theme.textMuted
        rotation: combo.popup.visible ? 180 : 0
    }
    delegate: UqMenuItem {
        required property int index
        width: ListView.view ? ListView.view.width : implicitWidth
        text: combo.textAt(index)
        current: combo.currentIndex === index
        highlighted: combo.highlightedIndex === index
    }
    popup: Popup {
        y: combo.height + 4
        width: Math.max(combo.width, 150)
        padding: 4
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 300)
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: combo.delegateModel
            currentIndex: combo.highlightedIndex
            ScrollBar.vertical: ScrollBar {}
        }
        background: Rectangle {
            color: Theme.overlay
            radius: Theme.radius
            border.color: Theme.border
        }
    }
}
