// The magnet side of the Web API client: adding by magnet link with the metadata the engine
// already has, and asking the engine for a torrent's metadata before it is added.
#include "client.h"
#include "config.h"
#include "privacy.h"
#include "torrentfile.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QVersionNumber>

namespace uqbit {

bool apiAtLeast(const QString &have, const QString &want)
{
    return !have.isEmpty() && QVersionNumber::fromString(have) >= QVersionNumber::fromString(want);
}

void Client::apiVersion(Done done)
{
    get(QStringLiteral("app/webapiVersion"), {}, std::move(done));
}

void Client::fetchMetadata(const QString &source, const QString &downloader, Done done)
{
    QUrlQuery form{{"source", source}};
    if (!downloader.isEmpty())
        form.addQueryItem(QStringLiteral("downloader"), downloader);
    post(QStringLiteral("torrents/fetchMetadata"), form, std::move(done));
}

void Client::cancelFetchMetadata(const QString &source, Done done)
{
    post(QStringLiteral("torrents/cancelFetchMetadata"), {{"source", source}}, std::move(done));
}

void Client::addMagnet(const QString &magnet, const QByteArray &torrent, const AddOptions &how, Done done)
{
    if (torrent.isEmpty()) {
        add({magnet}, {}, how, std::move(done));
        return;
    }
    if (magnet.isEmpty()) {
        addTorrentFile(torrent, how, std::move(done));
        return;
    }
    post(QStringLiteral("torrents/parseMetadata"), {}, [this, magnet, torrent, how, done](const Reply &r) {
        if (r.ok())
            add({magnet}, {}, how, done);
        else // an engine without parseMetadata
            addTorrentFile(torrent, how, done);
    }, {{QStringLiteral("add.torrent"), torrent}});
}

void Client::addTorrentFile(const QByteArray &torrent, const AddOptions &how, Done done)
{
    // The .torrent itself, then the files' priorities.
    const QString hash = describeTorrent(torrent).value("hash").toString();
    AddOptions plain = how;
    plain.filePriorities.clear();
    add({}, {{hash + QStringLiteral(".torrent"), torrent}}, plain, [this, how, hash, done](const Reply &added) {
        QMap<int, QList<int>> byPriority;
        for (int i = 0; i < how.filePriorities.size(); ++i)
            if (how.filePriorities.at(i) != 1)
                byPriority[how.filePriorities.at(i)] << i;
        if (!added.ok() || byPriority.isEmpty() || hash.isEmpty()) {
            done(added);
            return;
        }
        auto left = std::make_shared<int>(int(byPriority.size()));
        for (auto it = byPriority.cbegin(); it != byPriority.cend(); ++it)
            setFilePriority(hash, it.value(), it.key(), [left, added, done](const Reply &) {
                if (--*left == 0)
                    done(added);
            });
    });
}

void updateBlocklist(Client *client, const Config &config,
                     std::function<void(const QString &)> done)
{
    const QUrl url(config.text("blocklist_url"));
    client->download(url, 64 << 20, [client, done](const Reply &r) {
        if (!r.ok()) {
            done(QStringLiteral("couldn't download the blocklist: %1").arg(r.error));
            return;
        }
        QString error;
        const QString path = storeBlocklist(r.body, &error);
        if (path.isEmpty()) {
            done(error);
            return;
        }
        // Off and on again: the engine reads the file only when filtering turns on or the
        // path changes.
        client->setPreferences({{"ip_filter_enabled", false}}, [client, path, done](const Reply &) {
            client->setPreferences({{"ip_filter_enabled", true},
                                    {"ip_filter_path", path},
                                    {"ip_filter_trackers", true}},
                                   [done](const Reply &r) { done(r.ok() ? QString() : r.error); });
        });
    });
}

} // namespace uqbit
