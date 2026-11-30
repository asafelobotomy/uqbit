// Tracker lists for the torrents already in the engine (see trackers.h).
#include "client.h"
#include "trackers.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include <memory>

namespace uqbit {

TrackerChange trackerChange(const QJsonArray &present, const QStringList &before,
                            const QStringList &now)
{
    QSet<QString> has;
    QSet<QString> working;
    for (const QJsonValue &v : present) {
        const QJsonObject t = v.toObject();
        const QString url = t.value("url").toString();
        // "** [DHT] **" and the like are not trackers.
        if (!url.contains(QLatin1String("://")))
            continue;
        has.insert(url);
        if (t.value("status").toInt() == 2)
            working.insert(url);
    }
    TrackerChange c;
    const QSet<QString> wanted(now.cbegin(), now.cend());
    for (const QString &t : now)
        if (!has.contains(t))
            c.add << t;
    for (const QString &t : before)
        if (!wanted.contains(t) && has.contains(t) && !working.contains(t))
            c.remove << t;
    return c;
}

namespace {

struct Sync {
    Client *client;
    QStringList before;
    QStringList now;
    QStringList hashes;
    std::function<void(const QString &, int)> done;
    int changed = 0;
    QString error;
};

void next(const std::shared_ptr<Sync> &s)
{
    if (s->hashes.isEmpty()) {
        s->done(s->error, s->changed);
        return;
    }
    const QString hash = s->hashes.takeFirst();
    s->client->get("torrents/trackers", {{"hash", hash}}, [s, hash](const Reply &r) {
        if (!r.ok()) {
            next(s); // removed meanwhile
            return;
        }
        const TrackerChange c = trackerChange(QJsonDocument::fromJson(r.body).array(), s->before, s->now);
        if (c.add.isEmpty() && c.remove.isEmpty()) {
            next(s);
            return;
        }
        ++s->changed;
        auto remove = [s, hash, c] {
            if (c.remove.isEmpty()) {
                next(s);
                return;
            }
            s->client->post("torrents/removeTrackers", {{"hash", hash}, {"urls", c.remove.join('|')}},
                            [s](const Reply &) { next(s); });
        };
        if (c.add.isEmpty()) {
            remove();
            return;
        }
        s->client->post("torrents/addTrackers", {{"hash", hash}, {"urls", trackerTiers(c.add)}},
                        [s, remove](const Reply &a) {
                            if (!a.ok())
                                s->error = a.error;
                            remove();
                        });
    });
}

} // namespace

void syncTorrentTrackers(Client *client, const QStringList &before, const QStringList &now,
                         std::function<void(const QString &, int)> done)
{
    client->get("torrents/info", {}, [=](const Reply &r) {
        if (!r.ok()) {
            done(r.error, 0);
            return;
        }
        auto s = std::make_shared<Sync>(Sync{client, before, now, {}, done, 0, {}});
        for (const QJsonValue &v : QJsonDocument::fromJson(r.body).array()) {
            const QJsonObject t = v.toObject();
            // Only torrents the engine says are public (qBittorrent 5 tells; when it doesn't
            // say, the torrent is left alone).
            if (t.value("private").isBool() && !t.value("private").toBool())
                s->hashes << t.value("hash").toString();
        }
        next(s);
    });
}

} // namespace uqbit
