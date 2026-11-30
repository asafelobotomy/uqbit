#include "scan.h"

#include "config.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLockFile>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>

namespace uqbit {

namespace {

constexpr int kMaxRecords = 500;

struct Run {
    int code = -1;
    QByteArray out;
    QByteArray err;
    QString failed; // couldn't start
};

Run run(const QString &program, const QStringList &args, int timeoutMs)
{
    Run r;
    QProcess p;
    p.setStandardInputFile(QProcess::nullDevice());
    p.start(program, args);
    if (!p.waitForStarted(10000)) {
        r.failed = QStringLiteral("couldn't start %1: %2").arg(program, p.errorString());
        return r;
    }
    if (!p.waitForFinished(timeoutMs)) {
        p.kill();
        p.waitForFinished(5000);
        r.failed = QStringLiteral("%1 took too long").arg(QFileInfo(program).fileName());
        return r;
    }
    r.out = p.readAllStandardOutput();
    r.err = p.readAllStandardError();
    r.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
    return r;
}

QString firstLine(const QByteArray &text, const QString &fallback)
{
    for (const QByteArray &l : text.split('\n'))
        if (!l.trimmed().isEmpty())
            return QString::fromUtf8(l.trimmed()).left(300);
    return fallback;
}

} // namespace

Scanner findScanner()
{
    const QString oystEnv = qEnvironmentVariable("UQBIT_OYST_CLI");
    const QString oyst = oystEnv.isEmpty() ? QStandardPaths::findExecutable(QStringLiteral("oyst-cli"))
                                           : oystEnv;
    if (!oyst.isEmpty() && QFileInfo(oyst).isExecutable())
        return {QStringLiteral("oysterav"), oyst};
    const QString clamEnv = qEnvironmentVariable("UQBIT_CLAMSCAN");
    if (!clamEnv.isEmpty())
        return QFileInfo(clamEnv).isExecutable() ? Scanner{QStringLiteral("clamav"), clamEnv} : Scanner{};
    // The daemon has the signatures loaded already: far quicker than clamscan's own start.
    const QString daemon = QStandardPaths::findExecutable(QStringLiteral("clamdscan"));
    if (!daemon.isEmpty() && run(daemon, {QStringLiteral("--ping"), QStringLiteral("1")}, 5000).code == 0)
        return {QStringLiteral("clamav"), daemon};
    const QString clam = QStandardPaths::findExecutable(QStringLiteral("clamscan"));
    if (!clam.isEmpty())
        return {QStringLiteral("clamav"), clam};
    return {};
}

ScanResult readOysterav(int code, const QByteArray &out, const QByteArray &err, bool *busy)
{
    ScanResult r;
    r.scanner = QStringLiteral("oysterAV");
    r.verdict = QStringLiteral("error");
    *busy = code == 3;
    if (*busy) {
        r.detail = QStringLiteral("oysterAV stayed busy with another job");
        return r;
    }
    if (code == 5) {
        r.detail = QStringLiteral("oysterAV's ClamAV pack isn't installed");
        return r;
    }
    QJsonObject result;
    bool found = false;
    for (const QByteArray &line : out.split('\n')) {
        const QJsonObject o = QJsonDocument::fromJson(line).object();
        if (o.value("event").toString() == QLatin1String("result")) {
            result = o;
            found = true;
        }
    }
    if (!found) {
        r.detail = firstLine(err, QStringLiteral("oysterAV gave no result"));
        return r;
    }
    for (const QJsonValue &f : result.value("findings").toArray()) {
        const QString name = f.toObject().value("threat_name").toString(QStringLiteral("unknown threat"));
        if (!r.threats.contains(name))
            r.threats << name;
    }
    if (!r.threats.isEmpty()) {
        r.verdict = QStringLiteral("threat");
        return r;
    }
    const QJsonArray problems = result.value("pack_errors").toArray();
    if (!problems.isEmpty())
        r.detail = problems.first().toObject().value("error").toString().left(300);
    else if (result.value("clean").toBool() && code == 0)
        r.verdict = QStringLiteral("clean");
    else
        r.detail = QStringLiteral("oysterAV could not finish the scan");
    return r;
}

ScanResult readClamav(int code, const QByteArray &out, const QByteArray &err)
{
    ScanResult r;
    r.scanner = QStringLiteral("ClamAV");
    r.verdict = QStringLiteral("error");
    for (const QByteArray &raw : out.split('\n')) {
        const QString line = QString::fromUtf8(raw).trimmed();
        if (!line.endsWith(QLatin1String(" FOUND")))
            continue;
        const qsizetype colon = line.lastIndexOf(QLatin1String(": "));
        const QString name = colon < 0 ? QStringLiteral("unknown threat")
                                       : line.mid(colon + 2, line.size() - colon - 8);
        if (!r.threats.contains(name))
            r.threats << name;
    }
    if (!r.threats.isEmpty())
        r.verdict = QStringLiteral("threat");
    else if (code == 0)
        r.verdict = QStringLiteral("clean");
    else if (code == 1)
        r.detail = QStringLiteral("ClamAV found something but didn't name it");
    else
        r.detail = firstLine(err, firstLine(out, QStringLiteral("ClamAV could not finish the scan")));
    return r;
}

ScanResult scanPath(const Scanner &scanner, const QString &path, int busyDelayMs, int busyTries)
{
    ScanResult r;
    r.scanner = scanner.title();
    r.verdict = QStringLiteral("error");
    if (scanner.kind.isEmpty()) {
        r.detail = QStringLiteral("neither oysterAV nor ClamAV is installed");
        return r;
    }
    if (!QDir::isAbsolutePath(path) || !QFileInfo::exists(path)) {
        r.detail = QStringLiteral("the files are no longer there");
        return r;
    }
    // A big download takes a while: up to 6 hours.
    constexpr int kLimit = 6 * 3600 * 1000;
    if (scanner.kind == QLatin1String("clamav")) {
        const bool daemon = QFileInfo(scanner.program).fileName().startsWith(QLatin1String("clamdscan"));
        const QStringList args = daemon
            ? QStringList{QStringLiteral("--fdpass"), QStringLiteral("--multiscan"),
                          QStringLiteral("--infected"), QStringLiteral("--no-summary"), path}
            : QStringList{QStringLiteral("--recursive"), QStringLiteral("--infected"),
                          QStringLiteral("--no-summary"), path};
        const Run got = run(scanner.program, args, kLimit);
        if (!got.failed.isEmpty()) {
            r.detail = got.failed;
            return r;
        }
        return readClamav(got.code, got.out, got.err);
    }
    for (int attempt = 0; attempt < qMax(1, busyTries); ++attempt) {
        const Run got = run(scanner.program, {QStringLiteral("scan"), path, QStringLiteral("--ndjson")}, kLimit);
        if (!got.failed.isEmpty()) {
            r.detail = got.failed;
            return r;
        }
        bool busy = false;
        r = readOysterav(got.code, got.out, got.err, &busy);
        if (!busy)
            return r;
        if (attempt + 1 < busyTries)
            QThread::msleep(busyDelayMs);
    }
    return r;
}

QString scansPath() { return stateDir() + QStringLiteral("/scans.json"); }

QJsonObject scanRecords()
{
    QFile f(scansPath());
    if (!f.open(QIODevice::ReadOnly) || f.size() > (4 << 20))
        return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

bool storeScan(const QString &hash, const QJsonObject &record)
{
    if (hash.isEmpty())
        return false;
    QDir().mkpath(stateDir());
    QLockFile lock(scansPath() + QStringLiteral(".lock"));
    lock.setStaleLockTime(30000);
    if (!lock.tryLock(10000))
        return false;
    QJsonObject all = scanRecords();
    all.insert(hash, record);
    // Keep the newest: ISO times sort as text.
    while (all.size() > kMaxRecords) {
        QString oldest;
        for (auto it = all.begin(); it != all.end(); ++it)
            if (oldest.isEmpty()
                || it.value().toObject().value("at").toString()
                       < all.value(oldest).toObject().value("at").toString())
                oldest = it.key();
        all.remove(oldest);
    }
    QSaveFile out(scansPath());
    return out.open(QIODevice::WriteOnly) && out.write(QJsonDocument(all).toJson(QJsonDocument::Compact)) >= 0
           && out.commit();
}

QJsonObject scanRecord(const ScanResult &r, const QString &name, const QString &path)
{
    return {{"verdict", r.verdict},
            {"threats", QJsonArray::fromStringList(r.threats)},
            {"detail", r.detail},
            {"scanner", r.scanner},
            {"at", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
            {"name", name},
            {"path", path}};
}

QString scanSentence(const QJsonObject &rec)
{
    const QString verdict = rec.value("verdict").toString();
    const QString scanner = rec.value("scanner").toString();
    if (verdict == QLatin1String("scanning"))
        return QStringLiteral("Being scanned by %1…").arg(scanner);
    if (verdict == QLatin1String("clean"))
        return QStringLiteral("No threats found (%1)").arg(scanner);
    if (verdict == QLatin1String("threat")) {
        QStringList names;
        for (const QJsonValue &v : rec.value("threats").toArray())
            names << v.toString();
        return QStringLiteral("Threat found by %1: %2").arg(scanner, names.join(QStringLiteral(", ")));
    }
    if (verdict == QLatin1String("error"))
        return QStringLiteral("Couldn't be scanned: %1").arg(rec.value("detail").toString());
    return {};
}

} // namespace uqbit
