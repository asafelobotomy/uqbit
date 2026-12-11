// One text setting on uQbit's uQ Settings page: a field with Save, and what a failed change said
// under it. `clean` turns what was typed into the value to store, or null when it can't be.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.uq.settings

ColumnLayout {
    id: row
    property var page
    property string key
    property string label
    /// The row\'s icon.
    property string iconName
    property string placeholder
    property int fieldWidth: 200
    property string tip
    property var clean: t => t

    readonly property string current: page.value(key) === undefined ? "" : String(page.value(key))
    readonly property var typed: clean(field.text)
    Layout.fillWidth: true
    spacing: 2

    SettingRow {
        Layout.fillWidth: true
        settingId: row.key
        label: row.label
        iconName: row.iconName
        highlight: row.page.highlight
        QQC2.TextField {
            id: field
            objectName: row.key + "-field"
            placeholderText: row.placeholder
            text: row.current
            Layout.preferredWidth: row.fieldWidth
            onAccepted: save.clicked()
        }
        QQC2.Button {
            id: save
            objectName: row.key + "-save"
            text: "Save"
            enabled: row.page.workingKey === "" && row.typed !== null && row.typed !== row.current
            onClicked: row.page.setKey(row.key, row.typed)
        }
        HelpTip { tip: row.tip }
    }
    UqLabel {
        visible: text !== ""
        text: row.page.notes[row.key] || ""
        color: row.page.errorColor
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
}
