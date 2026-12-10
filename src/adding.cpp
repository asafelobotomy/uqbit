// The "add" side of App: links and files in, the add sheet, and sending them to the engine.
#include "app.h"
#include "categories.h"
#include "torrentfile.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QStorageInfo>
#include <QUrl>

namespace uqbit {

void App::openInputs(const QStringList &inputs) { queueInputs(inputs, {}); }

void App::queueInputs(const QStringList &inputs, const QVariantMap &hint)
{
    for (const QString &raw : inputs) {
        const QString in = raw.trimmed();
        if (in.isEmpty())
            continue;
        QVariantMap item{{"input", in}, {"meta", "ready"}};
        if (in.startsWith(QLatin1String("magnet:"), Qt::CaseInsensitive)) {
            const QJsonObject m = describeMagnet(in);
            item.insert("kind", "magnet");
            item.insert("ok", m.value("ok").toBool());
            item.insert("error", m.value("error").toString());
            item.insert("name", m.value("name").toString());
            item.insert("hash", m.value("hash").toString());
            if (m.value("size").toDouble() > 0) {
                item.insert("size", m.value("size").toDouble());
                item.insert("size_guess", true);
            }
            // Its files come from peers (through the engine, so the VPN rule holds).
            item.insert("magnet", in);
            item.insert("meta", "fetching");
        } else if (in.startsWith(QLatin1String("http://")) || in.startsWith(QLatin1String("https://"))) {
            // A .torrent on a site, or a search result's page: the engine gets it and says
            // what's in it; uQbit then adds it by its magnet link.
            item.insert("kind", "url");
            item.insert("ok", true);
            item.insert("name", QUrl(in).fileName());
            item.insert("meta", "fetching");
        } else {
            const QString path = in.startsWith(QLatin1String("file://")) ? QUrl(in).toLocalFile()
                                                                         : expandHome(in);
            QFile f(path);
            item.insert("kind", "file");
            item.insert("input", path);
            if (!f.open(QIODevice::ReadOnly) || f.size() > 64 * 1024 * 1024) {
                item.insert("ok", false);
                item.insert("error", tr("Can't read this file"));
                item.insert("name", QFileInfo(path).fileName());
            } else {
                const QJsonObject t = describeTorrent(f.readAll());
                item.insert("ok", t.value("ok").toBool());
                item.insert("error", t.value("error").toString());
                item.insert("name", t.value("name").toString(QFileInfo(path).fileName()));
                item.insert("size", t.value("size").toDouble());
                item.insert("file_count", t.value("file_count").toInt());
                item.insert("files", t.value("files").toArray().toVariantList());
                item.insert("files_complete", t.value("files_complete").toBool());
                item.insert("hash", t.value("hash").toString());
                item.insert("private", t.value("private").toBool());
                // Always added by its magnet link: the one the .torrent stands for.
                item.insert("magnet", t.value("magnet").toString());
            }
        }
        if (!hint.isEmpty()) {
            if (item.value("name").toString().isEmpty() || item.value("kind") == "url")
                item.insert("name", hint.value("name"));
            if (!(item.value("size").toDouble() > 0) && hint.value("size").toDouble() > 0) {
                item.insert("size", hint.value("size"));
                item.insert("size_guess", true); // what the site said, not the torrent
            }
            for (const char *key : {"source", "temp", "seeds", "leechers", "downloader"})
                if (hint.contains(key))
                    item.insert(key, hint.value(key));
        }
        if (item.value("ok").toBool() && m_config.boolean("auto_category"))
            item.insert("category", guessCategory(item.value("name").toString(),
                                                  QJsonArray::fromVariantList(item.value("files").toList())));
        if (!checkPendingItem(item))
            continue; // the same torrent is in the sheet already
        m_pending.append(item);
    }
    emit pendingChanged();
    if (m_pending.isEmpty())
        return;
    if (!m_config.boolean("ask_before_adding"))
        addPending(QString(), m_config.boolean("start_added"), {});
    else {
        fetchPendingMetadata();
        emit addRequested();
    }
}

int App::pasteLinks()
{
    QStringList links;
    for (const QString &line : QGuiApplication::clipboard()->text().split('\n'))
        if (isTorrentLink(line))
            links.append(line.trimmed());
    if (!links.isEmpty())
        openInputs(links);
    return int(links.size());
}

QString App::downloadFolder() const { return expandHome(m_config.text("download_folder")); }

QVariantMap App::storage(const QString &folderIn) const
{
    QString path = folderIn.trimmed();
    path = path.startsWith(QLatin1String("file://")) ? QUrl(path).toLocalFile() : expandHome(path);
    if (path.isEmpty() || !QDir::isAbsolutePath(path))
        return {{"ok", false}};
    QDir dir(QDir::cleanPath(path));
    while (!dir.exists() && !dir.isRoot())
        dir.setPath(QDir::cleanPath(dir.absolutePath() + "/.."));
    const QStorageInfo info(dir.absolutePath());
    if (!info.isValid() || !info.isReady())
        return {{"ok", false}};
    return {{"ok", true},
            {"free", double(info.bytesAvailable())},
            {"total", double(info.bytesTotal())},
            {"root", prettyFolder(info.rootPath())}};
}

QString App::prettyFolder(const QString &folder) const
{
    QString p = folder.startsWith(QLatin1String("file://")) ? QUrl(folder).toLocalFile() : folder;
    if (p == QDir::homePath() || p.startsWith(QDir::homePath() + '/'))
        p = '~' + p.mid(QDir::homePath().size());
    return p;
}

void App::addPending(const QString &folderIn, bool start, const QVariantMap &options)
{
    if (!m_client || m_status != "ready") {
        emit notice(tr("The torrent engine isn't running yet"));
        return;
    }
    QString folder = folderIn.startsWith(QLatin1String("file://")) ? QUrl(folderIn).toLocalFile()
                                                                   : expandHome(folderIn);
    if (folder.isEmpty())
        folder = downloadFolder();
    sendPending(folder, start, options);
}

void App::dropPending(int index)
{
    if (index < 0 || index >= m_pending.size())
        return;
    forgetTemp(m_pending.at(index));
    cancelMetadata(m_pending.at(index));
    m_pending.removeAt(index);
    emit pendingChanged();
}

void App::forgetTemp(const QVariant &item)
{
    const QVariantMap m = item.toMap();
    if (m.value("temp").toBool() && m.value("kind") == "file")
        QFile::remove(m.value("input").toString());
}

void App::clearPending()
{
    for (const QVariant &v : std::as_const(m_pending)) {
        forgetTemp(v);
        cancelMetadata(v);
    }
    m_pending.clear();
    emit pendingChanged();
}

} // namespace uqbit
