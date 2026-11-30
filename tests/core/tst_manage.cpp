// Categories worked out from a torrent, the virus scanners' answers and records, the named
// tracker lists and what syncing them changes on a torrent. No window, no engine.
#include "categories.h"
#include "client.h"
#include "config.h"
#include "scan.h"
#include "trackers.h"
#include "trackersources.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace uqbit;

static QJsonArray files(std::initializer_list<std::pair<const char *, double>> list)
{
    QJsonArray out;
    for (const auto &f : list)
        out.append(QJsonObject{{"name", f.first}, {"size", f.second}});
    return out;
}

static QString script(const QString &path, const QByteArray &body)
{
    QFile f(path);
    if (f.open(QIODevice::WriteOnly))
        f.write("#!/bin/sh\n" + body);
    f.close();
    f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return path;
}

class TstManage : public QObject {
    Q_OBJECT
private slots:
    void init()
    {
        qputenv("XDG_STATE_HOME", m_dir.filePath("state").toUtf8());
        QDir(m_dir.filePath("state")).removeRecursively();
    }

    void categoryFromFiles()
    {
        QCOMPARE(guessCategory("Big Buck Bunny", files({{"bbb.mkv", 9e8}, {"bbb.nfo", 900}, {"cover.jpg", 5e4}})),
                 QString("Films"));
        QCOMPARE(guessCategory("Some Show", files({{"Some.Show.S01E01.mkv", 4e8}, {"Some.Show.S01E02.mkv", 4e8}})),
                 QString("TV"));
        QCOMPARE(guessCategory("Show.S02.1080p", files({{"ep1.mkv", 4e8}})), QString("TV"));
        QCOMPARE(guessCategory("An Album", files({{"01.flac", 3e7}, {"02.flac", 3e7}, {"cover.jpg", 2e5}})),
                 QString("Music"));
        QCOMPARE(guessCategory("A Book", files({{"book.epub", 1e6}})), QString("Books"));
        // A parsed .torrent file names its files "path", the engine "name".
        QCOMPARE(guessCategory("Novels", QJsonArray{QJsonObject{{"path", "Novels/one.epub"}, {"size", 5e5}}}),
                 QString("Books"));
        QCOMPARE(guessCategory("archlinux-2026.11.01-x86_64", files({{"archlinux-2026.11.01-x86_64.iso", 1e9}})),
                 QString("Software"));
        QCOMPARE(guessCategory("Some Game [FitGirl Repack]", files({{"setup.exe", 5e6}, {"data.iso", 4e10}})),
                 QString("Games"));
        QCOMPARE(guessCategory("Holiday", files({{"a.JPG", 5e6}, {"b.png", 5e6}})), QString("Pictures"));
        // Mostly something uQbit doesn't know: no category (the name says nothing either).
        QCOMPARE(guessCategory("dataset", files({{"data.bin", 9e9}, {"readme.pdf", 1e4}})), QString());
        QCOMPARE(guessCategory("smoke-data.bin", files({{"smoke-data.bin", 3e6}})), QString());
    }

    void categoryFromAMagnetsName()
    {
        QCOMPARE(guessCategory("Some.Show.S03E07.720p.WEB.x264"), QString("TV"));
        QCOMPARE(guessCategory("Some Film (2019) 1080p BluRay x265"), QString("Films"));
        QCOMPARE(guessCategory("Artist - Album (2020) [FLAC]"), QString("Music"));
        QCOMPARE(guessCategory("ubuntu-26.04-desktop-amd64.iso"), QString("Software"));
        QCOMPARE(guessCategory("Smoke Magnet"), QString());
        QCOMPARE(guessCategory(""), QString());
        QVERIFY(guessableCategories().contains("TV"));
    }

    void categoryNames()
    {
        QVERIFY(validCategory("Films"));
        QVERIFY(validCategory("Linux ISOs"));
        QVERIFY(validCategory("TV/Drama"));
        QVERIFY(!validCategory(""));
        QVERIFY(!validCategory(" Films"));
        QVERIFY(!validCategory("/Films"));
        QVERIFY(!validCategory("Films/"));
        QVERIFY(!validCategory("a//b"));
        QVERIFY(!validCategory("a\\b"));
        QVERIFY(!validCategory(QString(61, 'x')));
    }

