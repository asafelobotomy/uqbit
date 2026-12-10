// Slow mode (the engine's alternative speed limits and their schedule), the file names never
// to download (skip_patterns), and what a torrent's own limits are sent as.
#pragma once

#include "config.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QUrlQuery>
#include <QVariantMap>

namespace uqbit {

/// skip_patterns as a list ("*.lnk, *.scr" → {"*.lnk", "*.scr"}); empty when skip_files is off.
QStringList skipPatterns(const Config &config);
/// Whether a file inside a torrent ("Show/Extras/a.lnk") has a part (file or folder name) that
/// one of the patterns matches; * and ? are wildcards and case doesn't matter, as in the engine.
bool skippedByName(const QString &path, const QStringList &patterns);

/// Adds slow mode (alt_dl_limit, the scheduler) and the excluded file names to the engine's
/// preferences.
void addSpeedPrefs(QJsonObject &prefs, const Config &config);

/// The torrents/setShareLimits form for one torrent's seeding limits. `limits`: {ratio (-2 the
/// settings' default, -1 none, else the ratio), minutes (-2, -1 or minutes), action ("" or
/// "default", "stop", "remove"), mode (shareLimitsMode, kept)}; `inactive` keeps the engine's inactive seeding limit.
QUrlQuery shareLimitsForm(const QString &hash, const QVariantMap &limits, int inactive);

/// A torrent's limits as the window shows them, from its torrents/info entry: {download,
/// upload (KiB/s, 0 none), ratio, minutes (-2 default, -1 none), action, forced, queue}.
QVariantMap torrentLimits(const QVariantMap &torrent);

} // namespace uqbit
