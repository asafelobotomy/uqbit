import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqbit
import QtCore
import "logic.js" as Logic
import "results.js" as Results

// Search: qBittorrent's search plugins, run by the engine. Results come in while the plugins
// work. They sort by best match, seeds, leechers, size, name or source; the source strip shows
// where they came from (the recommended one starred) and narrows the list to one. "Add…" opens
// the usual add sheet.
ColumnLayout {
    id: view
    spacing: 12
    signal pluginsRequested()

    function focusField() { field.forceActiveFocus(); }
    function go() {
        if (field.text.trim() === "")
            return;
        query = field.text;
        source = "";
        App.search(field.text, Logic.categories[category.currentIndex].id);
    }

    /// What was searched for (Best match weighs names by it) and the source picked in the strip.
    property string query
    property string source
    Settings {
        id: prefs
        // ~/.config/uqbit/window.conf: how the window was left, not a setting of uQbit's own.
        location: StandardPaths.writableLocation(StandardPaths.AppConfigLocation) + "/window.conf"
        category: "search"
        property string sort: "best"
        property bool reverse: false
        property bool hideDead: false
    }
    readonly property var sources: Results.sources(App.searchResults)
    readonly property var rows: Results.view(App.searchResults, {
        sort: prefs.sort, reverse: prefs.reverse, source: view.source, hideDead: prefs.hideDead, query: view.query })

    readonly property int enabledPlugins: App.plugins.filter(p => p.enabled).length

    RowLayout {
        spacing: 10
        Label {
            textFormat: Text.PlainText
            text: qsTr("Search")
            color: Theme.text
            font.family: Theme.fontUi
            font.pointSize: Theme.headingSize
            font.weight: Font.DemiBold
        }
        Item { Layout.fillWidth: true }
        PillButton {
            iconName: "plugin"
            text: view.enabledPlugins > 0 ? qsTr("Plugins (%1)").arg(view.enabledPlugins) : qsTr("Plugins")
            onClicked: view.pluginsRequested()
        }
    }

    RowLayout {
        spacing: 8
        TextField {
            id: field
            Layout.fillWidth: true
            placeholderText: qsTr("Find torrents on the sites your plugins search")
            Accessible.name: qsTr("Search for torrents")
            leftPadding: 34
            color: Theme.text
            font.family: Theme.fontUi
            selectByMouse: true
            onAccepted: view.go()
            Keys.onEscapePressed: { if (App.searchState === "running") App.stopSearch(); else text = ""; }
            background: Rectangle {
                implicitHeight: 38
                color: Theme.surface
                radius: Theme.radius
                border.color: field.activeFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
                Impl.IconImage {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 10
                    source: "qrc:/qt/qml/Uqbit/icons/search.svg"
                    sourceSize: Qt.size(16, 16)
                    color: Theme.textMuted
                }
            }
        }
        UqCombo {
            id: category
            model: Logic.categories.map(c => c.label)
            font.family: Theme.fontUi
            implicitHeight: 38
            Layout.preferredWidth: 140
            background: Rectangle {
                color: Theme.surface
                radius: Theme.radius
                border.color: category.visualFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
            }
            contentItem: Label {
                textFormat: Text.PlainText
                leftPadding: 12
                text: category.displayText
                color: Theme.text
                font.family: Theme.fontUi
                font.pointSize: Theme.bodySize
                verticalAlignment: Text.AlignVCenter
            }
        }
        PillButton {
            primary: App.searchState !== "running"
            iconName: App.searchState === "running" ? "stop" : "search"
            text: App.searchState === "running" ? qsTr("Stop") : qsTr("Search")
            enabled: App.status === "ready" && (App.searchState === "running" || field.text.trim() !== "")
            onClicked: App.searchState === "running" ? App.stopSearch() : view.go()
        }
    }

    Label {
        textFormat: Text.PlainText
        Layout.fillWidth: true
        visible: App.searchState === "running" || App.searchState === "done"
        text: App.searchState === "running"
              ? qsTr("Searching… %1 found so far").arg(App.searchTotal)
              : App.searchTotal === 0 ? qsTr("Nothing found") : App.searchTotal > App.searchResults.length
                ? qsTr("%1 found, keeping the best seeded %2").arg(App.searchTotal).arg(App.searchResults.length)
                : qsTr("%1 found").arg(App.searchTotal)
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }

    RowLayout {
        objectName: "sortBar"
        visible: App.searchResults.length > 0
        spacing: 8
        Label {
            textFormat: Text.PlainText
            text: qsTr("Sort by")
            color: Theme.textMuted
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        UqCombo {
            id: sortBox
            objectName: "sortBox"
            model: Results.sorts.map(s => s.label)
            currentIndex: Math.max(0, Results.sorts.findIndex(s => s.id === prefs.sort))
            onActivated: i => prefs.sort = Results.sorts[i].id
            font.family: Theme.fontUi
            implicitHeight: 32
            Layout.preferredWidth: 150
            background: Rectangle {
                color: Theme.surface
                radius: Theme.radius
                border.color: sortBox.visualFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
            }
            contentItem: Label {
                textFormat: Text.PlainText
                leftPadding: 12
                text: sortBox.displayText
                color: Theme.text
                font.family: Theme.fontUi
                font.pointSize: Theme.smallSize
                verticalAlignment: Text.AlignVCenter
            }
        }
        IconButton {
            objectName: "sortWay"
            size: 32
            // Which end comes first: the arrow points the way the values run down the list.
            readonly property bool desc: Results.sorts.find(s => s.id === prefs.sort).desc !== prefs.reverse
            iconName: desc ? "down" : "up"
            tip: prefs.sort === "name" || prefs.sort === "source"
                 ? (desc ? qsTr("Z to A: click for A to Z") : qsTr("A to Z: click for Z to A"))
                 : (desc ? qsTr("Highest first: click for lowest first") : qsTr("Lowest first: click for highest first"))
            onClicked: prefs.reverse = !prefs.reverse
        }
        Item { Layout.fillWidth: true }
        ThemedCheck {
            objectName: "hideDead"
            text: qsTr("Hide ones with no seeds")
            font.pointSize: Theme.smallSize
            checked: prefs.hideDead
            onToggled: prefs.hideDead = checked
        }
    }

    Flow {
        objectName: "sourceStrip"
        Layout.fillWidth: true
        visible: view.sources.length > 1
        spacing: 6
        Repeater {
            model: [{ id: "", all: true }].concat(view.sources)
            AbstractButton {
                id: chip
                required property var modelData
                readonly property bool picked: view.source === modelData.id
                hoverEnabled: true
                implicitHeight: 28
                implicitWidth: chipText.implicitWidth + 22
                Accessible.name: chipText.text
                onClicked: view.source = modelData.id
                ToolTip.visible: hovered && !!modelData.recommended
                ToolTip.text: qsTr("Recommended: the best seeded results and the fewest dead ones")
                background: Rectangle {
                    radius: height / 2
                    color: chip.picked ? Theme.selectFill : chip.hovered ? Theme.hoverFill : Theme.surface
                    border.color: chip.picked ? Theme.selectFrame : chip.hovered ? Theme.hoverFrame
                                  : chip.modelData.recommended ? Qt.alpha(Theme.accent, 0.7) : Qt.alpha(Theme.border, 0.6)
                }
                contentItem: Label {
                    id: chipText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: chip.modelData.all ? qsTr("All sources (%1)").arg(App.searchResults.length)
                          : (chip.modelData.recommended ? "★ " : "") + Results.sourceLine(chip.modelData)
                    textFormat: Text.PlainText
                    color: chip.picked ? Theme.selectText : chip.modelData.recommended ? Theme.accent : Theme.text
                    font.family: Theme.fontUi
                    font.pointSize: Theme.smallSize
                }
            }
        }
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true

        ListView {
            id: results
            anchors.fill: parent
            visible: count > 0
            clip: true
            spacing: 6
            model: view.rows
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: UqScrollBar {}
            delegate: SearchRow {}
        }

        Label {
            textFormat: Text.PlainText
            anchors.centerIn: parent
            visible: !results.visible && App.searchResults.length > 0
            text: qsTr("None of these have seeds yet. Untick \"Hide ones with no seeds\" to see them.")
            color: Theme.textMuted
            font.family: Theme.fontUi
        }

        EmptyState {
            anchors.centerIn: parent
            width: Math.min(parent.width - 40, 460)
            visible: !results.visible && App.searchResults.length === 0
            busy: App.searchState === "running"
            icon: App.searchState === "error" || App.searchState === "unavailable" ? "error" : view.enabledPlugins === 0 ? "plugin" : "search"
            title: App.searchState === "running" ? qsTr("Searching")
                   : App.searchState === "unavailable" ? qsTr("Search needs Python")
                   : App.searchState === "error" ? qsTr("The search didn't work")
                   : view.enabledPlugins === 0 ? qsTr("Add a search plugin")
                   : App.searchState === "done" ? qsTr("Nothing found") : qsTr("Search for torrents")
            detail: App.searchState === "unavailable" || App.searchState === "error" ? App.searchError
                    : App.searchState === "running" ? qsTr("Your plugins are asking their sites.")
                    : view.enabledPlugins === 0 ? qsTr("Plugins teach uQbit where to search. qBittorrent's own plugins are one click away.")
                    : App.searchState === "done" ? qsTr("Try fewer or other words, or another category.")
                    : qsTr("Type what you're looking for. %1 plugins will search for it.").arg(view.enabledPlugins)
            PillButton {
                visible: view.enabledPlugins === 0 && App.searchState !== "running"
                primary: true
                iconName: "plugin"
                text: qsTr("Choose plugins")
                onClicked: view.pluginsRequested()
            }
        }
    }

    Label {
        textFormat: Text.PlainText
        Layout.fillWidth: true
        visible: App.protection.required === true
        text: qsTr("Searches go straight to the sites, like a web browser does. Only the torrents themselves are held to the VPN.")
        wrapMode: Text.Wrap
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }
}
