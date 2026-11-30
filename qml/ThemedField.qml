import QtQuick
import QtQuick.Controls
import Uqbit

// A text field in the theme's colours.
TextField {
    id: field
    color: Theme.text
    font.family: Theme.fontUi
    font.pointSize: Theme.bodySize
    selectByMouse: true
    placeholderTextColor: Theme.textMuted
    background: Rectangle {
        implicitHeight: 34
        color: Theme.bg
        radius: Theme.radius
        border.color: field.activeFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
    }
}
