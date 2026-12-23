# uQbit

uQ's torrent app: qBittorrent's engine running in the background, driven from a Qt Quick window
that follows the uQ theme.

uQbit doesn't reimplement BitTorrent. It runs `qbittorrent-nox` (or qBittorrent Enhanced
Edition's `qbittorrent-enhanced-nox`) in a profile of its own and talks to it over its Web API
on 127.0.0.1, so you get qBittorrent's engine with a window that looks like the rest of uQ.

![The torrent list](docs/screenshots/torrents.png)

## What it does

- **Opens magnet links and .torrent files** from the browser, Files, the command line or a drop
  on the window, and can be the default app for both (`uqbit default set`, or the button in
  the window and in uQ Settings).
- **Magnet first**: every torrent is added by its magnet link. A .torrent file's is made from its
  info hash (the engine reads the file first, so it starts with its files known); a web link or a
  search result's page is fetched by the engine, through the plugin that found it.
- **Add sheet**: the torrent's name, size, seeds and leeches (from a search), its folders and
  files with a tick and a priority each (Skip, Normal, High, Maximum; a magnet's files come from
  peers first; chips tick or skip a whole kind of file, and the list sorts largest first), another
  name for it in your list, where it saves (`~/Downloads` by default, with the folders used
  before) and the free space there, its place in the queue, a folder of its own or none,
  in-order or first-and-last-pieces-first downloading, and whether it starts now.
  Turn it off to add straight away.
- **List**: progress, speed and time left for each torrent, filtered by All, Downloading,
  Seeding, Finished, Stopped and Errors, with search. Totals and free space at the bottom left.
- **Details**: start or stop, open the folder, copy the magnet link, check the files again,
  remove (with or without the files), pick which files to download and their priority, the
  swarm's seeds and leeches, trackers, its place in the queue (move it, or start it now), its
  own speed and seeding limits, and graphs of the last few minutes' speed, seeds and peers.
- **Slow mode**: one button swaps the speed limits for slower ones, by hand or on a schedule
  (`uqbit slow on|off|toggle|status`).
- **Skip risky files**: Windows shortcuts and scripts, web shortcuts and .desktop launchers in a
  torrent are set to Skip when it's added (the list is yours to change).
- **Keeps seeding after the window closes** (or not: a setting), and can start the engine at
  login through a systemd user service (`uqbit-engine.service`).
- **Notifies you when a download finishes**, even with the window closed (the engine runs
  `uqbit finished`).
- **Scans finished downloads for viruses** with oysterAV, or with ClamAV when oysterAV isn't
  installed. It only looks: a threat is shown on the torrent and in a notification, and the
  torrent stops so it isn't shared on; the files stay where they are.
- **Categories**, worked out from the torrent itself (Films, TV, Music, Books, Games,
  Software, Pictures) or picked by you, and **automatic torrent management**: the category
  decides the folder.
- **Tracker lists kept in sync**: pick from ngosang, XIU2, newTrackon and adysec lists (or add
  links to others); their trackers are refreshed daily on your public torrents.
- **Settings** in the window (Ctrl+,): downloads, categories, the virus scan and trackers.
- **Speed limits and a seeding ratio** that stops a torrent once it has shared enough.
- **One window**: opening a link while uQbit is open adds it in that window.
- **Startup and the tray**: opens at login if you like, in the tray if you like; closing or
  minimising can hide the window to a tray icon (click to show, menu to pause, resume or quit).
- **Search** with qBittorrent's search plugins (run by the engine; needs Python 3): results
  sorted by best match, seeds, leechers, size, date, name or source (either way round,
  remembered). The same torrent from several sites is one result. A filter box narrows what
  was found by words (`1080p -cam "season 2"`), fewest seeds and size; the search box keeps
  your last 15 searches; one plugin can be asked instead of all. A strip shows the sources the results came from, stars the
  recommended one (best seeded, fewest dead) and narrows the list to one; badges mark the best
  match, the most seeded and the most leeched. Add… opens the add sheet (category, folder, free
  space), with a site's page turned into its torrent by the plugin that found it. A right-click copies the link or name. The Plugins sheet installs the official plugins,
  turns them on or off, updates them, removes them, or installs one from an https:// link.
  Plugins in qBittorrent's own plugin folder (`~/.local/share/qBittorrent/nova3/engines`, or
  the Flatpak's), such as the ones qbit-plugin-dl installs, show up in uQbit by themselves
  within seconds and follow that folder: changed ones are updated, deleted ones go away
  (`import_plugins`, on by default; `uqbit plugins status|import`).
