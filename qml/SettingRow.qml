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
    /// The setting the row holds; "" for a row that isn't one.
    property string key: ""
    /// Its default in words; a switch's is On or Off.
    property string defaultText: App.defaults[r.key] === true ? qsTr("On") : App.defaults[r.key] === false ? qsTr("Off") : String(App.defaults[r.key] ?? "")
    default property alias control: holder.data
    Layout.fillWidth: true
    spacing: 12
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            text: r.title
            wrapMode: Text.Wrap
            color: Theme.text
            font.family: Theme.fontUi
            font.pointSize: Theme.bodySize
        }
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            text: r.detail
            visible: text !== ""
            wrapMode: Text.Wrap
            color: r.warn ? Theme.warning : Theme.textMuted
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
    }
    UqChangedMark {
        on: Theme.tokens.highlightChanged !== false
        changed: r.key !== "" && String(App.settings[r.key]) !== String(App.defaults[r.key])
        defaultText: r.defaultText
        settingName: r.title
        accent: Theme.accent
        radius: Theme.radius
        onPutBack: {
            const e = App.setSetting(r.key, String(App.defaults[r.key]));
            if (e !== "")
                App.notice(e);
        }
    }
    Item {
        id: holder
        Layout.alignment: Qt.AlignVCenter
        implicitWidth: childrenRect.width
        implicitHeight: childrenRect.height
    }
}
