#include "config.h"

#include "trackersources.h"

#include <QDir>

namespace uqbit {

/// Any of the named tracker sources, space-separated.
static QString sourcesPattern()
{
    QStringList ids;
    for (const TrackerSource &s : trackerSources())
        ids << QString::fromLatin1(s.id);
    const QString one = "(" + ids.join('|') + ")";
    return "^(" + one + "( " + one + "){0," + QString::number(ids.size() - 1) + "})?$";
}

const QList<Key> &keys()
{
    static const QList<Key> all = {
        {"download_folder", "text", QStringLiteral("~/Downloads"), {},
         QStringLiteral("^~?/[^\\x00-\\x1f]{0,511}$"),
         "Where new torrents save their files."},
        {"ask_before_adding", "bool", true, {}, {},
         "Show the torrent and its folder before adding it."},
        {"start_added", "bool", true, {}, {},
         "Start downloading a torrent as soon as it is added."},
        {"auto_management", "bool", false, {}, {},
         "Automatic torrent management: a torrent saves to its category's folder (one named after the category inside the download folder, unless the category has a folder of its own) and moves there when its category changes."},
        {"auto_category", "bool", true, {}, {},
         "Give a new torrent a category worked out from the torrent itself: its files (films, music, books…) or, for a magnet link, its name."},
        {"scan_downloads", "bool", true, {}, {},
         "Scan each finished download for viruses with oysterAV, or with ClamAV when oysterAV isn't installed."},
        {"when_threat", "choice", QStringLiteral("stop"),
         {QStringLiteral("stop"), QStringLiteral("warn")}, {},
         "When a scan finds a threat: stop the torrent so it isn't shared on (stop), or only say so (warn). uQbit never deletes or moves the files."},
        {"notify_finished", "bool", true, {}, {},
         "Show a notification when a download finishes."},
        {"keep_running", "bool", true, {}, {},
         "Keep downloading and seeding after the window closes."},
        {"start_on_login", "bool", false, {}, {},
         "Start the torrent engine when you log in."},
        {"launch_on_login", "bool", false, {}, {},
         "Open uQbit when you log in (an XDG autostart entry, which uQ's Startup page lists)."},
        {"start_in_tray", "bool", false, {}, {},
         "When uQbit opens at login, keep its window closed and wait in the tray."},
        {"close_to_tray", "bool", false, {}, {},
         "Closing the window keeps uQbit in the tray instead of quitting it."},
        {"minimize_to_tray", "bool", false, {}, {},
         "Minimising the window hides it to the tray."},
        {"download_limit", "int", 0, {}, {}, "Download limit in KiB/s (0: none).", 0, 1000000},
        {"upload_limit", "int", 0, {}, {}, "Upload limit in KiB/s (0: none).", 0, 1000000},
        {"slow_download_limit", "int", 1024, {}, {},
         "Download limit in KiB/s while slow mode is on (0: none).", 0, 1000000},
        {"slow_upload_limit", "int", 128, {}, {},
         "Upload limit in KiB/s while slow mode is on (0: none).", 0, 1000000},
        {"slow_schedule", "bool", false, {}, {},
         "Turn slow mode on by itself between slow_from and slow_to on slow_days."},
        {"slow_from", "text", QStringLiteral("08:00"), {}, QString::fromLatin1(kClockPattern),
         "When scheduled slow mode starts (24-hour HH:MM)."},
        {"slow_to", "text", QStringLiteral("20:00"), {}, QString::fromLatin1(kClockPattern),
         "When scheduled slow mode ends (24-hour HH:MM)."},
        {"slow_days", "choice", QStringLiteral("every_day"), slowDayChoices(), {},
         "The days scheduled slow mode runs: every_day, weekdays, weekends or one day (monday … sunday)."},
        {"skip_files", "bool", true, {}, {},
         "Never download files whose names match skip_patterns (they are set to Skip when a torrent is added)."},
        {"skip_patterns", "text", QString::fromLatin1(kDefaultSkipPatterns), {},
         QStringLiteral("^[^\\x00-\\x1f]{0,2000}$"),
         "File or folder names never to download, separated by commas; * matches anything, ? one character, case doesn't matter."},
        {"seed_ratio", "int", 0, {}, {},
         "Stop seeding a torrent once it has uploaded this many times its size (0: never; when_seeded says what happens).", 0, 100},
        {"incomplete_folder", "text", QString(), {}, QStringLiteral("^(~?/[^\\x00-\\x1f]{0,511})?$"),
         "Keep unfinished downloads here and move them to the download folder when they finish (empty: off)."},
        {"watch_folder", "text", QString(), {}, QStringLiteral("^(~?/[^\\x00-\\x1f]{0,511})?$"),
         "Add .torrent files saved to this folder by themselves, then delete them there (empty: off)."},
        {"content_layout", "choice", QStringLiteral("original"),
         {QStringLiteral("original"), QStringLiteral("subfolder"), QStringLiteral("no_subfolder")}, {},
         "How a torrent's files land in the folder: as the torrent has them (original), always in a folder of their own (subfolder), or never in one (no_subfolder)."},
        {"incomplete_extension", "bool", false, {}, {},
         "Add .!qB to files that haven't finished downloading."},
        {"preallocate", "bool", false, {}, {},
         "Reserve the disk space for a torrent's files when it's added."},
        {"max_active_downloads", "int", 3, {}, {},
         "Download at most this many torrents at once; the rest wait their turn (0: no limit).", 0, 999},
        {"max_active_uploads", "int", 3, {}, {},
         "Seed at most this many torrents at once (0: no limit).", 0, 999},
        {"max_active_torrents", "int", 5, {}, {},
         "At most this many torrents downloading or seeding at once (0: no limit).", 0, 999},
        {"seed_time", "int", 0, {}, {},
         "Stop seeding a torrent after this many minutes (0: never).", 0, 525600},
        {"when_seeded", "choice", QStringLiteral("stop"),
         {QStringLiteral("stop"), QStringLiteral("remove")}, {},
         "What happens when a torrent reaches seed_ratio or seed_time: stop it, or remove it from the list (its files stay)."},
        {"tracker_sources", "text", QStringLiteral("ngosang-best"), {}, sourcesPattern(),
         "The public tracker lists to keep in sync, by name, separated by spaces (empty: none): ngosang-best, ngosang-all, ngosang-https, ngosang-ip, xiu2-best, xiu2-all, newtrackon-stable, adysec-best. Refreshed daily."},
        {"trackers_existing", "bool", true, {}, {},
         "Keep the torrents already in the list in sync with the tracker lists too, not only new ones. Private torrents are never touched."},
        {"tracker_lists", "text", QString(), {},
         QStringLiteral("^(https://[^\\s\\x00-\\x1f]{1,500}( https://[^\\s\\x00-\\x1f]{1,500}){0,9})?$"),
         "More tracker lists, by link: up to 10 https:// links, separated by spaces (empty: none). Refreshed daily."},
        {"import_plugins", "bool", true, {}, {},
         "Use the search plugins in qBittorrent's plugin folder too (what qBittorrent or qbit-plugin-dl installed there)."},
        {"webui_port", "int", 17845, {}, {},
         "The local port uQbit talks to its engine on (127.0.0.1 only).", 1024, 65535},
        {"vpn_only", "bool", false, {}, {},
         "Send torrent traffic only through your VPN, and stop it while the VPN is down."},
        {"vpn_interface", "text", QString(), {}, QStringLiteral("^[A-Za-z0-9_.:@-]{0,15}$"),
         "The VPN's network interface (empty: the one that is up)."},
        {"vpn_port_forward", "bool", false, {}, {},
         "Ask the VPN for a port that lets peers reach you through it (NAT-PMP, as Proton VPN's port forwarding), and keep the engine listening on it."},
        {"vpn_gateway", "text", QString(), {},
         QStringLiteral("^([0-9]{1,3}(\\.[0-9]{1,3}){3})?$"),
         "The VPN's gateway for port forwarding (empty: worked out from the VPN's address, 10.2.0.1 with Proton VPN)."},
        {"address_check_url", "text", QStringLiteral("https://icanhazip.com"), {},
         QStringLiteral("^(https://[^\\s\\x00-\\x1f]{1,500})?$"),
         "The site \u201cCheck my torrent address\u201d asks for this computer's ordinary address (empty: none is asked)."},
        {"encryption", "choice", QStringLiteral("require"),
         {QStringLiteral("require"), QStringLiteral("prefer"), QStringLiteral("allow")}, {},
         "Connect only to peers that encrypt (require), prefer encryption, or allow either."},
        {"anonymous_mode", "bool", true, {}, {},
         "Don't tell peers and trackers which client and version you run, or your local port."},
        {"blocklist", "bool", true, {}, {},
         "Block peers on a public list of known monitoring and anti-piracy addresses."},
        {"blocklist_url", "text", QString::fromLatin1(kDefaultBlocklist), {},
         QStringLiteral("^https://[^\\s\\x00-\\x1f]{1,500}$"),
         "Where the blocklist comes from (p2p, dat or p2b, optionally gzipped)."},
    };
    return all;
}

const Key *findKey(const QString &name) { return uqsettings::find(keys(), name); }

QString configPath() { return uqsettings::configPath("UQBIT_CONFIG", QStringLiteral("uqbit")); }

QString stateDir() { return uqsettings::xdgDir("XDG_STATE_HOME", "/.local/state") + "/uqbit"; }

QString profileDir()
{
    const QString env = qEnvironmentVariable("UQBIT_PROFILE");
    if (QDir::isAbsolutePath(env))
        return env;
    return uqsettings::xdgDir("XDG_DATA_HOME", "/.local/share") + "/uqbit";
}

QString expandHome(const QString &path) { return uqsettings::expandHome(path); }

} // namespace uqbit
