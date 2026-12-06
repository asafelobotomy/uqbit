// hauler lists uQbit's torrents beside its own downloads ("uQbit via qbittorrent").
// After each sync of the torrent list, `HaulerLink::sync` registers every torrent that is not
// yet complete with haulerd (JSON-RPC over its Unix socket: track, track_update, untrack),
// reports progress, and carries out what someone asked for in hauler: pause, resume, and
// remove (which stops the torrent and stops listing it; files stay). Torrents that were already
// complete when first seen are never listed. Does nothing when hauler isn't running, and backs
// off when hauler's "downloads from other apps" setting is off.
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QLocalSocket>
#include <QSet>
#include <functional>

namespace uqbit {

class TorrentModel;

class HaulerLink : public QObject {
    Q_OBJECT
public:
    /// `act(hash, action)`: "pause", "resume" or "cancel", asked in hauler.
    using Act = std::function<void(const QString &, const QString &)>;

    HaulerLink(const TorrentModel *torrents, Act act, QObject *parent = nullptr);
    /// The socket says "disconnected" while it is destroyed: not to us any more.
    ~HaulerLink() override { m_socket.disconnect(this); }

    /// `$HAULER_SOCKET`, else `$XDG_RUNTIME_DIR/hauler/hauler.sock`.
    static QString socketPath();
    void setSocketPath(const QString &p) { m_path = p; }

    /// After each torrent list update.
    void sync();

    /// The hauler id of a torrent, 0 when not listed there (for tests).
    qint64 idOf(const QString &hash) const { return m_ids.value(hash); }

private:
    struct Call {
        QString hash;
        QString method;
    };
    void call(const QString &method, const QJsonObject &params, const QString &hash);
    void readReplies();
    void reply(const Call &c, const QJsonObject &msg);
    QJsonObject update(const QString &hash, const QVariantMap &t) const;

    const TorrentModel *m_torrents;
    Act m_act;
    QString m_path;
    QLocalSocket m_socket;
    QByteArray m_buffer;
    qint64 m_next = 1;
    QHash<qint64, Call> m_pending;
    /// hash -> hauler id.
    QHash<QString, qint64> m_ids;
    /// Asked to register, no answer yet.
    QSet<QString> m_registering;
    /// Complete when first seen, finished and reported, or removed in hauler.
    QSet<QString> m_ignore;
    bool m_haveSeen = false;
    /// Not before (ms since epoch): hauler missing, or hand-off off.
    qint64 m_quietUntil = 0;
};

} // namespace uqbit
