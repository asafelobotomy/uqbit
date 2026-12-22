#include "searchmerge.h"

#include <QHash>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>

#include <algorithm>

namespace uqbit {

QString resultKey(const QString &url)
{
    static const QRegularExpression btih(
        QStringLiteral("[?&]xt=urn:btih:([0-9A-Fa-f]{40}|[A-Za-z2-7]{32})(?:&|$)"));
    const QRegularExpressionMatch m = url.startsWith(QLatin1String("magnet:")) ? btih.match(url)
                                                                              : QRegularExpressionMatch();
    return m.hasMatch() ? m.captured(1).toLower() : url;
}

static QString sourceOf(const QJsonObject &x)
{
    const QString host = QUrl(x.value("siteUrl").toString()).host();
    return host.isEmpty() ? x.value("engineName").toString() : host;
}

bool mergeResults(QVariantList &list, const QJsonArray &raw, int cap)
{
    QList<QVariantMap> rows;
    QHash<QString, int> at;
    rows.reserve(list.size() + raw.size());
    for (const QVariant &v : std::as_const(list)) {
        rows << v.toMap();
        at.insert(resultKey(rows.last().value("url").toString()), int(rows.size()) - 1);
    }
    bool changed = false;
    for (const QJsonValue &v : raw) {
        const QJsonObject x = v.toObject();
        const QString url = x.value("fileUrl").toString();
        if (url.isEmpty())
            continue;
        const QString source = sourceOf(x);
        const int seeds = x.value("nbSeeders").toInt(), leechers = x.value("nbLeechers").toInt();
        const double date = x.value("pubDate").toDouble();
        const auto found = at.constFind(resultKey(url));
        if (found != at.constEnd()) {
            QVariantMap &r = rows[*found];
            QStringList sites = r.value("sites").toStringList();
            if (!source.isEmpty() && !sites.contains(source)) {
                r.insert("sites", sites << source);
                changed = true;
            }
            QStringList engines = r.value("engines").toStringList();
            if (!engines.contains(x.value("engineName").toString())) {
                r.insert("engines", engines << x.value("engineName").toString());
                changed = true;
            }
            // Each site counts the peers it knows of: the higher count is nearer the truth.
            if (seeds > r.value("seeds").toInt() || leechers > r.value("leechers").toInt()) {
                r.insert("seeds", std::max(seeds, r.value("seeds").toInt()));
                r.insert("leechers", std::max(leechers, r.value("leechers").toInt()));
                changed = true;
            }
            if (r.value("date").toDouble() <= 0 && date > 0)
                r.insert("date", date);
            if (r.value("page").toString().isEmpty())
                r.insert("page", x.value("descrLink").toString());
            continue;
        }
        at.insert(resultKey(url), int(rows.size()));
        rows << QVariantMap{{"name", x.value("fileName").toString()},
                            {"url", url},
                            {"size", x.value("fileSize").toDouble()},
                            {"seeds", seeds},
                            {"leechers", leechers},
                            {"site", QUrl(x.value("siteUrl").toString()).host()},
                            {"engine", x.value("engineName").toString()},
                            {"page", x.value("descrLink").toString()},
                            {"date", date > 0 ? date : 0.0},
                            {"sites", source.isEmpty() ? QStringList() : QStringList{source}},
                            {"engines", QStringList{x.value("engineName").toString()}}};
        changed = true;
    }
    if (!changed)
        return false;
    std::stable_sort(rows.begin(), rows.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return a.value("seeds").toInt() > b.value("seeds").toInt();
    });
    if (rows.size() > cap)
        rows.resize(cap);
    list.clear();
    list.reserve(rows.size());
    for (const QVariantMap &r : std::as_const(rows))
        list << r;
    return true;
}

} // namespace uqbit
