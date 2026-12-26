# Changelog

## 0.16.3 — 2026-12-26

- The files that build and check uQbit are updated. Nothing changes in how it looks or works.

## 0.16.2 — 2026-12-26

- **A list of keyboard shortcuts.** F1, or Keyboard shortcuts at the top of the settings, shows every key uQbit has.

## 0.16.1 — 2026-12-23

- **Icon buttons can be reached with the keyboard.** Tab stops at them, a ring shows where you are, and Enter or Space presses one.

## 0.16.0 — 2026-12-23

The download window (the sheet that opens when you add a torrent), after an audit of it and of what people ask of the add dialog in other clients.

- **The file list uses the window.** It stopped at six or seven rows however tall the window was. It now grows to fill the room there is.
- **Tick by kind.** A chip for each kind of file in the torrent (Video, Audio, Subtitles, Pictures, Documents, Archives, Other) with how many and how big: one click skips or brings back all of that kind.
- **Largest first.** A button switches the file list between by name and largest first.
- **Folders used before.** The arrow beside "Save in" lists the last eight folders you saved to. Kept on this computer only.
- **Another name.** The pencil on a torrent gives it another name in your list. Its files and folders keep theirs.
- **A folder of its own, or none.** "Folder" chooses whether the files go in as the torrent has them, always in a folder named after it (for a torrent of one loose file), or loose with the torrent's own folder left out.
- Fixed: the icon of the picked torrent vanished when two or more were being added (accent on accent).

## 0.15.0 — 2026-12-22

Search, after an audit of the page and of what people ask of search in qBittorrent and its web interfaces.

- **The same torrent from several sites is one result.** It shows every site that has it ("a.org and 2 more") and the highest seed count any of them gave.
- **The best results are kept, not the first.** Past 500 results uQbit kept whichever arrived first, though it said "the best seeded". It now keeps the best seeded 1,000 of everything the plugins send.
- **Filter the results you have.** A box narrows the list by words in the name: every word must be there, a minus in front leaves a word out, quotes keep words together (`1080p -cam "season 2"`). Beside it, the fewest seeds and a size range in GB, both remembered for the next search. "Hide ones with no seeds" became "seeds at least 1". One button clears the filters.
- **Newest first.** Results show when the site published them (where the plugin says) and sort by it.
- **Earlier searches.** The arrow in the search box (or the Down key) lists your last 15 searches; "Forget earlier searches" empties it. Kept on this computer only.
- **One plugin at a time.** Beside the category, pick a single plugin to ask instead of all of them. The category is remembered.
- **A right-click menu on results**: Add, open its page, copy the magnet link or the name, only this source. A double-click adds; the arrow keys move through the results and Enter adds.
- When a search is done, the line under the box names the plugins that sent nothing back, since a plugin whose site has gone looks just like one with no matches.
- The list is redrawn only when new results arrive, not every second while a search runs.
- The note about searches and the VPN says what 0.13.9 made true: searches are held while the VPN is down.

## 0.14.1 — 2026-12-22

- Screen readers say what the search field and the box for links are.

## 0.14.0 — 2026-12-22

- **A port through the VPN.** New switch in Privacy (and `vpn_port_forward`): uQbit asks the VPN for a port that lets peers reach you through it, keeps asking every 45 seconds as the VPN wants, and has the engine listen on whatever port it is given. That finds more peers and seeds better behind a VPN. It speaks NAT-PMP the way Proton VPN's port forwarding does (a P2P server, with NAT-PMP turned on for the connection); the request can only leave by the VPN's own connection, never by your router. A small service beside the engine does it, so it works with the window closed; `uqbit forward status` shows the port. With a VPN whose gateway isn't the first address of its network, set `vpn_gateway`.
- **Check my torrent address.** New button in Privacy (and `uqbit address`): shows the address peers and trackers see for your torrents, and says whether that is the VPN's or your own. uQbit remembers, on this computer only, the address your connection has without a VPN, so it can warn when torrents still show it while a VPN is connected. For comparison it asks one site (icanhazip.com; `address_check_url` changes it, empty asks nobody) which address the rest of the computer shows.
- uQbit no longer names itself to the sites it downloads the blocklist and tracker lists from.

