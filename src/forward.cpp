#include "forward.h"

#include "cli_util.h"
#include "engine.h"
#include "natpmp.h"
#include "privacy.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QLockFile>
#include <QNetworkInterface>
#include <QProcess>
#include <QSaveFile>
#include <QThread>

namespace uqbit {

QHostAddress gatewayFor(const QHostAddress &address)
{
    if (address.protocol() != QAbstractSocket::IPv4Protocol)
        return {};
    return QHostAddress((address.toIPv4Address() & 0xffffff00u) | 1u);
}

static QString forwardPath() { return stateDir() + "/forward.json"; }

void writeForward(const QJsonObject &state)
{
    QDir().mkpath(stateDir());
    QSaveFile f(forwardPath());
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(state).toJson(QJsonDocument::Compact));
        f.commit();
    }
}

QJsonObject forwardStatus(const Config &config, qint64 nowSecs)
{
    QJsonObject out{{"on", config.boolean("vpn_port_forward")}, {"port", 0}};
    if (!config.boolean("vpn_port_forward"))
        return out;
    QFile f(forwardPath());
    if (!f.open(QIODevice::ReadOnly))
        return out;
    const QJsonObject s = QJsonDocument::fromJson(f.read(4096)).object();
    const qint64 now = nowSecs ? nowSecs : QDateTime::currentSecsSinceEpoch();
    const bool fresh = now - qint64(s.value("at").toDouble()) < 120;
    const int port = s.value("port").toInt();
    out.insert("port", fresh && port > 0 && port < 65536 ? port : 0);
    out.insert("interface", s.value("interface").toString().left(15));
    out.insert("gateway", s.value("gateway").toString().left(45));
    if (fresh && !s.value("error").toString().isEmpty())
        out.insert("error", s.value("error").toString().left(300));
    return out;
}

void startForwarder()
{
    if (haveUserUnit())
        QProcess::startDetached(QStringLiteral("systemctl"),
                                {"--user", "--no-block", "start", "uqbit-forward.service"});
    else // no unit (Flatpak, AppImage): our own, which leaves when the engine does
        QProcess::startDetached(self(), {"forward", "run"});
}

static QHostAddress ipv4Of(const QString &interface)
{
    const QList<QNetworkAddressEntry> entries =
        QNetworkInterface::interfaceFromName(interface).addressEntries();
    for (const QNetworkAddressEntry &e : entries)
        if (e.ip().protocol() == QAbstractSocket::IPv4Protocol)
            return e.ip();
    return {};
}

/// One round: the mapping (UDP and TCP), then the engine's port. Returns what to record.
static QJsonObject forwardOnce(const Config &cfg)
{
    QJsonObject s{{"at", double(QDateTime::currentSecsSinceEpoch())}, {"port", 0}};
    const auto failed = [&s](const QString &why) {
        s.insert("error", why);
        return s;
    };
    QString interface = cfg.text("vpn_interface");
    if (interface.isEmpty())
        interface = detectVpn();
    if (interface.isEmpty())
        return failed(QStringLiteral("No VPN is connected."));
    s.insert("interface", interface);
    const QHostAddress local = ipv4Of(interface);
    if (local.isNull())
        return failed(QStringLiteral("%1 is down.").arg(interface));
    const QString fixed = cfg.text("vpn_gateway");
    const QHostAddress gateway = fixed.isEmpty() ? gatewayFor(local) : QHostAddress(fixed);
    s.insert("gateway", gateway.toString());
    bool ok = false;
    const int envPort = qEnvironmentVariableIntValue("UQBIT_NATPMP_PORT", &ok);
    const quint16 gatewayPort = ok && envPort > 0 && envPort < 65536 ? quint16(envPort) : kNatpmpPort;

    const Mapping udp = mapPort(gateway, gatewayPort, interface, local, false, 60);
    if (!udp.ok())
        return failed(udp.error);
    const Mapping tcp = mapPort(gateway, gatewayPort, interface, local, true, 60);
    if (!tcp.ok())
        return failed(tcp.error);
    if (tcp.port != udp.port)
        return failed(QStringLiteral("the VPN's gateway gave two different ports"));
    s.insert("port", udp.port);

    // The engine listens on that port (and asks no router for one of its own).
    Client c(cfg.number("webui_port"), webPassword());
    const Reply prefs = c.wait([&c](Client::Done d) { c.preferences(d); }, 3000);
    if (!prefs.ok())
        return s; // not running yet: the next round sets it
    s.insert("engine", true);
    const QJsonObject have = QJsonDocument::fromJson(prefs.body).object();
    if (have.value("listen_port").toInt() != udp.port || have.value("random_port").toBool()
        || have.value("upnp").toBool()) {
        const QJsonObject want{{"listen_port", udp.port}, {"random_port", false}, {"upnp", false}};
        const Reply set = c.wait([&](Client::Done d) { c.setPreferences(want, d); }, 3000);
        if (!set.ok())
            return failed(QStringLiteral("the engine didn't take port %1").arg(udp.port));
    }
    return s;
}

int cmdForward(const QStringList &args, bool asJson, QTextStream &out, QTextStream &err)
{
    const QString sub = args.value(1);
    if (sub == "status" && args.size() == 2) {
        const QJsonObject s = forwardStatus(Config());
        if (asJson)
            json(out, s);
        else if (!s.value("on").toBool())
            out << "off\n";
        else if (s.value("port").toInt() > 0)
            out << "port " << s.value("port").toInt() << " is open through "
                << s.value("interface").toString() << '\n';
        else
            out << "no port: " << s.value("error").toString("the forwarder isn't running") << '\n';
        return 0;
    }
    if ((sub == "run" || sub == "once") && args.size() == 2) {
        // One forwarder at a time, however it was started.
        QDir().mkpath(stateDir());
        QLockFile lock(stateDir() + "/forward.lock");
        lock.setStaleLockTime(0);
        if (sub == "run" && !lock.tryLock(0))
            return 0;
        QString said;
        bool sawEngine = false;
        for (;;) {
            const Config cfg; // read again each round: the setting may have changed
            if (!cfg.boolean("vpn_port_forward")) {
                QFile::remove(forwardPath());
                return sub == "once" ? fail(err, "vpn_port_forward is off", 2) : 0;
            }
            const QJsonObject s = forwardOnce(cfg);
            writeForward(s);
            const QString now = s.value("error").toString(
                QStringLiteral("port %1 through %2").arg(s.value("port").toInt())
                    .arg(s.value("interface").toString()));
            if (now != said) { // the journal gets changes, not a line every 45 s
                err << "uqbit: " << now << '\n';
                err.flush();
                said = now;
            }
            if (sub == "once")
                return s.value("port").toInt() > 0 ? 0 : 1;
            // Without the unit nothing stops this when the engine stops: it sees that itself.
            if (sawEngine && !s.contains("engine") && !haveUserUnit()) {
                QFile::remove(forwardPath());
                return 0;
            }
            sawEngine = sawEngine || s.contains("engine");
            // A mapping lasts 60 s and is renewed at 45, as Proton says; a failure is retried sooner.
            // Turning the setting off is noticed within 5 s.
            for (int waited = 0, until = s.value("port").toInt() > 0 ? 45 : 15;
                 waited < until && Config().boolean("vpn_port_forward"); waited += 5)
                QThread::sleep(5);
        }
    }
    return fail(err, "usage: uqbit forward status|run|once", 2);
}

} // namespace uqbit
