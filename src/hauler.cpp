#include "hauler.h"

#include "torrents.h"

#include <QDateTime>
#include <QDir>
#include <QJsonDocument>

namespace uqbit {

namespace {
// hauler's error codes (hauler-ipc RpcError).
constexpr int NotFound = 1;
constexpr int HandoffOff = 3;

QString stateFor(const QVariantMap &t)
{
    if (t.value("progress").toDouble() >= 1.0)
        return QStringLiteral("completed");
    const QString g = stateGroup(t.value("state").toString());
    if (g == "stopped")
        return QStringLiteral("paused");
    if (g == "error")
        return QStringLiteral("failed");
    return QStringLiteral("running");
}

qint64 now() { return QDateTime::currentMSecsSinceEpoch(); }
} // namespace

HaulerLink::HaulerLink(const TorrentModel *torrents, Act act, QObject *parent)
    : QObject(parent), m_torrents(torrents), m_act(std::move(act)), m_path(socketPath())
{
    connect(&m_socket, &QLocalSocket::readyRead, this, &HaulerLink::readReplies);
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] {
        // haulerd restarted or stopped: what it listed is gone, list again when it's back.
        m_pending.clear();
        m_registering.clear();
        m_ids.clear();
        m_buffer.clear();
    });
}

QString HaulerLink::socketPath()
{
    const QString env = qEnvironmentVariable("HAULER_SOCKET");
    if (!env.isEmpty())
        return env;
    const QString run = qEnvironmentVariable("XDG_RUNTIME_DIR");
    return run.isEmpty() ? QString() : run + "/hauler/hauler.sock";
}

QJsonObject HaulerLink::update(const QString &hash, const QVariantMap &t) const
{
    const QString state = stateFor(t);
    QJsonObject u{
        {"id", m_ids.value(hash)},
        {"state", state},
        {"received", t.value("completed").toLongLong()},
        {"speed", state == "running" ? t.value("dlspeed").toLongLong() : 0},
        {"name", t.value("name").toString()},
    };
    // Unknown (0) until the torrent's metadata arrives.
    if (const qint64 size = t.value("size").toLongLong(); size > 0)
        u["size"] = size;
    if (state == "failed")
        u["error"] = tr("the torrent has an error (see uQbit)");
    return u;
}

void HaulerLink::sync()
{
    // The first list after the engine starts: whatever is complete already stays out.
    const QStringList hashes = m_torrents->hashes();
    if (!m_haveSeen && !hashes.isEmpty()) {
        m_haveSeen = true;
        for (const QString &h : hashes)
            if (m_torrents->get(h).value("progress").toDouble() >= 1.0)
                m_ignore.insert(h);
    }
    if (m_path.isEmpty() || now() < m_quietUntil)
        return;
    if (m_socket.state() != QLocalSocket::ConnectedState) {
        m_socket.abort();
        m_socket.connectToServer(m_path);
        if (!m_socket.waitForConnected(200)) {
            m_quietUntil = now() + 30000;
            return;
        }
    }
    // Gone from uQbit: gone from hauler.
    for (auto it = m_ids.begin(); it != m_ids.end();) {
        if (!hashes.contains(it.key())) {
            call("untrack", {{"id", it.value()}}, it.key());
            it = m_ids.erase(it);
        } else {
            ++it;
        }
    }
    for (const QString &h : hashes) {
        if (m_ignore.contains(h) || m_registering.contains(h))
            continue;
        const QVariantMap t = m_torrents->get(h);
        if (!m_ids.contains(h)) {
            if (t.value("progress").toDouble() >= 1.0)
                continue;
            m_registering.insert(h);
            call("track",
                 {{"source", "uqbit"}, {"via", "qbittorrent"}, {"url", "magnet:?xt=urn:btih:" + h},
                  {"dir", QDir::cleanPath(t.value("save_path").toString())}, {"name", t.value("name").toString()},
                  {"key", h}},
                 h);
            continue;
        }
        call("track_update", update(h, t), h);
        // Reported complete once: hauler shows it finished; nothing more to say.
        if (stateFor(t) == "completed")
            m_ignore.insert(h);
    }
}

void HaulerLink::call(const QString &method, const QJsonObject &params, const QString &hash)
{
    const qint64 id = m_next++;
    m_pending.insert(id, {hash, method});
    const QJsonObject req{{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", params}};
    m_socket.write(QJsonDocument(req).toJson(QJsonDocument::Compact) + '\n');
}

void HaulerLink::readReplies()
{
    m_buffer += m_socket.readAll();
    int nl;
    while ((nl = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(nl);
        m_buffer.remove(0, nl + 1);
        const QJsonObject msg = QJsonDocument::fromJson(line).object();
        if (!msg.contains("id"))
            continue; // an event, not ours
        const auto c = m_pending.take(msg.value("id").toInteger());
        if (!c.method.isEmpty())
            reply(c, msg);
    }
}

void HaulerLink::reply(const Call &c, const QJsonObject &msg)
{
    const int code = msg.value("error").toObject().value("code").toInt();
    if (c.method == "track") {
        m_registering.remove(c.hash);
        if (code == HandoffOff) {
            m_quietUntil = now() + 5 * 60 * 1000;
            return;
        }
        const qint64 id = msg.value("result").toObject().value("id").toInteger();
        if (id != 0)
            m_ids.insert(c.hash, id);
        return;
    }
    if (c.method != "track_update")
        return;
    if (code == NotFound) {
        // haulerd restarted, or the download was removed there and the cancel already said.
        m_ids.remove(c.hash);
        return;
    }
    const QString action = msg.value("result").toObject().value("action").toString();
    if (action.isEmpty())
        return;
    if (action == "cancel") {
        m_ids.remove(c.hash);
        m_ignore.insert(c.hash);
    }
    m_act(c.hash, action);
}

} // namespace uqbit
