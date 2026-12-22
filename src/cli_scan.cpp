// `uqbit finished NAME PATH ID` (what the engine runs when a download completes: the
// notification, then the virus scan) and `uqbit scan status|--all|ID...`.
#include "cli_util.h"
#include "client.h"
#include "config.h"
#include "engine.h"
#include "notify.h"
#include "scan.h"
#include "spool.h"
#include "torrents.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileInfo>

namespace uqbit {

QJsonObject scanJson(const Config &cfg)
{
    const Scanner s = findScanner();
    int threats = 0;
    const QJsonObject all = scanRecords();
    for (auto it = all.begin(); it != all.end(); ++it)
        if (it.value().toObject().value("verdict").toString() == QLatin1String("threat"))
            ++threats;
    return {{"enabled", cfg.boolean("scan_downloads")},
            {"scanner", s.kind},
            {"scanner_title", s.title()},
            {"program", s.program},
            {"when_threat", cfg.text("when_threat")},
            {"scanned", all.size()},
            {"threats", threats}};
}

/// Scans one torrent's files, keeps the record and, on a threat, stops the torrent when the
/// settings say so. Returns the record.
static QJsonObject scanTorrent(const Config &cfg, const Scanner &scanner, const QString &id,
                               const QString &name, const QString &path)
{
    QJsonObject rec{{"verdict", "scanning"}, {"scanner", scanner.title()}, {"name", name}, {"path", path}};
    storeScan(id, rec);
    const ScanResult result = scanPath(scanner, path);
    rec = scanRecord(result, name, path);
    if (result.verdict == QLatin1String("threat") && cfg.text("when_threat") == QLatin1String("stop")) {
        Client c(cfg.number("webui_port"), webPassword());
        const Reply r = c.wait([&](Client::Done d) { c.startStop({id}, false, d); }, 8000);
        rec.insert("stopped", r.ok());
    }
    storeScan(id, rec);
    return rec;
}

/// What a finished download gets, outside the engine's sandbox: the notification, then the
/// scan (the scanner keeps its own records in the home folder). 1 when a threat was found.
static int finished(const Config &cfg, const QString &name, const QString &path, const QString &id,
                    QTextStream &err)
{
    if (cfg.boolean("notify_finished"))
        notifyFinished(name, path);
    if (!cfg.boolean("scan_downloads") || id.size() < 32 || path.isEmpty())
        return 0;
    const Scanner scanner = findScanner();
    if (scanner.kind.isEmpty())
        return 0; // nothing to scan with: the window's settings say so
    const QJsonObject rec = scanTorrent(cfg, scanner, id, name, path);
    const QString verdict = rec.value("verdict").toString();
    if (verdict == QLatin1String("threat")) {
        const bool stopped = rec.value("stopped").toBool();
        notifyThreat(name, scanSentence(rec) + (stopped ? QStringLiteral(". The torrent was stopped.") : QStringLiteral("."))
                               + QStringLiteral(" Its files are still in place: ") + path);
        return 1;
    }
    if (verdict == QLatin1String("error"))
        err << "uqbit: " << name << ": " << scanSentence(rec) << '\n';
    return 0;
}

int cmdFinished(const QStringList &args, QTextStream &err)
{
    const Config cfg;
    const QString name = args.value(1);
    const QString path = args.value(2);
    const QString id = args.value(3);
    // Run by the sandboxed engine (its unit): it has no session to notify and can't write the
    // scanner's records, so it leaves a note and uqbit-finished.path takes over outside.
    if (qEnvironmentVariableIsSet("INVOCATION_ID") && args.first() != QLatin1String("finished-run")
        && leaveNote(spoolDir(), name, path, id))
        return 0;
    return finished(cfg, name, path, id, err);
}

int cmdFinishedSpool(QTextStream &err)
{
    const Config cfg;
    int worst = 0;
    // The notes are whatever the engine wrote: each is checked, and removed before it is acted
    // on, so a bad one can't be met twice.
    const QStringList roots = writableFolders(cfg);
    auto allowed = [&](const QString &p) {
        if (folderAllowed(cfg, p))
            return true;
        // A download folder that is itself a link (to another drive, say).
        for (const QString &root : roots) {
            const QString real = QFileInfo(root).canonicalFilePath();
            if (!real.isEmpty() && (p == real || p.startsWith(real + '/')))
                return true;
        }
        return false;
    };
    for (const Note &n : takeNotes(spoolDir(), allowed))
        worst = qMax(worst, finished(cfg, n.name, n.path, n.id, err));
    return worst;
}

int cmdScan(const QStringList &args, bool asJson, QTextStream &out, QTextStream &err)
{
    const Config cfg;
    QStringList ids = args.mid(1);
    if (ids == QStringList{QStringLiteral("status")}) {
        const QJsonObject s = scanJson(cfg);
        if (asJson) {
            json(out, s);
        } else {
            out << "scanning finished downloads: " << (s.value("enabled").toBool() ? "on" : "off") << '\n'
                << "scanner: " << (s.value("scanner").toString().isEmpty()
                                       ? QStringLiteral("none (install oysterAV or ClamAV)")
                                       : s.value("scanner_title").toString() + " (" + s.value("program").toString() + ")")
                << '\n'
                << s.value("scanned").toInt() << " scanned, " << s.value("threats").toInt() << " with a threat\n";
        }
        return 0;
    }
    const bool all = ids.removeAll(QStringLiteral("--all")) > 0;
    if (ids.isEmpty() != all)
        return fail(err, "usage: uqbit scan status | --all | ID...", 2);
    const Scanner scanner = findScanner();
    if (scanner.kind.isEmpty())
        return fail(err, "neither oysterAV nor ClamAV is installed");
    Client c(cfg.number("webui_port"), webPassword());
    if (engineVersion(c, 2000).isEmpty())
        return fail(err, "the torrent engine isn't running");
    const QUrlQuery q = all ? QUrlQuery() : QUrlQuery{{"hashes", ids.join('|')}};
    const Reply r = c.wait([&](Client::Done d) { c.get("torrents/info", q, d); });
    if (!r.ok())
        return fail(err, r.error);
    int worst = 0;
    QJsonObject said;
    for (const QJsonValue &v : QJsonDocument::fromJson(r.body).array()) {
        const QJsonObject t = v.toObject();
        // --all: only what has finished downloading.
        if (all && t.value("progress").toDouble() < 1)
            continue;
        const QString id = t.value("hash").toString();
        const QString name = t.value("name").toString();
        const QJsonObject rec = scanTorrent(cfg, scanner, id, name, t.value("content_path").toString());
        const QString verdict = rec.value("verdict").toString();
        worst = qMax(worst, verdict == QLatin1String("threat") ? 2 : verdict == QLatin1String("error") ? 1 : 0);
        said.insert(id, rec);
        if (!asJson)
            out << name << ": " << scanSentence(rec) << '\n';
    }
    if (asJson)
        json(out, said);
    else if (said.isEmpty())
        out << "nothing to scan\n";
    // 1: a threat was found; 3: something couldn't be checked.
    return worst == 2 ? 1 : worst == 1 ? 3 : 0;
}

} // namespace uqbit
