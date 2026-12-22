import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Dialogs
import QtQuick.Layouts
import Uqbit

// Settings › Categories: the engine's categories, each with its folder, and a row to add one.
ColumnLayout {
    id: page
    spacing: 10

    function add() {
        const e = App.saveCategory(newName.text, newFolder.text);
        if (e !== "") {
            App.notice(e);
            return;
        }
        newName.text = "";
        newFolder.text = "";
    }

    FolderDialog {
        id: picker
        title: qsTr("The category's folder")
        onAccepted: newFolder.text = App.prettyFolder(selectedFolder.toString())
    }

    Label {
        textFormat: Text.PlainText
        Layout.fillWidth: true
        text: App.settings.auto_management === true
              ? qsTr("Automatic torrent management is on: a torrent saves to its category's folder.")
              : qsTr("Categories group torrents. With automatic torrent management (Downloads) they also decide the folder.")
        wrapMode: Text.Wrap
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }

    Repeater {
        model: App.categories
        delegate: Rectangle {
            id: cat
            required property var modelData
            Layout.fillWidth: true
            implicitHeight: 48
            radius: Theme.radius
            color: Theme.surfaceAlt
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 6
                spacing: 10
                Impl.IconImage {
                    source: "qrc:/qt/qml/Uqbit/icons/tag.svg"
                    sourceSize: Qt.size(16, 16)
                    color: Theme.accent
                }
                Label {
                    textFormat: Text.PlainText
                    Layout.preferredWidth: 150
                    text: cat.modelData.name
                    elide: Text.ElideRight
                    color: Theme.text
                    font.family: Theme.fontUi
                    font.pointSize: Theme.bodySize
                }
                Label {
                    textFormat: Text.PlainText
                    Layout.fillWidth: true
                    text: cat.modelData.folder !== "" ? cat.modelData.folder
                          : App.prettyFolder(App.downloadFolder()) + "/" + cat.modelData.name
                    elide: Text.ElideMiddle
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
                IconButton {
                    size: 32
                    iconName: "remove"
                    tip: qsTr("Remove this category (its torrents and files stay)")
                    onClicked: App.removeCategory(cat.modelData.name)
                }
            }
        }
    }
    Label {
        textFormat: Text.PlainText
        visible: App.categories.length === 0
        Layout.fillWidth: true
        text: qsTr("No categories yet. uQbit makes Films, TV, Music and the others the first time a torrent needs one.")
        wrapMode: Text.Wrap
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.bodySize
    }

    Label {
        textFormat: Text.PlainText
        Layout.topMargin: 8
        text: qsTr("New category")
        color: Theme.text
        font.family: Theme.fontUi
        font.pointSize: Theme.bodySize
        font.weight: Font.DemiBold
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        ThemedField {
            id: newName
            Layout.preferredWidth: 170
            placeholderText: qsTr("Name")
            maximumLength: 60
            Accessible.name: qsTr("New category's name")
            onAccepted: page.add()
        }
        ThemedField {
            id: newFolder
            Layout.fillWidth: true
            placeholderText: qsTr("Folder (empty: inside the download folder)")
            Accessible.name: qsTr("New category's folder")
            onAccepted: page.add()
        }
        IconButton {
            size: 34
            iconName: "folder"
            tip: qsTr("Choose a folder…")
            onClicked: picker.open()
        }
        PillButton {
            primary: true
            text: qsTr("Add")
            enabled: newName.text.trim() !== "" && App.status === "ready"
            onClicked: page.add()
        }
    }
}
