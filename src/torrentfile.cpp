#include "torrentfile.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>
#include <QVariant>

#include <functional>

namespace uqbit {

namespace {

constexpr int kMaxFiles = 100000;
constexpr int kMaxMagnetTrackers = 60;

// A bencode value: an integer, a byte string, a list or a dictionary.
struct Reader {
    const QByteArray &d;
    qsizetype i = 0;
    int depth = 0;
    bool bad = false;
    // Where the top-level "info" dictionary's bytes are: its SHA-1 is the torrent's hash.
    qsizetype infoStart = -1;
    qsizetype infoEnd = -1;

    QVariant fail()
    {
        bad = true;
        return {};
    }

    QVariant value()
    {
        if (bad || i >= d.size() || ++depth > 64)
            return fail();
        QVariant out;
        const char c = d.at(i);
        if (c == 'i') {
            const qsizetype end = d.indexOf('e', i);
            if (end < 0)
                return fail();
            bool ok = false;
            out = d.mid(i + 1, end - i - 1).toLongLong(&ok);
            if (!ok)
                return fail();
            i = end + 1;
        } else if (c == 'l') {
            ++i;
            QVariantList list;
            while (!bad && i < d.size() && d.at(i) != 'e')
                list.append(value());
            if (bad || i >= d.size())
                return fail();
            ++i;
            out = list;
        } else if (c == 'd') {
            ++i;
            QVariantMap map;
            while (!bad && i < d.size() && d.at(i) != 'e') {
                const QVariant k = value();
                if (k.typeId() != QMetaType::QByteArray)
                    return fail();
                const QString key = QString::fromUtf8(k.toByteArray());
                const qsizetype start = i;
                map.insert(key, value());
                if (depth == 1 && key == QLatin1String("info")) {
                    infoStart = start;
                    infoEnd = i;
                }
            }
            if (bad || i >= d.size())
                return fail();
            ++i;
            out = map;
        } else if (c >= '0' && c <= '9') {
            const qsizetype colon = d.indexOf(':', i);
            if (colon < 0)
                return fail();
            bool ok = false;
            const qint64 len = d.mid(i, colon - i).toLongLong(&ok);
            if (!ok || len < 0 || colon + 1 + len > d.size())
                return fail();
            out = d.mid(colon + 1, len);
            i = colon + 1 + len;
        } else {
            return fail();
        }
        --depth;
        return out;
    }
};

QString text(const QVariant &v) { return QString::fromUtf8(v.toByteArray()); }

/// A base32 (RFC 4648) info hash, as some magnet links write it, in hex.
QString base32ToHex(const QString &in)
{
    static const QByteArray alphabet("ABCDEFGHIJKLMNOPQRSTUVWXYZ234567");
    QByteArray out;
    quint64 buffer = 0;
    int bits = 0;
    for (const QChar c : in.toUpper()) {
        const qsizetype v = alphabet.indexOf(char(c.toLatin1()));
        if (v < 0)
            return {};
        buffer = (buffer << 5) | quint64(v);
        bits += 5;
        if (bits >= 8) {
            bits -= 8;
            out.append(char((buffer >> bits) & 0xff));
        }
    }
    return QString::fromLatin1(out.toHex());
}

} // namespace

QJsonObject describeTorrent(const QByteArray &data)
{
    if (data.size() > 64 * 1024 * 1024)
        return {{"ok", false}, {"error", "this file is too big to be a torrent"}};
    Reader r{data};
    const QVariantMap root = r.value().toMap();
    const QVariantMap info = root.value("info").toMap();
    if (r.bad || info.isEmpty() || r.infoStart < 0)
        return {{"ok", false}, {"error", "this isn't a torrent file"}};
    const QString name = text(info.value("name.utf-8", info.value("name")));
    qint64 size = 0;
    QJsonArray files;
    // Files in the engine's order, without BEP 47 padding files (the engine doesn't count
    // them either, so a file's place here is its index there).
    int count = 0;
    auto addFile = [&](const QString &path, qint64 len, const QVariantMap &m) {
        if (text(m.value("attr")).contains('p'))
            return;
        size += len;
        if (files.size() < kMaxFiles)
            files.append(QJsonObject{{"path", path}, {"size", len}, {"index", count}});
        ++count;
    };
    if (info.contains("files")) {
        for (const QVariant &f : info.value("files").toList()) {
            const QVariantMap m = f.toMap();
            QStringList parts;
            for (const QVariant &p : m.value("path.utf-8", m.value("path")).toList())
                parts.append(text(p));
            addFile(name + '/' + parts.join('/'), m.value("length").toLongLong(), m);
        }
    } else if (info.contains("file tree")) { // v2-only torrents
        std::function<void(const QVariantMap &, const QString &)> walk =
            [&](const QVariantMap &tree, const QString &prefix) {
                for (auto it = tree.begin(); it != tree.end(); ++it) {
                    const QVariantMap node = it.value().toMap();
                    if (it.key().isEmpty()) {
                        addFile(prefix, node.value("length").toLongLong(), node);
                    } else {
                        walk(node, prefix.isEmpty() ? it.key() : prefix + '/' + it.key());
                    }
                }
            };
        walk(info.value("file tree").toMap(), name);
    } else {
        addFile(name, info.value("length").toLongLong(), info);
    }
    const QByteArray raw = data.mid(r.infoStart, r.infoEnd - r.infoStart);
    const bool v2 = info.value("meta version").toLongLong() == 2;
    const bool v1 = !v2 || info.contains("pieces");
    const QString v1Hash = v1 ? QString::fromLatin1(QCryptographicHash::hash(raw, QCryptographicHash::Sha1).toHex()) : QString();
    const QString v2Hash = v2 ? QString::fromLatin1(QCryptographicHash::hash(raw, QCryptographicHash::Sha256).toHex()) : QString();
    QStringList trackers;
    for (const QVariant &tier : root.value("announce-list").toList())
        for (const QVariant &t : tier.toList())
            trackers.append(text(t));
    trackers.prepend(text(root.value("announce")));
    trackers.removeAll(QString());
    trackers.removeDuplicates();
    return {{"ok", true}, {"name", name}, {"size", size}, {"files", files},
            {"file_count", count}, {"files_complete", count == files.size()},
            {"hash", torrentId(v1Hash, v2Hash)}, {"hash_v1", v1Hash}, {"hash_v2", v2Hash},
            {"private", info.value("private").toLongLong() == 1},
            {"trackers", QJsonArray::fromStringList(trackers)},
            {"magnet", buildMagnet(v1Hash, v2Hash, name, size, trackers)}};
}

QString torrentId(const QString &v1, const QString &v2)
{
    // The engine names a torrent by its v1 hash, or by the first 40 digits of its v2 hash.
    return v1.isEmpty() ? v2.left(40).toLower() : v1.toLower();
}

QString buildMagnet(const QString &v1, const QString &v2, const QString &name, qint64 size,
                    const QStringList &trackers)
{
    QStringList parts;
    if (!v1.isEmpty())
        parts << "xt=urn:btih:" + v1.toLower();
    if (!v2.isEmpty())
        parts << "xt=urn:btmh:1220" + v2.toLower();
    if (parts.isEmpty())
        return {};
    auto enc = [](const QString &s) { return QString::fromLatin1(QUrl::toPercentEncoding(s)); };
    if (!name.isEmpty())
        parts << "dn=" + enc(name);
    if (size > 0)
        parts << "xl=" + QString::number(size);
    for (const QString &t : trackers.mid(0, kMaxMagnetTrackers))
        parts << "tr=" + enc(t);
    return "magnet:?" + parts.join('&');
}

QJsonObject describeMagnet(const QString &link)
{
    const QUrl url(link.trimmed());
    if (url.scheme() != QStringLiteral("magnet"))
        return {{"ok", false}, {"error", "this isn't a magnet link"}};
    const QUrlQuery q(url.query(QUrl::FullyEncoded));
    QString v1, v2, name;
    QStringList trackers;
    qint64 size = 0;
    for (const auto &item : q.queryItems(QUrl::FullyDecoded)) {
        if (item.first == "xt" && item.second.startsWith(QLatin1String("urn:btih:")) && v1.isEmpty()) {
            const QString h = item.second.mid(9);
            v1 = h.size() == 32 ? base32ToHex(h) : h.toLower();
        } else if (item.first == "xt" && item.second.startsWith(QLatin1String("urn:btmh:1220")) && v2.isEmpty()) {
            v2 = item.second.mid(13).toLower();
        } else if (item.first == "dn" && name.isEmpty()) {
            name = item.second;
            name.replace('+', ' ');
        } else if (item.first == "tr" && !trackers.contains(item.second)) {
            trackers.append(item.second);
        } else if (item.first == "xl") {
            size = item.second.toLongLong();
        }
    }
    static const QRegularExpression hex40("^[0-9a-f]{40}$"), hex64("^[0-9a-f]{64}$");
    if (!v1.isEmpty() && !hex40.match(v1).hasMatch())
        v1.clear();
    if (!v2.isEmpty() && !hex64.match(v2).hasMatch())
        v2.clear();
    if (v1.isEmpty() && v2.isEmpty())
        return {{"ok", false}, {"error", "this magnet link has no torrent hash"}};
    return {{"ok", true}, {"name", name}, {"hash", torrentId(v1, v2)}, {"hash_v1", v1},
            {"hash_v2", v2}, {"size", size}, {"trackers", QJsonArray::fromStringList(trackers)}};
}

QString addTrackers(const QString &magnet, const QStringList &more)
{
    const QJsonObject m = describeMagnet(magnet);
    if (!m.value("ok").toBool())
        return magnet;
    QStringList have;
    for (const QJsonValue &t : m.value("trackers").toArray())
        have << t.toString();
    QString out = magnet;
    for (const QString &t : more) {
        if (t.isEmpty() || have.contains(t) || have.size() >= kMaxMagnetTrackers)
            continue;
        have << t;
        out += "&tr=" + QString::fromLatin1(QUrl::toPercentEncoding(t));
    }
    return out;
}

bool isTorrentLink(const QString &text)
{
    const QString t = text.trimmed();
    if (t.startsWith(QLatin1String("magnet:?"), Qt::CaseInsensitive))
        return true;
    return (t.startsWith(QLatin1String("http://")) || t.startsWith(QLatin1String("https://")))
           && QUrl(t).path().endsWith(QLatin1String(".torrent"), Qt::CaseInsensitive);
}

} // namespace uqbit
