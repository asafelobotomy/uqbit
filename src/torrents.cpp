#include "torrents.h"

#include <QDateTime>
#include <QJsonArray>
#include <algorithm>

namespace uqbit {

QString stateGroup(const QString &state)
{
    if (state == "error" || state == "missingFiles" || state == "unknown")
        return QStringLiteral("error");
    if (state.startsWith("stopped") || state.startsWith("paused"))
        return QStringLiteral("stopped");
    if (state.startsWith("checking") || state == "moving" || state == "allocating")
        return QStringLiteral("checking");
    if (state.endsWith("UP") || state == "uploading")
        return QStringLiteral("seeding");
    return QStringLiteral("downloading");
}

TorrentModel::TorrentModel(QObject *parent) : QAbstractListModel(parent) {}

int TorrentModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QHash<int, QByteArray> TorrentModel::roleNames() const
{
    return {
        {HashRole, "hash"}, {NameRole, "name"}, {StateRole, "state"}, {GroupRole, "group"},
        {ProgressRole, "progress"}, {SizeRole, "size"}, {DownloadedRole, "downloaded"},
        {UploadedRole, "uploaded"}, {DlSpeedRole, "dlspeed"}, {UpSpeedRole, "upspeed"},
        {EtaRole, "eta"}, {RatioRole, "ratio"}, {SeedsRole, "seeds"}, {PeersRole, "peers"},
        {AddedRole, "addedOn"}, {SavePathRole, "savePath"}, {ContentPathRole, "contentPath"},
        {MagnetRole, "magnet"}, {CategoryRole, "category"}, {CompletedOnRole, "completedOn"},
        {QueueRole, "queue"}, {ForcedRole, "forced"},
    };
}

QVariant TorrentModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const QString hash = m_rows.at(index.row());
    const QVariantMap t = m_all.value(hash);
    switch (role) {
    case HashRole: return hash;
    case NameRole: return t.value("name");
    case StateRole: return t.value("state");
    case GroupRole: return stateGroup(t.value("state").toString());
    case ProgressRole: return t.value("progress").toDouble();
    case SizeRole: return t.value("size").toLongLong();
    case DownloadedRole: return t.value("downloaded").toLongLong();
    case UploadedRole: return t.value("uploaded").toLongLong();
    case DlSpeedRole: return t.value("dlspeed").toLongLong();
    case UpSpeedRole: return t.value("upspeed").toLongLong();
    case EtaRole: return t.value("eta").toLongLong();
    case RatioRole: return t.value("ratio").toDouble();
    case SeedsRole: return t.value("num_seeds").toInt();
    case PeersRole: return t.value("num_leechs").toInt();
    case AddedRole: return t.value("added_on").toLongLong();
    case SavePathRole: return t.value("save_path");
    case ContentPathRole: return t.value("content_path");
    case MagnetRole: return t.value("magnet_uri");
    case CategoryRole: return t.value("category");
    case CompletedOnRole: return t.value("completion_on").toLongLong();
    // The place in the queue (1 first; 0 when not queued) and whether it skips the queue.
    case QueueRole: return m_rank.value(hash);
    case ForcedRole: return t.value("force_start").toBool();
    }
    return {};
}

bool TorrentModel::shown(const QVariantMap &t) const
{
    if (!m_search.isEmpty() && !t.value("name").toString().contains(m_search, Qt::CaseInsensitive))
        return false;
    const QString g = stateGroup(t.value("state").toString());
    if (m_filter == "all")
        return true;
    if (m_filter == "finished")
        return t.value("progress").toDouble() >= 1.0;
    if (m_filter == "downloading")
        return g == "downloading" || (g == "checking" && t.value("progress").toDouble() < 1.0);
    return g == m_filter;
}

void TorrentModel::relayout()
{
    QList<QPair<int, QString>> queued;
    for (auto it = m_all.cbegin(); it != m_all.cend(); ++it)
        if (it.value().value("priority").toInt() > 0)
            queued.append({it.value().value("priority").toInt(), it.key()});
    std::sort(queued.begin(), queued.end());
    m_rank.clear();
    for (int i = 0; i < queued.size(); ++i)
        m_rank.insert(queued.at(i).second, i + 1);
    // Downloading: in queue order (the engine's priority, 1 first; 0 is not queued), the rest
    // newest first. The keys are read once, not at every comparison.
    const bool byQueue = m_filter == QLatin1String("downloading");
    struct Key {
        int queue;
        qint64 added;
        QString hash;
    };
    QList<Key> keys;
    for (auto it = m_all.cbegin(); it != m_all.cend(); ++it)
        if (shown(it.value()))
            keys.append({byQueue ? it.value().value("priority").toInt() : 0,
                         it.value().value("added_on").toLongLong(), it.key()});
    std::sort(keys.begin(), keys.end(), [](const Key &a, const Key &b) {
        if ((a.queue > 0) != (b.queue > 0))
            return a.queue > 0;
        if (a.queue != b.queue)
            return a.queue < b.queue;
        return a.added != b.added ? a.added > b.added : a.hash < b.hash;
    });
    QStringList next;
    next.reserve(keys.size());
    for (const Key &k : std::as_const(keys))
        next.append(k.hash);
    if (next == m_rows) {
        if (!m_rows.isEmpty())
            emit dataChanged(index(0), index(int(m_rows.size()) - 1));
        return;
    }
    const int before = int(m_rows.size());
    beginResetModel();
    m_rows = next;
    m_rowOf.clear();
    for (int i = 0; i < m_rows.size(); ++i)
        m_rowOf.insert(m_rows.at(i), i);
    endResetModel();
    if (before != m_rows.size())
        emit countChanged();
}