    void oysteravAnswers()
    {
        const QByteArray clean = "{\"event\":\"progress\",\"percent\":100}\n"
                                 "{\"event\":\"result\",\"clean\":true,\"findings\":[],\"pack_errors\":[]}\n";
        bool busy = true;
        ScanResult r = readOysterav(0, clean, "", &busy);
        QCOMPARE(r.verdict, QString("clean"));
        QVERIFY(!busy);
        QCOMPARE(r.scanner, QString("oysterAV"));
        r = readOysterav(1, "{\"event\":\"result\",\"clean\":false,\"findings\":[{\"path\":\"/x\",\"threat_name\":\"Win.Test\"},"
                            "{\"threat_name\":\"Win.Test\"},{\"threat_name\":\"Other\"}],\"pack_errors\":[]}\n", "", &busy);
        QCOMPARE(r.verdict, QString("threat"));
        QCOMPARE(r.threats, (QStringList{"Win.Test", "Other"}));
        r = readOysterav(2, "{\"event\":\"result\",\"clean\":false,\"findings\":[],\"pack_errors\":[{\"error\":\"no signatures\"}]}\n", "", &busy);
        QCOMPARE(r.verdict, QString("error"));
        QCOMPARE(r.detail, QString("no signatures"));
        r = readOysterav(3, "", "busy", &busy);
        QVERIFY(busy);
        QCOMPARE(r.verdict, QString("error"));
        r = readOysterav(2, "", "\nboom\n", &busy);
        QCOMPARE(r.detail, QString("boom"));
        // A clean line with a failing exit code is not a clean download; nor is no answer.
        QCOMPARE(readOysterav(2, clean, "", &busy).verdict, QString("error"));
        QCOMPARE(readOysterav(0, "not json\n", "", &busy).verdict, QString("error"));
        QCOMPARE(readOysterav(5, "", "", &busy).verdict, QString("error"));
    }

    void clamavAnswers()
    {
        QCOMPARE(readClamav(0, "", "").verdict, QString("clean"));
        ScanResult r = readClamav(1, "/d/a: b.exe: Win.Test.EICAR_HDB-1 FOUND\n/d/c: Win.Test.EICAR_HDB-1 FOUND\n/d/e: Other FOUND\n", "");
        QCOMPARE(r.verdict, QString("threat"));
        QCOMPARE(r.threats, (QStringList{"Win.Test.EICAR_HDB-1", "Other"}));
        QCOMPARE(r.scanner, QString("ClamAV"));
        r = readClamav(2, "", "LibClamAV Error: cli_loaddbdir: No supported database files found\n");
        QCOMPARE(r.verdict, QString("error"));
        QVERIFY(r.detail.contains("No supported database"));
        // "Found" with no name, or a crash: not clean.
        QCOMPARE(readClamav(1, "", "").verdict, QString("error"));
        QCOMPARE(readClamav(-1, "", "").verdict, QString("error"));
    }

    void scannersAreFoundAndRun()
    {
        const QString file = m_dir.filePath("download.bin");
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("data");
        f.close();
        // oysterAV first: busy once, then a threat.
        const QString oyst = script(m_dir.filePath("oyst-cli"),
            "[ \"$1\" = scan ] && [ \"$3\" = --ndjson ] || exit 9\n"
            "if [ ! -e \"$0.asked\" ]; then touch \"$0.asked\"; exit 3; fi\n"
            "echo '{\"event\":\"result\",\"clean\":false,\"findings\":[{\"path\":\"'$2'\",\"threat_name\":\"Test.Threat\"}],\"pack_errors\":[]}'\n"
            "exit 1\n");
        const QString clam = script(m_dir.filePath("clamscan"), "echo \"$4: Clam.Threat FOUND\"; exit 1\n");
        qputenv("UQBIT_OYST_CLI", oyst.toUtf8());
        qputenv("UQBIT_CLAMSCAN", clam.toUtf8());
        Scanner s = findScanner();
        QCOMPARE(s.kind, QString("oysterav"));
        ScanResult r = scanPath(s, file, 10, 3);
        QCOMPARE(r.verdict, QString("threat"));
        QCOMPARE(r.threats, QStringList{"Test.Threat"});
        // No oysterAV: ClamAV.
        qputenv("UQBIT_OYST_CLI", m_dir.filePath("nowhere").toUtf8());
        s = findScanner();
        QCOMPARE(s.kind, QString("clamav"));
        QCOMPARE(s.title(), QString("ClamAV"));
        r = scanPath(s, file);
        QCOMPARE(r.threats, QStringList{"Clam.Threat"});
        // Neither.
        qputenv("UQBIT_CLAMSCAN", m_dir.filePath("nowhere").toUtf8());
        s = findScanner();
        QCOMPARE(s.kind, QString());
        QCOMPARE(scanPath(s, file).verdict, QString("error"));
        // Files that are gone, or a path that isn't whole: never "clean".
        s = {"clamav", clam};
        QCOMPARE(scanPath(s, m_dir.filePath("gone")).verdict, QString("error"));
        QCOMPARE(scanPath(s, "relative/path").verdict, QString("error"));
        qunsetenv("UQBIT_OYST_CLI");
        qunsetenv("UQBIT_CLAMSCAN");
    }

