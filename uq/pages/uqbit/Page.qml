// uQbit's page in uQ Settings (docs/settings-pages.md in the uQ repository), laid out like
// Settings' own pages (uq_api = 2). Every read and change is a `uqbit` command declared in
// page.toml; all text goes through UqLabel. The pure parts live in logic.js.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.uq.settings
import "logic.js" as Logic

SettingsPage {
    id: page

    property var ctx
    property string highlight
    /// What the last reads said: null until the first answer.
    property var config: null
    /// The same with their defaults, as `config show` lists them.
    property var settings: []
    /// The rows that aren't at their default: Settings marks them and puts one back.
    readonly property var changedSettings: Logic.changed(page.settings)
    property var defaults: null
    property var engine: Logic.engineLine(null, null)
    /// `uqbit status --json`: the VPN binding and the blocklist.
    property var status: null
    property string configError: ""
    /// The key whose change is running ("" when none), and what each change said, by key.
    property string workingKey: ""
    property var notes: ({})
    property bool dead: false

    pageId: "uqbit"

    Component.onDestruction: dead = true
    onVisibleChanged: if (visible && ctx) readEngine()

    onCtxChanged: {
        if (!ctx)
            return;
        ctx.command.watch("config", r => {
            if (page.dead)
                return;
            const c = Logic.parseConfig(r);
            page.configError = c.ok ? "" : c.error;
            if (c.ok) {
                page.config = c.values;
                page.settings = c.settings;
            }
        });
        ctx.command.watch("default-status", r => {
            if (!page.dead)
                page.defaults = Logic.parseDefault(r);
        });
        readEngine();
    }

    /// The engine has no file to watch, so it's read now and every few seconds while the page
    /// is on screen (Settings keeps it alive, hidden, while another is shown).
    Timer {
        interval: 5000
        repeat: true
        running: !!page.ctx && !page.dead && page.visible
        onTriggered: page.readEngine()
    }

    function readEngine() {
        ctx.command.run("status", [], r => {
            if (!page.dead)
                page.status = r;
        });
        ctx.command.run("engine-status", [], s => {
            if (page.dead)
                return;
            if (s && s.output && s.output.running)
                ctx.command.run("list", [], l => {
                    if (!page.dead)
                        page.engine = Logic.engineLine(s, l);
                });
            else
                page.engine = Logic.engineLine(s, null);
        });
    }

    function resetSetting(settingId) {
        page.setKey(settingId, settingId === "skip_patterns" ? Logic.defaultArg(page.settings, settingId) : "");
    }

    function value(key) {
        return page.config ? page.config[key] : undefined;
    }

    function note(key, text) {
        const n = Object.assign({}, page.notes);
        n[key] = text;
        page.notes = n;
    }

    /// One change; the watched read shows the new value when the file changes.
    function setKey(key, value) {
        if (!ctx || page.workingKey !== "")
            return;
        page.workingKey = key;
        note(key, "");
        const done = r => {
            if (page.dead)
                return;
            page.workingKey = "";
            if (r.error)
                note(key, Logic.failure(r));
            if (["start_on_login", "launch_on_login", "tracker_lists", "tracker_sources", "trackers_existing", "scan_downloads", "vpn_only", "vpn_interface", "download_folder", "incomplete_folder", "watch_folder"].indexOf(key) >= 0)
                readEngine();
        };
        if (key === "skip_patterns")
            ctx.command.run("skip-set", [value], done);
        else if (value === "")
            ctx.command.run("config-reset", [key], done);
        else
            ctx.command.run("config-set", [key, value], done);
    }

    function action(id, key) {
        page.workingKey = key;
        note(key, "");
        ctx.command.run(id, [], r => {
            if (page.dead)
                return;
            page.workingKey = "";
            if (r.error)
                note(key, Logic.failure(r));
            if (key === "engine" || key === "blocklist" || key === "tracker_lists")
                readEngine();
        });
    }

    readonly property color errorColor: (page.ctx && page.ctx.theme.colors && page.ctx.theme.colors.error) || "red"
    readonly property color mutedColor: (page.ctx && page.ctx.theme.colors && page.ctx.theme.colors.text_muted) || "gray"
    readonly property bool ready: page.config !== null && page.workingKey === ""

    headerItems: [
        QQC2.Button {
            text: "Open uQbit"
            onClicked: page.ctx.openApp("io.github.asafelobotomy.uqbit.desktop")
        }
    ]

    banners: [
        ErrorCard {
            visible: page.configError !== ""
            title: "Couldn't read uQbit's settings"
            detail: page.configError
        }
    ]

    SettingsTab {
        title: "General"
        iconName: "io.github.asafelobotomy.uqbit"

        SettingsCard {
            title: "uQbit"
            iconName: "io.github.asafelobotomy.uqbit"
            help: "uQbit downloads and shares torrents with qBittorrent's engine running in the background."

            SettingRow {
                settingId: "default"
                label: page.defaults && page.defaults.ok ? page.defaults.summary : "Checking…"
                iconName: "emblem-default-symbolic"
                highlight: page.highlight
                QQC2.Button {
                    text: "Make uQbit the default"
                    visible: !!page.defaults && page.defaults.ok && !page.defaults.isDefault
                    enabled: page.workingKey === ""
                    onClicked: page.action("default-set", "default")
                }
            }
            UqLabel {
                visible: text !== ""
                text: page.notes["default"] || ""
                color: page.errorColor
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }

        SettingsCard {
            title: "Engine"
            iconName: "network-transmit-receive"

            SettingRow {
                settingId: "engine"
                label: page.engine.line
                iconName: "network-transmit-receive"
                highlight: page.highlight
                QQC2.Button {
                    text: "Start"
                    visible: page.engine.installed && !page.engine.running
                    enabled: page.workingKey === ""
                    onClicked: page.action("engine-start", "engine")
                }
                QQC2.Button {
                    text: "Stop"
                    visible: page.engine.running
                    enabled: page.workingKey === ""
                    onClicked: page.action("engine-stop", "engine")
                }
            }
            UqLabel {
                visible: text !== ""
                text: page.notes["engine"] || ""
                color: page.errorColor
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }

        SettingsCard {
            title: "Adding torrents"
            iconName: "list-add"

            SwitchRow {
                settingId: "ask_before_adding"
                label: "Show the torrent and its folder before adding it"
                iconName: "dialog-question"
                highlight: page.highlight
                value: page.value("ask_before_adding") === true
                enabled: page.ready
                onChosen: v => page.setKey("ask_before_adding", Logic.boolArg(v))
            }
            SwitchRow {
                settingId: "start_added"
                label: "Start new torrents right away"
                iconName: "media-playback-start"
                highlight: page.highlight
                value: page.value("start_added") === true
                enabled: page.ready
                onChosen: v => page.setKey("start_added", Logic.boolArg(v))
            }
            SwitchRow {
                settingId: "auto_category"
                label: "Category from the torrent itself"
                iconName: "tag"
                help: "uQbit looks at a new torrent's files (or a magnet link's name) and files it under Films, TV, Music, Books, Games, Software or Pictures."
                highlight: page.highlight
                value: page.value("auto_category") === true
                enabled: page.ready
                onChosen: v => page.setKey("auto_category", Logic.boolArg(v))
            }
            SwitchRow {
                settingId: "auto_management"
                label: "Automatic torrent management"
                iconName: "folder-sync"
                help: "The category decides the folder: a torrent saves to its category's folder (a folder named after it inside the download folder, unless the category has its own) and moves there when its category changes. Categories are managed in uQbit's Settings."
                highlight: page.highlight
                value: page.value("auto_management") === true
                enabled: page.ready
                onChosen: v => page.setKey("auto_management", Logic.boolArg(v))
            }
            SwitchRow {
                settingId: "notify_finished"
                label: "Notify me when a download finishes"
                iconName: "preferences-desktop-notification"
                highlight: page.highlight
                value: page.value("notify_finished") === true
                enabled: page.ready
                onChosen: v => page.setKey("notify_finished", Logic.boolArg(v))
            }
            SwitchRow {
                settingId: "skip_files"
                label: "Skip risky files"
                iconName: "dialog-warning"
                help: "Files matching the skip list are set to Skip when a torrent is added: Windows shortcuts and scripts, web shortcuts and .desktop launchers posing as videos. They can still be ticked in uQbit's add sheet."
                highlight: page.highlight
                value: page.value("skip_files") === true
                enabled: page.ready
                onChosen: v => page.setKey("skip_files", Logic.boolArg(v))
            }
            TextRow {
                visible: page.value("skip_files") === true
                page: page
                key: "skip_patterns"
                label: "Skip list"
                iconName: "view-filter"
                placeholder: "*.lnk, *.scr, *sample*"
                fieldWidth: 320
                tip: "Names separated by commas; * matches anything and ? one character. A folder that matches is skipped whole."
                clean: Logic.cleanPatterns
            }
        }

        ScanCard { page: page }

        SettingsCard {
            title: "Search"
            iconName: "system-search"

            SwitchRow {
                settingId: "import_plugins"
                label: "Use qBittorrent's search plugins too"
                iconName: "plugins"
                help: "Plugins in qBittorrent's plugin folder (put there by qBittorrent or qbit-plugin-dl) are added to uQbit and kept up to date."
                highlight: page.highlight
                value: page.value("import_plugins") === true
                enabled: page.ready
                onChosen: v => page.setKey("import_plugins", Logic.boolArg(v))
            }
        }

    }

    SettingsTab {
        title: "Startup"
        iconName: "system-run"

        StartupCard { page: page }
    }

    SettingsTab {
        title: "Folders"
        iconName: "folder-download"

        FoldersCard { page: page }
    }

    SettingsTab {
        title: "Transfers"
        iconName: "network-transmit-receive"

        QueueCard { page: page }

        TrackersCard { page: page }

        SpeedCard { page: page }
    }

    SettingsTab {
        title: "Privacy"
        iconName: "security-high"

        PrivacyCard { page: page }
    }
}