qint64 TorrentModel::apply(const QJsonObject &md)
{
    const bool full = md.value("full_update").toBool();
    const QJsonObject torrents = md.value("torrents").toObject();
    const QJsonArray removed = md.value("torrents_removed").toArray();
    // Only what this update names is looked at: with thousands of torrents, most updates
    // name a handful. `moved`: something that decides which rows show, or their order.
    QHash<QString, bool> wasDone;
    for (auto it = torrents.begin(); it != torrents.end(); ++it)
        if (m_all.contains(it.key()))
            wasDone.insert(it.key(), m_all.value(it.key()).value("progress").toDouble() >= 1.0);
    bool moved = full || !removed.isEmpty();
    if (full)
        m_all.clear();
    for (auto it = torrents.begin(); it != torrents.end(); ++it) {
        moved = moved || !m_all.contains(it.key());
        QVariantMap &t = m_all[it.key()];
        const QVariantMap changes = it.value().toObject().toVariantMap();
        for (const char *key : {"state", "priority", "added_on", "name"})
            moved = moved || changes.contains(QLatin1String(key));
        for (auto c = changes.cbegin(); c != changes.cend(); ++c)
            t.insert(c.key(), c.value());
        moved = moved || (wasDone.contains(it.key())
                          && wasDone.value(it.key()) != (t.value("progress").toDouble() >= 1.0));
    }
    for (const QJsonValue &gone : removed)
        m_all.remove(gone.toString());
    const QJsonObject server = md.value("server_state").toObject();
    if (!server.isEmpty() || full) {
        if (full)
            m_server.clear();
        for (auto it = server.begin(); it != server.end(); ++it)
            m_server.insert(it.key(), it.value().toVariant());
        emit serverChanged();
    }
    if (m_haveFull) {
        for (auto it = torrents.begin(); it != torrents.end(); ++it) {
            const QVariantMap &t = m_all.value(it.key());
            if (wasDone.contains(it.key()) && !wasDone.value(it.key())
                && t.value("progress").toDouble() >= 1.0)
                emit finished(it.key(), t.value("name").toString());
        }
    }
    m_haveFull = m_haveFull || full;
    record();
    if (moved) {
        relayout();
    } else {
        // Same rows in the same order: repaint only the ones that were named.
        for (auto it = torrents.begin(); it != torrents.end(); ++it) {
            const int row = m_rowOf.value(it.key(), -1);
            if (row >= 0)
                emit dataChanged(index(row), index(row));
        }
    }
    if (moved || !torrents.isEmpty())
        emit countsChanged();
    return md.value("rid").toInteger();
}

// About 6 minutes at one sample every 2 s.
static constexpr int kSamples = 180;
static constexpr qint64 kEveryMs = 1900;

void TorrentModel::record()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now - m_lastSample < kEveryMs)
        return;
    m_lastSample = now;
    for (auto it = m_history.begin(); it != m_history.end();)
        it = m_all.contains(it.key()) ? std::next(it) : m_history.erase(it);
    for (auto it = m_all.cbegin(); it != m_all.cend(); ++it) {
        QList<Sample> &list = m_history[it.key()];
        list.append({now, it.value().value("dlspeed").toDouble(), it.value().value("upspeed").toDouble(),
                     it.value().value("num_seeds").toInt(), it.value().value("num_leechs").toInt()});
        if (list.size() > kSamples)
            list.remove(0, list.size() - kSamples);
    }
}

QVariantMap TorrentModel::history(const QString &hash) const
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    QVariantList secs, down, up, seeds, peers;
    for (const Sample &s : m_history.value(hash)) {
        secs << double(now - s.at) / 1000.0;
        down << s.down;
        up << s.up;
        seeds << s.seeds;
        peers << s.peers;
    }
    return {{"secs", secs}, {"down", down}, {"up", up}, {"seeds", seeds}, {"peers", peers}};
}

void TorrentModel::clear()
{
    m_history.clear();
    m_all.clear();
    m_server.clear();
    m_haveFull = false;
    relayout();
    emit countsChanged();
    emit serverChanged();
}

void TorrentModel::setFilter(const QString &f)
{
    static const QStringList ok = {"all", "downloading", "seeding", "finished", "stopped", "error"};
    const QString v = ok.contains(f) ? f : QStringLiteral("all");
    if (v == m_filter)
        return;
    m_filter = v;
    relayout();
    emit filterChanged();
}

void TorrentModel::setSearch(const QString &s)
{
    if (s == m_search)
        return;
    m_search = s;
    relayout();
    emit searchChanged();
}

QVariantMap TorrentModel::get(const QString &hash) const
{
    QVariantMap t = m_all.value(hash);
    if (!t.isEmpty()) {
        t.insert("group", stateGroup(t.value("state").toString()));
        t.insert("queue_rank", m_rank.value(hash));
    }
    return t;
}

QVariantMap TorrentModel::counts() const
{
    int dl = 0, seed = 0, done = 0, stopped = 0, err = 0;
    for (const QVariantMap &t : m_all) {
        const QString g = stateGroup(t.value("state").toString());
        const bool complete = t.value("progress").toDouble() >= 1.0;
        if (g == "downloading" || (g == "checking" && !complete))
            ++dl;
        else if (g == "seeding")
            ++seed;
        else if (g == "stopped")
            ++stopped;
        else if (g == "error")
            ++err;
        if (complete)
            ++done;
    }
    return {{"all", int(m_all.size())}, {"downloading", dl}, {"seeding", seed},
            {"finished", done}, {"stopped", stopped}, {"error", err}};
}

} // namespace uqbit
