// Virus scanning of finished downloads (`scan_downloads`): with oysterAV when it is installed
// (`oyst-cli scan <path> --ndjson`, the contract in oysterAV's docs/cli/gui-contract.md, "Apps
// that save files"), else with ClamAV (clamdscan when its daemon answers, else clamscan).
// uQbit only looks: it never moves or deletes a file. With `when_threat` = stop it stops the
// torrent, so an infected download isn't seeded on. What each torrent's scan said is kept in
// <state>/scans.json for the window, the CLI and uQ's widgets.
#pragma once

#include "uqhandoff.h"
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace uqbit {

struct Scanner {
    QString kind;    // "oysterav", "clamav" or "" (none)
    QString program; // oyst-cli, clamdscan or clamscan
    QString title() const
    {
        return kind == "oysterav" ? QStringLiteral("oysterAV")
               : kind == "clamav" ? QStringLiteral("ClamAV") : QString();
    }
};

/// oysterAV ($UQBIT_OYST_CLI, else oyst-cli on the PATH), else ClamAV ($UQBIT_CLAMSCAN, else
/// clamdscan when clamd answers, else clamscan), else none.
Scanner findScanner();

struct ScanResult {
    QString verdict; // "clean", "threat" or "error" (couldn't check: never treated as clean)
    QStringList threats;
    QString detail;  // for "error": why
    QString scanner; // "oysterAV" or "ClamAV"
};

/// What an `oyst-cli scan --ndjson` run said; `busy` when another oysterAV job is running.
ScanResult readOysterav(int exitCode, const QByteArray &out, const QByteArray &err, bool *busy);
/// What a clamscan / clamdscan run said (exit 0 clean, 1 "<path>: <name> FOUND" lines).
ScanResult readClamav(int exitCode, const QByteArray &out, const QByteArray &err);

/// Scans a file or folder (absolute path) to the end. Waits while oysterAV is busy: every
/// `busyDelayMs`, at most `busyTries` times.
ScanResult scanPath(const Scanner &scanner, const QString &path, int busyDelayMs = uqhandoff::kOystBusyDelayMs,
                    int busyTries = uqhandoff::kOystBusyTries);

QString scansPath();
/// {<hash>: {verdict: scanning|clean|threat|error, threats: [..], detail, scanner, at, name,
/// path}}: the last 500 torrents scanned.
QJsonObject scanRecords();
/// Stores one torrent's record (under a lock: several downloads can finish at once).
bool storeScan(const QString &hash, const QJsonObject &record);
QJsonObject scanRecord(const ScanResult &result, const QString &name, const QString &path);
/// One line for a person: "No threats found (oysterAV)", "Threat found: X", "Couldn't be
/// scanned: why", "Being scanned…" or "" for no record.
QString scanSentence(const QJsonObject &record);

} // namespace uqbit
