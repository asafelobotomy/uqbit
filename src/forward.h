// A port through the VPN: `uqbit forward run` (uqbit-forward.service, beside the engine) asks
// the VPN's gateway for a public port every 45 s (NAT-PMP, as Proton VPN's port forwarding)
// and has the engine listen on it, so peers can reach this machine through the VPN.
#pragma once

#include "config.h"

#include <QHostAddress>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QTextStream>

namespace uqbit {

/// The gateway of a VPN whose interface has `address`: the network's first address
/// (10.2.0.2 gives 10.2.0.1, Proton's). Null for anything but IPv4.
QHostAddress gatewayFor(const QHostAddress &address);

/// What the forwarder last wrote (<state>/forward.json), as the window and `status` show it:
/// `{on, port, interface, gateway, error}`. `port` is 0 unless a mapping was renewed within
/// the last two minutes; `now` is for tests.
QJsonObject forwardStatus(const Config &config, qint64 nowSecs = 0);
void writeForward(const QJsonObject &state);

/// Starts the forwarder beside a running engine (the setting was just turned on, or the
/// window found the engine; turning it off, the forwarder notices itself): through systemd,
/// or as a process of its own where there is no user unit. A second one leaves at once.
void startForwarder();

/// `uqbit forward run|once|status`.
int cmdForward(const QStringList &args, bool asJson, QTextStream &out, QTextStream &err);

} // namespace uqbit
