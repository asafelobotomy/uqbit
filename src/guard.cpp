#include "guard.h"

#include "config.h"
#include "privacy.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QUrlQuery>

#include <unistd.h>

namespace uqbit {

QString folderRefusal(const QString &folder)
{
    const QString f = QDir::cleanPath(QDir::isAbsolutePath(folder) ? folder : expandHome(folder));
    const QString home = QDir::cleanPath(QDir::homePath());
    if (f == QLatin1String("/") || f == home || (home + '/').startsWith(f + '/'))
        return QStringLiteral("uQbit doesn't save straight into %1: its engine is kept out of the rest of "
                              "your home folder, and that would let it into all of it. Choose a folder "
                              "inside it, such as ~/Downloads.")
            .arg(f == home ? QStringLiteral("your home folder") : f);
    if (f.startsWith(home + "/.")) {
        const QString top = f.mid(home.size() + 1).section('/', 0, 0);
        return QStringLiteral("uQbit doesn't save into ~/%1: hidden folders hold settings and keys, and the "
                              "engine is kept out of them. Choose another folder, such as ~/Downloads.")
            .arg(top);
    }
    return {};
}

// A line of /proc/net/tcp: "0: 0100007F:45B5 00000000:0000 0A 00000000:00000000 00:00000000 00000000 1000 0 123 …":
// local address:port (hex), remote, state (0A = listening), queues, timer, retransmits, uid.
static int listenerIn(const QString &text, int port)
{
    static const QRegularExpression space("\\s+");
    for (const QString &line : text.split('\n')) {
        const QStringList w = line.trimmed().split(space, Qt::SkipEmptyParts);
        if (w.size() < 8 || w.at(3) != QLatin1String("0A"))
            continue;
        const QString local = w.at(1);
        const int colon = local.lastIndexOf(':');
        bool ok = false;
        if (colon < 0 || local.mid(colon + 1).toInt(&ok, 16) != port || !ok)
            continue;
        // Loopback or every address: what a connection to 127.0.0.1 reaches.
        const QString addr = local.left(colon);
        if (addr != QLatin1String("0100007F") && addr.count('0') != addr.size()
            && addr != QLatin1String("0000000000000000FFFF00000100007F"))
            continue;
        const int uid = w.at(7).toInt(&ok);
        if (ok)
            return uid;
    }
    return -1;
}

int listenerUid(const QString &tcp, const QString &tcp6, int port)
{
    const int v4 = listenerIn(tcp, port);
    return v4 >= 0 ? v4 : listenerIn(tcp6, port);
}

static QString slurp(const char *path)
{
    QFile f(QString::fromLatin1(path));
    return f.open(QIODevice::ReadOnly) ? QString::fromLatin1(f.readAll()) : QString();
}

QString portStranger(int port)
{
    const int uid = listenerUid(slurp("/proc/net/tcp"), slurp("/proc/net/tcp6"), port);
    if (uid < 0 || uid == int(getuid()))
        return {};
    return QStringLiteral("another user's program (user id %1) is listening on port %2, where uQbit's torrent "
                          "engine should be: uQbit didn't send it its password. Set another port with "
                          "`uqbit config set webui_port PORT`.")
        .arg(uid)
        .arg(port);
}

// What makes the engine itself fetch from the web, outside libtorrent and so outside its
// binding to the VPN: searches and plugins, and http links to add or read.
static bool engineGoesOnline(const QString &path, const QUrlQuery &query)
{
    static const QRegularExpression web("(^|\\n)\\s*https?://", QRegularExpression::CaseInsensitiveOption);
    if (path == QLatin1String("search/start") || path == QLatin1String("search/installPlugin")
        || path == QLatin1String("search/updatePlugins"))
        return true;
    if (path == QLatin1String("torrents/add"))
        return web.match(query.queryItemValue(QStringLiteral("urls"), QUrl::FullyDecoded)).hasMatch();
    if (path == QLatin1String("torrents/fetchMetadata"))
        return web.match(query.queryItemValue(QStringLiteral("source"), QUrl::FullyDecoded)).hasMatch();
    return false;
}

QString heldOffVpn(const QString &path, const QUrlQuery &query)
{
    return engineGoesOnline(path, query) ? offVpnRefusal(Config()) : QString();
}

} // namespace uqbit
