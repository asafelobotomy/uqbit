import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit

// One setting: its name, a line about it, and its control on the right.
RowLayout {
    id: r
    property string title
    property string detail
    /// The detail line in a warning colour (something needs doing).
    property bool warn: false
    default property alias control: holder.data
    Layout.fillWidth: true
    spacing: 12
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        Label {
            Layout.fillWidth: true
            text: r.title
            wrapMode: Text.Wrap
            color: Theme.text
            font.family: Theme.fontUi
            font.pointSize: Theme.bodySize
        }
        Label {
            Layout.fillWidth: true
            text: r.detail
            visible: text !== ""
            wrapMode: Text.Wrap
            color: r.warn ? Theme.warning : Theme.textMuted
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
    }
    Item {
        id: holder
        Layout.alignment: Qt.AlignVCenter
        implicitWidth: childrenRect.width
        implicitHeight: childrenRect.height
    }
}
