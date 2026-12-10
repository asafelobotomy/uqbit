# Agent notes for uQbit

| Path | What |
|---|---|
| `src/config, engine, client, torrents, torrentfile, defaultapp, notify, privacy, autostart, trackers, plugins, cli, cli_status, cli_trackers, cli_plugins` | `uqbit_core`: no window. The CLI and `tests/core` use only this |
| `src/engine` | the engine's profile, WebUI password (PBKDF2 hash like qBittorrent's), start/stop through systemd or detached |
| `src/client` | qBittorrent Web API v2 client (logs in by itself; `wait()` for the CLI) |
| `src/torrents` | `TorrentModel`: merges sync/maindata, filters and searches |
| `src/categories` | the category worked out from a torrent's files or name (`auto_category`) |
| `src/scan`, `src/cli_scan` | virus scans: oysterAV (`oyst-cli scan PATH --ndjson`, oysterAV's docs/cli/gui-contract.md), else ClamAV; records in `<state>/scans.json`; `uqbit finished` is what the engine runs on completion |
| `src/trackers`, `trackersources.h`, `trackersync` | tracker lists: named sources, download and merge, and bringing existing public torrents in line |
| `src/manage` | the App's side of categories, scans and tracker lists (the Settings dialog) |
| `src/privacy` | VPN interface detection and state, blocklist download/format/private-range filter |
| `src/engine` (sandbox) | the systemd drop-in listing the folders the engine may write |
| `src/app`, `src/single`, `src/protect`, `src/search` | the `App` QML singleton (protect: VPN binding loop; search: search API and plugins); one window per session over D-Bus |
| `src/pending`, `src/client_meta` | the add sheet's torrents: every one added by its magnet link (a .torrent's made from its hash; links and search pages via the engine's `torrents/fetchMetadata`), files and priorities (`filePriorities`), `parseMetadata` before a .torrent's magnet; engines before API 2.11.9 get the file |
| `src/speedlimits`, `src/torrentops`, `src/cli_slow` | slow mode (alternative limits + scheduler prefs), the skip list (`excluded_file_names`, and Skip in the add sheet), one torrent's limits (`setShareLimits` needs `shareLimitsMode` and `shareLimitAction` on qBt 5.2+), queue moves and force start |
| `qml/StatGraph`, `TorrentModel::history` | the Details graphs: ~6 min of samples per torrent, kept while the window polls |
| `qml/AddSheet`, `AddItemRow`, `ContentPicker`, `filetree.js` | the add sheet; the file tree and its helpers are Node-tested (`tests/gui/filetree.test.mjs`) |
| `tests/rig` | a live swarm on 127.0.0.1 (tracker, seeder, fake search plugin) to drive the add sheet by hand under Xvfb |
| `src/searchadd` | adding a search result through the add sheet: the plugin's nova2dl.py turns a page link into a .torrent (in `<state>/fetch`, sandboxed with systemd-run when the engine unit runs), else search/downloadTorrent |
| `src/hauler` | `HaulerLink`: unfinished torrents listed in hauler (its `track` JSON-RPC on haulerd's socket); pause/resume/remove asked there come back as start/stop; `tests/core/tst_hauler.cpp` uses a fake haulerd |
| `src/tray` | the tray icon (QSystemTrayIcon → StatusNotifierItem); the window is a QApplication for its menu |
| `qml/` | the window; pure helpers in `qml/logic.js` and `qml/results.js` (search results: sort, sources, badges), Node-tested |
| `uq/pages/uqbit` | the uQ Settings page (uq_api 2); every command is a `uqbit` subcommand |
| `uq/widgets/uqbit`, `uqbit-quick` | uQ bar icon and quick tile (uq_api 1), from `uqbit status --json`; `logic.js`/`Caption.qml` are copies, keep them equal |
| `tests/sandbox/run.sh` | runs the real unit under `systemd --user` (CI job `sandbox`, Ubuntu) |

Rules: the engine's WebUI listens on 127.0.0.1 only and needs the password; never turn on
`LocalHostAuth=false` or bind elsewhere. Never touch a profile other than uQbit's own. qBittorrent
5 renamed pause/resume to stop/start: keep the fallback. Every text the uQ page shows goes
through `UqLabel`, every widget text through `ctx.UqText`. With `vpn_only` on, the engine must
stay bound to the VPN or to `uqbit-novpn`, never to all interfaces. Keep the blocklist's private
range filter (lists block 127/8 and the LAN). Never leave the window hidden with no tray icon to bring it back. Scanning only looks: never delete, move or quarantine a file, and never call a download clean unless the scanner said so. Tracker syncing never touches a torrent the engine doesn't say is public. Keep files under ~400 lines.

Verify: `cmake --build build && ctest --test-dir build && node --test 'tests/**/*.test.mjs' &&
qmltestrunner -import tests/uq/stub -input tests/uq/tst_page.qml && qmltestrunner -input
tests/uq/tst_widget.qml && sh tests/gui/smoke.sh build` and `uqctl integrations check uq/
--no-programs`
(the smoke test needs qbittorrent-nox and runs as a normal user).

Release: bump `VERSION` (and the metainfo release) in a PR; merging it tags vX.Y.Z and runs
release.yml, whose `aur` artifact holds the AUR files. The AUR push is manual.
