// The port through the VPN (NAT-PMP) and "Check my torrent address".
#include "address.h"
#include "forward.h"
#include "natpmp.h"

#include <QTemporaryDir>
#include <QUdpSocket>
#include <QtTest>

using namespace uqbit;

class TstVpn : public QObject {
    Q_OBJECT
    QTemporaryDir m_dir;

private slots:
    void initTestCase()
    {
        qputenv("XDG_STATE_HOME", m_dir.filePath("state").toUtf8());
        qputenv("UQBIT_CONFIG", m_dir.filePath("config.toml").toUtf8());
    }

    void theRequestIsProtonsForm()
    {
        // natpmpc -a 1 0 udp 60: public port 1, private port 0, 60 s.
        QCOMPARE(natpmpRequest(false, 0, 1, 60).toHex(), QByteArray("000100000000000100" "00003c"));
        QCOMPARE(natpmpRequest(true, 0, 1, 60).toHex(), QByteArray("000200000000000100" "00003c"));
    }

    void answersAreRead()
    {
        const QByteArray ok = QByteArray::fromHex("0081" "0000" "00001234" "0000" "c822" "0000003c");
        const Mapping m = parseNatpmp(ok, false);
        QVERIFY(m.ok());
        QCOMPARE(int(m.port), 51234);
        QCOMPARE(int(m.lifetime), 60);
        // The same bytes are no answer to a TCP request.
        QVERIFY(!parseNatpmp(ok, true).ok());
        // Result 2: not authorised, which is what a server without port forwarding says.
        const Mapping refused = parseNatpmp(QByteArray::fromHex("0082" "0002" "00001234"), true);
        QVERIFY(!refused.ok());
        QVERIFY(refused.error.contains("doesn't allow port forwarding"));
        QVERIFY(!parseNatpmp(QByteArray::fromHex("0081" "0000" "0000"), false).ok());      // short
        QVERIFY(!parseNatpmp(QByteArray::fromHex("0081000000001234000000000000003c"), false).ok()); // port 0
        QVERIFY(!parseNatpmp("<html>", false).ok());
        QVERIFY(!parseNatpmp({}, false).ok());
    }

    void aGatewayThatAnswersGivesThePort()
    {
        QUdpSocket gateway;
        QVERIFY(gateway.bind(QHostAddress::LocalHost, 0));
        connect(&gateway, &QUdpSocket::readyRead, &gateway, [&gateway] {
            QByteArray q(12, '\0');
            QHostAddress from;
            quint16 port = 0;
            gateway.readDatagram(q.data(), q.size(), &from, &port);
            QByteArray a = QByteArray::fromHex("0000" "0000" "00000001" "0000" "c822" "0000003c");
            a[1] = char(128 + q[1]);
            gateway.writeDatagram(a, from, port);
        });
        // mapPort blocks, so the stand-in answers from the event loop of another thread's wait:
        // run the client in a thread and spin here.
        Mapping got;
        QThread *t = QThread::create([&] {
            got = mapPort(QHostAddress(QHostAddress::LocalHost), gateway.localPort(), "lo",
                          QHostAddress(QHostAddress::LocalHost), true, 60);
        });
        t->start();
        QTRY_VERIFY_WITH_TIMEOUT(t->isFinished(), 5000);
        delete t;
        QVERIFY2(got.ok(), qPrintable(got.error));
        QCOMPARE(int(got.port), 51234);
    }

    void aSilentGatewayIsAnError()
    {
        QUdpSocket deaf;
        QVERIFY(deaf.bind(QHostAddress::LocalHost, 0));
        const Mapping m = mapPort(QHostAddress(QHostAddress::LocalHost), deaf.localPort(), "lo",
                                  QHostAddress(QHostAddress::LocalHost), false, 60);
        QVERIFY(!m.ok());
        QVERIFY(m.error.contains("didn't answer"));
    }

    void theGatewayIsTheNetworksFirstAddress()
    {
        QCOMPARE(gatewayFor(QHostAddress("10.2.0.2")).toString(), QString("10.2.0.1"));
        QCOMPARE(gatewayFor(QHostAddress("10.96.0.37")).toString(), QString("10.96.0.1"));
        QVERIFY(gatewayFor(QHostAddress("fd00::2")).isNull());
    }

