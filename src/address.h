// "Check my torrent address": the address peers and trackers see for the torrents (what they
// told the engine), beside the one the rest of this computer shows, and whether that is the
// VPN's or your own.
#pragma once

#include "client.h"
#include "config.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <functional>

namespace uqbit {

struct Addresses {
    QString torrent;   // IPv4 peers saw ("" = none told yet)
    QString torrent6;  // IPv6 peers saw
    QString ordinary;  // what a web site sees from this computer ("" = not asked or no answer)
    QStringList home;  // this connection's own addresses, remembered while no VPN was on
    QString vpn;       // the connected VPN's interface ("" = none)
    bool vpnOnly = false;  // "Only through the VPN" is on
};

/// `text` when it is one IP address and nothing else, else "".
QString cleanAddress(const QString &text);

/// What to say about them: `{level: "ok"|"warn"|"off"|"unknown", title, detail}` plus the
/// addresses themselves (`torrent`, `torrent6`, `ordinary`).
QJsonObject addressVerdict(const Addresses &a);

/// The addresses this connection had while no VPN was connected (<state>/home-address, kept
/// on this computer only), and adding to them.
QStringList homeAddresses();
void rememberHome(const QStringList &addresses);

/// Asks the engine (and, unless address_check_url is empty or "VPN only" holds it back, that
/// site) and gives the verdict. `vpn` is detectVpn()'s answer: it may run a program, so the
/// window works it out off its own thread first.
void checkAddress(Client *client, const Config &config, const QString &vpn,
                  std::function<void(const QJsonObject &)> done);

/// `uqbit address [--json]`.
int cmdAddress(bool asJson, QTextStream &out, QTextStream &err);

} // namespace uqbit
