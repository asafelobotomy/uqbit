// Adding a search result. It goes through the add sheet like a pasted link, so its category,
// folder and the free space show before anything is added. A result's link is often a site's
// page, not a torrent: the plugin that found it knows how to get the torrent from it, so uQbit runs
// the plugin's own downloader (nova3's nova2dl.py, the way qBittorrent's window does) and puts the
// .torrent it gets, or the magnet link, in the sheet. The plugin is held like the engine: when the
// engine runs as its sandboxed systemd unit, the plugin runs in the same kind of sandbox (systemd-run),
// writing only to <state>/fetch. When it can't run, the engine fetches and adds it
// (search/downloadTorrent) without the sheet, as before.
#include "app.h"
#include "privacy.h"
#include "engine.h"
#include "plugins.h"

#include <QClipboard>
#include <QDir>
#include <QGuiApplication>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

namespace uqbit {

namespace {
constexpr int kFetchTimeoutMs = 60 * 1000;

QString fetchDir() { return stateDir() + "/fetch"; }

/// A systemd property value, quoted and escaped.
QString unitQuote(QString v)
{
    v.replace('\\', QLatin1String("\\\\")).replace('"', QLatin1String("\\\""));
    return '"' + v.replace('%', QLatin1String("%%")) + '"';
}

QString python()
{
    const QString p3 = QStandardPaths::findExecutable("python3");
    return p3.isEmpty() ? QStandardPaths::findExecutable("python") : p3;
}
} // namespace

void App::copyResult(int index, const QString &what)
{
    if (index < 0 || index >= m_results.size())
        return;
    const QVariantMap r = m_results.at(index).toMap();
    const bool link = what == "link";
    QGuiApplication::clipboard()->setText(r.value(link ? "url" : "name").toString());
    emit notice(!link ? tr("Name copied")
                : r.value("url").toString().startsWith("magnet:") ? tr("Magnet link copied") : tr("Link copied"));
}

void App::addResult(int index)
{
    if (!m_client || index < 0 || index >= m_results.size())
        return;
    const QVariantMap r = m_results.at(index).toMap();
    const QString url = r.value("url").toString();
    const QVariantMap hint{{"name", r.value("name")}, {"size", r.value("size")},
                           {"source", r.value("site")}, {"seeds", r.value("seeds")},
                           {"leechers", r.value("leechers")}};
    if (url.startsWith("magnet:")) {
        queueInputs({url}, hint);
        return;
    }
    if (!url.startsWith("https://") && !url.startsWith("http://")) {
        emit notice(tr("That result has no link uQbit can open"));
        return;
    }
    // A site's page or .torrent: the engine has the plugin that found it get the torrent, then
    // the sheet shows its magnet link and files (fetchPendingMetadata). An older engine runs
    // the plugin's downloader here instead (fetchResult).
    if (!m_config.boolean("ask_before_adding")) {
        fetchResult(r); // straight in: no sheet to wait in
        return;
    }
    QVariantMap viaEngine = hint;
    viaEngine.insert("downloader", r.value("engine"));
    queueInputs({url}, viaEngine);
}

void App::fetchResult(const QVariantMap &r)
{
    // The plugin fetches the result's page itself, not through the engine's VPN binding.
    const QString held = offVpnRefusal(m_config);
    if (!held.isEmpty()) {
        emit notice(held);
        return;
    }
    const QString engine = r.value("engine").toString();
    const QString script = QDir(enginePluginDir()).absoluteFilePath("../nova2dl.py");
    const QString py = python();
    if (py.isEmpty() || !QFileInfo::exists(script)
        || !QRegularExpression("^[A-Za-z0-9_]{1,64}$").match(engine).hasMatch()) {
        engineDownload(r);
        return;
    }
    emit notice(tr("Getting the torrent from %1…").arg(r.value("site").toString()));
    QDir().mkpath(fetchDir());
    auto *p = new QProcess(this);
    const QString nova3 = QFileInfo(script).absolutePath();
    p->setWorkingDirectory(nova3);
    // The plugin's downloader saves the .torrent with tempfile, which follows TMPDIR.
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("TMPDIR", fetchDir());
    p->setProcessEnvironment(env);
    p->setStandardInputFile(QProcess::nullDevice());
    p->setProcessChannelMode(QProcess::SeparateChannels);
    auto *timer = new QTimer(p);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, p, [p] { p->kill(); });
    connect(p, &QProcess::finished, this, [this, p, r](int code, QProcess::ExitStatus st) {
        p->deleteLater();
        // nova2dl prints "<file or magnet> <url>". The file is a temporary .torrent.
        const QString line = QString::fromUtf8(p->readAllStandardOutput()).section('\n', 0, 0).trimmed();
        const QString url = r.value("url").toString();
        QString got = line.endsWith(' ' + url) ? line.left(line.size() - url.size() - 1) : line.section(' ', 0, 0);
        const QVariantMap hint{{"name", r.value("name")}, {"size", r.value("size")},
                               {"source", r.value("site")}, {"seeds", r.value("seeds")},
                               {"leechers", r.value("leechers")}};
        if (st == QProcess::NormalExit && code == 0 && got.startsWith("magnet:")) {
            queueInputs({got}, hint);
            return;
        }
        const QFileInfo file(got);
        if (st == QProcess::NormalExit && code == 0 && file.isAbsolute() && file.isFile()
            && file.size() > 0) {
            QVariantMap h = hint;
            // Only a file in uQbit's fetch folder is ours to remove afterwards.
            h.insert("temp", file.absolutePath() == QFileInfo(fetchDir()).absoluteFilePath());
            queueInputs({file.absoluteFilePath()}, h);
            return;
        }
        engineDownload(r);
    });
    const QStringList cmd{py, QFileInfo(script).fileName(), engine, r.value("url").toString()};
    if (engineUnitActive() && !QStandardPaths::findExecutable("systemd-run").isEmpty()) {
        QStringList args{"--user", "--pipe", "--wait", "--quiet", "--collect",
                         "--setenv=TMPDIR=" + fetchDir(), "--working-directory=" + nova3};
        // A search plugin is someone else's Python: it sees its own folder and the fetch folder,
        // and nothing else of the home folder.
        for (const char *prop : {"NoNewPrivileges=yes", "ProtectSystem=strict", "ProtectHome=tmpfs",
                                 "PrivateTmp=yes", "RestrictSUIDSGID=yes", "LockPersonality=yes",
                                 "RestrictAddressFamilies=AF_INET AF_INET6 AF_UNIX"})
            args << "-p" << QString::fromLatin1(prop);
        args << "-p" << "BindReadOnlyPaths=" + unitQuote(nova3);
        args << "-p" << "BindPaths=" + unitQuote(fetchDir());
        args << "-p" << "ReadWritePaths=" + unitQuote(fetchDir());
        p->start("systemd-run", args + cmd);
    } else {
        p->start(cmd.first(), cmd.mid(1));
    }
    timer->start(kFetchTimeoutMs);
}

void App::engineDownload(const QVariantMap &r)
{
    if (!m_client)
        return;
    const QString url = r.value("url").toString();
    QUrlQuery form;
    form.addQueryItem("torrentUrl", url);
    form.addQueryItem("pluginName", r.value("engine").toString());
    m_client->post("search/downloadTorrent", form, [this, url, r](const Reply &rep) {
        if (rep.status == 404) { // qBittorrent 4: no downloadTorrent; hope it is a .torrent
            queueInputs({url}, {{"name", r.value("name")}, {"size", r.value("size")},
                                {"source", r.value("site")}});
            return;
        }
        if (!rep.ok()) {
            emit notice(tr("Couldn't add: %1").arg(rep.error));
            return;
        }
        emit notice(tr("Adding it straight from %1…").arg(r.value("site").toString()));
        QTimer::singleShot(1500, this, &App::poll);
    });
}

} // namespace uqbit
