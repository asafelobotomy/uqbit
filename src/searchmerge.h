// What a search keeps of the results its plugins send: the same torrent found on several
// sites becomes one result, and past the cap the best seeded ones stay.
#pragma once

#include <QJsonArray>
#include <QString>
#include <QVariantList>

namespace uqbit {

/// What tells two results apart: the torrent's id when the link is a magnet link (lower-case,
/// hex or base32 as written), else the link itself.
QString resultKey(const QString &url);

/// Adds the engine's results (search/results' `results`) to `list`, best seeded first, at most
/// `cap`. A result is {name, url, size, seeds, leechers, site, engine, page, date, sites}:
/// `date` is when the site says it was published (seconds, 0 when it doesn't), `sites` every
/// source that had it and `engines` every plugin that found it. A repeat of one already there adds its source and keeps the higher
/// counts. Returns whether `list` changed.
bool mergeResults(QVariantList &list, const QJsonArray &raw, int cap);

} // namespace uqbit
