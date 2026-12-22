// Notes from the sandboxed engine about finished downloads (<state>/finished). The engine's
// `uqbit finished` leaves one; `uqbit finished-spool`, outside the sandbox, takes them. A note
// is the only thing the engine can hand to the session, so it is read as untrusted.
#pragma once

#include <QList>
#include <QString>

#include <functional>

namespace uqbit {

struct Note {
    QString name, path, id;
};

/// Writes a note into `dir`. False when it can't (then the caller acts itself).
bool leaveNote(const QString &dir, const QString &name, const QString &path, const QString &id);

/// Removes every note in `dir` and returns the sound ones: a torrent id (40 or 64 hex digits)
/// and a path that exists and, with links followed, is inside a folder `allowed` accepts.
QList<Note> takeNotes(const QString &dir, const std::function<bool(const QString &)> &allowed);

} // namespace uqbit
