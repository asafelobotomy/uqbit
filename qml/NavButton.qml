import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqbit

// A row of the left column that opens something (Search, Settings).
AbstractButton {
    id: nav
    property bool current: false
    property string iconName
    property bool busy: false
    Layout.fillWidth: true
    implicitHeight: 36
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    Accessible.name: text
    background: UqPick {
        id: pick
        radius: Theme.radius
        selected: nav.current
        hovered: nav.hovered
        focused: nav.visualFocus
    }
    contentItem: RowLayout {
        spacing: 10
        Impl.IconImage {
            Layout.leftMargin: 8
            source: "qrc:/qt/qml/Uqbit/icons/" + nav.iconName + ".svg"
            sourceSize: Qt.size(18, 18)
            color: pick.inkMuted
        }
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            text: nav.text
            color: nav.current ? pick.ink : Theme.textMuted
            font.family: Theme.fontUi
            font.pointSize: Theme.bodySize
            font.weight: nav.current ? Font.DemiBold : Font.Normal
        }
        Spinner {
            Layout.rightMargin: 6
            implicitWidth: 18
            implicitHeight: 18
            running: nav.busy
            visible: running
        }
    }
}
