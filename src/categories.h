// Categories: the engine's own (a name and, optionally, a folder), and the one uQbit works out
// from a torrent itself (`auto_category`): what most of its bytes are (films, music, books…),
// or, for a magnet link whose files aren't known yet, what its name says.
#pragma once

#include <QJsonArray>
#include <QString>
#include <QStringList>

namespace uqbit {

/// The categories uQbit can work out, in the order the window lists them.
QStringList guessableCategories();
/// The category for a torrent named `name` with `files` ([{name or path, size}], may be empty), or ""
/// when nothing says. "TV" when the name has an episode or season mark, else by file types.
QString guessCategory(const QString &name, const QJsonArray &files = {});
/// A category name the engine takes: no slashes at the ends or doubled, no backslash,
/// 1 to 60 characters.
bool validCategory(const QString &name);

} // namespace uqbit
