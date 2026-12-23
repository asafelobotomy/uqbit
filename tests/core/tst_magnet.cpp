// Every torrent is added by its magnet link: a .torrent's own link (made from its info hash),
// magnet links read in hex or base32, trackers merged, and the add options sent to the engine.
#include "client.h"
#include "torrentfile.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QTcpServer>
#include <QRegularExpression>
#include <QTcpSocket>
#include <QtTest>

using namespace uqbit;

namespace {
QByteArray infoDict(bool pad)
{
    QByteArray files = "d6:lengthi100e4:pathl1:a5:x.mkveed";
    if (pad) // a BEP 47 padding file: not one of the torrent's files for the engine
        files += "4:attr1:p6:lengthi28e4:pathl4:.pad2:28eed";
    files += "6:lengthi23e4:pathl5:b.srtee";
    return "d5:filesl" + files + "e4:name4:Show12:piece lengthi16384e6:pieces20:aaaaaaaaaaaaaaaaaaaae";
}

QByteArray torrent(const QByteArray &info)
{
    return "d8:announce17:udp://t.example/a13:announce-listll17:udp://t.example/ael15:https://u.org/aee4:info"
           + info + "e";
}
} // namespace

class TstMagnet : public QObject {
    Q_OBJECT
private slots:
    void torrentsMagnet()
    {
        const QByteArray info = infoDict(false);
        const QJsonObject t = describeTorrent(torrent(info));
        QVERIFY(t.value("ok").toBool());
        const QString sha1 = QString::fromLatin1(QCryptographicHash::hash(info, QCryptographicHash::Sha1).toHex());
        QCOMPARE(t.value("hash").toString(), sha1);
        QCOMPARE(t.value("hash_v2").toString(), QString());
        QCOMPARE(t.value("trackers").toArray().size(), 2);
        const QString magnet = t.value("magnet").toString();
        QVERIFY(magnet.startsWith("magnet:?xt=urn:btih:" + sha1 + "&dn=Show&xl=123&tr="));
        // Read back, it is the same torrent with the same trackers.
        const QJsonObject m = describeMagnet(magnet);
        QCOMPARE(m.value("hash").toString(), sha1);
        QCOMPARE(m.value("name").toString(), QString("Show"));
        QCOMPARE(m.value("size").toInteger(), 123);
        QCOMPARE(m.value("trackers").toArray().at(1).toString(), QString("https://u.org/a"));
    }

    void paddingFilesLeftOut()
    {
        const QJsonObject t = describeTorrent(torrent(infoDict(true)));
        QCOMPARE(t.value("file_count").toInt(), 2);
        QCOMPARE(t.value("size").toInteger(), 123);
        const QJsonArray files = t.value("files").toArray();
        QCOMPARE(files.at(1).toObject().value("path").toString(), QString("Show/b.srt"));
        QCOMPARE(files.at(1).toObject().value("index").toInt(), 1);
        QVERIFY(t.value("files_complete").toBool());
    }

    void v2Hashes()
    {
        // A v2-only torrent: named by the first 40 digits of its SHA-256 hash.
        const QByteArray info = "d9:file treed1:fd0:d6:lengthi5eeee12:meta versioni2e4:name1:f12:piece lengthi16384ee";
        const QJsonObject t = describeTorrent("d4:info" + info + "e");
        QVERIFY(t.value("ok").toBool());
        const QString sha256 = QString::fromLatin1(QCryptographicHash::hash(info, QCryptographicHash::Sha256).toHex());
        QCOMPARE(t.value("hash_v1").toString(), QString());
        QCOMPARE(t.value("hash").toString(), sha256.left(40));
        QVERIFY(t.value("magnet").toString().startsWith("magnet:?xt=urn:btmh:1220" + sha256));
        QCOMPARE(describeMagnet(t.value("magnet").toString()).value("hash").toString(), sha256.left(40));
        QCOMPARE(t.value("files").toArray().at(0).toObject().value("path").toString(), QString("f/f"));
    }

