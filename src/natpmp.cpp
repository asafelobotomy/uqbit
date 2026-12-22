#include "natpmp.h"

#include <QElapsedTimer>
#include <QUdpSocket>
#include <QtEndian>

#include <sys/socket.h>

namespace uqbit {

QByteArray natpmpRequest(bool tcp, quint16 internal, quint16 external, quint32 lifetime)
{
    QByteArray b(12, '\0');
    b[1] = tcp ? 2 : 1; // version 0, then the opcode
    qToBigEndian(internal, b.data() + 4);
    qToBigEndian(external, b.data() + 6);
    qToBigEndian(lifetime, b.data() + 8);
    return b;
}

static QString resultText(int code)
{
    switch (code) {
    case 1: return QStringLiteral("the VPN's gateway speaks another version of NAT-PMP");
    case 2: return QStringLiteral("this VPN server doesn't allow port forwarding (with Proton VPN: "
                                  "pick a P2P server and turn on NAT-PMP for the connection)");
    case 3: return QStringLiteral("the VPN's gateway has no connection itself");
    case 4: return QStringLiteral("the VPN's gateway has no port to spare right now");
    default: return QStringLiteral("the VPN's gateway refused (NAT-PMP result %1)").arg(code);
    }
}

Mapping parseNatpmp(const QByteArray &reply, bool tcp)
{
    Mapping m;
    const auto *d = reinterpret_cast<const uchar *>(reply.constData());
    if (reply.size() < 4 || d[0] != 0 || d[1] != (tcp ? 130 : 129)) {
        m.error = QStringLiteral("the VPN's gateway sent something that isn't a NAT-PMP answer");
        return m;
    }
    const int result = qFromBigEndian<quint16>(d + 2);
    if (result != 0) {
        m.error = resultText(result);
        return m;
    }
    if (reply.size() < 16) {
        m.error = QStringLiteral("the VPN's gateway sent a short NAT-PMP answer");
        return m;
    }
    m.port = qFromBigEndian<quint16>(d + 10);
    m.lifetime = qFromBigEndian<quint32>(d + 12);
    if (m.port == 0 || m.lifetime == 0)
        m.error = QStringLiteral("the VPN's gateway gave no port");
    return m;
}

Mapping mapPort(const QHostAddress &gateway, quint16 gatewayPort, const QString &interface,
                const QHostAddress &local, bool tcp, quint32 lifetime)
{
    Mapping m;
    QUdpSocket s;
    if (!s.bind(local, 0)) {
        m.error = QStringLiteral("can't use %1: %2").arg(interface, s.errorString());
        return m;
    }
    const QByteArray dev = interface.toLocal8Bit();
    if (::setsockopt(int(s.socketDescriptor()), SOL_SOCKET, SO_BINDTODEVICE, dev.constData(),
                     socklen_t(dev.size())) != 0) {
        m.error = QStringLiteral("can't keep the request on %1").arg(interface);
        return m;
    }
    const QByteArray request = natpmpRequest(tcp, 0, 1, lifetime);
    int wait = 250;
    for (int attempt = 0; attempt < 3; ++attempt, wait *= 2) {
        s.writeDatagram(request, gateway, gatewayPort);
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < wait && s.waitForReadyRead(int(wait - t.elapsed()))) {
            while (s.hasPendingDatagrams()) {
                QByteArray reply(int(s.pendingDatagramSize()), '\0');
                QHostAddress from;
                s.readDatagram(reply.data(), reply.size(), &from);
                // Only the gateway's own answer counts.
                if (from.isEqual(gateway, QHostAddress::TolerantConversion))
                    return parseNatpmp(reply, tcp);
            }
        }
    }
    m.error = QStringLiteral("the VPN's gateway (%1) didn't answer: this VPN may not offer port "
                             "forwarding").arg(gateway.toString());
    return m;
}

} // namespace uqbit