    void scanRecordsAreKept()
    {
        QCOMPARE(scanRecords().size(), 0);
        ScanResult r;
        r.verdict = "threat";
        r.threats = {"A", "B"};
        r.scanner = "oysterAV";
        QVERIFY(storeScan("aa", scanRecord(r, "Name", "/x/Name")));
        r.verdict = "clean";
        r.threats.clear();
        QVERIFY(storeScan("bb", scanRecord(r, "Other", "/x/Other")));
        const QJsonObject all = scanRecords();
        QCOMPARE(all.size(), 2);
        QCOMPARE(all.value("aa").toObject().value("verdict").toString(), QString("threat"));
        QCOMPARE(scanSentence(all.value("aa").toObject()), QString("Threat found by oysterAV: A, B"));
        QCOMPARE(scanSentence(all.value("bb").toObject()), QString("No threats found (oysterAV)"));
        QCOMPARE(scanSentence({{"verdict", "error"}, {"detail", "why"}}), QString("Couldn't be scanned: why"));
        QCOMPARE(scanSentence({{"verdict", "scanning"}, {"scanner", "ClamAV"}}), QString("Being scanned by ClamAV…"));
        QCOMPARE(scanSentence({}), QString());
        QVERIFY(!storeScan("", {}));
    }

    void trackerSourcesByName()
    {
        Config c(m_dir.filePath("sources.json"));
        QCOMPARE(c.text("tracker_sources"), QString("ngosang-best"));
        QCOMPARE(trackerListUrls(c), QStringList{QString::fromLatin1(findTrackerSource("ngosang-best")->url)});
        QVERIFY(!c.set("tracker_sources", "nobody-best").isEmpty());
        QVERIFY(!c.set("tracker_sources", "ngosang-best,xiu2-best").isEmpty());
        QCOMPARE(c.set("tracker_sources", "xiu2-best newtrackon-stable"), QString());
        QCOMPARE(c.set("tracker_lists", "https://a.example/list.txt"), QString());
        const QStringList urls = trackerListUrls(c);
        QCOMPARE(urls.size(), 3);
        QCOMPARE(urls.at(2), QString("https://a.example/list.txt"));
        QCOMPARE(c.set("tracker_sources", ""), QString());
        QCOMPARE(trackerListUrls(c).size(), 1);
        for (const TrackerSource &s : trackerSources()) {
            QVERIFY(QString::fromLatin1(s.url).startsWith("https://"));
            QCOMPARE(c.set("tracker_sources", s.id), QString());
        }
        QCOMPARE(trackerTiers({"udp://a/announce", "udp://b/announce"}), QString("udp://a/announce\n\nudp://b/announce"));
    }

    void whatSyncingChangesOnATorrent()
    {
        const QJsonArray present{QJsonObject{{"url", "** [DHT] **"}, {"status", 2}},
                                 QJsonObject{{"url", "udp://own/announce"}, {"status", 2}},
                                 QJsonObject{{"url", "udp://kept/announce"}, {"status", 4}},
                                 QJsonObject{{"url", "udp://dropped-dead/announce"}, {"status", 4}},
                                 QJsonObject{{"url", "udp://dropped-working/announce"}, {"status", 2}}};
        const QStringList before{"udp://kept/announce", "udp://dropped-dead/announce",
                                 "udp://dropped-working/announce", "udp://dropped-absent/announce"};
        const QStringList now{"udp://kept/announce", "udp://new/announce"};
        const TrackerChange c = trackerChange(present, before, now);
        QCOMPARE(c.add, QStringList{"udp://new/announce"});
        // A tracker the lists dropped goes, unless it works for this torrent; its own stay.
        QCOMPARE(c.remove, QStringList{"udp://dropped-dead/announce"});
        const TrackerChange same = trackerChange(present, now, now);
        QCOMPARE(same.add, QStringList{"udp://new/announce"});
        QVERIFY(same.remove.isEmpty());
    }

    void newSettings()
    {
        Config c(m_dir.filePath("new.json"));
        QCOMPARE(c.boolean("auto_management"), false);
        QCOMPARE(c.boolean("auto_category"), true);
        QCOMPARE(c.boolean("scan_downloads"), true);
        QCOMPARE(c.text("when_threat"), QString("stop"));
        QCOMPARE(c.boolean("trackers_existing"), true);
        QJsonObject p = preferencesFor(c, "/usr/bin/uqbit");
        QCOMPARE(p.value("auto_tmm_enabled").toBool(), false);
        // The scan runs from the engine's "finished" hook, so it's on even with no notification.
        c.set("notify_finished", "false");
        QCOMPARE(preferencesFor(c, "/usr/bin/uqbit").value("autorun_enabled").toBool(), true);
        c.set("auto_management", "true");
        p = preferencesFor(c, "/usr/bin/uqbit");
        QCOMPARE(p.value("auto_tmm_enabled").toBool(), true);
        QCOMPARE(p.value("torrent_changed_tmm_enabled").toBool(), true);
        QCOMPARE(p.value("save_path_changed_tmm_enabled").toBool(), false);
        QVERIFY(!c.set("when_threat", "delete").isEmpty());
    }

private:
    QTemporaryDir m_dir;
};

QTEST_GUILESS_MAIN(TstManage)
#include "tst_manage.moc"