    void magnetForms()
    {
        // Base32 hashes (some sites write them so) come out in hex.
        const QJsonObject b = describeMagnet("magnet:?xt=urn:btih:BCW2LJ5GDA5K4HQJ3AY56Z2I2VTASWQQ&dn=x");
        QCOMPARE(b.value("hash").toString(), QString("08ada5a7a6183aae1e09d831df6748d566095a10"));
        QVERIFY(!describeMagnet("magnet:?xt=urn:btih:nothex").value("ok").toBool());
        const QString more = addTrackers("magnet:?xt=urn:btih:08ada5a7a6183aae1e09d831df6748d566095a10&tr=udp%3A%2F%2Fa",
                                         {"udp://a", "udp://b c", ""});
        QCOMPARE(more, QString("magnet:?xt=urn:btih:08ada5a7a6183aae1e09d831df6748d566095a10&tr=udp%3A%2F%2Fa&tr=udp%3A%2F%2Fb%20c"));
        QCOMPARE(buildMagnet({}, {}, "x", 1, {}), QString());
        QVERIFY(apiAtLeast("2.11.10", "2.11.9"));
        QVERIFY(!apiAtLeast("2.9.3", "2.11.9"));
        QVERIFY(!apiAtLeast("", "2.11.9"));
    }

    void addSendsOptions()
    {
        // What torrents/add is sent: a fake engine that keeps the request.
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QByteArray request; // everything the engine was sent
        connect(&server, &QTcpServer::newConnection, this, [&] {
            QTcpSocket *s = server.nextPendingConnection();
            auto buf = std::make_shared<QByteArray>();
            connect(s, &QTcpSocket::readyRead, s, [&, s, buf] {
                *buf += s->readAll();
                const qsizetype end = buf->indexOf("\r\n\r\n");
                if (end < 0)
                    return;
                const QRegularExpression len("Content-Length: (\\d+)", QRegularExpression::CaseInsensitiveOption);
                const auto m = len.match(QString::fromLatin1(buf->left(end)));
                if (m.hasMatch() && buf->size() < end + 4 + m.captured(1).toLongLong())
                    return;
                request += *buf;
                buf->clear();
                s->write("HTTP/1.1 200 OK\r\nSet-Cookie: SID=x; path=/\r\nContent-Length: 2\r\n\r\nOk");
            });
        });
        // A logged-in client: the fake engine takes the login too.
        Client c(server.serverPort(), "pw");
        AddOptions how;
        how.folder = "/data";
        how.filePriorities = {1, 0, 7};
        how.topOfQueue = true;
        how.sequential = true;
        how.firstLast = true;
        how.rename = "My name";
        how.layout = "Subfolder";
        bool got = false;
        c.add({"magnet:?xt=urn:btih:08ada5a7a6183aae1e09d831df6748d566095a10"}, {}, how,
              [&](const Reply &) { got = true; });
        QTRY_VERIFY_WITH_TIMEOUT(request.contains("filePriorities"), 5000);
        // torrents/add goes as multipart/form-data: one part per field.
        auto field = [&](const char *name) {
            const QByteArray key = QByteArray("name=\"") + name + "\"\r\n\r\n";
            const qsizetype at = request.indexOf(key);
            return at < 0 ? QByteArray("-") : request.mid(at + key.size(), request.indexOf("\r\n", at + key.size()) - at - key.size());
        };
        QCOMPARE(field("filePriorities"), QByteArray("1,0,7"));
        QCOMPARE(field("addToTopOfQueue"), QByteArray("true"));
        QCOMPARE(field("sequentialDownload"), QByteArray("true"));
        QCOMPARE(field("firstLastPiecePrio"), QByteArray("true"));
        QCOMPARE(field("savepath"), QByteArray("/data"));
        QCOMPARE(field("rename"), QByteArray("My name"));
        QCOMPARE(field("contentLayout"), QByteArray("Subfolder"));
        QTRY_VERIFY_WITH_TIMEOUT(got, 5000);
    }
};

QTEST_MAIN(TstMagnet)
#include "tst_magnet.moc"
