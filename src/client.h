// A small client for qBittorrent's Web API (v2) on 127.0.0.1. It logs in by itself (and again
// when the engine restarts) and hands every answer to a callback. The CLI uses `wait()` to run
// one request to the end.
#pragma once

#include "config.h"

#include <QByteArray>
#include <QHttpMultiPart>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QUrlQuery>
#include <functional>

namespace uqbit {

struct Reply {
    int status = 0;   // HTTP status; 0 when the engine couldn't be reached
    QByteArray body;
    QString error;    // "" on success (2xx)
    bool ok() const { return error.isEmpty(); }
};

/// One file part of an upload (torrents/add).
struct Upload {
    QString name;
    QByteArray data;
};

/// How torrents/add saves what it adds.
struct AddOptions {
    QString folder;       // "" = the engine's default
    bool start = true;
    QString category;     // "" = none; the engine makes it when it doesn't exist yet
    /// Automatic torrent management: the category (or the default folder) decides where the
    /// files go, and `folder` is not sent.
    bool autoManage = false;
    /// One priority per file (0 skip, 1 normal, 6 high, 7 maximum); only with a single
    /// magnet whose metadata the engine has (fetchMetadata/parseMetadata).
    QList<int> filePriorities;
    bool topOfQueue = false;  // first in the download queue
    bool sequential = false;  // pieces in order (to play while it downloads)
    bool firstLast = false;   // the first and last pieces first (previews)
    QString rename;           // another name for the torrent in the list (one torrent only)
    QString layout;           // "" as the engine is set, else Original, Subfolder or NoSubfolder
};

class Client : public QObject {
    Q_OBJECT
public:
    using Done = std::function<void(const Reply &)>;

    explicit Client(int port, QString password, QObject *parent = nullptr);

    /// GET /api/v2/<path>?<query>.
    void get(const QString &path, const QUrlQuery &query, Done done);
    /// POST /api/v2/<path> as a form, or as multipart when there are uploads.
    void post(const QString &path, const QUrlQuery &form, Done done,
              const QList<Upload> &uploads = {});

    /// Runs a request to the end (with its own event loop) and returns what it said.
    Reply wait(const std::function<void(Done)> &request, int timeoutMs = 15000);

    // ---- the calls uQbit makes
    void version(Done done);
    void maindata(qint64 rid, Done done);
    /// Magnet links / URLs and .torrent files.
    void add(const QStringList &urls, const QList<Upload> &files, const AddOptions &how, Done done);
    /// A torrent added by its magnet link. With the .torrent's bytes, the engine reads them
    /// first (parseMetadata) so it starts with the files known; an engine without that API
    /// (before qBittorrent 5.1) gets the .torrent itself. Priorities follow either way.
    void addMagnet(const QString &magnet, const QByteArray &torrent, const AddOptions &how, Done done);
    /// What the engine knows about a magnet link, a torrent's URL or hash: 202 while it asks
    /// peers (or downloads it, `downloader` = a search plugin's name), 200 with the files.
    void fetchMetadata(const QString &source, const QString &downloader, Done done);
    void cancelFetchMetadata(const QString &source, Done done);
    /// The engine's Web API version ("2.11.9"); "" when it can't say.
    void apiVersion(Done done);
    /// A torrent's category ("" takes it out of its category).
    void setCategory(const QStringList &hashes, const QString &category, Done done);
    /// Makes a category, or changes its folder when it exists ("" = a folder named after it
    /// inside the download folder).
    void saveCategory(const QString &name, const QString &folder, Done done);
    void removeCategory(const QString &name, Done done);
    /// "start" / "stop" (qBittorrent 5) with a fallback to "resume" / "pause" (4.x).
    void startStop(const QStringList &hashes, bool start, Done done);
    void remove(const QStringList &hashes, bool deleteFiles, Done done);
    void hashesAction(const QString &action, const QStringList &hashes, Done done);
    void setFilePriority(const QString &hash, const QList<int> &ids, int priority, Done done);
    void setPreferences(const QJsonObject &prefs, Done done);
    void shutdown(Done done);
    void preferences(Done done);

    /// Fetches something from the internet (the blocklist): through the system's proxy, not
    /// the engine, at most `limit` bytes. `done` gets the body or an error.
    void download(const QUrl &url, qint64 limit, Done done);

    int port() const { return m_port; }

private:
    void addTorrentFile(const QByteArray &torrent, const AddOptions &how, Done done);
    void send(const QString &method, const QString &path, const QUrlQuery &query,
              const QList<Upload> &uploads, Done done, bool retried);
    void login(const std::function<void(bool, const QString &)> &then);
    QNetworkAccessManager m_net;
    QNetworkAccessManager *m_web = nullptr;
    int m_port;
    QString m_password;
    bool m_loggedIn = false;
};

/// Whether a Web API version ("2.11.9") is at least `want`.
bool apiAtLeast(const QString &have, const QString &want);

/// The engine preferences uQbit's settings stand for (save path, limits, ratio, the
/// "finished" notification through `<self> notify-finished`).
QJsonObject preferencesFor(const Config &config, const QString &self);

/// Binds the engine to `interface` ("" = any) and, when that changed, stops and restarts the
/// running torrents: libtorrent keeps connections it already has when only the binding
/// changes, so without this a peer reached outside the VPN would stay connected.
void bindEngine(Client *client, const QString &interface, std::function<void(const Reply &)> done);

/// Downloads the blocklist (blocklist_url), stores it and has the engine load it again.
/// `done` gets "" or an error message.
void updateBlocklist(Client *client, const Config &config,
                     std::function<void(const QString &)> done);

} // namespace uqbit
