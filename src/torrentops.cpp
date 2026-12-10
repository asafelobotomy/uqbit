// The App's per-torrent controls beyond start/stop: its place in the queue, force start, its own
// speed and seeding limits, and slow mode (the engine's alternative speed limits).
#include "app.h"
#include "speedlimits.h"

namespace uqbit {

void App::moveInQueue(const QStringList &hashes, const QString &where)
{
    static const QHash<QString, QString> actions{{"top", "topPrio"}, {"up", "increasePrio"},
                                                 {"down", "decreasePrio"}, {"bottom", "bottomPrio"}};
    if (!m_client || hashes.isEmpty() || !actions.contains(where))
        return;
    m_client->hashesAction(actions.value(where), hashes, [this](const Reply &r) {
        // 409: the queue is off (no limit on how many torrents run at once).
        if (r.status == 409)
            emit notice(tr("There's no queue: every torrent runs at once. Set a limit in Settings › Transfers."));
        else
            done(r, tr("Couldn't move it in the queue"));
    });
}

void App::setForceStart(const QStringList &hashes, bool on)
{
    if (!m_client || hashes.isEmpty())
        return;
    QUrlQuery form;
    form.addQueryItem("hashes", hashes.join('|'));
    form.addQueryItem("value", on ? "true" : "false");
    m_client->post("torrents/setForceStart", form, [this, on](const Reply &r) {
        if (r.ok())
            emit notice(on ? tr("Runs now, whatever the queue says") : tr("Back in the queue"));
        done(r, tr("Couldn't change it"));
    });
}

QVariantMap App::limitsOf(const QString &hash) const
{
    return torrentLimits(m_torrents.get(hash));
}

void App::setLimits(const QString &hash, const QVariantMap &limits)
{
    if (!m_client || hash.isEmpty())
        return;
    const QVariantMap now = limitsOf(hash);
    auto speed = [this, hash](const char *path, qint64 kib) {
        QUrlQuery form;
        form.addQueryItem("hashes", hash);
        form.addQueryItem("limit", QString::number(std::max<qint64>(0, kib) * 1024));
        m_client->post(QString::fromLatin1(path), form,
                       [this](const Reply &r) { done(r, tr("Couldn't set its speed limit")); });
    };
    if (limits.contains("download") && limits.value("download") != now.value("download"))
        speed("torrents/setDownloadLimit", limits.value("download").toLongLong());
    if (limits.contains("upload") && limits.value("upload") != now.value("upload"))
        speed("torrents/setUploadLimit", limits.value("upload").toLongLong());
    QVariantMap share = now;
    bool shareChanged = false;
    for (const char *key : {"ratio", "minutes", "action"}) {
        if (limits.contains(key) && limits.value(key) != now.value(key)) {
            share.insert(key, limits.value(key));
            shareChanged = true;
        }
    }
    if (shareChanged)
        m_client->post("torrents/setShareLimits", shareLimitsForm(hash, share, now.value("inactive").toInt()),
                       [this](const Reply &r) { done(r, tr("Couldn't set when it stops seeding")); });
}

void App::setSlowMode(bool on)
{
    if (!m_client || m_status != "ready")
        return;
    if (m_torrents.server().value("use_alt_speed_limits").toBool() == on)
        return;
    m_client->post("transfer/toggleSpeedLimitsMode", {}, [this, on](const Reply &r) {
        if (r.ok()) {
            const int down = m_config.number("slow_download_limit");
            emit notice(!on ? tr("Slow mode off: full speed")
                            : down > 0 ? tr("Slow mode on: downloads at most %1 KiB/s").arg(down)
                                       : tr("Slow mode on"));
        }
        done(r, tr("Couldn't change slow mode"));
    });
}

} // namespace uqbit
