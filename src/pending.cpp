// The add sheet's torrents on their way to the engine. Every one is added by its magnet link:
// a .torrent file's is made from its info hash (and the engine reads the file first, so its
// files are known at once); a torrent's web link, or a search result's page, is handed to the
// engine, which downloads it (through the search plugin that found it) and says what's in it;
// a magnet link's files come from peers, through the engine, so the VPN rule holds for that too.
// While the sheet is open uQbit keeps asking (torrents/fetchMetadata) until the files are known,
// so they can be picked and given priorities before anything downloads.
#include "app.h"
#include "guard.h"
#include "speedlimits.h"
#include "categories.h"
#include "torrentfile.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

#include <algorithm>

namespace uqbit {

namespace {
// qBittorrent 5.1: fetchMetadata, parseMetadata and torrents/add with filePriorities.
constexpr auto kMetadataApi = "2.11.9";

QString sourceOf(const QVariantMap &item)
{
    return item.value("kind") == "file" ? QString() : item.value("input").toString();
}

/// The engine's word for where a torrent's files go: its own folder or none ("" = as set).
QString layoutName(const QString &asked)
{
    return asked == "folder" ? QStringLiteral("Subfolder")
           : asked == "loose" ? QStringLiteral("NoSubfolder")
           : asked == "original" ? QStringLiteral("Original") : QString();
}

/// A hash the engine wrote, "" when it is all zeros (no such version of the torrent).
QString realHash(const QString &h)
{
    return h.count('0') == h.size() ? QString() : h.toLower();
}

/// What fetchMetadata/parseMetadata said, as an item's files: [{path, size, index}].
QVariantList filesFrom(const QJsonArray &files, QVariantList *priorities)
{
    QVariantList out;
    for (const QJsonValue &v : files) {
        const QJsonObject f = v.toObject();
        out << QVariantMap{{"path", f.value("path").toString(f.value("name").toString())},
                           {"size", f.value("length").toDouble(f.value("size").toDouble())},
                           {"index", int(out.size())}};
        *priorities << (f.contains("priority") ? f.value("priority").toInt() : 1);
    }
    return out;
}
} // namespace

bool App::checkPendingItem(QVariantMap &item)
{
    const QString hash = item.value("hash").toString();
    if (hash.isEmpty() || !item.value("ok").toBool())
        return true;
    for (const QVariant &v : std::as_const(m_pending))
        if (v.toMap().value("hash") == hash && v.toMap().value("input") != item.value("input"))
            return false;
    if (!m_torrents.get(hash).isEmpty()) {
        item.insert("ok", false);
        item.insert("exists", true);
        item.insert("error", tr("Already in your list"));
        return true;
    }
    // The same torrent's magnet links in the search results: their trackers find more peers.
    QStringList more;
    for (const QVariant &r : std::as_const(m_results)) {
        const QString url = r.toMap().value("url").toString();
        if (!url.startsWith("magnet:"))
            continue;
        const QJsonObject m = describeMagnet(url);
        if (m.value("hash").toString() == hash)
            for (const QJsonValue &t : m.value("trackers").toArray())
                more << t.toString();
    }
    if (!more.isEmpty() && !item.value("magnet").toString().isEmpty())
        item.insert("magnet", addTrackers(item.value("magnet").toString(), more));
    if (!item.contains("priorities")) {
        const QVariantList files = item.value("files").toList();
        item.insert("priorities", QVariantList(files.size(), 1));
        skipByName(item);
    }
    return true;
}

void App::skipByName(QVariantMap &item) const
{
    // skip_patterns: the engine skips these too, but the sheet shows it and lets it be undone.
    const QStringList patterns = skipPatterns(m_config);
    const QVariantList files = item.value("files").toList();
    QVariantList p = item.value("priorities").toList();
    int skipped = 0;
    for (int i = 0; i < files.size() && i < p.size(); ++i)
        if (skippedByName(files.at(i).toMap().value("path").toString(), patterns)) {
            p[i] = 0;
            ++skipped;
        }
    item.insert("priorities", p);
    item.insert("skipped_names", skipped);
}

void App::fetchPendingMetadata()
{
    if (!m_client || m_status != "ready")
        return; // engineReady() calls again
    const bool can = apiAtLeast(m_apiVersion, kMetadataApi);
    bool asking = false;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    for (int i = 0; i < m_pending.size(); ++i) {
        QVariantMap item = m_pending.at(i).toMap();
        if (item.value("meta") != "fetching" || !item.value("ok").toBool())
            continue;
        if (!can && item.value("kind") == "url" && !item.value("downloader").toString().isEmpty()) {
            // An older engine can't fetch a search result's page: the plugin's downloader does.
            QVariantMap r{{"url", item.value("input")}, {"engine", item.value("downloader")},
                          {"name", item.value("name")}, {"size", item.value("size")},
                          {"site", item.value("source")}};
            m_pending.removeAt(i--);
            emit pendingChanged();
            fetchResult(r);
            continue;
        }
        if (!can) {
            // Added as it is; its files show once it's in the list.
            item.insert("meta", "failed");
            item.insert("meta_error", tr("This engine can't show the files before adding (qBittorrent 5.1 or later can)"));
            m_pending[i] = item;
            emit pendingChanged();
            continue;
        }
        if (!item.contains("since")) {
            item.insert("since", now);
            m_pending[i] = item;
        }
        asking = true;
        const QString source = sourceOf(item);
        if (m_metaAsking.contains(source))
            continue;
        m_metaAsking.insert(source);
        m_client->fetchMetadata(source, item.value("downloader").toString(),
                                [this, source](const Reply &r) {
            m_metaAsking.remove(source);
            applyMetadata(source, r);
        });
    }
    if (asking && !m_metaTimer.isActive())
        m_metaTimer.start();
    else if (!asking)
        m_metaTimer.stop();
}

void App::applyMetadata(const QString &source, const Reply &r)
{
    int i = 0;
    while (i < m_pending.size() && sourceOf(m_pending.at(i).toMap()) != source)
        ++i;
    if (i >= m_pending.size())
        return; // dropped meanwhile
    QVariantMap item = m_pending.at(i).toMap();
    if (item.value("meta") != "fetching")
        return;
    const QJsonObject o = QJsonDocument::fromJson(r.body).object();
    if (!r.ok()) {
        item.insert("meta", "failed");
        item.insert("meta_error", r.error);
        if (item.value("kind") == "url") { // nothing to add without the torrent
            item.insert("ok", false);
            item.insert("error", tr("Couldn't get the torrent: %1").arg(r.error));
        }
        m_pending[i] = item;
        emit pendingChanged();
        return;
    }
    const QJsonObject info = o.value("info").isObject() ? o.value("info").toObject() : o;
    const QString v1 = realHash(o.value("infohash_v1").toString());
    const QString v2 = realHash(o.value("infohash_v2").toString());
    if (!v1.isEmpty() || !v2.isEmpty())
        item.insert("hash", torrentId(v1, v2));
    if (r.status == 202 || !info.contains("files")) {
        m_pending[i] = item; // still asking; the hash may be known already
        emit pendingChanged();
        return;
    }
    QVariantList priorities;
    const QVariantList files = filesFrom(info.value("files").toArray(), &priorities);
    QStringList trackers;
    const QJsonArray tr = info.contains("trackers") ? info.value("trackers").toArray() : o.value("trackers").toArray();
    for (const QJsonValue &t : tr)
        trackers << (t.isObject() ? t.toObject().value("url").toString() : t.toString());
    const QString name = info.value("name").toString();
    const double size = info.value("length").toDouble();
    if (item.value("kind") == "magnet")
        item.insert("magnet", addTrackers(item.value("input").toString(), trackers));
    else
        item.insert("magnet", buildMagnet(v1, v2, name, qint64(size), trackers));
    if (!name.isEmpty())
        item.insert("name", name);
    item.insert("size", size);
    item.remove("size_guess");
    item.insert("files", files);
    item.insert("file_count", int(files.size()));
    item.insert("files_complete", true);
    item.insert("priorities", priorities);
    skipByName(item);
    item.insert("private", info.value("private").toBool());
    item.insert("meta", "ready");
    if (m_config.boolean("auto_category") && item.value("category").toString().isEmpty())
        item.insert("category", guessCategory(name, QJsonArray::fromVariantList(files)));
    m_pending[i] = item;
    if (!checkPendingItem(item))
        m_pending.removeAt(i); // it turned out to be one that's waiting already
    else
        m_pending[i] = item;
    emit pendingChanged();
}

void App::cancelMetadata(const QVariant &v)
{
    const QVariantMap item = v.toMap();
    // The engine keeps what it fetched until it's added; let it go (qBittorrent 5.3+).
    if (m_client && item.value("kind") != "file" && item.value("meta") != "failed")
        m_client->cancelFetchMetadata(sourceOf(item), [](const Reply &) {});
}

void App::retryMetadata(int index)
{
    if (index < 0 || index >= m_pending.size())
        return;
    QVariantMap item = m_pending.at(index).toMap();
    item.insert("meta", "fetching");
    item.remove("since");
    item.remove("meta_error");
    if (item.value("kind") == "url" && !item.value("exists").toBool()) {
        item.insert("ok", true);
        item.remove("error");
    }
    m_pending[index] = item;
    emit pendingChanged();
    fetchPendingMetadata();
}

void App::setPendingPriority(int index, const QVariantList &files, int priority)
{
    if (index < 0 || index >= m_pending.size() || !QList<int>{0, 1, 6, 7}.contains(priority))
        return;
    QVariantMap item = m_pending.at(index).toMap();
    QVariantList p = item.value("priorities").toList();
    for (const QVariant &f : files) {
        const int at = f.toInt();
        if (at >= 0 && at < p.size())
            p[at] = priority;
    }
    item.insert("priorities", p);
    m_pending[index] = item;
    emit pendingChanged();
}

void App::sendPending(const QString &folder, bool start, const QVariantMap &options)
{
    const QString wide = folderRefusal(folder);
    if (!wide.isEmpty()) {
        emit notice(wide);
        return;
    }
    struct One {
        QString magnet, input, kind, category, rename;
        QByteArray torrent;
        QList<int> priorities;
    };
    auto list = std::make_shared<QList<One>>();
    const bool magnets = apiAtLeast(m_apiVersion, kMetadataApi);
    for (const QVariant &v : std::as_const(m_pending)) {
        const QVariantMap item = v.toMap();
        if (!item.value("ok").toBool())
            continue;
        One one{item.value("magnet").toString(), item.value("input").toString(),
                item.value("kind").toString(), item.value("category").toString(),
                item.value("rename").toString(), {}, {}};
        if (one.kind == "file") {
            QFile f(one.input);
            if (!f.open(QIODevice::ReadOnly))
                continue;
            one.torrent = f.readAll();
        }
        // Priorities only when every file is known and one of them was changed (or the skip
        // list matched one: what was picked then wins over the engine's own skipping).
        const QVariantList p = item.value("priorities").toList();
        if (item.value("files_complete").toBool() && p.size() == item.value("file_count").toInt()
            && (item.value("skipped_names").toInt() > 0
                || std::any_of(p.begin(), p.end(), [](const QVariant &x) { return x.toInt() != 1; })))
            for (const QVariant &x : p)
                one.priorities << x.toInt();
        const QString hash = item.value("hash").toString().toLower();
        if (one.category.isEmpty() && hash.size() == 40 && item.value("meta") != "ready"
            && m_config.boolean("auto_category") && m_awaitingCategory.size() < 200)
            m_awaitingCategory << hash; // a magnet with nothing to go by: its files will say
        list->append(one);
    }
    for (const QVariant &v : std::as_const(m_pending))
        forgetTemp(v); // read above: uQbit's own downloaded .torrent files can go
    m_pending.clear();
    emit pendingChanged();
    const int n = int(list->size());
    if (n == 0)
        return;
    // Automatic management decides the folder, unless another one was picked for these.
    const bool manage = m_config.boolean("auto_management") && folder == downloadFolder();
    auto send = [this, list, folder, start, n, manage, magnets, options] {
        if (!m_client)
            return;
        auto left = std::make_shared<int>(n);
        auto failed = std::make_shared<QString>();
        for (const One &one : std::as_const(*list)) {
            AddOptions how{folder, start, one.category, manage, one.priorities,
                           options.value("top").toBool(), options.value("sequential").toBool(),
                           options.value("firstLast").toBool(), one.rename,
                           layoutName(options.value("layout").toString())};
            auto done = [this, n, folder, manage, left, failed, category = one.category](const Reply &r) {
                const QJsonObject j = QJsonDocument::fromJson(r.body).object();
                if (!r.ok())
                    *failed = tr("Couldn't add: %1").arg(r.error);
                else if (r.body.trimmed().startsWith("Fails") || j.value("failure_count").toInt() > 0)
                    *failed = tr("Already added, or not a torrent");
                if (--*left > 0)
                    return;
                const QString where = manage && !category.isEmpty() ? category : prettyFolder(folder);
                emit notice(!failed->isEmpty() ? *failed
                            : n == 1 ? tr("Added to %1").arg(where)
                                     : tr("Added %1 torrents").arg(n));
                poll();
            };
            if (magnets && !one.magnet.isEmpty())
                m_client->addMagnet(one.magnet, one.torrent, how, done);
            else if (one.kind == "file")
                m_client->addMagnet(QString(), one.torrent, how, done); // an older engine: the file
            else
                m_client->add({one.magnet.isEmpty() ? one.input : one.magnet}, {}, how, done);
        }
    };
    // The sandboxed engine writes only where it was allowed to: a new folder restarts it.
    if (!makeWritable(folder, send))
        send();
}

} // namespace uqbit
