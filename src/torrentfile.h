// What a .torrent file or a magnet link says about itself, for the "add" sheet before the
// engine has it: name, size, files, info hash. Small bencode reader, no engine needed.
#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace uqbit {

/// `{ok, name, size, files: [{path, size, index}], file_count, files_complete, hash, hash_v1,
/// hash_v2, private, trackers, magnet, error?}` for a .torrent file's bytes. `magnet` is the
/// torrent's own magnet link, made from its info hash(es), name, size and trackers.
QJsonObject describeTorrent(const QByteArray &data);
/// `{ok, name, hash, hash_v1, hash_v2, size, trackers, error?}` for a magnet: link (name from
/// dn=, hashes from xt=, hex or base32, size from xl=). `hash` is the engine's torrent id.
QJsonObject describeMagnet(const QString &link);
/// A magnet link for these hashes (v1 hex, v2 full SHA-256 hex; either may be "").
QString buildMagnet(const QString &v1, const QString &v2, const QString &name, qint64 size,
                    const QStringList &trackers);
/// The engine's id for a torrent: its v1 hash, else the first 40 digits of its v2 hash.
QString torrentId(const QString &v1, const QString &v2);
/// The magnet link with these trackers added (ones it has already are left out).
QString addTrackers(const QString &magnet, const QStringList &trackers);
/// Whether a command-line argument or a dropped thing is a magnet link or a torrent URL.
bool isTorrentLink(const QString &text);

} // namespace uqbit
