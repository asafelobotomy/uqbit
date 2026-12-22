import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqbit
import QtCore
import "logic.js" as Logic
import "results.js" as Results

// Search: qBittorrent's search plugins, run by the engine. Results come in while the plugins
// work; the same torrent from several sites is one result. They sort by best match, seeds,
// leechers, size, date, name or source, and narrow by words, seeds and size (SearchFilters);
// the source strip shows where they came from (the recommended one starred) and narrows the
// list to one. "Add…" opens the usual add sheet; a right-click has the rest.
ColumnLayout {
    id: view
    spacing: 12
    signal pluginsRequested()

    function focusField() { field.forceActiveFocus(); }
    function go() {
        if (field.text.trim() === "")
            return;
        query = field.text.trim();
        source = "";
        filters.text = "";
        asked = plugin.currentIndex > 0 ? view.pluginChoices[plugin.currentIndex - 1].name : "";
        prefs.history = JSON.stringify(Results.remember(view.history, query));
        prefs.kind = Logic.categories[category.currentIndex].id;
        App.search(query, prefs.kind, asked);
    }
    function clearFilters() {
        source = "";
        prefs.minSeeds = 0;
        prefs.minSize = "";
        prefs.maxSize = "";
    }
    function menuFor(row, item) {
        rowMenu.r = row;
        rowMenu.popup(item);
    }

    /// What was searched for (Best match weighs names by it) and the source picked in the strip.
    property string query
    property string source
    /// The one plugin the search asked ("" for every one that is on).
    property string asked
    readonly property var history: { try { return JSON.parse(prefs.history) || []; } catch (e) { return []; } }
    readonly property var pluginChoices: App.plugins.filter(p => p.enabled)
    Settings {
        id: prefs
        // ~/.config/uqbit/window.conf: how the window was left, not a setting of uQbit's own.
        location: StandardPaths.writableLocation(StandardPaths.AppConfigLocation) + "/window.conf"
        category: "search"
        property string sort: "best"
        property bool reverse: false
        property bool hideDead: false
        property int minSeeds: 0
        property string minSize: ""
        property string maxSize: ""
        property string kind: "all"
        /// The past searches, newest first, as JSON (this computer only; the menu clears it).
        property string history: "[]"
        // "Hide ones with no seeds" from before 0.15 is "seeds at least 1" now.
        Component.onCompleted: if (hideDead) { minSeeds = Math.max(1, minSeeds); hideDead = false; }
    }
    readonly property var sources: Results.sources(App.searchResults)
    readonly property var rows: Results.view(App.searchResults, {
        sort: prefs.sort, reverse: prefs.reverse, source: view.source, query: view.query,
        filter: filters.text, minSeeds: prefs.minSeeds,
        minSize: Results.gigabytes(prefs.minSize), maxSize: Results.gigabytes(prefs.maxSize) })
    readonly property var silent: App.searchState === "done" ? Results.silent(App.plugins, App.searchResults, view.asked) : []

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
            rightPadding: view.history.length > 0 ? 38 : 12
            Keys.onEscapePressed: { if (App.searchState === "running") App.stopSearch(); else text = ""; }
            Keys.onDownPressed: if (view.history.length > 0) historyMenu.popup(field, 0, field.height + 4); else results.forceActiveFocus()
            IconButton {
                objectName: "historyButton"
                anchors.right: parent.right
                anchors.rightMargin: 3
                anchors.verticalCenter: parent.verticalCenter
                size: 32
                iconName: "chevron"
                tip: qsTr("Earlier searches")
                visible: view.history.length > 0
                onClicked: historyMenu.popup(field, 0, field.height + 4)
            }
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
            Accessible.name: qsTr("Kind of torrent")
            Component.onCompleted: currentIndex = Math.max(0, Logic.categories.findIndex(c => c.id === prefs.kind))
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
        UqCombo {
            id: plugin
            objectName: "pluginBox"
            visible: view.pluginChoices.length > 1
            model: [qsTr("All plugins")].concat(view.pluginChoices.map(p => p.fullName || p.name))
            Accessible.name: qsTr("Which plugin searches")
            font.family: Theme.fontUi
            implicitHeight: 38
            Layout.preferredWidth: 150
            background: Rectangle {
                color: Theme.surface
                radius: Theme.radius
                border.color: plugin.visualFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
            }
            contentItem: Label {
                textFormat: Text.PlainText
                leftPadding: 12
                text: plugin.displayText
                elide: Text.ElideRight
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
            // One width for both, so the row doesn't shift when a search starts.
            Layout.preferredWidth: Math.max(implicitWidth, 104)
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
              : App.searchTotal === 0 ? qsTr("Nothing found")
                : Results.summary(App.searchTotal, App.searchResults.length, view.rows.length, view.silent)
        wrapMode: Text.Wrap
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
        SearchFilters {
            id: filters
            Layout.fillWidth: true
            minSeeds: prefs.minSeeds
            minSize: prefs.minSize
            maxSize: prefs.maxSize
            sourcePicked: view.source !== ""
            onSeedsEdited: v => prefs.minSeeds = v
            onSizeEdited: (min, max) => { prefs.minSize = min; prefs.maxSize = max; }
            onCleared: view.clearFilters()
        }
    }

    SourceStrip {
        Layout.fillWidth: true
        sources: view.sources
        picked: view.source
        onPick: id => view.source = id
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
            activeFocusOnTab: true
            keyNavigationEnabled: true
            highlightMoveDuration: 0
            // Enter adds the row the arrow keys are on; the Menu key opens its menu.
            Keys.onReturnPressed: if (currentItem) App.addResult(currentItem.modelData.index)
            Keys.onEnterPressed: if (currentItem) App.addResult(currentItem.modelData.index)
            Keys.onMenuPressed: if (currentItem) view.menuFor(currentItem.modelData, currentItem)
            delegate: SearchRow { onMenuRequested: view.menuFor(modelData, this) }
        }

        ColumnLayout {
            anchors.centerIn: parent
            visible: !results.visible && App.searchResults.length > 0
            spacing: 10
            Label {
                textFormat: Text.PlainText
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("None of the %1 results pass the filters.").arg(App.searchResults.length)
                color: Theme.textMuted
                font.family: Theme.fontUi
            }
            PillButton {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Clear the filters")
                onClicked: { filters.text = ""; view.clearFilters(); }
            }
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
        text: qsTr("Searches use this computer's ordinary route to the sites, like a web browser, and are held while the VPN is down. Only the torrents themselves are bound to the VPN.")
        wrapMode: Text.Wrap
        color: Theme.textMuted
        font.family: Theme.fontUi
        font.pointSize: Theme.smallSize
    }

    Menu {
        id: historyMenu
        objectName: "historyMenu"
        width: Math.max(240, field.width)
        // Put in above the line as they are made (a Repeater would add them after it).
        Instantiator {
            model: view.history
            delegate: UqMenuItem {
                required property string modelData
                text: modelData
                onTriggered: { field.text = modelData; view.go(); }
            }
            onObjectAdded: (i, item) => historyMenu.insertItem(i, item)
            onObjectRemoved: (i, item) => historyMenu.removeItem(item)
        }
        MenuSeparator {}
        UqMenuItem { text: qsTr("Forget earlier searches"); onTriggered: prefs.history = "[]" }
    }
    Menu {
        id: rowMenu
        objectName: "resultMenu"
        width: 300
        property var r: ({})
        UqMenuItem { text: qsTr("Add…"); onTriggered: App.addResult(rowMenu.r.index) }
        UqMenuItem {
            text: qsTr("Open its page")
            enabled: !!rowMenu.r.page
            onTriggered: App.openPage(rowMenu.r.index)
        }
        MenuSeparator {}
        UqMenuItem {
            text: String(rowMenu.r.url || "").indexOf("magnet:") === 0 ? qsTr("Copy magnet link") : qsTr("Copy link")
            onTriggered: App.copyResult(rowMenu.r.index, "link")
        }
        UqMenuItem { text: qsTr("Copy name"); onTriggered: App.copyResult(rowMenu.r.index, "name") }
        UqMenuItem {
            text: qsTr("Only results from %1").arg(Results.sourceOf(rowMenu.r))
            visible: view.sources.length > 1 && Results.sourceOf(rowMenu.r) !== ""
            height: visible ? implicitHeight : 0
            onTriggered: view.source = Results.sourcesOf(rowMenu.r)[0]
        }
    }
}
