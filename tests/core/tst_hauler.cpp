// HaulerLink against a fake haulerd (a QLocalServer answering JSON-RPC lines): unfinished
// torrents are listed, complete ones on the first list are not, progress is reported, actions
// asked in hauler reach uQbit, and a removed torrent is untracked.
#include "hauler.h"
#include "torrents.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>
#include <QTemporaryDir>
#include <QtTest>

using namespace uqbit;

namespace {
QJsonObject md(const char *json) { return QJsonDocument::fromJson(json).object(); }
}

class FakeHauler : public QObject {
    Q_OBJECT
public:
    QLocalServer server;
    QList<QJsonObject> calls;
    /// Answered to the next track_update.
    QString nextAction;
    qint64 nextId = -1;

    explicit FakeHauler(const QString &path)
    {
        server.listen(path);
        connect(&server, &QLocalServer::newConnection, this, [this] {
            QLocalSocket *s = server.nextPendingConnection();
            connect(s, &QLocalSocket::readyRead, this, [this, s] {
                while (s->canReadLine()) {
                    const QJsonObject req = QJsonDocument::fromJson(s->readLine()).object();
                    calls << req;
                    QJsonObject result;
                    const QString m = req.value("method").toString();
                    if (m == "track")
                        result = {{"id", nextId--}};
                    else if (m == "track_update" && !nextAction.isEmpty())
                        result = {{"action", std::exchange(nextAction, QString())}};
                    const QJsonObject rep{{"jsonrpc", "2.0"}, {"id", req.value("id")}, {"result", result}};
                    s->write(QJsonDocument(rep).toJson(QJsonDocument::Compact) + '\n');
                }
            });
        });
    }
    QStringList methods() const
    {
        QStringList m;
        for (const auto &c : calls)
            m << c.value("method").toString();
        return m;
    }
};

class TstHauler : public QObject {
    Q_OBJECT
private slots:
    void listsUnfinishedTorrentsAndPassesActions()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("hauler.sock");
        FakeHauler fake(path);
        TorrentModel m;
        QStringList acted;
        HaulerLink link(&m, [&](const QString &h, const QString &a) { acted << h + ":" + a; });
        link.setSocketPath(path);

        m.apply(md(R"({"rid": 1, "full_update": true, "torrents": {
            "aa": {"name": "Alpha", "state": "downloading", "progress": 0.5, "size": 1000, "completed": 500,
                   "dlspeed": 50, "save_path": "/data/t/"},
            "bb": {"name": "Beta", "state": "uploading", "progress": 1, "size": 10, "completed": 10}}})"));
        link.sync();
        QTRY_COMPARE(link.idOf("aa"), qint64(-1));
        QCOMPARE(link.idOf("bb"), qint64(0)); // complete on the first list: never listed
        const QJsonObject track = fake.calls.first().value("params").toObject();
        QCOMPARE(track.value("source").toString(), QString("uqbit"));
        QCOMPARE(track.value("via").toString(), QString("qbittorrent"));
        QCOMPARE(track.value("dir").toString(), QString("/data/t"));
        QCOMPARE(track.value("key").toString(), QString("aa"));

        // Progress, and a pause asked in hauler.
        fake.nextAction = "pause";
        link.sync();
        QTRY_COMPARE(acted, QStringList{"aa:pause"});
        const QJsonObject u = fake.calls.last().value("params").toObject();
        QCOMPARE(u.value("state").toString(), QString("running"));
        QCOMPARE(u.value("received").toInteger(), 500);
        QCOMPARE(u.value("speed").toInteger(), 50);

        m.apply(md(R"({"rid": 2, "torrents": {"aa": {"state": "stoppedDL", "dlspeed": 0}}})"));
        link.sync();
        QTRY_COMPARE(fake.calls.last().value("params").toObject().value("state").toString(), QString("paused"));

        // A new torrent that finishes is reported complete once, then left alone.
        m.apply(md(R"({"rid": 3, "torrents": {"cc": {"name": "C", "state": "downloading", "progress": 0.1,
                   "save_path": "/data/t"}}})"));
        link.sync();
        QTRY_COMPARE(link.idOf("cc"), qint64(-2));
        m.apply(md(R"({"rid": 4, "torrents": {"cc": {"state": "uploading", "progress": 1}}})"));
        link.sync();
        QTRY_VERIFY(fake.calls.size() >= 7);
        const int before = fake.calls.size();
        link.sync();
        QTRY_COMPARE(fake.calls.size(), before + 1); // only aa's update: cc said its last
        QCOMPARE(fake.calls.last().value("params").toObject().value("id").toInteger(), -1);

        // Removed in uQbit: untracked in hauler.
        m.apply(md(R"({"rid": 5, "torrents_removed": ["cc"]})"));
        link.sync();
        QTRY_VERIFY(fake.methods().contains("untrack"));

        // Removed in hauler: uQbit stops it and doesn't list it again.
        fake.nextAction = "cancel";
        link.sync();
        QTRY_VERIFY(acted.contains("aa:cancel"));
        QCOMPARE(link.idOf("aa"), qint64(0));
        const int after = fake.calls.size();
        link.sync();
        QTest::qWait(100);
        QCOMPARE(fake.calls.size(), after);
    }

    void quietWithoutHauler()
    {
        TorrentModel m;
        HaulerLink link(&m, [](const QString &, const QString &) { QFAIL("no hauler, no actions"); });
        link.setSocketPath(QStringLiteral("/nonexistent/hauler.sock"));
        m.apply(md(R"({"rid": 1, "full_update": true, "torrents": {"aa": {"state": "downloading", "progress": 0.2}}})"));
        link.sync();
        QCOMPARE(link.idOf("aa"), qint64(0));
    }
};

QTEST_GUILESS_MAIN(TstHauler)
#include "tst_hauler.moc"
