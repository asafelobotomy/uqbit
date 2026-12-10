// uQbit's settings: one JSON file (~/.config/uqbit/config.json) that the window, the CLI
// (`uqbit config ...`) and uQ Settings' page all read and write. Only known keys with valid
// values are ever written; a bad or missing file means the defaults.
#pragma once

#include "uqsettings.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace uqbit {

/// The blocklist uQbit uses unless told otherwise: Naunter's BT_BlockLists (p2p, gzipped),
/// rebuilt daily from the iBlocklist level 1 and similar lists.
inline constexpr auto kDefaultBlocklist =
    "https://raw.githubusercontent.com/Naunter/BT_BlockLists/master/bt_blocklists.gz";

/// Files no torrent should bring onto a Linux desktop unasked: Windows shortcuts and scripts
/// that run when opened, web shortcuts, and .desktop launchers posing as videos.
inline constexpr auto kDefaultSkipPatterns =
    "*.lnk, *.scr, *.pif, *.vbs, *.vbe, *.hta, *.cpl, *.url, *.desktop";
/// A 24-hour time, "08:00".
inline constexpr auto kClockPattern = "^([01][0-9]|2[0-3]):[0-5][0-9]$";
/// slow_days' choices, in the engine's order (scheduler_days 0-9).
QStringList slowDayChoices();

using Key = uqsettings::Key;

/// Every setting, in the order the page and `config show` list them.
const QList<Key> &keys();
const Key *findKey(const QString &name);

/// $UQBIT_CONFIG, else $XDG_CONFIG_HOME/uqbit/config.json, else ~/.config/uqbit/config.json.
QString configPath();
/// $XDG_STATE_HOME/uqbit (the engine's password), else ~/.local/state/uqbit.
QString stateDir();
/// $UQBIT_PROFILE, else $XDG_DATA_HOME/uqbit, else ~/.local/share/uqbit: the engine's own
/// profile (qBittorrent keeps its settings, torrents and resume data there).
QString profileDir();
/// "~/x" -> "$HOME/x"; anything else unchanged.
QString expandHome(const QString &path);

class Config : public uqsettings::Settings {
public:
    explicit Config(QString path = configPath()) : Settings(keys(), std::move(path)) {}
};

} // namespace uqbit
