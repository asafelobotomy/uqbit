// What a search keeps of its plugins' results (src/searchmerge.cpp).
#include "searchmerge.h"

#include <QJsonObject>
#include <QtTest>

using namespace uqbit;

static QJsonObject raw(const QString &name, const QString &url, int seeds, const QString &site,
                       double date = 0, int leechers = 1)
{
    return {{"fileName", name}, {"fileUrl", url}, {"fileSize", 1000.0}, {"nbSeeders", seeds},
            {"nbLeechers", leechers}, {"siteUrl", "https://" + site}, {"engineName", site.section('.', 0, 0)},
            {"descrLink", "https://" + site + "/t"}, {"pubDate", date}};
}

class TstSearch : public QObject {
    Q_OBJECT
    const QString a = QStringLiteral("magnet:?xt=urn:btih:AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA&dn=one");
    const QString aAgain = QStringLiteral("magnet:?dn=other+name&xt=urn:btih:aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa&tr=udp://t");

private slots:
    void aTorrentIsKnownByItsId()
    {
        QCOMPARE(resultKey(a), resultKey(aAgain));
        QCOMPARE(resultKey(a), QString(40, 'a'));
        QCOMPARE(resultKey("magnet:?xt=urn:btih:MFRGGZDFMZTWQ2LKNNWG23TPOBYXE43U"),
                 QString("mfrggzdfmztwq2lknnwg23tpobyxe43u"));
        // A page or a .torrent link is only ever itself.
        QCOMPARE(resultKey("https://x.example/t/1.torrent"), QString("https://x.example/t/1.torrent"));
        QVERIFY(resultKey("https://x.example/?xt=urn:btih:" + QString(40, 'a')) != resultKey(a));
    }

    void theSameTorrentOnTwoSitesIsOneResult()
    {
        QVariantList list;
        QVERIFY(mergeResults(list, {raw("One", a, 10, "a.example"), raw("Two", "https://b.example/2", 50, "b.example")}, 100));
        QCOMPARE(list.size(), 2);
        QCOMPARE(list.at(0).toMap().value("name").toString(), QString("Two")); // best seeded first
        QVERIFY(mergeResults(list, {raw("One again", aAgain, 80, "b.example", 1700000000, 0)}, 100));
        QCOMPARE(list.size(), 2);
        const QVariantMap one = list.at(0).toMap();
        QCOMPARE(one.value("name").toString(), QString("One")); // the first name stays
        QCOMPARE(one.value("seeds").toInt(), 80);               // the higher counts
        QCOMPARE(one.value("leechers").toInt(), 1);
        QCOMPARE(one.value("sites").toStringList(), QStringList({"a.example", "b.example"}));
        QCOMPARE(one.value("date").toDouble(), 1700000000.0);
        QCOMPARE(one.value("engines").toStringList(), QStringList({"a", "b"}));
        // Nothing new: nothing changes, and the window isn't told.
        QVERIFY(!mergeResults(list, {raw("One", a, 10, "a.example")}, 100));
        QVERIFY(!mergeResults(list, {}, 100));
        QVERIFY(!mergeResults(list, {QJsonObject{{"fileName", "no link"}}}, 100));
    }

    void pastTheCapTheBestSeededStay()
    {
        QVariantList list;
        QJsonArray first, later;
        for (int i = 0; i < 5; ++i)
            first.append(raw(QStringLiteral("early %1").arg(i), QStringLiteral("https://a.example/%1").arg(i), i, "a.example"));
        mergeResults(list, first, 5);
        for (int i = 0; i < 5; ++i)
            later.append(raw(QStringLiteral("late %1").arg(i), QStringLiteral("https://b.example/%1").arg(i), 100 + i, "b.example"));
        mergeResults(list, later, 5);
        QCOMPARE(list.size(), 5);
        // The ones that came later and are better seeded pushed the early ones out.
        for (const QVariant &v : std::as_const(list))
            QVERIFY(v.toMap().value("name").toString().startsWith("late"));
        QCOMPARE(list.first().toMap().value("seeds").toInt(), 104);
    }

    void unknownCountsAndDates()
    {
        QVariantList list;
        mergeResults(list, {raw("x", "https://a.example/x", -1, "a.example", -1)}, 10);
        QCOMPARE(list.first().toMap().value("seeds").toInt(), -1);
        QCOMPARE(list.first().toMap().value("date").toDouble(), 0.0);
    }
};

QTEST_GUILESS_MAIN(TstSearch)
#include "tst_search.moc"
