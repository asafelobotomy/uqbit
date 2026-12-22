#include "address.h"

#include "cli_util.h"
#include "engine.h"
#include "privacy.h"

#include <QDir>
#include <QFile>
#include <QHostAddress>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUrl>

namespace uqbit {

QString cleanAddress(const QString &text)
{
    const QString t = text.trimmed();
    QHostAddress a;
    if (t.size() > 45 || t.contains('%') || !a.setAddress(t))
        return {};
    return a.toString();
}

QJsonObject addressVerdict(const Addresses &a)
{
    QJsonObject out{{"torrent", a.torrent}, {"torrent6", a.torrent6}, {"ordinary", a.ordinary}};
    const auto say = [&out](const char *level, const QString &title, const QString &detail) {
        out.insert("level", QLatin1String(level));
        out.insert("title", title);
        out.insert("detail", detail);
        return out;
    };
    QStringList seen;
    for (const QString &t : {a.torrent, a.torrent6})
        if (!t.isEmpty())
            seen << t;
    if (seen.isEmpty())
        return say("unknown", QStringLiteral("No address yet"),
                   QStringLiteral("No peer or tracker has told the engine which address it sees. "
                                  "Start a torrent, give it a minute and check again."));
    const QString shown = seen.join(QStringLiteral(" and "));
    if (a.vpn.isEmpty())
        return say("off", QStringLiteral("Peers see your own address"),
                   QStringLiteral("No VPN is connected, so torrents use %1.").arg(shown));
    for (const QString &t : seen)
        if (a.home.contains(t))
            return say("warn", QStringLiteral("Peers see your home address"),
                       QStringLiteral("Torrents last used %1, the address this connection has without "
                                      "the VPN. If %2 connected only just now, check again in a minute. %3")
                           .arg(t, a.vpn, a.vpnOnly
                                ? QStringLiteral("If it stays, the VPN itself lets your address through.")
                                : QStringLiteral("Otherwise turn on “Only through the VPN”.")));
    QString detail = QStringLiteral("Torrents use %1, through %2.").arg(shown, a.vpn);
    if (!a.ordinary.isEmpty() && seen.contains(a.ordinary))
        detail += QStringLiteral(" The rest of this computer shows the same address.");
    else if (!a.ordinary.isEmpty())
        detail += QStringLiteral(" The rest of this computer shows %1.").arg(a.ordinary);
    return say("ok", QStringLiteral("Peers see the VPN's address"), detail);
}

static QString homePath() { return stateDir() + "/home-address"; }

QStringList homeAddresses()
{
    QStringList out;
    QFile f(homePath());
    if (f.open(QIODevice::ReadOnly))
        for (const QByteArray &line : f.read(1024).split('\n'))
            if (const QString a = cleanAddress(QString::fromLatin1(line)); !a.isEmpty())
                out << a;
    return out;
}

void rememberHome(const QStringList &addresses)
{
    QStringList all = homeAddresses();
    const QStringList before = all;
    for (const QString &raw : addresses)
        if (const QString a = cleanAddress(raw); !a.isEmpty() && !all.contains(a))
            all.prepend(a);
    all = all.mid(0, 6); // the newest few: home addresses change
    if (all == before)
        return;
    QDir().mkpath(stateDir());
    QSaveFile f(homePath());
    if (f.open(QIODevice::WriteOnly)) {
        f.write(all.join('\n').toLatin1() + '\n');
        f.commit();
    }
}

void checkAddress(Client *client, const Config &config, const QString &vpn,
                  std::function<void(const QJsonObject &)> done)
{
    client->maindata(0, [=](const Reply &r) {
        const QJsonObject state = QJsonDocument::fromJson(r.body).object().value("server_state").toObject();
        Addresses a;
        a.vpn = vpn;
        a.vpnOnly = config.boolean("vpn_only");
        a.torrent = cleanAddress(state.value("last_external_address_v4").toString());
        a.torrent6 = cleanAddress(state.value("last_external_address_v6").toString());
        const auto finish = [done](Addresses a) {
            // With no VPN on, what is seen is this connection's own address: kept, so a later
            // check can tell when torrents still use it although a VPN is connected.
            if (a.vpn.isEmpty())
                rememberHome({a.torrent, a.torrent6, a.ordinary});
            a.home = homeAddresses();
            done(addressVerdict(a));
        };
        const QUrl url(config.text("address_check_url"));
        if (!r.ok() || !url.isValid() || url.scheme() != "https")
            return finish(a);
        client->download(url, 256, [a, finish](const Reply &web) mutable {
            if (web.ok())
                a.ordinary = cleanAddress(QString::fromLatin1(web.body));
            finish(a);
        });
    });
}

int cmdAddress(bool asJson, QTextStream &out, QTextStream &err)
{
    const Config cfg;
    Client c(cfg.number("webui_port"), webPassword());
    if (engineVersion(c, 1500).isEmpty())
        return fail(err, "the torrent engine isn't running");
    const QString vpn = detectVpn();
    const Reply r = c.wait([&](Client::Done d) {
        checkAddress(&c, cfg, vpn, [d](const QJsonObject &v) {
            d(Reply{200, QJsonDocument(v).toJson(QJsonDocument::Compact), {}});
        });
    }, 20000);
    const QJsonObject v = QJsonDocument::fromJson(r.body).object();
    if (v.isEmpty())
        return fail(err, "the engine didn't answer");
    if (asJson)
        json(out, v);
    else
        out << v.value("title").toString() << ". " << v.value("detail").toString() << '\n';
    return v.value("level").toString() == "warn" ? 1 : 0;
}

} // namespace uqbit