- **Privacy by default**: encryption required, anonymous mode on, and a blocklist of known bad
  peers (refreshed weekly; local and LAN ranges are kept out of it). Change any of it from the
  shield in the sidebar, `uqbit config set` or uQ Settings.
- **VPN only** (off by default): torrents use only the VPN's network interface (WireGuard,
  OpenVPN, Proton, Mullvad and the like, found by itself or fixed with `vpn_interface`). When
  the VPN drops, the engine is bound to an interface that doesn't exist, so nothing leaks;
  torrents carry on when it comes back. The window and the uQ icon show the state.
- **A port through the VPN** (off by default): asks the VPN's gateway for a public port
  (NAT-PMP, the way Proton VPN's port forwarding works: a P2P server, with NAT-PMP turned on),
  renews it every 45 seconds and has the engine listen on it, so peers can reach you through
  the VPN. The request leaves only by the VPN's interface. `uqbit-forward.service` does it
  beside the engine (without systemd, a process uQbit starts).
- **Check my torrent address**: the address peers and trackers see for your torrents, and
  whether it is the VPN's or your own. Your connection's own address is remembered on this
  computer only, so uQbit can warn when torrents still show it while a VPN is connected.
- **uQ Status icon and quick tile**: speeds, counts and the VPN state in uQ's bar, with pause
  and resume all.
- **uQ Settings page** (Apps › Torrents): default app, engine status with start and stop,
  tabs for General (default app, engine, adding), Startup (login, tray), Folders (save,
  unfinished, watched), Transfers (queue, seeding, speed, slow mode) and Privacy (VPN, encryption,
  blocklist).

![Search](docs/screenshots/search.png)
![Search plugins](docs/screenshots/plugins.png)
![Privacy](docs/screenshots/privacy.png)
![uQ Settings › Torrents](docs/screenshots/uq-settings.png)
![Details of a torrent](docs/screenshots/details.png)
![Adding a torrent, with a light uQ theme](docs/screenshots/add-light.png)

## Keys

| Key | Does |
|---|---|
| Ctrl+O | open .torrent files |
| Ctrl+L | add magnet links |
| Ctrl+V | add the magnet links on the clipboard |
| Ctrl+F | search the list (or the search field in Search) |
| Ctrl+K | search with the plugins |
| Space | start / stop the selected torrent |
| Delete | remove the selected torrent |
| Ctrl+1…4 | All, Downloading, Seeding, Finished |
| Esc | close the details |
| Ctrl+Q | quit (the engine keeps running unless you turned that off) |

## Command line

```
uqbit [MAGNET|FILE.torrent|URL]...    open the window (and add these)
uqbit --hidden                        start in the tray (what the login entry runs)
uqbit add [--folder DIR] [--stopped] MAGNET|FILE|URL...
uqbit list [--json]                   the torrents, newest first
uqbit engine status|start|stop [--json]
uqbit engine run                      the engine in the foreground (what the systemd unit runs)
uqbit config show [--json]            every setting with its value and default
uqbit config set KEY VALUE            download_folder, ask_before_adding, start_added,
                                      notify_finished, keep_running, start_on_login (true/false),
                                      download_limit, upload_limit (KiB/s, 0 = none),
                                      seed_ratio (0 = never stop), webui_port
uqbit config reset KEY
uqbit default status [--json]         does uQbit open .torrent files and magnet links?
uqbit default set
uqbit status [--json]                 engine, speeds, counts, VPN and privacy (what uQ polls)
uqbit address [--json]                the address peers see for your torrents (exit 1: your own, with a VPN on)
uqbit forward status [--json]         the port open through the VPN
uqbit pause-all | resume-all
uqbit slow on|off|toggle|status [--json]   slow mode (slow_download_limit, slow_upload_limit)
uqbit show                            open the window
uqbit blocklist status|update [--json]
uqbit trackers status|update|sync [--json]  the tracker lists public torrents are kept in sync with
uqbit scan status [--json]            the virus scanner (oysterAV, else ClamAV) and what it found
uqbit scan --all | ID...              scan finished downloads now
uqbit plugins status|import [--json]   search plugins from qBittorrent's plugin folder
```

Startup and tray: `launch_on_login`, `start_in_tray`, `close_to_tray`, `minimize_to_tray`
(`start_on_login` starts only the engine).

Folder settings: `incomplete_folder`, `watch_folder` (empty = off), `content_layout`
(original/subfolder/no_subfolder), `incomplete_extension`, `preallocate`. Queue and seeding:
`max_active_downloads`, `max_active_uploads`, `max_active_torrents` (0 = no limit), `seed_time`
(minutes), `when_seeded` (stop/remove). Tracker lists: `tracker_sources` (named lists,
space-separated: ngosang-best, ngosang-all, ngosang-https, ngosang-ip, xiu2-best, xiu2-all,
newtrackon-stable, adysec-best), `tracker_lists` (up to 10 https:// links, space-separated),
`trackers_existing` (also keep the torrents already added in sync); refreshed daily. Categories:
`auto_category`, `auto_management`. Slow mode: `slow_download_limit`, `slow_upload_limit`
(KiB/s), `slow_schedule`, `slow_from`, `slow_to` (HH:MM), `slow_days` (every_day, weekdays,
weekends, monday … sunday). Skipped files: `skip_files`, `skip_patterns` (comma-separated,
`*` and `?` wildcards). Virus scan: `scan_downloads`, `when_threat` (stop/warn). `uqbit config show` lists every setting with its help.

Privacy settings: `vpn_only`, `vpn_interface` (empty = find it), `vpn_port_forward`,
`vpn_gateway` (empty = the first address of the VPN's network), `address_check_url`
(the site asked for the computer's ordinary address; empty = none), `encryption`
(require/prefer/allow), `anonymous_mode`, `blocklist`, `blocklist_url`.

## How it runs the engine

- Profile: `~/.local/share/uqbit` (qBittorrent keeps its own settings, torrents and resume data
  there), so it never shares state with a qBittorrent you run yourself.
- WebUI: 127.0.0.1 only, port 17845 by default (`webui_port`), user `uqbit`, with a random
  password in `~/.local/state/uqbit/webui-password` (mode 0600). uQbit writes its PBKDF2 hash
  into the profile before each start; nothing else in the profile is touched.
- Start: `systemctl --user start uqbit-engine.service` when systemd's user manager is there,
  else `uqbit engine run` detached (log in `~/.local/state/uqbit/engine.log`).
- uQbit's settings (folder, limits, ratio, privacy, the "finished" notification) are pushed to
  the engine when it connects and whenever they change.
- The service restarts the engine if it crashes (at most 5 times in 5 minutes), runs it at low
  priority with memory and task limits, and sandboxes it: no new privileges, no capabilities,
  the system read-only, and of your home only its profile, uQbit's state folder, the download
  folder and the folders you added torrents to (kept in a drop-in, `uqbit-engine.service.d/
  folders.conf`, that uQbit updates). The rest of your home (documents, keys, browser
  profiles) is not there for the engine at all. Adding a torrent to a new folder restarts the
  engine once to let it see that folder.

## Build

Qt 6.5+ (Core, Gui, Quick, QuickControls2, DBus, Network), zlib and CMake:

```
cmake -B build -G Ninja && cmake --build build && ctest --test-dir build
```

Runtime: `qbittorrent-nox` 4.6 or newer (5.x preferred) or `qbittorrent-enhanced-nox`.
Search needs `python`; VPN detection uses NetworkManager when it's there. On Arch:
`paru -S uqbit` (AUR).

On other distributions: each release has `uqbit.flatpak` (Flathub's KDE runtime, with qbittorrent-nox and libtorrent built in). Install it with `flatpak install --user uqbit.flatpak`. The engine runs inside the sandbox, started by uQbit (there is no systemd unit there). Virus scans (oysterAV or ClamAV on the host) and finding the VPN through NetworkManager are not available in the Flatpak; the kill switch still goes by interface name. `packaging/flatpak/` holds the manifest; CI builds it and checks that it opens a window.

Or the AppImage: each release also has `uqbit-x86_64.AppImage`, one file that runs on any x86_64 distribution (built on Arch with every library it needs, the C library included). Make it executable and run it. It follows uQ's theme too, but it doesn't add itself to the app menu or the file associations; an AppImage manager such as Gear Lever does that. qbittorrent-nox is inside it and uQbit starts it from there; virus scans and VPN detection use what the system has (oysterAV or ClamAV, NetworkManager). `packaging/appimage/` holds the build; CI builds it on Arch and checks that it opens a window on Ubuntu.

## Licence

GPL-3.0-or-later.
