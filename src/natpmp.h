// NAT-PMP (RFC 6886): asking a VPN's gateway for a port that reaches this machine from the
// internet, the way Proton VPN's port forwarding works.
#pragma once

#include <QByteArray>
#include <QHostAddress>
#include <QString>

namespace uqbit {

inline constexpr quint16 kNatpmpPort = 5351;

struct Mapping {
    quint16 port = 0;      // the public port
    quint32 lifetime = 0;  // seconds until it lapses unless asked for again
    QString error;
    bool ok() const { return error.isEmpty() && port != 0; }
};

/// The 12-byte request for a mapping (`tcp`, else UDP) of `internal` to `external` (a wish;
/// the gateway decides) for `lifetime` seconds.
QByteArray natpmpRequest(bool tcp, quint16 internal, quint16 external, quint32 lifetime);
/// What the gateway answered to that request, or why it isn't a mapping.
Mapping parseNatpmp(const QByteArray &reply, bool tcp);

/// Asks `gateway` for a mapping, from `local` (an address of `interface`) and only over that
/// interface, so the question can never go to the home router instead. Proton's form: private
/// port 0, public port 1, and the gateway names the port. Tries three times within 2 s.
Mapping mapPort(const QHostAddress &gateway, quint16 gatewayPort, const QString &interface,
                const QHostAddress &local, bool tcp, quint32 lifetime);

} // namespace uqbit
