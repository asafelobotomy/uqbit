import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit
import "logic.js" as Logic
import "results.js" as Results

// One search result: a health dot, its name, size/seeds/leechers, where it came from, the
// stand-out badges (Best match, Most seeds, Most leechers), its page and Add.
// `modelData` is a row of Results.view(): the result plus index, badges and recommended.
Rectangle {
    id: row
    required property var modelData
    signal menuRequested()
    readonly property bool current: ListView.isCurrentItem && ListView.view && ListView.view.activeFocus
    width: ListView.view ? ListView.view.width - Math.max(4, ListView.view.ScrollBar.vertical.room) : 400
    height: rowLayout.implicitHeight + 18
    radius: Theme.radius
    color: hover.hovered ? Qt.alpha(Theme.text, 0.05) : Theme.surface
    Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    border.color: current ? Theme.accent : modelData.badges.indexOf("top") >= 0 ? Qt.alpha(Theme.accent, 0.7) : Qt.alpha(Theme.border, 0.5)
    HoverHandler { id: hover }
    // uq-nav: the Menu key on the list's current row opens the same menu
    TapHandler { acceptedButtons: Qt.RightButton; onTapped: row.menuRequested() }
    // uq-nav: Enter on the list's current row adds it, and the Add button is a Tab stop
    TapHandler { onDoubleTapped: App.addResult(row.modelData.index) }
    /// The torrent is in the list already (only a magnet link says which torrent it is).
    readonly property string hash: Results.hashOf(modelData.url)
    readonly property bool have: hash !== "" && App.torrents.counts !== undefined && App.torrents.get(hash).name !== undefined

    component Badge: Rectangle {
        property string kind
        readonly property color tone: kind === "top" ? Theme.accent : kind === "seeds" ? Theme.success : Theme.warning
        implicitWidth: badgeText.implicitWidth + 14
        implicitHeight: badgeText.implicitHeight + 4
        radius: height / 2
        color: Qt.alpha(tone, 0.16)
        border.color: Qt.alpha(tone, 0.6)
        Label {
            id: badgeText
            textFormat: Text.PlainText
            anchors.centerIn: parent
            text: Results.badgeLabel(parent.kind)
            color: parent.tone
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize - 1
            font.weight: Font.DemiBold
        }
    }

    RowLayout {
        id: rowLayout
        anchors.fill: parent
        anchors.margins: 9
        anchors.leftMargin: 14
        spacing: 12
        Rectangle {
            // How healthy: green with seeds, amber with a few, grey with none.
            implicitWidth: 8
            implicitHeight: 8
            radius: 4
            color: row.modelData.seeds >= 10 ? Theme.success : row.modelData.seeds > 0 ? Theme.warning : Theme.textMuted
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label {
                    Layout.fillWidth: true
                    text: row.modelData.name
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: Theme.text
                    font.family: Theme.fontUi
                    font.pointSize: Theme.bodySize
                }
                Label {
                    textFormat: Text.PlainText
                    objectName: "haveBadge"
                    visible: row.have
                    text: qsTr("In your list")
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize - 1
                }
                Repeater {
                    model: row.modelData.badges
                    Badge {
                        required property string modelData
                        kind: modelData
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Label {
                    readonly property string age: Results.ago(row.modelData.date, Date.now() / 1000)
                    text: Logic.resultLine(row.modelData) + (age ? " · " + age : "") + (Results.sourceOf(row.modelData) ? " ·" : "")
                    textFormat: Text.PlainText
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
                Label {
                    Layout.fillWidth: true
                    // The recommended source shows in the accent colour with a star.
                    text: (row.modelData.recommended ? "★ " : "") + Results.sourceText(row.modelData)
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: row.modelData.recommended ? Theme.accent : Theme.textMuted
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                    ToolTip.visible: row.modelData.recommended && srcHover.hovered
                    ToolTip.text: qsTr("Recommended source: its results are the best seeded and least often dead")
                    HoverHandler { id: srcHover }
                }
            }
        }
        IconButton {
            size: 32
            iconName: "globe"
            tip: qsTr("Open its page")
            visible: row.modelData.page !== ""
            onClicked: App.openPage(row.modelData.index)
        }
        PillButton {
            iconName: "add"
            text: qsTr("Add…")
            onClicked: App.addResult(row.modelData.index)
        }
    }
}
