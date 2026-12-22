// uQbit's uQ Settings page against the stub org.uq.settings module and a fake ctx:
//   QT_QPA_PLATFORM=offscreen qmltestrunner -import tests/uq/stub -input tests/uq/tst_page.qml
import QtQuick
import QtTest

Item {
    id: root
    width: 900
    height: 900

    readonly property url pageUrl: Qt.resolvedUrl("../../uq/pages/uqbit/Page.qml")

    property var answers: ({
                config: { code: 0, output: { settings: [
                            { key: "download_folder", value: "~/Downloads" }, { key: "ask_before_adding", value: true },
                            { key: "start_added", value: true }, { key: "notify_finished", value: true },
                            { key: "keep_running", value: true }, { key: "start_on_login", value: false },
                            { key: "download_limit", value: 0 }, { key: "upload_limit", value: 512 },
                            { key: "seed_ratio", value: 0 }, { key: "vpn_only", value: false },
                            { key: "vpn_interface", value: "" }, { key: "vpn_port_forward", value: false }, { key: "encryption", value: "require" },
                            { key: "anonymous_mode", value: true }, { key: "blocklist", value: true },
                            { key: "incomplete_folder", value: "" }, { key: "watch_folder", value: "~/Torrents/watch" },
                            { key: "content_layout", value: "original" }, { key: "incomplete_extension", value: false },
                            { key: "preallocate", value: false }, { key: "max_active_downloads", value: 3 },
                            { key: "max_active_uploads", value: 0 }, { key: "max_active_torrents", value: 5 },
                            { key: "seed_time", value: 90 }, { key: "when_seeded", value: "stop" },
                            { key: "launch_on_login", value: false }, { key: "start_in_tray", value: false },
                            { key: "close_to_tray", value: true }, { key: "minimize_to_tray", value: false },
                            { key: "tracker_lists", value: "https://ngosang.github.io/trackerslist/trackers_best.txt" },
                            { key: "import_plugins", value: true }, { key: "auto_management", value: false },
                            { key: "auto_category", value: true }, { key: "scan_downloads", value: true },
                            { key: "when_threat", value: "stop" }, { key: "tracker_sources", value: "ngosang-best" },
                            { key: "trackers_existing", value: true }, { key: "slow_download_limit", value: 1024 },
                            { key: "slow_upload_limit", value: 128 }, { key: "slow_schedule", value: true },
                            { key: "slow_from", value: "08:00" }, { key: "slow_to", value: "20:00" },
                            { key: "slow_days", value: "weekdays" }, { key: "skip_files", value: true },
                            { key: "skip_patterns", value: "*.lnk, *.scr" }] } },
                status: { code: 0, output: { engine: "running", vpn: { required: false, interface: null, up: false, bound: false },
                          protected: false, blocklist: { on: true, path: "/x/blocklist.p2p", updated: "2026-11-21T23:18:47Z" },
                          scan: { enabled: true, scanner: "oysterav", scanner_title: "oysterAV", scanned: 3, threats: 0 },
                          trackers: { lists: ["https://ngosang.github.io/trackerslist/trackers_best.txt"], count: 20, updated: "2026-11-22T00:42:10Z", existing: true,
                                      sources: [{ id: "ngosang-best", title: "ngosang: best", about: "The 20 best.", on: true },
                                                { id: "xiu2-best", title: "XIU2: best", about: "XIU2's picks.", on: false }] } } },
                "trackers-update": { code: 0, output: { count: 20 } },
                "blocklist-update": { code: 0, output: { on: true } },
                "default-status": { code: 0, output: { desktop_id: "io.github.asafelobotomy.uqbit.desktop",
                                    types: 2, ours: 0, default: false,
                                    torrent: "org.qbittorrent.qBittorrent.desktop", magnet: "org.qbittorrent.qBittorrent.desktop" } },
                "engine-status": { code: 0, output: { installed: true, running: true, version: "v5.3.0", systemd: true } },
                list: { code: 0, output: { running: true, torrents: [{ state: "downloading", progress: 0.5 }] } },
                "config-set": { code: 0, output: "ok" },
                "config-reset": { code: 0, output: "ok" },
                "skip-set": { code: 0, output: "ok" },
                "default-set": { code: 0, output: { default: true } },
                "engine-start": { code: 0, output: { running: true } },
                "engine-stop": { code: 0, output: { running: false } }
            })

    FakeContext {
        id: fake
        confirmed: ["default-set", "engine-stop"]
        commands: root.answers
    }

    Loader {
        id: loader
        anchors.fill: parent
    }

    function find(item, pred) {
        if (pred(item))
            return item;
        for (let i = 0; i < item.children.length; ++i) {
            const hit = find(item.children[i], pred);
            if (hit)
                return hit;
        }
        if (item.contentItem && item.contentItem !== item) {
            const hit = find(item.contentItem, pred);
            if (hit)
                return hit;
        }
        return null;
    }
    function row(id) { return find(loader.item, i => i.settingId === id); }
    function button(text) { return find(loader.item, i => i.text === text && i.hasOwnProperty("checkable")); }
    function openTab(title) {
        const tab = loader.item.tabList.find(t => t.title === title);
        loader.item.show(tab);
        return tab;
    }
    function label(text) { return find(loader.item, i => i.text === text && i.hasOwnProperty("wrapMode")); }

    TestCase {
        name: "UqbitPage"
        when: windowShown

        function init() {
            fake.commands = root.answers;
            fake.calls = [];
            loader.source = "";
            loader.source = root.pageUrl;
            verify(loader.status === Loader.Ready, "the page loads");
            loader.item.ctx = fake.ctx;
        }

        function test_marks_what_was_changed_and_puts_it_back() {
            fake.commands = Object.assign({}, root.answers, { config: { code: 0, output: { settings: [
                            { key: "encryption", value: "prefer", default: "require" }] } } });
            fake.calls = [];
            loader.source = "";
            loader.source = root.pageUrl;
            loader.item.ctx = fake.ctx;
            tryVerify(() => loader.item.changedSettings["encryption"] === "On");
            loader.item.resetSetting("encryption");
            tryVerify(() => fake.calls.some(c => c[1] === "config-reset"));
            compare(fake.calls.find(c => c[1] === "config-reset")[2], ["encryption"]);
        }

        function test_reads_and_shows() {
            tryCompare(row("default"), "label", "Torrent files and magnet links open in qBittorrent.");
            compare(fake.calls[0], ["watch", "config"]);
            tryCompare(row("engine"), "label", "Running qBittorrent 5.3.0 · 1 torrent, 1 downloading");
            tryCompare(row("keep_running"), "value", true);
            tryCompare(row("start_on_login"), "value", false);
            tryVerify(() => row("start_on_login").enabled);
            tryVerify(() => label("512 KiB/s") !== null);
            tryVerify(() => label("At once: 3 downloading, any number seeding, 5 in all. The rest wait their turn.") !== null);
            tryVerify(() => label("1 h 30 min") !== null);
        }

        // Settings keeps a page alive, hidden, while another is shown.
        function test_a_hidden_page_asks_nothing() {
            loader.visible = false;
            wait(50);
            fake.calls = [];
            wait(5500);
            compare(fake.calls, []);
            loader.visible = true;
            tryVerify(() => fake.calls.some(c => c[1] === "status"));
        }

        function test_a_switch_sets_the_key() {
            tryCompare(row("notify_finished"), "value", true);
            row("notify_finished").chosen(false);
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["notify_finished", "false"]);
        }

        function test_privacy_card() {
            tryVerify(() => label("No VPN required: torrents use any network.") !== null);
            tryCompare(row("encryption"), "value", true);
            tryCompare(row("anonymous_mode"), "value", true);
            compare(row("vpn_interface").visible, false);
            row("vpn_only").chosen(true);
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["vpn_only", "true"]);
        }

        function test_encryption_off_means_prefer() {
            tryCompare(row("encryption"), "value", true);
            row("encryption").chosen(false);
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["encryption", "prefer"]);
        }

        function test_tabs() {
            compare(loader.item.tabList.map(t => t.title), ["General", "Startup", "Folders", "Transfers", "Privacy"]);
            verify(find(openTab("Folders"), i => i.settingId === "watch_folder") !== null);
            verify(find(openTab("Transfers"), i => i.settingId === "max_active_downloads") !== null);
            verify(find(openTab("Privacy"), i => i.settingId === "vpn_only") !== null);
        }

        function test_startup() {
            openTab("Startup");
            tryCompare(row("close_to_tray"), "value", true);
            compare(row("start_in_tray").enabled, false); // only with launch_on_login
            tryVerify(() => label("uQbit shows an icon in the tray while it runs: click it to show or hide the window, or open its menu to pause, resume or quit.") !== null);
            row("launch_on_login").chosen(true);
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["launch_on_login", "true"]);
        }

        function test_import_plugins() {
            openTab("General");
            tryCompare(row("import_plugins"), "value", true);
            row("import_plugins").chosen(false);
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["import_plugins", "false"]);
        }

        function test_tracker_lists() {
            openTab("Transfers");
            tryVerify(() => label("20 trackers from 1 list are kept on your public torrents; updated 2026-11-22, refreshed daily.") !== null);
            const field = find(loader.item, i => i.objectName === "tracker-list-field");
            const add = find(loader.item, i => i.objectName === "tracker-list-add");
            field.text = "http://plain.example/list.txt";
            compare(add.enabled, false);
            field.text = "https://example.org/more.txt";
            tryVerify(() => add.enabled);
            add.clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2],
                    ["tracker_lists", "https://ngosang.github.io/trackerslist/trackers_best.txt https://example.org/more.txt"]);
            tryVerify(() => button("Remove") !== null && button("Remove").enabled);
            button("Remove").clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "config-reset"));
            compare(fake.calls.find(c => c[1] === "config-reset")[2], ["tracker_lists"]);
        }

        function test_tracker_sources_and_scan() {
            openTab("Transfers");
            const source = title => find(loader.item, i => i.settingId === "tracker_sources" && i.label === title);
            tryVerify(() => source("XIU2: best") !== null);
            compare(source("ngosang: best").value, true);
            source("XIU2: best").chosen(true);
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["tracker_sources", "ngosang-best xiu2-best"]);
            openTab("General");
            tryVerify(() => label("Scanned by oysterAV. 3 scanned, no threats.") !== null);
            tryCompare(row("when_threat"), "value", true);
            fake.calls = [];
            tryVerify(() => loader.item.workingKey === "");
            row("when_threat").chosen(false);
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["when_threat", "warn"]);
        }

        function test_blocklist_update() {
            const tab = openTab("Privacy");
            const update = () => find(tab, i => i.text === "Update now" && i.hasOwnProperty("checkable"));
            tryVerify(() => update() !== null && update().visible);
            update().clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "blocklist-update"));
        }

        function test_a_limit_saves() {
            tryVerify(() => row("download_limit") !== null);
            const r = row("download_limit");
            const field = find(r, i => i.hasOwnProperty("placeholderText") && i.placeholderText === "0");
            tryCompare(field, "text", "0");
            field.text = "2048";
            const save = find(r, i => i.text === "Save" && i.hasOwnProperty("checkable"));
            tryVerify(() => save.enabled);
            save.clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["download_limit", "2048"]);
        }

        function test_slow_mode_schedule() {
            openTab("Transfers");
            tryVerify(() => label("Slow from 08:00 to 20:00, on weekdays.") !== null);
            const from = find(loader.item, i => i.objectName === "slow_from-field");
            tryCompare(from, "text", "08:00");
            from.text = "7:30";
            const save = find(loader.item, i => i.objectName === "slow_from-save");
            tryVerify(() => save.enabled);
            save.clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["slow_from", "07:30"]);
            from.text = "25:00";
            verify(!save.enabled, "not a time");
        }

        function test_skip_list() {
            const field = () => find(loader.item, i => i.objectName === "skip_patterns-field");
            tryVerify(() => field() !== null && field().text === "*.lnk, *.scr");
            field().text = "*.lnk ,*.scr,*sample*";
            const save = find(loader.item, i => i.objectName === "skip_patterns-save");
            tryVerify(() => save.enabled);
            save.clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "skip-set"));
            compare(fake.calls.find(c => c[1] === "skip-set")[2], ["*.lnk, *.scr, *sample*"]);
        }

        function test_folders() {
            openTab("Folders");
            tryVerify(() => row("incomplete_folder") !== null);
            const off = find(loader.item, i => i.objectName === "watch_folder-off");
            tryVerify(() => off.visible);
            compare(find(loader.item, i => i.objectName === "incomplete_folder-off").visible, false);
            const field = find(loader.item, i => i.objectName === "incomplete_folder-field");
            const save = find(loader.item, i => i.objectName === "incomplete_folder-save");
            field.text = "../etc";
            compare(save.enabled, false);
            field.text = "~/Torrents/unfinished/";
            tryVerify(() => save.enabled);
            save.clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["incomplete_folder", "~/Torrents/unfinished"]);
        }

        function test_turning_the_watched_folder_off_resets_it() {
            openTab("Folders");
            const off = find(loader.item, i => i.objectName === "watch_folder-off");
            tryVerify(() => off.visible && off.enabled);
            off.clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "config-reset"));
            compare(fake.calls.find(c => c[1] === "config-reset")[2], ["watch_folder"]);
        }

        function test_choices() {
            const layout = find(loader.item, i => i.objectName === "content_layout-combo");
            tryVerify(() => layout.enabled);
            compare(layout.currentIndex, 0);
            layout.activated(1);
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["content_layout", "subfolder"]);
            const seeded = find(loader.item, i => i.objectName === "when_seeded-combo");
            tryVerify(() => seeded.enabled);
            seeded.activated(1);
            tryVerify(() => fake.calls.filter(c => c[1] === "config-set").length === 2);
            compare(fake.calls.filter(c => c[1] === "config-set")[1][2], ["when_seeded", "remove"]);
        }

        function test_stop_engine_asks_and_reads_again() {
            tryVerify(() => button("Stop") !== null && button("Stop").visible);
            const before = fake.calls.filter(c => c[1] === "engine-status").length;
            button("Stop").clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "engine-stop"));
            tryVerify(() => fake.calls.filter(c => c[1] === "engine-status").length > before);
        }

        function test_make_default_and_open() {
            tryVerify(() => button("Make uQbit the default") !== null && button("Make uQbit the default").visible);
            button("Make uQbit the default").clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "default-set"));
            button("Open uQbit").clicked();
            tryVerify(() => fake.calls.some(c => c[0] === "openApp" && c[1] === "io.github.asafelobotomy.uqbit.desktop"));
        }

        function test_failed_read_shows_error() {
            fake.commands = Object.assign({}, fake.commands, { config: { error: "timed out" } });
            loader.source = "";
            loader.source = root.pageUrl;
            loader.item.ctx = fake.ctx;
            tryCompare(loader.item, "configError", "timed out");
        }
    }
}