## 0.13.10 — 2026-12-22

- **Lighter on the processor.** With the window hidden in the tray or minimised, uQbit asks the engine for news every five seconds, not every second, and stops reading the open torrent's details. With the window open, the list repaints only the torrents that changed and is re-sorted only when the order can have changed, and a torrent's file and tracker lists are read less often than its numbers. Measured with 3,000 torrents: about a fifth less work for the list, and about 40% less with a 20,000-file torrent open.
- uQbit looks for qBittorrent's own search plugins once a minute, not every ten seconds.

## 0.13.9 — 2026-12-22

- **"VPN only" now holds everything, not just torrents.** With the VPN down, torrents already sent nothing, but a search, a web link to a torrent, a plugin install and the blocklist and tracker list updates still went out by your ordinary connection. uQbit now holds those too and says why; magnet links are still taken, and wait for the VPN like any torrent. (With the VPN up they go by your system's default route, which is the VPN unless you set up split tunnelling.)
- With "VPN only" on, the engine no longer asks your router to open a port (UPnP, NAT-PMP) or looks for peers on your home network.
- The engine no longer downloads a country database it had no use for.

## 0.13.8 — 2026-12-22

- **The torrent engine's sandbox has no way out.** The engine could reach your session's message bus, and through it start a program outside its sandbox, with the whole home folder in reach. It needed the bus only to tell you a download had finished and to start the virus scan. Now it leaves a note in one folder and a small service outside the sandbox does both, after checking that the note points into one of the engine's own folders. The engine no longer sees the bus at all.
- **The engine can read uQbit's records and not change them.** The list of folders it may use, the remembered VPN and the scan results were writable from inside the sandbox, so a broken-into engine could have added folders for itself or wiped a scan's verdict.

## 0.13.7 — 2026-12-22

- **A folder with a colon in its name works.** Saving to a folder such as "Show: Season 1" left its torrents failing with an error on newer systemd, because the colon cut the folder's name in two where uQbit tells the engine's sandbox which folders it may use.
- **The engine is never given your whole home folder.** uQbit refuses your home folder itself, a folder that holds it, and hidden folders such as ~/.ssh or ~/.config as a place to save, and says why. Any of them would have let the sandboxed engine into everything the sandbox hides.
- uQbit sends its password only to an engine of your own: if another user's program has taken the engine's port, it says so and sends nothing.
- The engine answers only requests addressed to 127.0.0.1 or localhost, which shuts out web pages that point a name of their own at this machine.
- A torrent's name is shown as written in notifications, too.
- The remembered VPN name is saved only when it changes, not every few seconds.

## 0.13.6 — 2026-12-22

- **A torrent's name can no longer make uQbit contact a web address.** A torrent name, a file name or a tracker's message written as web markup made the window fetch a picture from any address it named, directly and outside the VPN, which showed your real address to whoever wrote it. Every text in the window is now shown exactly as written, and a check keeps it so.

## 0.13.5 — 2026-12-22

- **Scroll bars are thin and stay where you can see them.** Every list shows a thin scroll bar while there is more than fits, in uQ's colours and with room of its own, so it never covers a row. Settings › Look and layouts › Windows in uQ sets how wide it is and whether it hides until you scroll (uQ 0.3.112 or newer).

## 0.13.4 — 2026-12-22

- Every problem this app can report has a way out in uQ's Settings › Problems: a button that fixes it, a page to open or a command to copy. A crash record can be read only by you.

## 0.13.3 — 2026-12-22

- **Changed settings stand out.** In the app's settings and on its page in uQ Settings, a setting that isn't at its default is tinted, and a button beside it says what the default is and puts it back. The highlighter button in uQ Settings turns the marks off everywhere.

## 0.13.2 — 2026-12-21

The window opens about a fifth faster: Settings, the add sheet and the other dialogs are built when you first open them, not at start.

## 0.13.1 — 2026-12-21

- **Lighter on the bar.** Every look at the torrents starts a program, so the bar icon now looks every 10 seconds instead of every 3 (still every 1.5 s with its popup open, and every 3 s while the VPN rule holds torrents back), and the quick settings tile every 2 minutes while quick settings is closed. Both look at once when they come into view.
- The Settings page stops asking the engine while another page is shown.

## 0.13.0 — 2026-12-14

- **Keyboard and controller reach everything.** Tab into the torrent list and Up/Down (or a controller's d-pad) pick a torrent; Home/End jump to either end, Return opens its folder, and the Menu key or Shift+F10 opens its right-click menu. Space, Delete and Escape work on it as before. The add sheet's torrents take the keyboard too (Return or Space picks one). A focus ring shows where you are.
- Every click target has a keyboard path, checked in CI by uQ's shared `check-uq-nav.sh` (uq-nav 1.0.0).

## 0.12.2 — 2026-12-11

- **Settings page looks like uQ's own.** An icon on every setting row in its uQ Settings page, and the page laid out like uQ's own.

## 0.12.1 — 2026-12-11

- Menus, drop-downs, buttons, switches and messages come from uQ's shared controls (uq-qml 1.0.0), so they look and behave as in the other uQ apps.
- oysterAV scans follow uQ's shared contract (uq-handoff 1.0.0): a busy scanner is waited on for up to five minutes.
- Settings and the default torrent app use uQ's shared code (uq-qtapp 1.0.0) to read and write the settings file and `mimeapps.list`; the keys are unchanged.

## 0.12.0 — 2026-12-10

- **The queue, in your hands.** A torrent waiting its turn shows its place ("Queued #2"); Details and the right-click menu move it first, up, down or last, or start it now whatever the queue says (and put it back). The Downloading list is in queue order.
- **Each torrent's own limits**: Limits… (right-click, or the button in Details) sets its download and upload speed, the ratio and time it seeds for, and whether it then stops or leaves the list; anything left "As in Settings" follows the settings. Details sums them up in one line.
- **Slow mode**: the button next to the speeds swaps the usual limits for slower ones (1 MiB/s down and 128 KiB/s up unless you change `slow_download_limit` / `slow_upload_limit`), and the sidebar says so while it's on. It can turn on by itself at set times and days (`slow_schedule`, `slow_from`, `slow_to`, `slow_days`; uQ Settings › Torrents › Transfers). `uqbit slow on|off|toggle|status`, and `uqbit status --json` says `slow`.
- **Skip risky files**: files named like Windows shortcuts and scripts, web shortcuts and .desktop launchers (`*.lnk, *.scr, *.pif, *.vbs, *.vbe, *.hta, *.cpl, *.url, *.desktop`) are set to Skip when a torrent is added, by the engine too when the add sheet is off. The add sheet says how many it skipped and you can still tick one. Change the list in Settings › Downloads or uQ Settings (`skip_files`, `skip_patterns`).
- **Graphs in Details**: the last few minutes of the torrent's download and upload speed, and of the seeds and peers it's connected to.

## 0.11.0 — 2026-12-10

- **Every torrent goes in by its magnet link.** A .torrent file you open is turned into its own magnet link (made from its info hash, with its trackers); the engine reads the file first, so it still starts with its files known. A link to a .torrent on a site, and a search result that points at a site's page, go to the engine, which gets the torrent (through the search plugin that found it) and says what's in it; uQbit then adds it by its magnet link. A magnet link found in the search results for the same torrent adds its trackers. `uqbit add FILE.torrent` does the same. Engines older than qBittorrent 5.1 get the .torrent as before.
- **Pick what to download before it starts.** The add sheet shows the torrent's folders and files with their sizes: tick or untick a file or a whole folder, and give each one a priority (Skip, Normal, High, Maximum). A magnet link's file list is asked for from peers first, through the engine, so the VPN rule holds for that too; the sheet says when no peer has answered yet, and it can still be added. The free-space line counts only the files you picked.
- **Seeds and leeches in the add sheet** for a search result, as the site lists them; the torrent's magnet link and hash with a copy button; torrents already in your list are marked and left out.
- **How it downloads**: first in the queue or after the others, in order (to play while it downloads), first and last pieces first.
- **Search** marks results that are already in your list.
- **Details**: each file has a priority too, and shows its path inside the torrent (S01/e01 and S02/e01 differ); the swarm's seeds and leeches show next to the peers you're connected to; a magnet still waiting for its details says so instead of "-1 × 0 B" and "0 files".
- Fixes: busy spinners were drawn in the theme's border colour and barely showed; drop-downs now share one themed list and chevron; Open torrent starts in Downloads.

## 0.10.2 — 2026-12-09

- **The engine no longer sees your home.** The engine's sandbox used to make your home read-only, which still let the engine (and so anything that got into it over the network) read your documents, keys and browser profiles. Now your home is hidden from it: it sees only its profile, uQbit's state folder, the download folder and the folders you added torrents to. The search plugins' sandbox is closed the same way. The list of folders from older versions is rewritten the first time the engine starts (`uqbit engine prepare`, one extra restart); nothing to do by hand.

## 0.10.1 — 2026-12-07

- uQ's shared kits at 1.2.0. uq-consts 1.2.0 teaches its path helpers about Flatpak; uQbit only carries its QML files (`UqThemeBase.qml`, `UqPick.qml`), where just the version line changes, so nothing looks or works differently. CI's shared uQ workflows are pinned at uQ 0.3.85.

## 0.10.0 — 2026-12-06

- **Torrents show in hauler.** With hauler 0.6.0 or newer running, every torrent that isn't complete yet appears in hauler's list (and uQ's Downloads island) as "uQbit via qbittorrent", with its progress and speed, until it finishes. Pause and Resume in hauler pause and start the torrent here; Remove in hauler stops it (its files stay) and stops listing it. Torrents that were already complete when uQbit started aren't listed. hauler's "downloads from other apps" setting off, or no hauler, and nothing changes.

## 0.9.1 — 2026-12-06

- **Its own tray icon.** The tray shows uQbit's mark, a magnet pulling a download in, instead of the plain down arrow that looked like every other download app's (hauler's included). It is drawn in the theme's text colour, so it reads on a light or a dark bar, and redrawn when uQ changes the theme.

## 0.9.0 — 2026-12-06

- **Sort search results.** By best match, seeds, leechers, size, name or source, either way round, and hide the ones with no seeds. uQbit remembers the choice (`~/.config/uqbit/window.conf`). Best match weighs how alive a torrent is (its seeds, and how many of its peers are seeds) by how much of what you searched for its name has.
- **See where results come from.** A strip above the results lists each source with its results and seeds, and narrows the list to one. The recommended source (best typical seeds and fewest dead results) has a star, here and on its results. Badges mark the best match, the most seeded and the most leeched result.
- **Add… asks first.** Adding a search result opens the add sheet, like a magnet link or a .torrent file: its category, where it saves, and whether it starts. A link to a site's page is turned into the torrent first by the plugin that found it (its own downloader, held in the same kind of sandbox as the engine), so the sheet shows its real name, size and files. If that can't run, the engine adds it straight away, as before.
- **The add sheet shows the disk.** How much the torrents hold against the free space where they'll save, with a bar, and a warning in red when they won't fit. A magnet link shows the size its site listed.
- Result lines say "leechers", not "peers", to match the sort.

## 0.8.0 — 2026-12-05

- **An AppImage for any distribution.** Each release also gets `uqbit-x86_64.AppImage`: built on Arch with every library it loads (Qt, the C library and loader included), so the one file runs on old and new distributions alike. CI builds it on every pull request, then launches it on Ubuntu and checks that it opens a window and follows a uQ theme change. qbittorrent-nox is inside; uQbit runs the AppImage itself again (`$APPIMAGE`) for the engine and for the after-download command, so they still work after the AppImage's own mount is gone.
- **A Flatpak for other distributions.** Each release gets `uqbit.flatpak`, built on Flathub's KDE runtime (6.11) with qbittorrent-nox 5.3 and libtorrent 2.1 built in, as Flathub's own qBittorrent does. CI builds it on every pull request, installs it and checks that it opens a window and follows a uQ theme change. Virus scans and NetworkManager VPN detection stay with the AUR package. The AUR package stays the way to install on Arch.
- **Make default works from a Flatpak.** Inside a Flatpak uQbit writes the host's `~/.config/mimeapps.list`, not its own sandbox copy.
- **uq-theme 1.2.0.** Inside a Flatpak the app reads uQ's theme from the host's `~/.local/state/uq`, not its own sandbox folder.

## 0.7.4 — 2026-12-05

- Errors, codes and ids have a Copy to clipboard icon beside them that copies exactly what they say (uQ's uq-copy kit).

## 0.7.3 — 2026-12-04

- **A choice looks the same as everywhere in uQ.** The view and filter shown in the sidebar, the open tab in Settings and the current entry of a drop-down list are a solid fill in the accent colour with a frame. The entry under the pointer or the keyboard is the same fill and frame seen through, in the right-click menu too (uQ's `UqPick`, from `uq-consts` 1.1.0).

## 0.7.2 — 2026-12-04

- **The mouse wheel only scrolls.** Turning the wheel with the pointer over a drop-down box (the search category, a torrent's category) changed it. The wheel now scrolls the view and never changes a control (uQ's `uq-wheel` kit, pinned in `uq/native.toml`). An open drop-down list still scrolls. uQbit's page in uQ Settings gets the same fix with uQ 0.3.65.

## 0.7.1 — 2026-11-30

- **uQbit's page in uQ Settings loads again.** In 0.7.0 the list of settings the page may change had grown past the length uQ accepts for one rule (533 characters, limit 512), so uQ refused the whole page. The same list is now written shorter.
- CI checks the page with uQ's own `uqctl integrations check`, so this is caught before a release, and the page tests use uQ's pinned page test kit (`uq-pagetest` 1.0.0).

## 0.7.0 — 2026-11-30

A Settings dialog in the window, categories, virus scanning and tracker lists by name.

- **Settings in the window** (the Settings row on the left, or Ctrl+,): four tabs, Downloads,
  Categories, Virus scan and Trackers. Folders, limits, the queue and startup stay on uQ
  Settings' Torrents page, which has the new switches too.
- **Categories, from the torrent itself.** uQbit looks at a new torrent's files (what most of
  its bytes are) or, for a magnet link, its name, and files it under Films, TV, Music, Books,
  Games, Software or Pictures (`auto_category`, on by default). A magnet link with nothing to
  go by gets its category once its files are known. The add sheet shows each torrent's
  category and lets you pick another; a torrent's panel changes it later; the list shows it.
  The Categories tab adds and removes categories, each with a folder of its own if you like.
  `uqbit add --category NAME`.
- **Automatic torrent management** (`auto_management`, off by default): the category decides
  the folder. A torrent saves to its category's folder (`~/Downloads/Films` and so on, unless
  the category has its own) and moves there when its category changes. Picking another folder
  in the add sheet keeps that torrent out of it.
- **Finished downloads are scanned for viruses** (`scan_downloads`, on by default) with
  oysterAV (`oyst-cli scan`), or with ClamAV when oysterAV isn't installed (clamdscan when its
  daemon answers, else clamscan). The engine runs `uqbit finished` when a download completes,
  so it works with the window closed; the scan runs outside the engine's sandbox, as a
  transient user unit. uQbit only looks: it never deletes or moves a file. A threat raises a
  notification that stays, marks the torrent "Threat found" and, with `when_threat` = stop
  (the default), stops it so it isn't shared on. A torrent's panel shows what its scan said
  and scans it again. `uqbit scan status`, `uqbit scan --all`, `uqbit scan ID...` (exit 1 on a
  threat, 3 when something couldn't be checked); `uqbit status --json` has a `scan` object.
- **Tracker lists by name, kept in sync.** `tracker_sources` picks from eight public lists:
  ngosang's best (on by default), all, HTTPS-only and by-address lists, XIU2's
  TrackersListCollection (best, all), newTrackon's stable list and adysec's best. Links to
  other lists still go in `tracker_lists`. The lists refresh daily, and now reach the torrents
  already in the list too (`trackers_existing`, on by default): a public torrent gets the
  trackers it lacks and loses the ones a list has dropped, unless that tracker is working for
  it. Private torrents are never touched. Each tracker now goes in a tier of its own, so a
  torrent announces to all of them and not only to the first that answers. `uqbit trackers
  sync` brings the torrents in line without a download.
- Downloads of lists go through the system's proxy (`https_proxy`) when there is one.
- `uqbit list --json` has each torrent's `category`, `save_path` and `scan`.

## 0.6.1 — 2026-11-23

- **uQbit follows uQ's Reduce motion** and takes its look from uQ's shared theme base. `qml/Theme.qml` is now `UqThemeBase` (vendored unchanged from uQ's `native/uq-consts`, uq-consts 1.0.0), so its colours, corners, type scale and speeds are the same as uQ's other apps. Headings are 1.5× the body size (was 1.6×) and small text is 1 pt smaller than the body (was 1.5 pt).
- uq-theme 1.1.0 (reads `tokens.json`'s `motion`) and uq-diag 1.0.1. CI checks every vendored kit and the problem codes with one script, `scripts/check-uq-native.sh`, from `uq/native.toml`; it replaces `check-uq-theme.sh`, `check-uq-diag.sh` and `check-diag-codes.sh`.

## 0.6.0 — 2026-11-22

- **qBittorrent's search plugins work in uQbit.** uQbit's engine has a profile of its own, so
  plugins installed into qBittorrent's plugin folder (by qBittorrent, or by tools such as
  qbit-plugin-dl) never reached it. uQbit now brings them in by itself: it looks at
  `~/.local/share/qBittorrent/nova3/engines` (and the Flatpak's and the old `data/` path) every
  10 seconds, installs new or changed plugins through the engine (a copy goes through uQbit's
  profile, so the sandboxed engine never reads your other folders) and removes the ones it
  brought in once they are deleted there. A plugin of the same name that you installed in
  uQbit is left alone. On by default (`import_plugins`, the Search card under General in uQ
  Settings); the Plugins sheet marks them "from qBittorrent's plugin folder". `uqbit plugins
  status|import`.

## 0.5.1 — 2026-11-22

- **uQbit's problems show in uQ.** uQbit uses uQ's shared uq-diag module (`src/uqdiag.*`, uq-diag 1.0.0): a crash of the window or the CLI leaves a crash record (with a backtrace) that uQ 0.3.35 lists on Settings › Problems with a report to copy, and the engine's start-up errors log in uQ's format with codes (`UQBIT-001` the engine isn't installed, `UQBIT-002` its profile couldn't be set up, `UQBIT-003` it couldn't start) that `uqctl explain`, `uqctl log` (which reads `uqbit-engine.service`) and the Problems page explain from `/usr/share/uq/diag/uqbit.toml`. CI checks the vendored copy and that the codes and the list agree.

## 0.5.0 — 2026-11-22

- **Tracker lists.** Add links to public tracker lists (such as ngosang/trackerslist), up to
  10 of them (`tracker_lists`, space-separated, or the Tracker lists card under Transfers in
  uQ Settings). uQbit downloads them, merges them without repeats (at most 500 trackers) and
  has the engine add them to new public torrents, so those find more peers; private torrents
  keep only their own trackers. They refresh every day (a failed refresh keeps the last list
  and tries again in an hour). The engine's own "trackers from a URL" takes only one link and
  needs qBittorrent 5.1, so uQbit does the fetching itself. `uqbit trackers status|update`,
  and `uqbit status --json` has a `trackers` object.

## 0.4.0 — 2026-11-22

Tabs in uQ Settings, startup and the tray.

- **The Torrents page in uQ Settings has tabs**: General, Startup, Folders, Transfers and
  Privacy, instead of one long list. Settings remembers the last one, and searching a setting
  opens its tab.
- **Open uQbit when you log in** (`launch_on_login`): an XDG autostart entry
  (`~/.config/autostart/io.github.asafelobotomy.uqbit.desktop`), which uQ's Startup page lists
  too. **Start in the tray** (`start_in_tray`) opens it as `uqbit --hidden`: no window, just the
  tray icon; a second start at login leaves the running one alone.
- **Tray icon** (a StatusNotifierItem, shown in uQ's Tray island) while any tray setting is
  on: click it to show or hide the window; its menu shows the window, pauses or resumes every
  torrent, or quits. Its tooltip has the speeds. **Close to the tray** (`close_to_tray`) and
  **minimise to the tray** (`minimize_to_tray`) hide the window there instead. With no tray to
  hold it, closing quits and a hidden start opens the window, so uQbit is never out of reach.
- uQbit's window is now a QApplication (Qt Widgets, part of qt6-base) for the tray menu.
- Moves like the rest of uQ: uQ's motion speeds and easing for the switch, toast, buttons and
  progress line, and colours fade on hover.

## 0.3.0 — 2026-11-22

Folder and torrent management in uQ Settings (Apps › Torrents) and `uqbit config`.

- **Folders card.** The save folder, a folder for unfinished downloads (`incomplete_folder`;
  finished torrents move to the save folder), a watched folder whose .torrent files are added
  by themselves and then deleted there (`watch_folder`), how each torrent's files land
  (`content_layout`: original, subfolder, no_subfolder), `.!qB` on unfinished files
  (`incomplete_extension`) and reserving disk space up front (`preallocate`).
- **Queue and seeding card.** How many torrents download, seed and run at once
  (`max_active_downloads`, `max_active_uploads`, `max_active_torrents`; qBittorrent's 3, 3 and
  5 by default, 0 for no limit, all 0 turns the queue off), a seeding time limit (`seed_time`,
  minutes) beside the ratio, and whether a torrent that is done seeding stops or leaves the
  list with its files kept (`when_seeded`).
- The sandboxed engine may write to the unfinished and watched folders too. Changing any folder
  with `uqbit config set` (or the page) updates the sandbox and restarts the engine once when
  it needs a new folder; before, a new save folder set there wasn't writable until uQbit's
  window restarted the engine.

## 0.2.0 — 2026-11-22

Privacy, search, a sandbox and uQ's bar.

- **VPN kill switch.** "Only through the VPN" binds the engine to the VPN's connection
  (NetworkManager's WireGuard device, else an up tunnel such as wg*, tun*, proton*; Tailscale
  doesn't count). While the VPN is down the engine is bound to nothing, so torrents stop instead
  of leaking; changing the binding drops the connections the engine already had. The window,
  `uqbit status` and the uQ widgets say whether torrents are protected right now.
- **Private by default:** peers must encrypt, anonymous mode is on, and peers on a public
  blocklist of monitoring and anti-piracy addresses (Naunter's BT_BlockLists, refreshed weekly)
  are blocked. LAN and loopback ranges are taken out of the list so local peers still work.
- **Search** through qBittorrent's search plugins (needs Python): results as they come, best
  seeded first, added through the plugin when the result is a page. A Plugins sheet adds
  qBittorrent's own plugins in one click, any other by its https link, turns them on and off and
  updates them.
- **Sandboxed engine.** `uqbit-engine.service` sees the system and the home folder read-only and
  may write only its profile, uQbit's state folder, the download folder and folders torrents were
  added to (uQbit keeps a `folders.conf` drop-in for them and restarts the engine when a new one
  is needed). No new privileges, no capabilities, a system-call filter. Restarts on a crash (at
  most 5 times in 5 minutes), runs at low CPU and I/O priority, throttled past 2 GiB.
- **uQ integration:** an icon in uQ's Status island (filled while downloading, a warning dot
  while the VPN holds torrents back) whose popup has the speeds, the counts, the VPN state,
  Pause all, Resume all and Open uQbit; a Torrents tile in quick settings with a switch; and a
  Privacy card on the Settings page.
- `uqbit status [--json]`, `pause-all`, `resume-all`, `show` and `blocklist status|update`.
- Tested with qBittorrent Enhanced Edition's engine (qbittorrent-enhanced-nox 5.2.4.10), which
  Bindle now installs for uQbit.

## 0.1.0 — 2026-11-21

First release.

- A Qt Quick window that follows uQ's theme live (shared uq-theme module 1.0.0), driving
  qbittorrent-nox (or qbittorrent-enhanced-nox) in its own profile over the Web API on
  127.0.0.1, with a random password only this user can read.
- Opens magnet links and .torrent files (command line, drop, paste, file dialog); add sheet with
  name, size, folder and start-now; one window per session over D-Bus.
- List with filters, search, totals and free space; details with files to skip, trackers and
  every action (start, stop, open folder, copy magnet, recheck, reannounce, remove with or
  without files).
- Keeps seeding after the window closes (setting); `uqbit-engine.service` to start at login.
- "Download finished" notifications from the engine, even with the window closed.
- `uqbit config|default|engine|add|list` and a uQ Settings page (Apps › Torrents).
