// Slow mode and the skip list as engine preferences, the skip list's matching, and one
// torrent's limits as the window reads and sends them. No window, no engine.
#include "client.h"
#include "config.h"
#include "speedlimits.h"

#include <QTemporaryDir>
#include <QTest>

using namespace uqbit;

class TstLimits : public QObject {
    Q_OBJECT
    QTemporaryDir m_dir;
    Config fresh()
    {
        const QString path = m_dir.filePath("config.json");
        QFile::remove(path);
        return Config(path);
    }

private slots:
    void skipMatchesNamesAndFolders()
    {
        const QStringList p{"*.lnk", "*.desktop", "*sample*", "?.url"};
        QVERIFY(skippedByName("Show/Extras/Watch online.LNK", p));
        QVERIFY(skippedByName("Show/Play movie.desktop", p));
        QVERIFY(skippedByName("Show/Sample/clip.mkv", p)); // a folder skips what's in it
        QVERIFY(skippedByName("Show/a.url", p));
        QVERIFY(!skippedByName("Show/ab.url", p));
        QVERIFY(!skippedByName("Show/e01.mkv", p));
        QVERIFY(!skippedByName("Show/e01.lnk.mkv", p)); // the whole name must match
        QVERIFY(!skippedByName("Show/x.lnk", {}));
    }

    void skipListFromSettings()
    {
        Config c = fresh();
        QCOMPARE(skipPatterns(c).first(), QStringLiteral("*.lnk"));
        QVERIFY(skipPatterns(c).contains("*.desktop"));
        QVERIFY(c.set("skip_patterns", " *.exe ,, *sample* ,*.exe").isEmpty());
        QCOMPARE(skipPatterns(c), (QStringList{"*.exe", "*sample*"}));
        QVERIFY(c.set("skip_files", "false").isEmpty());
        QVERIFY(skipPatterns(c).isEmpty());
    }

    void enginePreferences()
    {
        Config c = fresh();
        QVERIFY(c.set("slow_download_limit", "300").isEmpty());
        QVERIFY(c.set("slow_upload_limit", "0").isEmpty());
        QVERIFY(c.set("slow_schedule", "true").isEmpty());
        QVERIFY(c.set("slow_from", "07:45").isEmpty());
        QVERIFY(c.set("slow_to", "23:05").isEmpty());
        QVERIFY(c.set("slow_days", "weekends").isEmpty());
        QVERIFY(!c.set("slow_from", "24:00").isEmpty());
        QVERIFY(!c.set("slow_days", "someday").isEmpty());
        const QJsonObject p = preferencesFor(c, "/usr/bin/uqbit");
        QCOMPARE(p.value("alt_dl_limit").toInt(), 300 * 1024);
        QCOMPARE(p.value("alt_up_limit").toInt(), 0);
        QCOMPARE(p.value("scheduler_enabled").toBool(), true);
        QCOMPARE(p.value("schedule_from_hour").toInt(), 7);
        QCOMPARE(p.value("schedule_from_min").toInt(), 45);
        QCOMPARE(p.value("schedule_to_hour").toInt(), 23);
        QCOMPARE(p.value("schedule_to_min").toInt(), 5);
        QCOMPARE(p.value("scheduler_days").toInt(), 2);
        QCOMPARE(p.value("excluded_file_names_enabled").toBool(), true);
        QVERIFY(p.value("excluded_file_names").toString().contains("*.lnk\n*.scr"));
        QVERIFY(c.set("skip_files", "false").isEmpty());
        QCOMPARE(preferencesFor(c, "x").value("excluded_file_names_enabled").toBool(), false);
    }

    void shareLimits()
    {
        const QUrlQuery f = shareLimitsForm("abc", {{"ratio", 1.5}, {"minutes", 90}, {"action", "stop"}}, -2);
        QCOMPARE(f.queryItemValue("hashes"), QStringLiteral("abc"));
        QCOMPARE(f.queryItemValue("ratioLimit"), QStringLiteral("1.50"));
        QCOMPARE(f.queryItemValue("seedingTimeLimit"), QStringLiteral("90"));
        QCOMPARE(f.queryItemValue("inactiveSeedingTimeLimit"), QStringLiteral("-2"));
        QCOMPARE(f.queryItemValue("shareLimitAction"), QStringLiteral("Stop"));
        QCOMPARE(f.queryItemValue("shareLimitsMode"), QStringLiteral("Default"));
        const QUrlQuery g = shareLimitsForm("abc", {{"ratio", -1}, {"minutes", -2}, {"mode", "MatchAll"}}, 30);
        QCOMPARE(g.queryItemValue("ratioLimit"), QStringLiteral("-1"));
        QCOMPARE(g.queryItemValue("seedingTimeLimit"), QStringLiteral("-2"));
        QCOMPARE(g.queryItemValue("inactiveSeedingTimeLimit"), QStringLiteral("30"));
        QCOMPARE(g.queryItemValue("shareLimitAction"), QStringLiteral("Default"));
        QCOMPARE(g.queryItemValue("shareLimitsMode"), QStringLiteral("MatchAll"));
    }

    void torrentLimitsRead()
    {
        const QVariantMap l = torrentLimits({{"dl_limit", 8192}, {"up_limit", -1}, {"ratio_limit", 2.0},
                                             {"seeding_time_limit", -2}, {"share_limit_action", "Remove"},
                                             {"force_start", true}, {"priority", 4}, {"queue_rank", 2}});
        QCOMPARE(l.value("download").toInt(), 8);
        QCOMPARE(l.value("upload").toInt(), 0);
        QCOMPARE(l.value("ratio").toDouble(), 2.0);
        QCOMPARE(l.value("minutes").toInt(), -2);
        QCOMPARE(l.value("action").toString(), QStringLiteral("remove"));
        QCOMPARE(l.value("forced").toBool(), true);
        QCOMPARE(l.value("queue").toInt(), 2);
        QCOMPARE(torrentLimits({}).value("ratio").toInt(), -2);
    }
};

QTEST_GUILESS_MAIN(TstLimits)
#include "tst_limits.moc"
