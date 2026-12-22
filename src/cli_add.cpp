// `uqbit add`: torrents into the engine without the window.
#include "categories.h"
#include "guard.h"
#include "cli_util.h"
#include "client.h"
#include "config.h"
#include "engine.h"
#include "torrentfile.h"

#include <QFile>
#include <QJsonDocument>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QUrl>

namespace uqbit {

int cmdAdd(QStringList args, QTextStream &out, QTextStream &err)
{
    Config cfg;
    args.removeFirst();
    QString folder = expandHome(cfg.text("download_folder"));
    bool start = cfg.boolean("start_added");
    if (args.removeAll("--stopped") > 0)
        start = false;
    const int f = int(args.indexOf("--folder"));
    if (f >= 0) {
        if (f + 1 >= args.size())
            return fail(err, "--folder needs a folder", 2);
        folder = expandHome(args.at(f + 1));
        args.remove(f, 2);
    }
    const QString wide = folderRefusal(folder);
    if (!wide.isEmpty())
        return fail(err, wide, 2);
    // --category NAME: every torrent gets it; else auto_category works one out for each.
    QString fixed;
    const int cat = int(args.indexOf("--category"));
    if (cat >= 0) {
        if (cat + 1 >= args.size() || !validCategory(args.at(cat + 1)))
            return fail(err, "--category needs a name (no slashes at its ends, at most 60 characters)", 2);
        fixed = args.at(cat + 1);
        args.remove(cat, 2);
    }
    const bool guess = fixed.isEmpty() && cfg.boolean("auto_category");
    // Automatic management decides the folder, unless one was asked for.
    const bool manage = cfg.boolean("auto_management") && f < 0;
    args.removeAll("--");
    if (args.isEmpty())
        return fail(err, "usage: uqbit add [--folder DIR] [--category NAME] [--stopped] MAGNET|FILE|URL...", 2);
    // What to send, by category: one request each.
    struct Batch {
        QStringList urls;
        QList<Upload> files;
        QStringList magnets; // the .torrent files' own magnet links, same order as files
    };
    QMap<QString, Batch> batches;
    for (const QString &a : args) {
        if (isTorrentLink(a)) {
            const QString name = describeMagnet(a.trimmed()).value("name").toString();
            batches[guess ? guessCategory(name) : fixed].urls.append(a.trimmed());
            continue;
        }
        const QString path = a.startsWith("file://") ? QUrl(a).toLocalFile() : a;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly) || file.size() > 64 * 1024 * 1024)
            return fail(err, QStringLiteral("can't read %1").arg(a));
        const QByteArray data = file.readAll();
        const QJsonObject t = describeTorrent(data);
        if (!t.value("ok").toBool())
            return fail(err, QStringLiteral("%1 isn't a torrent file").arg(a));
        const QString category = guess ? guessCategory(t.value("name").toString(), t.value("files").toArray())
                                       : fixed;
        batches[category].files.append({QFileInfo(path).fileName(), data});
        batches[category].magnets.append(t.value("magnet").toString());
    }
    Client c(cfg.number("webui_port"), webPassword());
    const QString e = ensureEngine(c);
    if (!e.isEmpty())
        return fail(err, e);
    // The sandboxed engine writes only where it was allowed to: a new folder restarts it.
    if (!folderAllowed(cfg, folder) && engineUnitActive()) {
        allowFolder(cfg, folder);
        QString se = updateSandbox(cfg);
        if (se.isEmpty())
            se = restartEngineUnit();
        if (se.isEmpty())
            se = ensureEngine(c);
        if (!se.isEmpty())
            return fail(err, se);
    }
    for (auto it = batches.cbegin(); it != batches.cend(); ++it) {
        AddOptions how;
        how.folder = folder;
        how.start = start;
        how.category = it.key();
        how.autoManage = manage;
        // Every torrent goes in by its magnet link; a .torrent's file is read by the engine
        // first (parseMetadata), so it starts with its files known.
        QList<Reply> replies;
        if (!it->urls.isEmpty())
            replies << c.wait([&](Client::Done d) { c.add(it->urls, {}, how, d); });
        for (qsizetype i = 0; i < it->files.size(); ++i)
            replies << c.wait([&](Client::Done d) {
                c.addMagnet(it->magnets.at(i), it->files.at(i).data, how, d);
            });
        for (const Reply &r : std::as_const(replies)) {
            if (!r.ok())
                return fail(err, r.error);
            if (r.body.trimmed().startsWith("Fails")
                || QJsonDocument::fromJson(r.body).object().value("failure_count").toInt() > 0)
                return fail(err, "the engine didn't take it (already added, or not a torrent)");
        }
        out << "added " << (it->urls.size() + it->files.size());
        if (!it.key().isEmpty())
            out << " as " << it.key();
        out << (manage ? QStringLiteral(" (the category decides the folder)\n")
                       : QStringLiteral(" to %1\n").arg(folder));
    }
    return 0;
}

} // namespace uqbit