    void onlyAFreshMappingCounts()
    {
        Config cfg;
        QCOMPARE(forwardStatus(cfg).value("on").toBool(), false);
        QVERIFY(cfg.set("vpn_port_forward", "true").isEmpty());
        writeForward({{"at", 1000.0}, {"port", 51234}, {"interface", "wg0"}, {"gateway", "10.2.0.1"}});
        QCOMPARE(forwardStatus(cfg, 1050).value("port").toInt(), 51234);
        QCOMPARE(forwardStatus(cfg, 1050).value("interface").toString(), QString("wg0"));
        QCOMPARE(forwardStatus(cfg, 1200).value("port").toInt(), 0); // the forwarder stopped
        writeForward({{"at", 1000.0}, {"port", 0}, {"error", "No VPN is connected."}});
        QCOMPARE(forwardStatus(cfg, 1010).value("error").toString(), QString("No VPN is connected."));
        // The engine can't write here, but nothing in the file is trusted beyond a number.
        writeForward({{"at", 1000.0}, {"port", 700000}});
        QCOMPARE(forwardStatus(cfg, 1010).value("port").toInt(), 0);
        QVERIFY(cfg.set("vpn_gateway", "10.2.0.1").isEmpty());
        QVERIFY(!cfg.set("vpn_gateway", "router.example").isEmpty());
        QVERIFY(!cfg.set("address_check_url", "http://plain.example").isEmpty());
        QVERIFY(cfg.set("address_check_url", "").isEmpty());
    }

    void addressesAreAddressesOnly()
    {
        QCOMPARE(cleanAddress(" 203.0.113.9\n"), QString("203.0.113.9"));
        QCOMPARE(cleanAddress("2001:db8::1"), QString("2001:db8::1"));
        QCOMPARE(cleanAddress("<img src=http://x/>"), QString());
        QCOMPARE(cleanAddress("203.0.113.9 and more"), QString());
        QCOMPARE(cleanAddress("fe80::1%eth0"), QString());
    }

    void theVerdict()
    {
        Addresses a;
        QCOMPARE(addressVerdict(a).value("level").toString(), QString("unknown"));
        a.torrent = "198.51.100.7";
        QJsonObject v = addressVerdict(a);
        QCOMPARE(v.value("level").toString(), QString("off"));
        QVERIFY(v.value("detail").toString().contains("198.51.100.7"));
        // A VPN is connected and peers see another address than home: fine.
        a.vpn = "wg0";
        a.home = {"198.51.100.7"};
        a.torrent = "203.0.113.9";
        a.ordinary = "203.0.113.9";
        v = addressVerdict(a);
        QCOMPARE(v.value("level").toString(), QString("ok"));
        QVERIFY(v.value("detail").toString().contains("through wg0"));
        QVERIFY(v.value("detail").toString().contains("same address"));
        a.ordinary = "192.0.2.44"; // split tunnelling: other apps go another way
        QVERIFY(addressVerdict(a).value("detail").toString().contains("shows 192.0.2.44"));
        // A VPN is connected, yet peers were told the home address: the leak.
        a.torrent = "198.51.100.7";
        v = addressVerdict(a);
        QCOMPARE(v.value("level").toString(), QString("warn"));
        QCOMPARE(v.value("title").toString(), QString("Peers see your home address"));
        QVERIFY(v.value("detail").toString().contains("turn on"));
        a.vpnOnly = true; // already on: nothing to turn on
        QVERIFY(!addressVerdict(a).value("detail").toString().contains("turn on"));
        // IPv6 leaking beside a tunnelled IPv4 counts too.
        a.torrent = "203.0.113.9";
        a.torrent6 = "2001:db8::7";
        a.home = {"198.51.100.7", "2001:db8::7"};
        QCOMPARE(addressVerdict(a).value("level").toString(), QString("warn"));
    }

    void homeAddressesAreKept()
    {
        QVERIFY(homeAddresses().isEmpty());
        rememberHome({"198.51.100.7", "", "not an address"});
        rememberHome({"198.51.100.7", "2001:db8::7"});
        QCOMPARE(homeAddresses(), QStringList({"2001:db8::7", "198.51.100.7"}));
        for (int i = 1; i <= 9; ++i)
            rememberHome({QStringLiteral("192.0.2.%1").arg(i)});
        QCOMPARE(homeAddresses().size(), 6);
        QCOMPARE(homeAddresses().first(), QString("192.0.2.9"));
    }
};

QTEST_GUILESS_MAIN(TstVpn)
#include "tst_vpn.moc"
